#include "build_tools.h"
#include "data_document.h"
#include "data_files.h"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <sstream>

namespace mt2fw {
namespace {
constexpr const char* bar_file = "actionbars.win";
constexpr const char* tool_file = "CursorBehaviours.txt";
// What the player carries. The bar leaves a place empty when its item is not in this list.
constexpr const char* inventory_file = "EditInventory.cfg";
constexpr const char* bar = "mmoActionBar[id=Edit]";
constexpr const char* tabs[]{"Interact", "Terrain", "Scenery", "Buildings", "Paths", "NPCs", "Grid", "Network"};
constexpr double max_radius = 500;

void require(bool accepted, const std::string& cause) { if (!accepted) throw std::runtime_error(cause); }
std::string id_of(const Json& row, const char* what) {
    const auto id = row.at("id").get<std::string>();
    require(!id.empty() && id.size() <= 32 && id.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_") == std::string::npos,
        std::string(what) + " IDs take 1 to 32 letters, digits and underscores: " + id);
    return id;
}
ToolText text_of(const Json& row, const char* key, size_t limit, bool needed) {
    ToolText result;
    const auto add = [&](const std::string& language, const Json& value) {
        require(value.is_string(), std::string("Tool ") + key + " must be a text or a table with one text per language");
        const auto text = value.get<std::string>();
        require(!text.empty() && text.size() <= limit, std::string("Tool ") + key + " takes 1 to " + std::to_string(limit) + " bytes");
        // The game looks up text in braces in its language files, and quotes end a value there.
        require(text.find_first_of("\"{}\\\r") == std::string::npos, std::string("Tool ") + key + " cannot contain quotes, braces or backslashes");
        result.by_language[language] = text;
    };
    const auto found = row.find(key);
    if (found == row.end() || found->is_null()) { require(!needed, std::string("A tool needs a ") + key); return result; }
    if (found->is_object()) {
        for (const auto& [language, value] : found->items()) add(language, value);
        require(result.by_language.contains("english"), std::string("Tool ") + key + " needs a text for english");
    } else add("english", *found);
    return result;
}
// A PNG of the mod, or the name of a material of the game such as "icon-inspect".
void read_icon(const Plugin& plugin, const Json& row, std::string& icon, std::string& picture) {
    const auto name = row.at("icon").get<std::string>();
    if (!name.ends_with(".png")) {
        require(!name.empty() && name.size() <= 64 && name.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-") == std::string::npos,
            "A tool icon is a .png file of your mod or the name of an icon material of the game: " + name);
        icon = name;
        return;
    }
    const auto path = confined(plugin.directory, name);
    require(fs::is_regular_file(path), "Tool icon not found: " + name);
    const auto size = fs::file_size(path);
    require(size > 32 && size <= 1024 * 1024, "Tool icon exceeds 1 MiB: " + name);
    std::ifstream stream(path, std::ios::binary);
    picture.assign(size_t(size), '\0');
    stream.read(picture.data(), std::streamsize(picture.size()));
    require(bool(stream), "Tool icon cannot be read: " + name);
    require(picture.starts_with("\x89PNG\r\n\x1a\n"), "Tool icon is not a PNG file: " + name);
    const auto number = [&](size_t offset) {
        uint32_t value = 0;
        for (size_t i = 0; i < 4; ++i) value = value << 8 | uint8_t(picture[offset + i]);
        return value;
    };
    require(number(16) && number(16) <= 512 && number(20) && number(20) <= 512, "Tool icon exceeds 512 x 512 pixels: " + name);
}
double radius_of(const Json& value) {
    require(value.is_number(), "Tool radius must be a number");
    const auto radius = value.get<double>();
    require(std::isfinite(radius) && radius >= 0 && radius <= max_radius, "Tool radius must be 0 to 500");
    return radius;
}
std::string escaped(const std::string& text) {
    std::string result;
    for (const char c : text) if (c == '\n') result += "\\n"; else result += c;
    return result;
}
std::string content(const std::string& tab) { return std::string(bar) + "/actionBarContent/mmoActionBarContent[id=" + tab + "]"; }
// Slots without an entry. Slot 11 is demolition in the game's own tabs.
std::vector<int> free_slots(const data::Document& document, const std::string& tab) {
    std::set<int> used{BuildTools::demolish_slot};
    for (const auto& slot : document.get(content(tab) + "/configuration/mmoActionBarButtonConfiguration/slot")) used.insert(slot.get<int>());
    std::vector<int> result;
    for (int slot = 0; slot < BuildTools::demolish_slot; ++slot) if (!used.contains(slot)) result.push_back(slot);
    return result;
}
std::string slot_entry(int slot, const std::string& item, const std::string& tooltip) {
    return "mmoActionBarButtonConfiguration\n{\nslot " + std::to_string(slot) + ";\nitemName \"" + item + "\";\ntooltip \"" + tooltip + "\";\n}\n";
}
std::string material(const std::string& texture) {
    return "Material\n{\nmode normal\ncolor 1.0 1.0 1.0 1.0\nculling none\nzread false\nzwrite false\nglow false\ntexture \"" + texture + "\" clampUV\n}\n";
}
// The PNG behind an icon material of the game; empty when there is none.
std::string game_icon(const data::Files& files, const std::string& icon) {
    if (!files.source) return {};
    const auto text = files.source("materials/" + icon + ".mat");
    if (!text) return {};
    const auto start = text->find("texture \"");
    if (start == std::string::npos) return {};
    const auto begin = start + 9, end = text->find('"', begin);
    if (end == std::string::npos) return {};
    return files.source(text->substr(begin, end - begin)).value_or(std::string());
}
// The choices of a tool stand where the game shows the options of its own tools.
std::string choice_window(const BuildTool& tool) {
    constexpr int cell = 62, side = 10;
    const int width = std::max(180, side * 2 + int(tool.choices.size()) * cell - 6);
    std::ostringstream out;
    out << "mmoWindow\n{\nid \"" << tool.window() << "\";\ndims " << width << " 118;\nanchorType BottomLeft;\nanchorPos 10 130;\n"
        "hasTitlebar false;\nhideOnEscape false;\nborder true;\ncorners \"TopRight\";\nmaterial \"PanelBacking\";\ncontent\n{\n";
    const auto text = [&](const std::string& id, const std::string& key, int x, int y, int w, int h, int size, const char* justify) {
        out << "mmoTextPane\n{\nid \"" << id << "\";\nanchorType TopLeft;\nanchorPos " << x << ' ' << y << ";\ndims " << w << ' ' << h
            << ";\ntext \"{" << key << "}\";\nsize " << size << ";\njustify " << justify << ";\nclickable false;\nborder false;\n}\n";
    };
    text("title", tool.key() + "_displayname", side, 4, width - side * 2, 22, 16, "left");
    for (size_t i = 0; i < tool.choices.size(); ++i) {
        const int x = side + int(i) * cell;
        const auto id = "choice" + std::to_string(i);
        out << "mmoButtonPane\n{\nid \"" << id << "\";\nanchorType TopLeft;\nanchorPos " << x << " 32;\ndims 56 52;\ntext \"\";\nclickable true;\nborder true;\nedges All;\n"
            "corners \"TopRight\";\ncornerSize 8;\ncommand \"MessageTo Mode MT2FWTool " << tool.number << ' ' << i << "\";\n}\n";
        out << "mmoPane\n{\nid \"" << id << "_icon\";\nanchorType TopLeft;\nanchorPos " << x + 9 << " 39;\ndims 38 38;\nclickable false;\nborder false;\nmaterial \""
            << tool.choices[i].icon << "\";\n}\n";
        text(id + "_label", tool.key() + "_choice" + std::to_string(i), x - 3, 88, cell, 20, 12, "center");
    }
    out << "}\n}\n";
    return out.str();
}
}

const std::string& ToolText::in(const std::string& language) const {
    static const std::string none;
    if (const auto found = by_language.find(language); found != by_language.end()) return found->second;
    const auto fallback = by_language.find("english");
    return fallback == by_language.end() ? none : fallback->second;
}

BuildTool BuildTools::declare(const Plugin& plugin, const Json& args) const {
    BuildTool result;
    result.mod = plugin.manifest.id;
    result.id = id_of(args, "Tool");
    result.name = text_of(args, "name", 48, true);
    result.description = text_of(args, "description", 512, false);
    read_icon(plugin, args, result.icon, result.picture);
    const auto type = args.value("type", std::string("tool"));
    require(type == "tool" || type == "button", "Tool type must be tool or button: " + type);
    result.button = type == "button";
    result.wish = args.value("tab", std::string());
    require(result.wish.empty() || std::find(std::begin(tabs), std::end(tabs), result.wish) != std::end(tabs),
        "Unknown build bar tab: " + result.wish + ". Known tabs: Interact, Terrain, Scenery, Buildings, Paths, NPCs, Grid, Network");
    if (args.contains("radius")) result.radius = radius_of(args.at("radius"));
    require(!args.contains("sounds") || args.at("sounds").is_boolean(), "Tool sounds must be true or false");
    result.sounds = args.value("sounds", true);
    const auto choices = args.value("choices", Json::array());
    require((choices.is_array() || (choices.is_object() && choices.empty())) && choices.size() <= choices_per_tool, "A tool can have " + std::to_string(choices_per_tool) + " choices at most");
    require(!result.button || (choices.empty() && !args.contains("radius")), "A button has no choices and no radius");
    require(choices.size() != 1, "A tool with choices needs at least two of them");
    std::set<std::string> ids;
    for (const auto& row : choices) {
        ToolChoice choice;
        choice.id = id_of(row, "Choice");
        require(ids.insert(choice.id).second, "Choice ID is used twice: " + choice.id);
        choice.name = text_of(row, "name", 24, true);
        read_icon(plugin, row, choice.icon, choice.picture);
        result.choices.push_back(std::move(choice));
    }
    if (finished_) {
        // A reloaded script declares its tools again; the game already has them.
        const auto found = std::find_if(tools_.begin(), tools_.end(), [&](const auto& tool) { return tool.mod == result.mod && tool.id == result.id; });
        require(found != tools_.end() && found->button == result.button && found->choices.size() == result.choices.size() &&
            std::equal(found->choices.begin(), found->choices.end(), result.choices.begin(), [](const auto& a, const auto& b) { return a.id == b.id; }),
            "The game reads its build bar once at startup. Restart the game to change the tool " + result.id);
        result = *found;
    }
    return result;
}
void BuildTools::add(const std::vector<BuildTool>& added) {
    if (finished_) return;
    for (auto tool : added) {
        tool.number = int(tools_.size());
        if (!tool.picture.empty()) tool.icon = tool.key();
        for (size_t i = 0; i < tool.choices.size(); ++i)
            if (!tool.choices[i].picture.empty()) tool.choices[i].icon = tool.key() + "_choice" + std::to_string(i);
        tools_.push_back(std::move(tool));
    }
}

std::vector<BuildTool> BuildTools::write(data::Files& files) {
    finished_ = true;
    std::vector<BuildTool> left_out;
    if (tools_.empty()) return left_out;
    std::vector<std::string> mods;
    for (const auto& tool : tools_) if (std::find(mods.begin(), mods.end(), tool.mod) == mods.end()) mods.push_back(tool.mod);
    try {
        // Everything a button needs comes first, so a button never points at something that is missing.
        std::ostringstream entries;
        for (const auto& tool : tools_) {
            const auto image = tooltip_picture ? tooltip_picture(tool.picture.empty() ? game_icon(files, tool.icon) : tool.picture) : std::string();
            const auto image_file = "icons/" + tool.key() + "_tooltip.png";
            if (!image.empty()) files.add(image_file, {tool.mod}, image);
            entries << "\nmmoCursorBehaviourCheatDetect\n{\nradius " << (tool.radius > 0 ? tool.radius : 1.0) << ";\nname \"" << tool.item() << "\";\nkey \"" << tool.key()
                << "\";\ndisplayName \"" << tool.name.in("english") << "\";\niconName \"" << tool.icon << "\";\n";
            // Without a picture the game shows the model of an inn.
            if (!image.empty()) entries << "megaTooltipImageName \"" << image_file << "\";\n";
            entries << "}\n";
        }
        files.edit(tool_file, mods, [&](data::Document& document) { document.insert("", entries.str()); }, true);

        for (const auto& language : files.names("i18n")) {
            const auto path = "i18n/" + language + "/00-base.vrt";
            std::ostringstream texts;
            texts << "\nactionbar_tab_mt2fw_mods \"Mods\"\nactionbar_tab_mt2fw_mods2 \"Mods 2\"\n";
            for (const auto& tool : tools_) {
                texts << tool.key() << "_displayname \"" << escaped(tool.name.in(language)) << "\"\n"
                    << tool.key() << "_description \"" << escaped(tool.description.in(language)) << "\"\n";
                for (size_t i = 0; i < tool.choices.size(); ++i)
                    texts << tool.key() << "_choice" << i << " \"" << escaped(tool.choices[i].name.in(language)) << "\"\n";
            }
            files.append(path, mods, texts.str());
        }
        const auto picture = [&](const std::string& mod, const std::string& name, const std::string& bytes) {
            if (bytes.empty()) return;
            files.add("icons/" + name + ".png", {mod}, bytes);
            files.add("materials/" + name + ".mat", {mod}, material("icons/" + name + ".png"));
        };
        for (const auto& tool : tools_) {
            picture(tool.mod, tool.icon, tool.picture);
            for (const auto& choice : tool.choices) picture(tool.mod, choice.icon, choice.picture);
            if (!tool.choices.empty()) files.add(tool.window_file(), {tool.mod}, choice_window(tool));
        }

        files.edit(bar_file, mods, [&](data::Document& document) {
            require(document.get(std::string(bar) + "/tab/mmoActionBarTab/name").size() >= 1, "The build bar differs");
            std::map<std::string, std::string> added;
            std::map<std::string, std::vector<int>> room;
            for (const char* tab : tabs) room[tab] = free_slots(document, tab);
            std::vector<std::string> shared;
            for (auto& tool : tools_) {
                if (!tool.wish.empty() && !room[tool.wish].empty()) tool.tab = tool.wish;
                else {
                    if (shared.empty() || room[shared.back()].empty()) {
                        if (shared.size() == size_t(shared_tabs)) { left_out.push_back(tool); continue; }
                        shared.push_back(shared.empty() ? "MT2FWMods" : "MT2FWMods2");
                        for (int slot = 0; slot < demolish_slot; ++slot) room[shared.back()].push_back(slot);
                    }
                    tool.tab = shared.back();
                }
                tool.slot = room[tool.tab].front();
                room[tool.tab].erase(room[tool.tab].begin());
                added[tool.tab] += slot_entry(tool.slot, tool.item(), escaped(tool.name.in("english")));
            }
            for (const auto& tab : shared) {
                document.insert(std::string(bar) + "/tab", "mmoActionBarTab\n{\nname \"" + tab + "\";\nkey \"actionbar_tab_mt2fw_mods" + (tab == shared.front() ? "" : "2") + "\";\n}\n");
                document.insert(std::string(bar) + "/actionBarContent", "mmoActionBarContent\n{\nid \"" + tab + "\";\nviewMode Map;\nconfiguration\n{\n" +
                    added[tab] + slot_entry(demolish_slot, "@Destroy", "Destroy") + "}\n}\n");
                added.erase(tab);
            }
            for (const auto& [tab, text] : added)
                require(document.insert(content(tab) + "/configuration", text) == 1, "The build bar tab differs: " + tab);
        });
        std::string items;
        for (const auto& tool : tools_) if (tool.slot >= 0) items += "Item \"" + tool.item() + "\";\n";
        files.edit(inventory_file, mods, [&](data::Document& document) { require(document.insert("Inventory", items) == 1, "The list of tools differs"); }, true);
    } catch (...) {
        for (auto& tool : tools_) { tool.slot = -1; tool.tab.clear(); }
        throw;
    }
    // The files hold the pictures from here on.
    for (auto& tool : tools_) { tool.picture = {}; for (auto& choice : tool.choices) choice.picture = {}; }
    return left_out;
}

BuildTool& BuildTools::find(const std::string& mod, const std::string& id) {
    for (auto& tool : tools_) if (tool.mod == mod && tool.id == id) return tool;
    throw std::runtime_error("Tool was not added at startup: " + id);
}
const BuildTool* BuildTools::at(int number) const { return number >= 0 && size_t(number) < tools_.size() ? &tools_[size_t(number)] : nullptr; }
void BuildTools::update(BuildTool& tool, const Json& args) const {
    // All values are checked before one of them applies.
    std::optional<double> radius;
    std::optional<size_t> choice;
    if (args.contains("radius")) {
        require(!tool.button, "A button has no radius");
        radius = radius_of(args.at("radius"));
    }
    if (args.contains("choice")) {
        const auto id = args.at("choice").get<std::string>();
        const auto found = std::find_if(tool.choices.begin(), tool.choices.end(), [&](const auto& row) { return row.id == id; });
        require(found != tool.choices.end(), "Tool " + tool.id + " has no choice " + id);
        choice = size_t(found - tool.choices.begin());
    }
    require(!args.contains("enabled") || args.at("enabled").is_boolean(), "Tool enabled must be true or false");
    if (radius) tool.radius = *radius;
    if (choice) tool.choice = *choice;
    if (args.contains("enabled")) tool.enabled = args.at("enabled");
}
void BuildTools::set_things(BuildTool& tool, const Json& args) const {
    const auto& rows = args.at("things");
    require((rows.is_array() || (rows.is_object() && rows.empty())) && rows.size() <= things_per_tool, "A tool can have " + std::to_string(things_per_tool) + " things at most");
    std::vector<ToolThing> things;
    for (const auto& row : rows) {
        ToolThing thing{row.at("id").get<std::string>(), row.at("x").get<double>(), row.at("z").get<double>(), radius_of(row.at("radius"))};
        require(!thing.id.empty() && thing.id.size() <= 64, "Thing IDs take 1 to 64 bytes");
        require(std::isfinite(thing.x) && std::isfinite(thing.z), "The place of a thing must be finite: " + thing.id);
        things.push_back(std::move(thing));
    }
    tool.things = std::move(things);
}
std::optional<std::pair<int, std::string>> BuildTools::thing_at(double x, double z, const std::function<bool(const BuildTool&)>& active) const {
    std::optional<std::pair<int, std::string>> result;
    double nearest = 0;
    for (const auto& tool : tools_) {
        if (tool.things.empty() || !active(tool)) continue;
        for (const auto& thing : tool.things) {
            const auto distance = std::hypot(thing.x - x, thing.z - z);
            if (distance <= thing.radius && (!result || distance < nearest)) { result = {tool.number, thing.id}; nearest = distance; }
        }
    }
    return result;
}
}
