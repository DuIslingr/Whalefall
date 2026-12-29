// SPDX-License-Identifier: GPL-3.0-or-later
// Xenoblade Chronicles X: Definitive Edition - Nintendo Switch 2 Edition: facts about the game for the runtime
// (after runtime/games/xc2ns2 of xc2-ns2-recomp).
#pragma once
#include <cstdint>
#include "nxrt/game.h"

void nxrt_register_game_xcxns2_core();

namespace nxrt::games::xcxns2 {
const game::Info& data_info();
const game::Info& core_info();
}  // namespace nxrt::games::xcxns2
