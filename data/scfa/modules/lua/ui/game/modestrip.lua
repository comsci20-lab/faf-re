-- Updated UI visuals (Options > Interface): FAF's mode strip under the top menu as the design draws it (screens.js
-- modeStrip()): a glass plate with the menu's brackets, what the game is in (Tracking, Build Mode) in the light, and a
-- mode with a click (Score once the game is over) as a small button; a hairline between them.

local Group = import('/lua/maui/group.lua').Group
local UIUtil = import('/lua/ui/uiutil.lua')
local Frame = import('/scfa/modules/lua/ui/remaster/frame.lua')
local Vector = import('/scfa/modules/lua/ui/remaster/vector.lua')
local Glass = import('/scfa/modules/lua/ui/remaster/glass.lua')

local P = Vector.Parts
local N = P.N
local Argb = Glass.Argb

local kPad, kGap, kButton, kHeight = 16, 14, 112, 40

--- Builds the strip under `parent` for `modes` ({ label, callback } by id, as FAF keeps them), its top at
--- `Top()`; returns the group (Destroy takes it all away).
function Build(parent, modes, Top)
    local px = Glass.Px()
    local ids = {}
    for id in modes do
        table.insert(ids, id)
    end
    table.sort(ids)
    -- the words' widths in design pixels, measured in the face the strip shows them in
    local widths, total = {}, 0
    for i, id in ids do
        local mode = modes[id]
        if mode.callback then
            widths[i] = kButton
        else
            local probe = UIUtil.CreateText(parent, LOC(mode.label), 16 * 0.8, UIUtil.titleFont)
            widths[i] = probe.Width() / px + 8
            probe:Destroy()
        end
        total = total + widths[i]
    end
    local count = table.getn(ids)
    local W, H = total + kGap * (count - 1) + kPad * 2, kHeight
    local frame = GetFrame(0)
    local panel = Group(parent)
    panel.Left:Set(function() return frame.Left() + math.floor(frame.Width() / 2 - W / 2 * px) end)
    panel.Top:Set(Top)
    panel.Width:Set(math.floor(W * px))
    panel.Height:Set(math.floor(H * px))
    panel.Depth:Set(function() return parent.Depth() + 5 end)
    panel:DisableHitTest()
    local skin = Frame.Faction(UIUtil.GetCurrentSkinName and UIUtil.GetCurrentSkinName() or 'uef')
    local canvas = Glass.Canvas(panel, skin)
    local T = canvas.T
    local parts = {}
    canvas.Glass(W, H, 14)
    canvas.Picture(parts, -16, -6, W + 32, H + 12, 1, 'mstrip' .. N(W), function()
        local d = P.Box(0, 0, W, H, 14)
        local s = P.Glass(d, 0.92) .. P.Tube(T, d, 1.3, 0.85) .. P.Bracket(T, -6, 8, H - 16, -1, 6) ..
            P.Bracket(T, W + 6, 8, H - 16, 1, 6)
        local x = kPad
        for i = 2, count do
            x = x + widths[i - 1] + kGap
            s = s .. P.Hair(T, x - kGap / 2, 11, x - kGap / 2, H - 11, 0.55)
        end
        return s
    end)
    local x = kPad
    for i, id in ids do
        local mode = modes[id]
        if mode.callback then
            local callback = mode.callback
            canvas.Button(parts, x, 5, kButton, 30, LOC(mode.label), 16, function() callback() end,
                { c = 6, inset = 4, color = 'ffeef8fa' })
        else
            canvas.Text(parts, x + widths[i] / 2, 26, LOC(mode.label), 16, Argb(T.glow), true, 'middle')
        end
        x = x + widths[i] + kGap
    end
    return panel
end
