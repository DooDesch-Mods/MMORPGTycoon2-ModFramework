#pragma once
#include <algorithm>
#include <cmath>
#include <sstream>
#include <string>

// Statements of the game's window files that the windows of the Framework share.
namespace mt2fw::mt2::window_parts {
inline constexpr const char* white = "0.95 0.97 1 1";
inline constexpr const char* muted = "0.7 0.8 0.88 1";
inline constexpr const char* accent = "0.45 0.8 1 1";

// Braces name an entry of the language files and quotes end a text in window files.
inline std::string quoted(std::string value) {
    for (char& c : value) c = c == '{' ? '(' : c == '}' ? ')' : c == '"' ? '\'' : c == '\\' ? '/' : c < ' ' && c >= 0 ? ' ' : c;
    return '"' + value + '"';
}
inline int letters(const std::string& value) {
    int count = 0;
    for (const unsigned char c : value) if ((c & 0xc0) != 0x80) ++count;
    return count;
}
inline int lines(const std::string& value, int width, double letter) {
    int result = 0;
    std::istringstream input(value);
    for (std::string line; std::getline(input, line);) result += (std::max)(1, int(std::ceil(letters(line) * letter / width)));
    return result;
}
inline std::string place(int x, int y, int width, int height) {
    return "anchorType TopLeft; anchorPos " + std::to_string(x) + ' ' + std::to_string(y) + "; dims " + std::to_string(width) + ' ' + std::to_string(height) + "; ";
}
inline std::string label(const std::string& id, int x, int y, int width, int height, int size, const char* color, const char* justify = "left") {
    return "mmoTextPane { id \"" + id + "\"; " + place(x, y, width, height) + "text \"\"; size " + std::to_string(size) + "; textColor " + color +
        "; justify " + justify + "; clickable false; border false; }\n";
}
inline std::string picture(const std::string& id, int x, int y, int width, int height, const std::string& material) {
    return "mmoPane { id \"" + id + "\"; " + place(x, y, width, height) + "material \"" + material + "\"; clickable false; border false; }\n";
}
// The caption of a button is a pane of its own: the game fixes the text of a button when it reads the window.
inline std::string button(const std::string& id, int x, int y, int width, int height, const std::string& command, const char* sound,
                   const char* material = nullptr) {
    return "mmoButtonPane { id \"" + id + "\"; " + place(x, y, width, height) + "text \"\"; clickable true; border true; edges All; corners \"TopLeft BottomRight\"; cornerSize 6; " +
        (material ? std::string("enabledMaterial \"") + material + "\"; highlightMaterial \"PanelButtonHighlightBackground\"; activeMaterial \"ButtonBackgroundActive\"; " : std::string()) +
        "soundType \"" + sound + "\"; command \"MessageTo Mode " + command + "\"; }\n";
}
inline std::string caption(const std::string& id, int x, int y, int width, int height, int size) {
    return label(id + "_label", x, y, width, height, size, white, "center");
}
inline std::string scroll(int x, int y, int width, int height, const std::string& content) {
    return "mmoScrollContainer { " + place(x, y, width, height) + "material \"DarkGrey\"; clickable false; border false; edges All; content {\n"
        "mmoScrollView { anchorType Fill; clickable false; content {\n" + content + "} }\n} }\n";
}
}
