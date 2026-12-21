-- UI mods written before FAF's UI Scale size some of FAF's panels in plain pixels. Supreme Score Board's copy of
-- /lua/ui/game/layouts/economy_mini.lua sets the economy rows to 296x25 (FAF's own layout scales them), so at any
-- UI Scale but 1 the panel grows while its rows keep their size and the numbers run into each other. After each
-- economy layout pass, a size that is still the plain number FAF scales is scaled here; FAF's own layout and a mod
-- that scales its sizes never match, so they are left alone. Added in our engine implementation.

local kGroup = { 296, 25 }
local kBar = { 100, 10 }
local kIcons = { mass = { 44, 36 }, energy = { 36, 36 } }

local function Plain(control, size)
    return control and not IsDestroyed(control) and control.Width() == size[1] and control.Height() == size[2]
end

--- Scales the economy rows' plain sizes; returns how many controls it changed.
function FixEconomy()
    local LayoutHelpers = import('/lua/maui/layouthelpers.lua')
    if LayoutHelpers.GetPixelScaleFactor() == 1 then
        return 0
    end
    local economy = import('/lua/ui/game/economy.lua')
    local gui = rawget(economy, 'GUI')
    local changed = 0
    for key, icon in kIcons do
        local group = gui and rawget(gui, key)
        if group and Plain(group, kGroup) then
            LayoutHelpers.SetDimensions(group, kGroup[1], kGroup[2])
            changed = changed + 1
            local bar = rawget(group, 'storageBar')
            if Plain(bar, kBar) then
                LayoutHelpers.SetDimensions(bar, kBar[1], kBar[2])
                changed = changed + 1
            end
            local picture = rawget(group, 'icon')
            if Plain(picture, icon) then
                LayoutHelpers.SetDimensions(picture, icon[1], icon[2])
                changed = changed + 1
            end
        end
    end
    if changed > 0 then
        LOG('UI: economy panel sizes set in plain pixels by a mod, scaled (' .. changed .. ')')
    end
    return changed
end

--- Runs FixEconomy now and after every later economy layout (a UI Scale or skin change lays it out again).
function Install()
    local economy = import('/lua/ui/game/economy.lua')
    if not rawget(economy, 'ScfaRawSizes') then
        local layout = economy.SetLayout
        economy.SetLayout = function(a, b)
            local mass, energy = layout(a, b)
            FixEconomy()
            return mass, energy
        end
        rawset(economy, 'ScfaRawSizes', true)
    end
    FixEconomy()
end
