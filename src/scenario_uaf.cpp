// scenario_uaf: free a pointer then query is_live. Real UAF would
// dereference; our tracker logs the query so the orchestrator can
// flag the bug class without segfaulting.

#include <cstdio>

#include "svf/leak.hpp"
#include "svf/report.hpp"

int main() {
    svf::mem::Tracker t;
    void* p = t.track_alloc(64, "soon-to-be-freed");
    t.track_free(p);
    bool live = t.is_live(p);  /* should be false → uaf_query++ */
    (void)live;
    auto rep = t.report();
    svf::report::emit_leak(stdout, "use-after-free", rep);
    return rep.uaf_query_count > 0 ? 1 : 0;
}
