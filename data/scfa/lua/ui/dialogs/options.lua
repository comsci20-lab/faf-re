-- Engine hook (data/scfa, registered as a hook directory): appended to /lua/ui/dialogs/options.lua.
--
-- Added in our engine implementation (issue #729): FAF's options dialog resets what it keeps between openings (its
-- current tab, the options' callbacks) only when its own buttons close it, so the menus under it are not built again
-- while it is open: its Apply button leaves it open, and the next opening would find the tab of a dialog that is
-- gone. ScfaWhenClosed runs such work a frame after the dialog is gone, however it went (its buttons, or the screen
-- under it torn down). The dialog is the control CreateDialog makes modal; without one nothing waits. Its question
-- for options that take effect only at a start offers to restart the game where it can (restart.lua).
do
    local baseCreateDialog = CreateDialog
    local open = false
    local whenClosed = {}

    local function Closed()
        open = false
        local queued = whenClosed
        whenClosed = {}
        if queued[1] then
            ForkThread(function()
                WaitSeconds(0)
                for _, work in queued do
                    work()
                end
            end)
        end
    end

    -- FAF's restart question, where the game can start again by itself (/scfa/modules/lua/ui/restart.lua), offers
    -- that instead of only quitting; elsewhere FAF's own question shows.
    local function RestartQuestion(fafQuestion)
        return function(proceed, cancel)
            local Restart = import('/scfa/modules/lua/ui/restart.lua')
            if not Restart.Offered() then
                return fafQuestion(proceed, cancel)
            end
            local label, button = Restart.Button(proceed)
            import('/lua/ui/uiutil.lua').QuickDialog(GetFrame(0),
                'Some of these changes take effect only after the game starts again.', label, button,
                '<LOC _Cancel>', cancel, nil, nil, true, { escapeButton = 2, enterButton = 1, worldCover = false })
        end
    end

    function CreateDialog(over, exitBehavior)
        local UIUtil = import('/lua/ui/uiutil.lua')
        local OptionsLogic = import('/lua/options/optionslogic.lua')
        local baseModal = UIUtil.MakeInputModal
        local baseSetRestart = OptionsLogic.SetSummonRestartDialogCallback
        local dialog = nil
        UIUtil.MakeInputModal = function(control, onEnter, onEscape)
            dialog = dialog or control
            return baseModal(control, onEnter, onEscape)
        end
        OptionsLogic.SetSummonRestartDialogCallback = function(question)
            return baseSetRestart(question and RestartQuestion(question) or question)
        end
        local made, why = pcall(baseCreateDialog, over, exitBehavior)
        UIUtil.MakeInputModal = baseModal
        OptionsLogic.SetSummonRestartDialogCallback = baseSetRestart
        if not made then
            error(why, 0)
        end
        if dialog then
            local baseOnDestroy = dialog.OnDestroy
            dialog.OnDestroy = function(self)
                Closed()
                if baseOnDestroy then
                    baseOnDestroy(self)
                end
            end
            open = true
        end
    end

    --- Runs work once the open dialog is gone and returns true; false when no dialog is open.
    function ScfaWhenClosed(work)
        if not open then
            return false
        end
        table.insert(whenClosed, work)
        return true
    end
end
