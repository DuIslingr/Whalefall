// SPDX-License-Identifier: GPL-3.0-or-later
// Field of view (nxrt/monolith/fov.h): where the player's camera hands on its angle: a frame of the game, and the one drawn in between.
#pragma once
#include "nxrt/monolith/fov.h"

namespace xcx::fov {
inline constexpr uint32_t kPlaces[] = {0xa3e6c, 0xa40bc};
inline void install(uint64_t main_base) { nxrt::monolith::fov::install(main_base, "xcx", kPlaces); }
inline constexpr nxrt::play::GameChoice kRow = nxrt::monolith::fov::row("xcx");
}  // namespace xcx::fov
