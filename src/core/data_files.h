#pragma once
#include "mt2fw/core.h"
#include "build_tools.h"
#include "window_rows.h"
#include <optional>

namespace mt2fw::data {
struct File {
    std::string text;             // changed text; used when source is empty
    fs::path source;              // file in a mod folder that replaces the game file
    std::vector<std::string> mods;
    // The text without entries that only change what one player sees; empty when the file has no other change.
    std::optional<std::string> shared;
};
// The start of a file as the game would read it, and its whole size.
struct Part {
    uint64_t size = 0;
    std::string start;
};
struct Problem {
    bool lost;                    // the game uses its own file instead of the changed one
    std::string text;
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
    std::vector<BuildTool> tools;
};

// All data changes of this game start. Mods apply in load order, each on top of the one before.
class Files {
public:
    // The adapter supplies the game's own files. Without it, data calls fail with a clear error.
    std::function<std::optional<std::string>(const std::string&)> source;
    std::function<std::vector<std::string>(const std::string&)> source_list;
    // Puts the folders in front of the game's archives, first folder lowest.
    std::function<void(const std::vector<fs::path>&)> mount;
    // Puts these texts in front of everything else, from memory: no other program can block them.
    std::function<void(const std::map<std::string, std::string_view>&)> serve;
    // Keeps a file of a mod open until the game ends, so that no other program can lock it. False while it is locked.
    std::function<bool(const fs::path&)> hold;
    // Opens a file like the game does and reads at most limit bytes. Without it, nothing is checked.
    std::function<std::optional<Part>(const std::string&, size_t limit)> peek;

    Json request(Plugin& plugin, Changes& changes, const std::string& operation, const Json& args);
    // Returns one line per value that two mods set differently.
    std::vector<std::string> commit(const std::string& mod, Changes&& changes);
    // Applies an edit of the Framework for these mods on top of all committed changes. A local edit changes
    // nothing in the simulation and stays out of the digest that players in one world compare.
    void edit(const std::string& path, const std::vector<std::string>& mods, const std::function<void(Document&)>& change, bool local = false);
    // Adds text at the end of a file, or a file that the game does not have.
    void append(const std::string& path, const std::vector<std::string>& mods, const std::string& text);
    void add(const std::string& path, const std::vector<std::string>& mods, std::string bytes);
    // Names of the folders below a folder of the game's data.
    std::vector<std::string> names(const std::string& folder) const;
    // Hands the changed files to the game, checks that it gets them and keeps a copy below cache.
    // Call once, after all mods loaded. Returns what went wrong for single files.
    std::vector<Problem> finish(const fs::path& cache);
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

    bool arrived(const std::string& path, const File& file, std::string& cause) const;
    std::optional<std::string> read(const Changes& changes, const std::string& path) const;
    void put(const std::string& path, const std::vector<std::string>& mods, std::string text, std::optional<std::string> shared);
};
// Raises an error unless path is a plain relative path to a game file.
std::string checked_path(const std::string& path);
// Pictures, materials, shaders, fonts, window layouts and translations never change the simulation.
bool cosmetic(const std::string& path);
}
