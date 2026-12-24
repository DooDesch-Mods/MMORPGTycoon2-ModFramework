#include "data_files.h"
#include "data_document.h"
#include "crypto.h"
#include <algorithm>

namespace mt2fw::data {
namespace {
constexpr size_t max_text = 8 * 1024 * 1024;
std::string read_file(const fs::path& path) {
    if (fs::file_size(path) > max_text) throw std::runtime_error("Data file exceeds 8 MiB: " + path_text(path));
    std::ifstream stream(path, std::ios::binary);
    std::string bytes(std::istreambuf_iterator<char>{stream}, {});
    if (stream.bad() || !stream.is_open()) throw std::runtime_error("Cannot read data file: " + path_text(path));
    return bytes;
}
std::string argument(const Json& args, const char* key) {
    if (!args.contains(key) || !args.at(key).is_string()) throw std::runtime_error(std::string("Expected text for ") + key);
    return args.at(key).get<std::string>();
}
}

std::string checked_path(const std::string& path) {
    const auto refuse = [&](const char* cause) { throw std::runtime_error(std::string("Game data path ") + cause + ": " + path); };
    if (path.empty() || path.size() > 512) refuse("must have 1 to 512 bytes");
    if (path.find_first_of(std::string("\\:*?\"<>|\0", 10)) != std::string::npos) refuse("has a forbidden character");
    size_t start = 0;
    for (bool first = true; start <= path.size(); first = false) {
        const auto end = (std::min)(path.find('/', start), path.size());
        const auto part = path.substr(start, end - start);
        if (part.empty() || part.ends_with('.') || part.ends_with(' ')) refuse("must be relative, with forward slashes");
        // These folders are the player's saves and settings, the game folder and Framework windows.
        static const std::set<std::string> reserved{"user", "save", "base", "tmp", "mod"};
        if (first && (reserved.contains(part) || part.starts_with("mt2fw"))) refuse("belongs to a protected folder");
        start = end + 1;
    }
    return path;
}

bool cosmetic(const std::string& path) {
    static const std::set<std::string> kinds{"png", "jpg", "jpeg", "mat", "glsl", "win", "fnt", "fntpkg", "slug"};
    const auto dot = path.rfind('.');
    return path.starts_with("i18n/") || (dot != std::string::npos && kinds.contains(path.substr(dot + 1)));
}

std::optional<std::string> Files::read(const Changes& changes, const std::string& path) const {
    for (const auto* files : {&changes.files, &files_})
        if (const auto found = files->find(path); found != files->end())
            return found->second.source.empty() ? found->second.text : read_file(found->second.source);
    if (!source) throw std::runtime_error("Game data is unavailable in this host");
    return source(path);
}

Json Files::request(Plugin& plugin, Changes& changes, const std::string& operation, const Json& args) {
    const auto writable = [&](const std::string& path) {
        if (plugin.manifest.multiplayer == "local" && !cosmetic(path))
            throw std::runtime_error("A local mod may change pictures, materials, windows and translations only: " + path);
    };
    const auto text = [&](const std::string& path) {
        auto value = read(changes, path);
        if (!value) throw std::runtime_error("Game data file not found: " + path);
        return std::move(*value);
    };
    if (operation == "data.list") {
        const auto folder = argument(args, "folder");
        if (!folder.empty()) checked_path(folder);
        if (!source_list) throw std::runtime_error("Game data is unavailable in this host");
        std::set<std::string> names;
        for (auto& name : source_list(folder)) names.insert(name);
        const auto prefix = folder.empty() ? folder : folder + "/";
        for (const auto* files : {&files_, &changes.files})
            for (const auto& [path, file] : *files) if (path.starts_with(prefix)) {
                const auto rest = path.substr(prefix.size());
                const auto slash = rest.find('/');
                names.insert(slash == std::string::npos ? rest : rest.substr(0, slash + 1));
            }
        return names;
    }
    if (operation == "data.read") return text(checked_path(argument(args, "path")));
    if (operation == "data.get") return Document(text(checked_path(argument(args, "path")))).get(argument(args, "selector"));

    if (finished_ || !plugin.staging)
        throw std::runtime_error("The game reads its data once at startup. Change it at the top of your script or in a start callback");
    if (operation == "data.overlay") {
        const auto folder = confined(plugin.directory, argument(args, "folder"));
        if (!fs::is_directory(folder)) throw std::runtime_error("Overlay folder is missing: " + path_text(folder));
        std::map<std::string, File> added;
        for (const auto& entry : fs::recursive_directory_iterator(folder)) {
            if (!entry.is_regular_file()) continue;
            const auto name = checked_path(path_text(entry.path().lexically_relative(folder)));
            writable(name);
            added[name] = {{}, confined(folder, name), {plugin.manifest.id}};
        }
        if (added.empty()) throw std::runtime_error("Overlay folder is empty: " + path_text(folder));
        for (auto& [name, file] : added) changes.files[name] = std::move(file);
        changes.overlays.push_back(folder);
        return added.size();
    }
    const auto path = checked_path(argument(args, "path"));
    writable(path);
    const auto store = [&](std::string value) {
        if (value.size() > max_text) throw std::runtime_error("Data file exceeds 8 MiB: " + path);
        std::vector<std::string> mods;
        if (const auto found = files_.find(path); found != files_.end() && operation != "data.write") mods = found->second.mods;
        if (std::find(mods.begin(), mods.end(), plugin.manifest.id) == mods.end()) mods.push_back(plugin.manifest.id);
        changes.files[path] = {std::move(value), {}, std::move(mods)};
    };
    if (operation == "data.write") {
        store(argument(args, "text"));
        return true;
    }
    Document document(text(path));
    const auto selector = argument(args, "selector");
    size_t count = 0;
    try {
        if (operation == "data.set") {
            count = document.set(selector, args.at("value"));
            changes.values.push_back({path, selector, plugin.manifest.id, args.at("value")});
        } else if (operation == "data.set_each") count = document.set_each(selector, args.at("values"));
        else if (operation == "data.insert") count = document.insert(selector, argument(args, "text"));
        else if (operation == "data.remove") count = document.remove(selector);
        else throw std::runtime_error("Unknown data operation: " + operation);
    } catch (const std::exception& error) { throw std::runtime_error(path + ": " + error.what()); }
    store(document.text());
    return count;
}

std::vector<std::string> Files::commit(const std::string& mod, Changes&& changes) {
    std::vector<std::string> conflicts;
    for (auto& [path, file] : changes.files) {
        const auto found = files_.find(path);
        // Changed text already contains the earlier edits; a replaced file drops them.
        if (found != files_.end() && file.mods.size() == 1 && found->second.mods.back() != mod)
            conflicts.push_back(path + " from " + found->second.mods.back() + " is replaced by " + mod);
        files_[path] = std::move(file);
    }
    for (auto& change : changes.values) {
        auto& last = values_[change.path + "|" + change.selector];
        if (!last.mod.empty() && last.mod != mod && last.value != change.value)
            conflicts.push_back(change.path + " " + change.selector + ": " + last.mod + " sets " + last.value.dump() + ", " + mod + " sets " + change.value.dump() + "; " + mod + " loads later and wins");
        last = std::move(change);
    }
    overlays_.insert(overlays_.end(), changes.overlays.begin(), changes.overlays.end());
    return conflicts;
}

void Files::edit(const std::string& path, const std::vector<std::string>& mods, const std::function<void(Document&)>& change) {
    if (finished_) throw std::runtime_error("Game data was already handed to the game");
    auto text = read({}, path);
    if (!text) throw std::runtime_error("Game data file not found: " + path);
    Document document(std::move(*text));
    change(document);
    auto owners = files_.contains(path) ? files_.at(path).mods : std::vector<std::string>();
    for (const auto& mod : mods) if (std::find(owners.begin(), owners.end(), mod) == owners.end()) owners.push_back(mod);
    files_[path] = {document.text(), {}, std::move(owners)};
}

void Files::finish(const fs::path& cache) {
    if (finished_) throw std::runtime_error("Game data was already handed to the game");
    finished_ = true;
    fs::remove_all(cache);
    if (files_.empty()) return;
    if (!mount) throw std::runtime_error("Game data is unavailable in this host");
    std::string shared;
    bool written = false;
    for (const auto& [path, file] : files_) {
        if (file.source.empty()) {
            const auto target = confined(cache, path);
            fs::create_directories(target.parent_path());
            std::ofstream stream(target, std::ios::binary | std::ios::trunc);
            stream << file.text;
            stream.close();
            if (!stream) throw std::runtime_error("Cannot write changed game data: " + path_text(target));
            written = true;
        }
        if (!cosmetic(path)) shared += path + "\n" + (file.source.empty() ? digest(file.text) : file_digest(file.source)) + "\n";
    }
    shared_files_ = std::move(shared);
    auto layers = overlays_;
    if (written) layers.push_back(cache);
    mount(layers);
}

void Files::content(const Json& definitions, const fs::path& directory) {
    std::map<std::string, std::string> added;
    for (const auto& row : definitions)
        added[row.at("id").get<std::string>()] = row.at("variant").get<std::string>() + "\n" + file_digest(confined(directory, row.at("model").get<std::string>()));
    content_.merge(added);
}

std::string Files::shared_digest() const {
    auto shared = shared_files_;
    for (const auto& [id, value] : content_) shared += "content " + id + "\n" + value + "\n";
    return shared.empty() ? "" : digest(shared);
}

Json Files::report() const {
    Json rows = Json::array();
    for (const auto& [path, file] : files_) rows.push_back({{"path", path}, {"mods", file.mods}, {"replaced", !file.source.empty()}});
    return {{"shared_sha256", shared_digest()}, {"files", rows}};
}
}
