"""SSE feed tests."""

from __future__ import annotations

import json

from sysvalidation import StreamFeed, parse_report


def test_start_and_result_emit_separate_frames() -> None:
    feed = StreamFeed()
    feed.on_scenario_start("scenario-x")
    feed.on_scenario_done(parse_report(
        '{"kind":"race","scenario":"scenario-x","trials":1,'
        '"trials_with_deviation":1,"expected_total":100,'
        '"worst_actual":50,"defect":true}'
    ))
    frames = feed.drain()
    assert len(frames) == 2
    assert frames[0].startswith("event: start\n")
    assert frames[1].startswith("event: result\n")


def test_result_frame_carries_defect_class() -> None:
    feed = StreamFeed()
    feed.on_scenario_done(parse_report(
        '{"kind":"leak","scenario":"x","still_live":2,'
        '"bytes_leaked":128,"double_free":0,"uaf_query":0,'
        '"defect":true}'
    ))
    frame = feed.drain()[0]
    body = json.loads(frame.split("data: ", 1)[1].strip())
    assert body["class"] == "leak"


def test_drain_clears_buffer() -> None:
    feed = StreamFeed()
    feed.on_scenario_start("x")
    feed.drain()
    assert feed.drain() == []
