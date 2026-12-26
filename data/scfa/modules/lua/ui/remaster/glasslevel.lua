-- Options > Interface > Glass: how solid the glass of the updated look is, in per cent: 0 is clear (no tint, no shadow
-- and no blur, only the light lines stay), 70 is the design's own, 100 is solid. The windows and menus have one level,
-- the battle's panels another, and each group of panels can have its own in place of that. The drawing (vector.lua)
-- asks for the level by frame name; a change draws every open panel and window again (Changed).

local kDesign = 70

--- The options' keys: the two levels, and the panel groups that can leave the battle's (their value is 'hud' then).
Keys = {
    windows = 'scfa_glass_windows',
    hud = 'scfa_glass_hud',
    bar = 'scfa_glass_bar',
    resources = 'scfa_glass_resources',
    map = 'scfa_glass_map',
    unit = 'scfa_glass_unit',
    score = 'scfa_glass_score',
}

--- The panel groups in the order the options show them.
Groups = { 'bar', 'resources', 'map', 'unit', 'score' }

local groupOfFrame = {
    c_build = 'bar', c_orders = 'bar',
    c_economy = 'resources',
    c_mfd = 'map', c_minimap = 'map',
    c_unit = 'unit', c_box = 'unit',
    c_score = 'score', c_tabs = 'score',
}

local values = {} -- by part, read from the profile once
local version = 0
local listeners = setmetatable({}, { __mode = 'k' }) -- what draws glass; how it draws it again is kept on it, so this
-- list keeps nothing alive

local function Default(part)
    return (part == 'windows' or part == 'hud') and kDesign or 'hud'
end

local function Value(part)
    if values[part] == nil then
        local saved = import('/lua/user/prefs.lua').GetOption(Keys[part])
        values[part] = saved == nil and Default(part) or saved
    end
    return values[part]
end

--- The level of `part` ('windows', 'hud' or a group), 0 to 100.
function Level(part)
    local value = Value(part)
    if part ~= 'windows' and part ~= 'hud' and type(value) ~= 'number' then
        value = Value('hud')
    end
    return math.max(0, math.min(100, tonumber(value) or kDesign))
end

--- The level of frame `name` (vector.lua): its panel group's, or the windows' for every other frame.
function OfFrame(name)
    return Level(groupOfFrame[name] or 'windows')
end

--- The design's opacity `alpha` at `level`: in proportion below the design's level, towards solid above it.
function Scaled(alpha, level)
    if level <= kDesign then
        return alpha * level / kDesign
    end
    return 1 - (1 - alpha) * (100 - level) / (100 - kDesign)
end

--- The same for what lies under the glass (its shadow), which grows no darker than the design's.
function Under(alpha, level)
    return alpha * math.min(1, level / kDesign)
end

--- Counts the changes: a drawing made at another count is out of date.
function Version()
    return version
end

--- Runs `redraw(owner)` after each change for as long as `owner` lives.
function Watch(owner, redraw)
    owner._scfaGlassRedraw = redraw
    listeners[owner] = true
end

--- Takes `value` for the option of `part` and draws the glass again: the options while a slider moves, and at the end.
function Choose(part, value)
    if Value(part) == value then
        return
    end
    values[part] = value
    version = version + 1
    local quiet = rawget(_G, 'ScfaUi_QuietFrames')
    if quiet then
        quiet(true) -- the panels' frames and their blur are looked at in the next frame
    end
    import('/scfa/modules/lua/ui/remaster/backdrop.lua').Refresh()
    for owner in listeners do
        if IsDestroyed(owner) then
            listeners[owner] = nil
        else
            local ok, why = pcall(owner._scfaGlassRedraw, owner)
            if not ok then
                WARN('scfa glass level: ' .. tostring(why))
            end
        end
    end
end

--- Back to the saved value: the options were closed without keeping the change.
function Restore(part)
    local saved = import('/lua/user/prefs.lua').GetOption(Keys[part])
    Choose(part, saved == nil and Default(part) or saved)
end
