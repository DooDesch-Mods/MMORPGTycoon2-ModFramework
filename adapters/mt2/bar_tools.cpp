#include "bar_tools.h"
#include "build_tools.h"
#include "desktop_ui.h"
#include <windows.h>
#include <algorithm>
#include <array>
#include <cstring>
#include <optional>
#include <sstream>
#include <string_view>
#include <utility>

// A tool of a mod is an entry of the game's own "find cheaters" class, the only one with a circle at the mouse and a
// click on the ground and nothing else. The game makes the button, the tooltip and the circle for it. When the game
// has read such an entry with the Framework's name, the object gets its own function table, so the class of the game
// and its other tools stay as they are.
namespace mt2fw::mt2::bar_tools {
namespace {
constexpr uintptr_t cursor_slot = 0x13eb9d0, cursor_class = 0x178d170, choose_tool = 0x58bca0;
constexpr size_t over_interface = 0x180, over_ground = 0x189, tool_in_hand = 0x190, ground_point = 0x1e4, in_world = 0x257;
constexpr uintptr_t tool_class = 0x1744a60, demolish_class = 0x173f6f0;
constexpr size_t second_table = 0x18, tool_name = 0x30, tool_radius = 0x148, tool_circle = 0x150;
constexpr size_t circle_shown = 0x51, circle_place = 0xe0, circle_moved = 0xf8;
// Every object of the game takes the next number of one counter, and players in one world must hand out the same
// numbers. Entries that only one player has take theirs from a range of their own.
constexpr uintptr_t object_counter = 0x13d9fa0;
// Makes the item that the player carries for a tool; the bar shows this item.
constexpr uintptr_t make_item = 0x20b630;
constexpr size_t item_name = 0x48;
constexpr uint64_t own_numbers = 0x7e000000;
constexpr uintptr_t sound_manager = 0x13eb450, sound_class = 0x1709140, play_sound = 0x5149b0;
constexpr size_t sound_count = 0x18;
constexpr int remove_sound = 31, place_sound = 32;
// Both tables of the class with the two entries in front of each.
constexpr size_t first_part = 49, table_size = 2 + first_part + 2;
enum Slot : size_t { loaded = 16, chosen = 21, put_away = 22, usable = 23, can_press = 24, press = 27, hover = 38, hover_end = 39 };

struct Vec3 { float x, y, z; };
using Method = void (*)(void*);
using Event = void (*)(void*, void*, const Vec3*);
using Question = uint32_t (*)(void*, void*, const Vec3*);

Runtime* runtime = nullptr;
uintptr_t image = 0;
bool installed = false, choices_failed = false, sounds_failed = false;
uintptr_t table[table_size]{};
Method game_loaded = nullptr, game_chosen = nullptr, game_put_away = nullptr;
Question game_can_demolish = nullptr;
Event game_demolish = nullptr;
void* (*game_make_item)(void*, void*) = nullptr;
uint64_t next_number = own_numbers;
uint64_t created = 0, items = 0, errors = 0;
struct Pending { int number; Json event; };
std::vector<Pending> pending;
int shown_choices = -1;
int selected_choice = -1;
double drawn_radius = 0;

template<class T> T& at(void* object, size_t offset) { return *reinterpret_cast<T*>(static_cast<unsigned char*>(object) + offset); }
void error(const std::string& cause) { ++errors; runtime->log("framework", "error", "Build bar tools: " + cause); }
void queue(int number, const char* action, Json event = Json::object()) {
    if (pending.size() >= 64) { error(std::string("Too many events in one frame, dropped ") + action); return; }
    event["action"] = action;
    pending.push_back({number, std::move(event)});
}
Json place(const Vec3& where) { return {{"x", where.x}, {"y", where.y}, {"z", where.z}}; }

// The number behind the Framework's name, or -1 for a tool of the game.
int number_of(void* tool, size_t name_offset = tool_name) {
    const auto* name = at<const char*>(tool, name_offset);
    const auto size = at<size_t>(tool, name_offset + 8);
    const std::string_view prefix = BuildTool::prefix;
    if (!name || size <= prefix.size() || size > prefix.size() + 4 || std::string_view(name, prefix.size()) != prefix) return -1;
    int result = 0;
    for (size_t i = prefix.size(); i < size; ++i) {
        if (name[i] < '0' || name[i] > '9') return -1;
        result = result * 10 + (name[i] - '0');
    }
    return result;
}
const BuildTool* tool_of(void* tool) { return std::as_const(*runtime->build_tools).at(number_of(tool)); }
void* cursor() {
    void* const c = *reinterpret_cast<void**>(image + cursor_slot);
    return c && at<uintptr_t>(c, 0) == image + cursor_class ? c : nullptr;
}
void* in_hand() {
    void* const c = cursor();
    void* const tool = c ? at<void*>(c, tool_in_hand) : nullptr;
    return tool && at<uintptr_t*>(tool, 0) == &table[2] ? tool : nullptr;
}
void put_down() { reinterpret_cast<void (*)(void*, void*)>(image + choose_tool)(cursor(), nullptr); }

template<class Make> void with_own_numbers(Make make) {
    auto& counter = *reinterpret_cast<uint64_t*>(image + object_counter);
    const auto shared = counter;
    counter = next_number;
    make();
    next_number = counter;
    counter = shared;
}
void* on_make_item(void* item, void* type) {
    if (!type || number_of(type, item_name) < 0) return game_make_item(item, type);
    void* result = nullptr;
    with_own_numbers([&] { result = game_make_item(item, type); });
    ++items;
    return result;
}
void on_loaded(void* tool) {
    if (number_of(tool) < 0) { game_loaded(tool); return; }
    with_own_numbers([&] { game_loaded(tool); });
    at<uintptr_t*>(tool, 0) = &table[2];
    at<uintptr_t*>(tool, second_table) = &table[2 + first_part];
    ++created;
}
void make_circle(void* tool, const BuildTool& mod_tool) {
    drawn_radius = mod_tool.radius;
    if (mod_tool.radius <= 0 || at<void*>(tool, tool_circle)) return;
    at<float>(tool, tool_radius) = float(mod_tool.radius);
    game_chosen(tool);
}
void on_chosen(void* tool) {
    const auto* mod_tool = tool_of(tool);
    if (!mod_tool) return;
    if (mod_tool->button) queue(mod_tool->number, "click");
    else { make_circle(tool, *mod_tool); queue(mod_tool->number, "selected"); }
}
void on_put_away(void* tool) {
    game_put_away(tool);
    const auto* mod_tool = tool_of(tool);
    if (mod_tool && !mod_tool->button) queue(mod_tool->number, "put_away");
}
bool on_usable(void* tool) { return runtime->tool_ready(number_of(tool)); }
uint32_t on_can_press(void* tool, void*, const Vec3*) { return runtime->tool_ready(number_of(tool)); }
void on_press(void* tool, void*, const Vec3* where) {
    const auto* mod_tool = tool_of(tool);
    if (mod_tool && !mod_tool->button && where) queue(mod_tool->number, "click", place(*where));
}
void on_hover(void* tool, void*, const Vec3* where) {
    void* const circle = at<void*>(tool, tool_circle);
    if (!circle || !where) return;
    at<uint8_t>(circle, circle_shown) = 1;
    auto& now = at<Vec3>(circle, circle_place);
    if (!std::memcmp(&now, where, sizeof(Vec3))) return;
    now = *where;
    at<uint8_t>(circle, circle_moved) = 1;
    (*reinterpret_cast<Method**>(circle))[7](circle);
}
void on_hover_end(void* tool) {
    if (void* const circle = at<void*>(tool, tool_circle)) at<uint8_t>(circle, circle_shown) = 0;
}

std::optional<std::pair<int, std::string>> thing_at(const Vec3* where) {
    if (!where) return {};
    return runtime->build_tools->thing_at(where->x, where->z, [](const BuildTool& tool) { return runtime->tool_ready(tool.number); });
}
// Things of the game come first; a thing of a mod counts where the game has nothing to remove.
uint32_t on_can_demolish(void* tool, void* mouse, const Vec3* where) {
    if (const auto found = game_can_demolish(tool, mouse, where) & 0xff) return found;
    return thing_at(where).has_value();
}
void on_demolish(void* tool, void* mouse, const Vec3* where) {
    const auto thing = where && !(game_can_demolish(tool, mouse, where) & 0xff) ? thing_at(where) : std::nullopt;
    const auto spot = where ? *where : Vec3{};
    game_demolish(tool, mouse, where);
    if (!thing) return;
    auto event = place(spot);
    event["thing"] = thing->second;
    queue(thing->first, "remove", std::move(event));
}

void replace(uintptr_t entry, uintptr_t expected, void* function) {
    auto* const target = reinterpret_cast<uintptr_t*>(image + entry);
    if (*target != image + expected) throw std::runtime_error("A tool of the game differs from the supported build");
    DWORD before = 0, unused = 0;
    if (!VirtualProtect(target, sizeof(uintptr_t), PAGE_READWRITE, &before)) throw std::runtime_error("A tool table of the game is not writable: " + std::to_string(GetLastError()));
    *target = reinterpret_cast<uintptr_t>(function);
    if (!VirtualProtect(target, sizeof(uintptr_t), before, &unused)) runtime->log("framework", "warn", "Build bar tools: page protection was not restored: " + std::to_string(GetLastError()));
}
void play(int sound) {
    void* const manager = *reinterpret_cast<void**>(image + sound_manager);
    if (manager && at<uintptr_t>(manager, 0) == image + sound_class && at<int32_t>(manager, sound_count) == 107) {
        reinterpret_cast<void (*)(void*, int)>(image + play_sound)(manager, sound);
        return;
    }
    if (!sounds_failed) runtime->log("framework", "warn", "Build bar tools stay silent: the sounds of the game are not available");
    sounds_failed = true;
}
void show_choices(void* tool) {
    const auto* mod_tool = tool ? tool_of(tool) : nullptr;
    const int wanted = mod_tool && !mod_tool->choices.empty() ? mod_tool->number : -1;
    if (shown_choices != wanted) {
        if (const auto* old = std::as_const(*runtime->build_tools).at(shown_choices)) desktop::choice_window(old->window(), old->window_file(), false, 0, 0);
        shown_choices = -1;
        selected_choice = -1;
        if (wanted < 0) return;
    }
    if (wanted < 0 || (shown_choices == wanted && selected_choice == int(mod_tool->choice))) return;
    if (!desktop::choice_window(mod_tool->window(), mod_tool->window_file(), true, mod_tool->choices.size(), mod_tool->choice)) return;
    shown_choices = wanted;
    selected_choice = int(mod_tool->choice);
}
}

void install(Runtime& owner) {
    runtime = &owner;
    image = reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));
    if (owner.build_tools->tools().empty() || installed) return;
    const auto game_function = [](Slot slot) { return reinterpret_cast<const uintptr_t*>(image + tool_class)[slot]; };
    constexpr std::array<std::pair<Slot, uintptr_t>, 8> expected{{{loaded, 0x590ca0}, {chosen, 0x59d4f0}, {put_away, 0x59cda0}, {usable, 0xdfcec0},
        {can_press, 0xdfcf30}, {press, 0x59ce50}, {hover, 0x59d330}, {hover_end, 0x59cdd0}}};
    for (const auto& [slot, function] : expected)
        if (game_function(slot) != image + function) throw std::runtime_error("The tool class of the game differs from the supported build");
    game_loaded = reinterpret_cast<Method>(game_function(loaded));
    game_chosen = reinterpret_cast<Method>(game_function(chosen));
    game_put_away = reinterpret_cast<Method>(game_function(put_away));
    std::copy_n(reinterpret_cast<const uintptr_t*>(image + tool_class) - 2, table_size, table);
    const auto put = [](Slot slot, auto* function) { table[2 + slot] = reinterpret_cast<uintptr_t>(function); };
    put(chosen, &on_chosen); put(put_away, &on_put_away); put(usable, &on_usable); put(can_press, &on_can_press);
    put(press, &on_press); put(hover, &on_hover); put(hover_end, &on_hover_end);

    constexpr unsigned char start[]{0x41, 0x57, 0x41, 0x56, 0x41, 0x55, 0x41, 0x54, 0x55, 0x57, 0x56, 0x53, 0x48, 0x83, 0xec, 0x28};
    if (std::memcmp(reinterpret_cast<const void*>(image + make_item), start, sizeof(start))) throw std::runtime_error("The items of the game differ from the supported build");

    constexpr uintptr_t can_demolish = 0x5a1c10, demolish = 0x5a1e40;
    game_can_demolish = reinterpret_cast<Question>(image + can_demolish);
    game_demolish = reinterpret_cast<Event>(image + demolish);
    replace(tool_class + loaded * 8, 0x590ca0, reinterpret_cast<void*>(&on_loaded));
    replace(demolish_class + can_press * 8, can_demolish, reinterpret_cast<void*>(&on_can_demolish));
    replace(demolish_class + press * 8, demolish, reinterpret_cast<void*>(&on_demolish));
    installed = true;
}
std::vector<Hook> hooks() {
    if (!installed) return {};
    return {{reinterpret_cast<void*>(image + make_item), reinterpret_cast<void*>(&on_make_item), reinterpret_cast<void**>(&game_make_item)}};
}
void frame() {
    if (!installed) return;
    void* tool = in_hand();
    if (tool) {
        const auto* mod_tool = tool_of(tool);
        if (!mod_tool || mod_tool->button || !runtime->tool_ready(mod_tool->number)) { put_down(); tool = nullptr; }
        else if (drawn_radius != mod_tool->radius) { game_put_away(tool); make_circle(tool, *mod_tool); }
    }
    auto events = std::move(pending);
    pending.clear();
    for (auto& row : events) {
        const auto* owner = std::as_const(*runtime->build_tools).at(row.number);
        const auto action = row.event.at("action").get<std::string>();
        if (owner && owner->sounds && !owner->button && (action == "click" || action == "remove")) play(action == "click" ? place_sound : remove_sound);
        runtime->tool_event(row.number, std::move(row.event));
    }
    // A callback can close the world or switch its tool off.
    if (choices_failed) return;
    try { show_choices(in_hand()); }
    catch (const std::exception& cause) { choices_failed = true; error(std::string("The choices of tools stay hidden: ") + cause.what()); }
}
void choose(const std::string& words) {
    std::istringstream stream(words);
    int number = -1;
    size_t index = 0;
    if (!(stream >> number >> index) || !std::as_const(*runtime->build_tools).at(number)) throw std::runtime_error("Unknown tool choice: " + words);
    queue(number, "choice", {{"index", index}});
}
Json state(const Json& args) {
    Json result{{"selected", false}};
    void* const tool = installed ? in_hand() : nullptr;
    if (!tool || number_of(tool) != args.at("number").get<int>()) return result;
    result["selected"] = true;
    void* const c = cursor();
    if (!c || !at<uint8_t>(c, in_world) || at<void*>(c, over_interface) || !at<uint8_t>(c, over_ground)) return result;
    result.update(place(at<Vec3>(c, ground_point)));
    return result;
}
Json status() {
    Json rows = Json::array();
    if (runtime) for (const auto& tool : runtime->build_tools->tools())
        rows.push_back({{"mod", tool.mod}, {"id", tool.id}, {"tab", tool.tab}, {"slot", tool.slot}, {"ready", runtime->tool_ready(tool.number)}});
    return {{"installed", installed}, {"created", created}, {"items", items}, {"errors", errors}, {"own_numbers", next_number - own_numbers}, {"tools", rows}};
}
}
