#pragma once
#include <functional>
#include <optional>
#include <string>
#include <vector>

struct ImFont;

namespace mt2fw::mt2::look {
struct Glyph { unsigned code = 0; int x = 0, y = 0, width = 0, height = 0, left = 0, top = 0, advance = 0; };
struct BitmapFont { int line = 0, width = 0, height = 0; std::string image; std::vector<Glyph> glyphs; };
// Reads the text form of a BMFont description, as the game ships it.
BitmapFont parse_font(const std::string& description);

struct Fonts { ImFont* text = nullptr; ImFont* body = nullptr; ImFont* heading = nullptr; };
using ReadFile = std::function<std::optional<std::string>(const std::string&)>;
// Adds the fonts of the game to the current ImGui context and makes the text font the default.
// Has to run before the first frame, because it builds the font atlas.
Fonts load_fonts(const ReadFile& read);
// Draws an icon on the picture at the top of the game's tooltip, above the band with the title. Without an icon only the
// background is drawn. Takes and returns PNG data.
std::string tooltip_picture(const std::string& icon);
// Colours and spacing of the game windows.
void apply_style();
}
