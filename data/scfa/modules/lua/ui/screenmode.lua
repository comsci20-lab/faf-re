-- Engine module (/scfa/modules/lua/ui/screenmode.lua): the options Display mode (`display_mode`: 'windowed',
-- 'borderless' or 'fullscreen') and Resolution (`picture_resolution`: 'display' or 'width,height,rate'). The engine
-- reads them by the same rules (src/moho/app/ScreenMode.h).
--
-- FAF's own game and older builds know one key for both, `primary_adapter`, so each save writes that one too:
-- 'windowed', 'borderless' for the display's own resolution, or the resolution. Where it says something else than the
-- two options, such a build was the last to change it, and it counts.

-- The full screen that Alt+Enter goes back to, as Text has it. Older builds have theirs in the second one and hand it to
-- the engine as it is, so it keeps what they know.
local kFullscreenPreference, kOlderPreference = 'scfa_fullscreen_text', 'scfa_fullscreen_mode'

local function LastFullscreen()
    return FromText(GetPreference(kFullscreenPreference) or GetPreference(kOlderPreference))
end

local function IsResolution(text)
    return type(text) == 'string' and string.find(text, '^%d') ~= nil
end

-- What `primary_adapter` holds for the two options.
local function PrimaryAdapter(mode, resolution)
    return mode == 'windowed' and mode or resolution == 'display' and 'borderless' or resolution
end

--- The two as the one text that the console command SC_PrimaryAdapter takes.
---@param mode string
---@param resolution string
---@return string
function Text(mode, resolution)
    if mode == 'windowed' or resolution == 'display' then
        return mode
    end
    return mode == 'borderless' and 'borderless,' .. resolution or resolution
end

--- A text as the two options. One that says nothing ('overridden', none) is Full screen at the display's own
--- resolution, and so is 1024,768,60, which FAF writes into each new profile.
---@param text? string
---@return string mode
---@return string resolution
function FromText(text)
    if text == 'windowed' or text == 'borderless' then
        return text, 'display'
    end
    if type(text) == 'string' and string.sub(text, 1, 11) == 'borderless,' then
        local resolution = string.sub(text, 12)
        return 'borderless', IsResolution(resolution) and resolution or 'display'
    end
    return 'fullscreen', IsResolution(text) and text ~= '1024,768,60' and text or 'display'
end

--- The two options as a profile's `options` hold them.
---@param options table
---@return string mode
---@return string resolution
function Read(options)
    local mode, resolution, primary = options.display_mode, options.picture_resolution, options.primary_adapter
    if (mode == 'windowed' or mode == 'borderless' or mode == 'fullscreen')
        and (resolution == 'display' or IsResolution(resolution))
        and (primary == nil or primary == '' or primary == PrimaryAdapter(mode, resolution)) then
        return mode, resolution
    end
    mode, resolution = FromText(primary)
    if mode == 'windowed' then
        -- It doesn't say what full screen was before.
        local _, before = LastFullscreen()
        resolution = before
    end
    return mode, resolution
end

--- Writes the two options into `options`, and `primary_adapter` with them.
---@return boolean changed
local function Write(options, mode, resolution)
    local primary = PrimaryAdapter(mode, resolution)
    local changed = options.display_mode ~= mode or options.picture_resolution ~= resolution
        or options.primary_adapter ~= primary
    options.display_mode, options.picture_resolution, options.primary_adapter = mode, resolution, primary
    return changed
end

--- Brings the three keys of a profile's `options` in line, `primary_adapter` first.
---@return boolean changed
function Settle(options)
    return Write(options, Read(options))
end

-- The options that are being applied (optionslogic.lua), and the text the engine was told last.
local pending, told

--- FAF's SetCurrent is about to apply `options` over `current`: `primary_adapter` follows the two rows. A row that shows
--- the command line's mode says nothing, and FAF then keeps what the profile has.
function Begin(options, current)
    local function Chosen(key, default)
        for _, source in { options, current } do
            local value = source[key]
            if value ~= nil and value ~= 'overridden' then
                return value
            end
        end
        return default
    end
    options.primary_adapter = PrimaryAdapter(Chosen('display_mode', 'fullscreen'), Chosen('picture_resolution', 'display'))
    pending, told = options, Text(Read(current))
end

--- One of the two rows was applied. They come one after the other, also when the player lets a change be undone: the
--- engine is told each mode once.
---@param key string
---@param value string
function OnRowSet(key, value)
    local options = pending
    if not options or options[key] ~= value then
        -- Not through SetCurrent.
        options = table.copy(import('/lua/user/prefs.lua').GetFromCurrentProfile('options') or {})
        options.display_mode, options.picture_resolution = Read(options)
        options[key], told = value, nil
    end
    local mode, resolution = options.display_mode, options.picture_resolution
    options.primary_adapter = PrimaryAdapter(mode, resolution)
    local text = Text(mode, resolution)
    if text == told then
        return
    end
    told = text
    ConExecute('SC_PrimaryAdapter ' .. text)
    ConExecute('SC_SecondaryAdapter ' .. tostring(mode == 'windowed'))
    import('/scfa/modules/lua/ui/windowedmenu.lua').OnPrimaryAdapterChanged(mode)
end

--- Alt+Enter, and a window manager that does the same: between a window and full screen. Leaving full screen remembers
--- its mode; going back takes it, or Full screen the first time.
---@param options table the profile's, changed to the new mode where `save` is set
---@param fullscreen boolean whether the game is in full screen now
---@param save boolean false while the command line set the mode: the profile's wasn't asked for then
---@return string text for SC_PrimaryAdapter
function Toggle(options, fullscreen, save)
    local mode, resolution = Read(options)
    if fullscreen then
        if save and mode ~= 'windowed' then
            SetPreference(kFullscreenPreference, Text(mode, resolution))
        end
        mode = 'windowed'
    elseif not save then
        mode, resolution = LastFullscreen()
    elseif mode == 'windowed' then
        -- The resolution may have been chosen since. The profile can hold a full-screen mode while the menus are in a
        -- window (windowedmenu.lua): that is then the one.
        mode = LastFullscreen()
    end
    if mode == 'windowed' and not fullscreen then
        mode = 'fullscreen'
    end
    if save then
        Write(options, mode, resolution)
    end
    return Text(mode, resolution)
end
