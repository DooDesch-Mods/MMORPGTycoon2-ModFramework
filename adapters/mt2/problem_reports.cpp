#include "problem_reports.h"
#include "crypto.h"
#include "problem_report.h"
#include "report_window.h"
#include <array>
#include <atomic>
#include <thread>
#include <windows.h>
#include <winhttp.h>
#pragma comment(lib, "winhttp.lib")

namespace mt2fw::mt2::problem_reports {
namespace {
constexpr size_t body_limit = 256 * 1024;
Runtime* runtime = nullptr;
fs::path folder;
problem::Session session;
Json crash_report, aborted_report;
std::string run;
bool noted = false, recorded = false;
std::atomic<State> progress{State::idle};
std::jthread worker;

struct Handle {
    HINTERNET value = nullptr;
    ~Handle() { if (value) WinHttpCloseHandle(value); }
    operator HINTERNET() const { return value; }
};
void require(bool accepted, const std::string& cause) { if (!accepted) throw std::runtime_error(cause + ", Win32=" + std::to_string(GetLastError())); }

std::string text_of(const fs::path& path) {
    constexpr uintmax_t limit = 4 * 1024 * 1024;
    if (!fs::exists(path)) return {};
    std::ifstream input(path, std::ios::binary);
    const auto size = fs::file_size(path);
    if (size > limit) input.seekg(std::streamoff(size - limit));
    std::string result(std::istreambuf_iterator<char>{input}, {});
    if (input.bad()) throw std::runtime_error("File cannot be read: " + path_text(path));
    return result;
}
// The folder of the current Steam account below the profile, where the game keeps its logs.
fs::path user_folder() {
    const auto module = GetModuleHandleW(L"libphysfs.dll");
    const auto directory = module ? reinterpret_cast<const char*(*)()>(GetProcAddress(module, "PHYSFS_getWriteDir")) : nullptr;
    const char* path = directory ? directory() : nullptr;
    if (!path) throw std::runtime_error("The game has no folder for its logs");
    return fs::u8path(path);
}
void upload(const Json& report) {
    const auto body = report.dump();
    if (body.size() > body_limit) throw std::runtime_error("The report is larger than 256 KiB");
    Handle internet{WinHttpOpen(L"MT2ModFramework/1", WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, nullptr, nullptr, 0)};
    require(internet, "No connection can be made");
    require(WinHttpSetTimeouts(internet, 5000, 5000, 10000, 10000), "The timeouts were refused");
    Handle connection{WinHttpConnect(internet, L"support.doodesch.de", INTERNET_DEFAULT_HTTPS_PORT, 0)};
    require(connection, "The server cannot be reached");
    Handle request{WinHttpOpenRequest(connection, L"POST", L"/api/diagnostics", nullptr, nullptr, nullptr, WINHTTP_FLAG_SECURE)};
    require(request, "The request cannot be made");
    DWORD policy = WINHTTP_OPTION_REDIRECT_POLICY_NEVER;
    require(WinHttpSetOption(request, WINHTTP_OPTION_REDIRECT_POLICY, &policy, sizeof(policy)), "Redirects cannot be turned off");
    require(WinHttpSendRequest(request, L"Content-Type: application/json\r\n", DWORD(-1), const_cast<char*>(body.data()), DWORD(body.size()), DWORD(body.size()), 0) &&
        WinHttpReceiveResponse(request, nullptr), "The server did not answer");
    DWORD code = 0, size = sizeof(code);
    require(WinHttpQueryHeaders(request, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, nullptr, &code, &size, nullptr), "The answer has no status");
    if (code != 201) throw std::runtime_error("The server refused the report, HTTP " + std::to_string(code));
    std::string answer; std::array<char, 2048> buffer{}; DWORD count = 0;
    do {
        require(WinHttpReadData(request, buffer.data(), DWORD(buffer.size()), &count), "The receipt cannot be read");
        answer.append(buffer.data(), count);
        if (answer.size() > 8192) throw std::runtime_error("The receipt is too large");
    } while (count);
    const auto receipt = Json::parse(answer).at("receipt");
    if (receipt.at("report_id") != report.at("report_id") || receipt.at("upload_sha256") != digest(body)) throw std::runtime_error("The receipt belongs to another report");
}
}

void prepare(Runtime& owner, const fs::path& profile, const fs::path& game) {
    runtime = &owner; folder = profile / "reports"; run = problem::random_id();
    session = problem::begin(folder, profile / "logs" / "framework.jsonl");
    owner.on_problem = [](const std::string& mod, const std::string& version, const std::string& reason) {
        // Later problems of a session mostly follow from the first one.
        if (noted) return false;
        problem::record_note(folder, {mod, version, reason});
        return noted = true;
    };
    try {
        // The game moves the file into its folder before it asks. It can still be at its first place now.
        const auto user = user_folder(); const auto moved = user / "crashreports" / "crash.rpt";
        const bool ready = fs::exists(moved);
        const auto report = text_of(ready ? moved : game / "MT2.RPT");
        if (!report.empty()) crash_report = problem::crash_report(session, report, text_of(ready ? user / "crashreports" / "log.txt" : user / "log_previous.txt"), problem::random_id(), run);
    } catch (const std::exception& error) { crash_report = nullptr; owner.log("framework", "warn", std::string("The last crash cannot be read: ") + error.what()); }
    aborted_report = problem::aborted_report(session, problem::random_id(), run);
    if (!crash_report.is_null()) owner.before_data = [](data::Files& files) {
        try { report_window::extend_crash_window(files, crash_report); }
        catch (...) { crash_report = nullptr; throw; }
    };
}
void started(const std::string& game_hash) {
    if (!runtime || std::exchange(recorded, true)) return;
    Json mods = Json::array();
    for (const auto& plugin : runtime->plugins()) if (plugin->active) mods.push_back({{"id", plugin->manifest.id}, {"version", plugin->manifest.version}});
    problem::record_build(folder, {{"framework", runtime->status().at("version")}, {"game", game_hash}, {"mods", mods}});
}
const Json& crash() { return crash_report; }
const Json& aborted() { return aborted_report; }
std::string aborted_by() {
    if (!session.note) return {};
    for (const auto& plugin : runtime->plugins()) if (plugin->manifest.id == session.note->mod) return plugin->manifest.name;
    return session.note->mod;
}
void send(const Json& report) {
    if (report.is_null() || progress == State::sending || progress == State::sent) return;
    auto value = report; value["consent"] = true;
    progress = State::sending;
    if (worker.joinable()) worker.join();
    worker = std::jthread([value = std::move(value)] {
        const auto id = value.at("report_id").get<std::string>();
        try { upload(value); runtime->log("framework", "info", "Problem report sent: " + id); progress = State::sent; }
        catch (const std::exception& error) { runtime->log("framework", "error", "Problem report " + id + " was not sent: " + error.what()); progress = State::failed; }
    });
}
void answered() {
    aborted_report = nullptr;
    if (session.note) problem::answered(folder, *session.note);
    session.note.reset();
}
State state() { return progress; }
void stop() { if (worker.joinable()) worker.join(); }
}
