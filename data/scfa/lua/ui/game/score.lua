-- Engine hook (data/scfa, appended to FAF's /lua/ui/game/score.lua, so this file's locals are FAF's): the score
-- panel's "Observer" row stays hidden while the panel is.
--
-- FAF's _OnBeat shows the row (observerLine:Show()) the first time the player watches without an army. A Maui control
-- draws by its own hidden flag, not its parents', so when the panel was hidden before that beat the row drew alone
-- over the screen: the launcher's background battle hides the HUD as it starts and has no army for the player, and the
-- row stood over the launcher; a game watched with the panel collapsed showed it too. Hidden again here, the row comes
-- back with the panel, as the panel's Show copies its hidden flag to every child.
do
    local fafOnBeat = _OnBeat
    local warned = false

    local function KeepObserverRowWithPanel()
        local panel = controls.bg
        if panel and observerLine and panel:IsHidden() and not observerLine:IsHidden() then
            observerLine:Hide()
        end
    end

    function _OnBeat()
        fafOnBeat()
        local ok, why = pcall(KeepObserverRowWithPanel)
        if not ok and not warned then
            warned = true
            WARN('scfa-re score hook: the observer row was not kept with the panel: ' .. tostring(why))
        end
    end
end
