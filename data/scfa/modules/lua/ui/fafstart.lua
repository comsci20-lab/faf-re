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

--- FAF's GetCurrent saves every option's default into the profile, so most profiles hold the old defaults of these
--- options (the target priority panel on, Remastered UI look 'replay'), which would keep them on in a run FAF's client
--- started. Once per profile `options` (the profile's saved options) turns a saved old default into the new one; a value
--- the player chose otherwise stays. Returns true when it changed the table, which the caller saves.
function MigrateSavedDefaults(options)
    if type(options) ~= 'table' or options.scfa_defaults_712 then
        return false
    end
    if options.scfa_target_priority == true then
        options.scfa_target_priority = 'auto'
    end
    if options.scfa_ui_remaster == 'replay' then
        options.scfa_ui_remaster = false
    end
    options.scfa_defaults_712 = true
    return true
end
