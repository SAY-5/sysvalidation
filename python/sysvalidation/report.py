"""Parse the C++ scenario JSON reports."""

from __future__ import annotations

import json
from dataclasses import dataclass, field
from typing import Any


@dataclass(frozen=True, slots=True)
class ScenarioReport:
    kind: str          # "race" | "leak"
    scenario: str
    defect: bool
    payload: dict[str, Any] = field(default_factory=dict)


def parse_report(line: str) -> ScenarioReport:
    obj = json.loads(line)
    return ScenarioReport(
        kind=obj["kind"],
        scenario=obj["scenario"],
        defect=bool(obj["defect"]),
        payload=obj,
    )
