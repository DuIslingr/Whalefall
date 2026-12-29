// SPDX-License-Identifier: GPL-3.0-or-later
// The sun's shadow maps (nxrt/monolith/shadows.h). Maps of 1024 and 512, small ones: 3x stays below what the other games use.
#pragma once
#include "nxrt/monolith/shadows.h"

namespace xcx::shadows {
inline constexpr nxrt::monolith::shadows::Place kPlaces[] = {
    {0x9fe878, 25, 0, true},   // the memory of a map, for the nine that follow
    {0xa0fc4c, 8, 0, false}, {0xa0fcc0, 8, 0, false}, {0xa0fd38, 8, 0, false},   // the size a scene asks for
};
inline void install(uint64_t main_base) { nxrt::monolith::shadows::install(main_base, "xcx", kPlaces, 1024, 3); }
inline constexpr nxrt::play::GameChoice kRow = nxrt::monolith::shadows::row(
    "xcx", 4,
    "太阳阴影的精细程度是游戏原本的几倍，边缘更清晰、更稳定。数值越大，占用的内存和显存越多。下次启动游戏时生效。",
    "How many times finer than in the original the sun's shadows are, with sharper and steadier edges. Higher takes more memory, also on the graphics card. Applies the next time the game starts.");
}  // namespace xcx::shadows
