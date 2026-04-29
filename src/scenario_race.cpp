// scenario_race: exercises the unsafe shared-counter increment to
// confirm the race detector trips. Used as a positive control AND
// as a regression test for the detector itself.

#include <cstdio>
#include <cstring>

#include "svf/race.hpp"
#include "svf/report.hpp"

int main(int argc, char** argv) {
    bool safe = (argc > 1 && std::strcmp(argv[1], "--safe") == 0);
    svf::race::RaceProbeConfig cfg;
    cfg.threads = 8;
    cfg.iterations_per_thread = 5000;
    cfg.trials = 10;

    auto result = svf::race::probe(
        safe ? svf::race::safe_increment_ref : svf::race::unsafe_increment_ref, cfg);
    svf::report::emit_race(stdout, safe ? "safe-baseline" : "shared-counter", result);
    return result.trials_with_deviation > 0 ? 1 : 0;
}
