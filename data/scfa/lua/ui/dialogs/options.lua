-- Engine hook (data/scfa, registered as a hook directory): appended to /lua/ui/dialogs/options.lua.
--
-- Added in our engine implementation (issue #729): FAF's options dialog resets what it keeps between openings (its
-- current tab, the options' callbacks) only when its own buttons close it, so the menus under it are not built again
-- while it is open: its Apply button leaves it open, and the next opening would find the tab of a dialog that is
-- gone. ScfaWhenClosed runs such work a frame after the dialog is gone, however it went (its buttons, or the screen
-- under it torn down). The dialog is the control CreateDialog makes modal; without one nothing waits. Its question
-- for options that take effect only at a start offers to restart the game where it can (restart.lua), and in a match
-- it does not list them.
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

    -- FAF's file keeps its tab, its controls by option and its callbacks until its own buttons close the dialog, so the
    -- next opening called a destroyed tab button. Reset here however the dialog went, unless FAF's own fix already did
    -- (it sets its `dialog` back to nil, issue #712). Its locals are in scope: this file is appended to FAF's.
    local function ResetFafState(control)
        local ok, why = pcall(function()
            if dialog ~= control then
                return
            end
            currentTabButton = false
            currentTabBitmap = false
            optionKeyToControlMap = nil
            local OptionsLogic = import('/lua/options/optionslogic.lua')
            OptionsLogic.SetCustomDataChangedCallback(nil)
            OptionsLogic.SetSummonRestartDialogCallback(nil)
            OptionsLogic.SetSummonVerifyDialogCallback(nil)
            dialog = nil
        end)
        if not ok then
            WARN('scfa-re options hook: the dialog state was not reset: ' .. tostring(why))
        end
    end

    function CreateDialog(over, exitBehavior)
        local UIUtil = import('/lua/ui/uiutil.lua')
        local OptionsLogic = import('/lua/options/optionslogic.lua')
        local Options = import('/lua/options/options.lua')
        -- The logic keeps the table it reads first, and fills it: it must have it before the dialog gets another.
        OptionsLogic.GetOptionsData()
        local allOptions = Options.options
        local listed = import('/scfa/modules/lua/ui/restart.lua').Listed(allOptions)
        local baseModal = UIUtil.MakeInputModal
        local baseSetRestart = OptionsLogic.SetSummonRestartDialogCallback
        local modal = nil
        UIUtil.MakeInputModal = function(control, onEnter, onEscape)
            modal = modal or control
            return baseModal(control, onEnter, onEscape)
        end
        OptionsLogic.SetSummonRestartDialogCallback = function(question)
            return baseSetRestart(question and RestartQuestion(question) or question)
        end
        Options.options = listed
        local made, why = pcall(baseCreateDialog, over, exitBehavior)
        Options.options = allOptions
        UIUtil.MakeInputModal = baseModal
        OptionsLogic.SetSummonRestartDialogCallback = baseSetRestart
        if not made then
            error(why, 0)
        end
        if modal then
            local baseOnDestroy = modal.OnDestroy
            modal.OnDestroy = function(self)
                Closed()
                if baseOnDestroy then
                    baseOnDestroy(self)
                end
                ResetFafState(self)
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
