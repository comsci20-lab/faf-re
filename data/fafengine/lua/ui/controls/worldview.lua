-- data/fafengine/lua/ui/controls/worldview.lua
-- Minimal, non-invasive WorldView click interception for transport cargo holograms. A band box over
-- holograms is handled by the engine's selection dragger, against the dragging view's own camera.
--
-- WorldView is derived here instead of having its HandleEvent replaced: FAF's class system only knows which function
-- overrides which for functions given in a class's specification. A replaced method is unknown to it, so a UI mod
-- that builds `Class(WorldView, Control)` (Supreme Score Board 2 does) failed with "field 'HandleEvent' is ambiguous
-- between the bases" and the game showed a black screen (issue #517).

local Holograms = nil
local function GetHolograms()
    if not Holograms then
        local ok, mod = pcall(import, '/fafengine/modules/lua/ui/game/transport_holograms.lua')
        if ok and type(mod) == 'table' then
            Holograms = mod
        end
    end
    return Holograms
end

local WorldViewBase = WorldView

WorldView = ClassUI(WorldViewBase) {
    HandleEvent = function(self, event)
        -- Left button only: a middle-button press near a hologram must still reach the camera.
        if event.Type == 'ButtonPress' and event.Modifiers and event.Modifiers.Left then
            local holo = GetHolograms()
            local clickFn = holo and rawget(holo, 'HandleWorldClick')
            if clickFn then
                local ok, handled = pcall(clickFn, self, event)
                if ok and handled then
                    return true
                end
            end
        end

        return WorldViewBase.HandleEvent(self, event)
    end,
}
