#include "mods_window.h"
#include <iostream>

using namespace mt2fw;
using namespace mt2fw::mt2::mods_window;
void require(bool value, const std::string& cause) { if (!value) throw std::runtime_error(cause); }
Json setting(const char* key, Json schema) { return {{"key", key}, {"schema", std::move(schema)}}; }
size_t count(const std::string& text, const std::string& part) {
    size_t result = 0;
    for (size_t at = text.find(part); at != std::string::npos; at = text.find(part, at + 1)) ++result;
    return result;
}
int main(int argc, char** argv) {
    try {
        const Json mods = Json::array({
            {{"id", "author.first"}, {"settings", Json::array({
                setting("weather", {{"type", "boolean"}, {"default", true}, {"label", "Weather {rain} \"on\""}, {"description", "Rain, snow and storms."}, {"group", "Weather"}}),
                setting("speed", {{"type", "number"}, {"default", 1}, {"min", 0}, {"max", 2}, {"label", "Speed"}}),
                setting("quality", {{"type", "string"}, {"default", "High"}, {"options", {"Fast", "High", "Ultra"}}, {"label", "Quality"}, {"group", "Picture"}}),
                setting("cloud", {{"type", "string"}, {"default", "a"}, {"options", {"a", "A very long name of a quality", "Another very long name"}}, {"group", "Picture"}}),
                setting("minutes", {{"type", "integer"}, {"default", 24}, {"min", 4}, {"max", 120}, {"group", "Weather"}, {"step", 4}}),
                setting("limit", {{"type", "integer"}, {"default", 0}}),
                setting("name", {{"type", "string"}, {"default", ""}})})}},
            {{"id", "author.second"}, {"settings", Json::array()}}});
        const auto layout = build(mods); const auto& page = layout.pages.at(0);
        if (argc > 1) { std::ofstream file(argv[1], std::ios::binary); file << layout.source; require(bool(file), "The layout was not written"); }

        std::vector<std::string> keys; for (const auto& control : page.controls) keys.push_back(control.key);
        require(keys == std::vector<std::string>{"speed", "limit", "name", "weather", "minutes", "quality", "cloud"}, "Settings are not in the order of their groups");
        const std::vector<Kind> kinds{Kind::slider, Kind::number, Kind::text, Kind::check, Kind::slider, Kind::choice, Kind::stepper};
        for (size_t i = 0; i < kinds.size(); ++i) require(page.controls[i].kind == kinds[i], "Wrong control for " + keys[i]);
        require(layout.pages.at(1).controls.empty() && layout.pages[1].rows.empty(), "A mod without settings has a page");

        require(count(layout.source, "{") == count(layout.source, "}") && count(layout.source, "\"") % 2 == 0, "Window file is not balanced");
        require(layout.source.find("Weather (rain) 'on'") != std::string::npos, "A label can reach the language files or end its text");
        for (const auto& row : page.rows) for (const auto& id : row) require(count(layout.source, "id \"" + id + "\"") == 1, "Pane is missing or doubled: " + id);
        for (const auto& [id, text] : layout.texts) require(count(layout.source, "id \"" + id + "\"") == 1, "Text has no pane: " + id);
        require(build(mods).name == layout.name, "The same mods give another window");
        auto other = mods; other[0]["settings"].erase(0);
        require(build(other).name != layout.name, "Other settings give the same window");
        require(!build(Json::array()).source.empty(), "No window without mods");

        require(snap(page.controls[0], 0.35000001) == Json(0.35) && snap(page.controls[0], 9) == Json(2.0), "Slider value is not on its steps");
        require(snap(page.controls[4], 13) == Json(12) && snap(page.controls[4], 13).is_number_integer(), "Slider does not use the step of the setting");
        require(typed(page.controls[1], "60") == Json(60) && !typed(page.controls[1], "6.5") && !typed(page.controls[1], "fast") && !typed(page.controls[1], ""), "Typed number is not checked");
        require(typed(page.controls[2], "") == Json(""), "An empty text is a text");
        std::cout << "mods window: ok\n"; return 0;
    } catch (const std::exception& error) { std::cerr << error.what() << '\n'; return 1; }
}
