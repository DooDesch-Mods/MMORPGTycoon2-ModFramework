#pragma once
#include "data_files.h"

namespace mt2fw::mt2 {
// Connects data changes to the game's virtual file system (PhysFS). The archives must be mounted already.
void connect_game_files(data::Files& files);
}
