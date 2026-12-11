#pragma once

#include <pthread.h>

#include <atomic>
#include <chrono>
#include <functional>
#include <thread>

#include "log.hpp"

// Set when the app is quitting: background loops and curl transfers stop early.
inline std::atomic<bool> g_appExiting{false};
// Threads started with startThread that have not finished yet. Homebrew launched from hbmenu runs in the
// loader's process, so a thread still alive after main() returns keeps running inside memory that the
// next NRO reuses, and crashes it on the next launch.
inline std::atomic<int> g_liveThreads{0};

inline bool appExiting() { return g_appExiting.load(); }

// std::thread gets a small default stack on libnx; curl/TLS and image decoding need more.
inline bool startThread(std::function<void()> fn, size_t stackSize = 1024 * 1024) {
    auto* heapFn = new std::function<void()>(std::move(fn));
    pthread_attr_t attr;
    pthread_attr_init(&attr);
    pthread_attr_setstacksize(&attr, stackSize);
    pthread_attr_setdetachstate(&attr, PTHREAD_CREATE_DETACHED);
    pthread_t th;
    g_liveThreads++;
    int rc = pthread_create(
        &th, &attr,
        [](void* p) -> void* {
            auto* f = static_cast<std::function<void()>*>(p);
            (*f)();
            delete f;
            g_liveThreads--;
            return nullptr;
        },
        heapFn);
    pthread_attr_destroy(&attr);
    if (rc != 0) {
        g_liveThreads--;
        delete heapFn;
        logMsg("pthread_create failed: %d", rc);
        return false;
    }
    return true;
}

// Waits until every startThread thread has returned. False on timeout.
inline bool waitForThreads(int timeoutMs) {
    for (int waited = 0; g_liveThreads.load() > 0; waited += 20) {
        if (waited >= timeoutMs) return false;
        std::this_thread::sleep_for(std::chrono::milliseconds(20));
    }
    // A thread decrements the counter just before it leaves its entry function: give it time to exit.
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
    return true;
}
