"""Classifier + gate tests."""

from __future__ import annotations

from sysvalidation import DefectClass, classify, gate, parse_report


def _race(scenario: str, deviation: int, expected: int = 80000, worst: int = 80000):
    return parse_report(
        '{"kind":"race","scenario":"' + scenario + '","trials":10,'
        f'"trials_with_deviation":{deviation},'
        f'"expected_total":{expected},"worst_actual":{worst},'
        f'"defect":{"true" if deviation > 0 else "false"}}}'
    )


def _leak(scenario: str, *, still_live: int = 0, double_free: int = 0, uaf: int = 0):
    defect = still_live > 0 or double_free > 0 or uaf > 0
    return parse_report(
        '{"kind":"leak","scenario":"' + scenario + '","still_live":' + str(still_live)
        + f',"bytes_leaked":{still_live * 64},'
        + f'"double_free":{double_free},"uaf_query":{uaf},'
        + f'"defect":{"true" if defect else "false"}}}'
    )


def test_clean_race_classifies_as_none() -> None:
    assert classify(_race("ok", 0)) == DefectClass.NONE


def test_dirty_race_classifies_as_race() -> None:
    assert classify(_race("bug", 3)) == DefectClass.RACE


def test_uaf_classified_before_leak() -> None:
    rep = _leak("uaf-and-leak", still_live=2, uaf=1)
    assert classify(rep) == DefectClass.UAF


def test_double_free_takes_precedence_over_leak() -> None:
    rep = _leak("df-and-leak", still_live=1, double_free=1)
    assert classify(rep) == DefectClass.DOUBLE_FREE


def test_gate_passes_with_only_clean_reports() -> None:
    v = gate([_race("ok", 0), _leak("ok")])
    assert v.pass_
    assert "release-go" in v.summary


def test_gate_blocks_on_any_defect() -> None:
    v = gate([_race("ok", 0), _leak("bug", still_live=1)])
    assert not v.pass_
    assert ("bug", DefectClass.LEAK) in v.blocking_defects


def test_gate_block_on_filter_excludes_some_classes() -> None:
    # Allow leaks through; only block on race / UAF.
    v = gate([_leak("bug", still_live=1)],
             block_on=(DefectClass.RACE, DefectClass.UAF))
    assert v.pass_
