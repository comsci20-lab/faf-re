-- Engine hook (data/scfa, mounted by the engine at /scfa and registered as a hook directory): appended to
-- /lua/maui/text.lua.
--
-- The interface scale without a restart (/scfa/modules/lua/ui/uiscale.lua): a text's font size stays a computed
-- value of the size it was given, so a later scale change reaches it (FAF's SetFont stores the scaled size once).

do
    local ScaleNumber = import('/lua/maui/layouthelpers.lua').ScaleNumber
    local FontSize = import('/scfa/modules/lua/ui/uiscale.lua').FontSize
    local OldSetFont = Text.SetFont
    Text.SetFont = function(self, family, pointsize)
        OldSetFont(self, family, type(pointsize) == 'number' and FontSize(pointsize) or pointsize)
        if self._font and type(pointsize) == 'number' then
            self._lockFontChanges = true
            self._font._pointsize:SetFunction(function() return ScaleNumber(FontSize(pointsize)) end)
            self._lockFontChanges = false
        end
    end
end
