#!/usr/bin/env python3
"""Writes the lab's match files (tools/netcompare/lab.py), the format `server --match` and `headless --live-match` read.

Every match is Seton's Clutch (8 start spots), sandbox victory so a game runs its whole length, seed 5151. Human seats
are the measured players (uids 1001...); the other spots, if any, are AIs, so the sim has fights to run.

    match-2p.lua   2 players (one a team) and 6 AIs, 3 a team
    match-4p.lua   4 players (two a team) and 4 AIs: the 4v4 of docs/measurements/SERVER_NETWORK_MEASUREMENTS.md
    match-8p.lua   8 players (four a team), no AI
"""

import os
import sys

HEAD = '''-- %s: written by tools/netcompare/matches.py.
MatchSeed = 5151
MatchTokens = { %s }
MatchConfig = {
  GameMods = {},
  Observers = {},
  GameOptions = {
    ScenarioFile = '/maps/scmp_009/scmp_009_scenario.lua',
    Victory = 'sandbox',
    Share = 'FullShare',
    UnitCap = '1000',
    GameSpeed = 'normal',
    FogOfWar = 'explored',
    CheatsEnabled = 'false',
    CivilianAlliance = 'enemy',
    Timeouts = '3',
    NoRushOption = 'Off',
    PrebuiltUnits = 'Off',
    RevealCivilians = 'Yes',
    TeamSpawn = 'fixed',
    TeamLock = 'locked',
    Score = 'no',
    AllowObservers = true,
  },
  PlayerOptions = {
%s  },
}
'''

SEAT = ("    [%d] = { PlayerName = '%s', Human = %s, %sCivilian = false, Faction = %d, Team = %d, StartSpot = %d, "
        "Ready = true, MEAN = 1500, DEV = 500, PL = 1000, NG = 100, DIV = '', Country = '', Clan = '', "
        "BadMap = false, PlayerColor = %d, ArmyColor = %d, },\n")


def write(path, humans):
    # Spots 1-4 are team 2, 5-8 team 3 (Seton's Clutch: the two sides of the map). Humans first on each side.
    team_of = {spot: (2 if spot <= 4 else 3) for spot in range(1, 9)}
    human_spots = {2: [1, 5], 3: [1, 2, 5], 4: [1, 2, 5, 6], 8: list(range(1, 9))}[humans]
    seats = ''
    tokens = ''
    uid = 1000
    for spot in range(1, 9):
        human = spot in human_spots
        if human:
            uid += 1
            name = 'Seat %d' % uid
            owner = "OwnerID = '%d', " % uid
            tokens += "['%d'] = 'lab-token-%d', " % (uid, uid)
        else:
            name = 'AI %d' % spot
            owner = "AIPersonality = 'adaptive', "
        seats += SEAT % (spot, name, 'true' if human else 'false', owner, (spot - 1) % 4 + 1, team_of[spot], spot,
                         spot, spot)
    with open(path, 'w', newline='\n') as f:
        f.write(HEAD % (os.path.basename(path), tokens, seats))


def main():
    out = sys.argv[1] if len(sys.argv) > 1 else '.'
    for humans in (2, 4, 8):
        write(os.path.join(out, 'match-%dp.lua' % humans), humans)


if __name__ == '__main__':
    main()
