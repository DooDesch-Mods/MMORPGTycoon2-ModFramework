#pragma once
#include <mt2fw/core.h>

// Collects what went wrong in the last game start and sends it when the player agrees.
namespace mt2fw::mt2::problem_reports {
enum class State { idle, sending, sent, failed };
// Call before the mods load: takes over the traces of the last start and connects the runtime.
void prepare(Runtime& runtime, const fs::path& profile, const fs::path& game);
// Notes what runs in this start, for a report after the next one.
void started(const std::string& game_hash);
// The report the game's own question also covers, or null.
const Json& crash();
// The report the Framework asks about itself, or null.
const Json& aborted();
std::string aborted_by();
// The player agreed to this report. The work runs on a thread of its own.
void send(const Json& report);
// The player decided about the noted problem.
void answered();
State state();
void stop();
}
