#pragma once
#include "mt2fw/core.h"
#include <optional>

// Reports about a crash or an aborted session. The player reads one at the next start and decides whether it is sent.
namespace mt2fw::problem {
// What a mod said about the session that ended because of a problem.
struct Note { std::string mod, version, reason; };
// The game start before this one.
struct Session {
    Json build = Json::object();        // framework, game and mods, as the report names them
    std::vector<std::string> log;       // last lines of the Framework log
    std::optional<Note> note;
};

// Removes folders, account numbers, addresses, mail addresses and secrets.
std::string redact(std::string text);
// Keeps valid UTF-8 without control characters.
std::string line(std::string text, size_t limit);
// The place of the last crash in a report file of the game: the sentence about it and the modules with offsets.
// Empty when the file has no crash or when the Framework was not part of the game.
std::optional<Json> crash_place(const std::string& report, std::string& reason);

Json crash_report(const Session& session, const std::string& report, const std::string& game_log, const std::string& id, const std::string& run);
Json aborted_report(const Session& session, const std::string& id, const std::string& run);
// The report as the player reads it, one fact per line. Long lines continue on the next one, so nothing is hidden.
std::vector<std::string> readable(const Json& report, size_t width);
std::string random_id();

// Takes over what the game start before this one left in the folder, and begins the record of this one.
Session begin(const fs::path& folder, const fs::path& framework_log);
void record_build(const fs::path& folder, const Json& build);
void record_note(const fs::path& folder, const Note& note);
// The player decided about this problem. The same problem is not asked about again.
void answered(const fs::path& folder, const Note& note);
}
