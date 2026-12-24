#pragma once
#include "mt2fw/core.h"
#include "window_rows.h"
#include <optional>

namespace mt2fw::data {
struct File {
    std::string text;             // changed text; used when source is empty
    fs::path source;              // file in a mod folder that replaces the game file
    std::vector<std::string> mods;
};
struct ValueChange {
    std::string path, selector, mod;
    Json value;
};

// What one mod changes while its script loads. It reaches the game only when the mod starts.
struct Changes {
    std::map<std::string, File> files;
    std::vector<ValueChange> values;
    std::vector<fs::path> overlays;
    std::vector<WindowRow> rows;
};

// All data changes of this game start. Mods apply in load order, each on top of the one before.
class Files {
public:
    // The adapter supplies the game's own files. Without it, data calls fail with a clear error.
    std::function<std::optional<std::string>(const std::string&)> source;
    std::function<std::vector<std::string>(const std::string&)> source_list;
    // Puts the folders in front of the game's archives, first folder lowest.
    std::function<void(const std::vector<fs::path>&)> mount;

    Json request(Plugin& plugin, Changes& changes, const std::string& operation, const Json& args);
    // Returns one line per value that two mods set differently.
    std::vector<std::string> commit(const std::string& mod, Changes&& changes);
    // Applies an edit of the Framework for these mods on top of all committed changes.
    void edit(const std::string& path, const std::vector<std::string>& mods, const std::function<void(Document&)>& change);
    // Writes the changed files below cache and mounts them. Call once, after all mods loaded.
    void finish(const fs::path& cache);
    bool finished() const { return finished_; }
    size_t count() const { return files_.size(); }
    // Notes scenery a mod added to the game. Its name and material are visual and stay out of the digest.
    void content(const Json& definitions, const fs::path& directory);
    // SHA-256 over every changed file and all added scenery that can affect the simulation; empty when there is none.
    std::string shared_digest() const;
    Json report() const;

private:
    std::map<std::string, File> files_;
    std::map<std::string, ValueChange> values_;
    std::vector<fs::path> overlays_;
    std::string shared_files_;                 // one line pair per changed file
    std::map<std::string, std::string> content_; // scenery ID to variant and model digest
    bool finished_ = false;

    std::optional<std::string> read(const Changes& changes, const std::string& path) const;
};
// Raises an error unless path is a plain relative path to a game file.
std::string checked_path(const std::string& path);
// Pictures, materials, shaders, fonts, window layouts and translations never change the simulation.
bool cosmetic(const std::string& path);
}
