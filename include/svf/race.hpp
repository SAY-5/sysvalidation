// Lightweight race detector.
//
// We don't try to be ThreadSanitizer (compiler instrumentation is out
// of scope). Instead, scenarios use a SharedCounter where N threads
// increment a value M times each; the *expected* total is N*M, and
// any race surfaces as a deviation from that total.
//
// To distinguish "no race" from "lucky race", we run K iterations and
// flag the run as a race if ANY iteration deviates. Concurrency bugs
// rarely show up on the first try; running 100 iterations on a busy
// machine catches them reliably enough for a pre-release gate.

#pragma once
#include <atomic>
#include <cstdint>
#include <thread>
#include <vector>

namespace svf::race {

struct RaceProbeConfig {
    int threads = 8;
    int iterations_per_thread = 10000;
    int trials = 50;
};

struct RaceProbeResult {
    int trials_ran;
    int trials_with_deviation;
    int64_t expected_total;
    int64_t worst_actual;  // most-deviant actual seen
};

// `unsafe_increment` is a function the scenario provides that
// increments a long via the unsafe path under test. Return type +
// signature are fixed so we can swap in any candidate primitive.
using UnsafeIncrementFn = void (*)(long* counter, int iterations);

inline RaceProbeResult probe(UnsafeIncrementFn fn, const RaceProbeConfig& cfg) {
    RaceProbeResult out{};
    out.expected_total = (int64_t)cfg.threads * cfg.iterations_per_thread;
    out.worst_actual = out.expected_total;

    for (int t = 0; t < cfg.trials; ++t) {
        ++out.trials_ran;
        long counter = 0;
        std::vector<std::thread> threads;
        threads.reserve(cfg.threads);
        for (int i = 0; i < cfg.threads; ++i) {
            threads.emplace_back([&] { fn(&counter, cfg.iterations_per_thread); });
        }
        for (auto& th : threads) th.join();
        if (counter != out.expected_total) {
            ++out.trials_with_deviation;
            int64_t delta_self = (int64_t)counter - out.expected_total;
            int64_t delta_worst = out.worst_actual - out.expected_total;
            if ((delta_self < 0 ? -delta_self : delta_self)
                > (delta_worst < 0 ? -delta_worst : delta_worst)) {
                out.worst_actual = counter;
            }
        }
    }
    return out;
}

// A reference unsafe primitive (deliberate race — used to test the
// detector itself).
//
// We explicitly widen the race window with a sched_yield() between
// the load and the store so the test passes deterministically on
// every CI runner regardless of how many cores are available or
// how aggressive the compiler is. Without the yield, optimizing
// compilers sometimes collapse load+store into a single
// register-only update that doesn't actually race; that's a
// correctness improvement on real code but it makes the detector's
// self-test flaky.
inline void unsafe_increment_ref(long* counter, int iterations) {
    auto* p = reinterpret_cast<volatile long*>(counter);
    for (int i = 0; i < iterations; ++i) {
        long v = *p;
        // Compiler barrier to prevent fusing the load and store.
        std::atomic_signal_fence(std::memory_order_seq_cst);
        // Yield voluntarily so a peer thread is much more likely to
        // observe the same `v` and produce a lost update.
        std::this_thread::yield();
        *p = v + 1;
    }
}

// A safe primitive — fetch_add via std::atomic. The detector should
// observe ZERO trials with deviation.
inline void safe_increment_ref(long* counter, int iterations) {
    auto* a = reinterpret_cast<std::atomic<long>*>(counter);
    for (int i = 0; i < iterations; ++i) a->fetch_add(1, std::memory_order_relaxed);
}

}  // namespace svf::race
