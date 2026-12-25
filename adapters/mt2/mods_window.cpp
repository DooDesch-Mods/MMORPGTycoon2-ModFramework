#include "mods_window.h"
#include "crypto.h"
#include <algorithm>
#include <charconv>
#include <cmath>
#include <sstream>

namespace mt2fw::mt2::mods_window {
namespace {
constexpr int window_width = 940, window_height = 600;
constexpr int row_width = 575, control_x = 300, control_width = 264;
constexpr const char* white = "0.95 0.97 1 1";
constexpr const char* muted = "0.7 0.8 0.88 1";
constexpr const char* accent = "0.45 0.8 1 1";

// Braces name an entry of the language files and quotes end a text in window files.
std::string quoted(std::string value) {
    for (char& c : value) c = c == '{' ? '(' : c == '}' ? ')' : c == '"' ? '\'' : c == '\\' ? '/' : c < ' ' && c >= 0 ? ' ' : c;
    return '"' + value + '"';
}
int letters(const std::string& value) {
    int count = 0;
    for (const unsigned char c : value) if ((c & 0xc0) != 0x80) ++count;
    return count;
}
int lines(const std::string& value, int width, double letter) {
    int result = 0;
    std::istringstream input(value);
    for (std::string line; std::getline(input, line);) result += (std::max)(1, int(std::ceil(letters(line) * letter / width)));
    return result;
}
std::string place(int x, int y, int width, int height) {
    return "anchorType TopLeft; anchorPos " + std::to_string(x) + ' ' + std::to_string(y) + "; dims " + std::to_string(width) + ' ' + std::to_string(height) + "; ";
}
std::string label(const std::string& id, int x, int y, int width, int height, int size, const char* color, const char* justify = "left") {
    return "mmoTextPane { id \"" + id + "\"; " + place(x, y, width, height) + "text \"\"; size " + std::to_string(size) + "; textColor " + color +
        "; justify " + justify + "; clickable false; border false; }\n";
}
std::string picture(const std::string& id, int x, int y, int width, int height, const std::string& material) {
    return "mmoPane { id \"" + id + "\"; " + place(x, y, width, height) + "material \"" + material + "\"; clickable false; border false; }\n";
}
// The caption of a button is a pane of its own: the game fixes the text of a button when it reads the window.
std::string button(const std::string& id, int x, int y, int width, int height, const std::string& command, const char* sound,
                   const char* material = nullptr) {
    return "mmoButtonPane { id \"" + id + "\"; " + place(x, y, width, height) + "text \"\"; clickable true; border true; edges All; corners \"TopLeft BottomRight\"; cornerSize 6; " +
        (material ? std::string("enabledMaterial \"") + material + "\"; highlightMaterial \"PanelButtonHighlightBackground\"; activeMaterial \"ButtonBackgroundActive\"; " : std::string()) +
        "soundType \"" + sound + "\"; command \"MessageTo Mode " + command + "\"; }\n";
}
std::string caption(const std::string& id, int x, int y, int width, int height, int size) {
    return label(id + "_label", x, y, width, height, size, white, "center");
}
int decimals(double step) {
    for (int result = 0; result < 4; ++result) if (std::abs(std::round(step * std::pow(10, result)) - step * std::pow(10, result)) < 1e-6) return result;
    return 4;
}
double default_step(const Json& schema) {
    if (schema.at("type") == "integer") return 1;
    const double range = schema.value("max", 0.0) - schema.value("min", 0.0);
    return range <= 5 ? 0.01 : range <= 50 ? 0.1 : 1;
}
Kind kind_of(const Json& schema, int& option_width) {
    if (schema.contains("options")) {
        const auto& options = schema["options"]; int widest = 0;
        for (const auto& option : options) widest = (std::max)(widest, letters(option_text(option)) * 8 + 16);
        option_width = (control_width - 4 * (int(options.size()) - 1)) / int(options.size());
        return option_width >= widest ? Kind::choice : Kind::stepper;
    }
    const auto type = schema.at("type").get<std::string>();
    if (type == "boolean") return Kind::check;
    if (type == "string") return Kind::text;
    return schema.contains("min") && schema.contains("max") && schema["min"] < schema["max"] ? Kind::slider : Kind::number;
}
// Writes the settings of one mod and returns their window source.
std::string settings(Page& page, const Json& items, int number, std::map<std::string, std::string>& texts) {
    std::ostringstream out; int y = 8;
    // Settings stay in the order the mod defined them. A group starts where its first setting stands.
    std::vector<std::string> groups;
    for (const auto& item : items) {
        const auto group = item.at("schema").value("group", std::string());
        if (std::find(groups.begin(), groups.end(), group) == groups.end()) groups.push_back(group);
    }
    std::stable_partition(groups.begin(), groups.end(), [](const std::string& group) { return group.empty(); });
    size_t count = 0;
    for (const auto& group : groups) {
        if (!group.empty()) {
            if (count) y += 8;
            const auto id = "group" + std::to_string(number) + '_' + std::to_string(count);
            out << label(id, 12, y, row_width - 24, 22, 14, accent) << picture(id + "_line", 12, y + 24, row_width - 24, 1, "ButtonBackground");
            texts[id] = group; page.rows.push_back({id, id + "_line"}); y += 32;
        }
        for (const auto& item : items) {
            const auto& schema = item.at("schema");
            if (schema.value("group", std::string()) != group) continue;
            const auto id = "set" + std::to_string(number) + '_' + std::to_string(count++);
            int option_width = 0;
            Control control{id, item.at("key"), kind_of(schema, option_width), schema};
            control.step = schema.contains("step") && schema["step"].is_number() && schema["step"] > 0 ? schema["step"].get<double>() :
                schema.at("type") == "number" || schema.at("type") == "integer" ? default_step(schema) : 0;
            const auto title = schema.value("label", control.key), description = schema.value("description", std::string());
            std::vector<std::string> row{id};
            if (control.kind == Kind::check) {
                out << "mmoCheckbox { id \"" << id << "\"; " << place(12, y, row_width - 24, 30) << "label " << quoted(title) << "; clickable true; }\n";
            } else {
                out << label(id + "_name", 12, y, control_x - 24, 30, 15, white); texts[id + "_name"] = title; row.push_back(id + "_name");
                if (control.kind == Kind::slider) {
                    out << "mmoSlider { id \"" << id << "\"; " << place(control_x, y + 5, control_width, 20) << "minValue " << schema["min"].get<double>()
                        << "; maxValue " << schema["max"].get<double>() << "; initialValue " << schema["min"].get<double>();
                    if (schema["type"] == "integer") out << "; integer true"; else out << "; decimalPlaces " << decimals(control.step);
                    out << "; clickable true; border false; edges All; }\n";
                } else if (control.kind == Kind::choice) {
                    row.clear(); row.push_back(id + "_name");
                    for (size_t i = 0; i < schema["options"].size(); ++i) {
                        const auto option = id + "_o" + std::to_string(i); const int x = control_x + int(i) * (option_width + 4);
                        out << button(option, x, y + 1, option_width, 28, "MT2FWChoice " + id + ' ' + std::to_string(i), "normal", "PanelButtonBackground") << caption(option, x, y + 1, option_width, 28, 13);
                        texts[option + "_label"] = option_text(schema["options"][i]); row.push_back(option); row.push_back(option + "_label");
                    }
                } else if (control.kind == Kind::stepper) {
                    out << picture(id, control_x + 34, y + 1, control_width - 68, 28, "DarkPanelBacking") << label(id + "_value", control_x + 34, y + 1, control_width - 68, 28, 14, white, "center")
                        << button(id + "_less", control_x, y + 1, 30, 28, "MT2FWStep " + id + " -1", "decrement") << caption(id + "_less", control_x, y + 1, 30, 28, 16)
                        << button(id + "_more", control_x + control_width - 30, y + 1, 30, 28, "MT2FWStep " + id + " 1", "increment") << caption(id + "_more", control_x + control_width - 30, y + 1, 30, 28, 16);
                    texts[id + "_less_label"] = "<"; texts[id + "_more_label"] = ">";
                    for (const char* part : {"_value", "_less", "_less_label", "_more", "_more_label"}) row.push_back(id + part);
                } else {
                    out << "mmoTextEditPane { id \"" << id << "\"; " << place(control_x, y + 1, control_width, 28) << "text \"\"; size 14; clickable true; editable true; selectAllOnClick true; maxLength 255; margin 6; "
                        << (control.kind == Kind::number ? "validation \"numeric\"; " : "") << "material \"DarkPanelBacking\"; border true; edges All; justify left; }\n";
                }
            }
            y += 32;
            if (!description.empty()) {
                const int left = control.kind == Kind::check ? 44 : 12, width = row_width - 12 - left, height = 17 * lines(description, width, 6.4);
                out << label(id + "_help", left, y - 2, width, height, 12, muted, "topleft"); texts[id + "_help"] = description;
                row.push_back(id + "_help"); y += height;
            }
            y += 6;
            page.controls.push_back(std::move(control)); page.rows.push_back(std::move(row));
        }
    }
    return out.str();
}
std::string scroll(int x, int y, int width, int height, const std::string& content) {
    return "mmoScrollContainer { " + place(x, y, width, height) + "material \"DarkGrey\"; clickable false; border false; edges All; content {\n"
        "mmoScrollView { anchorType Fill; clickable false; content {\n" + content + "} }\n} }\n";
}
}

std::string option_text(const Json& option) {
    if (option.is_string()) return option.get<std::string>();
    if (option.is_boolean()) return option.get<bool>() ? "On" : "Off";
    return option.dump();
}
Json snap(const Control& control, double value) {
    const auto& schema = control.schema; const double low = schema.value("min", 0.0);
    if (control.step > 0) value = low + std::round((value - low) / control.step) * control.step;
    if (schema.contains("min")) value = (std::max)(value, schema["min"].get<double>());
    if (schema.contains("max")) value = (std::min)(value, schema["max"].get<double>());
    if (schema.at("type") == "integer") return int64_t(std::llround(value));
    return std::round(value * 1e6) / 1e6;
}
std::optional<Json> typed(const Control& control, const std::string& text) {
    if (control.kind == Kind::text) return Json(text);
    double value = 0; const auto end = text.data() + text.size();
    const auto [stop, error] = std::from_chars(text.data(), end, value);
    if (error != std::errc() || stop != end || !std::isfinite(value) || std::abs(value) > 1e15) return std::nullopt;
    const auto& schema = control.schema;
    if ((schema.contains("min") && value < schema["min"].get<double>()) || (schema.contains("max") && value > schema["max"].get<double>())) return std::nullopt;
    if (schema.at("type") == "integer") { if (value != std::floor(value)) return std::nullopt; return Json(int64_t(value)); }
    return Json(value);
}
std::string statements(const std::string& source) {
    std::string result; bool text = false, escaped = false;
    for (const char c : source) {
        if (c == '"' && !escaped) text = !text;
        if (!text && c == '{') result += '\n';
        result += c;
        if (!text && (c == ';' || c == '{' || c == '}')) result += '\n';
        escaped = c == '\\' && !escaped;
    }
    return result;
}
Layout build(const Json& mods) {
    Layout result; std::ostringstream list, detail;
    for (size_t i = 0; i < mods.size(); ++i) {
        const auto number = std::to_string(i); const int y = 6 + int(i) * 54;
        Page page; page.mod = mods[i].at("id");
        list << button("mod" + number, 6, y, 214, 50, "MT2FWPick " + number, "normal", "PanelButtonBackground")
             << picture("lamp" + number, 6, y + 8, 3, 34, "LightGrey") << picture("icon" + number, 16, y + 9, 32, 32, "ButtonBackground")
             << label("icon" + number + "_letter", 16, y + 9, 32, 32, 18, white, "center")
             << label("name" + number, 56, y + 6, 160, 22, 15, white) << label("state" + number, 56, y + 27, 160, 16, 12, muted)
             << "mmoCheckbox { id \"on" << number << "\"; " << place(228, y + 10, 30, 30) << "label \" \"; clickable true; }\n";
        const auto& items = mods[i].at("settings");
        if (!items.empty()) {
            const auto content = settings(page, items, int(i), result.texts);
            detail << "mmoView { id \"page" << number << "\"; " << place(10, 156, 610, 374) << "border false; content {\n" << scroll(0, 0, 610, 374, content) << "} }\n";
        }
        result.pages.push_back(std::move(page));
    }
    std::ostringstream body;
    body << "material \"Black\"; anchorType Window; anchorPos 80 35; hasTitlebar true; title \"Mods\"; corners \"BottomRight\"; cornerSize 12; "
            "hideOnEscape true; transitionType rez; rezSpeed fast; dims " << window_width << ' ' << window_height << "; content {\n"
         << scroll(10, 10, 284, 536, list.str())
         << button("tools", 10, 556, 284, 32, "MT2FWTools", "normal", "PanelButtonBackground") << caption("tools", 10, 556, 284, 32, 13)
         << "mmoView { id \"detail\"; " << place(300, 10, 630, 580) << "material \"PanelBacking\"; border true; edges All; corners \"TopRight BottomLeft BottomRight\"; content {\n"
         << picture("detail_back", 12, 12, 76, 76, "DarkPanelBacking") << picture("detail_icon", 18, 18, 64, 64, "ButtonBackground")
         << label("detail_icon_letter", 18, 18, 64, 64, 30, white, "center")
         << label("name", 102, 12, 360, 34, 24, white) << label("version", 102, 48, 360, 20, 13, muted)
         << label("description", 14, 98, 602, 52, 14, white, "topleft")
         << button("open_app", 476, 14, 140, 36, "MT2FWApp", "confirm") << caption("open_app", 476, 14, 140, 36, 15)
         << label("empty", 14, 180, 602, 30, 14, muted, "center")
         << detail.str()
         << label("notice", 14, 540, 284, 32, 12, "1 0.8 0.4 1")
         << button("reload", 304, 540, 134, 32, "MT2FWReload", "normal", "PanelButtonBackground") << caption("reload", 304, 540, 134, 32, 13)
         << button("reset", 446, 540, 170, 32, "MT2FWReset", "cancel", "PanelButtonBackground") << caption("reset", 446, 540, 170, 32, 13)
         << "} }\n} }\n";
    // A layout keeps its name, so the game finds an open window again.
    result.name = "mt2fw_mods_" + digest(body.str()).substr(0, 20);
    result.source = statements("mmoWindow { id \"" + result.name + "\"; " + body.str());
    return result;
}
}
