-- Engine hook (data/scfa, mounted by the engine at /scfa and registered as a hook directory): appended to FAF's
-- /lua/ui/game/tutorial.lua, so this file's locals are FAF's.
--
-- Remastered UI look (Options > Interface): the tutorial points out the resources with a drawn picture of the original
-- panel that flies to the middle of the screen. In the updated look everything but the panel itself goes dark, with a
-- light around it, for as long.
do
    local kShown, kFade, kMargin = 5.7, 0.25, 12

    local root = false
    local function Spot(control)
        local Glass = import('/scfa/modules/lua/ui/remaster/glass.lua')
        local Vector = import('/scfa/modules/lua/ui/remaster/vector.lua')
        local Frame = import('/scfa/modules/lua/ui/remaster/frame.lua')
        local frame = GetFrame(0)
        root = Group(frame, 'tutorial highlight')
        LayoutHelpers.FillParent(root, frame)
        root.Depth:Set(frame:GetTopmostDepth() + 1)
        local px = Glass.Px()
        local pad = math.floor(kMargin * px)
        local l, t = math.max(0, control.Left() - pad), math.max(0, control.Top() - pad)
        local r, b = control.Right() + pad, control.Bottom() + pad
        for _, box in { { 0, 0, frame.Width(), t }, { 0, b, frame.Width(), frame.Height() }, { 0, t, l, b }, { r, t, frame.Width(), b } } do
            local dark = Bitmap(root)
            dark:SetSolidColor('9b020507')
            dark.Left:Set(box[1])
            dark.Top:Set(box[2])
            dark.Right:Set(box[3])
            dark.Bottom:Set(box[4])
        end
        local canvas = Glass.Canvas(root, Frame.Faction(UIUtil.GetCurrentSkinName()))
        local x, y, w, h = l / px, t / px, (r - l) / px, (b - t) / px
        canvas.Picture({}, x - 8, y - 8, w + 16, h + 16, 2, 'spotlight', function()
            return Vector.Parts.Tube(canvas.T, Vector.Parts.Box(x, y, w, h, 12), 2, 1)
        end)
        root.time = 0
        local fade = import('/scfa/modules/lua/ui/launcher/anim.lua').ReduceMotion() and 0.001 or kFade
        root:SetAlpha(0, true)
        root:SetNeedsFrameUpdate(true)
        root.OnFrame = function(self, delta)
            self.time = self.time + delta
            if self.time >= kShown then
                self:Destroy()
                return
            end
            self:SetAlpha(math.max(0, math.min(1, self.time / fade, (kShown - self.time) / fade)), true)
        end
        root:DisableHitTest(true)
    end

    local fafHighlightPanels = HighlightPanels
    function HighlightPanels(panels)
        if not import('/scfa/modules/lua/ui/game/glasswin.lua').Available() then
            return fafHighlightPanels(panels)
        end
        for _, panel in panels do
            if panel == 'economy' then
                local ok, why = pcall(function() Spot(import('/lua/ui/game/economy.lua').GUI.bg) end)
                if not ok then
                    WARN('TUTORIAL: the updated highlight failed: ' .. tostring(why))
                    if root and not IsDestroyed(root) then
                        root:Destroy() -- the screen doesn't stay dark
                    end
                    fafHighlightPanels({ panel })
                end
            end
        end
    end
end
