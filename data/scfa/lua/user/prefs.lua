-- Engine hook (data/scfa, registered as a hook directory): appended to /lua/user/prefs.lua.
--
-- A freshly created profile (Profile Manager, first start, FAF login) has FAF's option defaults filled by
-- optionslogic.lua's GetCurrent() inside CreateProfile, including desktop 100 % scale. Seed the new profile
-- for this display at once so phones and HiDPI displays do not shrink to 100 %.
do
    local baseCreateProfile = CreateProfile

    function CreateProfile(name)
        local before = GetFromCurrentProfile('options')
        if not baseCreateProfile(name) then
            return false
        end
        -- FAF hands primary_adapter on to the new profile, which doesn't tell Full screen from Borderless window, and the
        -- first profile gets none: its default was that of the row that Display mode and Resolution replaced.
        local options = GetFromCurrentProfile('options')
        if options then
            if before and options.primary_adapter == before.primary_adapter then
                options.display_mode, options.picture_resolution = before.display_mode, before.picture_resolution
            end
            import('/scfa/modules/lua/ui/screenmode.lua').Settle(options)
            SetToCurrentProfile('options', options)
        end
        local ok, why = pcall(function()
            import('/scfa/modules/lua/ui/uiscale.lua').SeedNewProfile()
        end)
        if not ok then
            WARN('scfa-re prefs hook: could not seed UI scale for new profile: ' .. tostring(why))
        end
        return true
    end
end

-- A script that asks for this one option multiplies its own sizes by it, and FAF's own never asks that way: it gets
-- what sizes are multiplied by now, which is 1 where the engine enlarges the interface (uiscale.lua, issue #1113).
do
    local baseGet = GetFromCurrentProfile

    function GetFromCurrentProfile(fieldName)
        if fieldName == 'options.ui_scale' and baseGet(fieldName) then
            return import('/lua/maui/layouthelpers.lua').GetPixelScaleFactor()
        end
        return baseGet(fieldName)
    end
end
