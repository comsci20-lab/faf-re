-- Added in our engine implementation (issue #712): the engine's own changes to FAF's interface that are on by default
-- are opt-in in a game or replay that FAF's client started, so FAF's players see FAF's interface until they choose
-- otherwise. Such an option has three states: false, true, and 'auto' (its default), which is on except there.

--- Whether FAF's client started this run (GetEngineInfo().FafClientStart); false on an engine without the field.
function FromFafClient()
    local info = rawget(_G, 'GetEngineInfo')
    if not info then
        return false
    end
    local ok, engine = pcall(info)
    return ok and type(engine) == 'table' and engine.FafClientStart == true
end

--- Whether the option `key` is on: true or false as the player set it, and 'auto' (or no value) on unless FAF's client
--- started this run.
function On(key)
    local value = import('/lua/user/prefs.lua').GetOption(key)
    if value == true or value == false then
        return value
    end
    return not FromFafClient()
end

--- Rows that joined a preset after profiles on it had been saved: the mark a profile gets, the row, its value, and
--- the preset (Ultra, 'high', when none is named).
local PresetRows = {
    { 'scfa_grass_in_ultra', 'grass_tufts', 1 },
    { 'scfa_wrecks_in_ultra', 'wreck_glow', 1 },
    { 'scfa_hitmarks_in_ultra', 'hit_marks', 1 },
    { 'scfa_relief_in_ultra', 'ground_relief', 1 },
    { 'scfa_shieldwaves_in_ultra', 'shield_ripples', 1 },
    -- On by default, and off in Original, which keeps the shipped picture.
    { 'scfa_hidden_units_in_original', 'hidden_units', 'off', 'original' },
}

--- FAF's GetCurrent saves every option's default into the profile, so most profiles hold the old defaults of these
--- options (the target priority panel on, Remastered UI look 'replay'), which would keep them on in a run FAF's client
--- started. Once per profile `options` (the profile's saved options) turns a saved old default into the new one; a value
--- the player chose otherwise stays. Returns true when it changed the table, which the caller saves.
--- A profile on a preset gets each row that joined that preset later (PresetRows) once too; a later choice stays.
function MigrateSavedDefaults(options)
    if type(options) ~= 'table' then
        return false
    end
    local changed = false
    if not options.scfa_defaults_712 then
        if options.scfa_target_priority == true then
            options.scfa_target_priority = 'auto'
        end
        if options.scfa_ui_remaster == 'replay' then
            options.scfa_ui_remaster = false
        end
        options.scfa_defaults_712 = true
        changed = true
    end
    -- The Android app has the Remastered UI look on by default (remaster.lua Default); its profiles from before hold
    -- the old default, Off, which turns On once, as above.
    if not options.scfa_defaults_android_remaster and OnAndroid() then
        if options.scfa_ui_remaster == false then
            options.scfa_ui_remaster = true
        end
        options.scfa_defaults_android_remaster = true
        changed = true
    end
    for _, row in PresetRows do
        local mark, key, value = row[1], row[2], row[3]
        if not options[mark] then
            if options.scfa_visual_preset == (row[4] or 'high') then
                options[key] = value
            end
            options[mark] = true
            changed = true
        end
    end
    return changed
end

--- Whether this is the Android app (look.lua Platform); false when that can't be told.
function OnAndroid()
    local ok, look = pcall(import, '/scfa/modules/lua/ui/launcher/look.lua')
    return ok and type(look) == 'table' and look.Platform ~= nil and look.Platform() == 'android' or false
end
