"""Reads recorded games for the scripts of tools/neural-bot and tools/simspeed: the .fafreplay file, the head of a
game and its length. What plays recorded games is C++ (tools/replays), which has a reader of its own.
"""
import json
import re
import struct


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
