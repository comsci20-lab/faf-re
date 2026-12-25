"""Plays one shard of a parity plan on headless and writes a result per replay.

usage: shard.py --plan plan.json --shard N --headless EXE --pack DIR --replays DIR --maps DIR
                --m28 DIR --work DIR --out DIR [--minutes M] [--slots N] [--simworkers N]
                [--engine-args "/switch value ..."] [--oracle-check] [--spy-check]

Runs --slots replays at once (default: one per CPU). Whenever a slot is free it starts the
longest replay left whose estimated time still fits before --minutes are up; what no longer fits
is reported as not run, so the job ends inside its time limit. A replay, map or M28AI version
missing from the caches is downloaded from FAF (one request at a time).

Verdicts are the parity runner's (tools/replay-parity/parity.py, HeadlessGame): pass, desync
(first mismatched beat; the replay is stopped), incomplete, crash, timeout; plus unsupported
(the replay needs a sim mod or another game version), error (the replay, its map or M28AI could
not be got ready) and not-run (no time left in the job, or stopped at its time limit; a later run
with --after picks those up). What fits is judged by the plan's estimates times the ratio of
measured to estimated time of the replays the job has finished. A mismatch is the live game's,
not ours, when the live players recorded different checksums at that beat and the sim's equals
one of them (replayfile.live_client_desync); the client that differs is not counted again for
the rest of the game (live_desyncs).

With --stretch FROM:TO only these beats of each replay are looked at (stretch.py): it starts from the
newest saved point of --points before FROM, saves one near FROM, and ends when the players' checksums
cover TO. That is a search and no proof, so its results never look like those of whole games: the
verdict of a match is `stretch`, they go to stretch.jsonl, and a game without a checksum to compare
is `not-compared`. With --name-points it plays nothing and writes the names of the points.

With --oracle-check (dedicated-server plan WPR.54) every replay plays unfocused with headless's
--oracle-check: each beat, for every army, the visibility oracle against what the sim publishes
and the spatial oracle against the brute-force one. A replay whose summary reports a difference,
or that ends without one, gets the verdict oracle; its counts are in the result's `oracle`.

With --spy-check (dedicated-server plan WPR.52) every replay plays through headless's view bench
with Lua routing and the spy (--view-bench, --lua-routing, --spy): each beat every player's routed
Sync is decoded as that player's client would and checked against who may see each key and id. A
key or id outside its audience, a renumbered id sent raw, a view that did not decode or a fan-out
guard flag gives the verdict spy, as a missing summary does; the counts are in the result's `spy`.
Keys with no route go to observers only (never a leak) and are only counted.

Writes DIR/results.jsonl (one line per replay) and DIR/logs/<id>.out/.log for every replay that
did not pass. Every 30 seconds the job log gets a progress block: the shard's replays done, game
time played of all, speedup over all slots and time left, then each running replay's beat, share
done, game and wall time, speedup and time left.
"""
import argparse
import glob
import gzip
import json
import os
import re
try:
    import resource  # --perf (Linux): CPU time and page faults of each finished replay
except ImportError:
    resource = None
import shlex
import shutil
import subprocess
import sys
import time
import zipfile

from common import (MOD_URL, REPLAY_URL, check_replay, clock, extract_map, fetch, find_mod_info, has_scenario, map_url,
                    speed)
from replayfile import (HL_ENDED_RE, HL_LOADED_RE, HL_PROGRESS_RE, HL_SUMMARY_RE, HL_TROUBLE_RE, HL_VERDICT_RE,
                        MISMATCH_RE, live_client_desync, mismatch_fields, replay_checksums)

VAULT_LINE_RE = re.compile(r"^custom_vault_path = .*$", re.M)
# FAF's init mounts the user's preferences folder at /preferences. Blueprints.lua loads a map's own
# blueprints (*.bp in the map folder) only when Game.prefs names the map in PreGameData.CurrentMapDir.
# The custom lobby (lobby.lua) writes it and saves the prefs at launch; without it a map that ships
# blueprints desyncs at beat 0 (survival_cybran_wrath, 26830688). The matchmaker's lobby never writes
# it, so its games ran without the map's blueprints, and naming the map there desyncs (sandstorm.v0003
# places 75 props from its own blueprints; with them every later prop id moves, issue #377). Each
# replay gets a prefs folder of its own, written as the lobby that started the game left it.
PREFS_MOUNT_RE = re.compile(r"^MountDirectory\(SHGetFolderPath\('LOCAL_APPDATA'\) \.\. "
                            r"'Gas Powered Games/Supreme Commander Forged Alliance', '/preferences'\)$", re.M)
GAME_PREFS = "PreGameData = {\n    CurrentMapDir = '/maps/%s',\n    IconReplacements = { }\n}\n"
MATCHMAKER_PREFS = "PreGameData = {\n    IconReplacements = { }\n}\n"
RESULTS = "results.jsonl"
STRETCHES = "stretch.jsonl"  # another name: plan.py --after and report.py read every results.jsonl as whole games
PROGRESS_S = 30  # seconds between progress blocks in the job log
PROBE_RUNS = 3  # --load-trace: sim-speed probe runs before the replays (tools/simspeed/README.md)
# headless --oracle-check's summary (src/headless/ReplayOracleCheck.cpp, Summary)
ORACLE_RE = re.compile(r"\] oracle check: focus -?\d+, (\d+) beats, (\d+) entity-beats differ"
                       r"(?:; spatial oracle: (\d+) army-beats, (\d+) differ)?")
# headless --spy's summary (src/headless/ReplaySyncSpy.cpp, CReplaySyncSpy::Summary); the same line
# tools/cmd/server-scenario judges.
SPY_RE = re.compile(r"lua spy: (\d+) keys over (\d+) view beats, \d+ ids \(\d+ in marked fields\); (\d+) keys with no "
                    r"route, (\d+) outside their audience, (\d+) renumbered ids sent raw, (\d+) that did not decode; "
                    r"(\d+) unmarked ids of other armies; (\d+) writes of unrouted keys, (\d+) fan-out guard flags")
SPY_FIELDS = ("keys", "view_beats", "no_route", "outside", "raw", "undecoded", "unmarked", "unrouted_writes", "guard")
SPY_FAILING = ("outside", "raw", "undecoded", "guard")


def find_folder(parent, name):
    """parent/<name>, matched without regard to case as the engine does."""
    try:
        for entry in os.listdir(parent):
            if entry.lower() == name.lower():
                return os.path.join(parent, entry)
    except OSError:
        pass
    return None


def link_tree(src, dst):
    """A copy of src made of hard links: instant, and no extra disk."""
    shutil.copytree(src, dst, copy_function=os.link)


# --perf: the sim's full Lua collection runs every 70 beats; headless with SCFA_LUAGC_TIMING=1 logs each one.
GC_PERIOD = 70
GC_TIMING_RE = re.compile(r"\[LUAGC-T\] n=\d+ nblocks=\d+ mark=([\d.]+) sweep=([\d.]+) final=([\d.]+) ")


GC_HEAP_RE = re.compile(r"\[LUAGC-T\] n=\d+ nblocks=(\d+) mark=([\d.]+) sweep=([\d.]+) final=([\d.]+) ")
MASS_MARKER_RE = re.compile(r"\['type'\]\s*=\s*STRING\(\s*'Mass'\s*\)")


def mass_points(map_dir):
    """--load-trace: the mass points of the map in map_dir (its *_save.lua markers), or None."""
    if not map_dir or not os.path.isdir(map_dir):
        return None
    for name in os.listdir(map_dir):
        if name.lower().endswith("_save.lua"):
            try:
                with open(os.path.join(map_dir, name), encoding="latin1", errors="replace") as f:
                    return len(MASS_MARKER_RE.findall(f.read()))
            except OSError:
                return None
    return None


def write_series(game, folder):
    """--load-trace (issue #779): one gzipped JSON file per replay in folder, with every beat's time (us), the
    load trace's records (load every 10 beats, collections, dispatch times), each logged collection (heap
    blocks, mark, sweep and final ms) and the game's lobby settings. tools/simspeed reads it."""
    def lines(path):
        try:
            with open(path, encoding="latin1", errors="replace") as f:
                return f.read().splitlines()
        except OSError:
            return []
    series = {"id": game["item"]["id"], "players": game["item"]["players"], "map": game["info"]["map"],
              "m28": game["info"]["m28"], "game": game["info"].get("game") or {}, "mass": game.get("mass"),
              "cpu": cpu_model(), "beat_us": [], "load": [], "collections": [], "dispatch": [], "gc": []}
    for line in lines(game["ticks"]):
        try:
            series["beat_us"].append(float(line))
        except ValueError:
            pass
    for line in lines(game["load_trace"]):
        parts = line.split()
        if parts and parts[0] == "L" and len(parts) == 7:
            series["load"].append([int(v) for v in parts[1:]])
        elif parts and parts[0] == "C" and len(parts) == 4:
            series["collections"].append([int(v) for v in parts[1:]])
        elif parts and parts[0] == "D" and len(parts) in (4, 6):
            series["dispatch"].append([int(parts[1]), int(parts[2]), float(parts[3])] +
                                      ([int(parts[4]), int(parts[5])] if len(parts) == 6 else []))
    for line in lines(game["log"]):
        m = GC_HEAP_RE.search(line)
        if m:
            series["gc"].append([int(m.group(1))] + [float(v) for v in m.groups()[1:]])
    os.makedirs(folder, exist_ok=True)
    with gzip.open(os.path.join(folder, "%d.json.gz" % series["id"]), "wt", encoding="utf-8") as f:
        json.dump(series, f, separators=(",", ":"))


def sample_proc(pid, stats):
    """--perf: the process's CPU seconds, peak resident memory and page faults so far (Linux /proc)."""
    try:
        with open("/proc/%d/stat" % pid) as f:
            fields = f.read().rsplit(")", 1)[1].split()
        tick = os.sysconf("SC_CLK_TCK")
        stats.update(minflt=int(fields[7]), majflt=int(fields[9]), user_s=int(fields[11]) / tick,
                     sys_s=int(fields[12]) / tick)
        with open("/proc/%d/status" % pid) as f:
            for line in f:
                if line.startswith("VmHWM:"):
                    stats["peak_rss_mb"] = round(int(line.split()[1]) / 1024.0, 1)
    except (OSError, ValueError, IndexError):
        pass


def percentile(values, q):
    return values[min(len(values) - 1, int(q * len(values)))] if values else None


def cpu_model():
    """The runner's CPU model (GitHub's runners differ, so a run's times are compared per CPU)."""
    try:
        with open("/proc/cpuinfo", encoding="utf-8", errors="replace") as f:
            for line in f:
                if line.startswith("model name"):
                    return line.split(":", 1)[1].strip()
    except OSError:
        pass
    return None


def perf_summary(game):
    """--perf: beat-time statistics (ms) from headless --tick-times, collection beats apart, the logged
    collection times, and the process samples."""
    out = dict(game.get("proc_stats") or {})
    out["cpu"] = cpu_model()
    try:
        with open(game["ticks"]) as f:  # one beat per line, microseconds
            beats = [float(line) / 1000.0 for line in f if line.strip()]
    except (OSError, ValueError):
        beats = []
    if beats:
        ordered = sorted(beats)
        by_residue = {}
        for i, ms in enumerate(beats):
            by_residue.setdefault(i % GC_PERIOD, []).append(ms)
        gc_residue = max(by_residue, key=lambda r: sum(by_residue[r]) / len(by_residue[r]))
        other = sorted(ms for i, ms in enumerate(beats) if i % GC_PERIOD != gc_residue)
        quarter = len(beats) // 4 or 1
        out.update(beats=len(beats), sim_s=round(sum(beats) / 1000.0, 2),
                   mean_ms=round(sum(beats) / len(beats), 3),
                   **{k: round(percentile(ordered, q), 3) for k, q in
                      (("p50_ms", .5), ("p90_ms", .9), ("p95_ms", .95), ("p99_ms", .99), ("p999_ms", .999))},
                   max_ms=round(ordered[-1], 3), other_p50_ms=round(percentile(other, .5), 3),
                   other_p99_ms=round(percentile(other, .99), 3),
                   gc_beat_mean_ms=round(sum(by_residue[gc_residue]) / len(by_residue[gc_residue]), 3),
                   quarter_mean_ms=[round(sum(beats[q * quarter:(q + 1) * quarter]) / max(1, len(beats[q * quarter:(q + 1) * quarter])), 3)
                                    for q in range(4)])
    gc = []
    try:
        with open(game["log"], encoding="latin1", errors="replace") as f:
            for line in f:
                m = GC_TIMING_RE.search(line)
                if m:
                    gc.append(sum(float(v) for v in m.groups()))
    except OSError:
        pass
    if gc:
        ordered = sorted(gc)
        out.update(collections=len(gc), gc_s=round(sum(gc) / 1000.0, 3), gc_mean_ms=round(sum(gc) / len(gc), 3),
                   gc_p50_ms=round(percentile(ordered, .5), 3), gc_p99_ms=round(percentile(ordered, .99), 3),
                   gc_max_ms=round(ordered[-1], 3))
    return out or None


class Shard:
    stretch = None  # with --stretch, its Stretch

    def __init__(self, args, replays):
        self.args = args
        self.queue = list(replays)  # longest first (plan.py)
        if args.stretch:
            import stretch  # who plays whole games needs none of it

            self.stretch = stretch.Stretch(args)
        self.running = []
        self.results = []
        self.start = time.time()
        self.shown = self.start
        self.total = len(self.queue)
        self.deadline = self.start + args.minutes * 60
        with open(os.path.join(args.pack, "bin", "init_ci.lua"), encoding="utf-8") as f:
            self.init_text = f.read()
        if not PREFS_MOUNT_RE.search(self.init_text):
            raise SystemExit("init_ci.lua has no /preferences mount to point at a replay's own Game.prefs")
        self.retail_maps = os.path.join(args.pack, "fa", "maps")
        for sub in ("run", "dl", "maps", "m28"):
            os.makedirs(os.path.join(args.work, sub), exist_ok=True)
        os.makedirs(os.path.join(args.out, "logs"), exist_ok=True)

    def record(self, entry, game=None):
        entry = {k: v for k, v in entry.items() if v is not None}
        if self.stretch:
            entry["told"] = self.stretch.told(entry).replace('"', "'")
        self.results.append(entry)
        with open(os.path.join(self.args.out, STRETCHES if self.stretch else RESULTS), "a", encoding="utf-8") as f:
            f.write(json.dumps(entry) + "\n")
        if game and entry["verdict"] not in ("pass", "stretch"):
            for src, ext in ((game["out"], "out"), (game["log"], "log")):
                if os.path.isfile(src):
                    shutil.copyfile(src, os.path.join(self.args.out, "logs", "%d.%s" % (entry["id"], ext)))
            for dump in glob.glob(os.path.join(glob.escape(os.path.dirname(game["log"])), "desync_*.zip")):
                name = "%d.%s" % (entry["id"], os.path.basename(dump))
                shutil.copyfile(dump, os.path.join(self.args.out, "logs", name))
        if self.stretch:
            detail = entry["told"]
        elif "first_beat" in entry:
            detail = "beat %s" % entry["first_beat"]
        else:
            detail = speed(entry) or entry.get("why", "")
        print("%-8d %-11s %s" % (entry["id"], entry["verdict"], detail), flush=True)

    # ------------------------------------------------------------------------ preparing
    def replay_bytes(self, replay_id):
        cached = os.path.join(self.args.replays, "%d.fafreplay" % replay_id)
        if os.path.isfile(cached):
            return open(cached, "rb").read(), False
        path = os.path.join(self.args.work, "dl", "%d.fafreplay" % replay_id)
        if not os.path.isfile(path):
            fetch(REPLAY_URL % replay_id, path, self.args.delay)
        return open(path, "rb").read(), True

    def map_folder(self, folder):
        """None when the pack has the map in fa/maps (mounted at /maps; a local pack from make_pack.py
        build), else the map's folder: from the maps cache, or downloaded."""
        if find_folder(self.retail_maps, folder):
            return None
        # A cached folder without a scenario file came from a zip whose map was not at the top
        # (caches saved before 2026-10-30): fetched again.
        found = [f for f in (find_folder(self.args.maps, folder), find_folder(os.path.join(self.args.work, "maps"), folder))
                 if f and has_scenario(f)]
        if found:
            return found[0]
        zpath = os.path.join(self.args.work, "dl", folder + ".zip")
        fetch(map_url(folder), zpath, self.args.delay)
        return extract_map(zpath, os.path.join(self.args.work, "maps"), folder)

    def m28_folder(self, version):
        tag = "m28ai.v%04d" % version
        found = find_mod_info(os.path.join(self.args.m28, tag)) or find_mod_info(os.path.join(self.args.work, "m28", tag))
        if found:
            return found
        zpath = os.path.join(self.args.work, "dl", tag + ".zip")
        fetch(MOD_URL % tag, zpath, self.args.delay)
        shutil.unpack_archive(zpath, os.path.join(self.args.work, "m28", tag), "zip")
        return find_mod_info(os.path.join(self.args.work, "m28", tag))

    def prepare(self, item):
        """The replay's own folder: .scfareplay, a vault with its map and M28AI, an init file."""
        replay_id = item["id"]
        raw, downloaded = self.replay_bytes(replay_id)
        info, reason, data = check_replay(raw, self.args.game_version)
        if reason:
            return None, {"id": replay_id, "verdict": "unsupported", "why": reason}
        run = os.path.join(self.args.work, "run", str(replay_id))
        shutil.rmtree(run, ignore_errors=True)
        os.makedirs(os.path.join(run, "vault", "maps"))
        os.makedirs(os.path.join(run, "vault", "mods"))
        scfa = os.path.join(run, "replay.scfareplay")
        with open(scfa, "wb") as f:
            f.write(data)
        folder = self.map_folder(info["map"])
        if folder:
            link_tree(folder, os.path.join(run, "vault", "maps", info["map"]))
        mass = mass_points(folder or find_folder(self.retail_maps, info["map"])) if self.args.load_trace else None
        if info["m28"]:
            mod = self.m28_folder(info["m28"])
            if not mod:
                return None, {"id": replay_id, "verdict": "unsupported", "why": "M28AI v%d not found" % info["m28"]}
            link_tree(mod, os.path.join(run, "vault", "mods", "m28ai"))
        prefs = os.path.join(run, "prefs")
        os.makedirs(prefs)
        with open(os.path.join(prefs, "Game.prefs"), "w", encoding="utf-8", newline="\n") as f:
            f.write(MATCHMAKER_PREFS if info["matchmaker"] else GAME_PREFS % info["map"])
        init = os.path.join(self.args.pack, "bin", "init_%d.lua" % replay_id)
        vault = os.path.join(run, "vault").replace("\\", "/")
        text = VAULT_LINE_RE.sub(lambda m: "custom_vault_path = '%s'" % vault, self.init_text, count=1)
        text = PREFS_MOUNT_RE.sub(lambda m: "MountDirectory('%s', '/preferences')" % prefs.replace("\\", "/"), text, count=1)
        with open(init, "w", encoding="utf-8", newline="\n") as f:
            f.write(text)
        return {"item": item, "info": info, "run": run, "scfa": scfa, "init": init,
                "downloaded": downloaded, "mass": mass}, None

    # -------------------------------------------------------------------------- playing
    def launch(self, prepared):
        replay_id = prepared["item"]["id"]
        run = prepared["run"]
        game = dict(prepared)
        game.update({"out": os.path.join(run, "headless.out"), "log": os.path.join(run, "engine.log"),
                     "t0": time.time(), "pos": 0, "tick": -1, "ended": False, "over": False, "final": None,
                     "first_beat": None, "mismatches": 0, "live": [], "outvoted": set(), "recorded": None,
                     "notes": [], "oracle": None, "spy": None})
        minutes_left = max(1, int((self.deadline - time.time()) / 60) + 1)
        cmd = [self.args.headless, "--replay", prepared["scfa"], "/init", prepared["init"], "/nobugreport",
               "/nosound", "/log", game["log"], "--label", "r%d" % replay_id, "--timeout", str(minutes_left),
               "/simworkers", str(self.args.simworkers),
               *shlex.split(self.args.engine_args.replace("{id}", str(replay_id)))]
        if not self.args.perf:
            # The state of the last beats, kept in memory: a desync writes it to desync_*.zip next to the log, so one
            # that never comes back can still be compared with a good run (tools/cmd/desync-diff).
            cmd += ["/desyncdump"]
        if self.stretch:
            with open(prepared["scfa"], "rb") as f:
                cmd += self.stretch.begin(game, f.read())
        if self.args.oracle_check:
            cmd += ["--focus", "-1", "--oracle-check"]
        if self.args.spy_check:
            cmd += ["--view-bench", os.path.join(run, "views.bench"), "--lua-routing", "--spy"]
        env = None
        if self.args.perf:
            game["ticks"] = os.path.join(run, "beats.txt")
            game["proc_stats"] = {}
            game["rusage0"] = resource.getrusage(resource.RUSAGE_CHILDREN)  # one replay at a time: the delta is its own
            cmd += ["--tick-times", game["ticks"]]
            if self.args.load_trace:
                game["load_trace"] = os.path.join(run, "load.txt")
                cmd += ["--load-trace", game["load_trace"]]
            env = dict(os.environ, SCFA_LUAGC_TIMING="1")
        with open(game["out"], "wb") as out:
            game["proc"] = subprocess.Popen(
                cmd,
                cwd=run,
                stdout=out,
                stderr=subprocess.STDOUT,
                stdin=subprocess.DEVNULL,
                env=env,
                restore_signals=not self.stretch,
            )
        self.running.append(game)

    def read_output(self, game):
        if self.args.perf and game["proc"].poll() is None:
            sample_proc(game["proc"].pid, game["proc_stats"])
        try:
            with open(game["out"], encoding="latin1", errors="replace") as f:
                f.seek(game["pos"])
                chunk = f.read()
        except OSError:
            return
        if game["proc"].poll() is None:
            chunk = chunk[:chunk.rfind("\n") + 1]  # whole lines only while it writes
        game["pos"] += len(chunk.encode("latin1", errors="replace"))
        for line in chunk.splitlines():
            m = MISMATCH_RE.search(line)
            if m:
                self.note_mismatch(game, m)
                continue
            m = HL_PROGRESS_RE.search(line) or HL_ENDED_RE.search(line)
            if m:
                game["tick"] = max(game["tick"], int(m.group(1)))
                game["ended"] = game["ended"] or "GAME-ENDED" in line
            elif HL_LOADED_RE.search(line):
                game["tick"] = max(game["tick"], 0)
            elif (m := HL_SUMMARY_RE.search(line)):
                game["tick"] = max(game["tick"], int(m.group(1)))
                game["over"] = m.group(2) == "True"
            elif (m := HL_VERDICT_RE.search(line)):
                game["final"] = (m.group(1) == "True", m.group(2) == "True")
            elif (m := ORACLE_RE.search(line)):
                game["oracle"] = {"beats": int(m.group(1)), "differ": int(m.group(2)),
                                  "spatial_beats": int(m.group(3) or 0), "spatial_differ": int(m.group(4) or 0)}
            elif (m := SPY_RE.search(line)):
                game["spy"] = dict(zip(SPY_FIELDS, (int(v) for v in m.groups())))
            elif HL_TROUBLE_RE.search(line):
                game["notes"].append(line.strip()[:200])
            elif self.stretch:
                self.stretch.note(game, line)

    def note_mismatch(self, game, m):
        beat, sim, theirs, client = mismatch_fields(m)
        if client in game["outvoted"]:
            return  # desynced in the live game earlier; stays wrong for the rest of it
        if game["recorded"] is None:
            try:
                with open(game["scfa"], "rb") as f:
                    game["recorded"] = replay_checksums(f.read())
            except (OSError, ValueError, IndexError):
                game["recorded"] = {}
        if live_client_desync(game["recorded"], beat, sim, theirs):
            game["outvoted"].add(client)
            game["live"].append({"client": client, "beat": beat})
            return
        game["mismatches"] += 1
        if game["first_beat"] is None:
            game["first_beat"] = beat

    def verdict(self, game, timed_out):
        """parity.py HeadlessGame.poll, for a process that exited (or was stopped)."""
        if game["first_beat"] is not None:
            return "desync"
        if timed_out:  # the job's time ran out, not the replay's fault: a later run plays it
            game["notes"].append("stopped at the job's time limit at beat %d" % max(0, game["tick"]))
            return "not-run"
        if game["final"] is None or game["final"][1]:
            game["notes"].append("exit code %s%s" % (game["proc"].returncode, "" if game["final"] else ", no verdict"))
            return "crash"
        if self.args.oracle_check:
            oracle = game["oracle"]
            if oracle is None:
                game["notes"].append("no oracle summary")
                return "oracle"
            if oracle["differ"] or oracle["spatial_differ"]:
                return "oracle"
        if self.args.spy_check:
            spy = game["spy"]
            if spy is None:
                game["notes"].append("no spy summary")
                return "spy"
            if any(spy[field] for field in SPY_FAILING):
                return "spy"
        if self.stretch:
            return self.stretch.verdict(game)
        beats = game["info"].get("beats")
        if game["ended"] or game["over"] or (beats and game["tick"] >= beats - 2):
            return "pass"
        game["notes"].append("stopped at beat %d of %s" % (game["tick"], beats or "?"))
        return "incomplete"

    def finish(self, game, timed_out=False):
        if game["proc"].poll() is None:
            game["proc"].kill()
            game["proc"].wait()
        if self.args.perf:
            r0, r1 = game["rusage0"], resource.getrusage(resource.RUSAGE_CHILDREN)
            game["proc_stats"].update(user_s=round(r1.ru_utime - r0.ru_utime, 2), sys_s=round(r1.ru_stime - r0.ru_stime, 2),
                                      minflt=r1.ru_minflt - r0.ru_minflt, majflt=r1.ru_majflt - r0.ru_majflt)
        self.read_output(game)
        item = game["item"]
        verdict = self.verdict(game, timed_out)
        if self.stretch:
            self.stretch.end(game)
        self.record(
            {
                **(self.stretch.entry(game) if self.stretch else {}),
                "id": item["id"],
                "verdict": verdict,
                "first_beat": game["first_beat"],
                "mismatches": game["mismatches"] or None,
                "live_desyncs": game["live"] or None,
                "last_beat": game["tick"],
                "length": game["info"].get("beats"),
                "ended": game["ended"],
                "game_s": game["tick"] / 10.0 if game["tick"] > 0 else None,  # 10 beats a game second
                "game_over": game["over"],
                "players": item["players"],
                "map": game["info"]["map"],
                "m28": game["info"]["m28"],
                "wall_s": round(time.time() - game["t0"], 1),
                "est_s": item["est"],
                "downloaded": game["downloaded"] or None,
                "notes": game["notes"] or None,
                "oracle": game["oracle"],
                "spy": game["spy"],
                "perf": perf_summary(game) if self.args.perf else None,
            },
            game,
        )
        if self.args.perf and self.args.load_trace and verdict == "pass":
            write_series(game, os.path.join(self.args.out, "series"))
        self.running.remove(game)
        os.remove(game["init"])
        shutil.rmtree(game["run"], ignore_errors=True)

    def progress(self):
        """The shard (replays done, game time played of all, the speedup all slots give together,
        time left) and each running replay (beat, share done, game and wall time, speedup, time
        left). Game time is beats / 10; speedup is game time over wall time."""
        now = self.shown = time.time()
        played = sum(r.get("game_s") or 0 for r in self.results)
        last = (self.stretch and self.stretch.last) or sys.maxsize  # of a stretch, the beats up to its end
        left = sum(min(item["ticks"], last) for item in self.queue) / 10.0
        planned = sum(item["est"] for item in self.queue)  # the plan's wall seconds, for before any beat
        rows = []
        slowest = 0.0  # the job lasts at least as long as its slowest running replay
        for game in self.running:
            start = game.get("start", 0)
            beats = min(game["info"].get("beats") or game["item"]["ticks"], last) - start
            game_s, total_s, wall = max(0, game["tick"] - start) / 10.0, max(1, beats) / 10.0, now - game["t0"]
            played += game_s
            left += max(0.0, total_s - game_s)
            rate = game_s / wall if wall > 0 else 0.0
            if rate > 0:  # measured once the replay has played beats
                eta, how = (total_s - game_s) / rate, ""
            else:  # still loading: what the plan estimated, less the time it has had
                eta, how = max(0.0, game["item"]["est"] - wall), " (planned)"
            planned += eta
            slowest = max(slowest, eta)
            rows.append("  %-8d beat %d/%d (%d%%), game %s of %s, wall %s, x%.1f, about %s left%s"
                        % (game["item"]["id"], game_s * 10, beats, 100 * game_s / total_s if total_s else 0,
                           clock(game_s), clock(total_s), clock(wall), rate, clock(eta), how))
        wall = now - self.start
        rate = played / wall if wall > 0 else 0.0
        if rate > 0:
            eta, how = max(left / rate, slowest), ""
        else:
            eta, how = max(planned / max(1, self.args.slots), slowest), " (planned)"
        print("[%s] %d/%d replays done, %d playing, %d waiting; game %s of %s played (%d%%), x%.1f over all slots, "
              "about %s left%s" % (clock(wall), len(self.results), self.total, len(self.running), len(self.queue),
                                   clock(played), clock(played + left), 100 * played / (played + left) if played + left else 0,
                                   rate, clock(eta), how), flush=True)
        for row in rows:
            print(row, flush=True)

    def factor(self):
        """Measured wall time over the plan's estimate, from the replays this job finished (1.25
        until three have: run 41025691648's shard 3 measured 1.17 to 1.34)."""
        done = [r for r in self.results if r["verdict"] == "pass" and r.get("est_s") and r.get("wall_s")]
        if len(done) < 3:
            return 1.25
        return sum(r["wall_s"] for r in done) / sum(r["est_s"] for r in done)

    def next_fitting(self):
        """The longest replay whose estimate, corrected by what this job measured, still ends
        before the deadline."""
        left = self.deadline - time.time()
        factor = self.factor()
        for n, item in enumerate(self.queue):
            if item["est"] * factor <= left * 0.95:
                return self.queue.pop(n)
        return None

    def probe(self):
        """--load-trace: the sim-speed probe (tools/simspeed/mkprobe.py) played PROBE_RUNS times before the replays,
        alone, so each job's CPU has a probe curve next to its replays' series (issue #779). Writes
        <out>/probe/<n>.lt and .log and <out>/probe/cpu.txt."""
        # The CI pack has no stock map files: FAF serves Hanna Oasis as a vault map, the same .scmap and save. The probe's
        # scenario loads them from /maps/scmp_028, so a downloaded copy goes into the probe's vault under that name.
        in_pack = find_folder(self.retail_maps, "SCMP_028")
        stock = in_pack or self.map_folder("scmp_028")
        out = os.path.abspath(os.path.join(self.args.out, "probe"))  # headless runs in `work`
        work = os.path.join(self.args.work, "probe")
        os.makedirs(out, exist_ok=True)
        os.makedirs(os.path.join(work, "prefs"), exist_ok=True)
        mkprobe = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "simspeed", "mkprobe.py")
        scfa = os.path.join(work, "probe.scfareplay")
        subprocess.run([sys.executable, mkprobe, scfa, "--vault", os.path.join(work, "vault"), "--stock", stock],
                       check=True, stdout=subprocess.DEVNULL)
        if not in_pack:
            link_tree(stock, os.path.join(work, "vault", "maps", "scmp_028"))
        with open(os.path.join(work, "prefs", "Game.prefs"), "w", encoding="utf-8", newline="\n") as f:
            f.write(GAME_PREFS % "simprobe")
        init = os.path.join(self.args.pack, "bin", "init_probe.lua")
        text = VAULT_LINE_RE.sub(lambda m: "custom_vault_path = '%s'" % os.path.join(work, "vault").replace("\\", "/"),
                                 self.init_text, count=1)
        text = PREFS_MOUNT_RE.sub(lambda m: "MountDirectory('%s', '/preferences')"
                                  % os.path.join(work, "prefs").replace("\\", "/"), text, count=1)
        with open(init, "w", encoding="utf-8", newline="\n") as f:
            f.write(text)
        with open(os.path.join(out, "cpu.txt"), "w", encoding="utf-8") as f:
            f.write("%s\n" % cpu_model())
        env = dict(os.environ, SCFA_LUAGC_TIMING="1")
        for n in range(1, PROBE_RUNS + 1):
            base = os.path.join(out, str(n))
            cmd = [self.args.headless, "--replay", scfa, "/init", init, "/nobugreport", "/nosound", "/log", base + ".log",
                   "--label", "probe%d" % n, "--timeout", "10", "/simworkers", str(self.args.simworkers),
                   "--load-trace", base + ".lt"]
            t0 = time.time()
            with open(base + ".out", "wb") as f:
                rc = subprocess.run(cmd, cwd=work, stdout=f, stderr=subprocess.STDOUT, stdin=subprocess.DEVNULL,
                                    env=env).returncode
            print("probe %d: exit %d in %.0f s" % (n, rc, time.time() - t0), flush=True)
        os.remove(init)

    def name_points(self):
        """Writes a line `<replay> <digest>` for every replay that can be played, and plays none."""
        lines = []
        for item in self.queue:
            try:
                prepared, _ = self.prepare(item)
            except (OSError, ValueError, LookupError, RuntimeError, zipfile.BadZipFile) as exc:
                print("%s: %s" % (item["id"], str(exc)[:120]), flush=True)  # `run` meets it again and records it
                continue
            if prepared:
                lines.append("%d %s\n" % (item["id"], self.stretch.digest(prepared, self.init_text)))
                os.remove(prepared["init"])
                shutil.rmtree(prepared["run"], ignore_errors=True)
        os.makedirs(self.args.points, exist_ok=True)
        with open(os.path.join(self.args.points, "names.txt"), "w", encoding="utf-8", newline="\n") as f:
            f.writelines(lines)

    def run(self):
        if self.args.perf and self.args.load_trace:
            try:
                self.probe()
            except Exception as exc:  # the probe is extra: a failure never costs the replays
                print("probe: %s: %s" % (type(exc).__name__, exc), flush=True)
        while self.queue or self.running:
            while len(self.running) < self.args.slots and self.queue:
                item = self.next_fitting()
                if item is None:
                    for rest in self.queue:
                        self.record({"id": rest["id"], "verdict": "not-run", "why": "no time left in the job",
                                     "est_s": rest["est"]})
                    self.queue = []
                    break
                try:
                    prepared, result = self.prepare(item)
                except Exception as exc:
                    self.record({"id": item["id"], "verdict": "error", "why": "prepare: %s" % str(exc)[:120]})
                    continue
                if result:
                    self.record(result)
                    continue
                self.launch(prepared)
            for game in list(self.running):
                self.read_output(game)
                if game["first_beat"] is not None or game["proc"].poll() is not None:
                    self.finish(game)
                elif time.time() > self.deadline:
                    self.finish(game, timed_out=True)
            if self.running and time.time() - self.shown >= PROGRESS_S:
                self.progress()
            time.sleep(1.0)
        counts = {}
        for r in self.results:
            counts[r["verdict"]] = counts.get(r["verdict"], 0) + 1
        print("shard done in %.0f min: %s" % ((time.time() - self.start) / 60, counts), flush=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--plan", required=True)
    parser.add_argument("--shard", type=int, required=True)
    parser.add_argument("--headless", required=True)
    parser.add_argument("--pack", required=True, help="the base pack (bin/init_ci.lua, gamedata, fa/)")
    parser.add_argument("--replays", required=True, help="the bucket's replay cache")
    parser.add_argument("--maps", required=True, help="the cached maps")
    parser.add_argument("--m28", required=True, help="the cached M28AI versions")
    parser.add_argument("--work", required=True)
    parser.add_argument("--out", required=True)
    parser.add_argument("--minutes", type=float, default=300, help="time to play in; nothing starts that would not end by then")
    parser.add_argument("--slots", type=int, default=os.cpu_count() or 1)
    parser.add_argument("--simworkers", type=int, default=1)
    parser.add_argument(
        "--engine-args",
        default="",
        help="more engine switches for every replay, e.g. \"/con sim_ParallelPose=0\" (docs/reference/SWITCHES.md); "
        "{id} becomes the replay's id, e.g. \"--focus 0 --bot-obs /out/{id}_0.jsonl\"",
    )
    parser.add_argument("--game-version", type=int, default=3841)
    parser.add_argument("--oracle-check", action="store_true",
                        help="play unfocused with headless --oracle-check; a difference is the verdict oracle")
    parser.add_argument("--spy-check", action="store_true",
                        help="play through the view bench with Lua routing and the spy; a key or id outside its "
                             "audience, a raw renumbered id, an undecoded view or a guard flag is the verdict spy")
    parser.add_argument("--stretch", metavar="FROM:TO", help="only these beats: a search, not a proof (stretch.py)")
    parser.add_argument(
        "--points",
        metavar="DIR",
        help="with --stretch: the saved points to start from, DIR/<id>/, and those that this run saves, DIR/<id>/new/",
    )
    parser.add_argument(
        "--points-fetched",
        type=int,
        default=0,
        metavar="BYTES",
        help="with --stretch: what was written to bring --points",
    )
    parser.add_argument(
        "--points-largest",
        metavar="BYTES",
        type=int,
        default=0,
        help="with --stretch: the largest saved point that is known, packed",
    )
    parser.add_argument(
        "--points-share",
        metavar="PERCENT",
        type=int,
        help="with --stretch: of the free disk, what the points may write (cmake/settings/points.cmake)",
    )
    parser.add_argument(
        "--name-points",
        action="store_true",
        help="with --stretch: play nothing, write DIR/names.txt: each replay and the digest of all that "
        "decides what its points hold",
    )
    parser.add_argument("--delay", type=float, default=1.0, help="seconds between requests to FAF")
    parser.add_argument("--load-trace", action="store_true",
                        help="with --perf: headless --load-trace too, and each passing replay's series in <out>/series "
                             "(issue #779, tools/simspeed)")
    parser.add_argument("--perf", action="store_true",
                        help="one replay at a time, timed: each result gets `perf` (beat times, collections, CPU, memory)")
    args = parser.parse_args()
    args.pack = os.path.abspath(args.pack)
    args.work = os.path.abspath(args.work)
    args.headless = os.path.abspath(args.headless)
    if bool(args.stretch) != bool(args.points) or (args.name_points and not args.stretch):
        raise SystemExit("--stretch and --points go together, and --name-points with them")
    if args.stretch and args.points_share is None and not args.name_points:
        raise SystemExit("--stretch needs --points-share")
    if args.stretch and (args.perf or args.oracle_check or args.spy_check):
        raise SystemExit("--stretch compares checksums only: not with --perf, --oracle-check or --spy-check")
    if args.load_trace and not args.perf:
        raise SystemExit("--load-trace goes with --perf")
    if args.perf:
        if args.oracle_check or args.spy_check:
            raise SystemExit("--perf times plain replays: not with --oracle-check or --spy-check")
        if resource is None:
            raise SystemExit("--perf reads Linux process accounting (resource, /proc)")
        args.slots = 1  # a timed replay shares the runner with nothing else
    with open(args.plan, encoding="utf-8") as f:
        plan = json.load(f)
    shard = next(s for s in plan["shards"] if s["shard"] == args.shard)
    print("shard %d: %d replays, %d slots, %.0f min" % (args.shard, len(shard["replays"]), args.slots, args.minutes),
          flush=True)
    games = Shard(args, shard["replays"])
    if args.name_points:
        games.name_points()
    else:
        games.run()
        if games.stretch:
            with open(os.path.join(args.points, "said.txt"), "w", encoding="utf-8", newline="\n") as f:
                f.write(games.stretch.report() + "\n")
    return 0


if __name__ == "__main__":
    sys.exit(main())
