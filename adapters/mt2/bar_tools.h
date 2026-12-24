#pragma once
#include "adapter.h"

// The tools behind the buttons that mods add to the build bar.
namespace mt2fw::mt2::bar_tools {
// Call once before the game reads its tools. Throws when the game's own tool differs from the supported build.
void install(Runtime& runtime);
// Empty when no mod has a tool.
std::vector<Hook> hooks();
// Game thread, once per frame: reports what the player did, and shows the choices of the tool in hand.
void frame();
// The button of a choice window.
void choose(const std::string& words);
Json state(const Json& args);
Json status();
}
