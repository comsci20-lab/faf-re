-- Interface text (Options > Interface, option key interface_text) as the engine draws it: the player's choice of MSDF
-- fonts or Original, or MSDF fonts while the remastered UI look is on (/scfa/modules/lua/ui/remaster/remaster.lua),
-- whose panels are made for them. Applied when either option is chosen and when a game, a replay or the menus start,
-- since the look's "In replays" choice turns it on only in replays.

local Prefs = import('/lua/user/prefs.lua')

-- Option values are levels, so a saved preference never reaches the commands as text. 1 was "Small text original"
-- (sizes under 13 on the Windows glyphs), a choice no longer offered: it counts as MSDF fonts.
local original = 0
local smallOriginal = 1
local msdf = 2

-- The player's choice, once taken from the option or the profile.
local choice = nil

--- Whether the engine has the console command `command`.
function Supported(command)
    -- The engine's Lua reports C functions as 'cfunction'.
    local kind = type(ConTextMatches)
    if kind ~= 'function' and kind ~= 'cfunction' then
        return false
    end
    local ok, matches = pcall(ConTextMatches, command)
    if not ok or type(matches) ~= 'table' then
        return false
    end
    for _, name in ipairs(matches) do
        if name == command then
            return true
        end
    end
    return false
end

--- Whether the remastered UI look is on now, which draws every interface text with MSDF fonts.
function RemasterForcesMsdf()
    local ok, on = pcall(function() return import('/scfa/modules/lua/ui/remaster/remaster.lua').Enabled() end)
    return ok and on == true
end

-- Whether `look`, a value of the look's option, has it on in games too.
function RemasterOnEverywhere(look)
    local ok, on = pcall(function()
        return import('/scfa/modules/lua/ui/remaster/remaster.lua').OnEverywhere(look)
    end)
    return ok and on == true
end

-- A profile that saved "Small text original" is changed to MSDF fonts once, so the options screens show a choice they
-- list.
local function Migrate(level)
    if level ~= smallOriginal then
        return level
    end
    pcall(function()
        local options = Prefs.GetFromCurrentProfile('options')
        if type(options) == 'table' and options.interface_text == smallOriginal then
            options.interface_text = msdf
            Prefs.SetToCurrentProfile('options', options)
        end
    end)
    return msdf
end

--- Sets the engine's text switches: `value` is the player's newly chosen level, or nil to keep the one taken before.
function Apply(value)
    if not (Supported('ren_MsdfText') and Supported('ren_MsdfTextMinSize')) then
        return
    end
    if value ~= nil then
        choice = value
    elseif choice == nil then
        choice = Prefs.GetOption('interface_text')
    end
    choice = Migrate(choice)
    local on = RemasterForcesMsdf() or choice ~= original
    ConExecute('ren_MsdfTextMinSize 1')
    ConExecute('ren_MsdfText ' .. (on and '1' or '0'))
end

--- The options screens' check of interface_text: while the values being edited turn the remastered look on, why the
--- row can't be changed and the level it shows (MSDF fonts); nil when it can.
function Locked(pending)
    local look = pending and pending.scfa_ui_remaster
    if look == true or look == 'auto' and RemasterOnEverywhere(look) then
        return 'Remastered UI look (Options > Interface) overrides this: it always draws interface text with MSDF ' ..
            'fonts. Turn the look off to choose here.', msdf
    end
    return nil
end
