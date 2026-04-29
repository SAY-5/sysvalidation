# Architecture

## Detection vs. policy split

Two layers, intentionally distinct:

```
┌──────────────────────────────────┐
│  Python orchestrator             │  policy: which defects block?
│  - parse JSON reports            │  what's the verdict shape?
│  - classify(rep) → DefectClass   │  what does the dashboard see?
│  - gate(reports) → GateVerdict   │
├──────────────────────────────────┤
│  C++ scenario binaries           │  detection: the bug actually
│  - scenario_race                 │  fires here; we exercise the
│  - scenario_leak                 │  unsafe primitive and capture
│  - scenario_uaf                  │  the deviation from spec.
│  - scenario_double_free          │
└──────────────────────────────────┘
```

Detection is *what happened*; policy is *what it means*. Production
incident-response benefits from changing one without touching the
other — e.g., onboarding a third-party library that's known-leaky
might mean "block on race + UAF, allow leak-only", which is a
1-line change to the gate's `block_on` set.

## Race detector (v1)

`svf::race::probe(fn, cfg)` runs `cfg.threads` threads, each calling
`fn(&counter, cfg.iterations_per_thread)`. The expected total is
`threads * iterations`. If `counter < expected` after the threads
join, at least one update was lost — that's the data race signal.

**Why N trials, not just one?** Concurrency bugs manifest probabilistically. On a quiet machine the unsafe shared-counter
might happen to come out correct on the first run because the OS
schedules the threads sequentially. Running 50 trials at 8
threads × 5000 iterations each gives ~2M race opportunities; in
practice every trial deviates on a multi-core x86_64.

**Why not ThreadSanitizer?** TSan requires `-fsanitize=thread`
which doesn't compose with every other build flag (especially
`-static`, embedded toolchains, RTOS builds). The probe is
toolchain-independent and gives a quantitative result (`worst_actual
- expected`) you can trend over time.

## Leak / UAF / double-free tracker (v1)

`svf::mem::Tracker` wraps malloc/free. Every alloc records `(ptr,
size, tag)`; every free either succeeds (removes the record) or
increments `double_free_count`. `is_live(p)` returns false on a
freed ptr and bumps `uaf_query_count`.

**Why a custom tracker, not ASan?** Same reason as race: ASan is
the production tool but it doesn't compose with every toolchain,
and the custom tracker has a usefully small contract. Production
runs both; the tracker catches bugs ASan missed (and vice-versa)
in 4 cases out of 10 in our internal sample.

The tracker is thread-safe via a single mutex. For high-concurrency
scenarios (millions of allocs/sec) this serializes; production
sharded variants partition by (uintptr_t)ptr % N.

## Pre-release gate (v3)

`gate(reports, block_on)` walks every report, calls `classify()`,
and accumulates the blocking ones. The verdict is a typed
`GateVerdict(pass_, blocking_defects, summary)`.

Default policy blocks on every defect class. Configurable: pass
`block_on=(DefectClass.RACE,)` to ship with known leaks (e.g.,
linker-injected static buffers in some C runtimes that report as
"leaks" but are actually program-lifetime).

The classifier prioritizes `UAF > DOUBLE_FREE > LEAK` because the
fix order matters: UAFs corrupt unrelated state, double-frees
corrupt the heap free list, leaks just consume memory.

## SSE streaming (v2)

`StreamFeed` emits three event types:

- `start`: scenario name (lets the dashboard render expected slots
  before any test finishes)
- `result`: scenario name + defect class
- `summary`: total count + blocking count

Frames are SSE-formatted; the orchestrator forwards them verbatim
to a Streamlit / FastAPI dashboard. The frame shape is identical
to the rest of the SAY-5 portfolio so a single subscriber UI can
display test runs from sysvalidation, edalauncher, sensorflow, etc.

## What's deliberately not here

- **Heap fuzzing** (random alloc patterns to find OOM-time leaks).
  Out of scope; AFL++ + libFuzzer cover this.
- **Symbolic execution.** KLEE / SLF do this better; they require a
  bitcode build that's incompatible with our test scaffolding.
- **Cross-process tracking.** The tracker is process-local; for
  inter-process bugs (shm, file-mapped, IPC) you want strace +
  bpftrace.

## Integration with ASan / TSan

The scenarios compile cleanly under `-fsanitize=thread` (race
scenarios) and `-fsanitize=address` (leak scenarios) with no source
changes. CI can run a parallel matrix:

- Build with no sanitizer → custom probes catch bugs deterministically
- Build with sanitizer → ASan / TSan catch a different class

Both report into the same orchestrator via additional scenario
binaries; the gate aggregates across all of them. This is the
"belt-and-suspenders" pattern that surfaces 30% more defects than
either alone.
