// Operations that work without the game: a mod's own files, JSON, shortcuts, calls between mods and the console.
#include "mt2fw/core.h"
#include "data_files.h"
#include "lua_mod.h"
#include <algorithm>
#include <cctype>
#include <chrono>
#include <fstream>

namespace mt2fw {
namespace {
std::string text(const Json& args, const char* key, size_t limit = 256) {
    if (!args.contains(key) || !args.at(key).is_string()) throw std::runtime_error(std::string("Expected text for ") + key);
    auto value = args.at(key).get<std::string>();
    if (value.empty() || value.size() > limit || value.find('\0') != std::string::npos) throw std::runtime_error(std::string("Invalid text for ") + key);
    return value;
}
std::string lower(std::string value) {
    std::transform(value.begin(), value.end(), value.begin(), [](unsigned char c) { return char(std::tolower(c)); });
    return value;
}
std::string own_file(const Plugin& plugin, const std::string& name) {
    const auto path = confined(plugin.directory, name);
    if (!fs::is_regular_file(path)) throw std::runtime_error("Mod file not found: " + name);
    if (fs::file_size(path) > 4 * 1024 * 1024) throw std::runtime_error("Mod file exceeds 4 MiB: " + name);
    std::ifstream stream(path, std::ios::binary);
    std::string bytes(std::istreambuf_iterator<char>{stream}, {});
    if (!stream.is_open() || stream.bad()) throw std::runtime_error("Cannot read mod file: " + name);
    return bytes;
}
Json summary(const Plugin& plugin) {
    Json exports = Json::array();
    for (const auto& [name, reference] : plugin.exports) exports.push_back(name);
    return {{"id", plugin.manifest.id}, {"name", plugin.manifest.name}, {"version", plugin.manifest.version},
            {"type", plugin.manifest.type}, {"active", plugin.active}, {"exports", exports}};
}
// Splits a console line at spaces; double quotes keep a part together.
std::vector<std::string> words(const std::string& line) {
    std::vector<std::string> result;
    std::string word;
    bool quoted = false, started = false;
    for (char c : line) {
        if (c == '"') { quoted = !quoted; started = true; }
        else if (c == ' ' && !quoted) { if (started) result.push_back(word); word.clear(); started = false; }
        else { word += c; started = true; }
    }
    if (quoted) throw std::runtime_error("Quote is not closed");
    if (started) result.push_back(word);
    return result;
}
constexpr const char* console_id = "mt2fw.console";
}

KeyBinding KeyBinding::parse(const Json& value) {
    static const std::map<std::string, int> names = [] {
        // USB HID usage numbers, which SDL uses as scancodes.
        std::map<std::string, int> keys{{"enter", 40}, {"return", 40}, {"escape", 41}, {"backspace", 42}, {"tab", 43}, {"space", 44},
            {"minus", 45}, {"-", 45}, {"equals", 46}, {"=", 46}, {"leftbracket", 47}, {"[", 47}, {"rightbracket", 48}, {"]", 48},
            {"backslash", 49}, {"\\", 49}, {"semicolon", 51}, {";", 51}, {"apostrophe", 52}, {"'", 52}, {"grave", 53}, {"`", 53},
            {"comma", 54}, {",", 54}, {"period", 55}, {".", 55}, {"slash", 56}, {"/", 56}, {"capslock", 57}, {"printscreen", 70},
            {"scrolllock", 71}, {"pause", 72}, {"insert", 73}, {"home", 74}, {"pageup", 75}, {"delete", 76}, {"end", 77},
            {"pagedown", 78}, {"right", 79}, {"left", 80}, {"down", 81}, {"up", 82}, {"numlock", 83}, {"numdivide", 84},
            {"nummultiply", 85}, {"numminus", 86}, {"numplus", 87}, {"numenter", 88}, {"num0", 98}, {"numperiod", 99}, {"0", 39}};
        for (int i = 0; i < 26; ++i) keys[std::string(1, char('a' + i))] = 4 + i;
        for (int i = 1; i <= 9; ++i) { keys[std::to_string(i)] = 29 + i; keys["num" + std::to_string(i)] = 88 + i; }
        for (int i = 1; i <= 12; ++i) keys["f" + std::to_string(i)] = 57 + i;
        for (int i = 13; i <= 24; ++i) keys["f" + std::to_string(i)] = 91 + i;
        return keys;
    }();
    KeyBinding result;
    if (value.is_number_integer()) result.scancode = value.get<int>();
    else {
        if (!value.is_string()) throw std::runtime_error("A shortcut is a key name such as \"Ctrl+F8\" or a scancode number");
        const auto name = lower(value.get<std::string>());
        size_t start = 0;
        for (auto plus = name.find('+'); plus != std::string::npos; plus = name.find('+', start)) {
            const auto part = name.substr(start, plus - start);
            if (part == "ctrl") result.modifiers |= ctrl;
            else if (part == "shift") result.modifiers |= shift;
            else if (part == "alt") result.modifiers |= alt;
            else throw std::runtime_error("Unknown modifier in shortcut: " + value.get<std::string>());
            start = plus + 1;
        }
        const auto found = names.find(name.substr(start));
        if (found == names.end()) throw std::runtime_error("Unknown key in shortcut: " + value.get<std::string>());
        result.scancode = found->second;
    }
    if (result.scancode <= 0 || result.scancode >= 512) throw std::runtime_error("Scancode must be 1 to 511");
    if (result.scancode == 67) throw std::runtime_error("F10 opens the Mods window and cannot be bound");
    return result;
}

bool Runtime::running(const std::string& id, uint64_t instance) const {
    const auto matches = [&](const auto& plugin) { return plugin && plugin->active && plugin->manifest.id == id && plugin->instance == instance; };
    return matches(console_) || std::any_of(plugins_.begin(), plugins_.end(), matches);
}

bool Runtime::service(Plugin& p, const std::string& op, const Json& args, Json& result) {
    const auto active = [&](const std::string& id) -> Plugin* {
        for (auto& plugin : plugins_) if (plugin->manifest.id == id && plugin->active) return plugin.get();
        return nullptr;
    };
    const auto lua_reference = [&] {
        if (!p.lua) throw std::runtime_error("Only Lua mods can offer functions and commands");
        return args.at("reference").get<int>();
    };
    if (op == "files.text") result = own_file(p, text(args, "path"));
    else if (op == "files.json") result = Json::parse(own_file(p, text(args, "path")));
    else if (op == "files.list") {
        const auto name = args.at("folder").get<std::string>();
        const auto folder = name.empty() ? p.directory : confined(p.directory, name);
        if (!fs::is_directory(folder)) throw std::runtime_error("Mod folder not found: " + name);
        std::set<std::string> names;
        for (const auto& entry : fs::directory_iterator(folder)) names.insert(path_text(entry.path().filename()) + (entry.is_directory() ? "/" : ""));
        result = names.empty() ? Json::array() : Json(names);
    }
    else if (op == "json.encode") result = args.value("value", Json()).dump(args.value("pretty", false) ? 2 : -1);
    else if (op == "json.decode") result = Json::parse(args.at("text").get<std::string>());
    else if (op == "time.clock") result = std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
    else if (op == "events.emit") {
        const auto name = text(args, "name");
        if (!name.starts_with(p.manifest.id + ":")) throw std::runtime_error("Name your event \"" + p.manifest.id + ":something\"");
        if (p.staging) throw std::runtime_error("Send events from a callback; other mods are not loaded yet");
        emit(name, args.value("data", Json::object()));
        result = true;
    }
    else if (op == "mods.list") {
        result = Json::array();
        for (const auto& plugin : plugins_) result.push_back(summary(*plugin));
    }
    else if (op == "mods.get") {
        const auto id = text(args, "id");
        const auto found = std::find_if(plugins_.begin(), plugins_.end(), [&](const auto& plugin) { return plugin->manifest.id == id; });
        result = found == plugins_.end() ? Json() : summary(**found);
    }
    else if (op == "mods.export") {
        const auto name = text(args, "name");
        if (!p.exports.emplace(name, lua_reference()).second) throw std::runtime_error("Function is already exported: " + name);
        result = true;
    }
    else if (op == "mods.call") {
        const auto id = text(args, "id"), name = text(args, "name");
        auto* target = active(id);
        if (!target) throw std::runtime_error("Mod is not running: " + id);
        const auto found = target->exports.find(name);
        if (found == target->exports.end()) throw std::runtime_error("Mod " + id + " exports no function " + name);
        if (dispatch_depth_ >= 16) throw std::runtime_error("Mods call each other too deeply (16): " + id + " " + name);
        struct Depth { int& value; explicit Depth(int& depth) : value(depth) { ++value; } ~Depth() { --value; } } depth(dispatch_depth_);
        try { result = target->lua->invoke_value(found->second, args.at("arguments")); }
        catch (const std::exception& error) { throw std::runtime_error(id + " " + name + ": " + error.what()); }
    }
    else if (op == "commands.add") {
        const auto name = text(args, "name");
        if (name == "help" || name.find_first_of(" /\"") != std::string::npos) throw std::runtime_error("Command name is reserved or has spaces: " + name);
        for (const auto& plugin : plugins_)
            if (plugin->manifest.id != p.manifest.id && plugin->commands.contains(name)) throw std::runtime_error("Command already belongs to " + plugin->manifest.id + ": " + name);
        if (!p.commands.emplace(name, Command{lua_reference(), text(args, "help", 1024)}).second) throw std::runtime_error("Command already exists: " + name);
        result = true;
    }
    else if (op == "input.bind") {
        if (!p.manifest.capabilities.contains("input")) throw std::runtime_error("Missing capability: input");
        const auto name = text(args, "name");
        const auto binding = KeyBinding::parse(args.at("key"));
        for (const auto& other : plugins_)
            if (other->manifest.id != p.manifest.id)
                for (const auto& [unused, used] : other->hotkeys)
                    if (used == binding) throw std::runtime_error("Shortcut already belongs to " + other->manifest.id);
        p.hotkeys[name] = binding;
        result = true;
    }
    else if (op == "ui.add_rows") {
        if (!p.manifest.capabilities.contains("ui")) throw std::runtime_error("Missing capability: ui");
        if (!p.staging) throw std::runtime_error("The game reads its windows once at startup. Add rows at the top of your script or in a start callback");
        auto rows = window_rows->declare(p.manifest.id, args);
        for (const auto& row : p.data_changes->rows) if (!rows.empty() && row.place == rows.front().place)
            throw std::runtime_error("Add all rows of one place in one call: " + row.place);
        if (rows.empty()) log(p.manifest.id, "warn", "No room left for more rows in " + args.at("place").get<std::string>());
        result = !rows.empty();
        p.data_changes->rows.insert(p.data_changes->rows.end(), rows.begin(), rows.end());
    }
    else if (op == "tools.add") {
        if (!p.manifest.capabilities.contains("ui")) throw std::runtime_error("Missing capability: ui");
        if (!p.staging) throw std::runtime_error("The game reads its build bar once at startup. Add tools at the top of your script or in a start callback");
        auto tool = build_tools->declare(p, args);
        auto& added = p.data_changes->tools;
        for (const auto& other : added) if (other.id == tool.id) throw std::runtime_error("Tool ID is used twice: " + tool.id);
        if (added.size() >= BuildTools::tools_per_mod) throw std::runtime_error("A mod can add " + std::to_string(BuildTools::tools_per_mod) + " tools at most");
        added.push_back(std::move(tool));
        result = true;
    }
    else if (op == "tools.update" || op == "tools.things") {
        auto& tool = build_tools->find(p.manifest.id, text(args, "id"));
        if (op == "tools.update") build_tools->update(tool, args.at("changes"));
        else build_tools->set_things(tool, args);
        result = true;
    }
    else if (op == "data.changes") result = data->report();
    else if (op.starts_with("data.")) {
        if (!p.manifest.capabilities.contains("data")) throw std::runtime_error("Missing capability: data");
        result = data->request(p, *p.data_changes, op, args);
    }
    else return false;
    return true;
}

std::string Runtime::console(const std::string& line) {
    if (line.starts_with('/')) {
        auto parts = words(line.substr(1));
        if (parts.empty() || parts[0] == "help") {
            std::string help = "/help\tLists the commands of all running mods.";
            for (const auto& plugin : plugins_) if (plugin->active)
                for (const auto& [name, command] : plugin->commands) help += "\n/" + name + "\t" + command.help + " (" + plugin->manifest.id + ")";
            return help;
        }
        for (const auto& plugin : plugins_) {
            const auto found = plugin->commands.find(parts[0]);
            if (!plugin->active || found == plugin->commands.end()) continue;
            Json packed{{"count", parts.size() - 1}};
            for (size_t i = 1; i < parts.size(); ++i) packed["a" + std::to_string(i)] = parts[i];
            const auto result = plugin->lua->invoke_value(found->second.reference, packed);
            return result.is_null() ? std::string() : result.is_string() ? result.get<std::string>() : result.dump(2);
        }
        throw std::runtime_error("Unknown command: /" + parts[0]);
    }
    if (console_ && !console_->active) { deactivate(*console_); console_.reset(); }
    if (!console_) {
        console_ = std::make_unique<Plugin>(this);
        console_->manifest = Manifest::parse({{"id", console_id}, {"name", "Console"}, {"version", "1.0.0"}, {"api_version", MT2FW_API_VERSION},
            {"type", "lua"}, {"entry", "console.lua"}, {"multiplayer", "singleplayer"},
            {"capabilities", {"ui", "input", "world.read", "objects.read", "objects.write", "camera", "time.write", "data"}}});
        console_->directory = root_ / "console";
        fs::create_directories(console_->directory);
        console_->lua = std::make_unique<LuaMod>(*console_);
        console_->staging = console_->patch_staging = false;
        console_->active = true;
    }
    return console_->lua->evaluate(line);
}
}
