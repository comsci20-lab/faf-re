"""predict.py: predicts a PC's sim speed on a replay from another PC's run of it and the two PCs' probe curves
(issue #779, section 7.2), and compares the prediction with the PC's own run of the same replay.

usage: predict.py --runs <dir> --curves <dir> --out <dir> [--ref PC] [--lag 500]

<runs>/<pc>/<replay>.lt (with .tt and .log) are headless runs of vault replays with --tick-times, --load-trace and
SCFA_LUAGC_TIMING=1; <curves>/<pc>.json are probe.py's curves of the same PCs. For every ordered pair of PCs (or only
those with --ref as the reference) and every replay both played, the reference's run is turned into the other PC's
dispatch times: its regular part scaled by the curves' ratio at the beat's unit count, and each collection beat given
the other PC's G_m at that collection's heap. Prediction and measurement are then compared on:

- mean and p99 dispatch time,
- the advertised speed: the continuous speed 10 log10(100 / median of the last 24) after every beat, as the share of
  beats within one step and the median difference,
- the share of beats advertising below +0,
- game time per real time at +0 under the pacing rules of 4.4 (net_Lag --lag, speed following the advertised one).

Writes <out>/predict.md and <out>/predict.json.
"""
import argparse
import bisect
import glob
import json
import math
import os
import statistics as st
import sys

import simspeed as m
from probe import PcCurve
from report import local_series


def continuous_speeds(dispatch_ms):
    """10 log10(100 / median of the last 24) after every beat, the median taken as NetSpeeds::Median does."""
    window, ordered, out = [], [], []
    for value in dispatch_ms:
        window.append(value)
        bisect.insort(ordered, value)
        if len(window) > m.WINDOW:
            del ordered[bisect.bisect_left(ordered, window.pop(0))]
        med = ordered[len(ordered) // 2]
        out.append(10.0 * math.log10(100.0 / med) if med > 0 else float(m.MAX_SPEED))
    return out


def predict_series(series, ref, pc):
    """7.2 on one reference run: the PC's dispatch time for every dispatched beat of the replay."""
    units = series.units_by_index()
    ref_units = [units[i] if i < len(units) else units[-1] for i, _ in series.dispatch]
    g_ref = series.beat_collection_ms()
    heaps = series.beat_collection_heap()
    g_m = [pc.collection(h) if h else 0.0 for h in heaps]
    return m.predict_dispatch(series.dispatch_ms(), ref_units, pc.dispatch, ref.dispatch, g_ref, g_m)


def summary(dispatch_ms, lag):
    speeds = continuous_speeds(dispatch_ms)
    return {
        "beats": len(dispatch_ms),
        "mean": st.mean(dispatch_ms),
        "p99": m.quantile(dispatch_ms, 0.99),
        "speeds": speeds,
        "below0": sum(1 for s in speeds if s < 0) / len(speeds),
        "throughput": m.throughput(dispatch_ms, 0, lag_ms=lag, follow_speed=True),
    }


def compare(pred, meas):
    n = min(len(pred["speeds"]), len(meas["speeds"]))
    ds = [pred["speeds"][i] - meas["speeds"][i] for i in range(n)]
    return {
        "mean_err": pred["mean"] / meas["mean"] - 1.0,
        "p99_err": pred["p99"] / meas["p99"] - 1.0,
        "speed_within_1": sum(1 for d in ds if abs(d) <= 1.0) / max(1, n),
        "speed_diff_median": st.median(ds) if ds else 0.0,
        "below0_pred": pred["below0"], "below0_meas": meas["below0"],
        "throughput_err": pred["throughput"] / meas["throughput"] - 1.0,
        "mean_pred": pred["mean"], "mean_meas": meas["mean"], "p99_pred": pred["p99"], "p99_meas": meas["p99"],
    }


def runs_of(folder):
    out = {}
    for pc_dir in sorted(glob.glob(os.path.join(folder, "*"))):
        if not os.path.isdir(pc_dir):
            continue
        pc = os.path.basename(pc_dir)
        out[pc] = {os.path.basename(p)[:-3]: p[:-3] for p in sorted(glob.glob(os.path.join(pc_dir, "*.lt")))
                   if not os.path.basename(p).startswith("probe")}  # the probe runs make the curves, not replays
    return out


def pct(v):
    return "%+.1f %%" % (100.0 * v)


def main():
    p = argparse.ArgumentParser()
    p.add_argument("--runs", required=True)
    p.add_argument("--curves", required=True)
    p.add_argument("--out", required=True)
    p.add_argument("--ref")
    p.add_argument("--lag", type=float, default=500.0)
    args = p.parse_args()
    runs = runs_of(args.runs)
    curves = {os.path.basename(f)[:-5]: PcCurve.read(f) for f in glob.glob(os.path.join(args.curves, "*.json"))}
    pcs = [pc for pc in runs if pc in curves]
    cache = {}

    def measured(pc, rid):
        key = (pc, rid)
        if key not in cache:
            s = local_series(runs[pc][rid])
            cache[key] = (s, summary(s.dispatch_ms(), args.lag))
        return cache[key]

    rows = []
    for ref in pcs:
        if args.ref and ref != args.ref:
            continue
        for target in pcs:
            if target == ref:
                continue
            for rid in sorted(set(runs[ref]) & set(runs[target])):
                s_ref, _ = measured(ref, rid)
                if s_ref.beat_collection_ms() is None:
                    continue
                pred = summary(predict_series(s_ref, curves[ref], curves[target]), args.lag)
                _, meas = measured(target, rid)
                row = compare(pred, meas)
                row.update({"ref": ref, "pc": target, "replay": rid,
                            "max_units": max(s_ref.units_by_index() or [0])})
                rows.append(row)
    os.makedirs(args.out, exist_ok=True)
    with open(os.path.join(args.out, "predict.json"), "w") as f:
        json.dump(rows, f, indent=1)
    lines = ["# Predicted against measured, per replay and PC pair", "",
             "| reference | PC | replay | units max | mean | p99 | speed within one step | speed diff, median | "
             "below +0 pred / meas | game time per real time |",
             "|---|---|---|---|---|---|---|---|---|---|"]
    for r in rows:
        lines.append("| %s | %s | %s | %d | %s | %s | %.1f %% | %+.2f | %.1f / %.1f %% | %s |" % (
            r["ref"], r["pc"], r["replay"], r["max_units"], pct(r["mean_err"]), pct(r["p99_err"]),
            100 * r["speed_within_1"], r["speed_diff_median"], 100 * r["below0_pred"], 100 * r["below0_meas"],
            pct(r["throughput_err"])))
    lines += ["", "## Per pair", "",
              "| reference | PC | replays | mean error, median / 90th pct of abs | p99 error, median / 90th pct of abs |"
              " replays with speed within one step on 90 % of beats |", "|---|---|---|---|---|---|"]
    pairs = sorted({(r["ref"], r["pc"]) for r in rows})
    for ref, pc in pairs:
        rs = [r for r in rows if r["ref"] == ref and r["pc"] == pc]
        me = sorted(abs(r["mean_err"]) for r in rs)
        pe = sorted(abs(r["p99_err"]) for r in rs)
        ok = sum(1 for r in rs if r["speed_within_1"] >= 0.9)
        lines.append("| %s | %s | %d | %.1f / %.1f %% | %.1f / %.1f %% | %d of %d |" % (
            ref, pc, len(rs), 100 * st.median(me), 100 * m.quantile(me, 0.9), 100 * st.median(pe),
            100 * m.quantile(pe, 0.9), ok, len(rs)))
    with open(os.path.join(args.out, "predict.md"), "w") as f:
        f.write("\n".join(lines) + "\n")
    print("\n".join(lines[-(len(pairs) + 2):]))
    return 0 if rows else 1


if __name__ == "__main__":
    sys.exit(main())
