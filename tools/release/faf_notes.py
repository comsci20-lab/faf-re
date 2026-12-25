"""The notes for FAF: what a release sent to FAF changes for FAF's players, as a short summary under the categories of
FAF's own changelog and the full list under our headings (tools/release/README.md, "Notes for FAF").

usage: faf_notes.py draft [--sha REF] [--tag TAG] [--previous TAG] [--out PATH | --print] [--force]
       faf_notes.py json --tag TAG --in PATH --out faf-notes.json [--markdown faf-notes.md] [--url URL]

`draft` writes tools/release/faf/<tag>.md from the `Player-Note:` lines since the previous release sent to FAF (the
newest release tag with such a file), leaving out what FAF players don't get: our launcher, our servers and the Linux,
macOS and Android builds. Its summary starts as every note under FAF's categories, for the maintainer to cut down to a
few lines; the full list can stay as drafted.

`json` checks that file and writes faf-notes.json, which FAF's changelog generator reads from the mirror's release, and
the same notes as Markdown for the release text.
"""

import argparse
import json
import os
import re
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import changelog_draft as changelog  # noqa: E402

ROOT = changelog.ROOT
FAF_DIR = os.path.join(ROOT, "tools", "release", "faf")
REPOSITORY = "Draiget/scfa-re"

# The sections of FAF's changelog (FAForever/fa changelog/template.md), in its order.
CATEGORIES = ("Bug Fixes", "Balance", "Features", "Graphics", "AI", "Performance", "Other Changes")
GRAPHICS_SCOPES = dict(changelog.HEADINGS)["Graphics"]

# Commit scopes whose changes FAF's players don't get: FAF ships the Windows exe alone, started by its own client, with
# the lobby from FAF's own Lua.
NOT_ON_FAF_SCOPES = ("launcher", "lobby", "skirmish", "online", "client", "matchmaker", "server", "android", "linux",
                     "macos", "posix", "platform", "update", "updates", "setup", "installer", "discord")
# The same said in a note, whatever its commit's scope.
NOT_ON_FAF_TEXT = re.compile(r"\b(launcher|our (own )?servers?|server games?|game servers?|server-hosted|client-server|"
                             r"Android|Linux|macOS|Discord|automatic updates?|phones?|touch controls?|Co-op page|"
                             r"new lobby|lobby room|FAF room|skirmish)\b",
                             re.IGNORECASE)

SUMMARY = "Summary"
DETAILS = "All changes"


def subject_parts(subject):
    match = changelog.SUBJECT_RE.match(subject)
    if not match:
        return "", []
    return match.group("type"), [s.strip().lower() for s in (match.group("scope") or "").split(",") if s.strip()]


def on_faf(subject, note):
    _, scopes = subject_parts(subject)
    return not any(scope in NOT_ON_FAF_SCOPES for scope in scopes) and not NOT_ON_FAF_TEXT.search(note)


def category_for(subject):
    kind, scopes = subject_parts(subject)
    if kind == "perf":
        return "Performance"
    if any(scope in GRAPHICS_SCOPES for scope in scopes):
        return "Graphics"
    if "ai" in scopes:
        return "AI"
    return {"fix": "Bug Fixes", "feat": "Features"}.get(kind, "Other Changes")


# Our copy of FAF's Lua fixes (scfa-lua.nx2): FAF's build of the exe doesn't carry it, and fa has the fixes themselves.
NOT_ON_FAF_PATHS = ("data/fa-lua/",)


def faf_notes(commits):
    """(subject, note) for each note FAF players get, oldest first, each note once. `commits` holds full messages, or
    (message, changed paths) pairs; a commit that changes only paths FAF doesn't get gives none."""
    found, seen = [], set()
    for commit in commits:
        message, paths = commit if isinstance(commit, tuple) else (commit, None)
        lines = message.strip().splitlines()
        if not lines:
            continue
        elsewhere = bool(paths) and all(path.startswith(NOT_ON_FAF_PATHS) for path in paths)
        for line in lines:
            m = changelog.PLAYER_NOTE_RE.match(line)
            note = changelog.strip_type(m.group(1).strip()) if m else ""
            if note and note.lower().rstrip(".") not in changelog.NO_NOTE and note not in seen:
                seen.add(note)
                if not elsewhere and on_faf(lines[0], note):
                    found.append((lines[0], note))
    return found


def commits_since(previous, sha):
    """(message, changed paths) for each commit in previous..sha, oldest first, merges left out."""
    log = changelog.git("log", "--no-merges", "--reverse", "--name-only", "--format=%x00%B%x01",
                        "%s..%s" % (previous, sha) if previous else sha)
    found = []
    for chunk in log.split("\0")[1:]:
        message, _, names = chunk.partition("\x01")
        found.append((message, [name.strip() for name in names.splitlines() if name.strip()]))
    return found


def render(tag, previous, notes):
    summary, details = {}, {}
    for subject, note in notes:
        summary.setdefault(category_for(subject), []).append(note)
        details.setdefault(changelog.heading_for(subject), []).append(note)
    lines = ["<!-- Notes for FAF, %s. Cut the summary down to the few lines FAF's players should read, under FAF's "
             "categories (%s); the list below can stay as drafted. tools/release/README.md -->" % (tag, ", ".join(CATEGORIES)),
             "", "# " + SUMMARY, ""]
    for category in CATEGORIES:
        if summary.get(category):
            lines += ["## " + category, ""] + ["- " + note for note in summary[category]] + [""]
    lines += ["# %s since %s" % (DETAILS, previous) if previous else "# " + DETAILS, ""]
    for title in [title for title, _ in changelog.HEADINGS] + [changelog.OTHER]:
        if details.get(title):
            lines += ["## " + title, ""] + ["- " + note for note in details[title]] + [""]
    return "\n".join(lines)


def published_with_faf_notes(tag):
    """Whether the GitHub release of `tag` carries faf-notes.json: a release for FAF made with auto_changelog commits no
    notes file. False when gh can't tell."""
    try:
        out = subprocess.run(["gh", "release", "view", tag, "-R", REPOSITORY, "--json", "assets", "--jq", ".assets[].name"],
                             capture_output=True, text=True, encoding="utf-8", timeout=60)
    except (OSError, subprocess.TimeoutExpired):
        return False
    return out.returncode == 0 and "faf-notes.json" in out.stdout.split()


def previous_faf_release(sha, published=published_with_faf_notes):
    """The newest release tag `sha` descends from that went to FAF: its notes file is committed at `sha`, or its release
    carries faf-notes.json. None when there is none."""
    for tag in changelog.git("tag", "--merged", sha, "--sort=-creatordate").split():
        if not changelog.RELEASE_TAG_RE.match(tag):
            continue
        if changelog.git_ok("cat-file", "-e", "%s:tools/release/faf/%s.md" % (sha, tag)) or published(tag):
            return tag
    return None


def draft(sha, tag, previous):
    return render(tag, previous, faf_notes(commits_since(previous, sha)))


def parse(text):
    """{"summary": [(category, [note, ...]), ...], "details": [(heading, [note, ...]), ...], "previous": tag or None}
    from a notes file; raises ValueError for a summary category FAF doesn't have, or a note outside a section."""
    text = re.sub(r"<!--.*?-->", "", text, flags=re.DOTALL)
    parts = {"summary": [], "details": []}
    previous, part, section = None, None, None
    for number, line in enumerate(text.splitlines(), 1):
        if line.startswith("# "):
            title = line[2:].strip()
            if title == SUMMARY:
                part = "summary"
            elif title.startswith(DETAILS):
                part = "details"
                match = re.fullmatch(DETAILS + r" since (\S+)", title)
                previous = match.group(1) if match else None
            else:
                raise ValueError("line %d: '%s' is neither '# %s' nor '# %s ...'" % (number, line, SUMMARY, DETAILS))
            section = None
        elif line.startswith("## "):
            if part is None:
                raise ValueError("line %d: '%s' comes before '# %s'" % (number, line, SUMMARY))
            title = line[3:].strip()
            if part == "summary" and title not in CATEGORIES:
                raise ValueError("line %d: '%s' is not one of FAF's categories (%s)" % (number, title, ", ".join(CATEGORIES)))
            section = (title, [])
            parts[part].append(section)
        elif line.startswith("- "):
            if section is None:
                raise ValueError("line %d: a note outside a section" % number)
            section[1].append(line[2:].strip())
        elif line.strip():
            if section is None or not section[1]:
                raise ValueError("line %d: '%s' is not a heading or a '- ' note" % (number, line))
            section[1][-1] += " " + line.strip()  # a note wrapped over lines
    for part in parts:
        parts[part] = [(title, notes) for title, notes in parts[part] if notes]
    parts["previous"] = previous
    return parts


def to_json(tag, url, parts):
    return {
        "schema": 1,
        "tag": tag,
        "previous": parts["previous"],
        "release_url": url,
        "summary": [{"category": title, "notes": notes} for title, notes in parts["summary"]],
        "details": [{"heading": title, "notes": notes} for title, notes in parts["details"]],
    }


def to_markdown(tag, url, parts):
    lines = ["## Engine %s" % tag, ""]
    if not parts["summary"] and not parts["details"]:
        return "\n".join(lines + ["No changes for FAF's players.", ""])
    for title, notes in parts["summary"]:
        lines += ["### " + title, ""] + ["- " + note for note in notes] + [""]
    if parts["details"]:
        since = " since %s" % parts["previous"] if parts["previous"] else ""
        lines += ["<details><summary>All changes%s</summary>" % since, ""]
        for title, notes in parts["details"]:
            lines += ["#### " + title, ""] + ["- " + note for note in notes] + [""]
        lines += ["</details>", ""]
    lines += ["Release: %s" % url, ""]
    return "\n".join(lines)


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    commands = parser.add_subparsers(dest="command", required=True)
    d = commands.add_parser("draft", help="draft tools/release/faf/<tag>.md")
    d.add_argument("--sha", default="origin/master", help="the commit the release builds (default origin/master)")
    d.add_argument("--tag", help="the release's tag (default: this month's next number)")
    d.add_argument("--previous", help="list changes since this tag (default: the previous release sent to FAF)")
    d.add_argument("--out", help="write here instead of tools/release/faf/<tag>.md")
    d.add_argument("--print", action="store_true", help="print the draft instead of writing it")
    d.add_argument("--force", action="store_true", help="replace an existing file")
    j = commands.add_parser("json", help="check a notes file and write faf-notes.json")
    j.add_argument("--tag", required=True)
    j.add_argument("--in", dest="source", required=True, help="tools/release/faf/<tag>.md or a draft")
    j.add_argument("--out", required=True)
    j.add_argument("--markdown", help="also write the notes as Markdown here")
    j.add_argument("--url", help="the release's page (default: this repository's release of --tag)")
    args = parser.parse_args(argv)

    if args.command == "json":
        with open(args.source, encoding="utf-8") as f:
            try:
                parts = parse(f.read())
            except ValueError as e:
                sys.exit("faf_notes: %s: %s" % (args.source, e))
        url = args.url or "https://github.com/%s/releases/tag/%s" % (REPOSITORY, args.tag)
        with open(args.out, "w", encoding="utf-8", newline="\n") as f:
            json.dump(to_json(args.tag, url, parts), f, ensure_ascii=False, indent=2)
            f.write("\n")
        if args.markdown:
            with open(args.markdown, "w", encoding="utf-8", newline="\n") as f:
                f.write(to_markdown(args.tag, url, parts))
        print("%s: %d summary and %d listed notes for FAF" % (args.out, sum(len(n) for _, n in parts["summary"]),
                                                             sum(len(n) for _, n in parts["details"])))
        return 0

    sha = changelog.git("rev-parse", args.sha).strip()
    tag = args.tag or changelog.next_tag(changelog.git("tag", "--list").split())
    previous = args.previous or previous_faf_release(sha) or changelog.previous_release(sha)
    text = draft(sha, tag, previous)
    if args.print:
        sys.stdout.write(text)
        return 0
    out = args.out or os.path.join(FAF_DIR, tag + ".md")
    if os.path.exists(out) and not args.force:
        sys.exit("faf_notes: %s exists; read it, or pass --force to draft it again" % out)
    os.makedirs(os.path.dirname(out) or ".", exist_ok=True)
    with open(out, "w", encoding="utf-8", newline="\n") as f:
        f.write(text)
    print("%s: %d notes for FAF since %s; cut the summary down, then commit it before starting the release"
          % (out, len(re.findall(r"^- ", text.split("# " + DETAILS)[-1], re.MULTILINE)),
             previous or "the start"))
    return 0


if __name__ == "__main__":
    sys.exit(main())
