#!/usr/bin/env python3
"""The engine's switches as data and as short pages by area, made from the tables of docs/reference/SWITCHES.md.

    switches.py render [--check]    docs/reference/data/switches.json and docs/reference/switches*.md
    switches.py check               the console variables the source declares against the ones the tables name

docs/reference/SWITCHES.md stays the place where a switch is written down (the build reads its rows too). Its main table
is one list of several hundred rows, some of them a page long; these pages group the same rows by area with one sentence
each, and the data file holds every row whole for programs and agents.
"""

from __future__ import annotations

import argparse
import json
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.normpath(os.path.join(HERE, "..", ".."))
SOURCE = os.path.join(ROOT, "docs", "reference", "SWITCHES.md")
REFERENCE = os.path.join(ROOT, "docs", "reference")
DATA = os.path.join(REFERENCE, "data", "switches.json")
INDEX = "switches-by-area.md"
MADE = "<!-- Made by tools/docs/switches.py from docs/reference/SWITCHES.md: run its `render`, don't edit. -->"

NAME_RE = re.compile(r"`([^`]+)`")
DECLARED_RE = re.compile(r'\bTConVar<[^;{}()]*?>\s*\w+\s*[({]\s*"([A-Za-z0-9]+_\w+)"')
VARIABLE_RE = re.compile(r"^[A-Za-z][A-Za-z0-9]*_[A-Za-z0-9_]+$")
LINK_RE = re.compile(r"\[([^\]]+)\]\((?!https?:|#|/)([^)\s]+)\)")
WORD_RE = re.compile(r"[A-Z][a-z]+|[A-Z]+(?![a-z])|[a-z]+")

# A console variable's area, by the prefix of its name.
AREAS = {
    "ren": "Graphics",
    "d3d": "Graphics",
    "efx": "Graphics",
    "cam": "Graphics",
    "sim": "Simulation",
    "path": "Simulation",
    "rule": "Simulation",
    "range": "Simulation",
    "task": "Simulation",
    "net": "Network",
    "srv": "Server",
    "ui": "Interface",
    "user": "Interface",
    "lua": "Lua",
    "wld": "Frame clock and world",
    "res": "Loading and memory",
    "mem": "Loading and memory",
    "map": "Loading and memory",
    "sc": "Loading and memory",
    "snd": "Sound",
    "replay": "Replays and saves",
    "save": "Replays and saves",
    "telemetry": "Diagnostics",
    "dbg": "Diagnostics",
    "log": "Diagnostics",
    "sys": "Diagnostics",
}
OTHER = "Start-up flags and other switches"
# Where a row that is no console variable goes, by the heading its table stands under.
SECTIONS = {
    "headless": "Headless program",
    "server": "Server program",
    "Server mode": "Server",
    "Network transport": "Network",
    "Options in a network game": "Network",
    "Protection against other players": "Network",
    "FAF Lua fixes (scfa-lua.nx2)": "Lua",
    "Flow-field pathing (experimental)": "Simulation",
    "Desync recorder": "Diagnostics",
    "Desync telemetry": "Diagnostics",
}
ORDER = [
    "Graphics",
    "Simulation",
    "Network",
    "Server",
    "Interface",
    "Lua",
    "Frame clock and world",
    "Loading and memory",
    "Sound",
    "Replays and saves",
    "Diagnostics",
    OTHER,
    "Headless program",
    "Server program",
]
# A graphics switch's group, by the first word of its name after `ren_`.
GRAPHICS = (
    ("Water", "Water Waterfall Waterfalls River Shore Shoreline"),
    ("Shadows", "Shadow Soft Ray"),
    ("Light, HDR and colour", "Hdr Dyn Dynamic Sun Ambient Bloom Grade Env"),
    ("Ambient occlusion", "Ao AO"),
    ("Sky, fog and weather", "Sky Clouds Cloud Atmosphere Weather Backdrop"),
    ("Terrain and props", "Terrain Grass Splat Stratum Ground Normal Wreck Decal"),
    ("Particles and effects", "Particle Particles Shield Hit Effect Low"),
    ("Sharpness and frame rate", "Taa Fxaa Sharpen Render Fps Max"),
    ("Interface drawing", "Ui Msdf Glyph Text Cursor Minimap Movie Background"),
)
RENDERER = "Renderer and graphics card"


def cells(line):
    """The cells of a Markdown table row; a `|` inside a code span or after a backslash stays in its cell."""
    found, current, code, at = [], [], False, 0
    line = line.strip()
    while at < len(line):
        char = line[at]
        if char == "\\" and at + 1 < len(line) and line[at + 1] == "|":
            current.append("\\|")
            at += 2
            continue
        if char == "`":
            code = not code
        if char == "|" and not code:
            found.append("".join(current).strip())
            current = []
        else:
            current.append(char)
        at += 1
    found.append("".join(current).strip())
    return found[1:-1] if len(found) >= 2 else found


def kind_of(name):
    """What a table's first cell names, or None when it is no switch (a folder, a file, a value)."""
    word = name.split()[0]
    if word.startswith("-D"):
        return "build option"
    if re.match(r"^(/|--?)[A-Za-z]", word):
        return "start-up flag"
    if re.match(r"^[A-Z][A-Z0-9]*_[A-Z0-9_]+$", word):
        return "environment variable"
    if VARIABLE_RE.match(word):
        return "console variable"
    return None


def area_of(name, section):
    if kind_of(name) == "console variable":
        return AREAS.get(name.split("_")[0].lower(), SECTIONS.get(section, OTHER))
    return SECTIONS.get(section, OTHER)


def relink(text):
    """A row's text for a page beside the switch document: a link to a part of that document goes to it, and a link
    to a document that is gone keeps only its words."""

    def kept(match):
        words, target = match.group(1), match.group(2)
        if not os.path.exists(os.path.join(os.path.dirname(SOURCE), target.split("#")[0])):
            return words
        return match.group(0)

    return LINK_RE.sub(kept, text).replace("](#", "](SWITCHES.md#")


def group_of(name):
    """The group of a graphics switch inside its area, or None for another area's."""
    if not name.startswith(("ren_", "d3d_")):
        return None
    words = WORD_RE.findall(name[4:]) if name.startswith("ren_") else []
    for title, firsts in GRAPHICS:
        if words and words[0] in firsts.split():
            return title
    return RENDERER


def short(text, limit=220):
    """The first sentence of a row's text, without a full stop inside brackets or a code span ending it."""
    depth, code = 0, False
    for at, char in enumerate(text):
        if char == "`":
            code = not code
        elif not code and char in "([":
            depth += 1
        elif not code and char in ")]":
            depth = max(0, depth - 1)
        elif char in ".;" and not code and depth == 0 and (at + 1 == len(text) or text[at + 1] == " ") and at > 20:
            text = text[:at]
            break
    text = text.strip().rstrip(".")
    if len(text) > limit:
        text = text[:limit].rsplit(" ", 1)[0] + " ..."
    return text


def parse(text):
    """Every switch row of the document's tables: names, kind, area, group, section, default, startup, applies, text."""
    rows, section, header = [], "", []
    for line in text.splitlines():
        if line.startswith("#"):
            section = line.strip("# ").strip()
            continue
        if not line.startswith("|"):
            header = []
            continue
        row = cells(line)
        if not header:
            header = [title.lower() for title in row]
            continue
        if not row or set("".join(row)) <= set("-: ") or not row[0].startswith("`"):
            continue
        names = NAME_RE.findall(row[0])
        if kind_of(names[0]) is None:
            continue
        named = dict(zip(header, row))
        entry = {
            "names": names,
            "kind": kind_of(names[0]),
            "area": area_of(names[0], section),
            "section": section,
            "default": named.get("default", ""),
            "startup": named.get("at startup", ""),
            "applies": named.get("applies", ""),
            "text": named.get("what it does") or row[-1],
        }
        group = group_of(names[0])
        if group:
            entry["group"] = group
        rows.append(entry)
    return rows


def declared(root=ROOT):
    """The console variables the source declares."""
    found = set()
    for folder, _, names in os.walk(os.path.join(root, "src")):
        for name in names:
            if name.endswith((".cpp", ".h", ".inl", ".mm")):
                with open(os.path.join(folder, name), encoding="utf-8", errors="replace") as handle:
                    text = handle.read()
                if "TConVar<" in text:
                    found.update(DECLARED_RE.findall(text))
    return found


def slug(area):
    return "switches-" + re.sub(r"[^a-z0-9]+", "-", area.lower()).strip("-") + ".md"


def facts(row):
    """A row's default, how it is set at start and when a change applies, as one small line."""
    parts = [
        "%s %s" % (label, row[field])
        for label, field in (("Default:", "default"), ("At start:", "startup"), ("Applies:", "applies"))
        if row[field] and row[field] not in ("-", "—")
    ]
    return "<br><sub>%s</sub>" % " · ".join(parts) if parts else ""


def table(rows):
    """Two columns, so the table fits a page: the names, then the first sentence with the row's facts under it."""
    lines = ["| Switch | What it does |", "|---|---|"]
    for row in sorted(rows, key=lambda r: r["names"][0].lower()):
        names = "<br>".join("`%s`" % name for name in row["names"])
        lines.append("| %s | %s%s |" % (names, relink(short(row["text"])), relink(facts(row))))
    return [*lines, ""]


def render_area(area, rows):
    lines = [
        MADE,
        "",
        "# Switches: %s" % area.lower(),
        "",
        "Each switch with the first sentence of its row. The whole row, with its measurements and the reason "
        "for its default, is in [SWITCHES.md](SWITCHES.md) (search for the name) and in "
        "[data/switches.json](data/switches.json). [All areas](%s)." % INDEX,
        "",
    ]
    groups = {}
    for row in rows:
        groups.setdefault(row.get("group", ""), []).append(row)
    if len(groups) == 1:
        return "\n".join(lines + table(rows))
    order = [title for title, _ in GRAPHICS] + [RENDERER, ""]
    for group in sorted(groups, key=order.index):
        lines += ["## %s" % (group or "Other"), "", *table(groups[group])]
    return "\n".join(lines)


def render_index(rows):
    lines = [
        MADE,
        "",
        "# Switches by area",
        "",
        (
            "A switch is a setting of the engine that has no row in the Options window, or that an option sets for "
            "you: a console variable (typed in the game's console as `name value`, or given at start as `/con "
            "name=value`), a start-up flag (`/name` on the command line), an environment variable or a build option."
            " [SWITCHES.md](SWITCHES.md) explains them in full; these pages list the same rows by area, one sentence"
            " each."
        ),
        "",
        "| Area | What is in it |",
        "|---|---|",
    ]
    areas = {}
    for row in rows:
        areas.setdefault(row["area"], []).append(row)
    for area in sorted(areas, key=lambda a: (ORDER.index(a) if a in ORDER else len(ORDER) - 0.5, a)):
        mine = areas[area]
        groups = sorted({row["group"] for row in mine if row.get("group")})
        about = (
            ", ".join(group.lower() for group in groups)
            if groups
            else ", ".join("`%s`" % name for name in sorted({row["names"][0] for row in mine}, key=str.lower)[:4])
            + (" ..." if len(mine) > 4 else "")
        )
        lines.append("| [%s](%s) | %s |" % (area, slug(area), about))
    lines += [
        "",
        (
            "Data: [data/switches.json](data/switches.json) holds every row whole (names, kind, area, default, how to "
            "set it at start, when a change applies, the text). Tool: `python tools/docs/switches.py render` after "
            "changing SWITCHES.md; `python tools/docs/switches.py check` compares the rows with the console variables "
            "the source declares."
        ),
        "",
    ]
    return "\n".join(lines)


def pages(rows):
    made = {
        DATA: json.dumps(
            {"about": "The rows of docs/reference/SWITCHES.md's tables.", "switches": rows},
            indent=1,
            ensure_ascii=False,
        )
        + "\n"
    }
    made[os.path.join(REFERENCE, INDEX)] = render_index(rows)
    areas = {}
    for row in rows:
        areas.setdefault(row["area"], []).append(row)
    for area, mine in areas.items():
        made[os.path.join(REFERENCE, slug(area))] = render_area(area, mine)
    return made


def render(check):
    with open(SOURCE, encoding="utf-8") as handle:
        rows = parse(handle.read())
    stale = []
    for path, text in pages(rows).items():
        current = None
        if os.path.isfile(path):
            with open(path, encoding="utf-8") as handle:  # as text: a Windows checkout may hold its own line ends
                current = handle.read()
        if current == text:
            continue
        stale.append(os.path.relpath(path, ROOT).replace("\\", "/"))
        if not check:
            os.makedirs(os.path.dirname(path), exist_ok=True)
            with open(path, "w", encoding="utf-8", newline="\n") as handle:
                handle.write(text)
    if check and stale:
        print(
            "out of step with docs/reference/SWITCHES.md: %s; run `python tools/docs/switches.py render`"
            % ", ".join(stale)
        )
        return 1
    print("%d switch reference files %s (%d switches)" % (len(stale), "to write" if check else "written", len(rows)))
    return 0


def check(everything=False):
    with open(SOURCE, encoding="utf-8") as handle:
        rows = parse(handle.read())
    written = {name.split()[0] for row in rows for name in row["names"] if kind_of(name) == "console variable"}
    in_source = declared()
    missing = sorted(in_source - written, key=str.lower)
    gone = sorted(written - in_source, key=str.lower)
    print("%d console variables declared in src/, %d named in SWITCHES.md's tables" % (len(in_source), len(written)))
    print("a row, not declared (%d): %s" % (len(gone), ", ".join(gone) or "none"))
    # The original game's own variables have no row: the document covers what this engine added.
    print("declared, no row: %d (the original game's variables among them); --all lists them" % len(missing))
    if everything:
        print(", ".join(missing))
    return 0


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    commands = parser.add_subparsers(dest="command", required=True)
    commands.add_parser("render").add_argument("--check", action="store_true")
    commands.add_parser("check").add_argument("--all", action="store_true")
    options = parser.parse_args(argv)
    return render(options.check) if options.command == "render" else check(options.all)


if __name__ == "__main__":
    sys.exit(main())
