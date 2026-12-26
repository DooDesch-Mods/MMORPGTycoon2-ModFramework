#include "problem_report.h"
#include "crypto.h"
#include <algorithm>
#include <cctype>
#include <fstream>
#include <random>
#include <regex>
#include <sstream>

namespace mt2fw::problem {
namespace {
constexpr size_t frame_limit = 64, log_lines = 80, line_limit = 300, reason_limit = 1000;

std::vector<std::string> last_lines(const std::string& text, size_t count) {
    std::vector<std::string> result;
    std::istringstream input(text);
    for (std::string item; std::getline(input, item);) if (auto safe = redact(line(item, line_limit)); !safe.empty()) result.push_back(std::move(safe));
    if (result.size() > count) result.erase(result.begin(), result.end() - ptrdiff_t(count));
    return result;
}
// Versions and IDs that the server accepts; anything else would make it refuse the whole report.
bool label(const std::string& text) {
    static const std::regex form("^[A-Za-z0-9_.:/ -]{1,120}$");
    return std::regex_match(text, form);
}
Json base(const Session& session, const char* kind, const std::string& id, const std::string& run) {
    Json mods = Json::array();
    for (const auto& mod : session.build.value("mods", Json::array()))
        if (mods.size() < 128 && label(mod.value("id", std::string())) && label(mod.value("version", std::string())))
            mods.push_back({{"id", mod["id"]}, {"version", mod["version"]}});
    return {{"schema", 1}, {"product", "mmorpgtycoon2-framework"}, {"report_id", id}, {"diagnostic_session", run}, {"kind", kind},
        {"consent", false}, {"comment", ""}, {"mod", ""}, {"reason", ""}, {"crash", nullptr}, {"log", session.log},
        {"build", {{"framework", session.build.value("framework", std::string("0.0.0"))}, {"game", session.build.value("game", std::string())}, {"mods", mods}}}};
}
void add_note(Json& report, const Session& session) {
    if (!session.note) return;
    if (label(session.note->mod)) report["mod"] = session.note->mod;
    auto reason = report["reason"].get<std::string>();
    if (!reason.empty()) reason += " ";
    report["reason"] = reason + redact(line(session.note->reason, reason_limit));
}
std::string key(const Note& note) { return digest(note.mod + '\n' + note.version + '\n' + note.reason); }
std::string file_text(const fs::path& path, size_t limit) {
    std::ifstream input(path, std::ios::binary | std::ios::ate);
    if (!input) return {};
    const auto size = size_t(input.tellg()), start = size > limit ? size - limit : 0;
    std::string result(size - start, '\0');
    input.seekg(std::streamoff(start));
    input.read(result.data(), std::streamsize(result.size()));
    if (!input) throw std::runtime_error("File cannot be read: " + path_text(path));
    return result;
}
}

std::string redact(std::string text) {
    static const std::vector<std::pair<std::regex, const char*>> rules{
        {std::regex(R"(\d{17,})"), "[account]"},
        {std::regex(R"(\b(?:\d{1,3}\.){3}\d{1,3}(?::\d+)?\b)"), "[address]"},
        {std::regex(R"(\bBearer\s+\S+)", std::regex::icase), "Bearer [redacted]"},
        {std::regex(R"(\b(token|password|authorization|cookie|secret|session_token)\s*[:=]\s*(?:"[^"]*"|'[^']*'|\S+))", std::regex::icase), "$1=[redacted]"},
        {std::regex(R"([\w.+-]+@[\w.-]+\.[A-Za-z]{2,})"), "[email]"},
        // A path can hold spaces, so everything up to a quote belongs to it. The other rules come first and still see their words.
        {std::regex(R"(/(?:home|Users)/[^\s"']+)"), "[path]"},
        {std::regex(R"(\b[A-Za-z]:[\\/][^\r\n"<>|]*)"), "[path]"}};
    for (const auto& [rule, with] : rules) text = std::regex_replace(text, rule, with);
    return text;
}

std::string line(std::string text, size_t limit) {
    std::string result;
    for (size_t i = 0; i < text.size() && result.size() < limit;) {
        const auto lead = static_cast<unsigned char>(text[i]);
        const size_t length = lead < 0x80 ? 1 : lead >= 0xc2 && lead < 0xe0 ? 2 : lead >= 0xe0 && lead < 0xf0 ? 3 : lead >= 0xf0 && lead < 0xf5 ? 4 : 0;
        bool whole = length && i + length <= text.size();
        for (size_t k = 1; whole && k < length; ++k) whole = (static_cast<unsigned char>(text[i + k]) & 0xc0) == 0x80;
        // Overlong forms, surrogates and values above U+10FFFF are not valid UTF-8 either.
        if (whole && length > 2) {
            const auto next = static_cast<unsigned char>(text[i + 1]);
            whole = !(lead == 0xe0 && next < 0xa0) && !(lead == 0xed && next >= 0xa0) && !(lead == 0xf0 && next < 0x90) && !(lead == 0xf4 && next >= 0x90);
        }
        if (!whole) { result += '?'; ++i; continue; }
        if (result.size() + length > limit) break;
        if (length > 1) result.append(text, i, length);
        else result += lead < 32 || lead == 127 ? ' ' : char(lead);
        i += length;
    }
    while (!result.empty() && result.back() == ' ') result.pop_back();
    return result;
}

std::optional<Json> crash_place(const std::string& report, std::string& reason) {
    if (report.find("MT2Framework.dll") == std::string::npos) return std::nullopt;
    const auto start = report.rfind("Error occurred on");
    std::istringstream input(start == std::string::npos ? report : report.substr(start));
    static const std::regex frame(R"(^([0-9A-Fa-f]{16}) .*\s(\S[^!]*)!\S+\s*$)"), module(R"(^([0-9A-Fa-f]{16})-([0-9A-Fa-f]{16})\s+(\S.*?)(?:\s+[0-9.]+)?\s*$)");
    struct Place { uint64_t address; std::string module; };
    std::vector<Place> places;
    std::map<std::string, uint64_t> bases;
    for (std::string item; std::getline(input, item);) {
        std::smatch part;
        if (reason.empty() && item.find(" caused ") != std::string::npos) reason = redact(line(item, reason_limit));
        else if (std::regex_match(item, part, module)) bases.emplace(part[3].str(), std::stoull(part[1].str(), nullptr, 16));
        else if (places.size() < frame_limit && std::regex_match(item, part, frame)) places.push_back({std::stoull(part[1].str(), nullptr, 16), part[2].str()});
    }
    if (reason.empty() && places.empty()) return std::nullopt;
    Json frames = Json::array();
    static const std::regex name("^[A-Za-z0-9_.+ -]{1,80}$");
    for (const auto& place : places) {
        const auto found = bases.find(place.module);
        if (found == bases.end() || place.address < found->second || !std::regex_match(place.module, name)) continue;
        std::ostringstream offset; offset << "0x" << std::hex << place.address - found->second;
        frames.push_back({{"module", place.module}, {"offset", offset.str()}});
    }
    return Json({{"code", ""}, {"frames", frames}});
}

Json crash_report(const Session& session, const std::string& report, const std::string& game_log, const std::string& id, const std::string& run) {
    std::string reason;
    auto place = crash_place(report, reason);
    if (!place) return nullptr;
    auto result = base(session, "crash", id, run);
    result["crash"] = *place; result["reason"] = reason;
    add_note(result, session);
    for (auto& item : last_lines(game_log, log_lines)) result["log"].push_back(item);
    return result;
}

Json aborted_report(const Session& session, const std::string& id, const std::string& run) {
    if (!session.note) return nullptr;
    auto result = base(session, "aborted", id, run);
    add_note(result, session);
    return result;
}

std::vector<std::string> readable(const Json& report, size_t width) {
    std::ostringstream out;
    out << (report.at("kind") == "crash" ? "Crash" : "Aborted session") << "\nFramework " << report.at("build").at("framework").get<std::string>() << '\n';
    for (const auto& mod : report["build"].at("mods")) out << mod.at("id").get<std::string>() << ' ' << mod.at("version").get<std::string>() << '\n';
    if (const auto mod = report.at("mod").get<std::string>(); !mod.empty()) out << "Reported by " << mod << '\n';
    if (const auto reason = report.at("reason").get<std::string>(); !reason.empty()) out << reason << '\n';
    if (report.at("crash").is_object()) for (const auto& frame : report["crash"].at("frames")) out << frame.at("module").get<std::string>() << ' ' << frame.at("offset").get<std::string>() << '\n';
    if (!report.at("log").empty()) out << "Log\n";
    for (const auto& item : report["log"]) out << item.get<std::string>() << '\n';
    std::vector<std::string> result;
    std::istringstream input(out.str());
    for (std::string item; std::getline(input, item);) {
        while (item.size() > width) {
            auto end = width;
            while (end > 1 && (static_cast<unsigned char>(item[end]) & 0xc0) == 0x80) --end;
            result.push_back(item.substr(0, end)); item = "   " + item.substr(end);
        }
        result.push_back(std::move(item));
    }
    return result;
}

std::string random_id() {
    std::random_device source;
    std::string result;
    for (int i = 0; i < 32; ++i) {
        if (i == 8 || i == 12 || i == 16 || i == 20) result += '-';
        const auto digit = source() & 15u;
        result += "0123456789abcdef"[i == 12 ? 4 : i == 16 ? (digit & 3) | 8 : digit];
    }
    return result;
}

Session begin(const fs::path& folder, const fs::path& framework_log) {
    Session result;
    fs::create_directories(folder);
    if (fs::exists(folder / "session.json")) result.build = read_json(folder / "session.json");
    if (fs::exists(folder / "problem.json")) {
        const auto note = read_json(folder / "problem.json");
        result.note = Note{note.at("mod"), note.at("version"), note.at("reason")};
        const auto known = fs::exists(folder / "answered.json") ? read_json(folder / "answered.json") : Json::array();
        if (std::find(known.begin(), known.end(), Json(key(*result.note))) != known.end()) { result.note.reset(); fs::remove(folder / "problem.json"); }
    }
    std::string log;
    std::istringstream input(file_text(framework_log, 256 * 1024));
    for (std::string item; std::getline(input, item);) {
        // The first line can start in the middle.
        const auto entry = Json::parse(item, nullptr, false);
        if (entry.is_object()) log += "[" + entry.value("mod", std::string()) + "] " + entry.value("level", std::string()) + ": " + line(entry.value("message", std::string()), line_limit) + "\n";
    }
    result.log = last_lines(log, log_lines);
    return result;
}
void record_build(const fs::path& folder, const Json& build) { fs::create_directories(folder); atomic_json(folder / "session.json", build); }
void record_note(const fs::path& folder, const Note& note) {
    fs::create_directories(folder);
    atomic_json(folder / "problem.json", {{"mod", note.mod}, {"version", note.version}, {"reason", line(note.reason, reason_limit)}});
}
void answered(const fs::path& folder, const Note& note) {
    constexpr size_t kept = 200;
    auto known = fs::exists(folder / "answered.json") ? read_json(folder / "answered.json") : Json::array();
    known.push_back(key(note));
    if (known.size() > kept) known.erase(known.begin());
    atomic_json(folder / "answered.json", known);
    if (!fs::exists(folder / "problem.json")) return;
    // This session can have noted a problem of its own in the meantime.
    const auto open = read_json(folder / "problem.json");
    if (open.at("mod") == note.mod && open.at("version") == note.version && open.at("reason") == note.reason) fs::remove(folder / "problem.json");
}
}
