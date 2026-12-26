#include "report_window.h"
#include "crypto.h"
#include "data_document.h"
#include "data_files.h"
#include "mods_window.h"
#include "problem_report.h"
#include "window_parts.h"

namespace mt2fw::mt2::report_window {
using namespace window_parts;
namespace {
constexpr size_t columns = 120;
constexpr int line_height = 15;

std::string words(const std::string& id, int x, int y, int width, int height, int size, const char* color, const std::string& text, const char* justify = "left") {
    return "mmoTextPane { id \"" + id + "\"; " + place(x, y, width, height) + "text " + text + "; size " + std::to_string(size) + "; textColor " + color +
        "; justify " + justify + "; clickable false; border false; }\n";
}
// The whole report, one pane for each line.
std::string contents(const Json& report, int width) {
    std::string result; int y = 6, number = 0;
    for (const auto& line : problem::readable(report, columns)) {
        result += words("line" + std::to_string(number++), 8, y, width - 30, line_height, 11, muted, quoted(line));
        y += line_height;
    }
    return result;
}
}

void extend_crash_window(data::Files& files, const Json& report) {
    const std::vector<std::string> owner{"framework"};
    files.edit("crashreport.win", owner, [&](data::Document& window) {
        const std::string content = "mmoWindow/content/";
        // Both reports stand below each other, so the window is higher and the box of the game is lower.
        window.set("mmoWindow/dims", "800 700");
        window.set(content + "mmoScrollContainer/dims", "740 130");
        window.set(content + "mmoScrollContainer/content/mmoScrollView/dims", "740 130");
        window.set(content + "mmoTextPane[3]/text", "{mt2fw_report_game}");
        window.set(content + "mmoTextPane[3]/anchorPos", "0 386");
        window.set(content + "mmoTextPane[3]/dims", "740 18");
        window.insert("mmoWindow/content", mods_window::statements(
            words(std::string(crash_pane) + "_label", 30, 416, 740, 36, 14, white, "\"{mt2fw_report_framework}\"", "center") +
            "mmoView { id \"" + crash_pane + "\"; " + place(30, 458, 740, 132) + "border false; content {\n" + scroll(0, 0, 740, 132, contents(report, 740)) + "} }\n"));
    }, true);
    for (const auto& language : files.names("i18n")) {
        const bool german = language == "german";
        files.append("i18n/" + language + "/00-base.vrt", owner, std::string("\nmt2fw_report_game \"") +
            (german ? "Das geht an VectorStorm, den Entwickler des Spiels." : "This goes to VectorStorm, the developer of the game.") + "\"\nmt2fw_report_framework \"" +
            (german ? "Beim Hochladen geht dieser Bericht zusätzlich an DooDesch, den Entwickler des MT2 Mod Framework. Er enthält keinen Spielstand und wird nach 30 Tagen gelöscht."
                    : "Upload also sends this report to DooDesch, the developer of the MT2 Mod Framework. It contains no save and is deleted after 30 days.") + "\"\n");
    }
}

Window question(const Json& report, const std::string& mod, bool german) {
    const auto say = [&](const char* english, const char* deutsch) { return quoted(german ? deutsch : english); };
    const auto reason = report.at("reason").get<std::string>();
    std::string body = "material \"Black\"; anchorType Center; anchorPos 0 0; hasTitlebar true; title \"MT2 Mod Framework\"; corners \"BottomRight\"; cornerSize 12; "
        "hideOnEscape true; transitionType rez; rezSpeed fast; dims 800 520; content {\n"
        "mmoView { id \"panel\"; " + place(10, 10, 780, 500) + "material \"PanelBacking\"; border true; edges All; corners \"TopRight BottomLeft BottomRight\"; content {\n" +
        words("title", 20, 12, 740, 30, 22, white, say("There was a problem last time", "Letztes Mal gab es ein Problem")) +
        words("reason", 20, 48, 740, 54, 14, white, quoted(mod + ": " + reason), "topleft") +
        words("recipient", 20, 106, 740, 40, 14, muted, say("Do you want to send this report to DooDesch, the developer of the MT2 Mod Framework? It contains no save and is deleted after 30 days.",
            "Möchtest du diesen Bericht an DooDesch schicken, den Entwickler des MT2 Mod Framework? Er enthält keinen Spielstand und wird nach 30 Tagen gelöscht."), "topleft") +
        scroll(20, 154, 740, 274, contents(report, 740)) +
        words("status", 20, 444, 380, 36, 14, white, "\"\"") +
        button("keep", 420, 444, 160, 36, "MT2FWReportKeep", "cancel", "PanelButtonBackground") + caption("keep", 420, 444, 160, 36, 15) +
        button("send", 600, 444, 160, 36, "MT2FWReportSend", "confirm") + caption("send", 600, 444, 160, 36, 15) + "} }\n} }\n";
    Window result;
    result.name = "mt2fw_report_" + digest(body).substr(0, 20);
    result.source = mods_window::statements("mmoWindow { id \"" + result.name + "\"; " + body);
    return result;
}
}
