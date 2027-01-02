-- Added in our engine implementation: a profile keeps up with the graphics settings of a new release. FAF's GetCurrent
-- saves every option's default into the profile, where it looks like a choice, so what a release changes in a Graphics
-- preset or in a default reached new profiles only. The profile remembers here what the game gave each row
-- (`scfa_option_starts`), a row of the presets for each of them, as the player may choose another one just before an
-- update. A row that still holds it takes what the game gives now, and what the player changed stays.
-- Called by GetCurrent (/scfa/lua/options/optionslogic.lua).

local PresetKey = 'scfa_visual_preset'

--- What profiles up to 2026.12.001 started on, before there was a Graphics preset. Later releases called such a profile
--- Custom, although its player had chosen nothing.
local BeforePresets = {
    ambient_occlusion = '-1', atmosphere = '0', bloom_wide_level = '0', dynlights_quality = 'off', fidelity = '1',
    fxaa_on = '1', grade_on = '1', level_of_detail = '1', ray_bounce_optin = '0', render_skydome = '1',
    shadow_cascades = '3', shadow_filtering = 'low', shadow_quality = '1', sharpen_level = '2', soft_particles = 'low',
    taa = '0', texture_anisotropy = '2', texture_level = '1', water_caustics = '2', water_detail = '1',
    water_quality = '1', water_reflections = '1',
}

--- Those of them that no preset but High (`enhanced`) gives: together they tell such a profile.
local BeforePresetsMarks = { 'ambient_occlusion', 'shadow_cascades', 'sharpen_level', 'texture_anisotropy',
    'water_detail' }

--- What a preset gave a row in an earlier release, or what the row held when it joined the preset, for profiles that
--- remember nothing yet. Low's fidelity and texture detail: FAF's defaults, and Medium's, which 2026.12.006 gave it.
local Former = {
    original = {
        fidelity = { '1', '2' }, texture_level = { '1', '0' }, shadow_quality = { '1' }, level_of_detail = { '1' },
        render_skydome = { '1' },
    },
    balanced = { water_caustics = { '1' } },
    enhanced = { shadow_quality = { '1' }, level_of_detail = { '1' } },
    high = { ambient_occlusion = { 'high' } },
}

local function Holds(list, text)
    for _, entry in list or {} do
        if entry == text then
            return true
        end
    end
    return false
end

--- Whether a profile without a preset of its own holds only what the game put there.
local function LeftAlone(options, items)
    for _, key in BeforePresetsMarks do
        if tostring(options[key]) ~= BeforePresets[key] then
            return false
        end
    end
    for key, item in items do
        local held = item.presetKeys and options[key]
        if held ~= nil and item.presetKeys then
            local text = tostring(held)
            if text ~= BeforePresets[key] and text ~= tostring(item.presetKeys.balanced) then
                return false
            end
        end
    end
    return true
end

--- Brings `options` (the profile's) up to what the game gives now. `items`: the options by key. `record`: what this
--- returned for the profile before, nil at first. `startingPreset`: the preset of a new profile on this device.
--- Returns the new record, whether it differs from the old one, and the rows that changed, as text.
function Follow(options, items, record, startingPreset)
    local changed = ''
    local function Put(key, value)
        if options[key] ~= value then
            options[key] = value
            changed = changed .. ' ' .. key
        end
    end
    if type(record) ~= 'table' or type(record.given) ~= 'table' then
        record = nil -- none yet, or a preferences file changed by hand
    end
    local given = record and record.given or {}
    local preset = options[PresetKey]
    if not record and startingPreset and (preset == nil or preset == 'custom') and LeftAlone(options, items) then
        preset = startingPreset
        Put(PresetKey, preset)
        for key, item in items do
            local value = item.presetKeys and item.presetKeys[preset]
            if value ~= nil then
                Put(key, value)
            end
        end
    end
    local now, differs = {}, not record
    for key, old in given do
        now[key] = old -- a row this renderer doesn't have keeps its entry
    end
    for key, item in items do
        local held = tostring(options[key])
        if item.presetKeys then
            local value = item.presetKeys[preset] -- nil on Custom: there the row is the player's
            local old = type(given[key]) == 'table' and given[key] or nil
            local follows = false
            if old then
                follows = held == old[preset]
            elseif record then
                follows = held == tostring(item.default) -- a new row, just filled with a new profile's default
            else
                follows = Holds((Former[preset] or {})[key], held)
            end
            if value ~= nil and follows and held ~= tostring(value) then
                Put(key, value)
            end
            local gives = {}
            for name, presetValue in item.presetKeys do
                gives[name] = tostring(presetValue)
                differs = differs or not old or old[name] ~= gives[name]
            end
            now[key] = gives
        elseif item.renderFeature and not item.scfaFormerKey and key ~= PresetKey and item.default ~= nil then
            local text = tostring(item.default)
            if held == given[key] and held ~= text then
                Put(key, item.default)
            end
            differs = differs or given[key] ~= text
            now[key] = text
        end
    end
    return { given = now }, differs, changed
end
