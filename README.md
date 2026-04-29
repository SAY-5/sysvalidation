# sysvalidation

Automated Linux system validation framework. C++ scenario binaries
exercise specific defect classes (data races, leaks, use-after-free,
double-free); a Python orchestrator runs them, classifies the
results, and emits a release-go / release-no-go gate verdict.

```
   .─── scenario_race ─── unsafe-shared-counter probe ────┐
   │                                                       │
   ├── scenario_leak ─── deliberate leak / clean baseline ─┤
plan ─┤                                                       ├── orchestrator ── classify ── gate
   ├── scenario_uaf  ─── is_live() after free ─────────────┤        │                          │
   │                                                       │        ▼                          ▼
   └── scenario_double_free ─── second free of one ptr ────┘   SSE feed              {release-go|no-go}
```

## Versions

| Version | Capability | Status |
|---|---|---|
| v1 | C++ scenarios (race, leak, UAF, double-free) + JSON report shape + Python orchestrator that runs each + parses the result | shipped |
| v2 | StreamFeed emits `event: start` / `event: result` / `event: summary` SSE frames so a dashboard renders test progress live | shipped |
| v3 | Defect classifier (RACE / LEAK / DOUBLE_FREE / UAF / NONE) with prioritized ordering + `gate()` aggregator that decides release-go / release-no-go with a configurable block list | shipped |

## Headline value

A Python `gate()` call replaces 20+ minutes of manual triage:

```
$ svf
scenario                     kind   defect  class
shared-counter-race          race   true    race
safe-baseline                race   false   none
deliberate-leak              leak   true    leak
clean-baseline               leak   false   none
use-after-free               leak   true    uaf
double-free                  leak   true    double_free

3 blocking defect(s) (double_free, leak, race) — release-no-go
```

## Quickstart

```bash
cmake -B build -S . -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
ctest --test-dir build --output-on-failure   # 11 C++ tests, 3 binaries

cd python
pip install -e ".[dev]"
pytest                                        # 10 Python tests

svf --build-dir ../build                      # full validation suite
```

## Why the C++ side classifies; why the Python side gates

Defect detection (the *what happened*) is a low-level concern — we
need C++ to actually exercise the unsafe shared-counter, do the
unaligned read, etc. Detection happens close to the metal.

Classification + gate policy (the *what does it mean*) is a higher-
level concern that changes per team / per release / per compliance
regime. Putting it in Python lets the orchestrator carry policy
without touching the scenario binaries — `gate(reports,
block_on=(DefectClass.RACE, DefectClass.UAF))` lets you ship with
known leaks if the project is OK with them, while still failing on
fresh races.

See `ARCHITECTURE.md` for the detector internals and the
ASan / TSan integration seams.
