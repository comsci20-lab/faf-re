"""What the release's texts share: reading `Player-Note:` lines, the area a commit's note goes under, and the tags.

The changelog itself is made by tools/docs/changelog.py (docs/changelog); the notes for FAF by faf_notes.py.

Each note goes under a heading by its commit's type and scope (`perf` -> Speed, `feat(launcher)` -> Launcher, and so on,
in HEADINGS). A note may open with its type in brackets, `Player-Note: [removed] ...`, when the commit's own type
(`feat` new, `fix` fixed, `perf` faster) says it wrong; `Player-Note: none` is left out everywhere.
"""

import datetime
import os
import re
import subprocess

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))

NO_NOTE = {"none", "-", "no", "n/a"}
PLAYER_NOTE_RE = re.compile(r"^\s*Player-Note:[ \t]*(.*)$", re.IGNORECASE)
SUBJECT_RE = re.compile(r"^(?P<type>[a-z]+)(?:\((?P<scope>[^)]*)\))?!?:")
RELEASE_TAG_RE = re.compile(r"^\d{4}\.\d{2}\.\d{3,}$")
# The types a changelog entry can have, in the order a page lists them.
NOTE_TYPES = ("new", "changed", "faster", "fixed", "removed")
TYPE_PREFIX_RE = re.compile(r"^\[(?P<type>%s)\][ \t]*" % "|".join(NOTE_TYPES), re.IGNORECASE)

# Headings in the order players read them, each with the commit scopes it takes. `perf` commits go to Speed whatever
# their scope; a scope no heading names goes to Other changes.
HEADINGS = (
    ("Speed", ()),
    ("Gameplay", ("sim", "path", "ai", "unit", "units", "lua", "control")),
    ("Interface", ("ui", "input", "touch", "camera", "hotkeys")),
    ("Launcher", ("launcher", "lobby", "online", "client", "matchmaker", "chat")),
    ("Replays", ("replay", "replays", "rejoin")),
    ("Graphics", ("render", "renderer", "graphics", "visual", "water", "shadows", "particles", "text", "fonts")),
    ("Sound", ("audio", "sound")),
    ("Network", ("net", "ice", "network", "server")),
    ("Crash and desync reports", ("diagnostics", "crash", "desync")),
    ("Linux, macOS and Android", ("linux", "macos", "posix", "android", "platform")),
)
OTHER = "Other changes"


def git(*args):
    return subprocess.run(["git", *args], capture_output=True, text=True, encoding="utf-8", check=True,
                          cwd=ROOT).stdout


def git_ok(*args):
    """Whether a git command succeeds, such as `cat-file -e <commit>:<path>`."""
    return subprocess.run(["git", *args], capture_output=True, cwd=ROOT).returncode == 0


def previous_release(sha):
    """The newest YYYY.MM.NNN tag (not a nightly) that `sha` descends from, or None."""
    for tag in git("tag", "--merged", sha, "--sort=-creatordate").split():
        if RELEASE_TAG_RE.match(tag):
            return tag
    return None


def next_tag(tags, today=None):
    """This month's next number, counting its releases and nightlies alike, as the release workflow's plan job does."""
    month = (today or datetime.datetime.now(datetime.timezone.utc)).strftime("%Y.%m")
    numbers = [int(m.group(1)) for t in tags for m in [re.fullmatch(re.escape(month) + r"\.(\d+)(?:-nightly)?", t)] if m]
    return "%s.%03d" % (month, max(numbers, default=0) + 1)


def heading_for(subject):
    match = SUBJECT_RE.match(subject)
    if not match:
        return OTHER
    if match.group("type") == "perf":
        return "Speed"
    scopes = [s.strip().lower() for s in (match.group("scope") or "").split(",") if s.strip()]
    for title, names in HEADINGS:
        if any(scope in names for scope in scopes):
            return title
    return OTHER


def split_type(note, default):
    """(type, text) of a note: a leading `[removed]` names the type, otherwise it is `default`."""
    match = TYPE_PREFIX_RE.match(note)
    if match:
        return match.group("type").lower(), note[match.end() :]
    return default, note


def strip_type(note):
    """A note without its leading `[type]`, for the lists that show notes without badges."""
    return split_type(note, None)[1]
