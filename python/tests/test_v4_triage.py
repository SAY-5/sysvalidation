from __future__ import annotations

from sysvalidation import parse_report
from sysvalidation.classify import DefectClass
from sysvalidation.triage import bucket


def _race(scenario: str, deviation: int = 1):
    return parse_report(
        '{"kind":"race","scenario":"' + scenario + '",'
        f'"trials":1,"trials_with_deviation":{deviation},'
        '"expected_total":1,"worst_actual":0,"defect":true}'
    )


def _leak(scenario: str, still_live: int = 1):
    return parse_report(
        '{"kind":"leak","scenario":"' + scenario + '",'
        f'"still_live":{still_live},"bytes_leaked":64,'
        '"double_free":0,"uaf_query":0,"defect":true}'
    )


def test_buckets_group_same_class_and_prefix() -> None:
    reps = [
        _race("shared-counter-1"),
        _race("shared-counter-2"),
        _race("shared-counter-3"),
        _leak("blob-alloc-a"),
    ]
    buckets = bucket(reps)
    # Bucket 0 (top): 3 race / shared occurrences.
    assert buckets[0].count == 3
    assert buckets[0].defect_class == DefectClass.RACE
    assert buckets[0].scenario_prefix == "shared"


def test_examples_capped_at_five() -> None:
    reps = [_race(f"prefix-{i}") for i in range(20)]
    buckets = bucket(reps)
    assert buckets[0].count == 20
    assert len(buckets[0].examples) == 5


def test_clean_reports_excluded() -> None:
    clean = parse_report(
        '{"kind":"race","scenario":"clean","trials":1,'
        '"trials_with_deviation":0,"expected_total":1,"worst_actual":1,'
        '"defect":false}'
    )
    assert bucket([clean]) == []


def test_sorted_desc_by_count() -> None:
    reps = [
        _race("a-1"), _race("a-2"),
        _leak("b-1"), _leak("b-2"), _leak("b-3"),
    ]
    buckets = bucket(reps)
    assert buckets[0].count == 3   # leaks
    assert buckets[1].count == 2   # races
