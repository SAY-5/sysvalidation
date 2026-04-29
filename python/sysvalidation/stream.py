"""v2: SSE streaming feed for live test progress."""

from __future__ import annotations

import json
from collections.abc import Iterator
from dataclasses import dataclass, field

from sysvalidation.classify import classify
from sysvalidation.report import ScenarioReport


@dataclass
class StreamFeed:
    _frames: list[str] = field(default_factory=list)

    def on_scenario_start(self, scenario: str) -> None:
        self._frames.append(self._frame("start", {"scenario": scenario}))

    def on_scenario_done(self, rep: ScenarioReport) -> None:
        cls = classify(rep)
        self._frames.append(
            self._frame(
                "result",
                {
                    "scenario": rep.scenario,
                    "kind": rep.kind,
                    "defect": rep.defect,
                    "class": cls.value,
                },
            )
        )

    def on_summary(self, total: int, blocking: int) -> None:
        self._frames.append(
            self._frame("summary", {"total": total, "blocking": blocking})
        )

    def drain(self) -> list[str]:
        out, self._frames = self._frames, []
        return out

    def events(self) -> Iterator[str]:
        yield from self.drain()

    @staticmethod
    def _frame(event: str, body: dict) -> str:
        return f"event: {event}\ndata: {json.dumps(body, separators=(',', ':'))}\n\n"
