"""Replay files and headless output, shared by the parity runner (parity.py, Windows) and the
CI parity tools (tools/parity-data, Linux): .fafreplay decoding, the replay header and command
stream, the checksums the live clients recorded, and the lines headless prints.
"""
import json
import os
import re
import shutil
import struct
import zipfile

def has_scenario(path):
    """Whether path is a map folder: the engine skips one without a <name>_scenario.lua in it."""
    try:
        return any(n.lower().endswith("_scenario.lua") for n in os.listdir(path))
    except OSError:
        return False


def extract_map(zip_path, maps_dir, folder):
    """A map zip into maps_dir/<folder>: the zip's folder holding the scenario file, renamed to the
    replay's name for it. The names may differ in case alone (FAF's retail maps are SCMP_015/, the
    replay says scmp_015), and the folder need not be at the top (FAF's scmp_001 zip has
    SC/Supreme Commander - Forged Alliance/maps/SCMP_001/)."""
    raw = os.path.join(maps_dir, ".unzip-" + folder)
    shutil.rmtree(raw, ignore_errors=True)
    with zipfile.ZipFile(zip_path) as z:
        z.extractall(raw)
    found = [d for d, _, _ in os.walk(raw) if has_scenario(d)]
    named = [d for d in found if os.path.basename(d).lower() == folder.lower()]
    if len(named) != 1 and len(found) != 1:
        shutil.rmtree(raw, ignore_errors=True)
        raise ValueError("no one map folder %s in the map zip (%d with a scenario file)" % (folder, len(found)))
    path = os.path.join(maps_dir, folder)
    shutil.rmtree(path, ignore_errors=True)
    os.replace((named or found)[0], path)
    shutil.rmtree(raw, ignore_errors=True)
    return path


def zstd_decompress(blob):
    """Imported on first use, so the tools that never meet a zstd replay run on any Python."""
    try:
        from compression import zstd  # Python 3.14+
        return zstd.decompress(blob)
    except ImportError:  # older Pythons with the zstandard package
        import zstandard
        return zstandard.ZstdDecompressor().decompressobj().decompress(blob)


def decode_fafreplay(raw):
    """.fafreplay = one JSON header line, then base64(BE length + zlib) or a raw zstd frame."""
    import base64
    import zlib
    newline = raw.index(b"\n")
    header = json.loads(raw[:newline])
    body = raw[newline + 1:]
    if header.get("compression") == "zstd" or body[:4] == b"\x28\xb5\x2f\xfd":
        return header, zstd_decompress(body)
    blob = base64.b64decode(body)
    data = zlib.decompress(blob[4:])
    if len(data) != struct.unpack(">I", blob[:4])[0]:
        raise ValueError("zlib body length mismatch")
    return header, data


def header_summary(header):
    versions = [v for v in (header.get("featured_mod_versions") or {}).values() if isinstance(v, int)]
    minutes = None
    if header.get("game_end") and header.get("launched_at"):
        minutes = round((header["game_end"] - header["launched_at"]) / 60.0, 1)
    return {
        "version": max(versions) if versions else None,
        "mod": header.get("featured_mod"),
        "players": header.get("num_players"),
        "minutes": minutes,
        "complete": header.get("complete"),
    }


def lua_value(buf, pos):
    """One value of the engine's Lua serialization (replay header tables)."""
    kind = buf[pos]
    pos += 1
    if kind == 0:
        return struct.unpack_from("<f", buf, pos)[0], pos + 4
    if kind == 1:
        end = buf.index(0, pos)
        return buf[pos:end].decode("latin1"), end + 1
    if kind == 2:
        return None, pos
    if kind == 3:
        return buf[pos] != 0, pos + 1
    if kind == 4:
        table = {}
        while buf[pos] != 5:
            key, pos = lua_value(buf, pos)
            value, pos = lua_value(buf, pos)
            table[key] = value
        return table, pos + 1
    raise ValueError("unknown Lua value tag %d at %d" % (kind, pos - 1))


def replay_header(data):
    """Reads the header as VCR_SetupReplaySession does: the command source (client) names, the armies' tables (None
    where one can't be read) and the offset where the command stream starts."""
    def cstring(pos):
        return data.index(0, pos) + 1

    pos = cstring(cstring(0)) + 13              # engine version, "\r\n", "Replay v1.9\r\n"
    pos = cstring(cstring(pos))                  # map path, "\r\n\x1a"
    for _ in range(2):                           # sim mods, scenario info
        pos += 4 + struct.unpack_from("<i", data, pos)[0]
    sources = data[pos]
    pos += 1
    names = []
    for _ in range(sources):
        end = cstring(pos)
        names.append(data[pos : end - 1].decode("latin1"))
        pos = end + 4  # name, timeouts
    count = data[pos + 1]  # after the cheats flag
    pos += 2
    armies = []
    for _ in range(count):
        try:
            armies.append(lua_value(data, pos + 4)[0])
        except (ValueError, IndexError, struct.error):
            armies.append(None)
        pos += 4 + struct.unpack_from("<i", data, pos)[0]
        pos = data.index(0xFF, pos) + 1  # unit sources, 0xFF-terminated
    return names, armies, pos + 4  # random seed


def replay_stream(data):
    """The command source (client) names and the offset where the command stream starts."""
    names, _, pos = replay_header(data)
    return names, pos


def replay_armies(data):
    """The armies' tables of the header, civilians included."""
    return replay_header(data)[1]


def stream_messages(data, pos):
    """Command stream messages: [type u8][total size u16 LE][payload], as (type, payload)."""
    while pos + 3 <= len(data):
        size = data[pos + 1] | data[pos + 2] << 8
        if size < 3:
            raise ValueError("bad message size at %d" % pos)
        yield data[pos], data[pos + 3:pos + size]
        pos += size
    if pos != len(data):
        raise ValueError("command stream ends mid-message")


def replay_beats(data):
    """Game length in beats (10 per game second): the sum of the CMDST_Advance beat counts."""
    _, pos = replay_stream(data)
    return sum(struct.unpack_from("<i", body)[0] for kind, body in stream_messages(data, pos) if kind == 0)


def replay_checksums(data):
    """Every checksum the live clients recorded: {beat: {md5 hex: [client names]}}.
    CMDST_SetCommandSource (1) names the sender, CMDST_VerifyChecksum (3) carries MD5 + beat."""
    names, pos = replay_stream(data)
    source = None
    beats = {}
    for kind, body in stream_messages(data, pos):
        if kind == 1:
            source = body[0]
        elif kind == 3:
            beat = struct.unpack_from("<i", body, 16)[0]
            name = names[source] if source is not None and source < len(names) else str(source)
            beats.setdefault(beat, {}).setdefault(body[:16].hex(), []).append(name)
    return beats


def cut_replay(data, beats):
    """The .scfareplay of the game's first `beats` beats: whole messages up to the one that brings it there."""
    _, start = replay_stream(data)
    now, pos = 0, start
    for kind, body in stream_messages(data, start):
        pos += 3 + len(body)
        if kind == 0:
            now += struct.unpack_from("<i", body)[0]
            if now >= beats:
                return data[:pos]
    raise ValueError("the recording has %d beats, not %d" % (now, beats))


def replay_body_info(data):
    """Engine version string, map folder and sim mods of a decoded .scfareplay body."""
    version = data[:data.index(b"\0")].decode("latin1")
    m = re.search(rb"Replay v[\d.]+\r\n([^\0]*)\0", data[:8192])
    if not m:
        raise ValueError("no replay map line")
    scmap = m.group(1).decode("latin1")
    folder = re.match(r"/maps/([^/]+)/", scmap, re.I)
    pos = m.end()
    if data[pos:pos + 4] != b"\r\n\x1a\0":
        raise ValueError("unexpected bytes after the map line")
    size = struct.unpack_from("<i", data, pos + 4)[0]
    mods, _ = lua_value(data, pos + 8)
    if not isinstance(mods, dict):
        raise ValueError("sim mod table missing (%d bytes)" % size)
    mod_list = [{"name": str(v.get("name")), "uid": str(v.get("uid")), "version": v.get("version")}
                for v in mods.values() if isinstance(v, dict)]
    scenario = scenario_table(data, pos + 8 + size)
    return {
        "version": version,
        "scmap": scmap,
        "map": folder.group(1).lower() if folder else None,
        "mods": mod_list,
        "matchmaker": started_by_matchmaker(data, pos + 8 + size),
        "game": dict(game_options(scenario), **army_counts(data)),
    }


def scenario_table(data, pos):
    """The scenario table the lobby wrote at pos (after the sim mods), or {} when it can't be read."""
    try:
        scenario, _ = lua_value(data, pos + 4)
    except (ValueError, IndexError, struct.error):
        return {}
    return scenario if isinstance(scenario, dict) else {}


def game_options(scenario):
    """What the sim-speed prediction buckets games by (issue #779): the unit cap per army (None when the
    lobby didn't set it: the sim then uses 500) and the map size in game units."""
    options = scenario.get("Options") if isinstance(scenario.get("Options"), dict) else {}
    size = scenario.get("size")
    cap = options.get("UnitCap")
    try:
        cap = int(float(cap)) if isinstance(cap, (str, int, float)) and not isinstance(cap, bool) else None
    except (ValueError, OverflowError):
        cap = None
    if isinstance(size, dict):
        size = [size.get(1), size.get(2)] if 1 in size else list(size.values())[:2]
    return {"unit_cap": cap, "map_size": size if isinstance(size, list) else None}


def army_counts(data):
    """The armies the replay's header lists, civilians left out: how many there are and how many an AI plays (the
    game's own AIs too, which no sim mod gives away), as the lobby counts them. Empty when they can't be read."""
    try:
        tables = replay_armies(data)
    except (ValueError, IndexError, struct.error):
        return {}
    if not all(isinstance(a, dict) for a in tables):
        return {}
    armies = [a for a in tables if not a.get("Civilian")]
    return {"armies": len(armies), "ai_armies": sum(1 for a in armies if not a.get("Human"))}


def started_by_matchmaker(data, pos):
    """Whether the matchmaker's lobby started the game, from the scenario table at pos (after the
    sim mods): only it sets GameOptions.Divisions (AutolobbyController.lua, 3835 and 3840), and the
    custom lobby (lobby.lua) never does. A table that can't be read counts as the custom lobby's."""
    try:
        scenario, _ = lua_value(data, pos + 4)
    except (ValueError, IndexError, struct.error):
        return False
    options = scenario.get("Options") if isinstance(scenario, dict) else None
    return isinstance(options, dict) and "Divisions" in options


def live_client_desync(recorded, beat, sim, theirs):
    """True when a mismatch is the live game's, not ours: at that beat the live players recorded
    different checksums and the sim's equals one of them exactly, so it played as a real client did
    and no build can match both sides (26946725: nine clients and the sim on one checksum at beat
    6700, Paulosan alone on another; run 41660446996: most of its desyncs, one against one). The
    sim's side may be the smaller one: a player who leaves can split the rest (28083432: emi_nem
    left at 7900, at 7950 three players on one checksum and two on the sim's, which the sim then
    equals at all 107 split beats to the end). The client that differs is not checked again; the
    sim's side still is, so a sim that leaves it later is a desync. `recorded` is
    replay_checksums() of the replay."""
    return theirs != sim and len(recorded.get(beat, {}).get(sim, [])) > 0


# A recorded checksum that differs from the sim's: our engine's wording (src/moho/sim/SimChecksumMessage.h)
# or the original game's, which the parity runner's reference exe and older logs still write.
MISMATCH_RE = re.compile(r"(?:Beat (\d+) checksum does not match|Checksum for beat (\d+) mismatched): "
                         r"(?P<sim>[0-9a-f]{32}) \(sim\) != (?P<theirs>[0-9a-f]{32}) \((?P<client>.*)\)\.")


def mismatch_fields(m):
    """(beat, sim md5, recorded md5, client) of a MISMATCH_RE match, whichever wording it was."""
    return int(m.group(1) or m.group(2)), m.group("sim"), m.group("theirs"), m.group("client")

# headless_x64.exe's output (src/headless/ReplayRunner.cpp, HeadlessMain.cpp), every line
# prefixed with "[<label>] ".
HL_LOADED_RE = re.compile(r"\] loaded in [\d.]+s")
HL_PROGRESS_RE = re.compile(r"\] beat (-?\d+) game time \d+:\d+:\d+ after")
HL_ENDED_RE = re.compile(r"\] GAME-ENDED beat (-?\d+)")
HL_SUMMARY_RE = re.compile(r"\] beats=\d+ last-beat=(-?\d+) game-over=(\w+)")
HL_VERDICT_RE = re.compile(r"\] VERDICT ended=(\w+) .*crash=(\w+)")
HL_TROUBLE_RE = re.compile(r"\] (?:FATAL|CRASH|ERROR) ")
