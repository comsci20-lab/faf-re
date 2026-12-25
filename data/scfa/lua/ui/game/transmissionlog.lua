-- Engine hook (data/scfa, mounted by the engine at /scfa and registered as a hook directory): appended to FAF's
-- /lua/ui/game/transmissionlog.lua, so this file's locals are FAF's.
--
-- Remastered UI look (Options > Interface): the log is a tab of the mission's window
-- (/scfa/modules/lua/ui/game/missionglass.lua). FAF's list keeps the lines wrapped to its own width, so what was said is
-- also kept whole here, the newest first, whichever look is on: { time, name, words, faction, bank, cue }.
ScfaEntries = {}
do
    local fafAddEntry = AddEntry
    function AddEntry(entryData)
        local name, words = import('/scfa/modules/lua/ui/game/transmission.lua').SpeakerLine(LOC(entryData.text[1]))
        table.insert(ScfaEntries, 1, {
            time = GetGameTime(),
            name = name,
            words = words,
            faction = entryData.faction,
            bank = entryData.soundbank,
            cue = entryData.soundcue,
        })
        fafAddEntry(entryData)
    end

    -- A saved game's log: its lines have no voice, and name the speaker's side by a colour (ScenarioFramework.lua).
    local kSides = { ff00c1ff = 'UEF', ffff0000 = 'Cybran', ff89d300 = 'Aeon' }
    local fafOnPostLoad = OnPostLoad
    function OnPostLoad(data)
        for _, entry in data or {} do
            local text = type(entry.text) == 'table' and entry.text[1] or entry.text
            if type(text) == 'string' then
                table.insert(ScfaEntries, 1, { time = entry.time or '', name = entry.name ~= 'INVALID NAME' and LOC(entry.name) or nil,
                    words = LOC(text), faction = kSides[entry.color] })
            end
        end
        fafOnPostLoad(data)
    end

    local fafToggleTransmissionLog = ToggleTransmissionLog
    function ToggleTransmissionLog()
        if controls.bg and not controls.bg:IsHidden() or
            not import('/scfa/modules/lua/ui/game/missionglass.lua').Toggle({ tab = 'log', campaign = true }) then
            fafToggleTransmissionLog()
        end
    end
end
