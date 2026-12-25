#pragma once
#include "mt2fw/core.h"
#include <optional>

namespace mt2fw {
namespace data { class Files; }
// A text of a mod: one for all languages, or one per language folder of the game with "english" as fallback.
struct ToolText {
    std::map<std::string, std::string> by_language;
    const std::string& in(const std::string& language) const;
};
struct ToolChoice {
    std::string id, icon;
    ToolText name;
    std::string picture;     // PNG of the mod, empty for a material of the game
};
// Something a mod placed that the game's demolition tool may take away.
struct ToolThing { std::string id; double x = 0, z = 0, radius = 0; };
// One button in the build bar of the game.
struct BuildTool {
    std::string mod, id, wish, icon, picture;
    bool button = false;     // acts at once, without a tool at the mouse
    ToolText name, description;
    std::vector<ToolChoice> choices;
    double radius = 0;
    bool sounds = true;      // the game's sounds for placing and removing
    // Set when the bar is written.
    int number = -1, slot = -1;
    std::string tab;
    // Changes while the game runs.
    bool enabled = true;
    size_t choice = 0;
    std::vector<ToolThing> things;

    std::string item() const { return std::string(prefix) + std::to_string(number); }       // name of the tool in the game
    std::string key() const { return item().substr(1); }                                    // start of its text keys and files
    std::string window() const { return key() + "_choices"; }
    std::string window_file() const { return "mt2fw_ui/" + key() + ".win"; }
    static constexpr const char* prefix = "@mt2fw_tool_";
};

// Buttons that mods add to the build bar. Mods declare them while they start. The Framework picks the
// places and writes the files once, before the game reads them.
class BuildTools {
public:
    static constexpr size_t tools_per_mod = 6, choices_per_tool = 8, things_per_tool = 256;
    static constexpr int demolish_slot = 11, shared_tabs = 2;

    BuildTool declare(const Plugin& plugin, const Json& args) const;
    void add(const std::vector<BuildTool>& tools);
    // The adapter turns the PNG of an icon into the picture at the top of the game's tooltip. An empty icon gives the
    // plain background, an empty result leaves the picture to the game.
    std::function<std::string(const std::string&)> tooltip_picture;
    // Writes the buttons, the tools behind them, their texts, pictures and choice windows.
    // Returns the tools that found no place.
    std::vector<BuildTool> write(data::Files& files);
    bool finished() const { return finished_; }
    const std::vector<BuildTool>& tools() const { return tools_; }

    BuildTool& find(const std::string& mod, const std::string& id);
    const BuildTool* at(int number) const;
    BuildTool* at(int number) { return const_cast<BuildTool*>(std::as_const(*this).at(number)); }
    void update(BuildTool& tool, const Json& args) const;
    void set_things(BuildTool& tool, const Json& args) const;
    // The nearest thing whose circle covers this place.
    std::optional<std::pair<int, std::string>> thing_at(double x, double z, const std::function<bool(const BuildTool&)>& active) const;

private:
    std::vector<BuildTool> tools_;
    bool finished_ = false;
};
}
