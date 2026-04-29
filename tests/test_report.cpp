// Verify the JSON report shape — Python orchestrator parsers depend
// on this format remaining stable.

#include <cstring>

#include "check.hpp"
#include "svf/leak.hpp"
#include "svf/race.hpp"
#include "svf/report.hpp"

TEST_CASE(race_report_marks_defect_true_on_deviation) {
    svf::race::RaceProbeResult r;
    r.trials_ran = 10;
    r.trials_with_deviation = 3;
    r.expected_total = 80000;
    r.worst_actual = 79900;
    char buf[1024];
    FILE* f = fmemopen(buf, sizeof(buf), "w");
    svf::report::emit_race(f, "scenario-x", r);
    fclose(f);
    REQUIRE(std::strstr(buf, "\"defect\":true") != nullptr);
    REQUIRE(std::strstr(buf, "\"trials_with_deviation\":3") != nullptr);
}

TEST_CASE(leak_report_marks_defect_false_when_clean) {
    svf::mem::LeakReport r;
    char buf[1024];
    FILE* f = fmemopen(buf, sizeof(buf), "w");
    svf::report::emit_leak(f, "scenario-clean", r);
    fclose(f);
    REQUIRE(std::strstr(buf, "\"defect\":false") != nullptr);
}

TEST_CASE(leak_report_marks_defect_true_with_double_free) {
    svf::mem::LeakReport r;
    r.double_free_count = 2;
    char buf[1024];
    FILE* f = fmemopen(buf, sizeof(buf), "w");
    svf::report::emit_leak(f, "scenario-df", r);
    fclose(f);
    REQUIRE(std::strstr(buf, "\"defect\":true") != nullptr);
    REQUIRE(std::strstr(buf, "\"double_free\":2") != nullptr);
}

int main() { return check::run(); }
