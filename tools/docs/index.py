#!/usr/bin/env python3
"""The index of docs/: docs/README.md, the page GitHub shows for the folder, written from docs/index.json.

    index.py render [--check]    docs/README.md, and each page's title filled into docs/index.json

docs/ holds this one page and a folder for each subject. docs/index.json is kept by hand: the groups, each with its
folder, and for each page its file, kind and one sentence about it. The title is the page's first heading. `--check`
fails when a page lies directly in docs/, a page of a group's folder is not listed, a listed page is gone or lies
outside its group's folder, or the written files are out of step.
"""

from __future__ import annotations

import argparse
import json
import os
import re
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.normpath(os.path.join(HERE, "..", ".."))
DOCS = os.path.join(ROOT, "docs")
INDEX = os.path.join(DOCS, "index.json")
PAGE = os.path.join(DOCS, "README.md")
MADE = "<!-- Made by tools/docs/index.py from docs/index.json: change that file and run `render`, don't edit. -->"
KINDS = {
    "guide": "how to use or do something",
    "reference": "a list to look things up in",
    "design": "how a part works and why",
    "report": "measurements taken at a date",
    "plan": "work that is not finished",
}
INTRO = (
    "The documentation of scfa-re. Each subject has its folder, and each page is listed once below with its file, "
    "what it covers and its kind: %s."
)
OWN_LIST = ("changelog", "reference", "rules")  # folders whose own README lists the pages a tool writes there
AGENTS = (
    "## For agents and tools",
    "",
    "The same content as data, so nothing has to be scraped from a page:",
    "",
    "- [index.json](index.json): this index, every page with its group, title, kind and one sentence about it.",
    "- [changelog/data/](changelog/data/): one JSON file for each release, every entry with its type, area, commits.",
    (
        "- [reference/data/lua-api.json](reference/data/lua-api.json): every Lua function with its state, class, "
        "help, arguments, return values, whether this engine added it and since which release."
    ),
    (
        "- [reference/data/graphics.json](reference/data/graphics.json): every Video option the engine adds with its "
        "choices, default, console variable, renderers and preset values."
    ),
    (
        "- [reference/data/switches.json](reference/data/switches.json): every switch with its kind, area, default "
        "and full text."
    ),
    "",
    (
        "The pages made from data say so in their first line and name the tool that writes them; change the source "
        "and run the tool, don't edit the page."
    ),
    "",
)


def title_of(path):
    """A page's first heading, or the folder's name for a folder."""
    if os.path.isdir(path):
        return os.path.basename(os.path.normpath(path)) + "/"
    with open(path, encoding="utf-8", errors="replace") as handle:
        for line in handle:
            if line.startswith("# "):
                return re.sub(r"\[([^\]]*)\]\([^)]*\)", r"\1", line[2:]).strip()
    return os.path.basename(path)


def tracked_pages():
    """The Markdown pages git tracks in docs/ and one folder below it, as paths from docs/, without the index."""
    listed = subprocess.run(
        ["git", "-C", ROOT, "ls-files", "docs/*.md"], capture_output=True, text=True, check=False
    ).stdout.split("\n")
    names = [name[len("docs/") :] for name in listed if 1 <= name.count("/") <= 2]
    if not names:  # no git: every page in the folder and its folders
        for folder in ["", *sorted(name for name in os.listdir(DOCS) if os.path.isdir(os.path.join(DOCS, name)))]:
            names += [
                (folder + "/" if folder else "") + name
                for name in os.listdir(os.path.join(DOCS, folder))
                if name.endswith(".md")
            ]
    return sorted(name for name in names if name != "README.md")


def problems(data, pages, exists=os.path.exists):
    """What is wrong with the index: [text]."""
    found, seen, folders = [], set(), set()
    for group in data["groups"]:
        folder = group.get("folder")
        if folder:
            folders.add(folder)
        for page in group["pages"]:
            name = page["file"]
            if folder and not (name.rstrip("/") == folder or name.startswith(folder + "/")):
                found.append("%s is in the group of %s/ and lies outside it" % (name, folder))
            if name in seen:
                found.append("%s is listed twice" % name)
            seen.add(name)
            if not exists(os.path.join(DOCS, name)):
                found.append("%s is listed and does not exist" % name)
            if page.get("kind") not in KINDS:
                found.append("%s has kind %r; the kinds are %s" % (name, page.get("kind"), ", ".join(KINDS)))
            if not page.get("about", "").strip():
                found.append("%s has no sentence about it" % name)
    for name in pages:
        folder = name.split("/")[0] if "/" in name else ""
        if not folder:
            found.append("%s lies directly in docs/; a page belongs in its subject's folder" % name)
        elif folder not in folders:
            found.append("%s: docs/index.json has no group for the folder %s/" % (name, folder))
        elif name not in seen and folder not in OWN_LIST:
            found.append("%s is in no group of docs/index.json" % name)
    return found


def with_titles(data, title=title_of):
    """The index with each page's title read from the page."""
    made = {"about": data["about"], "groups": []}
    for group in data["groups"]:
        pages = [
            {
                "file": page["file"],
                "title": title(os.path.join(DOCS, page["file"])),
                "kind": page["kind"],
                "about": page["about"],
            }
            for page in group["pages"]
        ]
        entry = {"title": group["title"]}
        if group.get("folder"):
            entry["folder"] = group["folder"]
        made["groups"].append({**entry, "about": group["about"], "pages": pages})
    return made


def dump(data):
    """The index file's text: one page on a line, so a change shows as one line."""
    lines = ["{", ' "about": %s,' % json.dumps(data["about"], ensure_ascii=False), ' "groups": [']
    for at, group in enumerate(data["groups"]):
        lines += [
            "  {",
            '   "title": %s,' % json.dumps(group["title"], ensure_ascii=False),
            *(['   "folder": %s,' % json.dumps(group["folder"])] if group.get("folder") else []),
            '   "about": %s,' % json.dumps(group["about"], ensure_ascii=False),
            '   "pages": [',
        ]
        rows = ["    " + json.dumps(page, ensure_ascii=False) for page in group["pages"]]
        lines += [",\n".join(rows), "   ]", "  }" + ("," if at + 1 < len(data["groups"]) else "")]
    lines += [" ]", "}", ""]
    return "\n".join(lines)


def cell(text):
    return re.sub(r"\s+", " ", text).strip().replace("|", "\\|")


def render_page(data):
    kinds = ", ".join("*%s* (%s)" % item for item in KINDS.items())
    lines = [MADE, "", "# Documentation", "", INTRO % kinds, ""]
    lines += ["| Subject | Folder | What is in it |", "|---|---|---|"]
    lines += [
        "| [%s](#%s) | %s | %s |" % (g["title"], anchor(g["title"]), place(g), cell(g["about"])) for g in data["groups"]
    ]
    lines += ["", "[For agents and tools](#for-agents-and-tools): the same content as JSON.", ""]
    for group in data["groups"]:
        where = "Folder: %s. " % place(group) if group.get("folder") else ""
        lines += ["## " + group["title"], "", where + group["about"], "", "| Page | File | What it covers |"]
        lines += ["|---|---|---|"]
        lines += [
            "| [%s](%s) | `%s` | %s <sub>%s</sub> |"
            % (cell(page["title"]), page["file"], file_name(page["file"]), cell(page["about"]), page["kind"])
            for page in group["pages"]
        ]
        lines.append("")
    lines += AGENTS
    return "\n".join(lines)


def place(group):
    """A group's folder as a link, or where its pages are when it has none."""
    folder = group.get("folder")
    return "[`%s/`](%s/)" % (folder, folder) if folder else "the repository's top folder"


def file_name(path):
    """A page's file as the reader finds it in the group's folder."""
    return path if path.endswith("/") or path.startswith("../") else path.split("/")[-1]


def anchor(heading):
    return re.sub(r"[^\w\- ]", "", heading.strip().lower()).replace(" ", "-")


def render(check):
    with open(INDEX, encoding="utf-8") as handle:
        data = json.load(handle)
    found = problems(data, tracked_pages())
    for text in found:
        print(text)
    if found:
        return 1
    data = with_titles(data)
    stale = []
    for path, text in ((INDEX, dump(data)), (PAGE, render_page(data))):
        current = None
        if os.path.isfile(path):
            with open(path, encoding="utf-8") as handle:
                current = handle.read()
        if current == text:
            continue
        stale.append(os.path.relpath(path, ROOT).replace("\\", "/"))
        if not check:
            with open(path, "w", encoding="utf-8", newline="\n") as handle:
                handle.write(text)
    if check and stale:
        print("out of step: %s; run `python tools/docs/index.py render`" % ", ".join(stale))
        return 1
    print("%d index files %s" % (len(stale), "to write" if check else "written"))
    return 0


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    commands = parser.add_subparsers(dest="command", required=True)
    commands.add_parser("render").add_argument("--check", action="store_true")
    return render(parser.parse_args(argv).check)


if __name__ == "__main__":
    sys.exit(main())
