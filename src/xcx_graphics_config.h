// SPDX-License-Identifier: GPL-3.0-or-later
// The game's graphics settings (its lib_nx file), changed while it runs: nxrt/monolith/graphics_config.h with this game's places.
// An older engine: main+0x99c660 reads the file straight into the first view, and main+0x99fc20 goes through the views once a frame.
#pragma once
#include <iterator>

#include "nxrt/monolith/graphics_config.h"
#include "xcx_graphics_rows.h"

namespace xcx::graphics_config {

inline constexpr nxrt::monolith::graphics_config::Layout kLayout = {
    .section = "xcx", .rows = kRows, .places = kPlaces, .count = kCount, .groups = kGroups, .group_count = std::size(kGroups),
    .note = "# Xenoblade Chronicles X: Definitive Edition: changes to the game's graphics settings. The settings menu writes this file (tab \"Advanced\").\n"
            "# It can also be edited here: the game takes changes over within a second or two while it runs. Only what differs from the game's own\n"
            "# value is needed. The menu writes the whole file anew, so keep notes of your own in another file.\n"
            "#     name  type = value(s)          int: 0 off, 1 on    float: a number    vec3, vec4: colours, red green blue (alpha), 1 = full\n"
            "#     ... always                     also when it is the game's own value: scenes can then not change it\n"
            "# If the game does not start any more: delete this file, or put  graphics_config = false  under [xcx] in nxrt.ini.\n",
    .manager = 0, .view = 0, .views = 0x128,
    .read = 0x99ec50, .read_has_manager = false, .new_view = 0, .new_view_reg = 0, .new_view_offset = 0,
    .prepare = 0, .after_scene = 0x9a0310, .after_scene_view = 0x8a4};

inline void install(uint64_t main_base) { nxrt::monolith::graphics_config::install(main_base, kLayout); }

}  // namespace xcx::graphics_config
