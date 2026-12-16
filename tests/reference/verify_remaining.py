"""Audit the follow-up ledger against the frozen pytest replay (standard library only)."""

import csv
from collections import Counter
from pathlib import Path

root = Path(__file__).resolve().parents[2]


def rows(name):
    with (root / "tests/upstream" / name).open(encoding="utf-8", newline="") as src:
        return list(csv.DictReader(src, delimiter="\t"))


def verify():
    expected = [
        row["node"]
        for row in rows("nodes.tsv")
        if row["outcome"] == "passed" and int(row["native_checks"]) == 0
    ]
    reviewed = rows("remaining.tsv")
    if len(set(expected)) != 444 or [r["node"] for r in reviewed] != expected:
        raise ValueError("Missing, duplicated, reordered or unexpected upstream nodes")
    totals = Counter()
    for row in reviewed:
        category = row["disposition"]
        evidence = row["evidence"].split()
        if category not in {"fixture", "native", "existing", "excluded"}:
            raise ValueError(row)
        if bool(evidence) != (category != "excluded") or not row["scope"].strip():
            raise ValueError(row)
        for path in evidence:
            if not (root / path).is_file() or not path.startswith("tests/"):
                raise ValueError(row)
        totals[category] += 1
    print("Reviewed", len(expected), "upstream cases", dict(totals))


if __name__ == "__main__":
    verify()
