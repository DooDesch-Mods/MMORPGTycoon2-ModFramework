#include "ui_widgets.h"
#include <imgui.h>
#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstring>

namespace mt2fw::mt2::widgets {
namespace {
using Clock = std::chrono::steady_clock;
struct Notice { std::string text; Clock::time_point since, until; uint64_t number; };
uint64_t notice_count = 0;
std::deque<Notice> notices;

std::string text(const Json& args, const char* key, size_t limit = 8192) {
    auto value = args.at(key).get<std::string>();
    if (value.size() > limit) throw std::runtime_error(std::string("UI ") + key + " exceeds " + std::to_string(limit) + " bytes");
    return value;
}
float number(const Json& args, const char* key) {
    const auto value = args.at(key).get<float>();
    if (!std::isfinite(value)) throw std::runtime_error(std::string("UI ") + key + " must be finite");
    return value;
}
std::string shown(const Json& value) { return value.is_string() ? value.get<std::string>() : value.dump(); }

// Screen corners and edges in the order of their names; pivot is 0, 0.5 or 1 per axis.
ImVec2 anchor_pivot(const std::string& name) {
    static const std::map<std::string, ImVec2> pivots{{"top_left", {0, 0}}, {"top", {.5f, 0}}, {"top_right", {1, 0}}, {"left", {0, .5f}},
        {"center", {.5f, .5f}}, {"right", {1, .5f}}, {"bottom_left", {0, 1}}, {"bottom", {.5f, 1}}, {"bottom_right", {1, 1}}};
    const auto found = pivots.find(name);
    if (found == pivots.end()) throw std::runtime_error("Unknown overlay anchor: " + name);
    return found->second;
}
void place(const ImVec2& pivot, float offset = 0) {
    const auto size = ImGui::GetIO().DisplaySize;
    constexpr float margin = 24, bar = 56; // The game's own bars run along the top and bottom edge.
    const ImVec2 position(margin + pivot.x * (size.x - 2 * margin), bar + pivot.y * (size.y - 2 * bar) + offset);
    ImGui::SetNextWindowPos(position, ImGuiCond_Always, pivot);
}
constexpr ImGuiWindowFlags passive = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoInputs | ImGuiWindowFlags_NoNav |
    ImGuiWindowFlags_NoFocusOnAppearing | ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoSavedSettings;

Json table(const Json& args) {
    const auto& columns = args.at("columns");
    const auto& rows = args.at("rows");
    if (!columns.is_array() || columns.empty() || columns.size() > 32) throw std::runtime_error("A table has 1 to 32 columns");
    if (!rows.empty() && !rows.is_array()) throw std::runtime_error("Table rows must be a list");
    std::string id = "table";
    for (const auto& column : columns) id += "|" + shown(column);
    if (!ImGui::BeginTable(id.c_str(), int(columns.size()), ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | ImGuiTableFlags_Resizable)) return true;
    for (const auto& column : columns) ImGui::TableSetupColumn(shown(column).c_str());
    ImGui::TableHeadersRow();
    for (const auto& row : rows) {
        ImGui::TableNextRow();
        for (size_t i = 0; i < columns.size() && i < row.size(); ++i) {
            ImGui::TableSetColumnIndex(int(i));
            ImGui::TextUnformatted(shown(row.at(i)).c_str());
        }
    }
    ImGui::EndTable();
    return true;
}
}

bool begin(const std::string& mod, const Json& args, size_t index, bool ignore_input) {
    const auto title = text(args, "title", 256);
    const auto id = title + "###" + mod + ":" + title;
    if (args.contains("anchor") && !args["anchor"].is_null()) {
        place(anchor_pivot(args["anchor"].get<std::string>()));
        ImGui::SetNextWindowBgAlpha(.8f);
        return ImGui::Begin(id.c_str(), nullptr, passive);
    }
    const auto size = [&](const char* key, float fallback) {
        return args.contains(key) && args[key].is_number() ? std::clamp(number(args, key), 80.f, 4096.f) : fallback;
    };
    const auto display = ImGui::GetIO().DisplaySize;
    const int columns = (std::max)(1, int((display.x - 40) / 400));
    // Below the status panel of the game in the upper left corner.
    ImGui::SetNextWindowPos(ImVec2(24 + float(index % columns) * 400, 228 + float(index / columns) * 290), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize(ImVec2(size("width", 376), size("height", 260)), ImGuiCond_FirstUseEver);
    return ImGui::Begin(id.c_str(), nullptr, ignore_input ? ImGuiWindowFlags_NoInputs : ImGuiWindowFlags_None);
}

bool choice(const std::string& label, Json& value, const Json& options) {
    if (!options.is_array() || options.empty()) throw std::runtime_error("A choice needs a list of options");
    bool changed = false;
    if (!ImGui::BeginCombo(label.c_str(), shown(value).c_str())) return false;
    for (size_t i = 0; i < options.size(); ++i) {
        ImGui::PushID(int(i));
        const bool selected = options[i] == value;
        if (ImGui::Selectable(shown(options[i]).c_str(), selected) && !selected) { value = options[i]; changed = true; }
        if (selected) ImGui::SetItemDefaultFocus();
        ImGui::PopID();
    }
    ImGui::EndCombo();
    return changed;
}

Json draw(const std::string& mod, const std::string& op, const Json& args) {
    struct Scope { explicit Scope(const std::string& id) { ImGui::PushID(id.c_str()); } ~Scope() { ImGui::PopID(); } } scope(mod);
    if (op == "ui.text") { ImGui::TextUnformatted(text(args, "text").c_str()); return true; }
    if (op == "ui.heading") { ImGui::SeparatorText(text(args, "text", 256).c_str()); return true; }
    if (op == "ui.separator") { ImGui::Separator(); return true; }
    if (op == "ui.same_line") { ImGui::SameLine(); return true; }
    if (op == "ui.tooltip") { if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", text(args, "text").c_str()); return true; }
    if (op == "ui.progress") {
        const auto label = args.contains("label") && args["label"].is_string() ? text(args, "label", 256) : std::string();
        ImGui::ProgressBar(std::clamp(number(args, "value"), 0.f, 1.f), ImVec2(-1, 0), label.empty() ? nullptr : label.c_str());
        return true;
    }
    if (op == "ui.table") return table(args);
    const auto label = text(args, "label", 256);
    if (op == "ui.button") return ImGui::Button(label.c_str());
    if (op == "ui.checkbox") { bool value = args.at("value"); ImGui::Checkbox(label.c_str(), &value); return value; }
    if (op == "ui.number") { float value = number(args, "value"); ImGui::SliderFloat(label.c_str(), &value, number(args, "min"), number(args, "max")); return value; }
    if (op == "ui.input") {
        std::array<char, 1024> buffer{};
        const auto value = text(args, "value", buffer.size() - 1);
        std::memcpy(buffer.data(), value.data(), value.size());
        ImGui::InputText(label.c_str(), buffer.data(), buffer.size());
        return buffer.data();
    }
    if (op == "ui.choice") { auto value = args.at("value"); choice(label, value, args.at("options")); return value; }
    if (op == "ui.color") {
        const auto& value = args.at("value");
        if (!value.is_array() || value.size() < 3 || value.size() > 4) throw std::runtime_error("A color is a list of 3 or 4 numbers from 0 to 1");
        std::array<float, 4> color{0, 0, 0, 1};
        for (size_t i = 0; i < value.size(); ++i) color[i] = value[i].get<float>();
        if (value.size() == 4) ImGui::ColorEdit4(label.c_str(), color.data()); else ImGui::ColorEdit3(label.c_str(), color.data());
        Json result = Json::array();
        for (size_t i = 0; i < value.size(); ++i) result.push_back(color[i]);
        return result;
    }
    throw std::runtime_error("Unknown UI operation: " + op);
}

Json notify(const Json& args) {
    const auto message = text(args, "text", 512);
    const auto seconds = std::clamp(number(args, "seconds"), 1.f, 60.f);
    if (notices.size() >= 6) notices.pop_front();
    const auto now = Clock::now();
    notices.push_back({message, now, now + std::chrono::milliseconds(int(seconds * 1000)), ++notice_count});
    return true;
}

void draw_notices() {
    const auto now = Clock::now();
    std::erase_if(notices, [now](const Notice& notice) { return notice.until <= now; });
    const auto seconds = [](Clock::duration time) { return std::chrono::duration<float>(time).count(); };
    // The newest message stands at the bottom, above the tool bars of the game. Its windows open further up.
    constexpr float bars = 176, gap = 8, text_width = 460, accent = 4;
    const auto display = ImGui::GetIO().DisplaySize;
    float bottom = display.y - bars;
    for (auto notice = notices.rbegin(); notice != notices.rend(); ++notice) {
        const float age = std::clamp(seconds(now - notice->since) / .22f, 0.f, 1.f), left = std::clamp(seconds(notice->until - now) / .4f, 0.f, 1.f);
        const float entered = 1 - (1 - age) * (1 - age);
        ImGui::SetNextWindowPos({display.x / 2, bottom + 18 * (1 - entered)}, ImGuiCond_Always, {.5f, 1});
        ImGui::PushStyleVar(ImGuiStyleVar_Alpha, ImGui::GetStyle().Alpha * entered * left);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(18, 10));
        if (ImGui::Begin(("##mt2fw-notice-" + std::to_string(notice->number)).c_str(), nullptr, passive)) {
            const auto corner = ImGui::GetWindowPos(), size = ImGui::GetWindowSize();
            ImGui::GetWindowDrawList()->AddRectFilled({corner.x + 2, corner.y + 2}, {corner.x + 2 + accent, corner.y + size.y - 2},
                ImGui::GetColorU32(ImGuiCol_SliderGrabActive));
            ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + text_width);
            ImGui::TextUnformatted(notice->text.c_str());
            ImGui::PopTextWrapPos();
        }
        bottom -= (ImGui::GetWindowSize().y + gap) * entered;
        ImGui::End();
        ImGui::PopStyleVar(2);
    }
}
}
