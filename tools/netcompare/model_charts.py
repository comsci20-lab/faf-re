#!/usr/bin/env python3
"""Charts of the model against the lab's games, from model_check.py's output.

    model_charts.py <model_check.json> --images <folder> [--prefix lab_]

Writes <prefix>model_order.svg (an order on screen, median, linear) and <prefix>model_frozen.svg (time frozen,
logarithmic, games where either side reaches 30 ms a minute), and prints the agreement per setup.
"""

from __future__ import annotations

import argparse
import json
import statistics
import sys
from collections import defaultdict
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent.parent / "netbench"))
import svgchart  # noqa: E402

S = svgchart.SERIES
SETUPS = [
    ("retail", "FAF retail", S[2]),
    ("tuned", "Our engine + FAF's ICE adapter", S[6]),
    ("channel", "Native ICE", S[1]),
    ("server", "Client-server", S[0]),
]
FROZEN_FLOOR = 30.0


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("check", type=Path)
    ap.add_argument("--images", type=Path, required=True)
    ap.add_argument("--prefix", default="lab_")
    a = ap.parse_args()
    rows = json.loads(a.check.read_text(encoding="utf-8"))["rows"]
    order, frozen = defaultdict(list), defaultdict(list)
    for r in rows:
        m, g = r["model"], r["game"]
        if m.get("order_p50") is not None and g.get("order_p50") is not None:
            order[r["setup"]].append((m["order_p50"], g["order_p50"]))
        ms, gs = m.get("stall_per_min"), g.get("stall_per_min")
        if ms is not None and gs is not None and max(ms, gs) >= FROZEN_FLOOR:
            frozen[r["setup"]].append((ms, gs))
    a.images.mkdir(parents=True, exist_ok=True)
    for pts, name, title, unit, kw in (
        (order, "model_order.svg", "an order on screen after it was given, median", "ms", {"band": 1.25, "log_floor": 100.0}),
        (frozen, "model_frozen.svg", "time frozen", "ms a minute", {"band": 2.0, "log_floor": 10.0}),
    ):
        keys = [k for k, _, _ in SETUPS if pts[k]]
        series = [(n, pts[k]) for k, n, _ in SETUPS if pts[k]]
        colors = [c for k, _, c in SETUPS if pts[k]]
        sub = ("every lab game with shown beats; dashed: 25 % either way" if kw["band"] < 2 else
               f"lab games where either side reaches {FROZEN_FLOOR:g} ms a minute; dashed: 2 times either way")
        svgchart.scatter_chart(a.images / (a.prefix + name), f"Model against the lab: {title} ({unit})", series,
                               xlabel=f"model ({unit})", ylabel=f"lab ({unit})", colors=colors, subtitle=sub, **kw)
        print(f"{a.prefix + name}:")
        for k in keys:
            r = [(p + 1.0) / (q + 1.0) for p, q in pts[k]]
            w = sum(1 for x in r if 0.5 <= x <= 2.0)
            print(f"  {dict((s, n) for s, n, _ in SETUPS)[k]:32s} games {len(r):3d} median model/lab {statistics.median(r):5.2f} "
                  f"within 2x {w}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
