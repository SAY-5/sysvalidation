// scenario_leak: deliberately leak some allocations to confirm the
// tracker reports them. Pass --clean to assert the tracker is
// silent when no leak occurs.

#include <cstdio>
#include <cstring>

#include "svf/leak.hpp"
#include "svf/report.hpp"

int main(int argc, char** argv) {
    bool clean = (argc > 1 && std::strcmp(argv[1], "--clean") == 0);
    svf::mem::Tracker t;
    void* a = t.track_alloc(64, "block-a");
    void* b = t.track_alloc(128, "block-b");
    void* c = t.track_alloc(256, "block-c");
    if (clean) {
        t.track_free(a);
        t.track_free(b);
        t.track_free(c);
    } else {
        // Free only one — the other two should be reported as leaks.
        t.track_free(b);
    }
    auto rep = t.report();
    svf::report::emit_leak(stdout, clean ? "clean-baseline" : "deliberate-leak", rep);
    return rep.still_live.empty() && rep.double_free_count == 0 ? 0 : 1;
}
