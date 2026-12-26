#pragma once
#include <mt2fw/core.h>

namespace mt2fw::data { class Files; }
// Windows that show a problem report before the player sends it. Holds no game state and calls nothing in the game.
namespace mt2fw::mt2::report_window {
// The pane in the crash window of the game that holds our report.
inline constexpr const char* crash_pane = "mt2fw_report";
// Adds our report to the window in which the game asks about a crash. The text and the report of the game stay.
void extend_crash_window(data::Files& files, const Json& report);

struct Window { std::string name, source; };
// Asks about a session that a mod ended because of a problem.
Window question(const Json& report, const std::string& mod, bool german);
}
