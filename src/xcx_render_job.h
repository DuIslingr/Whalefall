// SPDX-License-Identifier: GPL-3.0-or-later
// XCX: the render job and its command lists against the switch of lists, and the map objects' step before their manager exists
// ([xcx] render_job_order). After runtime/render_lists.c of jmars125/xcx-recomp (MIT, see THIRD_PARTY_NOTICES.md), which found and measured
// this in the Switch 1 build; the places are those of the Switch 2 Edition 2.0.0.
//
// The render job (main+0x27cf28) records the state commands of a frame into five command lists of the current slot; it runs on a worker
// (main+0x27d1c0). Once a frame main+0x2aef40 switches the slot: the render thread then replays the lists just recorded, and the other
// slot's table is emptied. Before the switch the game waits for the job (main+0x27d7e0), but not while the worker has never started one.
// With a worker slow to start (a busy PC) the switch then falls inside the first job: a list opened in one slot is closed in the other,
// freshly emptied one, and its replay reads from address 0.
//
// Here the switch waits while a job runs and a job waits while a switch runs. Each side announces itself and then looks for the other. After
// kWaitLimit the switch goes ahead and no switch waits any more, so a job that needs the render thread costs one pause, not a hang.
//
// A second thread in an open list. The recorders write at the slot's write pointer without a lock when a list is open and the caller is not
// the graphics thread. The job is meant to be the only one, but main+0x2ad3c0, which lets a graphics resource go, is also called by the
// game's main thread (models of other players that are dropped). Such a call waits while a list is open, and the job records it at the end of
// that list; with no list open it is done at once, as the game does.
//
// The map objects' step (main+0x296140) reads their manager (the pointer at main+0x21a6dd0) without a check. The render thread makes it in
// its graphics setup; when that is late the step reads near address 0. Without a manager there is nothing to step.
#pragma once
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstring>
#include <mutex>
#include <vector>

#include "nxrt/abi.h"
#include "nxrt/config.h"
#include "nxrt/dispatch.h"
#include "nxrt/hooks.h"
#include "nxrt/kernel.h"
#include "nxrt/log.h"

namespace xcx::render_job {
constexpr uint64_t kJob = 0x27cf28, kOpen = 0x2ae920, kClose = 0x2aea40, kSwitch = 0x2aef40, kFree = 0x2ad3c0, kFreeNow = 0x2afd20,
                   kMapStep = 0x296140, kMapManager = 0x21a6dd0;
constexpr uint64_t kThread = 0xacd230, kGraphicsKind = 0xacd718, kThreadOfKind = 0xacd260;   // the recorders' own test for the graphics thread
constexpr auto kWaitLimit = std::chrono::milliseconds(2000);
constexpr auto kSpin = std::chrono::milliseconds(1);   // a waiting switch yields this long, then sleeps 1 ms at a time

inline uint64_t g_main = 0;
inline nxrt::GuestFn g_job = nullptr, g_switch = nullptr;
inline std::atomic<int> g_running{0}, g_switching{0}, g_waits{0};
inline std::atomic<bool> g_sync{true};
inline thread_local bool t_in_job = false, t_in_switch = false;
inline std::mutex g_lock;                 // the two below; never held while game code runs
inline std::vector<uint64_t> g_frees;     // what other threads let go while a list was open
inline bool g_list_open = false;

inline uint64_t gcall(::Ctx* c, uint64_t off, uint64_t a0) {
    ::Ctx saved;
    std::memcpy(&saved, c, sizeof saved);
    c->x[0] = a0;
    nxrt::dispatch_call(c, g_main + off);
    const uint64_t r = c->x[0];
    std::memcpy(c, &saved, sizeof saved);
    return r;
}

inline int job_hook(::Ctx* c, uint64_t, void*) {
    if (t_in_job) return 0;   // the call below
    for (;;) {
        while (g_sync.load() && g_switching.load()) nxrt::kernel::yield_host();
        g_running.fetch_add(1);
        if (!g_sync.load() || !g_switching.load()) break;
        g_running.fetch_sub(1);
    }
    t_in_job = true;
    g_job(c);
    t_in_job = false;
    g_running.fetch_sub(1);
    return 1;
}

inline int switch_hook(::Ctx* c, uint64_t, void*) {
    if (t_in_switch) return 0;   // the call below
    const bool wait = g_sync.load() && !t_in_job;
    if (wait) {
        g_switching.store(1);
        if (g_running.load() > 0) {
            const auto t0 = std::chrono::steady_clock::now();
            bool late = false;
            while (g_running.load() > 0) {
                const auto t = std::chrono::steady_clock::now() - t0;
                if (t > kWaitLimit) { late = true; break; }
                if (t < kSpin) nxrt::kernel::yield_host();
                else nxrt::kernel::sleep_ns(1000000);
            }
            const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
            if (late) {
                g_sync.store(false);
                NXLOG_W("xcx", "render lists: the switch waited %.0f ms for the render job; it goes ahead, and none waits from now on", ms);
            } else if (g_waits.fetch_add(1) < 8) {
                NXLOG_I("xcx", "render lists: the switch waited %.2f ms for the render job", ms);
            }
        }
    }
    t_in_switch = true;
    g_switch(c);
    t_in_switch = false;
    if (wait) g_switching.store(0);
    return 1;
}

inline int open_hook(::Ctx*, uint64_t, void*) {
    if (t_in_job) {
        std::lock_guard lk(g_lock);
        g_list_open = true;
    }
    return 0;
}

// The job closes its list: what waited is recorded in it first.
inline int close_hook(::Ctx* c, uint64_t, void*) {
    if (!t_in_job) return 0;
    for (;;) {
        std::vector<uint64_t> todo;
        {
            std::lock_guard lk(g_lock);
            todo.swap(g_frees);
            if (todo.empty()) g_list_open = false;
        }
        if (todo.empty()) return 0;
        for (const uint64_t field : todo) gcall(c, kFree, field);
    }
}

inline int free_hook(::Ctx* c, uint64_t, void*) {
    if (t_in_job) return 0;
    const uint64_t me = gcall(c, kThread, 0), kind = gcall(c, kGraphicsKind, 0);
    if (gcall(c, kThreadOfKind, kind) == me) return 0;
    {
        std::lock_guard lk(g_lock);
        if (g_list_open) {
            g_frees.push_back(c->x[0]);
            return 1;
        }
    }
    nxrt::dispatch_call(c, g_main + kFreeNow);
    return 1;
}

inline int map_step_hook(::Ctx*, uint64_t, void*) {
    static std::atomic<int> skipped{0};
    uint64_t manager;
    std::memcpy(&manager, reinterpret_cast<const void*>(static_cast<uintptr_t>(g_main + kMapManager)), sizeof manager);
    if (manager) return 0;
    if (skipped.fetch_add(1) == 0) NXLOG_I("xcx", "map objects: the step of a frame came before their manager; skipped until it is there");
    return 1;
}

inline void install(uint64_t main_base) {
    if (!nxrt::config_get_bool("xcx", "render_job_order", true)) {
        NXLOG_I("xcx", "render job and list switch: not kept apart ([xcx] render_job_order = false)");
        return;
    }
    g_main = main_base;
    g_job = nxrt::fn_lookup(main_base + kJob);
    g_switch = nxrt::fn_lookup(main_base + kSwitch);
    if (!g_job || !g_switch) {
        NXLOG_W("xcx", "render job: the game's functions were not found; nothing is changed");
        return;
    }
    nxrt::hook_add_entry(main_base + kJob, job_hook);
    nxrt::hook_add_entry(main_base + kSwitch, switch_hook);
    nxrt::hook_add_entry(main_base + kOpen, open_hook);
    nxrt::hook_add_entry(main_base + kClose, close_hook);
    nxrt::hook_add_entry(main_base + kFree, free_hook);
    nxrt::hook_add_entry(main_base + kMapStep, map_step_hook);
}

}  // namespace xcx::render_job
