// SPDX-License-Identifier: GPL-3.0-or-later
// 90 and 120 fps, picked by the settings menu's frame limit (nxrt/monolith/frame_rate.h).
//
// The game thinks 30 times a second. Its 60 fps mode draws a second picture for each step, in which only what is seen moves on. Above 60 it
// goes on thinking 30 times and draws two or three pictures in between (nxrt/monolith/in_between.h): the speed of the game cannot change, and
// the cost is in drawing. Buttons are read as often as before.
//
// The game object (*(main+0x1ec9018)) has +0x301 = the 60 mode is on, +0x302 = this picture is one in between; main+0xa988c4 turns the second
// over once per frame, which is where the pictures are counted. Whatever depends on the rate asks for one of the two flags, for the length of a
// frame or for a clock made from them, so the places below are found by who asks. Each does at two pictures what the game does itself.
//
// Cutscenes and films stay at 60: their players blend in too many ways of their own.
#pragma once
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstring>

#include "nxrt/abi.h"
#include "nxrt/hooks.h"
#include "nxrt/monolith/frame_rate.h"
#include "nxrt/monolith/in_between.h"
#include "nxrt/movie_vdec.h"

namespace xcx::frame_rate {
namespace rate = nxrt::monolith::frame_rate;
namespace ib = nxrt::monolith::in_between;

inline ib::Pictures g_pictures;
inline std::atomic<uint64_t> g_base{0};

template <class T> inline T& at(uint64_t a) { return *reinterpret_cast<T*>(static_cast<uintptr_t>(a)); }

// main+0x1e266d0: the cutscene player; +0x10 bit 1 = one is being made ready, bit 2 = it plays.
inline bool cutscene() {
    const uint64_t player = at<uint64_t>(at<uint64_t>(g_base.load(std::memory_order_relaxed) + 0x1e266d0));
    return player && (at<uint32_t>(player + 0x10) & 6u);
}

inline int pictures_wanted() {
    static ib::Governor governor;
    const int fps = cutscene() || nxrt::media::is_movie_playing() ? 60 : rate::wanted();
    const double now = std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
    const int k = governor.pick(fps / 30, now);
    rate::set("xcx", k * 30);
    return k;
}

// main+0xa98908, before the game stores the flag it has turned over (w9; x8 = the game object).
inline void on_frame(::Ctx* c, uint64_t, void*) {
    if (!at<uint8_t>(c->x[8] + 0x301)) {
        if (g_pictures.more()) g_pictures.off();
        rate::set("xcx", 60);
        return;
    }
    c->x[9] = g_pictures.next((c->x[9] & 1) == 0, pictures_wanted);
}

// The display's refresh period, for the game's wait and for the length of a frame. Called by the wrapper of main+0xab1628 (xcx_boot.cpp).
inline float period(float games) { return g_pictures.more() ? games * g_pictures.less() : games; }

// Numbers the game has for two pictures, in a register at the time of the hook.
enum class How : uint8_t { Less, More, Ease, Stiffness, ClothStep };
struct Place { uint32_t offset; uint8_t reg; How how; };
inline constexpr Place kPlaces[] = {
    {0x321cd8, 0, How::More}, {0x32455c, 0, How::More},     // a whole step made from the frame's length
    {0xa53588, 0, How::More},                               // the menus' clock: frames per second
    {0xa5aee0, 1, How::More}, {0xa6159c, 9, How::More},     // short menu animations, moved on once per step
    {0xa0acf4, 0, How::More},                               // motion blur: how much of a step a picture covers
    {0x13bfa4, 0, How::More},                               // a timer that counts pictures
    {0x294ba4, 0, How::Less}, {0x291db4, 1, How::Less},     // effects
    {0xa4a334, 1, How::Less},                               // the animation of models
    {0x193aa8, 0, How::Less}, {0x193c8c, 0, How::Less},     // characters fading in and out
    {0x1bac70, 0, How::Less}, {0x1be264, 0, How::Less}, {0x1bb778, 0, How::Less}, {0x1be888, 0, How::Less},   // the player's camera, one part per picture
    {0xa3ad0, 0, How::Less}, {0xa3b14, 0, How::Less},     // its distance
    {0x6ae368, 0, How::Less}, {0x6ae448, 0, How::Less}, {0x6ae578, 0, How::Less},   // the other camera: what the stick turns
    {0x6ae464, 0, How::Less}, {0x6ae478, 0, How::Less},     // and how much at most
    {0x6af244, 18, How::Ease}, {0x6af2a0, 17, How::Ease}, {0x6af2e0, 4, How::Ease},     // how fast it follows
    {0x271554, 9, How::ClothStep}, {0x271734, 0, How::Stiffness},   // hair and cloth: what is added to the speed
};
inline float cloth_keeps(float less) { return std::pow(0.5f, less); }     // the game keeps half of the speed in every picture
inline float changed(How how, float v, float less) {
    const float added = (1.0f - cloth_keeps(less)) * 2.0f;                // so that what drives it holds it at the same speed
    switch (how) {
        case How::Less: return v * less;
        case How::More: return v / less;
        case How::Ease: return 1.0f - std::pow(1.0f - v, less);
        case How::Stiffness: return v * added;
        case How::ClothStep: return v / less * added;
    }
    return v;
}
inline void on_number(::Ctx* c, uint64_t, void* user) {
    if (!g_pictures.more()) return;
    const Place& p = *static_cast<const Place*>(user);
    c->v[p.reg].f[0] = changed(p.how, c->v[p.reg].f[0], g_pictures.less());
}
inline void on_cloth(::Ctx* c, uint64_t, void*) {
    if (!g_pictures.more()) return;
    const float keep = cloth_keeps(g_pictures.less());
    for (float& f : c->v[2].f) f = keep;
}

// main+0x953bc8: the clock of what is drawn (x21): frames per second, step, step, and the rate against 60.
inline void on_clock(::Ctx* c, uint64_t, void*) {
    if (!g_pictures.more()) return;
    const uint64_t clock = c->x[21];
    const int fps = g_pictures.per_step() * 30;
    at<int32_t>(clock) = fps;
    at<float>(clock + 4) = at<float>(clock + 8) = 1.0f / static_cast<float>(fps);
    at<float>(clock + 12) = 60.0f / static_cast<float>(fps);
}
// main+0x23abc: another one: 60 / the vsync interval in w8 and s8.
inline void on_rate(::Ctx* c, uint64_t, void*) {
    if (!g_pictures.more()) return;
    const int fps = static_cast<int>(static_cast<float>(static_cast<int32_t>(c->x[8])) * g_pictures.longer());
    c->x[8] = static_cast<uint32_t>(fps);
    c->v[8].f[0] = static_cast<float>(fps);
}
// Where the game does something once per step on its picture in between (w0 = it is one): only on the first of them.
inline void on_once(::Ctx* c, uint64_t, void*) {
    if (g_pictures.more()) c->x[0] = g_pictures.phase() == 1;
}

// The game clears these after use; while more pictures follow they are put back. main+0x596644/48: the camera to move in between.
inline thread_local uint64_t t_camera = 0;
inline void on_camera_clear(::Ctx* c, uint64_t, void*) { t_camera = at<uint64_t>(c->x[19] + 0x1750); }
inline void on_camera_cleared(::Ctx* c, uint64_t, void*) {
    if (g_pictures.more() && !g_pictures.last()) at<uint64_t>(c->x[19] + 0x1750) = t_camera;
}
// main+0x6afd04/0c: how far the stick turns it per picture.
struct Turn { float yaw, pitch, side; };
inline thread_local Turn t_turn{};
inline void on_turn_clear(::Ctx* c, uint64_t, void*) { t_turn = {at<float>(c->x[19] + 0x8c), at<float>(c->x[19] + 0x98), at<float>(c->x[19] + 0x9c)}; }
inline void on_turn_cleared(::Ctx* c, uint64_t, void*) {
    if (!g_pictures.more() || g_pictures.phase() >= g_pictures.per_step() - 2) return;
    at<float>(c->x[19] + 0x8c) = t_turn.yaw;
    at<float>(c->x[19] + 0x98) = t_turn.pitch;
    at<float>(c->x[19] + 0x9c) = t_turn.side;
}

// Objects of the world, main+0x3662c0: +0xd0 where it is, +0x120 where it was a step ago.
struct Moved { float was[16], half[16]; };
inline ib::Notes<Moved> g_objects;
inline thread_local Moved t_object;
inline void copy(void* to, uint64_t from, size_t n) { std::memcpy(to, reinterpret_cast<const void*>(static_cast<uintptr_t>(from)), n); }
inline float* floats(uint64_t a) { return reinterpret_cast<float*>(static_cast<uintptr_t>(a)); }
inline void on_object(::Ctx* c, uint64_t, void*) {              // before the game's own blend
    if (g_pictures.more()) copy(t_object.was, c->x[19] + 0x120, 64);
}
inline void on_object_blended(::Ctx* c, uint64_t, void*) {      // it is in sp+0x10
    if (!g_pictures.more()) return;
    const uint64_t blend = nxrt::sp(c) + 0x10;
    copy(t_object.half, blend, 64);
    g_objects.put(c->x[19], g_pictures.step(), t_object);
    ib::mix_matrix(floats(blend), t_object.was, t_object.half, floats(c->x[19] + 0xd0), g_pictures.part());
}
inline void on_object_between(::Ctx* c, uint64_t, void*) {      // +0xd0 has been set from +0x120, as in every picture in between
    Moved m;
    if (!g_pictures.more() || g_pictures.last() || !g_objects.get(c->x[19], g_pictures.step(), m)) return;
    ib::mix_matrix(floats(c->x[19] + 0xd0), m.was, m.half, floats(c->x[19] + 0x120), g_pictures.part());
}

// Cameras, main+0xa4bb14: the numbers at *(camera+0x90) are drawn, camera+0x7e0 keeps those of the step; +0x92c = there are some, +0x92d = a cut.
inline constexpr int kViewFloats = 0x4c;
inline constexpr uint32_t kViewMore[3][2] = {{0x1f8, 0x920}, {0x204, 0x924}, {0x208, 0x928}};      // drawn, kept
struct View { float was[kViewFloats + 3], half[kViewFloats + 3]; };
inline ib::Notes<View> g_views;
inline thread_local View t_view;
inline thread_local uint64_t t_view_of = 0;
inline thread_local bool t_view_kept = false;      // the game shows what it kept
inline constexpr bool is_angle(int i) { return (i >= 0x3c && i <= 0x3e) || (i >= 0x40 && i <= 0x42); }
inline void on_view(::Ctx* c, uint64_t, void*) {
    const uint64_t camera = c->x[19];
    t_view_of = 0;
    t_view_kept = at<uint8_t>(camera + 0x92c) != 0;
    if (!g_pictures.more() || g_pictures.phase() != 0 || !t_view_kept || at<uint8_t>(camera + 0x92d)) return;
    copy(t_view.was, camera + 0x7e0, kViewFloats * 4);
    for (int i = 0; i < 3; ++i) t_view.was[kViewFloats + i] = at<float>(camera + kViewMore[i][1]);
    t_view_of = camera;
}
inline void show_view(uint64_t camera, uint64_t drawn, const View& v, float t) {
    float* out = floats(drawn);
    const float* now = floats(camera + 0x7e0);
    for (int m = 0; m < 3; ++m) ib::mix_matrix(out + 0xc + m * 16, v.was + 0xc + m * 16, v.half + 0xc + m * 16, now + 0xc + m * 16, t);
    for (int i = 0; i < kViewFloats; ++i) {
        if (i >= 0xc && i < 0x3c) continue;
        out[i] = is_angle(i) ? ib::mix_angle(v.was[i], v.half[i], now[i], t) : ib::mix(v.was[i], v.half[i], now[i], t);
    }
    for (int i = 0; i < 3; ++i)
        at<float>(drawn + kViewMore[i][0]) = ib::mix(v.was[kViewFloats + i], v.half[kViewFloats + i], at<float>(camera + kViewMore[i][1]), t);
}
inline void on_view_done(::Ctx* c, uint64_t, void*) {
    if (!g_pictures.more()) return;
    const uint64_t camera = c->x[19], drawn = at<uint64_t>(camera + 0x90);
    if (g_pictures.phase() == 0) {
        if (t_view_of != camera) { g_views.drop(camera); return; }
        copy(t_view.half, drawn, kViewFloats * 4);
        for (int i = 0; i < 3; ++i) t_view.half[kViewFloats + i] = at<float>(drawn + kViewMore[i][0]);
        g_views.put(camera, g_pictures.step(), t_view);
        show_view(camera, drawn, t_view, g_pictures.part());
        return;
    }
    // Set anew for this picture (the player's camera is): there is nothing to blend, now or later in this step.
    if (!t_view_kept) { g_views.drop(camera); return; }
    if (View v; !g_pictures.last() && g_views.get(camera, g_pictures.step(), v)) show_view(camera, drawn, v, g_pictures.part());
}

// Lights, main+0x24e9c0: five numbers, a step ago at +0x110. The game puts what it shows on its stack and in s0.
struct Light { float was[5]; };
inline ib::Notes<Light> g_lights;
inline void on_light(::Ctx* c, uint64_t, void*) {               // before the game's own blend, which then keeps the new ones at +0x110
    if (!g_pictures.more()) return;
    Light l;
    copy(l.was, c->x[19] + 0x110, sizeof l.was);
    g_lights.put(c->x[19], g_pictures.step(), l);
}
inline void on_light_shown(::Ctx* c, uint64_t, void*) {
    Light l;
    if (!g_pictures.more() || g_pictures.last() || !at<uint8_t>(c->x[19] + 0x124) || !g_lights.get(c->x[19], g_pictures.step(), l)) return;
    const float* now = floats(c->x[19] + 0x110);
    const auto shown = [&, t = g_pictures.part()](int i) { return l.was[i] + (now[i] - l.was[i]) * t; };
    const uint64_t sp = nxrt::sp(c);
    at<float>(sp + 0x40) = shown(0);
    at<float>(sp + 0x30) = shown(1);
    at<float>(sp + 0x20) = shown(2);
    at<float>(sp) = shown(3);
    c->v[0].f[0] = shown(4);
}

// Where effects come from, main+0x29bc3c: +0x70 has just gone half of the way to +0xb0, as it does in every picture.
inline void on_emitter(::Ctx* c, uint64_t, void*) {
    if (!g_pictures.more()) return;
    float* shown = floats(c->x[19] + 0x70);
    const float* goal = floats(c->x[19] + 0xb0);
    const float left = 2.0f * std::pow(0.5f, g_pictures.less());
    for (int i = 0; i < 16; ++i) shown[i] = goal[i] + (shown[i] - goal[i]) * left;
}

inline void install(uint64_t main_base) {
    g_base.store(main_base, std::memory_order_relaxed);
    const auto hook = [&](uint32_t offset, nxrt::InlineHookFn fn) { nxrt::hook_add_inline(main_base + offset, fn); };
    hook(0xa98908, on_frame);
    for (const Place& p : kPlaces) nxrt::hook_add_inline(main_base + p.offset, on_number, const_cast<Place*>(&p));
    hook(0x271840, on_cloth);
    hook(0x953bc8, on_clock);
    hook(0x23abc, on_rate);
    hook(0x3cdbc, on_once);            // a model's animation events: where the stretch to look through begins
    hook(0xa535b0, on_once);            // the menus' two sets of buffers change places
    hook(0x596644, on_camera_clear);
    hook(0x596648, on_camera_cleared);
    hook(0x6afd04, on_turn_clear);
    hook(0x6afd0c, on_turn_cleared);
    hook(0x36677c, on_object);
    hook(0x366780, on_object_blended);
    hook(0x3666cc, on_object_between);
    hook(0xa4bb44, on_view);
    hook(0xa4c898, on_view_done);
    hook(0x24f0d4, on_light);
    hook(0x24ea3c, on_light_shown);
    hook(0x29bc3c, on_emitter);
}

}  // namespace xcx::frame_rate
