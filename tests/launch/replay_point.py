"""What `test replays` lets a run write for the saved points of a stretch. Nothing here writes a file.

headless is a stand-in that says how the tools started it. Run by tests/launch/ProgramTests.cpp.
"""

import io
import itertools
import os
import subprocess
import sys
from pathlib import Path
from types import SimpleNamespace

TOOLS = Path(__file__).resolve().parents[2] / "tools"
sys.path[:0] = [str(TOOLS / "parity-data"), str(TOOLS / "replay-parity")]

import shard  # noqa: E402 - its folder is known only now
import stretch  # noqa: E402

HEADLESS = """
import signal, sys
try:
    import resource
    limit = "%d %s" % (resource.getrlimit(resource.RLIMIT_FSIZE)[0], signal.getsignal(signal.SIGXFSZ).name)
except ImportError:  # on Windows
    limit = "no limit of the system"
after = dict(zip(sys.argv, sys.argv[1:]))
print(limit, after.get("--keyframe-limits", "saves none"))
"""
start = subprocess.Popen
stretch.replay_checksums = lambda _: {1000: {"a": ["Somebody"]}}


def play(
    name: str, free: int, share: int = 10, fetched: int = 0, largest: int = 0, games: int = 2, others: int = 0
) -> None:
    """Starts `games` of one run on a disk with `free` bytes and prints what each is told, then its last line.

    `others` write so many bytes on it between any two looks.

    They may write `share` percent of the disk for points, `fetched` bytes were written before, and the `largest` point
    that is known has so many."""
    looks = itertools.count()
    stretch.shutil = SimpleNamespace(disk_usage=lambda _: SimpleNamespace(free=free - others * next(looks)))
    stretch.open = lambda *_, **__: io.StringIO("a game\n" * games)
    args = SimpleNamespace(
        stretch="1000:1000",
        points="points",
        name_points=False,
        points_fetched=fetched,
        points_share=share,
        points_largest=largest,
    )
    run = object.__new__(shard.Shard)
    run.args = SimpleNamespace(
        headless="headless", simworkers=1, engine_args="", oracle_check=False, spy_check=False, perf=False
    )
    run.__dict__.update(stretch=stretch.Stretch(args), deadline=sys.maxsize, running=[])
    for number in range(games):
        reader, writer = os.pipe()
        shard.open = lambda _, mode, writer=writer: io.BytesIO() if mode == "rb" else os.fdopen(writer, "wb")
        shard.subprocess = SimpleNamespace(
            STDOUT=subprocess.STDOUT,
            DEVNULL=subprocess.DEVNULL,
            Popen=lambda command, **how: start([sys.executable, "-c", HEADLESS, *command], **how),
        )
        folder = str(TOOLS)
        run.launch({"item": {"id": number}, "info": {"beats": None}, "run": folder, "scfa": "game", "init": "init"})
        with os.fdopen(reader) as said:
            print(f"{name}:", said.read().strip(), *run.running[-1]["notes"])
        run.running[-1]["proc"].wait()
    if run.stretch.unsaved:
        print(run.stretch.report())


GB = 10**9
play("enough", 10 * GB)
play("much was copied", 10 * GB, fetched=970_000_000, largest=10_000_000)
play("enough for one", GB // 4, largest=10_000_000)
play("too little", GB // 10, largest=10_000_000)
play("another share", GB // 10, share=50, largest=10_000_000)
play("no share", 10 * GB, share=0)
play("others write too", 10 * GB, games=1, others=1000)
stretch.resource = None
play("a system without a limit", 10 * GB, games=1)
