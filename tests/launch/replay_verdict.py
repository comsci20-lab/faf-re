"""replay_verdict.py <line> [<beat> <checksums> [end]]: what `test replays` says of a game whose sim wrote <line>.

With <beat> it looked only at the beats 490 to 500, or to the end of the game, and headless ended at <beat>. Somebody
recorded the checksum b of beat 500. Another player recorded c, there and at beat 550. <checksums> are those of the sim,
such as 500:b,550:d.

Reads through tools/parity-data/shard.py, as a real game's log is read. The log exists only in memory. An empty line is
a game in which nothing differs. Run by tests/launch/ProgramTests.cpp.
"""

import io
import sys
from pathlib import Path
from types import SimpleNamespace

TOOLS = Path(__file__).resolve().parents[2] / "tools"
sys.path[:0] = [str(TOOLS / "parity-data"), str(TOOLS / "replay-parity")]

import shard  # noqa: E402 - its folder is known only now

LAST = sys.argv[2] if len(sys.argv) > 2 else "1000"
LOG = f"""[r1] loaded in 1.0s
[r1] DESYNC-LINE {sys.argv[1]}
[r1] GAME-ENDED beat {LAST}
[r1] beats={LAST} last-beat={LAST} game-over=True
[r1] VERDICT ended=True crash=False
"""


def read_from_memory(name: str, mode: str = "r", **_: object) -> io.StringIO:
    if name == "log" and "b" not in mode:
        return io.StringIO(LOG)
    if name == "sims":
        return io.StringIO(sys.argv[3].replace(":", " ").replace(",", "\n"))
    raise FileNotFoundError(name)  # the replay itself: which client is right is not asked here


shard.open = read_from_memory
judge = object.__new__(shard.Shard)
judge.args = SimpleNamespace(perf=False, oracle_check=False, spy_check=False)
game = {
    "out": "log",
    "scfa": "replay",
    "proc": SimpleNamespace(poll=lambda: 0, returncode=0),
    "info": {"beats": 1000},
    "pos": 0,
    "tick": -1,
    "ended": False,
    "over": False,
    "final": None,
    "first_beat": None,
    "mismatches": 0,
    "live": [],
    "outvoted": set(),
    "recorded": None,
    "notes": [],
    "oracle": None,
    "spy": None,
}
if len(sys.argv) > 2:
    import stretch

    stretch.open = read_from_memory
    stretch.replay_checksums = lambda _: {
        450: {"z": ["Somebody"]},
        500: {"b": ["Somebody"], "c": ["Other"]},
        550: {"c": ["Other"]},
    }
    judge.stretch = stretch.Stretch
    game.update(span=stretch.Span(490, None if "end" in sys.argv else 500, b""), start=0, resumed=None, sims="sims")
judge.read_output(game)
print(judge.verdict(game, False), game["first_beat"])
