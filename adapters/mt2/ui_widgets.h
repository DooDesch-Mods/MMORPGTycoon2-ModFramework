#pragma once
#include "mt2fw/core.h"

namespace mt2fw::mt2::widgets {
// Opens a mod window or, with an anchor, a borderless overlay. index spreads new windows over the screen.
bool begin(const std::string& mod, const Json& args, size_t index, bool ignore_input);
Json draw(const std::string& mod, const std::string& operation, const Json& args);
// Draws a choice list and returns true when the user picked another option.
bool choice(const std::string& label, Json& value, const Json& options);
// Queues a short message; draw_notices shows all current ones in the frame.
Json notify(const Json& args);
void draw_notices();
}
