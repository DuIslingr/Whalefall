// SPDX-License-Identifier: GPL-3.0-or-later
// Where this game asks how far away something is and which effects its picture has (nxrt/monolith/picture.h has the settings and what each
// kind of place does).
#pragma once
#include "nxrt/monolith/picture.h"

namespace xcx::picture {
using nxrt::monolith::picture::Kind;
inline constexpr nxrt::monolith::picture::Place kPlaces[] = {
    {0x9d2924, Kind::Sum10}, {0xa2cfe8, Kind::Sum10}, {0xa2de9c, Kind::Sum10},   // models, with a copy for the fade between two levels
    {0x9d1574, Kind::Squared1}, {0x9d3384, Kind::Squared1}, {0xa2ccf0, Kind::Squared1},   // scenery nodes
    {0x9d1598, Kind::Squared0}, {0x9d33a8, Kind::Squared0}, {0xa2cd14, Kind::Squared0},   //    " without the global offset
    {0xa00f84, Kind::BlurX8}, {0x9ed5d8, Kind::BlurX8},   // motion blur: the update, then what it needs
    {0xa00fa0, Kind::FieldX9},   // depth of field
};
inline void install(uint64_t main_base) { nxrt::monolith::picture::install(main_base, "xcx", kPlaces); }
}  // namespace xcx::picture
