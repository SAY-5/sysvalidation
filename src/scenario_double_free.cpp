// scenario_double_free: free the same pointer twice; the second free
// is recorded as a double-free.

#include <cstdio>

#include "svf/leak.hpp"
#include "svf/report.hpp"

int main() {
    svf::mem::Tracker t;
    void* p = t.track_alloc(64, "twice-freed");
    t.track_free(p);
    t.track_free(p);
    auto rep = t.report();
    svf::report::emit_leak(stdout, "double-free", rep);
    return rep.double_free_count > 0 ? 1 : 0;
}
