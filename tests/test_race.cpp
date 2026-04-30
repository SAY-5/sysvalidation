#include "check.hpp"
#include "svf/race.hpp"

using namespace svf::race;

TEST_CASE(unsafe_increment_is_caught_eventually) {
    // The unsafe primitive yields between load and store, so this
    // test is deterministic across CI runners. Keep iterations
    // modest so wall-time stays sub-second even with yields.
    RaceProbeConfig cfg;
    cfg.threads = 4;
    cfg.iterations_per_thread = 200;
    cfg.trials = 10;
    auto r = probe(unsafe_increment_ref, cfg);
    REQUIRE(r.trials_with_deviation > 0);
    /* The worst actual is < expected because lost updates are
     * always undercounts. */
    REQUIRE(r.worst_actual < r.expected_total);
}

TEST_CASE(safe_increment_is_silent) {
    RaceProbeConfig cfg;
    cfg.threads = 8;
    cfg.iterations_per_thread = 5000;
    cfg.trials = 10;
    auto r = probe(safe_increment_ref, cfg);
    REQUIRE_EQ(r.trials_with_deviation, 0);
    REQUIRE_EQ(r.worst_actual, r.expected_total);
}

TEST_CASE(zero_trials_returns_no_deviations) {
    RaceProbeConfig cfg;
    cfg.trials = 0;
    auto r = probe(unsafe_increment_ref, cfg);
    REQUIRE_EQ(r.trials_with_deviation, 0);
    REQUIRE_EQ(r.trials_ran, 0);
}

int main() { return check::run(); }
