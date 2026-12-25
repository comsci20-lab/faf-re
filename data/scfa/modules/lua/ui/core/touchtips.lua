-- Added in our engine implementation (issue #480): which hover tips show, for a touch screen. A finger has no hover: a
-- tip shows while the finger is on its control, and the pointer leaves 300 ms after the last finger lifted, which took
-- the tip away as soon as the finger no longer covered it. A tip that a finger held on the screen now stays until the
-- next finger comes, or until it goes by itself (src/platform/touch/HeldTip.h). FAF's tooltips (the tooltip.lua hook)
-- and the launcher's tips (theme.lua Tip) say here when one shows and goes; the engine hears whether any shows
-- (Touch_TipShown, which only a game that takes a touch screen's fingers itself has a use for).
--
-- A finger that rests on a control and lifts is the right button's click there. While a tip shows it was reading, and
-- clicks nothing, but on a control whose right click does something of its own (RightClicks): FAF's orders with an
-- automatic mode or a second use, the construction panel's units, its avatars, the team colours' settings, the lobby's
-- empty slots; and any control, such as a mod's, whose own click handler reads the right button.

local shown = {}
local count = 0
local rightClicks = 0

local function Tell()
    local tell = rawget(_G, 'Touch_TipShown')
    if tell then
        tell(count > 0, rightClicks > 0)
    end
end

-- By the key of FAF's tooltip (/lua/ui/help/tooltips.lua), an order's without the "_auto" of its automatic mode.
local kRightClicks = {
    assist = true,                -- the assisters are spread
    attack = true,                -- the target priorities
    auto_deploy = true,           -- a carrier's automatic mode
    build_nuke = true,            -- automatic building
    build_tactical = true,
    dive = true,                  -- automatic surfacing
    dock = true,                  -- only the damaged ones
    drone = true,                 -- the pod's automatic assisting
    overcharge = true,            -- automatic overcharge
    toggle_shield = true,         -- the shields are discharged
    transport = true,             -- the selection boards
    avatar_Avatar_ACU = true,     -- selects and shows the place, as the idle units' avatars do (mfd_idle_*)
    mfd_defense = true,           -- the team colours' settings
    lob_close_empty_slots = true, -- closes them for more mass, on an adaptive map
}

-- By what a button of FAF's construction panel holds (construction.lua, the type of its Data): its tooltip is the unit's
-- description, which is no key. An enhancement's right click is its left one, an attached unit's is nothing; all of them
-- have the one handler, which reads the right button.
local kConstructionRightClicks = {
    item = true,       -- takes the unit out of the factory's queue
    queuestack = true, -- the same, on the queue itself
    unitstack = true,  -- takes the units out of the selection
    templates = true,  -- the template's options
    enhancement = false,
    enhancementqueue = false,
    attachedunit = false,
}

-- By the string id of a tooltip that is a text of its own, {text, body}.
local kTextRightClicks = {
    uiunitmanager_20 = true, -- the Mods Manager's star: the favourites are cleared
}

-- Where a control has its handler of a click: MAUI's, the one FAF's tooltip.lua puts its own before, and a button's.
local kHandlers = { 'HandleEvent', 'oldHandleEvent', 'OnClick' }

--- Whether a click handler of `control` reads the right button (event.Modifiers.Right, modifiers.Right), for the
--- controls no list here names: those of mods, which nobody can list.
local function ReadsRightButton(control)
    local reads = rawget(_G, 'Touch_ReadsRightButton')
    if not reads or not control then
        return false
    end
    for _, name in kHandlers do
        if reads(control[name]) then
            return true
        end
    end
    return false
end

--- What the lists say of `control`, whose tooltip in FAF is `key`; nil where none names it.
local function Listed(key, control)
    local holds = control and control.Data
    if type(holds) == 'table' and holds.type and kConstructionRightClicks[holds.type] ~= nil then
        return kConstructionRightClicks[holds.type]
    end
    if type(key) == 'table' and type(key.text) == 'string' then
        local _, _, id = string.find(key.text, '^<LOC ([%w_]+)>')
        return id and kTextRightClicks[id]
    end
    if type(key) ~= 'string' then
        return nil
    end
    if string.find(key, '^mfd_idle_') then
        return true
    end
    local order = string.gsub(key, '_auto$', '')
    return kRightClicks[order]
end

--- Whether `control`, whose tooltip in FAF is `key`, does something of its own by a right click.
function RightClicks(key, control)
    local listed = Listed(key, control)
    if listed ~= nil then
        return listed
    end
    return ReadsRightButton(control)
end

--- `tip`, a control, shows: until it says Goes, or is destroyed where Watch watches it. `right`: its control does
--- something of its own by a right click.
function Shows(tip, right)
    if tip and not shown[tip] then
        shown[tip] = right and 'right' or 'plain'
        count = count + 1
        if right then
            rightClicks = rightClicks + 1
        end
        Tell()
    end
end

--- `tip` went: hidden or destroyed.
function Goes(tip)
    if tip and shown[tip] then
        if shown[tip] == 'right' then
            rightClicks = rightClicks - 1
        end
        shown[tip] = nil
        count = count - 1
        Tell()
    end
end

--- A tooltip that fades in, as FAF's do, a hover one after the options' delay (tooltip_delay): it shows from the first
--- frame that draws any of it, and goes by being destroyed.
function ShowsAsItFadesIn(tip, right)
    Watch(tip)
    local setAlpha = tip.SetAlpha
    tip.SetAlpha = function(self, alpha, children)
        if alpha > 0 then
            Shows(self, right)
        end
        return setAlpha(self, alpha, children)
    end
end

--- A tip that goes by being destroyed: it says so as it goes, ahead of the OnDestroy it had.
function Watch(tip)
    local onDestroy = tip.OnDestroy
    tip.OnDestroy = function(self)
        Goes(self)
        if onDestroy then
            return onDestroy(self)
        end
    end
end
