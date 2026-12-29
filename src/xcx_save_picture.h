// SPDX-License-Identifier: GPL-3.0-or-later
// The picture in a save (256x256, three bytes a pixel, .tmb), as in XC3 (its src/xc3_save_picture.h). main+0x9fb550 draws the scene into a small
// texture, but through a second, temporary texture object over the same memory; a few frames later main+0xa6c380 (object +0x418 is the texture)
// reads the pixels straight from that memory. On the console the GPU wrote them there. Here the drawing went into a Vulkan image that was freed
// with the temporary object, so a save held whatever the memory held before: black with a few stray dots.
// The texture gets its image before the drawing, the temporary object shares it, and it is copied into the memory before the game reads it.
#pragma once
#include <cstdint>
#include <cstring>

#include "nxrt/abi.h"
#include "nxrt/hooks.h"
#include "nxrt/log.h"
#include "nxrt/nvn.h"

namespace xcx::save_picture {

inline uint64_t rd(uint64_t a) { uint64_t v; std::memcpy(&v, reinterpret_cast<const void*>(static_cast<uintptr_t>(a)), 8); return v; }
inline uint64_t nvn_of(uint64_t texture) { return texture ? rd(texture + 0x18) : 0; }

// main+0x9fb5c8: the texture (x19) has its size, the temporary object is made next.
inline void on_draw(::Ctx* c, uint64_t, void*) {
    if (const uint64_t t = nvn_of(c->x[19]); !t || !nxrt::nvn::texture_hold_image(t)) NXLOG_W("xcx", "save picture: no image to draw it into");
}

inline int on_read(::Ctx* c, uint64_t, void*) {
    const uint64_t t = nvn_of(rd(c->x[0] + 0x418));
    if (!t) return 0;                                     // this one has no texture (it holds a file)
    if (nxrt::nvn::texture_read_back(t)) NXLOG_I("xcx", "save picture: read back");
    else NXLOG_W("xcx", "save picture: could not be read back, it will be black");
    return 0;
}

inline void install(uint64_t main_base) {
    nxrt::hook_add_inline(main_base + 0x9fb5c8, on_draw);
    nxrt::hook_add_entry(main_base + 0xa6c380, on_read);
}

}  // namespace xcx::save_picture
