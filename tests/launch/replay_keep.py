"""Which saved points of a stretch `test replays` keeps, and which it starts from. The same on every system.

headless and zstd are stand-ins: what headless promises of a point is tested in tests/sim/KeyframeFileTests.cpp, this is
what the tools make of it. Writes some bytes into the folder for temporary files. Run by tests/launch/ProgramTests.cpp.
"""

from __future__ import annotations

import os
import sys
import tempfile
from pathlib import Path
from types import SimpleNamespace

TOOLS = Path(__file__).resolve().parents[2] / "tools"
sys.path[:0] = [str(TOOLS / "parity-data"), str(TOOLS / "replay-parity")]

import stretch  # noqa: E402 - its folder is known only now

SAID = "[1] keyframe beat 990: 5000 bytes, packed 4 bytes, saved within 1 ms"
stretch.replay_checksums = lambda _: {1000: {"a": ["Somebody"]}}


class DamagedError(Exception):
    """As the module of zstd has one of its own."""


def opened(path: str, mode: str) -> object:
    """Unpacks nothing: the file is its own content. One that begins with `!` is damaged, and at one that
    begins with `#` the disk is full."""
    file = Path(path).open(mode)  # noqa: SIM115 - the caller closes it
    first = file.read(1)
    if first in (b"!", b"#"):
        file.close()
        raise DamagedError if first == b"!" else OSError("No space left on device")
    file.seek(0)
    return file


stretch.shutil = SimpleNamespace(disk_usage=lambda _: SimpleNamespace(free=10**9))
stretch.zstd = lambda: SimpleNamespace(open=opened, ZstdError=DamagedError)


def begun(folder: Path) -> tuple[stretch.Stretch, dict, list[str]]:
    """A game of replay 1 that starts now, in its own folder, and the options that headless gets."""
    run = folder / "run"
    run.mkdir(exist_ok=True)
    (folder / "points").mkdir(exist_ok=True)
    (folder / "points" / "names.txt").write_text("1 aa\n", encoding="utf-8")
    args = SimpleNamespace(
        stretch="1000:1000",
        points=str(folder / "points"),
        name_points=False,
        points_fetched=0,
        points_share=10,
        points_largest=0,
    )
    one = stretch.Stretch(args)
    game = {"item": {"id": 1}, "info": {"beats": None}, "run": str(run), "notes": [], "first_beat": None}
    return one, game, one.begin(game, b"")


def keep(name: str, files: dict[str, bytes], said: str = SAID, first_beat: int | None = None) -> None:
    """Prints what is kept when headless said `said` and left `files`, and how much of what was set aside is gone."""
    with tempfile.TemporaryDirectory() as folder:
        one, game, options = begun(Path(folder))
        points = Path(options[options.index("--keyframe-dir") + 1])
        points.mkdir()
        for file, data in files.items():
            (points / file).write_bytes(data)
        one.note(game, said)
        game["first_beat"] = first_beat
        one.end(game)
        new = Path(folder, "points", "1", "new")
        kept = os.listdir(new) if new.is_dir() else []
        print(f"{name}:", *kept, one.room - one.left, *game["notes"])
        if name in ("whole", "over the limit"):
            print(" ", one.report())


def start(name: str, saved: str, data: bytes) -> None:
    """Prints from where a game starts that has this point, and whether something is left of a damaged one."""
    with tempfile.TemporaryDirectory() as folder:
        points = Path(folder, "points", "1")
        points.mkdir(parents=True)
        (points / saved).write_bytes(data)
        _, game, options = begun(Path(folder))
        print(f"{name}:", game["start"], "--resume-from" in options, os.listdir(game["run"]), *game["notes"])


with tempfile.TemporaryDirectory() as empty:
    print("asked:", *begun(Path(empty))[2][-2:])
keep("whole", {"a.bin.zst": b"1234"})
keep("not named by headless", {"a.bin.zst.part": b"1234"}, "")
keep("not finished", {"a.bin.zst.part": b"1234"})
keep("another size than headless said", {"a.bin.zst": b"123"})
keep("another file beside it", {"a.bin.zst": b"1234", "a.bin.header": b"1"})
keep("saved in the stretch", {"a.bin.zst": b"1234"}, SAID.replace("990", "1000"))
keep("no word of headless", {}, "")
keep("over the limit", {}, "[1] KEYFRAME-FAILED beat 990: packed it is larger than 50000000 bytes")
keep("the game differed before it", {"a.bin.zst": b"1234"}, first_beat=989)
start("a good point", "990-4.point.zst", b"1234")
start("a damaged point", "990-4.point.zst", b"!234")
start("a cut point", "990-4.point.zst", b"123")
start("a point that is too long", "990-4.point.zst", b"12345")
start("a full disk", "990-4.point.zst", b"#234")

# B's game differs at beat 1000 and is another one from there on, so at 1050 only A counts.
stretch.replay_checksums = lambda _: {1000: {"a": ["A"], "b": ["B"]}, 1050: {"c": ["A"], "d": ["B"]}}
for name, last in (("as the player who stayed", "c"), ("as the player who had left", "d")):
    print(f"{name}:", stretch.Span(1000, 1050, b"").compare({1000: "a", 1050: last}))
