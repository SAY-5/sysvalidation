"""CLI: run all configured scenarios, classify, gate."""

from __future__ import annotations

import argparse
import subprocess
import sys
from pathlib import Path

from sysvalidation import StreamFeed, gate, parse_report

# Map scenario name → (binary, args). Defaults match the build dir.
SCENARIOS = {
    "shared-counter-race": ("scenario_race", []),
    "safe-baseline": ("scenario_race", ["--safe"]),
    "deliberate-leak": ("scenario_leak", []),
    "clean-baseline": ("scenario_leak", ["--clean"]),
    "use-after-free": ("scenario_uaf", []),
    "double-free": ("scenario_double_free", []),
}


def main() -> int:
    p = argparse.ArgumentParser(prog="svf")
    p.add_argument("--build-dir", type=Path, default=Path("build"))
    p.add_argument("--stream", action="store_true",
                   help="emit SSE frames on stdout instead of a summary table")
    args = p.parse_args()

    feed = StreamFeed()
    reports = []
    for name, (binary, extra) in SCENARIOS.items():
        feed.on_scenario_start(name)
        bin_path = args.build_dir / binary
        if not bin_path.exists():
            print(f"missing scenario binary: {bin_path}", file=sys.stderr)
            return 2
        result = subprocess.run(
            [str(bin_path), *extra],
            capture_output=True,
            text=True,
            check=False,
        )
        for line in result.stdout.strip().splitlines():
            line = line.strip()
            if not line:
                continue
            rep = parse_report(line)
            reports.append(rep)
            feed.on_scenario_done(rep)

    verdict = gate(reports)
    feed.on_summary(len(reports), len(verdict.blocking_defects))

    if args.stream:
        for f in feed.drain():
            sys.stdout.write(f)
        return 0 if verdict.pass_ else 1

    print(f"{'scenario':28s} {'kind':6s} {'defect':7s} {'class':12s}")
    for r in reports:
        from sysvalidation.classify import classify

        print(
            f"{r.scenario:28s} {r.kind:6s} {str(r.defect).lower():7s} "
            f"{classify(r).value:12s}"
        )
    print()
    print(verdict.summary)
    return 0 if verdict.pass_ else 1


if __name__ == "__main__":
    raise SystemExit(main())
