"""v3: defect classifier + pre-release gate verdict.

The classifier maps a ScenarioReport to a DefectClass:
- RACE: trials_with_deviation > 0 in a race scenario
- LEAK: still_live > 0 in a leak scenario
- DOUBLE_FREE: double_free_count > 0
- UAF: uaf_query_count > 0
- NONE: no defect

The gate function aggregates a list of reports into a release-go /
release-no-go verdict. Default policy: any DefectClass != NONE
blocks the release. Configurable via `block_on` parameter.
"""

from __future__ import annotations

from dataclasses import dataclass
from enum import StrEnum

from sysvalidation.report import ScenarioReport


class DefectClass(StrEnum):
    NONE = "none"
    RACE = "race"
    LEAK = "leak"
    DOUBLE_FREE = "double_free"
    UAF = "uaf"


def classify(rep: ScenarioReport) -> DefectClass:
    p = rep.payload
    if rep.kind == "race":
        return DefectClass.RACE if p.get("trials_with_deviation", 0) > 0 else DefectClass.NONE
    if rep.kind == "leak":
        # Order matters: prefer the most-actionable class.
        if p.get("uaf_query", 0) > 0:
            return DefectClass.UAF
        if p.get("double_free", 0) > 0:
            return DefectClass.DOUBLE_FREE
        if p.get("still_live", 0) > 0:
            return DefectClass.LEAK
        return DefectClass.NONE
    return DefectClass.NONE


@dataclass(frozen=True, slots=True)
class GateVerdict:
    pass_: bool
    blocking_defects: tuple[tuple[str, DefectClass], ...]
    summary: str


def gate(
    reports: list[ScenarioReport],
    block_on: tuple[DefectClass, ...] = (
        DefectClass.RACE,
        DefectClass.LEAK,
        DefectClass.DOUBLE_FREE,
        DefectClass.UAF,
    ),
) -> GateVerdict:
    blocking: list[tuple[str, DefectClass]] = []
    for r in reports:
        cls = classify(r)
        if cls in block_on:
            blocking.append((r.scenario, cls))
    if not blocking:
        return GateVerdict(
            pass_=True,
            blocking_defects=(),
            summary=f"all {len(reports)} scenario(s) clean — release-go",
        )
    classes = sorted({c.value for _, c in blocking})
    return GateVerdict(
        pass_=False,
        blocking_defects=tuple(blocking),
        summary=f"{len(blocking)} blocking defect(s) ({', '.join(classes)}) — release-no-go",
    )
