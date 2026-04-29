#include "check.hpp"
#include "svf/leak.hpp"

using namespace svf::mem;

TEST_CASE(clean_run_reports_no_leaks) {
    Tracker t;
    void* p = t.track_alloc(64);
    t.track_free(p);
    auto r = t.report();
    REQUIRE(r.still_live.empty());
    REQUIRE_EQ(r.bytes_leaked, (size_t)0);
}

TEST_CASE(unfreed_alloc_reports_as_leak) {
    Tracker t;
    (void)t.track_alloc(128);
    auto r = t.report();
    REQUIRE_EQ(r.still_live.size(), (size_t)1);
    REQUIRE_EQ(r.bytes_leaked, (size_t)128);
}

TEST_CASE(double_free_increments_counter) {
    Tracker t;
    void* p = t.track_alloc(32);
    t.track_free(p);
    t.track_free(p);
    auto r = t.report();
    REQUIRE_EQ(r.double_free_count, 1);
}

TEST_CASE(uaf_query_after_free_increments_counter) {
    Tracker t;
    void* p = t.track_alloc(32);
    t.track_free(p);
    REQUIRE(!t.is_live(p));
    auto r = t.report();
    REQUIRE_EQ(r.uaf_query_count, 1);
}

TEST_CASE(live_query_does_not_count_as_uaf) {
    Tracker t;
    void* p = t.track_alloc(32);
    REQUIRE(t.is_live(p));
    auto r = t.report();
    REQUIRE_EQ(r.uaf_query_count, 0);
    t.track_free(p);
}

int main() { return check::run(); }
