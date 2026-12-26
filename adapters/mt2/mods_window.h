#pragma once
#include <mt2fw/core.h>
#include <optional>

// Layout of the Mods window as a window file of the game. Holds no game state and calls nothing in the game.
namespace mt2fw::mt2::mods_window {
enum class Kind { check, slider, choice, stepper, text, number };
struct Control {
    std::string id, key;
    Kind kind;
    Json schema;
    double step = 0;
};
// One mod. The rows are the panes that appear together, from top to bottom.
struct Page {
    std::string mod;
    std::vector<Control> controls;
    std::vector<std::vector<std::string>> rows;
};
struct Layout {
    std::string name, source;
    std::vector<Page> pages;
    std::map<std::string, std::string> texts;
};
// Takes one entry for each mod: {"id": ..., "settings": [{"key": ..., "schema": {...}}, ...]}.
Layout build(const Json& mods);
// The game reads one statement for each line.
std::string statements(const std::string& source);
std::string option_text(const Json& option);
// The nearest value the setting accepts, on its steps and without float noise.
Json snap(const Control& control, double value);
// The setting a player typed, or nothing when the text is not a value of the setting.
std::optional<Json> typed(const Control& control, const std::string& text);
}
