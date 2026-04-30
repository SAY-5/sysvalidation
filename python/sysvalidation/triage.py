"""v4: triage queue + bug-bucket dedup.

The gate (v3) decides release-go vs release-no-go. v4 adds the
*triage* layer: when multiple scenarios reveal the same underlying
bug, we don't want N tickets — we want one bucket with N
occurrences. The bucketer keys on (kind, scenario-prefix) to group
related defects.

The output is a list of TriageBucket sorted by occurrence count
desc, so the busiest bug is on top.
"""

from __future__ import annotations

from collections.abc import Iterable
from dataclasses import dataclass

from sysvalidation.classify import DefectClass, classify
from sysvalidation.report import ScenarioReport


@dataclass(frozen=True, slots=True)
class TriageBucket:
    defect_class: DefectClass
    scenario_prefix: str  # leading token of scenario name
    count: int
    examples: tuple[str, ...]


def _prefix(scenario: str) -> str:
    """First hyphen-separated token. 'use-after-free-13' → 'use'."""
    return scenario.split("-", 1)[0] if scenario else ""


def bucket(reports: Iterable[ScenarioReport]) -> list[TriageBucket]:
    groups: dict[tuple[DefectClass, str], list[str]] = {}
    for r in reports:
        cls = classify(r)
        if cls == DefectClass.NONE:
            continue
        key = (cls, _prefix(r.scenario))
        groups.setdefault(key, []).append(r.scenario)
    out: list[TriageBucket] = []
    for (cls, prefix), names in groups.items():
        # Cap examples at 5 to keep ticket bodies readable.
        out.append(
            TriageBucket(
                defect_class=cls,
                scenario_prefix=prefix,
                count=len(names),
                examples=tuple(names[:5]),
            )
        )
    out.sort(key=lambda b: b.count, reverse=True)
    return out
