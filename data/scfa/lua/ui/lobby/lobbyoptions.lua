-- Engine hook (data/scfa, mounted by the engine at /scfa and registered as a hook directory): appended to FAF's
-- /lua/ui/lobby/lobbyOptions.lua, so this file's locals are FAF's.
--
-- Instant assist (src/moho/sim/FafGameVersion.h, EScfaSimFix::InstantAssist): an engineer told to assist a factory or
-- other structure it already stands in build range of works from where it stands instead of walking up first. It
-- changes what the sim computes, so it is a game option: the launch carries it to every player's sim and into the
-- replay, and the engine starts such a game only when every player's game has the feature.
table.insert(globalOpts, {
    default = 1,
    label = "Instant Assist",
    help = "Engineers told to assist a factory or other structure they are already in build range of work from where they stand, without walking up to it first. Every player needs this engine.",
    key = 'FafInstantAssist',
    values = {
        {
            text = "Off",
            help = "Engineers walk up to a factory before assisting it, as in the original game.",
            key = 'Off',
        },
        {
            text = "On",
            help = "Engineers in build range of a factory or structure assist it from where they stand.",
            key = 'On',
        },
    },
})

-- Carried players (docs/network/CARRIED_PLAYERS_LOBBY.md, issue #722): the lobby host's choice of a game in which only
-- the fastest PCs simulate. The host's game tells the engine (lobby.lua, CLobby.SetCarriedPlayers), which chooses who
-- simulates from what every player's game announced; the option itself changes nothing in the sim. A game server
-- simulates for everyone, so its own list of settings (server --describe-settings) doesn't have the option.
if not rawget(_G, 'ServerProgramSettings') then table.insert(globalOpts, {
    default = 1,
    label = "Carried Players",
    help = "When a PC would slow the game down, only the fastest PCs simulate it and the others are carried: a carried PC gets what its player sees from a simulating PC and sends its orders through it. Every player needs this engine. It changes nothing in a game on a server or restored from a save.",
    key = 'ScfaCarriedPlayers',
    values = {
        {
            text = "Off",
            help = "Every PC simulates the game, as in the original game.",
            key = 'Off',
        },
        {
            text = "On",
            help = "The fastest PCs simulate and carry the slower ones. The chat and the sim speed column say who.",
            key = 'On',
        },
    },
}) end
