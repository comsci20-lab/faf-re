-- Engine hook (data/scfa, appended to FAF's /lua/ui/game/unitview.lua, so this file's locals are FAF's).
--
-- Remastered UI look (Options > Interface): the unit view's "Idle" label in the design's amber (screens.js
-- unitview(): 13 pixels at UI scale 1.25, semi-bold, #ffd98a); its other action texts keep FAF's colour.
do
    local fafUpdateWindow = UpdateWindow
    local idle = nil
    function UpdateWindow(info)
        fafUpdateWindow(info)
        if ScfaPlaceName then
            ScfaPlaceName()
        end
        local text = controls and controls.actionText
        if not text then
            return
        end
        idle = idle or LOC('<LOC _Idle>')
        local ok, Remaster = pcall(import, '/scfa/modules/lua/ui/remaster/remaster.lua')
        local designIdle = ok and Remaster.Enabled() and text:GetText() == idle
        if designIdle then
            if not rawget(text, '_scfaIdle') then
                rawset(text, '_scfaIdle', text.GetColor and text:GetColor() or UIUtil.fontColor)
            end
            text:SetColor('ffffd98a')
            text:SetFont(UIUtil.bodyFont, 13 / 1.25)
        elseif rawget(text, '_scfaIdle') then
            text:SetColor(rawget(text, '_scfaIdle')) -- FAF's colour back for its other texts
            rawset(text, '_scfaIdle', nil)
        end
    end
end

-- Remastered UI look: the name and the health bar where the design has them (screens.js unitview(): the name's
-- baseline 25.5 under the panel's top, the bar 34 under it, 232 x 15, from 84 in), in the design's pixels. FAF's
-- detailed unit view (gui_detailed_unitview) puts the bar 25 under the top, into the name. Laid out again after each
-- of FAF's layouts; with the option off FAF's stays.
do
    local fafSetLayout = SetLayout
    function ScfaLayoutUnitView()
        local ok, Remaster = pcall(import, '/scfa/modules/lua/ui/remaster/remaster.lua')
        if not (ok and Remaster.Enabled()) or not controls or not controls.bg or not controls.healthBar then
            return
        end
        local px = import('/scfa/modules/lua/ui/remaster/glass.lua').Px()
        local bg, bar = controls.bg, controls.healthBar
        bar.Left:Set(function() return bg.Left() + math.floor(84 * px) end)
        -- FAF's bar picture keeps a pixel or two clear inside: the control is taller so its fill is the design's 15
        bar.Top:Set(function() return bg.Top() + math.floor(33 * px) end)
        bar.Width:Set(math.floor(232 * px))
        bar.Height:Set(math.floor(19 * px))
        -- the shield's and the fuel's thin bars under it as wide as it
        for _, thin in { controls.shieldBar, controls.fuelBar } do
            if thin then
                thin.Left:Set(bar.Left)
                thin.Width:Set(bar.Width)
            end
        end
        -- the veterancy meter (screens.js unitviewVet): FAF's place and width, 5 pixels tall, rounded, a dark track
        -- with a dim rim and the faction's light as the fill
        local vet, box = controls.vetBar, rawget(_G, 'ScfaUi_Box')
        if vet and vet._bar and box then
            local skin = import('/lua/ui/uiutil.lua').GetCurrentSkinName() or 'uef'
            local T = import('/scfa/modules/lua/ui/remaster/vector.lua').Palette(skin)
            local w, h = math.max(4, math.floor(vet.Width())), math.max(3, math.floor(5 * px))
            vet.Height:Set(h)
            vet:SetTexture(box(w, h, h / 2, 'ff0b1114', '99' .. T.dim, 1))
            vet._bar:SetTexture(box(w, h, h / 2, 'ff' .. T.glow))
        end
    end
    -- The name in the design's face (16 pixels, semi-bold) on the design's baseline. FAF sets it again on each update,
    -- smaller for a long name and lower down, into the bar; a long name here shrinks on the same baseline.
    local kNameSize = 16 * 0.8
    -- The bar's words outlined (screens.js: a dark stroke round the white): eight dark copies a pixel off each way,
    -- under them, with their text and their hidden state; hidden with the option off.
    local kRound = { { -1, 0 }, { 1, 0 }, { 0, -1 }, { 0, 1 }, { -1, -1 }, { 1, 1 }, { -1, 1 }, { 1, -1 } }
    local function Outline(words, on)
        if not words then
            return
        end
        local copies = rawget(words, '_scfaOutline')
        if not copies then
            if not on then
                return
            end
            copies = {}
            for _, o in kRound do
                local dx, dy = o[1], o[2]
                local t = UIUtil.CreateText(words:GetParent(), '', 10, UIUtil.bodyFont)
                t:DisableHitTest()
                t:SetColor('ff041204')
                t:SetDropShadow(false)
                t.Left:Set(function() return words.Left() + dx end)
                t.Top:Set(function() return words.Top() + dy end)
                t.Depth:Set(function() return words.Depth() - 1 end)
                table.insert(copies, t)
            end
            rawset(words, '_scfaOutline', copies)
        end
        local shown = on and not words:IsHidden()
        for _, t in copies do
            if shown then
                t:SetFont('Exo 2 SemiBold', 14 * 0.8)
                t:SetText(words:GetText())
                t:Show()
            else
                t:Hide()
            end
        end
    end
    function ScfaPlaceName()
        local ok, Remaster = pcall(import, '/scfa/modules/lua/ui/remaster/remaster.lua')
        local name, bg = controls and controls.name, controls and controls.bg
        local on = ok and Remaster.Enabled()
        Outline(controls and controls.health, on)
        if not on or not name or not bg then
            return
        end
        local px = import('/scfa/modules/lua/ui/remaster/glass.lua').Px()
        name:SetFont('Exo 2 SemiBold', kNameSize)
        local size = kNameSize
        local advance = name.TextAdvance()
        if advance > 0 and name.Width() < advance then
            size = kNameSize * name.Width() / advance
            name:SetFont('Exo 2 SemiBold', size)
        end
        local drop = math.floor((kNameSize - size) / 0.8 * px * 0.85)
        name.Top:Set(function() return bg.Top() + math.floor(5 * px) + drop end)
        -- the bar's words: 14 pixels, semi-bold, as the design's
        for _, words in { controls.health, controls.shieldText } do
            if words then
                words:SetFont('Exo 2 SemiBold', 14 * 0.8)
            end
        end
        -- the stat column's values (13 pixels) and the veterancy meter's title and count (11.5), set once per control
        local function Face(words, size, color)
            if words and rawget(words, '_scfaFace') ~= size then
                rawset(words, '_scfaFace', size)
                words:SetFont('Exo 2 SemiBold', size * 0.8)
            end
            if words and color then
                words:SetColor(color)
            end
        end
        for _, group in controls.statGroups or {} do
            Face(group.value, 13)
        end
        local skin = import('/lua/ui/uiutil.lua').GetCurrentSkinName() or 'uef'
        local T = import('/scfa/modules/lua/ui/remaster/vector.lua').Palette(skin)
        Face(controls.vetTitle, 11.5, 'ff' .. T.soft)
        Face(controls.nextVet, 11.5, 'ffdfe8ea')
    end
    function SetLayout(layout)
        fafSetLayout(layout)
        ScfaLayoutUnitView()
    end
    local fafSetupUnitViewLayout = SetupUnitViewLayout
    function SetupUnitViewLayout(mapGroup, orderControl)
        fafSetupUnitViewLayout(mapGroup, orderControl)
        ScfaLayoutUnitView()
    end
end
