"""Speed report of a parity run played with shard.py --perf (one replay at a time per job, timed).

usage: perf_report.py --results DIR --out DIR [--title T] [--base DIR [--base-label L]] [--label L]

Reads every results.jsonl under DIR and writes OUT/perf.md (also appended to the GitHub job summary), perf.json,
perf.csv and perf.html (charts: speed, median and p99 beat, Lua collection time, each per replay; one table of
all). With --base (another run's results, e.g. the parent commit's), the replays both played are compared.

Per replay (shard.py perf_summary): wall seconds, sim seconds (sum of beat times), game seconds (beats / 10), beat
mean / p50 / p90 / p95 / p99 / p99.9 / max in ms, beats outside the 70-beat Lua collection (other_p50/p99), the
logged collection times (count, total, mean, p99), CPU user/system seconds, peak resident memory, page faults.
Runners differ in speed from job to job, so absolute times vary between runs; compare within one run, or across
runs over many replays.
"""
import argparse
import collections
import csv
import glob
import html
import json
import os
import statistics

FIELDS = ("id", "players", "map", "m28", "verdict", "wall_s", "game_s", "sim_s", "speed", "beats", "mean_ms", "p50_ms",
          "p95_ms", "p99_ms", "p999_ms", "max_ms", "other_p50_ms", "other_p99_ms", "collections", "gc_s", "gc_mean_ms",
          "gc_p99_ms", "gc_share", "user_s", "sys_s", "peak_rss_mb", "minflt", "majflt", "cpu")


def load(results_dir):
    rows = {}
    for path in glob.glob(os.path.join(results_dir, "**", "results.jsonl"), recursive=True):
        with open(path, encoding="utf-8") as f:
            for line in f:
                if not line.strip():
                    continue
                r = json.loads(line)
                p = r.get("perf")
                # Only replays played to the end with every checksum matching: a desync, crash or timeout
                # stops early, and its partial beats would move the medians.
                if not p or not p.get("beats") or r.get("verdict") != "pass":
                    continue
                row = {k: r.get(k) for k in ("id", "players", "map", "m28", "verdict", "wall_s", "game_s")}
                row.update({k: v for k, v in p.items() if not isinstance(v, list)})
                row["quarter_mean_ms"] = p.get("quarter_mean_ms")
                row["game_s"] = p["beats"] / 10.0
                row["speed"] = round(row["game_s"] / p["sim_s"], 2) if p.get("sim_s") else None
                row["gc_share"] = round(p["gc_s"] / p["sim_s"], 4) if p.get("gc_s") and p.get("sim_s") else None
                rows[r["id"]] = row
    return [rows[k] for k in sorted(rows)]


def med(rows, key):
    vals = [r[key] for r in rows if r.get(key) is not None]
    return statistics.median(vals) if vals else None


def fmt(v, digits=2):
    return "-" if v is None else ("%.*f" % (digits, v) if isinstance(v, float) else str(v))


def dot_chart(title, unit, rows, key, base=None, log=False):
    """One dot per replay (sorted by the run's value); with base, the base run's value as a ring."""
    pts = [(r, r.get(key), (base or {}).get(r["id"], {}).get(key)) for r in rows if r.get(key) is not None]
    if not pts:
        return ""
    pts.sort(key=lambda p: p[1])
    w, h, left, right, top, bottom = 760, 230, 56, 12, 28, 26
    vals = [p[1] for p in pts] + [p[2] for p in pts if p[2] is not None]
    lo, hi = min(vals), max(vals)
    if lo == hi:
        hi = lo + 1
    import math
    tr = (lambda v: math.log10(max(v, 1e-6))) if log else (lambda v: v)
    tlo, thi = tr(lo) - 0.04 * (tr(hi) - tr(lo)), tr(hi) + 0.04 * (tr(hi) - tr(lo))
    y = lambda v: top + (h - top - bottom) * (1 - (tr(v) - tlo) / (thi - tlo))
    x = lambda i: left + (w - left - right) * (i + 0.5) / len(pts)
    out = ['<figure><figcaption>%s</figcaption><svg viewBox="0 0 %d %d" role="img" aria-label="%s">' % (
        html.escape(title), w, h, html.escape(title))]
    for t in (lo, (lo * hi) ** 0.5 if log else (lo + hi) / 2, hi):
        out.append('<line class="grid" x1="%d" x2="%d" y1="%.1f" y2="%.1f"/><text class="axis" x="%d" y="%.1f" '
                   'text-anchor="end">%s</text>' % (left, w - right, y(t), y(t), left - 6, y(t) + 4, fmt(t, 1 if t >= 10 else 2)))
    out.append('<text class="axis" x="%d" y="%d">%s, one mark per replay, sorted</text>' % (left, h - 6, html.escape(unit)))
    for i, (r, v, b) in enumerate(pts):
        tip = "%s: %s %s (%s players, %s)%s" % (r["id"], fmt(v), unit, r.get("players"), r.get("map"),
                                                 "" if b is None else ", base %s (%+.1f %%)" % (fmt(b), 100 * (v / b - 1)))
        if b is not None:
            out.append('<circle class="base" cx="%.1f" cy="%.1f" r="5"><title>%s</title></circle>' % (x(i), y(b), html.escape(tip)))
        out.append('<circle class="run" cx="%.1f" cy="%.1f" r="4.5"><title>%s</title></circle>' % (x(i), y(v), html.escape(tip)))
        out.append('<rect class="hit" x="%.1f" y="%d" width="%.1f" height="%d"><title>%s</title></rect>' % (
            x(i) - (w - left - right) / len(pts) / 2, top, (w - left - right) / len(pts), h - top - bottom, html.escape(tip)))
    out.append("</svg></figure>")
    return "\n".join(out)


STYLE = """
.viz-root{color-scheme:light;--surface-1:#fff;--text-primary:#191919;--text-secondary:#666;--grid:#e6e6e6;
 --series-1:#257de0;--series-2:#f47230;font:14px/1.45 system-ui,sans-serif;color:var(--text-primary);
 background:var(--surface-1);max-width:820px;margin:24px auto;padding:0 16px}
@media (prefers-color-scheme:dark){:root:where(:not([data-theme="light"])) .viz-root{color-scheme:dark;
 --surface-1:#191919;--text-primary:#efefef;--text-secondary:#9c9c9c;--grid:#333;--series-1:#338ced;--series-2:#e76624}}
body{margin:0;background:var(--surface-1)}
figure{margin:20px 0}figcaption{font-weight:600;margin-bottom:4px}
svg{width:100%;height:auto}.grid{stroke:var(--grid);stroke-width:1}.axis{fill:var(--text-secondary);font-size:11px}
.run{fill:var(--series-1);stroke:var(--surface-1);stroke-width:2}.base{fill:none;stroke:var(--series-2);stroke-width:2}
.hit{fill:transparent}.hit:hover{fill:var(--grid);opacity:.35}
.key span{display:inline-block;width:10px;height:10px;border-radius:50%;margin:0 4px 0 12px;vertical-align:-1px}
table{border-collapse:collapse;font-size:12px;width:100%}td,th{padding:3px 6px;border-bottom:1px solid var(--grid);
 text-align:right}th{color:var(--text-secondary);font-weight:600}td:first-child,th:first-child{text-align:left}
.tiles{display:flex;gap:24px;flex-wrap:wrap;margin:12px 0}.tile b{display:block;font-size:22px}.tile{color:var(--text-secondary)}
"""


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--results", required=True)
    ap.add_argument("--out", required=True)
    ap.add_argument("--title", default="Replay speed")
    ap.add_argument("--label", default="this run")
    ap.add_argument("--base")
    ap.add_argument("--base-label", default="base")
    a = ap.parse_args()
    rows = load(a.results)
    base = {r["id"]: r for r in load(a.base)} if a.base else None
    os.makedirs(a.out, exist_ok=True)
    with open(os.path.join(a.out, "perf.json"), "w", encoding="utf-8") as f:
        json.dump(rows, f, indent=1)
    with open(os.path.join(a.out, "perf.csv"), "w", encoding="utf-8", newline="") as f:
        w = csv.DictWriter(f, fieldnames=FIELDS, extrasaction="ignore")
        w.writeheader()
        w.writerows(rows)
    tiles = [("replays timed", len(rows), 0), ("median speed (game s per sim s)", med(rows, "speed"), 2),
             ("median beat, median of replays (ms)", med(rows, "p50_ms"), 2),
             ("p99 beat, median of replays (ms)", med(rows, "p99_ms"), 1),
             ("Lua collection share of sim time, median", None if med(rows, "gc_share") is None else 100 * med(rows, "gc_share"), 1)]
    lines = ["## %s" % a.title, "", "| Measure | %s |%s" % (a.label, " %s | change |" % a.base_label if base else ""),
             "|---|---|%s" % ("---|---|" if base else "")]
    for key, name in (("speed", "speed (game s / sim s)"), ("p50_ms", "median beat (ms)"), ("p99_ms", "p99 beat (ms)"),
                      ("p999_ms", "p99.9 beat (ms)"), ("other_p99_ms", "p99 beat outside collections (ms)"),
                      ("gc_mean_ms", "Lua collection (ms)"), ("peak_rss_mb", "peak memory (MB)")):
        mine = med(rows, key)
        if base:  # both columns and the change over the replays both runs timed
            both = [r for r in rows if r["id"] in base and r.get(key) is not None and base[r["id"]].get(key)]
            ratios = [r[key] / base[r["id"]][key] for r in both]
            chg = "%+.1f %% (%d replays, median of ratios)" % (100 * (statistics.median(ratios) - 1), len(ratios)) if ratios else "-"
            lines.append("| %s (median of replays) | %s | %s | %s |" % (name, fmt(med(both, key)),
                                                                        fmt(med([base[r["id"]] for r in both], key)), chg))
        else:
            lines.append("| %s (median of replays) | %s |" % (name, fmt(mine)))
    lines += ["", "%d replays timed; per replay in perf.csv / perf.html (artifact)." % len(rows), ""]
    cpus = collections.Counter(r.get("cpu") for r in rows if r.get("cpu"))
    if cpus:  # runners differ: times from different CPUs are not directly comparable
        lines += ["Runner CPUs: " + ", ".join("%s (%d)" % (c, n) for c, n in cpus.most_common()), ""]
    with open(os.path.join(a.out, "perf.md"), "w", encoding="utf-8") as f:
        f.write("\n".join(lines))
    if os.environ.get("GITHUB_STEP_SUMMARY"):
        with open(os.environ["GITHUB_STEP_SUMMARY"], "a", encoding="utf-8") as f:
            f.write("\n".join(lines) + "\n")
    key = '<p class="key"><span style="background:var(--series-1)"></span>%s' % html.escape(a.label)
    if base:
        key += '<span style="border:2px solid var(--series-2);width:7px;height:7px"></span>%s' % html.escape(a.base_label)
    key += "</p>"
    body = ['<div class="viz-root"><h1>%s</h1>' % html.escape(a.title), '<div class="tiles">']
    body += ['<div class="tile"><b>%s</b>%s</div>' % (fmt(v, d) if isinstance(v, float) else v, html.escape(n)) for n, v, d in tiles]
    body += ["</div>", key,
             dot_chart("Speed: game seconds per second of sim time", "game s / sim s", rows, "speed", base),
             dot_chart("Median beat time", "ms", rows, "p50_ms", base, log=True),
             dot_chart("p99 beat time", "ms", rows, "p99_ms", base, log=True),
             dot_chart("Lua collection, mean per collection", "ms", rows, "gc_mean_ms", base, log=True),
             dot_chart("Peak resident memory", "MB", rows, "peak_rss_mb", base),
             "<h2>All replays</h2><table><tr>%s</tr>" % "".join("<th>%s</th>" % f for f in FIELDS)]
    for r in rows:
        body.append("<tr>%s</tr>" % "".join("<td>%s</td>" % html.escape(fmt(r.get(f))) for f in FIELDS))
    body.append("</table></div>")
    with open(os.path.join(a.out, "perf.html"), "w", encoding="utf-8") as f:
        f.write('<!DOCTYPE html><html><head><meta charset="utf-8"><title>%s</title><style>%s</style></head><body>%s</body></html>'
                % (html.escape(a.title), STYLE, "\n".join(body)))
    print("\n".join(lines))


if __name__ == "__main__":
    main()
