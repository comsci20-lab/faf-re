-- Engine hook (data/scfa, mounted at /scfa): appended to FAF's /lua/ui/game/simdialogue.lua, so this file's locals are
-- FAF's.
--
-- Remastered UI look (Options > Interface): the questions a mission or a mod asks (CreateSimDialogue) stand on the
-- look's glass with its buttons, in place of FAF's plate. What they say, where they stand and what a press does are
-- FAF's.
do
    local Remaster = import('/scfa/modules/lua/ui/remaster/remaster.lua')
    local Frame = import('/scfa/modules/lua/ui/remaster/frame.lua')

    local kAround = 24 -- the glass reaches this far around FAF's text and buttons

    -- FAF's button as the look's small one: its own picture goes, its frame lights up under the mouse.
    local function DressButton(button, skin)
        button:SetAlpha(0)
        local frame = Frame.Attach(button, 'btn_off', skin, 1)
        button.label.Depth:Set(function() return button.Depth() + 5 end)
        local handle, enable, disable = button.HandleEvent, button.Enable, button.Disable
        button.HandleEvent = function(self, event)
            if frame and event.Type == 'MouseEnter' then
                frame:Set('btn_over')
            elseif frame and event.Type == 'MouseExit' then
                frame:Set('btn_off')
            end
            return handle(self, event)
        end
        button.Enable = function(self)
            self.label:SetAlpha(1)
            enable(self)
        end
        button.Disable = function(self)
            self.label:SetAlpha(0.4)
            disable(self)
        end
    end

    local function Dress(dialogue)
        local skin = Frame.Faction(UIUtil.GetCurrentSkinName and UIUtil.GetCurrentSkinName() or 'uef')
        local glass = Group(dialogue)
        glass:DisableHitTest()
        LayoutHelpers.FillParent(glass, dialogue)
        glass.Left:Set(function() return dialogue.Left() - LayoutHelpers.ScaleNumber(kAround) end)
        glass.Right:Set(function() return dialogue.Right() + LayoutHelpers.ScaleNumber(kAround) end)
        glass.Top:Set(function() return dialogue.Top() - LayoutHelpers.ScaleNumber(kAround) end)
        glass.Bottom:Set(function() return dialogue.Bottom() + LayoutHelpers.ScaleNumber(kAround) end)
        glass.Width:Set(function() return glass.Right() - glass.Left() end)
        glass.Height:Set(function() return glass.Bottom() - glass.Top() end)
        glass.Depth:Set(function() return dialogue.Depth() - 4 end)
        if not Frame.Attach(glass, 'tl', skin, 0) then
            glass:Destroy()
            return
        end
        dialogue.background:SetAlpha(0, true)
        for _, button in dialogue.btns do
            DressButton(button, skin)
        end
        import('/scfa/modules/lua/ui/launcher/anim.lua').PanelIn(dialogue)
    end

    local fafCreateSimDialogue = CreateSimDialogue
    function CreateSimDialogue(newDialogues)
        fafCreateSimDialogue(newDialogues)
        if not Remaster.Enabled() then
            return
        end
        for _, info in newDialogues do
            local ok, why = pcall(Dress, dialogues[info.ID])
            if not ok then
                WARN('MISSION QUESTION: ' .. tostring(why))
            end
        end
    end
end
