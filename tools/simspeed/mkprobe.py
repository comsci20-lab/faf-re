"""mkprobe.py: writes the sim-speed probe replay of issue #779 for headless.

usage: mkprobe.py <out.scfareplay> [--vault <dir> [--stock <SCMP_028 folder>]] [--root /maps/simprobe] [--steps 500,1500,3000,5000,8000]
                  [--settle 30] [--measure 80] [--forced 2] [--mix 60,15,25] [--chunk 500] [--seed 779]

The replay holds no commands. Two armies on Hanna Oasis (the stock SCMP_028 map), one command source that sends
nothing, the probe's settings in the header's game options and enough single-beat advances for the whole schedule.
The map script data/scfa/maps/scfa_probe/scfa_probe_script.lua orders everything and logs 'PROBE ' lines; probe.py
reads them. --vault copies the map's Lua files to <dir>/maps/simprobe, which headless mounts as /maps/simprobe when
<dir> is a vault it loads and the folder also holds the stock map and save as scfa_probe.scmap and scfa_probe_save.lua
(README.md, "The probe"). The replay records no checksums: the probe measures time, not parity.
"""
import argparse
import os
import shutil
import struct

HERE = os.path.dirname(os.path.abspath(__file__))
MAP_FOLDER = os.path.join(HERE, "..", "..", "data", "scfa", "maps", "scfa_probe")
STOCK = "/maps/scmp_028/scmp_028"


def lua(value):
    """The engine's Lua serialization of a header value (tools/replay-parity/replayfile.lua_value reads it back)."""
    if isinstance(value, bool):
        return b"\x03" + (b"\x01" if value else b"\x00")
    if isinstance(value, (int, float)):
        return b"\x00" + struct.pack("<f", float(value))
    if isinstance(value, str):
        return b"\x01" + value.encode("latin1") + b"\x00"
    if value is None:
        return b"\x02"
    if isinstance(value, dict):
        out = b"\x04"
        for k, v in value.items():
            out += lua(k) + lua(v)
        return out + b"\x05"
    raise TypeError(type(value))


def sized(value):
    blob = lua(value)
    return struct.pack("<i", len(blob)) + blob


def schedule_ticks(steps, settle, measure, forced, chunk):
    """An upper bound on the ticks the script needs: start, the baseline, then per step its spawning, settling and
    measuring, plus margin. Spawning yields one tick per chunk units."""
    ticks = 5 + measure + 2
    placed = 0
    for target in steps:
        add = max(0, target - placed)
        placed = max(placed, target)
        ticks += add // max(1, chunk) + 2 + settle + measure + 2
    return ticks + 40


def scenario_info(root, options):
    return {
        "name": "scfa sim-speed probe",
        "description": "Sim-speed probe workload: units added in steps, ordered by the map script.",
        "type": "skirmish",
        "starts": True,
        "preview": "",
        "size": {1: 2048, 2: 2048},
        "map": STOCK + ".scmap",
        "save": STOCK + "_save.lua",
        "script": root + "/scfa_probe_script.lua",
        "norushradius": 0.0,
        "Configurations": {"standard": {"teams": {1: {"name": "FFA", "armies": {1: "ARMY_1", 2: "ARMY_2"}}},
                                        "customprops": {}}},
        "Options": options,
    }


def army(index):
    return {
        "ArmyName": "ARMY_%d" % index, "PlayerName": "Probe%d" % index, "Human": True, "Civilian": False,
        "OwnerID": "1", "Faction": float(index), "Team": float(index + 1), "StartSpot": float(index),
        "PlayerColor": float(index), "ArmyColor": float(index), "MEAN": 1500.0, "DEV": 500.0, "PL": 0.0, "NG": 0.0,
        "DIV": "", "SUBDIV": "", "PlayerClan": "",
    }


def message(kind, payload):
    return struct.pack("<BH", kind, 3 + len(payload)) + payload


def build(args):
    steps = [int(x) for x in args.steps.split(",") if x.strip()]
    options = {
        "ScenarioFile": args.root + "/scfa_probe_scenario.lua", "Victory": "sandbox", "UnitCap": "1000",
        "Share": "FullShare", "GameSpeed": "normal", "FogOfWar": "explored", "CheatsEnabled": "false",
        "CivilianAlliance": "enemy", "Timeouts": "3", "NoRushOption": "Off", "PrebuiltUnits": "Off",
        "RevealCivilians": "Yes", "TeamSpawn": "fixed", "TeamLock": "locked", "Score": "no", "Unranked": "Yes",
        "ProbeSteps": ",".join(str(s) for s in steps), "ProbeSettle": str(args.settle),
        "ProbeMeasure": str(args.measure), "ProbeForced": str(args.forced), "ProbeMix": args.mix,
        "ProbeChunk": str(args.chunk),
    }
    beats = args.beats or schedule_ticks(steps, args.settle, args.measure, args.forced, args.chunk)
    out = args.version.encode("latin1") + b"\x00" + b"\r\n\x00" + b"Replay v1.9\r\n"
    out += (STOCK + ".scmap").encode("latin1") + b"\x00" + b"\r\n\x1a\x00"  # as the game writes it
    out += sized({})                                    # sim mods
    out += sized(scenario_info(args.root, options))
    out += b"\x01" + b"Probe\x00" + struct.pack("<i", 3)  # one command source: name, timeouts
    out += b"\x00" + b"\x02"                            # cheats off, two armies
    for index in (1, 2):
        out += sized(army(index)) + b"\x00\xff"         # owned by command source 0
    out += struct.pack("<I", args.seed)
    out += message(1, b"\x00")                          # CMDST_SetCommandSource 0
    for _ in range(beats):
        out += message(0, struct.pack("<i", 1))         # CMDST_Advance 1
    return out, beats


def copy_map(vault, stock=None):
    """The probe's map folder in a vault: its Lua files, and with stock (the SCMP_028 map folder) the map and save
    under the folder's own names, which a vault folder needs to be mounted."""
    dest = os.path.join(vault, "maps", "simprobe")
    os.makedirs(dest, exist_ok=True)
    for name in sorted(os.listdir(MAP_FOLDER)):
        if name.endswith(".lua"):
            shutil.copyfile(os.path.join(MAP_FOLDER, name), os.path.join(dest, name))
    if stock:
        names = {n.lower(): n for n in os.listdir(stock)}
        shutil.copyfile(os.path.join(stock, names["scmp_028.scmap"]), os.path.join(dest, "scfa_probe.scmap"))
        shutil.copyfile(os.path.join(stock, names["scmp_028_save.lua"]), os.path.join(dest, "scfa_probe_save.lua"))
    return dest


def main():
    p = argparse.ArgumentParser()
    p.add_argument("out")
    p.add_argument("--vault")
    p.add_argument("--stock", help="the stock SCMP_028 map folder, copied into the vault folder with --vault")
    p.add_argument("--root", default="/maps/simprobe")
    p.add_argument("--steps", default="500,1500,3000,5000,8000")
    p.add_argument("--settle", type=int, default=30)
    p.add_argument("--measure", type=int, default=80)
    p.add_argument("--forced", type=int, default=2)
    p.add_argument("--mix", default="60,15,25")
    p.add_argument("--chunk", type=int, default=500)
    p.add_argument("--beats", type=int, default=0)
    p.add_argument("--seed", type=int, default=779)
    p.add_argument("--version", default="Supreme Commander v1.50.3841")
    args = p.parse_args()
    data, beats = build(args)
    with open(args.out, "wb") as f:
        f.write(data)
    if args.vault:
        print("map folder", copy_map(args.vault, args.stock))
    print("wrote", args.out, beats, "beats, steps", args.steps)


if __name__ == "__main__":
    main()
