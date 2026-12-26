#include "desktop_ui.h"
#include "native_extensions.h"
#include "window_rows.h"
#include "bar_tools.h"
#include "crypto.h"
#include "native_input.h"
#include "native_app_state.h"
#include "mods_window.h"
#include "problem_reports.h"
#include "report_window.h"
#include "terminal_panel_input.h"
#include <SDL3/SDL_video.h>
#include <SDL3/SDL_events.h>
#include <windows.h>
#include <array>
#include <chrono>
#include <cstring>
#include <cmath>
#include <fstream>
#include <sstream>

namespace mt2fw::mt2::desktop {
namespace {
namespace native = mt2fw::game::native;
Runtime* runtime = nullptr;
constexpr int desktop_entry_resource = 202;
uintptr_t image = 0;
DWORD thread = 0;
fs::path profile;
Details details;
std::function<void()> language;
VerifyBody verify_terminal_body;
std::function<bool()> shared_world;
void* mode = nullptr;
void* panel = nullptr;
void* current_desktop = nullptr;
bool assets_ready = false, append_attempted = false, icon_attempted = false;
bool panel_open = false, toggle_pending = false, german = false, dirty = true;
int mode_index = -1;
std::string selected, fault, notice, last_command, pending_reload;
// The Mods window of the current mode. It is built again when a mod or one of its settings is added.
mods_window::Layout layout;
std::string layout_inputs, window_error;
std::map<std::string, void*> panes;
// What a control showed last. A player's change is the difference to it; a change by the mod is the difference to the setting.
struct LiveControl { Json value, read; std::optional<Json> waiting; bool settle = false; std::chrono::steady_clock::time_point written{}; };
std::map<std::string, LiveControl> live_controls;
std::map<std::string, bool> switches;
std::chrono::steady_clock::time_point revealed{};
size_t revealed_rows = 0;
uint64_t commands = 0, command_errors = 0;
std::chrono::steady_clock::time_point refreshed{};
std::map<std::string, std::string> labels;
struct App {
    const Plugin* owner = nullptr;
    std::string id, title, image_path, icon_material, icon_error;
    native_app::OpenRequest request;
    bool desktop = false, position_valid = false, presentation_dirty = true;
    bool icon_confirmed = false;
    std::optional<bool> icon_visible;
    void* icon = nullptr;
    void* attempted_desktop = nullptr;
    uint64_t launches = 0;
    std::array<float, 2> position{};
};
std::map<std::string, App> apps;
native_app::WizardLatch wizard;
void native_file(const fs::path& path, const std::string& bytes);
void native_mount();
std::string cached_png(const std::string& owner, const std::string& relative, const fs::path& path, const std::string& expected_hash);
std::string native_image(const std::string& owner, const std::string& relative);
std::string app_icon_image(const std::string& owner, const std::string& relative);
struct NativeWindow {
    const Plugin* owner = nullptr;
    void* mode = nullptr;
    void* panel = nullptr;
    std::string name, shape, path;
    Json widgets, values = Json::object(), clicked = Json::array();
    bool requested = false, suspended = false;
};
std::map<std::string, NativeWindow> native_windows;
// Rows of mods in windows of the game, by the name of their control.
struct RowControl { void* pane = nullptr; std::string text, mod; bool clicked = false, checked = false; };
std::map<std::string, RowControl> row_controls;
native_input::SubmitKeys submit_keys;
std::map<std::string, std::string> native_images;
uint64_t native_instances = 0;
using MenuElements = void(*)(void*, const void*, float);
using MenuSelect = void(*)(void*, const void*);
MenuElements original_elements = nullptr;
MenuSelect original_select = nullptr;
bool start_entry_registered = false;
uint64_t start_entry_launches = 0;
struct Binding { void* desktop; void* record; std::string app_owner; const Plugin* plugin = nullptr; };
std::map<void*, Binding> icons;
using IconMethod = void(*)(void*);
IconMethod original_launch = nullptr, original_destroy = nullptr;
void* position_owner = nullptr;
std::array<float, 2> retained_position{};
bool position_valid = false;
Json observed = Json::object();
struct alignas(8) String { unsigned char bytes[32]; };
struct alignas(8) Literal { String value; void* args[3]{}; };
struct alignas(8) RecordStorage { unsigned char bytes[1024]; };

const char* tr(const char* en, const char* de) { return german ? de : en; }
void require(bool accepted, const std::string& cause) { if (!accepted) throw std::runtime_error(cause); }
bool readable(const void* address, size_t size) {
    MEMORY_BASIC_INFORMATION region{};
    if (!address || !VirtualQuery(address, &region, sizeof(region)) || region.State != MEM_COMMIT ||
        region.Protect & (PAGE_GUARD | PAGE_NOACCESS)) return false;
    auto offset = reinterpret_cast<uintptr_t>(address) - reinterpret_cast<uintptr_t>(region.BaseAddress);
    return offset <= region.RegionSize && size <= region.RegionSize - offset;
}
template<class T> bool read(const void* object, size_t offset, T& value) {
    if (!object) return false;
    auto address = static_cast<const unsigned char*>(object) + offset;
    if (!readable(address, sizeof(T))) return false;
    std::memcpy(&value, address, sizeof(T)); return true;
}
bool text(const void* object, std::string& value) {
    const char* data = nullptr; size_t size = 0;
    if (!read(object, 0, data) || !read(object, 8, size) || size > 8192 || !readable(data, size + 1) || data[size]) return false;
    value.assign(data, size); return true;
}
void log_error(const std::string& cause) {
    notice = cause; dirty = true; ++command_errors;
    if (runtime) runtime->log("framework", "error", "Mods desktop: " + cause);
    else OutputDebugStringA(("error: Mods desktop: " + cause).c_str());
}
DWORD string_call(uintptr_t rva, void* receiver, const char* value, void** output = nullptr) {
    String input{}; bool constructed = false; DWORD error = 0;
    __try {
        reinterpret_cast<void(*)(void*, const char*)>(image + 0x4a3580)(&input, value); constructed = true;
        if (output) *output = reinterpret_cast<void*(*)(void*, const void*)>(image + rva)(receiver, &input);
        else reinterpret_cast<void(*)(void*, const void*)>(image + rva)(receiver, &input);
    } __except (EXCEPTION_EXECUTE_HANDLER) { error = GetExceptionCode(); }
    if (constructed) { __try { reinterpret_cast<void(*)(void*)>(image + 0x11c8b80)(&input); }
        __except (EXCEPTION_EXECUTE_HANDLER) { if (!error) error = GetExceptionCode(); } }
    return error;
}
void check(DWORD code, const std::string& operation) {
    require(!code, operation + " exception=" + std::to_string(code));
}
DWORD window_lookup(void** output, const char* name = "mt2fw_mods") {
    String input{}; bool constructed = false; DWORD error = 0;
    __try {
        reinterpret_cast<void(*)(void*, const char*)>(image + 0x4a3580)(&input, name); constructed = true;
        *output = reinterpret_cast<void*(*)(const void*)>(image + 0x823080)(&input);
    } __except (EXCEPTION_EXECUTE_HANDLER) { error = GetExceptionCode(); }
    if (constructed) { __try { reinterpret_cast<void(*)(void*)>(image + 0x11c8b80)(&input); }
        __except (EXCEPTION_EXECUTE_HANDLER) { if (!error) error = GetExceptionCode(); } }
    return error;
}
DWORD show(void* window, bool visible) {
    __try { reinterpret_cast<void(*)(void*, bool, bool)>(image + 0x827210)(window, visible, false); }
    __except (EXCEPTION_EXECUTE_HANDLER) { return GetExceptionCode(); } return 0;
}
DWORD disable(void* pane, bool disabled) {
    __try { reinterpret_cast<void(*)(void*, bool)>(image + 0x677fd0)(pane, disabled); }
    __except (EXCEPTION_EXECUTE_HANDLER) { return GetExceptionCode(); } return 0;
}
DWORD text_label(void* pane, const char* value) {
    Literal input{}; bool constructed = false; DWORD error = 0;
    __try {
        reinterpret_cast<void(*)(void*, const char*)>(image + 0xa21c10)(&input, value); constructed = true;
        reinterpret_cast<void(*)(void*, const void*)>(image + 0x8005f0)(pane, &input);
    } __except (EXCEPTION_EXECUTE_HANDLER) { error = GetExceptionCode(); }
    // Literal construction leaves the localization argument vector empty.
    if (constructed) { __try { reinterpret_cast<void(*)(void*)>(image + 0x11c8b80)(&input); }
        __except (EXCEPTION_EXECUTE_HANDLER) { if (!error) error = GetExceptionCode(); } }
    return error;
}
DWORD toggle_row(void* pane, bool selected) {
    __try { reinterpret_cast<void(*)(void*, bool)>(image + 0x677f00)(pane, selected); }
    __except (EXCEPTION_EXECUTE_HANDLER) { return GetExceptionCode(); } return 0;
}
DWORD set_slider(void* pane, int value) {
    __try { reinterpret_cast<void(*)(void*, int, bool)>(image + 0x7c4070)(pane, value, true); }
    __except (EXCEPTION_EXECUTE_HANDLER) { return GetExceptionCode(); } return 0;
}
DWORD set_checkbox(void* pane, bool checked) {
    __try { reinterpret_cast<void(*)(void*, bool)>(image + 0x6a8a80)(pane, checked); }
    __except (EXCEPTION_EXECUTE_HANDLER) { return GetExceptionCode(); } return 0;
}
void* pane(const std::string& id) {
    auto& result = panes[id];
    if (!result) check(string_call(0x825e50, panel, id.c_str(), &result), "Pane lookup " + id);
    require(result != nullptr, "Pane missing: " + id); return result;
}
void* native_pane(void* window, const std::string& id) {
    void* result = nullptr; check(string_call(0x825e50, window, id.c_str(), &result), "Native app pane " + id);
    require(result, "Native app pane missing: " + id); return result;
}
void native_shown(void* target, bool value) {
    uint8_t current = 0; require(read(target, 0x2b4, current) && current <= 1 && read(target, 0x69, current) && current <= 1,
        "Native app pane visibility differs");
    static_cast<unsigned char*>(target)[0x2b4] = uint8_t(value);
    static_cast<unsigned char*>(target)[0x69] = uint8_t(value);
}
void label(const std::string& id, const std::string& value) {
    if (auto found = labels.find(id); found != labels.end() && found->second == value) return;
    check(text_label(pane(id), value.c_str()), "Pane text " + id);
    labels[id] = value;
}
void disabled(const std::string& id, bool value) { check(disable(pane(id), value), "Pane disabled " + id); }
void shown(const std::string& id, bool value) { native_shown(pane(id), value); }
void button_shown(const std::string& id, bool value) { shown(id, value); shown(id + "_label", value); }
void material(const std::string& id, const std::string& value) {
    const auto key = "#" + id;
    if (auto found = labels.find(key); found != labels.end() && found->second == value) return;
    check(string_call(0x779ab0, pane(id), value.c_str()), "Pane material " + id);
    labels[key] = value;
}
void set_open(bool value) {
    require(panel != nullptr, "Mods window is not registered in the current mode");
    check(show(panel, value), "Window visibility"); panel_open = value; dirty = true; revealed = {};
}
Plugin* plugin_of(const std::string& id) {
    for (const auto& plugin : runtime->plugins()) if (plugin->manifest.id == id) return plugin.get();
    return nullptr;
}
Plugin* selection() { return plugin_of(selected); }
const mods_window::Page* page_of(const std::string& id) {
    for (const auto& page : layout.pages) if (page.mod == id) return &page;
    return nullptr;
}
// A field of mod.json that the Framework does not check. A wrong type counts as missing.
std::string manifest_text(const Plugin& plugin, const char* field) {
    const auto found = plugin.manifest.source.find(field);
    return found != plugin.manifest.source.end() && found->is_string() ? found->get<std::string>() : std::string();
}
Json describe_mods() {
    Json result = Json::array();
    for (const auto& plugin : runtime->plugins()) {
        Json settings = Json::array();
        for (const auto& key : plugin->config_order) {
            auto schema = plugin->config_schema.at(key);
            for (const char* field : {"label", "description", "group"}) if (schema.contains(field) && !schema[field].is_string()) schema.erase(field);
            settings.push_back({{"key", key}, {"schema", std::move(schema)}});
        }
        result.push_back({{"id", plugin->manifest.id}, {"settings", std::move(settings)}});
    }
    return result;
}
// The name of an icon material of the game, such as "icon-path".
bool game_icon(const std::string& name) {
    if (name.empty() || name.size() > 64 || name.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-") != std::string::npos) return false;
    const auto exists = reinterpret_cast<int(*)(const char*)>(GetProcAddress(GetModuleHandleW(L"libphysfs.dll"), "PHYSFS_exists"));
    require(exists != nullptr, "PHYSFS_exists is missing");
    return exists(("materials/" + name + ".mat").c_str()) != 0;
}
// A mod names its picture or an icon of the game in mod.json. Without a name, the picture of its app or assets/icon.png is used. Empty without a picture.
std::string mod_icon(const Plugin& plugin) {
    const auto key = "icon:" + plugin.manifest.id;
    const auto app = apps.find(plugin.manifest.id);
    const bool has_app = app != apps.end() && app->second.owner == &plugin && !app->second.image_path.empty();
    auto path = manifest_text(plugin, "icon");
    if (path.empty() && has_app) path = app->second.image_path;
    if (path.empty() && fs::exists(plugin.directory / "assets/icon.png")) path = "assets/icon.png";
    if (path.empty()) return path;
    static std::map<std::string, std::pair<std::string, std::string>> ready;
    if (auto& [known, material] = ready[key]; known != path) {
        known = path; material.clear();
        try {
            native_mount();
            material = game_icon(path) ? path : native_app::icon_kind(path) == native_app::IconKind::cache ? native_image(plugin.manifest.id, path)
                : cached_png(plugin.manifest.id, path, confined(plugin.directory, fs::u8path(path)), "");
        } catch (const std::exception& error) { runtime->log(plugin.manifest.id, "warn", "Picture for the Mods window is not usable: " + path + ": " + error.what()); }
    }
    return ready[key].second;
}
// A mod without a picture shows the first letter of its name.
void show_icon(const std::string& id, const Plugin* plugin) {
    const auto image = plugin ? mod_icon(*plugin) : std::string("mt2fw_desktop_mods");
    material(id, image.empty() ? "ButtonBackground" : image);
    std::string letter;
    if (image.empty()) {
        // The names of many mods start with the name of the game.
        auto name = plugin->manifest.name; size_t size = 1;
        if (name.starts_with("MT2 ") && name.size() > 4) name.erase(0, 4);
        while (size < name.size() && (static_cast<unsigned char>(name[size]) & 0xc0) == 0x80) ++size;
        letter = name.substr(0, size); if (letter.size() == 1 && letter[0] >= 'a' && letter[0] <= 'z') letter[0] -= 'a' - 'A';
    }
    label(id + "_letter", letter);
}
// Shows a value in its control. False while the game has not built the control yet.
bool put(const mods_window::Control& control, const Json& value) {
    using mods_window::Kind;
    if (control.kind == Kind::choice) {
        for (size_t i = 0; i < control.schema.at("options").size(); ++i)
            check(toggle_row(pane(control.id + "_o" + std::to_string(i)), control.schema["options"][i] == value), "Setting choice " + control.key);
        return true;
    }
    if (control.kind == Kind::stepper) { label(control.id + "_value", mods_window::option_text(value)); return true; }
    void* target = pane(control.id);
    if (control.kind == Kind::check) { check(set_checkbox(target, value.get<bool>()), "Setting checkbox " + control.key); return true; }
    if (control.kind == Kind::slider) {
        int parts = 0; float scale = 0;
        require(read(target, 0x2d8, parts) && read(target, 0x408, scale), "Setting slider unreadable: " + control.key);
        if (parts < 1 || !(scale > 0)) return false;
        check(set_slider(target, int(std::lround(value.get<double>() * scale))), "Setting slider " + control.key);
        return true;
    }
    check(string_call(0x7f9b70, target, mods_window::option_text(value).c_str()), "Setting text " + control.key);
    return true;
}
// Reads a control that the player can change directly, or nothing while a text is typed or is not a value.
std::optional<Json> take(const mods_window::Control& control) {
    using mods_window::Kind;
    void* target = pane(control.id);
    if (control.kind == Kind::check) {
        uint8_t state = 0; require(read(target, 0x346, state) && state <= 1, "Setting checkbox unreadable: " + control.key);
        return Json(state != 0);
    }
    if (control.kind == Kind::slider) {
        int value = 0; float scale = 0;
        require(read(target, 0x4d0, value) && read(target, 0x408, scale) && scale > 0, "Setting slider unreadable: " + control.key);
        return Json(double(value) / double(scale));
    }
    uint8_t focused = 0; std::string value;
    require(read(target, 0x584, focused) && text(static_cast<unsigned char*>(target) + 0x2d0, value), "Setting text unreadable: " + control.key);
    if (focused) return std::nullopt;
    return Json(value);
}
bool dragged(const mods_window::Control& control) {
    if (control.kind != mods_window::Kind::slider) return false;
    uint8_t pressed = 0, moved = 0;
    require(read(pane(control.id), 0x4d6, pressed) && read(pane(control.id), 0x4d7, moved), "Setting slider unreadable: " + control.key);
    return pressed || moved;
}
void change(Plugin& plugin, const mods_window::Control& control, const Json& value) {
    if (plugin.config.at(control.key) == value) return;
    try { runtime->request(plugin, "config.set", {{"key", control.key}, {"value", value}}); }
    catch (const std::exception& error) { runtime->log(plugin.manifest.id, "error", "Setting " + control.key + " was not changed: " + error.what()); }
    dirty = true;
}
// Carries the player's changes into the settings and the mod's own changes into the controls.
void sync_settings(Plugin& plugin, const mods_window::Page& page) {
    using mods_window::Kind;
    const auto now = std::chrono::steady_clock::now();
    for (const auto& control : page.controls) {
        const Json value = plugin.config.at(control.key); auto& live = live_controls[control.id];
        const bool direct = control.kind != Kind::choice && control.kind != Kind::stepper;
        if (live.value != value && !live.waiting) {
            if (!put(control, value)) continue;
            live.value = value; live.settle = false;
            if (direct) if (auto current = take(control)) live.read = *current;
            continue;
        }
        if (!direct) continue;
        if (auto current = take(control); current && *current != live.read) { live.read = *current; live.waiting = *current; }
        // A dragged slider changes in every frame. Each change writes the settings file, so ten in a second are enough.
        if (live.waiting && now - live.written >= std::chrono::milliseconds(100)) {
            const auto wanted = control.kind == Kind::check ? live.waiting
                : control.kind == Kind::slider ? std::optional<Json>(mods_window::snap(control, live.waiting->get<double>()))
                : mods_window::typed(control, live.waiting->get<std::string>());
            live.waiting.reset(); live.written = now; live.settle = true;
            if (wanted) change(plugin, control, *wanted);
            live.value = plugin.config.at(control.key);
        }
        // The control shows the value the setting really has, for example the nearest step.
        if (live.settle && !live.waiting && !dragged(control) && put(control, live.value)) {
            live.settle = false; if (auto current = take(control)) live.read = *current;
        }
    }
}
// The settings of a mod appear one after the other.
void reveal() {
    const auto* page = page_of(selected); if (!page || page->rows.empty()) return;
    const auto now = std::chrono::steady_clock::now();
    if (revealed == std::chrono::steady_clock::time_point{}) {
        revealed = now; revealed_rows = 0;
        for (const auto& row : page->rows) for (const auto& id : row) shown(id, false);
    }
    const auto due = size_t((now - revealed) / std::chrono::milliseconds(22)) + 1;
    for (; revealed_rows < page->rows.size() && revealed_rows < due; ++revealed_rows) for (const auto& id : page->rows[revealed_rows]) shown(id, true);
}
bool changed_settings(const Plugin& plugin) {
    for (const auto& [key, schema] : plugin.config_schema.items()) if (plugin.config.at(key) != schema.at("default")) return true;
    return false;
}
// Mods for single player switch themselves off in a co-op session. The ones that never ask keep running.
bool paused(const Plugin& plugin) {
    return plugin.active && plugin.world_refused && plugin.manifest.multiplayer == "singleplayer" && mode_index == 3 && shared_world && shared_world();
}
std::string mod_state(const Plugin& plugin) {
    const bool wanted = runtime->enabled(plugin.manifest.id);
    if (wanted != plugin.active && !plugin.error.empty()) return tr("Did not start", "Nicht gestartet");
    if (wanted != plugin.active) return wanted ? tr("On after a restart", "An nach einem Neustart") : tr("Off after a restart", "Aus nach einem Neustart");
    if (paused(plugin)) return tr("Paused in co-op", "Pausiert im Koop");
    return plugin.active ? tr("On", "An") : tr("Off", "Aus");
}
void refresh() {
    if (!selection() && !layout.pages.empty()) { selected = layout.pages.front().mod; revealed = {}; }
    bool restart = false;
    for (size_t i = 0; i < layout.pages.size(); ++i) {
        auto* plugin = plugin_of(layout.pages[i].mod); require(plugin, "A listed mod is missing: " + layout.pages[i].mod);
        const auto number = std::to_string(i); const bool wanted = runtime->enabled(plugin->manifest.id);
        label("name" + number, plugin->manifest.name); label("state" + number, mod_state(*plugin));
        show_icon("icon" + number, plugin);
        const bool failed = wanted != plugin->active && !plugin->error.empty();
        material("lamp" + number, failed ? "RedButtonBackground" : wanted != plugin->active ? "ButtonBackgroundActive" : plugin->active && !paused(*plugin) ? "GreenButtonBackground" : "Grey");
        check(toggle_row(pane("mod" + number), plugin->manifest.id == selected), "Selected mod row " + number);
        if (!switches.contains(number) || switches[number] != wanted) { check(set_checkbox(pane("on" + number), wanted), "Mod switch " + number); switches[number] = wanted; }
        if (wanted != plugin->active && !failed) restart = true;
    }
    label("tools_label", tr("Developer tools", "Entwicklerwerkzeuge"));
    auto* plugin = selection(); const auto* page = plugin ? page_of(selected) : nullptr;
    for (size_t i = 0; i < layout.pages.size(); ++i) if (!layout.pages[i].rows.empty()) shown("page" + std::to_string(i), &layout.pages[i] == page);
    label("name", plugin ? plugin->manifest.name : tr("No mods installed", "Keine Mods installiert"));
    label("version", plugin ? tr("Version ", "Version ") + plugin->manifest.version : "");
    label("description", !plugin ? tr("Install a mod with Vortex, then start the game again.", "Installiere eine Mod mit Vortex und starte das Spiel neu.")
        : manifest_text(*plugin, "description").substr(0, 512));
    show_icon("detail_icon", plugin);
    const bool settings = page && !page->rows.empty();
    label("empty", tr("This mod has no settings.", "Diese Mod hat keine Einstellungen.")); shown("empty", plugin && !settings);
    label("reset_label", tr("Reset to defaults", "Zurücksetzen")); button_shown("reset", settings && changed_settings(*plugin));
    label("reload_label", tr("Reload Lua", "Lua neu laden")); button_shown("reload", plugin && !plugin->manifest.needs_restart()); disabled("reload", !pending_reload.empty());
    const auto app = apps.find(selected);
    const bool can_open = plugin && plugin->active && app != apps.end() && app->second.owner == plugin;
    label("open_app_label", tr("Open", "Öffnen")); button_shown("open_app", can_open);
    label("notice", !notice.empty() ? notice : plugin && !plugin->error.empty() ? plugin->error.substr(0, 200)
        : restart ? tr("Restart the game to apply the change.", "Starte das Spiel neu, um die Änderung zu übernehmen.") : "");
    for (const auto& [id, value] : layout.texts) label(id, value);
    dirty = false; refreshed = std::chrono::steady_clock::now();
}
void set_mod(const std::string& id, bool enabled) {
    auto* plugin = plugin_of(id); require(plugin, "The mod is not installed: " + id);
    require(runtime->set_enabled(id, enabled), "Mod activation setting was rejected");
    if (enabled && !plugin->active && !plugin->manifest.needs_restart() && pending_reload.empty()) pending_reload = id;
    dirty = true;
}
void read_switches() {
    for (size_t i = 0; i < layout.pages.size(); ++i) {
        const auto number = std::to_string(i); uint8_t state = 0; const auto known = switches.find(number);
        if (known == switches.end()) continue;
        require(read(pane("on" + number), 0x346, state) && state <= 1, "Mod switch unreadable");
        if (known->second == (state != 0)) continue;
        known->second = state != 0; notice.clear();
        try { set_mod(layout.pages[i].mod, state != 0); } catch (const std::exception& error) { log_error(error.what()); }
    }
}
void forget_window() { panel = nullptr; panel_open = false; panes.clear(); labels.clear(); live_controls.clear(); switches.clear(); revealed = {}; dirty = true; }
// The game's own question about a crash. Our report goes out together with that of the game, and only when the player could read it.
bool crash_checked = false, crash_readable = false;
void crash_frame(const native::WorldStatus& world) {
    const auto& report = problem_reports::crash();
    if (!world.crash_report_active || report.is_null()) return;
    void* game = nullptr; void* active = nullptr; uint8_t uploading = 0;
    require(read(reinterpret_cast<void*>(image), 0x13eb8f0, game) && read(game, 0x28, active) && read(active, 0x20, uploading), "Crash question is unreadable");
    if (!crash_checked) {
        crash_checked = true;
        void* window = nullptr; void* target = nullptr;
        check(window_lookup(&window, "CrashReport"), "Crash window lookup"); require(window, "The crash window is missing");
        check(string_call(0x825e50, window, report_window::crash_pane, &target), "Crash report pane lookup");
        crash_readable = target != nullptr;
        // The report about the crash names the noted problem as well.
        if (crash_readable) problem_reports::answered();
        else log_error("The game opened its crash window without our report, so ours is not sent");
    }
    if (crash_readable && uploading == 1) { problem_reports::send(report); crash_readable = false; }
}
// Asks once about a session that a mod ended because of a problem.
report_window::Window question;
void* question_mode = nullptr;
bool question_done = false;
problem_reports::State question_state = problem_reports::State::idle;
void* question_panel() {
    void* result = nullptr; check(window_lookup(&result, question.name.c_str()), "Report window lookup"); return result;
}
void question_frame() {
    using problem_reports::State;
    if (question_done) return;
    if (!question_mode) {
        if (problem_reports::aborted().is_null()) return;
        // A window that cannot open is not tried again in this session.
        question_done = true;
        question = report_window::question(problem_reports::aborted(), problem_reports::aborted_by(), german);
        native_mount(); native_file(profile / "cache/framework-native" / (question.name + ".win"), question.source);
        check(string_call(0xbca950, static_cast<unsigned char*>(mode) + 0x40, ("mt2fw_native/" + question.name + ".win").c_str()), "Report window append");
        auto* window = question_panel(); require(window, "The report window was not registered");
        check(text_label(native_pane(window, "keep_label"), tr("Don't Send", "Nicht senden")), "Report button text");
        check(text_label(native_pane(window, "send_label"), tr("Send", "Senden")), "Report button text");
        check(show(window, true), "Report window visibility");
        question_mode = mode; question_done = false; return;
    }
    if (question_mode != mode) { question_done = true; return; }
    const auto state = problem_reports::state();
    if (state == question_state) return;
    question_state = state;
    auto* window = question_panel(); require(window, "The report window is missing");
    const char* words = state == State::sending ? tr("Sending...", "Wird gesendet...") : state == State::sent ? tr("Report sent. Thank you!", "Bericht gesendet. Danke!") :
        tr("The report could not be sent.", "Der Bericht konnte nicht gesendet werden.");
    check(text_label(native_pane(window, "status"), words), "Report status text");
    const bool again = state == State::failed;
    native_shown(native_pane(window, "send"), again); native_shown(native_pane(window, "send_label"), again);
    check(text_label(native_pane(window, "keep_label"), tr("Close", "Schließen")), "Report button text");
    if (state == State::sent) problem_reports::answered();
}
void answer(bool send) {
    require(question_mode == mode, "The report window belongs to another screen");
    if (send) { problem_reports::send(problem_reports::aborted()); return; }
    if (problem_reports::state() != problem_reports::State::sending) problem_reports::answered();
    auto* window = question_panel(); require(window, "The report window is missing");
    check(show(window, false), "Report window visibility"); question_done = true;
}
// Builds the window for the installed mods and their settings, or finds it again.
void prepare_window() {
    const auto mods = describe_mods(); const auto inputs = mods.dump();
    if (inputs != layout_inputs) {
        const bool open = panel_open;
        if (panel) check(show(panel, false), "Hide the previous Mods window");
        forget_window(); layout = mods_window::build(mods); layout_inputs = inputs; append_attempted = false; toggle_pending = open;
        native_mount(); native_file(profile / "cache/framework-native" / (layout.name + ".win"), layout.source);
    }
    void* current = nullptr; check(window_lookup(&current, layout.name.c_str()), "Window registry lookup");
    if (current != panel) { forget_window(); panel = current; }
    if (panel) return;
    require(!append_attempted, "Mods window append already attempted; no replay"); append_attempted = true;
    check(string_call(0xbca950, static_cast<unsigned char*>(mode) + (mode_index == 2 ? 0x40 : 0x98), ("mt2fw_native/" + layout.name + ".win").c_str()), "Native Mods window append");
    check(window_lookup(&panel, layout.name.c_str()), "New window registry lookup"); require(panel != nullptr, "Native Mods window registration was not acknowledged");
    set_open(false);
}
void invoke(const std::string& value) {
    require(thread && thread == GetCurrentThreadId(), "Command is outside the bound game thread");
    ++commands; last_command = value; notice.clear(); dirty = true;
    std::istringstream words(value); std::string name, id; int number = 0; words >> name;
    if (name == "MT2FWReportSend" || name == "MT2FWReportKeep") { answer(name == "MT2FWReportSend"); return; }
    if (name == "MT2FWOpen") { if (window_error.empty()) set_open(true); else details("", true); return; }
    require(mode && panel && panel_open, "Command requires a visible Mods window");
    if (name == "MT2FWTools") { set_open(false); details("", true); return; }
    if (name == "MT2FWPick") {
        require(words >> number && number >= 0 && size_t(number) < layout.pages.size(), "Selected mod row is empty");
        if (selected != layout.pages[number].mod) { selected = layout.pages[number].mod; revealed = {}; }
        return;
    }
    auto* plugin = selection(); require(plugin != nullptr, "No selected mod");
    const auto* page = page_of(selected); require(page, "The selected mod has no page");
    if (name == "MT2FWApp") {
        auto app = apps.find(selected);
        require(plugin->active && app != apps.end() && app->second.owner == plugin, "Selected mod has no active app");
        app->second.request.active = true;
        app->second.request.launch(); set_open(false);
    } else if (name == "MT2FWReload") {
        require(!plugin->manifest.needs_restart(), "This mod requires a restart");
        require(pending_reload.empty(), "A Lua reload is already pending");
        pending_reload = selected;
    } else if (name == "MT2FWReset") {
        for (const auto& control : page->controls) change(*plugin, control, control.schema.at("default"));
    } else if (name == "MT2FWChoice" || name == "MT2FWStep") {
        require(bool(words >> id >> number), "Setting command is incomplete: " + value);
        const auto control = std::find_if(page->controls.begin(), page->controls.end(), [&](const auto& item) { return item.id == id; });
        require(control != page->controls.end() && control->schema.contains("options"), "Setting command has no setting: " + value);
        const auto& options = control->schema["options"]; const int count = int(options.size());
        if (name == "MT2FWStep") {
            const auto current = std::find(options.begin(), options.end(), plugin->config.at(control->key));
            number = ((current == options.end() ? 0 : int(current - options.begin())) + (number < 0 ? count - 1 : 1)) % count;
        }
        require(number >= 0 && number < count, "Setting option is out of range: " + value);
        change(*plugin, *control, options[number]);
    } else throw std::runtime_error("Unknown Mods command: " + value);
}
std::string resource(HMODULE module, int id) {
    auto item = FindResourceW(module, MAKEINTRESOURCEW(id), MAKEINTRESOURCEW(10));
    require(item != nullptr, "Embedded UI resource missing: " + std::to_string(id));
    auto size = SizeofResource(module, item); auto loaded = LoadResource(module, item);
    auto data = loaded ? LockResource(loaded) : nullptr;
    require(data && size && size <= 512 * 1024, "Embedded UI resource invalid: " + std::to_string(id));
    return {static_cast<const char*>(data), size};
}
void mount_assets() {
    HMODULE module = nullptr;
    require(GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
        reinterpret_cast<LPCWSTR>(&mount_assets), &module) != 0, "Framework module identity unavailable");
    std::map<std::string, std::string> files{{"mods.png", resource(module, 201)}, {"entry.win", resource(module, desktop_entry_resource)},
        {"materials/mt2fw_desktop_mods.mat", resource(module, 204)}};
    std::string identity; for (const auto& [name, bytes] : files) identity += name + digest(bytes);
    auto root = profile / "cache/framework-ui" / digest(identity);
    for (const auto& [name, bytes] : files) {
        auto path = confined(root, name);
        if (fs::exists(path)) require(file_digest(path) == digest(bytes), "Cached UI resource differs: " + name);
        else {
            fs::create_directories(path.parent_path()); std::ofstream stream(path, std::ios::binary);
            stream.write(bytes.data(), bytes.size()); stream.close(); require(bool(stream), "Cached UI write failed: " + name);
        }
    }
    auto physfs = GetModuleHandleW(L"libphysfs.dll");
    auto mount = reinterpret_cast<int(*)(const char*, const char*, int)>(GetProcAddress(physfs, "PHYSFS_mount"));
    auto real = reinterpret_cast<const char*(*)(const char*)>(GetProcAddress(physfs, "PHYSFS_getRealDir"));
    require(mount && real, "Native resource mount functions unavailable");
    require(mount(path_text(root).c_str(), "mt2fw_ui", 1) && real("mt2fw_ui/entry.win") && real("mt2fw_ui/mods.png"), "Native Mods UI mount acknowledgement failed");
    require(mount(path_text(root / "materials").c_str(), "materials", 1) && real("materials/mt2fw_desktop_mods.mat"), "Native Mods material mount acknowledgement failed");
    assets_ready = true;
}
DWORD delete_record(void* record) {
    __try { reinterpret_cast<void(*)(void*)>(image + 0xc07bc0)(record); }
    __except (EXCEPTION_EXECUTE_HANDLER) { return GetExceptionCode(); } return 0;
}
DWORD make_icon(void* desktop, void** output, void** record, bool* handed_off,
                const char* entry_path = "mt2fw_ui/entry.win", const float* initial_position = nullptr) {
    String filename{}; RecordStorage file{}, source{};
    bool named = false, opened = false, parsed = false; DWORD error = 0;
    __try {
        *record = reinterpret_cast<void*(*)(void*)>(image + 0xd9aa80)(nullptr);
        if (!*record) return ERROR_NOT_ENOUGH_MEMORY;
        int shell = 6; std::memcpy(static_cast<unsigned char*>(*record) + 0x38, &shell, sizeof(shell));
        float width = 0; std::memcpy(&width, static_cast<unsigned char*>(desktop) + 0x138, sizeof(width));
        float position[2] = {width > 120 ? width - 120 : 20, 180};
        if (initial_position) std::memcpy(position, initial_position, sizeof(position));
        else if (position_valid && position_owner == desktop) std::memcpy(position, retained_position.data(), sizeof(position));
        std::memcpy(static_cast<unsigned char*>(*record) + 0x3c, position, sizeof(position));
        reinterpret_cast<void(*)(void*, const char*)>(image + 0x4a3580)(&filename, entry_path); named = true;
        reinterpret_cast<void(*)(void*, const void*, int)>(image + 0x967d60)(&file, &filename, 0); opened = true;
        reinterpret_cast<void(*)(void*)>(image + 0x96f9e0)(&source); parsed = true;
        if (!reinterpret_cast<bool(*)(void*, void*)>(image + 0x966f10)(&file, &source)) error = ERROR_INVALID_DATA;
        else { *handed_off = true; *output = reinterpret_cast<void*(*)(void*, void*, void*)>(image + 0x6048d0)(desktop, &source, *record); }
    } __except (EXCEPTION_EXECUTE_HANDLER) { error = GetExceptionCode(); }
    if (parsed) { __try { reinterpret_cast<void(*)(void*)>(image + 0x9708c0)(&source); } __except (EXCEPTION_EXECUTE_HANDLER) { if (!error) error = GetExceptionCode(); } }
    if (opened) { __try { reinterpret_cast<void(*)(void*)>(image + 0x96b2d0)(&file); } __except (EXCEPTION_EXECUTE_HANDLER) { if (!error) error = GetExceptionCode(); } }
    if (named) { __try { reinterpret_cast<void(*)(void*)>(image + 0x11c8b80)(&filename); } __except (EXCEPTION_EXECUTE_HANDLER) { if (!error) error = GetExceptionCode(); } }
    return error;
}
DWORD icon_layout(void* desktop, void* icon, bool place = true) {
    __try {
        if (place) reinterpret_cast<void(*)(void*, void*)>(image + 0x605160)(desktop, icon);
        reinterpret_cast<void(*)(void*)>(image + 0x822920)(desktop);
    }
    __except (EXCEPTION_EXECUTE_HANDLER) { return GetExceptionCode(); } return 0;
}
DWORD icon_text_key(void* pane, const void* key) {
    __try { reinterpret_cast<void(*)(void*, const void*)>(image + 0x7fcb80)(pane, key); }
    __except (EXCEPTION_EXECUTE_HANDLER) { return GetExceptionCode(); } return 0;
}
bool icon_identity(void* icon, const Binding& binding) {
    uintptr_t vtable = 0; void* record = nullptr; void* array = nullptr; int count = 0;
    if (!read(icon, 0, vtable) || vtable != image + 0x17019f0 || !read(icon, 0x318, record) || record != binding.record ||
        !read(binding.desktop, 0x4f0, array) || !read(binding.desktop, 0x4f8, count) || count < 1 || count > 4096 || !readable(array, size_t(count) * sizeof(void*))) return false;
    for (int index = 0; index < count; ++index) { void* candidate = nullptr; if (!read(array, size_t(index) * sizeof(void*), candidate)) return false; if (candidate == icon) return true; }
    return false;
}
void* entry(bool title) {
    void* icon = nullptr;
    check(string_call(0x81e6c0, current_desktop, "mt2fw_mods_entry", &icon), "Desktop entry lookup");
    if (!icon) for (const auto& [candidate, binding] : icons) if (binding.desktop == current_desktop && binding.app_owner.empty()) {
        require(icon == nullptr, "Multiple Mods icons in the current Desktop"); icon = candidate;
    }
    if (!icon && title) {
        require(!icon_attempted, "Desktop icon creation already attempted; no replay"); icon_attempted = true;
        void* record = nullptr; bool handed_off = false;
        auto error = make_icon(current_desktop, &icon, &record, &handed_off);
        if (icon) icons.emplace(icon, Binding{current_desktop, record});
        if (error || !icon) {
            if (record && !handed_off) { auto cleanup = delete_record(record); if (cleanup) log_error("Unbound icon record cleanup failed: " + std::to_string(cleanup)); }
            if (record && handed_off && !icon) log_error("Icon creation failed after record handoff; ownership unknown, record retained; no replay");
            check(error, "Desktop icon creation"); throw std::runtime_error("Native Desktop returned no Mods icon; no replay");
        }
        require(icon_identity(icon, icons.at(icon)), "New Desktop icon identity differs");
        void* picture = nullptr; void* title_pane = nullptr; void* begin = nullptr; void* end = nullptr;
        require(read(icon, 0x3c0, picture) && picture && read(icon, 0x3c8, title_pane) && title_pane &&
            read(icon, 0x3a0, begin) && read(icon, 0x3a8, end) && begin == end, "Desktop icon presentation links differ");
        check(string_call(0x11cb680, static_cast<unsigned char*>(icon) + 0x360, "Mods"), "Icon name");
        check(string_call(0x11cb680, static_cast<unsigned char*>(icon) + 0x380, "Mods"), "Icon display name");
        check(icon_text_key(title_pane, static_cast<unsigned char*>(icon) + 0x380), "Icon text key");
        check(string_call(0x779ab0, picture, "mt2fw_desktop_mods"), "Icon material");
        check(icon_layout(current_desktop, icon), "Native icon placement");
        runtime->log("framework", "info", "Mods app registered on the native game Desktop");
    }
    if (icon) require(icons.contains(icon) && icon_identity(icon, icons.at(icon)), "Desktop entry owner/class/record differs");
    return icon;
}
bool entry_visible(void* icon, bool title) {
    uint8_t shown = 0, dragging = 0; void* parent = nullptr; void* window = nullptr;
    require(read(current_desktop, 0x45f, shown), "Desktop visibility unreadable");
    if (!icon) return false;
    require(read(icon, 0x278, parent) && read(icon, 0x280, window) && read(icon, 0x358, dragging), "Desktop entry ancestry unreadable");
    return title && shown && !dragging && parent == current_desktop && window == current_desktop;
}
void launch(void* icon) {
    auto found = icons.find(icon);
    if (found == icons.end()) { original_launch(icon); return; }
    try {
        require(GetCurrentThreadId() == thread && icon_identity(icon, found->second) && found->second.desktop == current_desktop && entry_visible(icon, mode_index == 2), "Mods icon launch requires the current visible Desktop");
        if (found->second.app_owner.empty()) invoke("MT2FWOpen");
        else {
            auto app = apps.find(found->second.app_owner);
            require(app != apps.end() && app->second.owner == found->second.plugin &&
                app->second.icon == icon && app->second.desktop && app->second.icon_error.empty(),
                "Desktop app registration is no longer active");
            bool active = false;
            for (const auto& plugin : runtime->plugins()) if (plugin.get() == app->second.owner && plugin->active) active = true;
            require(active, "Desktop app mod is inactive");
            if (panel_open) set_open(false);
            app->second.request.active = true;
            app->second.request.launch();
            ++app->second.launches;
        }
    } catch (const std::exception& error) { log_error(error.what()); }
}
void destroy(void* icon) {
    void* record = nullptr;
    if (auto found = icons.find(icon); found != icons.end()) {
        record = found->second.record;
        if (found->second.app_owner.empty()) {
            if (read(record, 0x3c, retained_position)) { position_owner = found->second.desktop; position_valid = true; }
            else log_error("Desktop icon position could not be retained");
            if (found->second.desktop == current_desktop) icon_attempted = false;
        } else if (auto app = apps.find(found->second.app_owner); app != apps.end() && app->second.icon == icon) {
            app->second.position_valid = read(record, 0x3c, app->second.position);
            if (!app->second.position_valid) log_error("Desktop app position could not be retained: " + found->second.app_owner);
            app->second.icon = nullptr; app->second.attempted_desktop = nullptr;
            app->second.icon_confirmed = false; app->second.icon_visible = false;
        }
        icons.erase(found);
    }
    original_destroy(icon);
    if (record) { auto error = delete_record(record); if (error) log_error("Desktop icon record cleanup failed: " + std::to_string(error)); }
}
void sync_app_icons(bool title) {
    size_t slot = 0;
    for (auto& [owner, app] : apps) {
        app.icon_visible.reset();
        bool active = false;
        for (const auto& plugin : runtime->plugins()) if (plugin.get() == app.owner && plugin->active) active = true;
        if (!active) app.request.retire();
        else app.request.active = true;
        if (!app.icon_error.empty()) continue;
        try {
            uint8_t desktop_shown = 0;
            require(read(current_desktop, 0x45f, desktop_shown), "Desktop app visibility unreadable");
            const bool shown = active && app.desktop && title && desktop_shown;
            auto binding = icons.find(app.icon);
            bool current = binding != icons.end() && binding->second.desktop == current_desktop;
            const bool created = shown && !current;
            if (!shown) {
                if (current) { require(icon_identity(app.icon, binding->second), "Desktop app retirement identity differs"); native_shown(app.icon, false); }
                app.icon_visible = false;
                continue;
            }
            if (!current) {
                require(app.attempted_desktop != current_desktop, "Desktop app creation already attempted; no replay");
                native_mount();
                auto module = GetModuleHandleW(L"MT2Framework.dll");
                auto bytes = native_app::icon_template(resource(module, desktop_entry_resource), digest(owner));
                auto filename = "app-" + digest(bytes) + ".win";
                native_file(profile / "cache/framework-native" / filename, bytes);
                const auto path = "mt2fw_native/" + filename;
                std::array<float, 2> position = app.position;
                if (!app.position_valid) {
                    float width = 0;
                    require(read(current_desktop, 0x138, width), "Desktop app placement width unreadable");
                    position = {(std::max)(20.0f, width - 240.0f - 120.0f * float(slot % 4)), 180.0f + 100.0f * float(slot / 4)};
                }
                app.attempted_desktop = current_desktop;
                void* icon = nullptr; void* record = nullptr; bool handed_off = false;
                const auto error = make_icon(current_desktop, &icon, &record, &handed_off, path.c_str(), position.data());
                if (icon) { app.icon = icon; icons.emplace(icon, Binding{current_desktop, record, owner, app.owner}); }
                if (error || !icon) {
                    if (record && !handed_off) { auto cleanup = delete_record(record); if (cleanup) log_error("Unbound app icon record cleanup failed: " + std::to_string(cleanup)); }
                    if (record && handed_off && !icon) log_error("App icon failed after record handoff; ownership unknown, record retained; no replay");
                    check(error, "Desktop app icon creation");
                    throw std::runtime_error("Native Desktop returned no app icon; no replay");
                }
                binding = icons.find(icon);
                app.presentation_dirty = true;
            }
            require(binding != icons.end() && icon_identity(app.icon, binding->second), "Desktop app icon identity differs");
            app.icon_confirmed = true;
            binding->second.plugin = app.owner;
            if (app.presentation_dirty) {
                void* picture = nullptr; void* label = nullptr;
                require(read(app.icon, 0x3c0, picture) && picture && read(app.icon, 0x3c8, label) && label,
                    "Desktop app presentation links differ");
                check(string_call(0x11cb680, static_cast<unsigned char*>(app.icon) + 0x360, app.title.c_str()), "Desktop app name");
                check(string_call(0x11cb680, static_cast<unsigned char*>(app.icon) + 0x380, app.title.c_str()), "Desktop app display name");
                check(icon_text_key(label, static_cast<unsigned char*>(app.icon) + 0x380), "Desktop app text key");
                auto material = app.image_path.empty() ? "mt2fw_desktop_mods" : app_icon_image(owner, app.image_path);
                check(string_call(0x779ab0, picture, material.c_str()), "Desktop app icon material");
                check(icon_layout(current_desktop, app.icon, created), "Native app icon placement");
                app.icon_material = material; app.presentation_dirty = false;
            }
            native_shown(app.icon, true);
            app.icon_visible = true;
            ++slot;
        } catch (const std::exception& error) {
            app.icon_error = error.what();
            auto binding = icons.find(app.icon);
            if (binding != icons.end() && binding->second.desktop == current_desktop) {
                try {
                    require(icon_identity(app.icon, binding->second), "Failed app icon retirement identity differs");
                    native_shown(app.icon, false); app.icon_visible = false;
                } catch (const std::exception& hide_error) { app.icon_error += "; hide failed: " + std::string(hide_error.what()); }
            }
            runtime->log(owner, "error", "Desktop app: " + app.icon_error);
        }
    }
}
DWORD activate_native(void* target, bool icon) {
    __try {
        if (icon) reinterpret_cast<void(*)(void*, void*, const void*)>(image + 0x610050)(target, nullptr, nullptr);
        else reinterpret_cast<void(*)(void*)>(image + 0x67b950)(target);
    } __except (EXCEPTION_EXECUTE_HANDLER) { return GetExceptionCode(); } return 0;
}
#include "native_app_close.inc"
#include "native_app_probe.inc"
struct alignas(8) MenuElement { String key; Literal label; };
static_assert(sizeof(MenuElement) == 0x58);
struct MenuArray { void* vtable; void* data; int count, capacity; };
DWORD menu_element(MenuElement* item, bool construct) {
    DWORD error = 0;
    __try {
        if (construct) {
            reinterpret_cast<void(*)(void*, const char*)>(image + 0x4a3580)(&item->key, "mt2fw_mods");
            reinterpret_cast<void(*)(void*, const char*)>(image + 0xa21c10)(&item->label, "Mods...");
        } else {
            reinterpret_cast<void(*)(void*)>(image + 0x11c8b80)(&item->label);
            reinterpret_cast<void(*)(void*)>(image + 0x11c8b80)(&item->key);
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) { error = GetExceptionCode(); }
    return error;
}
void menu_elements(void* menu, const void* source, float width) {
    void* owner = nullptr; void* start = nullptr;
    if (!runtime || !mode || GetCurrentThreadId() != thread || !read(menu, 0x280, owner) ||
        window_lookup(&start, "startmenu") || !start || owner != start) {
        original_elements(menu, source, width); return;
    }
    std::vector<MenuElement> elements;
    MenuArray array{}; size_t inserted = 0;
    try {
        require(read(source, 0, array) && array.count > 0 && array.count < 128 &&
            readable(array.data, size_t(array.count) * sizeof(MenuElement)), "Start menu element layout differs");
        inserted = size_t(array.count);
        for (int index = 0; index < array.count; ++index) {
            std::string key;
            require(text(static_cast<unsigned char*>(array.data) + index * sizeof(MenuElement), key), "Start menu key unreadable");
            if (key == "mt2fw_mods") { original_elements(menu, source, width); return; }
            if (key == "options") inserted = size_t(index);
        }
        elements.resize(size_t(array.count) + 1);
        std::memcpy(elements.data(), array.data, inserted * sizeof(MenuElement));
        std::memcpy(elements.data() + inserted + 1, static_cast<unsigned char*>(array.data) + inserted * sizeof(MenuElement),
            (size_t(array.count) - inserted) * sizeof(MenuElement));
        check(menu_element(&elements[inserted], true), "Start menu label construction");
    } catch (const std::exception& error) {
        log_error(error.what()); original_elements(menu, source, width); return;
    }
    // SetElements copies the borrowed elements into game-owned controls synchronously.
    array.data = elements.data(); ++array.count; array.capacity = array.count;
    original_elements(menu, &array, width);
    start_entry_registered = true;
    auto cleanup = menu_element(&elements[inserted], false);
    if (cleanup) log_error("Start menu label cleanup failed: " + std::to_string(cleanup));
}
void menu_select(void* receiver, const void* key) {
    std::string value; void* start = nullptr;
    if (!text(key, value) || value != "mt2fw_mods") { original_select(receiver, key); return; }
    try {
        require(GetCurrentThreadId() == thread && !window_lookup(&start, "startmenu") && start == receiver,
            "Mods menu item belongs to another window or thread");
        check(show(start, false), "Close start menu"); invoke("MT2FWOpen"); ++start_entry_launches;
    } catch (const std::exception& error) { log_error(error.what()); }
}
}

void configure(Runtime& owner, const fs::path& root, Details open_details, std::function<void()> change_language, VerifyBody verify_body, std::function<bool()> in_shared_world) {
    require(runtime == nullptr, "Desktop UI is already configured");
    require(bool(verify_body), "Desktop UI requires its native body ownership verifier");
    runtime = &owner; profile = root; details = std::move(open_details); language = std::move(change_language);
    verify_terminal_body = std::move(verify_body);
    shared_world = std::move(in_shared_world);
    image = reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));
}
// Two kinds of alert carry a free message in the game. The kind sets the icon, the colour and the sound.
constexpr int32_t alert_info = 0, alert_warning = 9;
using AlertTitle = void*(*)(void*, void*);
AlertTitle original_alert_title = nullptr;
// The game has a fixed title for each kind. The name of an alert is empty for these two kinds in the
// game itself, so it holds the title of a mod and is saved with the world.
void* alert_title(void* output, void* alert) {
    int32_t kind = -1; const char* name = nullptr; size_t size = 0;
    if (read(alert, 0x18, kind) && (kind == alert_info || kind == alert_warning) && read(alert, 0x88, name) && read(alert, 0x90, size) && size) {
        reinterpret_cast<void(*)(void*, const char*)>(image + 0xa21c10)(output, name);
        return output;
    }
    return original_alert_title(output, alert);
}
DWORD create_alert(int32_t kind, const char* message, void** output) {
    Literal input{}; bool constructed = false; DWORD error = 0;
    __try {
        reinterpret_cast<void(*)(void*, const char*)>(image + 0xa21c10)(&input, message); constructed = true;
        *output = reinterpret_cast<void*(*)(int32_t, const void*)>(image + 0x235e80)(kind, &input);
    } __except (EXCEPTION_EXECUTE_HANDLER) { error = GetExceptionCode(); }
    if (constructed) { __try { reinterpret_cast<void(*)(void*)>(image + 0x11c8b80)(&input); }
        __except (EXCEPTION_EXECUTE_HANDLER) { if (!error) error = GetExceptionCode(); } }
    return error;
}
DWORD show_alert(void* alert) {
    __try { reinterpret_cast<void(*)(void*)>(image + 0x237780)(alert); }
    __except (EXCEPTION_EXECUTE_HANDLER) { return GetExceptionCode(); } return 0;
}
// The alert manager of the game owns the alert from here on and deletes it when the player dismisses it.
Json alert(const Json& args) {
    const auto title = args.at("title").get<std::string>(), text = args.at("text").get<std::string>(), style = args.at("style").get<std::string>();
    require(!title.empty() && title.size() <= 64 && !text.empty() && text.size() <= 1024, "An alert needs a title of 1 to 64 bytes and a text of 1 to 1024 bytes");
    // The game looks up text in braces in its language files.
    require((title + text).find_first_of(std::string("{}\0", 3)) == std::string::npos, "Alert texts cannot contain braces");
    require(style == "info" || style == "warning", "Alert style must be info or warning");
    void* list = nullptr; void* manager = nullptr;
    require(mode_index == 3 && mode && read(reinterpret_cast<void*>(image), 0x13eb270, list) && list &&
        read(reinterpret_cast<void*>(image), 0x13eb390, manager) && manager, "Alerts need a loaded world");
    require(thread == GetCurrentThreadId(), "Alerts are outside the game thread");
    void* created = nullptr;
    check(create_alert(style == "info" ? alert_info : alert_warning, text.c_str(), &created), "Alert creation");
    require(created != nullptr, "The game created no alert");
    check(string_call(0x11cb680, static_cast<unsigned char*>(created) + 0x88, title.c_str()), "Alert title");
    check(show_alert(created), "Alert display");
    return true;
}
// Hides the rows of mods that stopped: their windows belong to the game and stay open.
void hide_stopped_rows() {
    for (auto& [name, control] : row_controls) {
        if (!control.pane) continue;
        bool active = false;
        for (const auto& plugin : runtime->plugins()) if (plugin->active && plugin->manifest.id == control.mod) active = true;
        if (active) continue;
        control.pane = nullptr; control.clicked = false;
        for (const auto& place : WindowRows::places()) {
            void* window = nullptr; check(window_lookup(&window, place.window), "Game window lookup");
            for (const auto& row : runtime->window_rows->rows(place.id, control.mod)) if (window && row.pane == name) {
                native_shown(native_pane(window, name), false);
                if (row.type == "button") native_shown(native_pane(window, name + "_label"), false);
            }
        }
    }
}
Json window_rows(const Json& args) {
    Json result{{"available", args.at("available")}, {"visible", false}, {"clicked", Json::array()}, {"checked", Json::object()}, {"uid", nullptr}};
    if (!args.at("available").get<bool>() || mode_index != 3 || !mode) return result;
    require(thread == GetCurrentThreadId(), "Window rows are outside the game thread");
    void* window = nullptr; check(window_lookup(&window, args.at("window").get<std::string>().c_str()), "Game window lookup");
    uint8_t open = 0;
    if (!window) return result;
    require(read(window, 0x45f, open) && open <= 1, "Game window visibility unreadable");
    if (!open) return result;
    // The window shows the first selected object.
    void* manager = nullptr; void* objects = nullptr; void* object = nullptr; int32_t count = 0; uintptr_t kind = 0; uint64_t uid = 0;
    require(read(reinterpret_cast<void*>(image), 0x13eb630, manager) && read(manager, 0, kind) && kind == image + 0x1726970 &&
        read(manager, 0x28, objects) && read(manager, 0x30, count), "Selection of the game differs");
    if (count < 1 || !read(objects, 0, object) || !read(object, 0, kind) || kind != image + args.at("object").get<uintptr_t>()) return result;
    require(read(object, 0x18, uid) && uid, "Selected object has no UID");
    result["visible"] = true; result["uid"] = std::to_string(uid);
    for (const auto& row : args.at("rows")) {
        const auto name = row.at("pane").get<std::string>(), value = row.at("text").get<std::string>();
        const bool button = row.at("type") == "button", shown = row.at("visible");
        void* target = native_pane(window, name); void* label = button ? native_pane(window, name + "_label") : target;
        auto& control = row_controls[name];
        uint8_t current = 0; require(read(target, 0x2b4, current) && current <= 1, "Window row visibility unreadable");
        // The game builds the window again for another selection. A new control is hidden and has no text.
        const bool fresh = control.pane != target || (shown && !current);
        if (control.pane != target) control.clicked = false;
        control.pane = target; control.mod = args.at("mod_id");
        native_shown(target, shown); if (button) native_shown(label, shown);
        if (!shown) { control.clicked = false; continue; }
        if (row.at("type") == "checkbox") {
            // The player changes the control, the mod answers with the new state. A state the mod changes itself wins.
            const auto checked_now = [&] { uint8_t state = 0; require(read(target, 0x346, state) && state <= 1, "Window row checkbox unreadable"); return state != 0; };
            const bool wanted = row.at("checked");
            if (fresh) { if (checked_now() != wanted) check(set_checkbox(target, wanted), "Window row checkbox"); control.checked = wanted; }
            const bool now = checked_now();
            if (now != control.checked) { control.checked = now; result["clicked"].push_back(row.at("id")); }
            else if (now != wanted) { check(set_checkbox(target, wanted), "Window row checkbox"); control.checked = wanted; }
            result["checked"][row.at("id").get<std::string>()] = control.checked;
            continue;
        }
        if (fresh || control.text != value) { check(text_label(label, value.c_str()), "Window row text"); control.text = value; }
        if (button) check(disable(target, row.at("disabled")), "Window row state");
        if (control.clicked) { result["clicked"].push_back(row.at("id")); control.clicked = false; }
    }
    return result;
}
bool choice_window(const std::string& name, const std::string& file, bool visible, size_t count, size_t selected) {
    if (mode_index != 3 || !mode || !thread) return false;
    require(thread == GetCurrentThreadId(), "Tool choices are outside the game thread");
    void* window = nullptr; check(window_lookup(&window, name.c_str()), "Tool choices lookup");
    if (!window) {
        if (!visible) return true;
        check(string_call(0xbca950, static_cast<unsigned char*>(mode) + 0x98, file.c_str()), "Append tool choices");
        check(window_lookup(&window, name.c_str()), "Tool choices registry"); require(window, "The game did not open the choices of a tool: " + file);
    }
    check(show(window, visible), "Tool choices visibility");
    if (visible) for (size_t i = 0; i < count; ++i) check(toggle_row(native_pane(window, "choice" + std::to_string(i)), i == selected), "Tool choice state");
    return true;
}
std::vector<Hook> hooks() {
    constexpr unsigned char launch_bytes[]{0x41,0x54,0x55,0x57,0x56,0x53,0x48,0x81,0xec,0xf0,0x00,0x00,0x00};
    constexpr unsigned char destroy_bytes[]{0x56,0x53,0x48,0x83,0xec,0x28};
    require(readable(reinterpret_cast<void*>(image + 0x60fc20), sizeof(launch_bytes)) && !std::memcmp(reinterpret_cast<void*>(image + 0x60fc20), launch_bytes, sizeof(launch_bytes)), "Desktop icon launch entry differs");
    require(readable(reinterpret_cast<void*>(image + 0x60f3a0), sizeof(destroy_bytes)) && !std::memcmp(reinterpret_cast<void*>(image + 0x60f3a0), destroy_bytes, sizeof(destroy_bytes)), "Desktop icon destructor entry differs");
    constexpr unsigned char title_bytes[]{0x41,0x55,0x41,0x54,0x55,0x57,0x56,0x53,0x48,0x81,0xec,0x88,0x01,0x00,0x00,0x83,0x7a,0x18,0x14};
    require(readable(reinterpret_cast<void*>(image + 0x236e80), sizeof(title_bytes)) && !std::memcmp(reinterpret_cast<void*>(image + 0x236e80), title_bytes, sizeof(title_bytes)), "Alert title entry differs");
    return {{reinterpret_cast<void*>(image + 0x236e80), reinterpret_cast<void*>(&alert_title), reinterpret_cast<void**>(&original_alert_title)},
            {reinterpret_cast<void*>(image + 0x60fc20), reinterpret_cast<void*>(&launch), reinterpret_cast<void**>(&original_launch)},
            {reinterpret_cast<void*>(image + 0x60f3a0), reinterpret_cast<void*>(&destroy), reinterpret_cast<void**>(&original_destroy)},
            {reinterpret_cast<void*>(image + 0x743b50), reinterpret_cast<void*>(&menu_elements), reinterpret_cast<void**>(&original_elements)},
            {reinterpret_cast<void*>(image + 0x7451f0), reinterpret_cast<void*>(&menu_select), reinterpret_cast<void**>(&original_select)}};
}
void frame(bool use_german) {
    if (!fault.empty()) return;
    try {
        german = use_german;
        static std::string hash;
        if (!thread) {
            uintptr_t resolved = 0; uint32_t bound = 0; std::string error;
            require(native::read_resolver_receipt(resolved, bound, hash, error), error);
            require(resolved == image && bound == GetCurrentThreadId(), "Native Desktop image/thread receipt differs");
            thread = bound;
        }
        require(thread == GetCurrentThreadId(), "Desktop frame changed game thread");
        native::WorldStatus world; std::string error;
        require(native::read_world_status(world, error), error);
        // A report that cannot be offered leaves the rest of the interface alone.
        static bool offers = true;
        const auto optional = [](const auto& action) {
            if (!offers) return;
            try { action(); } catch (const std::exception& error) { offers = false; log_error(std::string("The problem report is not available: ") + error.what()); }
        };
        optional([&] { problem_reports::started(hash); crash_frame(world); });
        bool title = world.active_mode_index == 2 && !world.title_transition_pending;
        bool active = title || world.active_mode_index == 3 && native::in_game();
        if (!active) { wizard.reset_epoch(); mode = nullptr; mode_index = -1; forget_window(); return; }
        if (!assets_ready) mount_assets();
        void* game = nullptr; void* next_mode = nullptr; void* active_mode = nullptr; void* desktop = nullptr; uintptr_t vtable = 0;
        require(read(reinterpret_cast<void*>(image), 0x13eb8f0, game) && read(game, title ? 0x350 : 0x358, next_mode) &&
            read(game, 0x28, active_mode) && next_mode && next_mode == active_mode, "Mods active mode owner differs");
        if (mode != next_mode || mode_index != world.active_mode_index) {
            wizard.reset_epoch();
            row_controls.clear();
            mode = next_mode; mode_index = world.active_mode_index; append_attempted = false; window_error.clear(); forget_window();
        }
        require(read(game, 0x1e8, desktop) && read(desktop, 0, vtable) && vtable == image + 0x16c6670, "Native Desktop owner/class differs");
        if (current_desktop != desktop) { current_desktop = desktop; icon_attempted = false; }
        const auto now = std::chrono::steady_clock::now();
        const bool due = dirty || now - refreshed > std::chrono::milliseconds(250);
        // Without this window, the developer tools still list the mods and their settings.
        const auto guarded = [](const auto& action) {
            if (!window_error.empty()) return;
            try { action(); }
            catch (const std::exception& error) {
                window_error = error.what(); log_error("The Mods window is not available: " + window_error);
                if (panel) if (const auto code = show(panel, false)) log_error("The Mods window stays open: " + std::to_string(code));
                panel_open = false;
            }
        };
        guarded([&] { if (!panel || (due && panel_open)) prepare_window(); });
        void* icon = entry(title);
        sync_app_icons(title);
        if (title) optional(question_frame);
        for (auto& [owner, app] : native_windows) {
            bool active = false;
            for (const auto& plugin : runtime->plugins()) if (plugin.get() == app.owner && plugin->active) active = true;
            if (!active && app.panel && app.mode == mode && app.requested) {
                check(show(app.panel, false), "Hide inactive mod app"); app.requested = false; app.clicked = Json::array();
            }
        }
        hide_stopped_rows();
        const bool toggle = std::exchange(toggle_pending, false);
        if (toggle && !window_error.empty()) details("", true);
        guarded([&] {
            uint8_t visible = 0; require(read(panel, 0x45f, visible), "Mods window visibility unreadable"); panel_open = visible != 0;
            if (toggle) set_open(!panel_open);
            if (!panel_open) return;
            read_switches();
            if (due || dirty) refresh();
            reveal();
            auto* plugin = selection(); const auto* page = plugin ? page_of(selected) : nullptr;
            if (page) sync_settings(*plugin, *page);
        });
        if (!panel_open) { dirty = false; refreshed = now; }
        observed = {{"entry_registered", icon != nullptr}, {"entry_visible", entry_visible(icon, title)},
            {"entry_owner", "native_game_desktop"}, {"panel_registered", panel != nullptr}, {"panel_error", window_error}, {"panel_open", panel_open},
            {"mode", mode_index}, {"selected", selected}, {"commands", commands}, {"last_command", last_command}};
    } catch (const std::exception& error) { fault = error.what(); log_error(fault); throw; }
}
// Native input submission is routed before MT2 ends its single-line StringMode.
bool native_input_flag(void* pane,size_t offset,const char* cause){
    uint8_t value=0;require(read(pane,offset,value)&&value<=1,cause);return value!=0;
}
bool input(const SDL_Event& event,uint32_t game_window,bool keyboard_captured){
    if(event.type==SDL_EVENT_WINDOW_FOCUS_LOST&&event.window.windowID==game_window){submit_keys.reset();return false;}
    if(event.type!=SDL_EVENT_KEY_DOWN&&event.type!=SDL_EVENT_KEY_UP)return false;
    if(!game_window||event.key.windowID!=game_window)return false;
    const auto key=uint32_t(event.key.scancode);
    if(key!=SDL_SCANCODE_RETURN&&key!=SDL_SCANCODE_KP_ENTER)return false;
    if(event.type==SDL_EVENT_KEY_UP)return submit_keys.release(key);
    if(submit_keys.held.contains(key))return true;
    if(event.key.repeat||keyboard_captured||panel_open||!runtime||!mode||thread!=GetCurrentThreadId())return false;
    bool owned=false;
    try{
        NativeWindow* selected=nullptr;std::string submit_button;
        for(auto& [id,window]:native_windows){
            if(!window.panel||window.mode!=mode||!window.requested||window.suspended)continue;
            bool active=false;for(const auto& plugin:runtime->plugins())if(plugin.get()==window.owner&&plugin->active)active=true;
            if(!active||!native_input_flag(window.panel,0x45f,"Native submit window visibility unreadable"))continue;
            for(const auto& widget:window.widgets){
                if(widget.at("type")!="input"||widget.at("submit")=="")continue;
                auto* pane=native_pane(window.panel,widget.at("id").get<std::string>());
                if(!native_input_flag(pane,0x584,"Native submit input focus unreadable"))continue;
                if(!native_input_flag(pane,0x69,"Native submit input visibility unreadable")||!native_input_flag(pane,0x2b4,"Native submit input visibility unreadable")||!native_input_flag(pane,0x3d8,"Native submit input editable state unreadable"))continue;
                owned=true;require(!selected,"Native submit has more than one focused input");selected=&window;submit_button=widget.at("submit").get<std::string>();
            }
        }
        if(!selected)return false;
        auto* target=native_pane(selected->panel,submit_button);
        bool shown=native_input_flag(target,0x69,"Native submit button visibility unreadable")&&native_input_flag(target,0x2b4,"Native submit button visibility unreadable");
        bool disabled=native_input_flag(target,0x46d,"Native submit button disabled state unreadable");
        if(submit_keys.capture(key,event.key.repeat)&&shown&&!disabled){require(selected->clicked.size()<16,"Native app event queue is full");selected->clicked.push_back(submit_button);}
        return true;
    }catch(const std::exception& error){log_error(error.what());if(owned)submit_keys.capture(key,event.key.repeat);return owned;}
}
bool command(void* receiver, const void* input) {
    std::string value;
    if (!text(input, value) || !value.starts_with("MT2FW")) return false;
    if (value.starts_with("MT2FWNative ")) {
        try {
            require(receiver == mode && thread == GetCurrentThreadId(), "Native app command owner differs");
            std::istringstream words(value); std::string prefix, name, id; words >> prefix >> name >> id;
            bool handled = false;
            for (auto& [key, window] : native_windows) if (window.name == name && window.mode == mode && window.panel) {
                uint8_t visible = 0; require(read(window.panel, 0x45f, visible) && visible, "Native app command requires an open window");
                const Plugin* owner = nullptr;
                for (const auto& plugin : runtime->plugins()) if (plugin.get() == window.owner && plugin->active) owner = plugin.get();
                require(owner, "Native app mod is no longer active");
                for (auto& widget : window.widgets) if (widget.at("id") == id && widget.at("type") == "button") {
                    uint8_t disabled = 0; require(read(native_pane(window.panel, id), 0x46d, disabled) && !disabled, "Native app button is disabled");
                    require(window.clicked.size() < 16, "Native app event queue is full"); window.clicked.push_back(id); handled = true;
                }
            }
            require(handled, "Native app command is not registered");
        } catch (const std::exception& error) { log_error(error.what()); }
        return true;
    }
    if (value.starts_with("MT2FWTool ")) {
        try { require(receiver == mode && thread == GetCurrentThreadId(), "Tool choice command owner differs"); bar_tools::choose(value.substr(10)); }
        catch (const std::exception& error) { log_error(error.what()); }
        return true;
    }
    if (value.starts_with("MT2FWRow ")) {
        try {
            require(receiver == mode && thread == GetCurrentThreadId(), "Window row command owner differs");
            const auto found = row_controls.find(value.substr(9));
            require(found != row_controls.end() && found->second.pane, "Window row command has no active mod: " + value);
            found->second.clicked = true;
        } catch (const std::exception& error) { log_error(error.what()); }
        return true;
    }
    try { require(receiver == mode, "Mods command receiver is not the current mode"); invoke(value); }
    catch (const std::exception& error) { log_error(error.what()); }
    return true;
}
void request_toggle() { toggle_pending = !toggle_pending; }
void end_frame() {
    if (pending_reload.empty()) return;
    require(thread == GetCurrentThreadId(), "Lua reload is outside the bound game thread");
    auto id = std::move(pending_reload); pending_reload.clear();
    if (runtime->reload(id)) { const auto* plugin = plugin_of(id); notice = std::string(tr("Loaded: ", "Geladen: ")) + (plugin ? plugin->manifest.name : id); }
    else {
        notice = std::string(tr("Did not start: ", "Nicht gestartet: ")) + id;
        const auto& logs = runtime->logs();
        if (!logs.empty() && logs.back().mod == id) notice = logs.back().message;
    }
    dirty = true;
}
bool visible() { return panel_open; }
Json status() { auto result = observed; result["error"] = fault; result["notice"] = notice; result["panel_open"] = panel_open; result["commands"] = commands; result["command_errors"] = command_errors; result["last_command"] = last_command; result["selected"] = selected; result["pending_reload"] = pending_reload; result["start_menu_entry"] = start_entry_registered; result["start_menu_launches"] = start_entry_launches; return result; }
// Moves a control the way a player does. The next frames carry the change into the setting.
Json probe_setting(const std::string& key, const Json& args) {
    const auto* page = page_of(selected); require(page, "No selected mod");
    for (const auto& control : page->controls) if (control.key == key) {
        const auto& value = args.at("value");
        if (control.kind == mods_window::Kind::choice || control.kind == mods_window::Kind::stepper) {
            const auto before = plugin_of(selected)->config.at(key);
            const auto button = control.kind == mods_window::Kind::stepper ? control.id + "_more" : control.id + "_o" + std::to_string(value.get<int>());
            check(activate_native(pane(button), false), "Setting activation");
            return {{"control", control.id}, {"before", before}, {"after", plugin_of(selected)->config.at(key)}};
        }
        require(put(control, value), "The setting has no control yet: " + key);
        return {{"control", control.id}, {"before", plugin_of(selected)->config.at(key)}};
    }
    throw std::runtime_error("The selected mod has no such setting: " + key);
}
Json activate(const Json& args) {
    require(fault.empty(), fault);
    require(thread == GetCurrentThreadId() && mode && panel, "Diagnostic requires current game-thread Mods window");
    const auto id = args.at("target").get<std::string>(); bool icon = id == "icon";
    if (id.starts_with("app-icon:")) return probe_app_icon(id.substr(9), args);
    if (id.starts_with("wizard:")) return probe_wizard(id.substr(7), args);
    if (id.starts_with("app-close:")) return close_native_app(id.substr(10), args);
    if (id.starts_with("app:")) {
        auto split = id.find(':',4); require(split != std::string::npos,"Native app diagnostic target requires its owner and widget");
        auto found = native_windows.find(id.substr(4,split-4)); require(found != native_windows.end(),"Native app is not registered");
        auto& app = found->second; require(app.panel && app.mode == mode,"Native app belongs to another mode");
        auto widget = id.substr(split+1); auto* target = native_pane(app.panel,widget);
        if(args.contains("text")) {
            bool input = false;size_t maximum=128; for(auto& item:app.widgets)if(item.at("id")==widget&&item.at("type")=="input"){input=true;maximum=native_input::limit(item);}
            require(input,"Native app diagnostic text target is not an input");
            auto value=args.at("text").get<std::string>();native_input::validate(value,maximum);
            check(string_call(0x7f9b70,target,value.c_str()),"Native app diagnostic text");
            std::string actual;require(text(static_cast<unsigned char*>(target)+0x2d0,actual)&&actual==value,"Native app diagnostic text readback differs");
            return {{"native_event","mmoTextEditPane::SetText"},{"accepted",true},{"readback_matches",true},{"bytes",actual.size()}};
        }
        auto count=app.clicked.size(); check(activate_native(target,false),"Native app button activation");
        require(app.clicked.size()==count+1,"Native app button did not reach its handler");
        return {{"native_event","mmoButtonPane::Activate"},{"handler_reached",true},{"widget",widget}};
    }
    if (id == "start_menu" || id == "start_mods") {
        void* start = nullptr; check(window_lookup(&start, "startmenu"), "Start menu lookup"); require(start, "Start menu unavailable");
        if (id == "start_menu") check(show(start, true), "Show start menu");
        else { MenuElement item{}; check(menu_element(&item, true), "Menu diagnostic key"); menu_select(start, &item.key); check(menu_element(&item, false), "Menu diagnostic cleanup"); }
        return {{"menu_registered", start_entry_registered}, {"panel_open", panel_open}, {"launches", start_entry_launches}};
    }
    void* target = nullptr;
    if (icon) { target = entry(mode_index == 2); require(entry_visible(target, mode_index == 2), "Mods Desktop icon is not visible"); }
    else {
        require(panel_open, "Mods window is not open");
        if (id.starts_with("mod:")) {
            for (size_t i = 0; i < layout.pages.size(); ++i) if (layout.pages[i].mod == id.substr(4)) target = pane("mod" + std::to_string(i));
        } else if (id.starts_with("setting:")) return probe_setting(id.substr(8), args);
        else if (id == "open_app" || id == "reload" || id == "reset" || id == "tools") target = pane(id);
        require(target, "Unknown native Mods button: " + id);
        uint8_t is_disabled = 0; require(read(target, 0x46d, is_disabled) && !is_disabled, "Native Mods button is disabled");
    }
    auto before = commands, errors_before = command_errors; check(activate_native(target, icon), "Native Mods activation");
    require(commands == before + 1, "Native Mods activation did not reach its handler");
    require(command_errors == errors_before, "Native Mods command failed: " + notice);
    return {{"native_event", icon ? "mmoDesktopIcon::DoubleClick" : "mmoButtonPane::Activate"},
        {"handler_reached", true}, {"command", last_command}, {"panel_open", panel_open}, {"selected", selected}, {"notice", notice}};
}
Json app(const Json& args) {
    auto owner = args.at("mod_id").get<std::string>();
    auto id = args.at("id").get<std::string>(), title = args.at("title").get<std::string>();
    require(!id.empty() && id.size() <= 64 && id.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-.") == std::string::npos,
        "App ID must contain 1-64 letters, digits, dots, hyphens or underscores");
    require(!title.empty() && title.size() <= 80, "App title must contain 1-80 bytes");
    const Plugin* plugin = nullptr;
    for (const auto& candidate : runtime->plugins()) if (candidate->manifest.id == owner && candidate->active) plugin = candidate.get();
    require(plugin, "App registration requires its active mod");
    const bool desktop = args.value("desktop", false);
    auto icon = args.value("icon", std::string());
    require(icon.empty() || desktop, "Desktop icon requires desktop exposure");
    native_app::icon_kind(icon);
    auto& value = apps[owner];
    if (desktop && !value.desktop) {
        size_t count = 0; for (const auto& [key, item] : apps) if (item.desktop) ++count;
        require(count < 64, "Native Desktop supports at most 64 registered mod apps");
    }
    if (value.owner != plugin || value.id != id) value.request.retire();
    if (value.owner != plugin || value.id != id || value.title != title || value.image_path != icon || value.desktop != desktop) {
        value.owner = plugin; value.id = id; value.title = title; value.image_path = icon; value.desktop = desktop;
        value.presentation_dirty = true; dirty = true;
    }
    value.request.active = true;
    auto binding = icons.find(value.icon);
    const bool registered = value.icon_confirmed && binding != icons.end() && binding->second.desktop == current_desktop;
    const bool may_show = registered && desktop && mode_index == 2;
    const Json visible = !may_show ? Json(false) : value.icon_visible ? Json(*value.icon_visible) : Json(nullptr);
    return {{"open_requested", value.request.consume()}, {"desktop", {{"requested", desktop},
        {"registered", registered}, {"visible", visible}, {"visibility_known", !may_show || value.icon_visible.has_value()},
        {"error", value.icon_error}}}};
}
Json new_world(const Json& args) {
    bool attempted = false;
    try {
        const auto owner = args.at("mod_id").get<std::string>();
        auto app = apps.find(owner);
        require(app != apps.end(), "Register the app before opening New Game");
        bool active = false;
        for (const auto& plugin : runtime->plugins()) if (plugin.get() == app->second.owner && plugin->active) active = true;
        require(active && thread && thread == GetCurrentThreadId(), "New Game requires an active app on the bound game thread");
        auto observe = [&]() {
            native::WorldStatus status; std::string error;
            require(native::read_world_status(status, error), error);
            require(status.active_mode_index == 2 && status.requested_mode_index == 2 && !status.title_transition_pending,
                "New Game requires idle Title with no pending mode transition");
            void* game = nullptr; void* title = nullptr; void* active_mode = nullptr; void* window = nullptr; void* registered = nullptr;
            uintptr_t title_class = 0, window_class = 0; uint8_t visible = 0, pending = 1;
            require(read(reinterpret_cast<void*>(image), 0x13eb8f0, game) && read(game, 0x350, title) &&
                read(game, 0x28, active_mode) && title == mode && title == active_mode && read(title, 0, title_class) &&
                title_class == image + 0x16e5f50 && read(title, 0xd0, pending) && !pending &&
                read(title, 0x20, window) && window && read(window, 0, window_class) && window_class == image + 0x170e350,
                "New Game Title/window ownership differs");
            check(window_lookup(&registered, "NewGame"), "New Game window registry");
            require(registered == window && read(window, 0x45f, visible) && visible <= 1,
                "New Game registry or visibility differs");
            return native_app::WizardSnapshot{reinterpret_cast<uintptr_t>(title), reinterpret_cast<uintptr_t>(window), visible != 0};
        };
        if (args.value("observe", false)) {
            const auto state = wizard.inspect(observe);
            return {{"status", "observed"}, {"confirmed", true}, {"attempted", false}, {"visible", state.visible},
                {"mode", 2}, {"window", "NewGame"}, {"route", "mmoNewGameWindow::visibility"}};
        }
        const auto result = wizard.open(observe, [&](bool& called) {
            const auto state = observe(); std::string error;
            const bool ok = native::show_new_game_window(reinterpret_cast<void*>(state.title), reinterpret_cast<void*>(state.window), called, error);
            attempted = called; require(ok, error);
        });
        return {{"status", result == native_app::WizardResult::already_open ? "already_open" : "opened"},
            {"confirmed", true}, {"attempted", attempted}, {"visible", true}, {"mode", 2},
            {"window", "NewGame"}, {"route", "mmoModeTitle::ShowCreateWindow"}};
    } catch (const native_app::WizardFailure& error) {
        runtime->log(args.value("mod_id", std::string("framework")), error.unknown ? "error" : "warn", error.what());
        return {{"status", error.unknown ? "unknown" : "rejected"}, {"confirmed", false}, {"attempted", error.attempted}, {"cause", error.what()}};
    } catch (const std::exception& error) {
        runtime->log(args.value("mod_id", std::string("framework")), "warn", error.what());
        return {{"status", "rejected"}, {"confirmed", false}, {"attempted", false}, {"cause", error.what()}};
    }
}
namespace {
bool native_mounted = false;
void native_file(const fs::path& path, const std::string& bytes) {
    if (fs::exists(path)) { require(file_digest(path) == digest(bytes), "Cached native app asset differs"); return; }
    fs::create_directories(path.parent_path()); std::ofstream out(path, std::ios::binary);
    out.write(bytes.data(), bytes.size()); out.close(); require(bool(out), "Native app asset write failed");
}
void native_mount() {
    if (native_mounted) return;
    auto root = profile / "cache/framework-native"; fs::create_directories(root / "materials");
    auto module = GetModuleHandleW(L"libphysfs.dll");
    auto mount = reinterpret_cast<int(*)(const char*, const char*, int)>(GetProcAddress(module, "PHYSFS_mount"));
    require(mount && mount(path_text(root).c_str(), "mt2fw_native", 1) && mount(path_text(root / "materials").c_str(), "materials", 1),
        "Native app resource mount failed"); native_mounted = true;
}
std::string cached_png(const std::string& owner, const std::string& relative, const fs::path& path, const std::string& expected_hash) {
    auto key = owner + ":" + relative;
    if (auto found = native_images.find(key); found != native_images.end()) return found->second;
    require(native_images.size() < 128, "Native preview session limit reached");
    auto length = fs::file_size(path); require(length > 32 && length <= 1024 * 1024, "Native preview size exceeds 1 MiB");
    std::ifstream stream(path, std::ios::binary); std::string bytes(size_t(length), '\0');
    stream.read(bytes.data(), std::streamsize(bytes.size())); require(bool(stream), "Native preview read failed");
    constexpr unsigned char magic[]{137,80,78,71,13,10,26,10};
    require(!std::memcmp(bytes.data(), magic, 8), "Native preview is not PNG");
    auto number = [&](int offset) { auto* p = reinterpret_cast<const unsigned char*>(bytes.data()) + offset; return uint32_t(p[0]) << 24 | uint32_t(p[1]) << 16 | uint32_t(p[2]) << 8 | p[3]; };
    require(number(16) && number(16) <= 2048 && number(20) && number(20) <= 2048, "Native preview dimensions exceed 2048 pixels");
    auto sha = digest(bytes); require(expected_hash.empty() || expected_hash == sha, "Native preview hash differs");
    auto name = "mt2fw_preview_" + sha;
    auto root = profile / "cache/framework-native";
    native_file(root / (sha + ".png"), bytes);
    native_file(root / "materials" / (name + ".mat"), "Material\n{\nmode normal\ncolor 1 1 1 1\nculling none\nzread false\nzwrite false\nglow false\ntexture \"mt2fw_native/" + sha + ".png\" clampUV\nshader \"default_v.glsl\" \"icon_f.glsl\"\n}\n");
    native_images.emplace(key, name); return name;
}
std::string native_image(const std::string& owner, const std::string& relative) {
    require(relative.starts_with("cache/") && relative.size() == 74 && relative.ends_with(".png") &&
        relative.substr(6, 64).find_first_not_of("0123456789abcdef") == std::string::npos,
        "Native preview requires an immutable cache/<sha256>.png file");
    return cached_png(owner, relative, confined(confined(profile, fs::path("data") / owner), fs::u8path(relative)), relative.substr(6,64));
}
std::string app_icon_image(const std::string& owner, const std::string& relative) {
    if (native_app::icon_kind(relative) == native_app::IconKind::cache) return native_image(owner, relative);
    const Plugin* plugin = nullptr;
    for (const auto& candidate : runtime->plugins()) if (candidate->manifest.id == owner && candidate->active) plugin = candidate.get();
    require(plugin, "Desktop icon requires its active mod package");
    return cached_png(owner, relative, confined(plugin->directory, fs::u8path(relative)), "");
}
}
Json native_window(const Json& args) {
    if (!mode || !thread) return {{"ready", false}, {"open", args.value("open", false)}, {"visible",nullptr},{"visibility_known",false},{"suspended",nullptr},{"clicked", Json::array()}, {"values", Json::object()}};
    require(thread == GetCurrentThreadId(), "Native app window is outside the game thread");
    const auto owner = args.at("mod_id").get<std::string>(), id = args.at("id").get<std::string>();
    auto registration = apps.find(owner); require(registration != apps.end() && registration->second.id == id, "Register the native app before its window");
    const auto& items = args.at("widgets"); require(items.is_array() && !items.empty() && items.size() <= 80, "Native app requires 1-80 widgets");
    Json structure = Json::array(); std::set<std::string> identifiers;
    int width = args.at("width"), height = args.at("height");
    require(width >= 400 && width <= 1100 && height >= 300 && height <= 640, "Native app dimensions are outside the supported range");
    for (auto& item : items) {
        auto name = item.at("id").get<std::string>(), type = item.at("type").get<std::string>();
        require(!name.empty() && name.size() <= 48 && name.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_") == std::string::npos &&
            !name.ends_with("_label") && identifiers.insert(name).second, "Native app widget ID is invalid or duplicated");
        require(type == "text" || type == "button" || type == "input" || type == "image" || type == "panel", "Unsupported native app widget");
        int x = item.at("x"), y = item.at("y"), w = item.at("width"), h = item.at("height"), size = item.value("size", 16);
        require(x >= 0 && y >= 0 && w > 0 && h > 0 && x + w <= width && y + h <= height && size >= 10 && size <= 30, "Native app widget is outside its window");
        for (auto field : {"text", "value"}) if (item.contains(field)) require(item[field].is_string() && item[field].get_ref<const std::string&>().size() <= 1024, "Native app text exceeds 1024 bytes");
        for (auto field : {"visible", "disabled", "selected"}) if (item.contains(field)) require(item[field].is_boolean(), "Invalid native app widget state");
        auto style = item.value("style",std::string("button")), tone = item.value("tone",std::string());
        size_t maximum=type=="input"?native_input::limit(item):0;
        if(type=="input")native_input::validate(item.value("value",std::string()),maximum);
        require(style == "button" || style == "tab" || style == "row" || style == "quiet", "Unsupported native app widget style");
        require(tone.empty() || tone == "muted" || tone == "error" || tone == "subtle" || tone == "preview", "Unsupported native app widget tone");
        structure.push_back({{"id",name},{"type",type},{"x",x},{"y",y},{"width",w},{"height",h},{"size",size},{"tone",tone},{"style",style},{"max_bytes",maximum},{"submit",native_input::submit(item,items)}});
    }
    auto shape = digest(Json{{"format",6},{"widgets",structure},{"width",width},{"height",height},{"title",registration->second.title}}.dump());
    auto& window = native_windows[owner];
    if (window.owner != registration->second.owner) {
        if (window.panel && window.mode == mode) check(show(window.panel, false), "Hide previous mod instance window");
        window = {}; window.owner = registration->second.owner;
    }
    require(window.shape.empty() || window.shape == shape, "Native app layout changed; restart required");
    if (window.shape.empty()) {
        native_mount(); window.shape = shape; window.name = "mt2fw_app_" + digest(owner + id + std::to_string(++native_instances)).substr(0,20); window.widgets = structure;
        std::ostringstream source;
        source << "mmoWindow { id \"" << window.name << "\"; dims " << width << ' ' << height
            << "; anchorType Window; anchorPos 80 35; title " << Json(registration->second.title).dump()
            << "; material \"PanelBacking\"; corners \"BottomRight\"; hideOnEscape true; transitionType rez; rezSpeed fast; content {\n";
        for (auto& item : structure) {
            auto type = item.at("type").get<std::string>(), name = item.at("id").get<std::string>();
            int x=item.at("x"), y=item.at("y"), w=item.at("width"), h=item.at("height"), size=item.at("size");
            const char* kind = type == "button" ? "mmoButtonPane" : type == "input" ? "mmoTextEditPane" : type == "text" ? "mmoTextPane" : "mmoPane";
            source << kind << " { id \"" << name << "\"; anchorType TopLeft; anchorPos " << x << ' ' << y << "; dims " << w << ' ' << h << "; border false; ";
            if(type == "button") source << "text \"\"; clickable true; border true; edges All; corners \"TopLeft BottomRight\"; cornerSize 5; command \"MessageTo Mode MT2FWNative " << window.name << ' ' << name << "\";";
            else if(type == "input") source << "text \"\"; size " << size << "; clickable true; editable true; maxLength " << item.at("max_bytes").get<size_t>() << "; margin 8; material \"DarkPanelBacking\"; border true; edges All; justify left;";
            else if(type == "text") source << "text \"\"; size " << size << "; clickable false; justify topleft; textColor " << (item.at("tone") == "muted" ? "0.7 0.8 0.88 1" : item.at("tone") == "error" ? "1 0.65 0.4 1" : "0.95 0.97 1 1") << ';';
            else source << "clickable false; material \"" << (type == "panel" ? (item.at("tone") == "subtle" ? "DarkPanelBacking" : "PanelBacking") : "") << "\";";
            source << " }\n";
            if(type == "button") source << "mmoTextPane { id \"" << name << "_label\"; anchorType TopLeft; anchorPos " << x+10 << ' ' << y << "; dims " << w-20 << ' ' << h << "; text \"\"; size " << size << "; justify left; clickable false; border false; }\n";
        }
        source << "} }\n";
        const auto formatted = mods_window::statements(source.str());
        window.path = digest(formatted) + ".win";
        native_file(profile / "cache/framework-native" / window.path, formatted);
    }
    if (window.mode != mode) { window.mode = mode; window.panel = nullptr; window.values = Json::object(); window.clicked = Json::array(); window.requested = false; window.suspended = false; }
    if (window.panel) {
        void* registered = nullptr; check(window_lookup(&registered,window.name.c_str()), "Native app owner lookup");
        if (registered != window.panel) { window.panel = registered; window.values = Json::object(); window.requested = false; window.clicked = Json::array(); }
    }
    bool desired = args.value("open", false);
    if (!window.panel && desired) {
        check(string_call(0xbca950, static_cast<unsigned char*>(mode) + (mode_index == 2 ? 0x40 : 0x98), ("mt2fw_native/" + window.path).c_str()), "Append native app window");
        check(window_lookup(&window.panel, window.name.c_str()), "Native app registry lookup"); require(window.panel, "Native app window registration not acknowledged");
        check(show(window.panel, false), "Initialize native app visibility");
        for (auto& item : window.widgets) if (item.at("type") == "button" && item.at("style") != "button") {
            auto name = item.at("id").get<std::string>(); auto* target = native_pane(window.panel,name);
            const char* normal = item.at("style") == "tab" ? "TabNormalBackground" : "PanelButtonBackground";
            check(string_call(0x6780c0,target,normal), "Native app button material");
            check(string_call(0x678200,target,"ButtonBackgroundActive"), "Native app selected material");
        }
    }
    Json events{{"ready", true},{"open",desired},{"visible",nullptr},{"visibility_known",false},{"suspended",window.suspended},{"clicked",Json::array()},{"values",Json::object()}};
    if (!window.panel) return events;
    if (!desired || panel_open) {
        if (window.requested || panel_open) check(show(window.panel, false), "Hide native app");
        window.requested = desired; window.suspended = desired && panel_open; events["open"] = desired;
        uint8_t actual=0;require(read(window.panel,0x45f,actual),"Native app hidden visibility unreadable");events["visible"]=actual!=0;events["visibility_known"]=true;events["suspended"]=window.suspended;return events;
    }
    if (!window.requested || window.suspended) check(show(window.panel, true), "Open native app");
    window.requested = true; window.suspended = false;
    uint8_t visible = 0; require(read(window.panel, 0x45f, visible), "Native app visibility unreadable"); events["open"] = visible != 0;
    events["visible"]=visible!=0;events["visibility_known"]=true;events["suspended"]=false;
    if (!visible) {
        window.requested = false;
        window.clicked = Json::array();
        return events;
    }
    for (auto& item : items) {
        auto name = item.at("id").get<std::string>(), type = item.at("type").get<std::string>(); auto* target = native_pane(window.panel, name);
        bool shown = item.value("visible", true); native_shown(target, shown);
        if(type == "button") native_shown(native_pane(window.panel,name+"_label"), shown);
        if(!shown) continue;
        if(type == "button") { check(disable(target,item.value("disabled",false)),"Native app button state"); check(toggle_row(target,item.value("selected",false)),"Native app selection"); }
        if(type == "text" || type == "button") {
            auto value = item.value("text",std::string());
            if(!window.values.contains(name) || window.values[name] != value) { check(text_label(type == "button" ? native_pane(window.panel,name+"_label") : target,value.c_str()),"Native app text"); window.values[name] = value; }
        } else if(type == "input") {
            auto value = item.value("value",std::string());
            if(!window.values.contains(name) || window.values[name] != value) { check(string_call(0x7f9b70,target,value.c_str()),"Native app input value"); window.values[name] = value; }
            std::string actual; require(text(static_cast<unsigned char*>(target)+0x2d0,actual) && actual.size() <= 4096,"Native app input unreadable");
            auto maximum=native_input::limit(item);auto bounded=native_input::prefix(actual,maximum);
            if(bounded!=actual){check(string_call(0x7f9b70,target,bounded.c_str()),"Native app input byte limit");std::string readback;require(text(static_cast<unsigned char*>(target)+0x2d0,readback)&&readback==bounded,"Native app bounded input readback differs");actual=std::move(bounded);}
            if(actual != value) { events["values"][name] = actual; window.values[name] = actual; }
        } else if(type == "image") {
            auto value = item.value("path",std::string());
            if(!value.empty() && (!window.values.contains(name) || window.values[name] != value)) { check(string_call(0x779ab0,target,app_icon_image(owner,value).c_str()),"Native app image material"); window.values[name] = value; }
        }
    }
    events["clicked"] = std::move(window.clicked); window.clicked = Json::array(); return events;
}
#include "desktop_terminal.inc"
}
