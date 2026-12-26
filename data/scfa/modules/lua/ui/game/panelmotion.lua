-- Remastered UI look (Options > Interface): the battle's panels sliding in from their edge and out again, as the design
-- plays it: in within 0.24 s, landing softly with a short flash of its light, out within 0.18 s. FAF moves a panel a step
-- a frame at an even speed; here its own step runs to the end at once, so the panel is where FAF wants it, and the
-- engine glides it there as drawn (Control:Transition). With "Reduce motion" it is just there.

local Bitmap = import('/lua/maui/bitmap.lua').Bitmap
local UIUtil = import('/lua/ui/uiutil.lua')
local Anim = import('/scfa/modules/lua/ui/launcher/anim.lua')
local Frame = import('/scfa/modules/lua/ui/remaster/frame.lua')
local Glass = import('/scfa/modules/lua/ui/remaster/glass.lua')
local Remaster = import('/scfa/modules/lua/ui/remaster/remaster.lua')
local Vector = import('/scfa/modules/lua/ui/remaster/vector.lua')

local kIn, kOut, kFlash = 0.24, 0.18, 0.32

-- FAF's functions that start a panel moving, and the panel each one moves.
local kPanels = {
    { '/lua/ui/game/economy.lua', { 'ToggleEconPanel', 'InitialAnimation' }, function(m) return m.GUI.bg end },
    { '/lua/ui/game/multifunction.lua', { 'ToggleMFDPanel', 'InitialAnimation' }, function(m) return m.controls.bg end },
    { '/lua/ui/game/score.lua', { 'ToggleScoreControl', 'InitialAnimation' }, function(m) return m.controls.bg end },
    { '/lua/ui/game/avatars.lua', { 'ToggleAvatars', 'InitialAnimation' }, function(m) return m.controls.avatarGroup end },
    { '/lua/ui/game/controlgroups.lua', { 'ToggleControlGroups', 'InitialAnimation' },
        function(m) return m.controls.container end },
    { '/lua/ui/game/tabs.lua', { 'ToggleTabDisplay', 'InitialAnimation' }, function(m) return m.controls.parent end },
}

-- The panel's light flares as it lands and goes out.
local function Flash(panel)
    local px = Glass.Px()
    local w, h = panel.Width(), panel.Height()
    if w < 40 or h < 30 then
        return
    end
    local skin = Frame.Faction(UIUtil.GetCurrentSkinName and UIUtil.GetCurrentSkinName() or 'uef')
    local T, P = Vector.Palette(skin), Vector.Parts
    local d = P.Box(3, 3, w / px - 6, h / px - 6, 12)
    local path = Vector.Paint(skin, math.floor(w), math.floor(h), px, '<path d="' .. d .. '" fill="#' .. T.glow ..
        '" fill-opacity=".10" stroke="#' .. T.core .. '" stroke-width="3" filter="blur(2)"/>')
    if not path then
        return
    end
    local flash = Bitmap(panel, path)
    flash:DisableHitTest()
    flash.Left:Set(panel.Left)
    flash.Top:Set(panel.Top)
    flash.Width:Set(w)
    flash.Height:Set(h)
    flash.Depth:Set(function() return panel.Depth() + 60 end)
    flash.OnTransitionDone = function(self) self:Destroy() end
    flash:Transition({ alpha = { 0.9, 0 }, seconds = kFlash, ease = 'in', notify = true })
end

--- Runs `start`, one of FAF's functions that sets `panel` moving, and glides the panel to where that ends.
function Glide(panel, start)
    local before = rawget(panel, 'OnFrame')
    start()
    local step = rawget(panel, 'OnFrame')
    if not step or step == before or IsDestroyed(panel) then
        return -- nothing moves (the interface's animations are off, or the panel was where it should be)
    end
    local left, top = panel.Left(), panel.Top()
    local leaves = false
    local own = rawget(panel, 'Hide')
    panel.Hide = function() leaves = true end
    local ok, why = pcall(step, panel, 100)
    panel.Hide = own
    if not ok then
        error(why, 0)
    end
    local still = not panel.Transition or not Anim.Moves()
    local track = { math.floor(left - panel.Left()), 0 }
    local rise = { math.floor(top - panel.Top()), 0 }
    if leaves then
        if not still then
            panel:SetHideTransition({ x = track, y = rise, seconds = kOut, ease = 'in' })
        end
        panel:Hide()
        if not still then
            panel:SetHideTransition(nil) -- hidden another way (the whole interface), it goes at once
        end
    elseif not still and (track[1] ~= 0 or rise[1] ~= 0) then
        panel.OnTransitionDone = function(self, left_)
            self.OnTransitionDone = nil
            if not left_ and not self:IsHidden() then
                Flash(self)
            end
        end
        panel:Transition({ x = track, y = rise, seconds = kIn, notify = true })
    end
end

-- The panels that come back with the interface after a cinematic, and the edge each comes from. The minimap stays out:
-- its map is drawn by the engine, under the interface, and does not move with the frame.
local kBack = {
    { '/lua/ui/game/economy.lua', function(m) return m.GUI.bg end, -1, 0 },
    { '/lua/ui/game/multifunction.lua', function(m) return m.controls.bg end, -1, 0 },
    { '/lua/ui/game/unitview.lua', function(m) return m.controls.bg end, -1, 0 },
    { '/lua/ui/game/orders.lua', function(m) return m.controls.bg end, -1, 0 },
    { '/lua/ui/game/construction.lua', function(m) return m.controls.constructionGroup end, 0, 1 },
    { '/lua/ui/game/score.lua', function(m) return m.controls.bg end, 1, 0 },
    { '/lua/ui/game/avatars.lua', function(m) return m.controls.avatarGroup end, 1, 0 },
    { '/lua/ui/game/controlgroups.lua', function(m) return m.controls.container end, 1, 0 },
    { '/lua/ui/game/tabs.lua', function(m) return m.controls.parent end, 0, -1 },
}

--- Runs `toggle`, FAF's HideGameUI, and slides the panels it brings back in from their edges.
function Return(toggle)
    local away = {}
    for _, entry in kBack do
        local found, panel = pcall(function() return entry[2](import(entry[1])) end)
        if found and panel and not IsDestroyed(panel) and panel.Transition then
            panel._scfaGlides = true -- its frame goes with it (chrome.lua)
            if panel:IsHidden() then
                table.insert(away, { panel, entry[3], entry[4] })
            end
        end
    end
    toggle()
    if not Remaster.Enabled() or not Anim.Moves() then
        return
    end
    for _, entry in away do
        local panel = entry[1]
        if not IsDestroyed(panel) and not panel:IsHidden() then
            panel:Transition({ x = { math.floor(entry[2] * (panel.Width() + 20)), 0 },
                y = { math.floor(entry[3] * (panel.Height() + 20)), 0 }, seconds = kIn })
        end
    end
end

local installed = false

--- Puts the glide in place of FAF's even movement, once in a Lua state; with the updated look off FAF's own runs.
function Install()
    if installed then
        return
    end
    installed = true
    for _, entry in kPanels do
        local module, panelOf = import(entry[1]), entry[3]
        for _, name in entry[2] do
            local faf = rawget(module, name)
            if faf then
                rawset(module, name, function(state)
                    local found, panel = pcall(panelOf, module)
                    if not found or not panel or not Remaster.Enabled() then
                        return faf(state)
                    end
                    panel._scfaGlides = true -- its frame goes with it (chrome.lua)
                    Glide(panel, function() faf(state) end)
                end)
            end
        end
    end
end
