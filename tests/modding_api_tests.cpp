// Checks game data edits, tasks, calls between mods, shortcuts, files and the console with a controlled host.
#include "mt2fw/core.h"
#include "data_document.h"
#include "data_files.h"
#include "build_tools.h"
#include "window_rows.h"
#include <chrono>
#include <fstream>
#include <iostream>
#include <thread>

using namespace mt2fw;
namespace {
int checks = 0;
void expect(bool result, const std::string& cause) { ++checks; if (!result) throw std::runtime_error(cause); }
template<class Call> void rejects(Call call, const std::string& cause) {
    try { call(); } catch (const std::exception& error) {
        expect(std::string(error.what()).find(cause) != std::string::npos, "Wrong cause, expected \"" + cause + "\": " + error.what());
        return;
    }
    throw std::runtime_error("Expected rejection did not occur: " + cause);
}
void write(const fs::path& file, const std::string& text) {
    fs::create_directories(file.parent_path());
    std::ofstream stream(file, std::ios::binary);
    stream << text;
    stream.close();
    if (!stream) throw std::runtime_error("Cannot write fixture: " + path_text(file));
}
std::string read(const fs::path& file) {
    std::ifstream stream(file, std::ios::binary);
    if (!stream) throw std::runtime_error("Cannot read result: " + path_text(file));
    return {std::istreambuf_iterator<char>{stream}, {}};
}
const std::string nodes = R"(# Nodes
mmoNetworkNodeDefinition
{
	name "Wan"; # keep this comment
	tooltip "a \"quoted; {text}\""
	capacity 20;
	reach 500.0;
	kinds { value 1; value 2; }
}
mmoNetworkNodeDefinition {
	name "Hub"
	capacity 40
	size 1.0 2.0 3.0;
	empty;
	transient true;
}
)";

void documents() {
    using data::Document;
    const std::string wan = "mmoNetworkNodeDefinition[name=Wan]";
    Document document(nodes);
    expect(document.get("mmoNetworkNodeDefinition/capacity") == Json({20, 40}), "Values are missing");
    expect(document.get("mmoNetworkNodeDefinition[2]/name") == Json({"Hub"}), "Index selects another block");
    expect(document.get("**/value") == Json({1, 2}) && document.get("*/kinds/value[2]") == Json({2}), "Wildcards differ");
    expect(document.get(wan + "/tooltip") == Json({"a \"quoted; {text}\""}), "Escaped text changed");
    expect(document.get("mmoNetworkNodeDefinition[2]/transient") == Json({true}), "Boolean changed");
    expect(document.get("mmoNetworkNodeDefinition[2]/size") == Json({"1.0 2.0 3.0"}), "Number list changed");
    expect(document.get("missing/value").empty(), "Missing value was invented");

    expect(document.set(wan + "/capacity", 9999) == 1, "Wrong change count");
    auto expected = nodes;
    expected.replace(expected.find("capacity 20"), 11, "capacity 9999");
    expect(document.text() == expected, "An edit changed other text");
    document.set(wan + "/tooltip", "say \"hi\"");
    expect(document.get(wan + "/tooltip") == Json({"say \"hi\""}), "Quotes were lost");
    document.set("mmoNetworkNodeDefinition[2]/size", {4, 5.5, 6});
    expect(document.get("mmoNetworkNodeDefinition[2]/size") == Json({"4 5.5 6"}), "List was not written");
    document.set("mmoNetworkNodeDefinition[2]/empty", 3);
    expect(document.get("mmoNetworkNodeDefinition[2]/empty") == Json({3}), "Empty statement got no value");
    expect(document.set_each("mmoNetworkNodeDefinition/capacity", {1, 2}) == 2 && document.get("*/capacity") == Json({1, 2}), "Values went to other matches");
    expect(document.insert(wan, "\tcost 7;") == 1 && document.get(wan + "/cost") == Json({7}), "Statement was not inserted");
    document.insert("", "mmoNetworkNodeDefinition { name \"New\"; }");
    expect(document.get("mmoNetworkNodeDefinition/name").size() == 3, "Block was not added");
    expect(document.remove("**/value") == 2 && document.get("**/value").empty(), "Values were not removed");
    expect(document.remove(wan) == 1 && document.get("mmoNetworkNodeDefinition/name") == Json({"Hub", "New"}), "Block was not removed");

    rejects([&] { document.set("nothing/here", 1); }, "matched nothing: nothing/here");
    rejects([&] { document.set("mmoNetworkNodeDefinition", 1); }, "names a block");
    rejects([&] { document.set("*/capacity", "1; } evil {"); }, "without quotes");
    rejects([&] { document.insert("", "block {"); }, "unbalanced");
    rejects([&] { document.insert("", "} block {"); }, "unbalanced");
    rejects([&] { document.get("a//b"); }, "empty part");
    rejects([&] { document.get("a[0]"); }, "from 1");
    Document unbalanced("a { b 1; } }\nc 2;");
    expect(unbalanced.get("c") == Json({2}), "An extra brace hid later values");
    Document open("a { b 1;");
    expect(open.set("a/b", 2) == 1 && open.text() == "a { b 2;", "An open block was damaged");
}

struct Host {
    fs::path root;
    std::map<std::string, std::string> game{{"network.def", nodes}, {"icons/a.png", "original"}, {"folder/b.def", "b 1;"}};
    std::vector<fs::path> mounted;
    std::map<std::string, std::string> served;
    std::vector<std::string> held;        // the first attempt finds the file locked
    std::map<std::string, int> blocked;   // reads for which a changed file does not reach the game
    std::map<std::string, Json> actions;
    std::vector<std::string> notices;
    Json row_state = Json::object();
    Json tool_state = Json::object();
    std::unique_ptr<Runtime> runtime;
    std::function<void(Runtime&)> prepare;   // runs before the mods load
    explicit Host(const std::string& name) : root(fs::current_path() / "evidence" / ("modding-api-" + name + "-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()))) {}
    void mod(const std::string& id, const std::string& script, std::vector<std::string> capabilities = {}, Json more = Json::object()) {
        Json manifest{{"id", id}, {"name", id}, {"version", "1.0.0"}, {"api_version", "1.4.0"}, {"type", "lua"}, {"entry", "main.lua"},
            {"capabilities", capabilities.empty() ? Json::array() : Json(capabilities)}, {"multiplayer", "shared"}};
        manifest.update(more);
        write(root / "mods" / id / "main.lua", script);
        atomic_json(root / "mods" / id / "mod.json", manifest);
    }
    Runtime& start() {
        runtime = std::make_unique<Runtime>(root, [this](const std::string& op, const Json& args) -> Json {
            if (op == "actions.place") { actions["one"] = {{"id", "one"}, {"status", "accepted"}}; return actions["one"]; }
            if (op == "actions.status") return actions.at(args.at("id"));
            if (op == "content.register") return {{"registered", args.at("definitions").size()}};
            if (op == "ui.rows") { row_state = args; return {{"available", args.at("available")}, {"visible", true}, {"clicked", {"open"}}, {"checked", Json::object()}, {"uid", "7"}}; }
            if (op == "tools.state") { tool_state = args; return {{"selected", true}, {"x", 1.0}, {"y", 2.0}, {"z", 3.0}}; }
            if (op == "ui.notify") { notices.push_back(args.at("text")); return true; }
            if (op == "world.status") return {{"loaded", true}, {"name", "Fixture"}, {"epoch", 1}};
            throw std::runtime_error("Unexpected fixture operation: " + op);
        });
        runtime->data->source = [this](const std::string& path) -> std::optional<std::string> {
            const auto found = game.find(path);
            return found == game.end() ? std::nullopt : std::optional(found->second);
        };
        runtime->data->source_list = [](const std::string& folder) { if (folder == "i18n") return std::vector<std::string>{"english/", "german/"}; return folder.empty() ? std::vector<std::string>{"network.def", "folder/"} : std::vector<std::string>{"b.def"}; };
        runtime->data->mount = [this](const std::vector<fs::path>& folders) { mounted = folders; };
        runtime->data->serve = [this](const std::map<std::string, std::string_view>& texts) { for (const auto& [path, text] : texts) served[path] = std::string(text); };
        runtime->data->hold = [this](const fs::path& path) { held.push_back(path.filename().string()); return held.size() > 1; };
        runtime->data->peek = [this](const std::string& path, size_t limit) -> std::optional<data::Part> {
            std::optional<std::string> found;
            if (const auto original = game.find(path); original != game.end()) found = original->second;
            if (const auto held = blocked.find(path); held == blocked.end() || held->second-- <= 0) {
                for (const auto& folder : mounted) if (fs::is_regular_file(folder / path)) found = read(folder / path);
                if (const auto text = served.find(path); text != served.end()) found = text->second;
            }
            if (!found) return std::nullopt;
            return data::Part{found->size(), found->substr(0, limit)};
        };
        runtime->set_patch_authority([](const std::string&, std::string&) { return true; });
        if (prepare) prepare(*runtime);
        runtime->load();
        return *runtime;
    }
    Plugin& plugin(const std::string& id) {
        for (auto& plugin : runtime->plugins()) if (plugin->manifest.id == id) return *plugin;
        throw std::runtime_error("Fixture mod is missing: " + id);
    }
    bool logged(const std::string& text) {
        for (auto& line : runtime->logs()) if (line.message.find(text) != std::string::npos) return true;
        return false;
    }
    void active(const std::string& id) { expect(plugin(id).active, id + " stopped: " + plugin(id).error); }
};

void data_mods() {
    Host host("data");
    const std::string wan = "'mmoNetworkNodeDefinition[name=Wan]/";
    host.mod("a.first", "assert(mt2.data.set('network.def', " + wan + "capacity', 100) == 1)\n"
        "mt2.data.set('network.def', " + wan + "reach', function(old, i) assert(old == 500.0 and i == 1) return old * 2 end)\n"
        "assert(mt2.data.list('')[1] == 'folder/' and mt2.data.list('folder')[1] == 'b.def')\n"
        "mt2.data.write('folder/new.def', 'x 1;')\n"
        "mt2.events.on('world_ready', function() local ok, cause = pcall(mt2.data.write, 'late.def', 'x') assert(not ok and cause:find('once at startup')) end)", {"data"});
    host.mod("b.second", "assert(mt2.data.get('network.def', " + wan + "reach')[1] == 1000)\n"
        "mt2.data.set('network.def', " + wan + "capacity', 300)\nassert(mt2.data.overlay('files') == 2)", {"data"});
    write(host.root / "mods/b.second/files/icons/a.png", "replacement");
    write(host.root / "mods/b.second/files/folder/new.def", "x 2;");
    host.mod("c.broken", "mt2.data.set('network.def', " + wan + "capacity', 1)\nerror('stop here')", {"data"});
    host.mod("d.local", "mt2.data.overlay('look')\nlocal ok, cause = pcall(mt2.data.set, 'network.def', '*/capacity', 1)\nassert(not ok and cause:find('local mod'))", {"data"}, {{"multiplayer", "local"}});
    write(host.root / "mods/d.local/look/icons/new.png", "picture");
    host.mod("e.none", "local ok, cause = pcall(mt2.data.read, 'network.def') assert(not ok and cause:find('Missing capability: data'))");
    host.mod("f.escape", "for _, path in ipairs({'../x', 'user/save/x', 'a\\\\b', '/x', 'C:x', 'a//b'}) do assert(not pcall(mt2.data.write, path, 'x'), path) end", {"data"});
    write(host.root / "cache/data/stale.def", "old");
    auto& runtime = host.start();
    for (const char* id : {"a.first", "b.second", "d.local", "e.none", "f.escape"}) host.active(id);
    expect(!host.plugin("c.broken").active, "A failing script kept running");
    runtime.world_ready("Fixture");
    host.active("a.first");

    const auto cache = host.root / "cache/data";
    const auto text = read(cache / "network.def");
    expect(text.find("capacity 300;") != std::string::npos && text.find("reach 1000;") != std::string::npos, "Edits of two mods were not combined: " + text);
    expect(text.find("# keep this comment") != std::string::npos && text.find("capacity 40") != std::string::npos, "Untouched text changed");
    expect(!fs::exists(cache / "stale.def") && !fs::exists(cache / "folder/new.def"), "Old or replaced files were handed to the game");
    expect(host.mounted.size() == 3 && host.mounted.back() == cache, "Changed files are not on top");
    expect(host.logged("a.first sets 100, b.second sets 300"), "Conflicting values were not reported");
    expect(host.logged("folder/new.def from a.first is replaced by b.second"), "Replaced file was not reported");
    const auto manifest = runtime.shared_manifest();
    expect(manifest.back().at("id") == "mt2fw.data" && manifest.back().at("sha256") == runtime.data->shared_digest(), "Peers cannot compare game data");
    expect(!runtime.reload("a.first"), "A data mod reloaded although the game keeps the old data");

    Host visual("visual");
    visual.mod("a.look", "mt2.data.write('icons/a.png', 'new')", {"data"}, {{"multiplayer", "local"}});
    visual.start();
    visual.active("a.look");
    expect(visual.runtime->data->count() == 1 && visual.runtime->shared_manifest().empty(), "A picture blocks multiplayer");
}

void lost_data() {
    const auto prepare = [](Host& host) {
        host.mod("a.data", "mt2.data.write('folder/b.def', 'b 2;') mt2.data.write('folder/c.def', 'c 1;')", {"data"});
        host.mod("b.look", "mt2.data.overlay('files')", {"data"}, {{"multiplayer", "local"}});
        write(host.root / "mods/b.look/files/icons/a.png", "replaced");
    };
    Host good("data-arrives");
    prepare(good);
    good.blocked = {{"folder/b.def", 2}, {"icons/a.png", 1}};
    const auto copy = good.root / "cache/data/folder/c.def";
    write(copy, "c 1;");
    fs::last_write_time(copy, fs::last_write_time(copy) - std::chrono::hours(1));
    const auto before = fs::last_write_time(copy);
    good.start();
    expect(good.served == std::map<std::string, std::string>{{"folder/b.def", "b 2;"}, {"folder/c.def", "c 1;"}}, "Changed texts are not served from memory");
    expect(good.held.size() > 1 && good.held.front() == "a.png", "Files of an overlay are not kept open");
    expect(!good.logged("does not get"), "A file that arrived late was reported as lost");
    expect(fs::last_write_time(copy) == before, "An unchanged copy was written again");

    Host bad("data-lost");
    prepare(bad);
    bad.blocked = {{"folder/b.def", 1000}, {"icons/a.png", 1000}};
    bad.start();
    expect(bad.logged("The game does not get the changed file folder/b.def from a.data: it gets other content"), "A lost text was not reported");
    expect(bad.logged("The game does not get the changed file icons/a.png from b.look"), "A lost picture was not reported");
    expect(bad.runtime->data->shared_digest() != good.runtime->data->shared_digest(), "A lost file keeps the shared digest");
}

void shared_content() {
    Host host("content");
    host.mod("a.props", "mt2.content.register({{id='a.props:rock', name='Rock', variant='a_rock', model='assets/rock.vmb', material='assets/rock.mat'}})", {"content"});
    write(host.root / "mods/a.props/assets/rock.vmb", "model one");
    write(host.root / "mods/a.props/assets/rock.mat", "grey");
    auto& runtime = host.start();
    host.active("a.props");
    const auto shared = runtime.data->shared_digest();
    expect(!shared.empty() && runtime.data->report().at("shared_sha256") == shared && runtime.shared_manifest().back().at("sha256") == shared, "Added scenery is missing in the shared digest");

    const auto a = host.root / "mods/a.props", b = host.root / "other";
    write(b / "assets/rock.vmb", "model one");
    write(b / "assets/tree.vmb", "model two");
    const Json rock = Json::array({{{"id", "a.props:rock"}, {"name", "Stein"}, {"variant", "a_rock"}, {"model", "assets/rock.vmb"}, {"material", "assets/blue.mat"}}});
    const Json tree = Json::array({{{"id", "b.props:tree"}, {"variant", "b_tree"}, {"model", "assets/tree.vmb"}, {"material", "assets/tree.mat"}}});
    data::Files first, second;
    first.content(rock, b);
    expect(first.shared_digest() == shared, "Name, material or folder of scenery blocks multiplayer");
    first.content(tree, b);
    second.content(tree, b);
    second.content(rock, a);
    expect(first.shared_digest() == second.shared_digest() && first.shared_digest() != shared, "The order of mods changes the shared digest");
    write(b / "assets/rock.vmb", "model changed");
    data::Files changed;
    changed.content(rock, b);
    expect(changed.shared_digest() != shared, "Another model has the same shared digest");
}

void update(Runtime& runtime, int times = 1) {
    for (int i = 0; i < times; ++i) { std::this_thread::sleep_for(std::chrono::milliseconds(6)); runtime.emit("update", {{"dt", .006}, {"epoch", 1}}); }
}

void tasks() {
    Host host("tasks");
    host.mod("a.tasks", R"(
local steps = {}
local function step(name) steps[#steps + 1] = name mt2.storage.set('steps', table.concat(steps, ',')) end
mt2.timer.after(0, function() step('after') end)
local count, every = 0, nil
every = mt2.timer.every(0.001, function() count = count + 1 if count == 3 then step('every') assert(mt2.timer.cancel(every)) end end)
assert(not mt2.timer.cancel(999))
mt2.task.run(function(argument)
    step(argument)
    local world = mt2.task.wait_event('world_ready')
    step(world.name)
    mt2.task.wait(0.001)
    assert(mt2.task.wait_event('saved', 0.001) == nil)
    step('timeout')
    local result = mt2.task.wait_action(mt2.actions.place('x', 1, 2, 3))
    step(result.status)
end, 'begin')
local stopped = mt2.task.run(function() mt2.task.wait(0) step('never') end)
assert(mt2.task.cancel(stopped))
assert(not pcall(mt2.task.wait, 1))
)", {"objects.write"});
    host.mod("b.fails", "mt2.task.run(function()\n mt2.task.wait(0)\n local value = nil\n return value.field\nend)");
    host.mod("c.loops", "mt2.task.run(function() mt2.task.wait(0) while true do pcall(function() while true do end end) end end)");
    host.mod("d.nested", "mt2.events.on('world_ready', function() while true do coroutine.resume(coroutine.create(function() while true do end end)) end end)");
    auto& runtime = host.start();
    for (const char* id : {"a.tasks", "b.fails", "c.loops", "d.nested"}) host.active(id);
    update(runtime, 5);
    expect(!host.plugin("b.fails").active && host.plugin("b.fails").error.find("main.lua:4:") != std::string::npos, "Task error lost its line: " + host.plugin("b.fails").error);
    expect(host.plugin("c.loops").error.find("instruction budget") != std::string::npos, "An endless loop in a task was not stopped: " + host.plugin("c.loops").error);
    runtime.world_ready("Fixture");
    expect(host.plugin("d.nested").error.find("instruction budget") != std::string::npos, "Endless coroutines were not stopped: " + host.plugin("d.nested").error);
    update(runtime, 6);
    host.actions["one"]["status"] = "confirmed";
    runtime.emit("action_completed", {{"id", "other"}, {"status", "rejected"}});
    runtime.emit("action_completed", host.actions["one"]);
    host.active("a.tasks");
    const auto steps = host.plugin("a.tasks").profile_data.value("steps", "");
    expect(steps == "begin,after,every,Fixture,timeout,confirmed", "Task order differs: " + steps);
}

void services() {
    Host host("services");
    host.mod("a.library", R"(
mt2.mods.export('add', function(a, b, c) assert(c == nil) return a + b end)
mt2.mods.export('fail', function() error('library problem') end)
mt2.mods.export('ping', function(n) return mt2.mods.call('b.user', 'pong', n) end)
mt2.commands.add('sum', 'Adds two numbers', function(a, b) return a + b end)
mt2.events.on('b.user:hello', function(event) mt2.storage.set('heard', event.text) end)
assert(not pcall(mt2.commands.add, 'help', 'x', function() end))
)");
    host.mod("b.user", R"(
assert(mt2.mods.call('a.library', 'add', 2, 3, nil) == 5)
local ok, cause = pcall(mt2.mods.call, 'a.library', 'fail')
assert(not ok and cause:find('library problem'), cause)
assert(not pcall(mt2.mods.call, 'a.library', 'missing') and not pcall(mt2.mods.call, 'x.y', 'add'))
mt2.mods.export('pong', function(n) if n == 0 then return 'done' end return mt2.mods.call('a.library', 'ping', n - 1) end)
assert(mt2.mods.get('x.y') == nil and mt2.mods.get('a.library').exports[1] == 'add')
assert(mt2.files.text('note.txt') == 'hi' and mt2.files.json('data/values.json').list[2] == 5)
assert(mt2.files.list()[1] == 'data/' and not pcall(mt2.files.text, '../a.library/main.lua'))
assert(mt2.json.decode(mt2.json.encode({a = {1, 2}})).a[2] == 2)
mt2.storage.set('one', 1) mt2.storage.set('two', 2)
assert(#mt2.storage.keys() == 2 and mt2.storage.remove('one') and not mt2.storage.remove('one'))
mt2.config.define('mode', {type = 'string', default = 'a', options = {'a', 'b'}})
assert(not pcall(mt2.config.set, 'mode', 'c'))
mt2.events.on('config_changed', function(event) mt2.storage.set('changed', event.old .. event.value) end)
mt2.events.on('world_ready', function()
    mt2.events.emit('b.user:hello', {text = 'hey'})
    assert(not pcall(mt2.events.emit, 'a.library:hello'))
    assert(mt2.mods.call('a.library', 'ping', 3) == 'done')
    local ok, cause = pcall(mt2.mods.call, 'a.library', 'ping', 50)
    assert(not ok and cause:find('too deeply'), cause)
    mt2.ui.notify('hello')
end)
mt2.input.bind('open', 'Ctrl+Shift+F8', function() end)
mt2.input.bind('old', 66, function() end)
assert(not pcall(mt2.input.bind, 'x', 'F10', function() end) and not pcall(mt2.input.bind, 'x', 'Hyper+A', function() end))
)", {"ui", "input"});
    write(host.root / "mods/b.user/note.txt", "hi");
    write(host.root / "mods/b.user/data/values.json", R"({"list":[4,5]})");
    host.mod("c.keys", "mt2.input.bind('free', 'F8', function() end)\nlocal ok, cause = pcall(mt2.input.bind, 'taken', 'shift+ctrl+f8', function() end)\nassert(not ok and cause:find('b.user'))", {"input"});
    host.mod("d.trace", "local function inner() error('deep problem') end\nmt2.events.on('world_ready', function()\n inner()\nend)");
    auto& runtime = host.start();
    for (const char* id : {"a.library", "b.user", "c.keys"}) host.active(id);
    runtime.world_ready("Fixture");
    host.active("a.library");
    host.active("b.user");
    expect(host.plugin("a.library").profile_data.at("heard") == "hey", "Mod event was lost");
    expect(host.notices.size() == 1, "Notice needs a render callback");
    expect(host.plugin("b.user").hotkeys.at("open") == KeyBinding{65, KeyBinding::ctrl | KeyBinding::shift} && host.plugin("b.user").hotkeys.at("old") == KeyBinding{66, 0}, "Shortcut was read wrong");
    const auto& trace = host.plugin("d.trace").error;
    expect(trace.find("main.lua:1: deep problem") != std::string::npos && trace.find("main.lua:3:") != std::string::npos, "Error has no call stack: " + trace);
    runtime.request(host.plugin("b.user"), "config.set", {{"key", "mode"}, {"value", "b"}});
    expect(host.plugin("b.user").profile_data.at("changed") == "ab", "Setting change was not reported");

    expect(runtime.console("1 + 2") == "3" && runtime.console("x = 4").empty() && runtime.console("x, 'a'") == "4\ta", "Console result differs");
    expect(runtime.console("mt2.world.status().name") == "Fixture" && runtime.console("print").find("function") == 0, "Console cannot use the API");
    expect(runtime.console("/sum 2 3") == "5" && runtime.console("/help").find("/sum\tAdds two numbers (a.library)") != std::string::npos, "Command differs");
    rejects([&] { runtime.console("/none"); }, "Unknown command");
    rejects([&] { runtime.console("error('typed')"); }, "typed");
    rejects([&] { runtime.console("while true do end"); }, "budget");
    expect(runtime.console("x") == "4", "A console error lost the session");
    runtime.console("mt2.timer.after(0, function() fired = true end)");
    update(runtime, 2);
    expect(runtime.console("fired") == "true", "Console timers do not run");
    expect(runtime.reload("a.library") && runtime.console("/sum 1 1") == "2", "Reload lost the command");
    expect(runtime.status().at("mods").size() == 4, "The console is listed as a mod");
}
// The tabs of the two windows that take rows, reduced to what the rows depend on.
std::string window_file(const std::string& root, const std::string& tab) {
    return root + "\n{\n\tdims 400 490;\n\tcontent\n\t{\n\t\tmmoMultiTabView\n\t\t{\n\t\t\tpages\n\t\t\t{\n\t\t\t\tmmoView { id \"{other}\"; dims 400 460; content { } }\n"
        "\t\t\t\tmmoView\n\t\t\t\t{\n\t\t\t\t\tid \"" + tab + "\";\n\t\t\t\t\tdims 400 460;\n\t\t\t\t\tcontent\n\t\t\t\t\t{\n\t\t\t\t\t\tmmoTextPane { id own; }\n\t\t\t\t\t}\n\t\t\t\t}\n\t\t\t}\n\t\t}\n\t}\n}\n";
}
void window_rows() {
    Host host("window-rows");
    host.game["info_npc.win"] = window_file("mmoNPCInfoWindow", "{npcinfo_tab_quests}");
    host.game["info_zone.win"] = "mmoZoneInfoWindow { dims 1 2; }";
    host.mod("a.quests", R"lua(
local rows = {{id="state", type="text"}, {id="open", type="button", text="Open"}}
assert(mt2.ui.add_rows("npc.quests", rows))
assert(not pcall(mt2.ui.add_rows, "npc.quests", rows))
local ok, cause = pcall(mt2.ui.add_rows, "nowhere", rows) assert(not ok and cause:find("Known places: npc.quests"))
assert(not pcall(mt2.ui.add_rows, "zone.general", {{id="a b", type="text"}}))
assert(not pcall(mt2.ui.add_rows, "zone.general", {{id="a", type="checkbox", text='say "hi"'}}))
mt2.events.on("render", function()
    local result = mt2.ui.rows("npc.quests", {state={text="1 quest waits"}})
    assert(result.visible and result.uid == "7" and result.clicked[1] == "open")
    assert(not pcall(mt2.ui.rows, "npc.quests", {other={}}))
    assert(not pcall(mt2.ui.add_rows, "npc.quests", rows))
    mt2.storage.set("drawn", true)
end))lua", {"ui"});
    host.mod("b.more", "assert(mt2.ui.add_rows('npc.quests', {{id='hunt', type='checkbox', text='Hunting ground'}, {id='x', type='text'}, {id='y', type='text'}}))", {"ui"}, {{"multiplayer", "local"}});
    host.mod("c.late", "assert(mt2.ui.add_rows('npc.quests', {{id='x', type='text'}}) == false)\nassert(mt2.ui.add_rows('zone.general', {{id='x', type='text'}}))", {"ui"});
    host.mod("d.none", "local ok, cause = pcall(mt2.ui.add_rows, 'npc.quests', {{id='x', type='text'}}) assert(not ok and cause:find('Missing capability: ui'))");
    host.mod("e.broken", "mt2.ui.add_rows('zone.general', {{id='x', type='text'}})\nerror('stop here')", {"ui"});
    auto& runtime = host.start();
    for (const char* id : {"a.quests", "b.more", "c.late", "d.none"}) host.active(id);
    data::Document document(read(host.root / "cache/data/info_npc.win"));
    const std::string page = "mmoNPCInfoWindow/content/mmoMultiTabView/pages/mmoView";
    expect(document.get("mmoNPCInfoWindow/dims") == Json({"400 650"}) && document.get(page + "/dims") == Json({"400 460", "400 620"}), "The window did not grow by its rows");
    expect(document.get(page + "[2]/content/*/id") == Json({"own", "mt2fw_row_0", "mt2fw_row_1", "mt2fw_row_1_label", "mt2fw_row_2", "mt2fw_row_3", "mt2fw_row_4"}), "Rows differ");
    expect(document.get("**/mmoButtonPane/command") == Json({"MessageTo Mode MT2FWRow mt2fw_row_1"}) && document.get("**/mmoCheckbox/label") == Json({"Hunting ground"}), "Row controls differ");
    expect(!fs::exists(host.root / "cache/data/info_zone.win") && host.logged("Mod rows are missing in zone.general"), "An unknown layout changed the window");
    expect(runtime.window_rows->rows("zone.general").size() == 1, "A failed mod left its rows");
    expect(runtime.shared_manifest().dump().find("mt2fw.data") == std::string::npos, "Window rows block multiplayer");
    const auto draw = [&] { runtime.rendering = true; runtime.emit("render", {{"dt", 0.01}}); runtime.rendering = false; };
    draw(); host.active("a.quests");
    expect(host.plugin("a.quests").profile_data.value("drawn", false), "Rows were not drawn");
    expect(host.row_state.at("available") == true && host.row_state.at("rows")[0].at("text") == "1 quest waits" && host.row_state.at("rows")[1].at("text") == "Open" &&
        host.row_state.at("rows")[1].at("visible") == true && host.row_state.at("window") == "info_npc", "Row state differs");
    expect(runtime.reload("a.quests"), "A mod with rows cannot reload"); draw(); host.active("a.quests");
    write(host.root / "mods/a.quests/main.lua", "mt2.ui.add_rows('npc.quests', {{id='new', type='text'}})");
    expect(!runtime.reload("a.quests") && host.logged("Restart the game to change the rows"), "Changed rows were accepted without a restart");
}
std::string bar_tab(const std::string& name, const std::vector<int>& used) {
    std::string result = "mmoActionBarContent { id \"" + name + "\"; configuration {\n";
    for (const int slot : used) result += "mmoActionBarButtonConfiguration { slot " + std::to_string(slot) + "; itemName \"@Game\"; }\n";
    return result + "} }\n";
}
void build_tools() {
    Host host("build-tools");
    std::string bar = "mmoActionBar { id \"OnFoot\"; tab { } actionBarContent { } }\nmmoActionBar\n{\nid \"Edit\";\ntab\n{\nmmoActionBarTab { name \"Interact\"; key \"k\"; }\n}\nactionBarContent\n{\n";
    for (const char* name : {"Interact", "Scenery", "Buildings", "Paths", "NPCs", "Grid", "Network"}) bar += bar_tab(name, {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11});
    host.game["actionbars.win"] = bar + bar_tab("Terrain", {0, 1, 2, 3, 5, 6, 7, 8, 9, 10, 11}) + "}\n}\n";
    host.game["CursorBehaviours.txt"] = "mmoCursorBehaviourDestroy { name \"@Destroy\"; }\n";
    host.game["EditInventory.cfg"] = "Inventory\n{\n\tItem \"@Destroy\";\n\t# Item \"@Old\";\n\tItem \"@Respawns\"\n\t# Item \"@Block\"\n\tItem \"@Menu\";\n}\n";
    host.game["i18n/english/00-base.vrt"] = "item_destroy_displayname \"Destroy\"";
    host.game["i18n/german/00-base.vrt"] = "item_destroy_displayname \"Zerstören\"\n";
    auto png = std::string("\x89PNG\r\n\x1a\n\0\0\0\rIHDR\0\0\0\x20\0\0\0\x20", 24) + std::string(32, 'x');
    write(host.root / "mods/a.weather/cloud.png", png);
    host.mod("a.weather", R"lua(
local cloud = {id="clouds", name={english="Clouds", german="Wolken"}, description="Line one\nline two", icon="cloud.png", tab="Terrain", radius=45,
    choices={{id="rain", name="Rain", icon="cloud.png"}, {id="snow", name="Snow", icon="icon-inspect"}}}
assert(mt2.tools.add(cloud))
local function refused(changes, expected)
    local copy = {}
    for key, value in pairs(cloud) do copy[key] = value end
    copy.id = "other"
    for key, value in pairs(changes) do copy[key] = value end
    local ok, cause = pcall(mt2.tools.add, copy)
    assert(not ok and cause:find(expected, 1, true), tostring(cause))
end
refused({id="clouds"}, "used twice")
refused({id="a b"}, "Tool IDs take")
refused({name='say "hi"'}, "cannot contain quotes")
refused({name={german="Wolken"}}, "needs a text for english")
refused({icon="missing.png"}, "not found")
refused({icon="main.lua"}, "icon material")
refused({tab="Mods"}, "Unknown build bar tab")
refused({radius=501}, "0 to 500")
refused({sounds=1}, "true or false")
refused({type="button"}, "no choices")
refused({choices={cloud.choices[1]}}, "at least two")
refused({choices={cloud.choices[1], cloud.choices[1]}}, "used twice")
assert(mt2.tools.add({id="window", name="Weather", icon="icon-inspect", type="button"}))
local seen = {}
mt2.tools.on("clouds", function(event)
    seen[#seen + 1] = event.action .. ":" .. tostring(event.choice) .. ":" .. tostring(event.x) .. ":" .. tostring(event.thing)
    mt2.storage.set("seen", table.concat(seen, " "))
end)
mt2.tools.on("window", function(event) mt2.storage.set("window", event.action) end)
mt2.events.on("world_ready", function()
    local state = mt2.tools.state("clouds")
    assert(state.available and state.selected and state.choice == "rain" and state.x == 1)
    assert(not pcall(mt2.tools.state, "nothing"))
    assert(not pcall(mt2.tools.add, cloud))
    assert(not pcall(mt2.tools.update, "clouds", {radius=60, choice="hail"}))
    assert(mt2.tools.update("clouds", {choice="snow"}))
    assert(mt2.tools.things("clouds", {{id="far", x=10, z=0, radius=20}, {id="near", x=2, z=0, radius=20}}))
    assert(not pcall(mt2.tools.things, "clouds", {{id="", x=0, z=0, radius=1}}))
end))lua", {"ui"}, {{"multiplayer", "local"}});
    host.mod("b.many", "for i = 1, 6 do assert(mt2.tools.add({id='t' .. i, name='T' .. i, icon='icon-inspect', tab='Terrain'})) end\nassert(not pcall(mt2.tools.add, {id='t7', name='T7', icon='icon-inspect'}))", {"ui"});
    for (const char* id : {"c.many", "d.many", "e.many"}) host.mod(id, "for i = 1, 6 do mt2.tools.add({id='t' .. i, name='T' .. i, icon='icon-inspect'}) end", {"ui"});
    host.mod("f.none", "local ok, cause = pcall(mt2.tools.add, {id='x', name='X', icon='icon-inspect'}) assert(not ok and cause:find('Missing capability: ui'))");
    host.mod("g.broken", "mt2.tools.add({id='x', name='X', icon='icon-inspect'})\nerror('stop here')", {"ui"});
    host.game["materials/icon-inspect.mat"] = "Material{\n\ttexture \"icons/inspect.png\" clampUV\n}\n";
    host.game["icons/inspect.png"] = "game icon";
    host.prepare = [](Runtime& runtime) { runtime.build_tools->tooltip_picture = [](const std::string& icon) { return "tooltip of " + icon; }; };
    auto& runtime = host.start();
    for (const char* id : {"a.weather", "b.many", "c.many", "d.many", "e.many", "f.none"}) host.active(id);
    const auto& tools = runtime.build_tools->tools();
    expect(tools.size() == 26, "A failed mod left a tool, or one is missing: " + std::to_string(tools.size()));
    expect(tools[0].tab == "Terrain" && tools[0].slot == 4, "The wanted tab was not used");
    expect(tools[1].tab == "MT2FWMods" && tools[1].slot == 0 && tools[2].tab == "MT2FWMods" && tools[2].slot == 1, "A full tab did not lead to the shared tab");
    expect(tools[12].tab == "MT2FWMods2" && tools[12].slot == 0 && tools[22].slot == 10 && tools[23].slot == -1, "The second shared tab differs");
    expect(host.logged("The build bar has no room left for the tool t4"), "A tool without room was not reported");
    data::Document bars(read(host.root / "cache/data/actionbars.win"));
    const std::string edit = "mmoActionBar[id=Edit]", shared = edit + "/actionBarContent/mmoActionBarContent[id=MT2FWMods]/configuration/mmoActionBarButtonConfiguration";
    expect(bars.get(edit + "/tab/mmoActionBarTab/name") == Json({"Interact", "MT2FWMods", "MT2FWMods2"}), "The shared tabs differ");
    expect(bars.get(shared + "/slot").size() == 12 && bars.get(shared + "[slot=11]/itemName") == Json({"@Destroy"}), "The shared tab has no demolition tool");
    expect(bars.get(edit + "/actionBarContent/mmoActionBarContent[id=Terrain]/configuration/mmoActionBarButtonConfiguration[slot=4]/itemName") == Json({"@mt2fw_tool_0"}), "The button points at another tool");
    data::Document behaviours(read(host.root / "cache/data/CursorBehaviours.txt"));
    expect(behaviours.get("mmoCursorBehaviourCheatDetect[name=@mt2fw_tool_0]/radius") == Json({45}) && behaviours.get("mmoCursorBehaviourDestroy/name").size() == 1, "The tool entry differs");
    expect(behaviours.get("mmoCursorBehaviourCheatDetect[name=@mt2fw_tool_0]/megaTooltipImageName") == Json({"icons/mt2fw_tool_0_tooltip.png"}), "The tool has no picture for its tooltip");
    expect(read(host.root / "cache/data/icons/mt2fw_tool_0_tooltip.png") == "tooltip of " + png && read(host.root / "cache/data/icons/mt2fw_tool_1_tooltip.png") == "tooltip of game icon",
        "The tooltip shows another icon");
    const auto carried = data::Document(read(host.root / "cache/data/EditInventory.cfg")).get("Inventory/Item");
    expect(carried.size() == 26 && carried[1] == "@Respawns" && carried[3] == "@mt2fw_tool_0" && carried[25] == "@mt2fw_tool_22", "The player does not carry the tools: " + carried.dump());
    const auto german = read(host.root / "cache/data/i18n/german/00-base.vrt"), english = read(host.root / "cache/data/i18n/english/00-base.vrt");
    expect(german.find("mt2fw_tool_0_displayname \"Wolken\"\n") != std::string::npos && german.find("mt2fw_tool_0_choice0 \"Rain\"\n") != std::string::npos, "German texts differ");
    expect(english.find("Destroy\"\nactionbar_tab_mt2fw_mods \"Mods\"\n") != std::string::npos && english.find("_description \"Line one\\nline two\"\n") != std::string::npos, "English texts differ");
    expect(read(host.root / "cache/data/icons/mt2fw_tool_0.png") == png && read(host.root / "cache/data/materials/mt2fw_tool_0_choice0.mat").find("icons/mt2fw_tool_0_choice0.png") != std::string::npos, "The icon did not reach the game");
    data::Document window(read(host.root / "cache/data/mt2fw_ui/mt2fw_tool_0.win"));
    expect(window.get("**/command") == Json({"MessageTo Mode MT2FWTool 0 0", "MessageTo Mode MT2FWTool 0 1"}), "The choices differ");
    expect(runtime.shared_manifest().dump().find("mt2fw.data") == std::string::npos, "Tools of one player block multiplayer");

    runtime.world_ready("Fixture"); host.active("a.weather");
    expect(host.tool_state.at("number") == 0 && tools[0].radius == 45 && tools[0].choice == 1, "A refused change applied in part");
    const auto ready = [&](const BuildTool& tool) { return runtime.tool_ready(tool.number); };
    expect(runtime.build_tools->thing_at(0, 0, ready) == std::pair<int, std::string>(0, "near") && !runtime.build_tools->thing_at(100, 0, ready), "Another thing would be removed");
    runtime.tool_event(0, {{"action", "click"}, {"x", 5}, {"y", 0}, {"z", 7}});
    runtime.tool_event(0, {{"action", "choice"}, {"index", 0}});
    runtime.tool_event(0, {{"action", "remove"}, {"thing", "near"}});
    runtime.tool_event(1, {{"action", "click"}});
    rejects([&] { runtime.tool_event(0, {{"action", "choice"}, {"index", 2}}); }, "has no choice 2");
    rejects([&] { runtime.tool_event(99, {{"action", "click"}}); }, "Unknown build bar tool");
    const auto& stored = host.plugin("a.weather").profile_data;
    expect(stored.at("seen") == "click:snow:5:nil choice:rain:nil:nil remove:rain:nil:near" && stored.at("window") == "click", "Events differ: " + stored.dump());
    expect(runtime.reload("a.weather"), "A mod with tools cannot reload"); host.active("a.weather");
    runtime.build_tools->at(0)->enabled = false;
    expect(!runtime.tool_ready(0) && runtime.tool_ready(1) && !runtime.tool_ready(23), "The state of a tool differs");
    write(host.root / "mods/a.weather/main.lua", "mt2.tools.add({id='new', name='New', icon='icon-inspect'})");
    expect(!runtime.reload("a.weather") && host.logged("Restart the game to change the tool new"), "A new tool was accepted without a restart");
}
}

int main() {
    try {
        documents();
        data_mods();
        lost_data();
        shared_content();
        tasks();
        services();
        window_rows();
        build_tools();
        std::cout << checks << " modding API conditions passed\n";
        return 0;
    } catch (const std::exception& error) { std::cerr << "error: " << error.what() << '\n'; return 1; }
}
