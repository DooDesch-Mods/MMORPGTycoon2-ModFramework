#include "data_document.h"
#include "data_files.h"
#include "problem_report.h"
#include "report_window.h"
#include <algorithm>
#include <iostream>
#include <regex>

using namespace mt2fw;
void require(bool value, const std::string& cause) { if (!value) throw std::runtime_error(cause); }
bool has(const std::string& text, const std::string& part) { return text.find(part) != std::string::npos; }
std::string joined(const std::vector<std::string>& lines) { std::string result; for (const auto& line : lines) result += line + '\n'; return result; }

const std::string crash_file =
    "-------------------\n\nError occurred on Monday, January 1, 2024 at 10:00:00.\n\nold.exe caused an old problem\n\n"
    "-------------------\n\nError occurred on Friday, December 25, 2026 at 22:24:24.\n\n"
    "MT2.exe caused an Access Violation at location 0000000140028960 in module MT2.exe Reading from location 0000000000000000.\n\n"
    "AddrPC           Params\n"
    "0000000140028960 0000022782535600 00007FF7116B0634 0000000000000030  MT2.exe!0x28960\n"
    "00007FFD82DD28D0 00000225CD210000 00000225CFD20107 00000225CFE01500  MT2Framework.dll!0x28d0\n"
    "00007FFD00001000 0000000000000000 0000000000000000 0000000000000000  unknown.dll!0x1000\n\n"
    "0000000140000000-0000000142000000 MT2.exe\n"
    "00007FFD82DD0000-00007FFD83000000 MT2Framework.dll 0.11.0.0\n";
// The parts of the game's window that the Framework changes.
const std::string crash_window =
    "mmoWindow\n{\n\tid \"CrashReport\"\n\tdims 800 600\n\tanchorPos 0 0\n\tcontent\n\t{\n"
    "\t\tmmoTextPane { text \"{crashreport_title}\"; anchorPos 0 20; dims 700 24; }\n"
    "\t\tmmoTextPane { text \"{crashreport_description}\"; anchorPos 0 60; dims 700 180; }\n"
    "\t\tmmoTextPane { text \"{crashreport_datatobesent_label}\"; anchorPos 0 480; dims 600 15; }\n"
    "\t\tmmoScrollContainer\n\t\t{\n\t\t\tdims 740 230;\n\t\t\tcontent\n\t\t\t{\n\t\t\t\tmmoScrollView { dims 740 230; content { mmoGridTextView { id log; dims 740 230; } } }\n\t\t\t}\n\t\t}\n"
    "\t}\n}\n";

int main() {
    const auto folder = fs::temp_directory_path() / ("mt2fw-report-" + problem::random_id());
    try {
        const std::regex uuid("^[0-9a-f]{8}-[0-9a-f]{4}-4[0-9a-f]{3}-[89ab][0-9a-f]{3}-[0-9a-f]{12}$");
        require(std::regex_match(problem::random_id(), uuid), "Report ID is not a random UUID");

        const auto safe = problem::redact("C:\\Users\\someone\\x.log 76561198000000000 10.0.0.1:80 token=abc me@example.org password: \"p q\"");
        for (const char* part : {"someone", "7656", "10.0.0.1", "abc", "example.org", "p q"}) require(!has(safe, part), std::string("Private text stays in the report: ") + part);
        require(problem::line("a\x01\xff\xc3\xa4 ", 10) == "a ?\xc3\xa4", "Broken text is not repaired");
        require(problem::line("\xc3\xa4\xc3\xa4", 3) == "\xc3\xa4", "A limit cuts a letter in half");
        require(problem::line("\xed\xa0\x80", 10) == "???", "A lone surrogate reaches the report");

        // The first start notes a problem, the next one finds it.
        fs::create_directories(folder);
        std::ofstream(folder / "framework.jsonl", std::ios::binary) << "cut off\n{\"mod\":\"a.b\",\"level\":\"error\",\"message\":\"Lost C:\\\\Users\\\\someone\\\\file\"}\n";
        const auto store = folder / "reports";
        require(!problem::begin(store, folder / "missing.jsonl").note, "A first start has a problem");
        problem::record_build(store, {{"framework", "0.11.0"}, {"game", std::string(64, 'a')}, {"mods", {{{"id", "a.b"}, {"version", "1.0.0"}}, {{"id", "bad\nid"}, {"version", "1"}}}}});
        const problem::Note note{"a.b", "1.0.0", "The worlds {did} not match"};
        problem::record_note(store, note);
        auto session = problem::begin(store, folder / "framework.jsonl");
        require(session.note && session.note->reason == note.reason, "The noted problem is lost");
        require(session.log == std::vector<std::string>{"[a.b] error: Lost [path]"}, "The log is not read or not redacted");

        const auto aborted = problem::aborted_report(session, problem::random_id(), problem::random_id());
        require(aborted.at("kind") == "aborted" && aborted.at("mod") == "a.b" && aborted.at("consent") == false && aborted.at("crash").is_null(), "Aborted report differs");
        require(aborted.at("build").at("mods").size() == 1, "A mod with an invalid ID is in the report");

        const auto crash = problem::crash_report(session, crash_file, "game line\n", problem::random_id(), problem::random_id());
        require(crash.at("kind") == "crash" && has(crash.at("reason"), "Access Violation") && !has(crash.at("reason"), "old problem"), "The last crash is not the one in the report");
        require(crash.at("crash").at("frames") == Json::array({{{"module", "MT2.exe"}, {"offset", "0x28960"}}, {{"module", "MT2Framework.dll"}, {"offset", "0x28d0"}}}), "Places of the crash differ");
        require(crash.at("log").back() == "game line", "The log of the game is missing");
        require(problem::crash_report(session, "MT2.exe caused an error", "", "", "").is_null(), "A crash without the Framework makes a report");

        // Everything that is sent can be read, also in long lines.
        const auto text = joined(problem::readable(crash, 40));
        for (const char* part : {"0.11.0", "a.b 1.0.0", "MT2Framework.dll 0x28d0", "game line"}) require(has(text, part), std::string("The player cannot read: ") + part);
        auto lengthy = aborted; lengthy["reason"] = std::string(39, 'x') + "\xc3\xa4" + std::string(60, 'y');
        const auto wrapped = problem::readable(lengthy, 40);
        require(std::all_of(wrapped.begin(), wrapped.end(), [](const auto& line) { return line.size() <= 40 && problem::line(line, 100) == line; }), "A line is too long or cut inside a letter");

        const auto question = mt2::report_window::question(aborted, "A mod", false);
        require(std::count(question.source.begin(), question.source.end(), '{') == std::count(question.source.begin(), question.source.end(), '}'), "The question is not balanced");
        require(has(question.source, "A mod: The worlds (did) not match") && has(question.source, "MT2FWReportKeep") && has(question.source, "MT2FWReportSend"), "The question is incomplete");
        require(mt2::report_window::question(aborted, "A mod", true).name != question.name, "Two languages share one window name");

        data::Files files; std::map<std::string, std::string> served;
        files.source = [](const std::string& path) -> std::optional<std::string> {
            if (path == "crashreport.win") return crash_window;
            if (path.starts_with("i18n/")) return "crashreport_title \"Eek\"\n";
            return std::nullopt;
        };
        files.source_list = [](const std::string&) { return std::vector<std::string>{"english/", "german/"}; };
        files.mount = [](const std::vector<fs::path>&) {};
        files.serve = [&](const std::map<std::string, std::string_view>& texts) { for (const auto& [path, value] : texts) served[path] = value; };
        mt2::report_window::extend_crash_window(files, crash);
        for (const auto& problem : files.finish(folder / "cache")) require(!problem.lost, problem.text);
        const auto& window = served.at("crashreport.win");
        const data::Document read(window);
        require(read.get("mmoWindow/dims") == Json::array({"800 700"}) && has(window, "{crashreport_title}") && has(window, "{crashreport_description}") && has(window, "id log"), "The question of the game is gone");
        require(has(window, "{mt2fw_report_game}") && has(window, std::string("id \"") + mt2::report_window::crash_pane + "\"") && has(window, "MT2Framework.dll 0x28d0"), "Our report cannot be read before sending");
        require(has(served.at("i18n/german/00-base.vrt"), "VectorStorm, den Entwickler") && has(served.at("i18n/english/00-base.vrt"), "DooDesch, the developer"), "The recipients are not named");
        require(files.shared_digest().empty(), "The question changes what players compare in co-op");

        problem::answered(store, note);
        require(!fs::exists(store / "problem.json"), "An answered problem stays open");
        problem::record_note(store, note);
        require(!problem::begin(store, folder / "framework.jsonl").note, "The same problem is asked about again");
        problem::record_note(store, {"a.b", "1.0.1", note.reason});
        problem::answered(store, note);
        require(bool(problem::begin(store, folder / "framework.jsonl").note), "A new problem is gone with the old one");
        fs::remove_all(folder);
        std::cout << "problem report: ok\n"; return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        std::error_code cause; fs::remove_all(folder, cause);
        if (cause) std::cerr << "Test folder stays: " << cause.message() << '\n';
        return 1;
    }
}
