"""A stretch of a recorded game for shard.py --stretch: where it ends, the points it starts from, what it may write.

A saved point is a keyframe of headless (src/headless/ReplayKeyframes.h): the sim between two beats. It is for the
program that saved it and for the same files only, so the digest that names it holds all of them. `test replays` keeps
the points in the shared cache under that name (cmake/launch/stretch.cmake) and puts the one to start from beside it.

What a stretch finds is found, but a stretch that matches proves nothing about the game before or after it, and a point
could have lost something that the game had. Only a whole game from its start is a proof, and only that is a `pass`.
"""

import bisect
import hashlib
import json
import os
import re
import shutil
import sys

try:
    import resource
except ImportError:  # Windows
    resource = None

from replayfile import cut_replay, replay_checksums

FORMAT = 1  # raised when the digest or a point's file means something else
EARLIER = 16  # beats that a point is asked for before the stretch: the sim runs up to 10 ahead of what was asked
NEAR = 100  # beats: a point this near before the stretch is as good as one at it, and so is the start of the game
TAIL = 20  # beats played after the last checksum came: at the end of a cut recording the players leave
COPIES = 2  # a packed point is written here and in the cache
BLOCK = 1024 * 1024
POINT_RE = re.compile(r"^(\d+)-(\d+)\.point\.zst$")  # the beat and the size unpacked
OWN_INIT_RE = re.compile(r"^init_\d+\.lua$")  # of one replay that plays now (shard.py, prepare)
LIBRARY_RE = re.compile(r"\.(dylib|dll|so(\.\d+)*)$")
SAVED_RE = re.compile(r"\] keyframe beat (\d+): (\d+) bytes, packed (\d+) bytes")
NOT_SAVED_RE = re.compile(r"\] KEYFRAME-FAILED beat \d+: (.*)")
RESUMED_RE = re.compile(r"\] resuming from beat (\d+),")
NOT_SAVED = "no point was saved"


def zstd():
    """The module that reads zstd. Imported on first use, as in replayfile.py: who plays no stretch needs none."""
    try:
        from compression import zstd as module  # Python 3.14+
    except ImportError:  # older Pythons with the zstandard package
        import zstandard as module
    return module


def file_digest(path):
    digest = hashlib.sha256()  # hashlib.file_digest came with Python 3.11
    with open(path, "rb") as f:
        while block := f.read(BLOCK):
            digest.update(block)
    return digest.hexdigest()


def tree_digest(root, without=None):
    """Of every file under root: its name there and its content."""
    lines = []
    for folder, _, files in os.walk(root):
        for name in files:
            if without and without.search(name):
                continue
            path = os.path.join(folder, name)
            lines.append("%s %s" % (os.path.relpath(path, root).replace(os.sep, "/"), file_digest(path)))
    return hashlib.sha256("\n".join(sorted(lines)).encode()).hexdigest()


def program_digest(headless):
    """Of the program and of the libraries beside it, which it loads."""
    folder = os.path.dirname(headless)
    libraries = sorted(name for name in os.listdir(folder) if LIBRARY_RE.search(name))
    return [file_digest(headless)] + ["%s %s" % (name, file_digest(os.path.join(folder, name))) for name in libraries]


def megabytes(size):
    return "%.1f MB" % (size / 1e6)


class Span:
    """The beats `first` to `last` of one game, both included, and the players' checksums that decide about them.
    Without `last` it goes to the end of the game."""

    def __init__(self, first, last, data):
        self.first = first
        self.recorded = replay_checksums(data)
        beats = sorted(self.recorded)
        # A checksum covers the beats since the one before it, so the first one at or after `last` ends the stretch.
        begin = bisect.bisect_left(beats, first)
        end = len(beats) if last is None else bisect.bisect_left(beats, last) + 1
        self.asked = beats[begin:end]
        self.whole = last is None or end > len(beats)  # it needs the rest of the recording
        self.needed = max([last or 0, *self.asked[-1:]])  # the beat to reach
        self.compared = []

    def reached(self, game):
        """Not `the game ended`: a cut recording ends too."""
        ended = game["ended"] or game["over"] or game["tick"] >= (game["info"].get("beats") or sys.maxsize) - 2
        return ended if self.whole else game["tick"] >= self.needed

    def compare(self, sims):
        """Compares the checksums of the sim, by beat, with those that the players recorded, and returns the first beat
        that differs from all of them, or None. `compared` are the beats before it that had both.

        The engine compares them as well, but drops a player's checksum that comes more than 128 beats late, and says so
        only in its log (Sim::VerifyChecksum)."""
        left = set()  # the players whose own game was another one from some beat on (shard.py, live_desyncs)
        for beat in self.asked:
            theirs = {
                checksum: still
                for checksum, names in self.recorded[beat].items()
                if (still := [name for name in names if name not in left])
            }
            if beat not in sims or not theirs:
                continue
            if sims[beat] not in theirs:
                return beat
            left.update(name for checksum, names in theirs.items() if checksum != sims[beat] for name in names)
            self.compared.append(beat)
        return None


class Stretch:
    def __init__(self, args):
        first, last = args.stretch.split(":")
        self.first, self.last = int(first), None if last == "end" else int(last)
        self.folder = os.path.abspath(args.points)
        self.args = args
        self.common = None
        if args.name_points:
            return
        # What this run may write for its points, all games and every copy: a share of what was free before the first
        # copy (cmake/settings/points.cmake). headless packs a point while it saves it, counts, and writes no byte over
        # the limit that it gets, on any system (src/headless/KeyframeFile.h).
        free = shutil.disk_usage(self.folder).free
        self.room = (free + args.points_fetched) * args.points_share // 100
        self.left = self.room - args.points_fetched
        self.largest = args.points_largest  # packed, of all points known so far
        with open(os.path.join(self.folder, "names.txt"), encoding="utf-8") as f:
            self.waiting = sum(1 for _ in f)  # games that have not begun
        self.kept = 0
        self.unsaved = []  # of each game without its point: which, and why
        if resource:
            # On macOS and Linux the system stops headless, and this program, from filling the disk with one file,
            # whatever a fault of theirs may be. Python ignores the signal that comes with it, and so does headless
            # (shard.py, launch): its save fails, and the game goes on.
            _, most = resource.getrlimit(resource.RLIMIT_FSIZE)
            limit = free // 2 if most == resource.RLIM_INFINITY else min(free // 2, most)
            resource.setrlimit(resource.RLIMIT_FSIZE, (limit, most))

    # ------------------------------------------------------------------------- the points
    def digest(self, prepared, init_text):
        """What decides the content of this game's points. `prepared` is shard.py's, before the game starts."""
        if self.common is None:
            self.common = {
                "format": FORMAT,
                "program": program_digest(self.args.headless),
                "init": init_text,
                "game": tree_digest(self.args.pack, OWN_INIT_RE),
                "version": self.args.game_version,
                "options": self.args.engine_args,
                "workers": self.args.simworkers,
            }
        # The replay's own folder holds the recording, its map, its mods and its Game.prefs.
        parts = dict(self.common, replay=prepared["item"]["id"], files=tree_digest(prepared["run"]))
        return hashlib.sha256(json.dumps(parts, sort_keys=True).encode()).hexdigest()

    def point_folder(self, replay_id):
        return os.path.join(self.folder, str(replay_id))

    def saved(self, replay_id):
        """(beat, size unpacked, file) of the newest point before the stretch, or None. One at its first beat is not
        taken: the first packet after a load publishes everything again, so that beat looks different from outside."""
        found = []
        folder = self.point_folder(replay_id)
        for name in os.listdir(folder) if os.path.isdir(folder) else ():
            m = POINT_RE.match(name)
            if m and int(m.group(1)) < self.first:
                found.append((int(m.group(1)), int(m.group(2)), os.path.join(folder, name)))
        return max(found, default=None)

    # -------------------------------------------------------------------------- one game
    def begin(self, game, data):
        """Sets what is known of the stretch in `game`, cuts its recording, unpacks the point it starts from, and
        returns headless's options. The name of the point is that of the whole recording: `digest` comes first."""
        span = game["span"] = Span(self.first, self.last, data)
        game.update({"start": 0, "resumed": None, "point": None, "points": None, "reserved": 0})
        game["sims"] = os.path.join(game["run"], "sims.txt")
        options = ["--digests", game["sims"]]
        if not span.whole and span.needed + TAIL < (game["info"].get("beats") or 0):
            with open(game["scfa"], "wb") as f:
                f.write(cut_replay(data, span.needed + TAIL))
        point = self.saved(game["item"]["id"])
        if point:
            beat, size, path = point
            if self.take(size, self.offered(game["run"])):
                raw = os.path.join(game["run"], "from.point")
                try:
                    self.unpack(path, raw, size)
                except (OSError, ValueError) as e:
                    game["notes"].append("%s, so the game is played from its start" % e)
                else:
                    game["start"] = beat
                    options += ["--resume-from", raw]
            else:
                game["notes"].append("no room to unpack the point of beat %d: %s" % (beat, self.budget(size)))
        if self.first - game["start"] > NEAR:
            # An equal part of what is left for each game that has not begun, but no less than the largest known point.
            offered = self.offered(game["run"])
            packed = max(offered // (COPIES * max(1, self.waiting)), self.largest)
            if packed and self.take(COPIES * packed, offered):
                game["reserved"] = COPIES * packed
                game["points"] = os.path.join(game["run"], "points")
                options += [
                    "--keyframe-every",
                    "1000000000",
                    "--keyframe-first",
                    str(self.first - EARLIER),
                    "--keyframe-dir",
                    game["points"],
                    "--keyframe-limits",
                    "%d:%d" % (self.room, packed),  # a larger one could not be unpacked
                ]
            else:
                self.not_saved(game, self.budget(COPIES * packed))
        self.waiting -= 1
        return options

    def not_saved(self, game, why):
        game["notes"].append("%s: %s" % (NOT_SAVED, why))
        self.unsaved.append("game %s: %s" % (game["item"]["id"], why))

    def budget(self, size):
        """Why `size` bytes were too many, or none could be offered."""
        if not size:
            return "nothing is left of the %s that a run may write for its points" % megabytes(self.room)
        if size <= self.left:
            return "it needs %s, more than %d%% of what is free on the disk now" % (
                megabytes(size),
                self.args.points_share,
            )
        return "it needs %s, and of the %s that a run may write for its points %s are left" % (
            megabytes(size),
            megabytes(self.room),
            megabytes(self.left),
        )

    def report(self):
        """One line for the reader, when all games have ended: what the points took, or why there is none."""
        used = "wrote %s for points, and may write %s, %d%% of the free disk" % (
            megabytes(self.room - self.left),
            megabytes(self.room),
            self.args.points_share,
        )
        if self.kept or not self.unsaved:
            return "Saved points: %d new; this run %s" % (self.kept, used)
        more = "; %d more" % (len(self.unsaved) - 1) if len(self.unsaved) > 1 else ""
        return "Saved points: none new (%s%s); this run %s" % (self.unsaved[0], more, used)

    def offered(self, folder):
        """What this run may still write for its points, also when others filled the disk since it began."""
        return min(self.left, shutil.disk_usage(folder).free * self.args.points_share // 100)

    def take(self, size, offered):
        """Whether `size` bytes fit in what was `offered`. Then they count as written, before anybody writes them. Who
        works out `size` from it hands over the same number: the free disk may be another one a moment later."""
        if size > offered:
            return False
        self.left -= size
        return True

    @staticmethod
    def note(game, line):
        """One line of headless about points."""
        if m := SAVED_RE.search(line):
            game["point"] = tuple(map(int, m.groups()))
        elif m := NOT_SAVED_RE.search(line):
            game["failed"] = m.group(1).strip()[:120]
        elif m := RESUMED_RE.search(line):
            game["resumed"] = int(m.group(1))

    @staticmethod
    def verdict(game):
        """Of a game that ended by itself, headless seeing no difference. Never `pass`: that is a whole game's."""
        span = game["span"]
        if game["start"] and game["resumed"] != game["start"]:
            game["notes"].append("it did not start from the point of beat %d" % game["start"])
            return "error"
        sims = {}
        try:
            with open(game["sims"], encoding="ascii") as f:
                for line in f:
                    beat, checksum = line.split()
                    sims[int(beat)] = checksum
        except OSError:
            game["notes"].append("headless wrote no checksums")
        game["first_beat"] = span.compare(sims)
        if game["first_beat"] is not None:
            return "desync"
        if not span.reached(game):
            game["notes"].append("stopped at beat %d, before the end of the stretch" % game["tick"])
            return "incomplete"
        # A game may end before its last checksums. One that it did reach must be there.
        missing = [beat for beat in span.asked if beat not in sims and (not span.whole or beat < game["tick"])]
        if missing:
            game["notes"].append("the simulation has no checksum of beat %d" % missing[0])
            return "incomplete"
        if not span.compared:
            game["notes"].append("no checksum of a player to compare from beat %d on" % span.first)
            return "not-compared"
        return "stretch"

    def end(self, game):
        """Keeps the point of a game that has ended, unless the game differed before it, and gives back what was set
        aside and not written. headless names the file only when it is whole, and says its size only then."""
        if not game["reserved"]:
            return
        folder = game["points"]
        files = [os.path.join(folder, name) for name in os.listdir(folder)] if os.path.isdir(folder) else []
        written = sum(map(os.path.getsize, files))
        if game.get("failed"):  # headless removed what it had written
            written = game["reserved"] // COPIES
        why = self.unkept(game, files)
        if not why:
            beat, size, packed = game["point"]
            new = os.path.join(self.point_folder(game["item"]["id"]), "new")
            try:
                os.makedirs(new, exist_ok=True)
                os.replace(files[0], os.path.join(new, "%d-%d.point.zst" % (beat, size)))
            except OSError as e:
                why = str(e)
            else:
                written *= COPIES
                self.kept += 1
                self.largest = max(self.largest, packed)
        if why:
            self.not_saved(game, why)
        self.left += game["reserved"] - written

    def unkept(self, game, files):
        """Why the point that this game was to save is not kept, or None when it is."""
        if game.get("failed"):
            return game["failed"]
        if not game["point"]:
            return "headless ended without a word about it"
        beat, _, packed = game["point"]
        if game["first_beat"] is not None and game["first_beat"] <= beat:
            return "the game differs from its recording before beat %d" % (beat + 1)
        if beat >= self.first:
            return "it was saved at beat %d, not before the stretch" % beat
        if len(files) != 1:
            return "in its folder is not one file but " + (" ".join(sorted(map(os.path.basename, files))) or "none")
        if files[0].endswith(".part"):
            return "headless has not finished it"
        if os.path.getsize(files[0]) != packed:
            return "it has %d bytes and not the %d that headless said" % (os.path.getsize(files[0]), packed)
        return None

    @staticmethod
    def unpack(path, raw, size):
        """No byte more than `size`, whatever the file holds. Raises ValueError and leaves nothing when it is not the
        point that was saved: zstd compares the digest that headless had it write at the end."""
        module = zstd()
        done = 0
        try:
            with open(raw, "wb") as out, module.open(path, "rb") as packed:
                while block := packed.read(min(BLOCK, size - done + 1)):
                    done += len(block)
                    if done > size:
                        break
                    out.write(block)
        except (EOFError, module.ZstdError):
            done = -1
        except OSError:  # the disk is full
            os.remove(raw)
            raise
        if done != size:
            os.remove(raw)
            raise ValueError("the saved point %s is damaged" % os.path.basename(path))

    def entry(self, game):
        """What the result of a stretch says beside that of a whole game."""
        compared = game["span"].compared
        return {
            "search": True,
            "from": self.first,
            "to": self.last,
            "start": game["start"],
            "compared": [compared[0], compared[-1], len(compared)] if compared else None,
        }

    def told(self, entry):
        """One line for the reader."""
        since = "the saved point of beat %d" % entry["start"] if entry.get("start") else "the start"
        if entry["verdict"] == "stretch":
            first, last, count = entry["compared"]
            same = (
                "the checksum of beat %d matches" % first
                if count == 1
                else ("all %d checksums from beat %d to %d match" % (count, first, last))
            )
            played = "%s; played from %s to beat %d" % (same, since, entry["last_beat"])
            return "; ".join([played, *(entry.get("notes") or [])])
        if "first_beat" in entry:
            where = ", before the stretch" if entry["first_beat"] < self.first else ""
            return "differs from the recording at beat %d%s; played from %s" % (entry["first_beat"], where, since)
        return "; ".join(entry.get("notes") or [entry.get("why", "")])
