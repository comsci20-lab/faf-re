-- The faction icon of the player who sent a ping, flashing in the score panel. FAF's flash, and that of score panels a
-- UI mod draws in its place (Supreme Score Board), ends with showing the icon whether its panel is there or not: a
-- control is drawn by its own hidden flag, so the icons of a folded panel, or of FAF's behind a mod's, stayed on the
-- screen. Here an icon whose panel is hidden is left hidden; the panel shows it again with the rest when it opens.

-- Whether anything the icon stands on is hidden.
local function Covered(icon)
    local parent = icon:GetParent()
    while parent do
        if parent:IsHidden() then
            return true
        end
        parent = parent:GetParent()
    end
    return false
end

--- Flashes the icon `times` times, `interval` seconds hidden and as long shown. Runs in a thread.
function Flash(icon, times, interval)
    for _ = 1, times do
        if IsDestroyed(icon) then
            return
        end
        icon:Hide()
        if Covered(icon) then
            return
        end
        WaitSeconds(interval)
        if IsDestroyed(icon) or Covered(icon) then
            return
        end
        icon:Show()
        WaitSeconds(interval)
    end
end

--- Gives the score panels of the active UI mods this flash in place of their own (Supreme Score Board's
--- DisplayPingOwner, which its world view calls for each ping).
function Install(mods)
    for _, mod in mods or {} do
        local path = (mod.location or '') .. '/modules/score_board.lua'
        if mod.location and DiskGetFileInfo(path) then
            local board = import(path)
            local LineOf = rawget(board, 'GetArmyLine')
            if LineOf and rawget(board, 'DisplayPingOwner') then
                board.DisplayPingOwner = function(view, ping)
                    if ping.Marker or ping.Renew then
                        return
                    end
                    local line = LineOf(ping.Owner + 1)
                    if line and line.faction then
                        ForkThread(Flash, line.faction, 8, 0.4)
                    end
                end
                LOG('score panel of ' .. tostring(mod.name) .. ': its ping flash leaves a folded panel hidden')
            end
        end
    end
end
