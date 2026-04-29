// JSON report emitter. Each scenario binary calls
// emit_scenario_report(stdout, kind, payload) so the Python
// orchestrator can parse a uniform shape.

#pragma once
#include <cstdio>

#include "svf/leak.hpp"
#include "svf/race.hpp"

namespace svf::report {

inline void emit_race(FILE* out, const char* scenario, const race::RaceProbeResult& r) {
    std::fprintf(out,
                 "{\"kind\":\"race\",\"scenario\":\"%s\","
                 "\"trials\":%d,\"trials_with_deviation\":%d,"
                 "\"expected_total\":%lld,\"worst_actual\":%lld,"
                 "\"defect\":%s}\n",
                 scenario, r.trials_ran, r.trials_with_deviation,
                 (long long)r.expected_total, (long long)r.worst_actual,
                 r.trials_with_deviation > 0 ? "true" : "false");
}

inline void emit_leak(FILE* out, const char* scenario, const mem::LeakReport& r) {
    std::fprintf(out,
                 "{\"kind\":\"leak\",\"scenario\":\"%s\","
                 "\"still_live\":%zu,\"bytes_leaked\":%zu,"
                 "\"double_free\":%d,\"uaf_query\":%d,"
                 "\"defect\":%s}\n",
                 scenario, r.still_live.size(), r.bytes_leaked,
                 r.double_free_count, r.uaf_query_count,
                 (r.still_live.empty() && r.double_free_count == 0 && r.uaf_query_count == 0)
                     ? "false"
                     : "true");
}

}  // namespace svf::report
