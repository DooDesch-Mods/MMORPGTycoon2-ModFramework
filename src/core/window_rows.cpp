#include "window_rows.h"
#include <algorithm>
#include <sstream>

namespace mt2fw {
namespace {
constexpr size_t max_text = 256;
void require(bool accepted, const std::string& cause) { if (!accepted) throw std::runtime_error(cause); }
std::string text_of(const Json& row, const char* key, const std::string& id) {
    const auto value = row.value(key, std::string());
    require(value.size() <= max_text, "Window row text exceeds " + std::to_string(max_text) + " bytes: " + id);
    return value;
}
// "400 490" plus a height.
std::string taller(const Json& dims, int height) {
    std::istringstream stream(dims.is_string() ? dims.get<std::string>() : std::string());
    double width = 0, old = 0;
    require(bool(stream >> width >> old), "Window size cannot be read: " + dims.dump());
    std::ostringstream result;
    result << width << ' ' << old + height;
    return result.str();
}
}

const std::vector<WindowPlace>& WindowRows::places() {
    static const std::vector<WindowPlace> all{
        {"npc.quests", "info_npc.win", "info_npc", "mmoNPCInfoWindow",
            "content/mmoMultiTabView/pages/mmoView[id={npcinfo_tab_quests}]", 10, 406, 380, 0x1748d20},
        {"zone.general", "info_zone.win", "info_zone", "mmoZoneInfoWindow",
            "content/mmoMultiTabView/pages/mmoView[id={zoneinfo_tab_general}]", 0, 376, 340, 0x174c080},
    };
    return all;
}
const WindowPlace& WindowRows::place(const std::string& id) {
    std::string known;
    for (const auto& place : places()) {
        if (id == place.id) return place;
        known += (known.empty() ? "" : ", ") + std::string(place.id);
    }
    throw std::runtime_error("Unknown window place: " + id + ". Known places: " + known);
}

std::vector<WindowRow> WindowRows::declare(const std::string& mod, const Json& args) const {
    const auto& target = place(args.at("place").get<std::string>());
    const auto& items = args.at("rows");
    require(items.is_array() && !items.empty() && items.size() <= rows_per_mod,
        "A mod can add 1 to " + std::to_string(rows_per_mod) + " rows to one place");
    std::vector<WindowRow> result;
    std::set<std::string> ids;
    for (const auto& item : items) {
        const auto id = item.at("id").get<std::string>(), type = item.at("type").get<std::string>();
        require(!id.empty() && id.size() <= 32 && id.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_") == std::string::npos,
            "Window row IDs take 1 to 32 letters, digits and underscores: " + id);
        require(ids.insert(id).second, "Window row ID is used twice: " + id);
        require(type == "text" || type == "button" || type == "checkbox", "Window row type must be text, button or checkbox: " + type);
        const auto text = text_of(item, "text", id);
        // The label of a checkbox is part of the window file.
        if (type == "checkbox") require(!text.empty() && text.find_first_of("\"{}\\\r\n") == std::string::npos,
            "A checkbox row needs a text on one line without quotes, braces or backslashes: " + id);
        result.push_back({target.id, mod, id, type, text, {}});
    }
    if (finished_) {
        // A reloaded script declares its rows again; the window file already holds them.
        auto present = rows(target.id, mod);
        require(present.size() == result.size() && std::equal(present.begin(), present.end(), result.begin(),
            [](const auto& a, const auto& b) { return a.id == b.id && a.type == b.type && (a.type != "checkbox" || a.text == b.text); }),
            "The game reads its windows once at startup. Restart the game to change the rows of " + std::string(target.id));
        return present;
    }
    require(rows(target.id, mod).empty(), "Add all rows of one place in one call: " + std::string(target.id));
    if (rows(target.id).size() + result.size() > rows_per_place) return {};
    return result;
}
void WindowRows::add(const std::vector<WindowRow>& added) {
    if (finished_) return;
    for (auto row : added) {
        row.pane = "mt2fw_row_" + std::to_string(rows_.size());
        rows_.push_back(std::move(row));
    }
}
std::vector<WindowRow> WindowRows::rows(const std::string& place, const std::string& mod) const {
    std::vector<WindowRow> result;
    for (const auto& row : rows_) if (row.place == place && (mod.empty() || row.mod == mod)) result.push_back(row);
    return result;
}

size_t WindowRows::write(const WindowPlace& place, data::Document& document) const {
    const auto added = rows(place.id);
    if (added.empty()) return 0;
    const int height = int(added.size()) * row_step;
    const auto root = std::string(place.root), page = root + "/" + place.page;
    for (const auto& selector : {root + "/dims", page + "/dims"}) {
        const auto dims = document.get(selector);
        require(dims.size() == 1, "Window layout differs: " + selector + " matches " + std::to_string(dims.size()) + " values");
        document.set(selector, taller(dims[0], height));
    }
    // Rows stay hidden until their mod draws them. One statement per line, as in the game's own files.
    std::ostringstream text;
    const auto control = [&](const char* kind, const std::string& id, int x, int y, int width, const char* rest) {
        text << kind << "\n{\nid \"" << id << "\";\nanchorType TopLeft;\nanchorPos " << x << ' ' << y << ";\ndims " << width << ' ' << row_height
            << ";\nvisible false;\n" << rest;
    };
    int y = place.y;
    for (const auto& row : added) {
        if (row.type == "checkbox") {
            control("mmoCheckbox", row.pane, place.x + 10, y, place.width - 20, "clickable true;\n");
            text << "label \"" << row.text << "\";\n}\n";
            y += row_step;
            continue;
        }
        if (row.type == "button") {
            control("mmoButtonPane", row.pane, place.x, y, place.width, "text \"\";\nclickable true;\nborder true;\nedges All;\ncorners \"BottomRight\";\n");
            text << "command \"MessageTo Mode MT2FWRow " << row.pane << "\";\n}\n";
        }
        control("mmoTextPane", row.type == "button" ? row.pane + "_label" : row.pane, place.x + 10, y, place.width - 20,
            "text \"\";\nsize 16;\nclickable false;\nborder false;\n");
        text << "justify " << (row.type == "button" ? "center" : "left") << ";\n}\n";
        y += row_step;
    }
    require(document.insert(page + "/content", text.str()) == 1, "Window layout differs: " + page + "/content");
    return added.size();
}
void WindowRows::finish(const std::set<std::string>& written) { written_ = written; finished_ = true; }

Json WindowRows::resolve(const std::string& mod, const Json& args) const {
    const auto& target = place(args.at("place").get<std::string>());
    const auto declared = rows(target.id, mod);
    const auto state = args.value("rows", Json::object());
    require(state.is_object() || (state.is_array() && state.empty()), "Window row states are a table with the row IDs as keys");
    Json controls = Json::array();
    for (const auto& row : declared) {
        const auto found = state.is_object() ? state.find(row.id) : state.end();
        const auto item = state.is_object() && found != state.end() ? *found : Json::object();
        require(item.is_object() || (item.is_array() && item.empty()), "The state of a window row is a table: " + row.id);
        const bool given = item.is_object();
        for (const char* key : {"visible", "disabled", "checked"})
            require(!given || !item.contains(key) || item.at(key).is_boolean(), std::string("Window row ") + key + " must be true or false: " + row.id);
        require(!given || row.type != "checkbox" || !item.contains("text"), "The text of a checkbox row is fixed at startup: " + row.id);
        controls.push_back({{"id", row.id}, {"type", row.type}, {"pane", row.pane},
            {"text", given && item.contains("text") ? text_of(item, "text", row.id) : row.text},
            {"visible", !given || item.value("visible", true)}, {"disabled", given && item.value("disabled", false)},
            {"checked", given && item.value("checked", false)}});
    }
    if (state.is_object() && !declared.empty()) for (const auto& [id, value] : state.items())
        require(std::any_of(declared.begin(), declared.end(), [&](const auto& row) { return row.id == id; }), "Window row was not added at startup: " + id);
    return {{"place", target.id}, {"window", target.window}, {"object", target.object},
        {"available", finished_ && written_.contains(target.id) && !declared.empty()}, {"rows", controls}};
}
}
