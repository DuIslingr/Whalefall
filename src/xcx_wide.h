// SPDX-License-Identifier: GPL-3.0-or-later
// A wider picture (nxrt/monolith/wide.h): where the cameras, the UI's pieces and its masks are worked out.
#pragma once
#include "nxrt/monolith/wide.h"

namespace xcx::wide {
inline constexpr nxrt::monolith::wide::Row kRows[] = {
    {0xa59178, 21, 19}, {0xa5d664, 21, 19}, {0xa5f930, 0, 20}, {0xa5fbf4, 8, 20}, {0xa5fdf8, 1}, {0xa6008c, 8}, {0xa6022c, 8, 19},
    {0xa604f0, 8, 20}, {0xa606e8, 8, 20}, {0xa60950, 8, 20}, {0xa60ba4, 1}, {0xa60e14, 1}, {0xa61088, 1}, {0xa63e08, 21, 19}, {0xa6c648, 22, 19},
};
inline constexpr uint16_t kMatrices[] = {0x5d0, 0x610, 0x650, 0x690, 0x710};

inline float screen_width(const ::Ctx* c) {   // the UI (x23) has the width for each kind of target the piece (x20) may be drawn into
    const uint64_t kind = nxrt::monolith::wide::read<uint8_t>(c->x[20] + 0xee) & 0xf;
    return nxrt::monolith::wide::read<float>(c->x[23] + 0x7b8 + kind * 4);
}
inline constexpr nxrt::monolith::wide::Places kPlaces = {
    .camera = 0x9995b8, .camera_reg = 19, .culling = 0xa4b490,
    .ui_cameras = 0xa7c690, .matrices = kMatrices, .matrix_count = 5, .tilted_camera = 0xa7c958,
    .rows = kRows, .row_count = sizeof kRows / sizeof kRows[0], .picture_file = 0xe0,
    .clip = 0xa6baf0, .clip_piece = 20, .clip_at = 0x398, .screen_width = screen_width,
    .mask = 0xa6bf3c, .mask_at = 0, .save_picture = 0x9fb73c};
inline void install(uint64_t main_base) { nxrt::monolith::wide::install(main_base, "xcx", kPlaces); }
inline constexpr nxrt::play::GameChoice kRow = nxrt::monolith::wide::row("xcx");
}  // namespace xcx::wide
