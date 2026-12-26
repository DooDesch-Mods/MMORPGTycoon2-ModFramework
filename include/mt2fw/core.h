#pragma once
// Internal runtime declarations. The supported native DLL boundary is plugin.h.
#include "plugin.h"
#include "patches.h"
#include <nlohmann/json.hpp>
#include <filesystem>
#include <fstream>
#include <functional>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <vector>
#include <deque>
#include <mutex>
#include <atomic>

namespace mt2fw {
namespace data { struct Changes; class Files; }
class WindowRows;
class BuildTools;
using Json = nlohmann::json;
namespace fs = std::filesystem;
struct Manifest {
    std::string id, name, version, type, entry, multiplayer;
    std::set<std::string> capabilities;
    std::map<std::string,std::string> dependencies;
    Json source;
    static Manifest parse(const Json& value);
    // The game reads this mod's changes once at startup, or native code stays loaded.
    bool needs_restart() const { return type != "lua" || capabilities.contains("content") || capabilities.contains("data"); }
};
bool version_matches(const std::string& version, const std::string& required);
fs::path confined(const fs::path& root, const fs::path& relative);
inline fs::path confined(const fs::path& root,const std::string& relative){return confined(root,fs::u8path(relative));}
inline fs::path confined(const fs::path& root,const char* relative){return confined(root,fs::u8path(relative));}
inline std::string path_text(const fs::path& path){auto value=path.generic_u8string();return {reinterpret_cast<const char*>(value.data()),value.size()};}
Json read_json(const fs::path& path);
void atomic_json(const fs::path& path, const Json& value);
void store_save_metadata(const fs::path& root, Json metadata, const std::string& identity);
struct LogEntry { std::string mod, level, message; };
// label is the event name, plus file:line of the callback for a Lua mod.
struct Subscription { uint64_t token; std::string event; std::function<void(const Json&)> callback; std::string label; };
// A keyboard shortcut such as "Ctrl+Shift+F8". It fires only with exactly these modifiers held.
struct KeyBinding {
    enum : int { ctrl = 1, shift = 2, alt = 4 };
    int scancode = 0, modifiers = 0;
    bool operator==(const KeyBinding&) const = default;
    // Takes a key name with optional modifiers, or an SDL scancode number.
    static KeyBinding parse(const Json& value);
};
struct Command { int reference; std::string help; };
class LuaMod;
class Runtime;
struct Plugin {
    Runtime* runtime = nullptr;
    Manifest manifest;
    fs::path directory;
    std::unique_ptr<LuaMod> lua;
    MT2FW_Host host{};
    void* native_module = nullptr;
    MT2FW_ShutdownFn native_shutdown = nullptr;
    bool native_loaded = false;
    uint32_t native_pins = 0;
    bool native_shutdown_pending = false, native_retirement_failed = false;
    bool native_retained = false;
    std::vector<Subscription> subscriptions;
    std::vector<PatchRegistration> patch_registrations;
    Json config = Json::object(), config_schema = Json::object();
    std::vector<std::string> config_order; // Settings in the order the mod defined them.
    Json profile_data = Json::object(), world_data = Json::object();
    Json fingerprint;
    Json content_definitions = Json::array();
    bool content_registered = false;
    std::map<std::string,KeyBinding> hotkeys;
    std::unique_ptr<data::Changes> data_changes;
    std::map<std::string,int> exports;
    std::map<std::string,Command> commands;
    std::string error;
    // Last error the mod logged; names the cause when its native load is rejected.
    std::string last_logged_error;
    // Last request of a native mod that failed or whose answer did not fit; the cause when the mod logs none.
    std::string last_failed_request;
    std::string waiting_call, waiting_answer;
    std::mutex answer_gate;
    bool small_buffer_logged = false;
    bool active = false, staging = true;
    // The last time the mod asked, it was not allowed to change the world. Mods for single player switch themselves off then.
    bool world_refused = false;
    uint64_t instance = 0;
    bool patch_staging = true;
    bool provisional = false;
    uint64_t calls = 0;
    double last_ms = 0, total_ms = 0;
    explicit Plugin(Runtime* owner);
    ~Plugin();
};
class Runtime {
public:
    using Adapter = std::function<Json(const std::string&,const Json&)>;
    explicit Runtime(fs::path root, Adapter adapter = {});
    ~Runtime();
    void load();
    bool reload(const std::string& id);
    void request_reload(const std::string& id);
    void end_frame();
    PatchRegistry patches;
    void add_patch(Plugin&,PatchSpec,PatchCallbacks);
    bool remove_patch(Plugin&,const std::string& id);
    Json patch_status() const;
    void set_patch_authority(std::function<bool(const std::string&,std::string&)>);
    bool patch_authorized(const std::string&,std::string&) const;
    uint64_t patch_epoch() const { return patch_epoch_.load(std::memory_order_acquire); }
    void queue_patch_error(const std::string& owner,const std::string& cause);
    void emit(const std::string& event, const Json& args = Json::object());
    Json request(Plugin& plugin, const std::string& operation, const Json& args);
    Json status() const;
    // Runs Lua code, or a mod's command when the line starts with "/". Returns the printed result.
    std::string console(const std::string& line);
    // True while the mod instance that queued an action still runs.
    bool running(const std::string& id,uint64_t instance) const;
    void log(const std::string& mod, const std::string& level, const std::string& message);
    uint64_t subscribe(Plugin& plugin, const std::string& event, std::function<void(const Json&)> callback, const std::string& site = {});
    void unsubscribe(Plugin& plugin, uint64_t token);
    void disable(Plugin& plugin, const std::string& cause);
    bool set_enabled(const std::string& id, bool enabled);
    bool enabled(const std::string& id) const;
    void world_ready(const std::string& identity);
    void world_leave();
    void saved(const std::string& save_identity);
    Json capture_save(const std::string& world) const;
    Json capture_initial_save(const std::string& world) const;
    void save_acknowledged(const Json& metadata,const std::string& identity);
    void check_save(const std::string& save_identity);
    std::vector<std::string> multiplayer_conflicts(const Json& peer) const;
    Json shared_manifest() const;
    Plugin* native_plugin(const MT2FW_Host* host) const;
    void release_native(Plugin& plugin);
    void stop_plugins();
    std::function<bool(Plugin&)> native_retire;
    void set_callback_trace(CallbackTrace* trace) { callback_trace_=trace; patches.callback_trace=trace; }
    std::function<void(const Manifest&,const char*)> mod_notice;
    const fs::path& root() const { return root_; }
    const std::vector<std::unique_ptr<Plugin>>& plugins() const { return plugins_; }
    const std::deque<LogEntry>& logs() const { return logs_; }
    bool rendering = false;
    uint64_t epoch = 0;
    Json object_bindings = Json::object();
    // Changes to the game's own data files. The adapter connects it before load().
    std::unique_ptr<data::Files> data;
    // Rows that mods add to windows of the game.
    std::unique_ptr<WindowRows> window_rows;
    // Buttons that mods add to the build bar of the game.
    std::unique_ptr<BuildTools> build_tools;
    // Edits of the Framework itself, after all mods loaded and before the game gets the changed files.
    std::function<void(data::Files&)> before_data;
    // Notes for a report that a mod stopped or ended the session: mod, version, reason. False when a problem is already noted.
    std::function<bool(const std::string&,const std::string&,const std::string&)> on_problem;
    // Tells the owner of a tool what the player did with it.
    void tool_event(int number, Json event);
    // Whether a tool can be used: its mod runs and has not switched it off.
    bool tool_ready(int number) const;
private:
    fs::path root_;
    Adapter adapter_;
    std::function<bool(const std::string&,std::string&)> patch_authority_;
    mutable std::mutex patch_errors_gate_;
    std::vector<std::pair<std::string,std::string>> patch_errors_;
    std::atomic<uint64_t> patch_epoch_{0};
    std::vector<std::unique_ptr<Plugin>> plugins_;
    std::unique_ptr<Plugin> console_;
    int dispatch_depth_ = 0;
    std::vector<void*> pinned_modules_;
    std::deque<LogEntry> logs_;
    // One append handle for logs/framework.jsonl, opened on the first line and
    // closed with the runtime. log_bytes_ counts the file size for rotation.
    std::mutex log_gate_;
    std::ofstream log_stream_;
    uintmax_t log_bytes_ = 0;
    std::vector<std::string> pending_reload_;
    std::string world_;
    Json settings_ = Json::object();
    Json pending_world_metadata_, last_world_metadata_;
    // World data of all mods as loaded, so a save keeps the data of mods that are not running.
    Json loaded_world_mods_ = Json::object();
    uint64_t next_token_ = 1;
    CallbackTrace* callback_trace_ = nullptr;
    std::unique_ptr<Plugin> prepare(const Manifest& manifest, const fs::path& directory);
    void activate(Plugin& plugin);
    void deactivate(Plugin& plugin);
    Json run_request(Plugin& plugin, const std::string& operation, const Json& args);
    void dispatch(Plugin& plugin, const std::string& event, const Json& args);
    void apply_data(Plugin& plugin);
    void apply_window_rows();
    void apply_build_tools();
    // Operations that need no game: storage, files, JSON, other mods, commands and shortcuts.
    bool service(Plugin& plugin, const std::string& operation, const Json& args, Json& result);
};
}
