// Memory leak / use-after-free / double-free tracker.
//
// We provide a `Tracker` that wraps allocate/free and records every
// pointer's lifetime. Scenarios call `track_alloc` + `track_free`
// instead of malloc/free directly. At end-of-run, any pointer that
// was allocated but never freed is a leak; freeing a pointer that
// isn't currently live is a double-free; reading from a freed pointer
// (which we can't catch directly without instrumented loads) is
// approximated by the scenario asking the tracker `is_live(p)` —
// false means we'd be doing UAF on a real load.
//
// In production this would be ASan + leak detector. The custom
// implementation here is for systems where ASan isn't available
// (musl libc, embedded targets) and for hermetic CI.

#pragma once
#include <cstdint>
#include <cstdlib>
#include <mutex>
#include <unordered_map>
#include <vector>

namespace svf::mem {

struct AllocRecord {
    void* ptr;
    size_t size;
    const char* tag;  // user-supplied label for diagnostics
};

struct LeakReport {
    std::vector<AllocRecord> still_live;     // potential leaks
    int double_free_count{0};
    int uaf_query_count{0};                  // is_live() returned false
    size_t bytes_leaked{0};
};

class Tracker {
   public:
    void* track_alloc(size_t bytes, const char* tag = "") {
        void* p = std::malloc(bytes);
        if (!p) return nullptr;
        std::lock_guard g(mu_);
        live_[p] = AllocRecord{p, bytes, tag};
        return p;
    }

    void track_free(void* p) {
        std::lock_guard g(mu_);
        auto it = live_.find(p);
        if (it == live_.end()) {
            ++double_frees_;
            return;
        }
        live_.erase(it);
        std::free(p);
    }

    bool is_live(void* p) {
        std::lock_guard g(mu_);
        bool live = live_.contains(p);
        if (!live) ++uaf_queries_;
        return live;
    }

    LeakReport report() const {
        std::lock_guard g(mu_);
        LeakReport r;
        for (const auto& [_, rec] : live_) {
            r.still_live.push_back(rec);
            r.bytes_leaked += rec.size;
        }
        r.double_free_count = double_frees_;
        r.uaf_query_count = uaf_queries_;
        return r;
    }

   private:
    mutable std::mutex mu_;
    std::unordered_map<void*, AllocRecord> live_;
    int double_frees_{0};
    int uaf_queries_{0};
};

}  // namespace svf::mem
