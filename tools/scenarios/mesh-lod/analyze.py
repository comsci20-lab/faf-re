"""Summarises a tools/scenarios/1p-meshlod-* run.

For each "MESHLOD perf <scene>-<setting>" window of the game log: the mean frame time and, per
render pass, CPU ms, GPU ms and draws, over all rounds, then the "cpu Mesh*" regions and the "mesh.*"
counters. The profile block whose frames straddle a switch is skipped. With screenshots in the run folder,
also the pixels of each setting's shot that differ from the first setting's shot of the same scene by
more than DIFF_THRESHOLD in any channel, outside the --ignore box (by default the menu button that
pulses while the game is paused, in capture.ps1's 1066-wide shots).

Usage: python analyze.py <run dir> [--passes Shadows,Meshes,...] [--csv out.csv] [--ignore x0,y0,x1,y1]
"""
import re
import sys
from collections import defaultdict
from pathlib import Path

# How long gamemain.lua holds each "MESHLOD perf" window.
WINDOW_SECONDS = 4.0
DEFAULT_PASSES = ["Shadows", "MeshBatch", "Meshes", "Reflections"]
# Channel difference (of 255) above which a pixel counts as different.
DIFF_THRESHOLD = 8
DEFAULT_IGNORE = (826, 12, 891, 71)

HEAD = re.compile(
    r"Render profile over (\d+) frames: ([\d.]+) ms/frame wall, GPU ([\d.]+) ms/frame, ([\d.]+) draws, "
    r"([\d.]+) state changes, ([\d.]+) KB"
)
P99 = re.compile(r"frame wall p50 ([\d.]+) ms, p99 ([\d.]+) ms")
PASS = re.compile(r"pass (\S+)\s+([\d.]+) calls\s+CPU\s+([\d.]+) ms\s+GPU\s+([\d.]+) ms per frame,\s+([\d.]+) draws")
CPU = re.compile(r"cpu\s+(\S+)\s+[\d.]+ calls\s+CPU\s+([\d.]+) ms per frame")
COUNT = re.compile(r"count (\S+)\s+([\d.]+) per frame")
PERF = re.compile(r"MESHLOD perf (\S+)")


def blocks(log_path):
    """Yields (tag, block) for every profile block whose frames lie wholly inside one perf window."""
    tag = None
    skip = False
    elapsed = 0.0
    block = None
    for line in log_path.read_text(encoding="utf-8", errors="replace").splitlines():
        m = PERF.search(line)
        if m:
            # A block already printed is whole; the one whose frames are running now straddles the switch.
            if block is not None and tag is not None:
                yield tag, block
            block = None
            tag = None if m.group(1) == "end" else m.group(1)
            skip = True
            elapsed = 0.0
            continue
        m = HEAD.search(line)
        if m:
            if block is not None and tag is not None:
                yield tag, block
            block = None
            # The hook holds a window for WINDOW_SECONDS and then moves on without a line of its own, so a
            # block that ends later than that belongs to the next setting or scene.
            elapsed += float(m.group(1)) * float(m.group(2)) / 1000.0
            if skip:
                skip = False
                continue
            if elapsed > WINDOW_SECONDS:
                tag = None
                continue
            block = {
                "wall": float(m.group(2)), "gpu": float(m.group(3)), "draws": float(m.group(4)),
                "kb": float(m.group(6)), "pass": {}, "count": {}, "cpu": {},
            }
            continue
        if block is None:
            continue
        m = P99.search(line)
        if m:
            block["p50"], block["p99"] = float(m.group(1)), float(m.group(2))
            continue
        m = PASS.search(line)
        if m:
            block["pass"][m.group(1)] = (float(m.group(3)), float(m.group(4)), float(m.group(5)))
            continue
        m = CPU.search(line)
        if m:
            block["cpu"][m.group(1)] = float(m.group(2))
            continue
        m = COUNT.search(line)
        if m:
            block["count"][m.group(1)] = float(m.group(2))


def mean(values):
    return sum(values) / len(values) if values else 0.0


def main():
    args = sys.argv[1:]
    run = Path(args[0])
    passes = DEFAULT_PASSES
    if "--passes" in args:
        passes = args[args.index("--passes") + 1].split(",")
    csv_path = args[args.index("--csv") + 1] if "--csv" in args else None
    ignore = DEFAULT_IGNORE
    if "--ignore" in args:
        ignore = tuple(int(v) for v in args[args.index("--ignore") + 1].split(","))

    per_tag = defaultdict(list)
    order = []
    for tag, block in blocks(run / "game-1.log"):
        if tag not in order:
            order.append(tag)
        per_tag[tag].append(block)

    counts = sorted(
        {name for blocks_ in per_tag.values() for b in blocks_ for name in b["count"] if name.startswith(("mesh.", "terrain."))}
    )
    cpus = sorted({name for blocks_ in per_tag.values() for b in blocks_ for name in b["cpu"] if name.startswith(("Mesh", "Terrain"))})
    header = ["scene-setting", "blocks", "wall ms", "p99 ms", "GPU ms", "draws"]
    for name in passes:
        header += [f"{name} CPU", f"{name} GPU", f"{name} draws"]
    header += cpus + counts
    rows = []
    for tag in order:
        bs = per_tag[tag]
        if not bs:
            continue
        row = [tag, str(len(bs)), f"{mean([b['wall'] for b in bs]):.2f}", f"{mean([b.get('p99', 0) for b in bs]):.2f}",
               f"{mean([b['gpu'] for b in bs]):.2f}", f"{mean([b['draws'] for b in bs]):.0f}"]
        for name in passes:
            row += [f"{mean([b['pass'].get(name, (0, 0, 0))[i] for b in bs]):.2f}" for i in range(2)]
            row += [f"{mean([b['pass'].get(name, (0, 0, 0))[2] for b in bs]):.0f}"]
        row += [f"{mean([b['cpu'].get(name, 0) for b in bs]):.2f}" for name in cpus]
        row += [f"{mean([b['count'].get(name, 0) for b in bs]):.0f}" for name in counts]
        rows.append(row)

    widths = [max(len(header[i]), *(len(r[i]) for r in rows)) if rows else len(header[i]) for i in range(len(header))]
    print("  ".join(h.ljust(w) for h, w in zip(header, widths)))
    for row in rows:
        print("  ".join(c.ljust(w) if i == 0 else c.rjust(w) for i, (c, w) in enumerate(zip(row, widths))))
    if csv_path:
        with open(csv_path, "w", encoding="utf-8") as f:
            f.write(",".join(header) + "\n")
            for row in rows:
                f.write(",".join(row) + "\n")

    shots = sorted(run.glob("*.png"))
    if shots:
        try:
            from PIL import Image, ImageChops
        except ImportError:
            print("\n(screenshots not compared: Pillow is not installed)")
            return
        by_scene = defaultdict(dict)
        for shot in shots:
            scene, _, setting = shot.stem.rpartition("-")
            by_scene[scene][setting] = shot
        print(f"\nscreenshots against each scene's first setting (pixels that differ by more than {DIFF_THRESHOLD} of 255):")
        for scene, settings in by_scene.items():
            names = [t.rpartition("-")[2] for t in order if t.rpartition("-")[0] == scene]
            if not names or names[0] not in settings:
                continue
            reference = Image.open(settings[names[0]]).convert("RGB")
            for name in names[1:]:
                if name not in settings:
                    continue
                other = Image.open(settings[name]).convert("RGB")
                if other.size != reference.size:
                    print(f"  {scene}-{name}: size differs")
                    continue
                red, green, blue = ImageChops.difference(reference, other).split()
                largest = ImageChops.lighter(ImageChops.lighter(red, green), blue)
                largest.paste(0, ignore)
                changed = sum(largest.histogram()[DIFF_THRESHOLD + 1:])
                total = reference.size[0] * reference.size[1]
                print(f"  {scene}-{name}: {changed} of {total} pixels ({100.0 * changed / total:.2f} %)")

main()
