-- Engine hook (data/scfa, mounted at /scfa): appended to FAF's /lua/ui/game/chat/ChatInterface.lua.
--
-- Remastered UI look (Options > Interface): the chat window as the design draws it (social.js chat()): one glass
-- panel above the unit view with the title, what the feed shows (all, allies, notices), keep open, settings and
-- close in its head; the messages under a hairline; and the line being written at the bottom: to whom it goes (a
-- click picks), the words and send. FAF's window keeps its rules (moving, resizing, closing when idle, the settings);
-- only its look changes, and the window takes it when it is made.
do
    local Remaster = import('/scfa/modules/lua/ui/remaster/remaster.lua')
    local Frame = import('/scfa/modules/lua/ui/remaster/frame.lua')
    local Vector = import('/scfa/modules/lua/ui/remaster/vector.lua')
    local Glass = import('/scfa/modules/lua/ui/remaster/glass.lua')
    local P = Vector.Parts
    local N = P.N

    -- the design's place, x 18 y 498, 566 x 292 design pixels, in UI units
    local kRect = { Left = 14, Top = 398, Right = 467, Bottom = 632 }
    local kFilters = { '<LOC scfa_chat_0001>All', '<LOC scfa_chat_0002>Allies', '<LOC scfa_chat_0003>Notices' }

    -- what the feed shows: 1 every message, 2 the players' messages to allies, 3 what no player wrote
    local filter = 1
    local fafIsValidEntry = ChatController.IsValidEntry
    ChatController.IsValidEntry = function(entry)
        if not fafIsValidEntry(entry) then
            return false
        end
        local player = entry.ArmyID and entry.ArmyID > 0
        if filter == 2 then
            return player and (entry.Recipient == 'allies' or entry.Recipient == 'notify')
        elseif filter == 3 then
            return not player
        end
        return true
    end

    local Icons = {
        gear = function(x, y, c)
            return '<g transform="translate(' .. N(x) .. ' ' .. N(y) .. ')" fill="none" stroke="#' .. c ..
                '" stroke-width="1.8"><circle cx="9" cy="9" r="3"/><path d="M9 1.5v3M9 13.5v3M1.5 9h3M13.5 9h3M3.7 ' ..
                '3.7l2.1 2.1M12.2 12.2l2.1 2.1M3.7 14.3l2.1-2.1M12.2 5.8l2.1-2.1"/></g>'
        end,
        close = function(x, y, c)
            return '<path d="M' .. N(x + 3) .. ' ' .. N(y + 3) .. 'l10 10M' .. N(x + 13) .. ' ' .. N(y + 3) ..
                'l-10 10" stroke="#' .. c .. '" stroke-width="2" stroke-linecap="round"/>'
        end,
        pin = function(x, y, c)
            return '<g transform="translate(' .. N(x) .. ' ' .. N(y) .. ')" fill="none" stroke="#' .. c ..
                '" stroke-width="1.8" stroke-linejoin="round"><path d="M5.5 1.5h7M7 1.5v5.5l-3 3h10l-3-3v-5.5M9 ' ..
                '10v6.5"/></g>'
        end,
        send = function(x, y, c)
            return '<path d="M' .. N(x) .. ' ' .. N(y) .. 'L' .. N(x + 16) .. ' ' .. N(y + 8) .. 'L' .. N(x) .. ' ' ..
                N(y + 16) .. 'L' .. N(x + 3) .. ' ' .. N(y + 8) .. 'Z" fill="#' .. c .. '"/>'
        end,
    }

    -- A control of FAF's frame that the design does not draw: no picture and no mouse.
    local function Mute(control)
        if not control then
            return
        end
        -- a skin's texture comes back through SetNewTexture when the skin is set again
        control.SetTexture = function() end
        control.SetNewTexture = function() end
        control:SetSolidColor('00000000')
        control:DisableHitTest()
    end

    local function Restyle(win)
        local skin = Frame.Faction(UIUtil.GetCurrentSkinName and UIUtil.GetCurrentSkinName() or 'uef')
        local canvas = Glass.Canvas(win, skin)
        local T = canvas.T
        local model = ChatModel.GetSingleton()
        local lines, edit = win.ChatLinesInterface, win.ChatEditInterface
        local px = Glass.Px

        -- its own saved place: the design's window sits above the unit view, where FAF's would overlap it
        win._pref = 'scfa_chat_window'
        local location = import('/lua/user/prefs.lua').GetFromCurrentProfile(win._pref)
        local parent = win:GetParent()
        if location and location.width and location.height then
            local width = LayoutHelpers.ScaleNumber(location.width)
            local height = LayoutHelpers.ScaleNumber(location.height)
            local left = math.max(parent.Left(), math.min(location.left, parent.Right() - width))
            local top = math.max(parent.Top(), math.min(location.top, parent.Bottom() - height))
            win.Left:Set(left)
            win.Top:Set(top)
            win.Right:Set(left + width)
            win.Bottom:Set(top + height)
        else
            -- the design's place at any UI scale: its bottom 6 design pixels over the unit view's top (the panel stands
            -- on the screen's bottom edge, so a fixed place from the top runs into it at larger scales), its height kept
            -- while there is room, its top under the minimap where the minimap is shown over its column. Numbers, so the
            -- frame drawn for the window's size fits it; Wanted is asked again each frame it shows (AutoPlace below).
            local unitView = import('/lua/ui/game/unitview.lua').controls
            local minimap = import('/lua/ui/game/minimap.lua').controls
            local height = LayoutHelpers.ScaleNumber(kRect.Bottom - kRect.Top)
            win._scfaWanted = function()
                local left, right = LayoutHelpers.ScaleNumber(kRect.Left), LayoutHelpers.ScaleNumber(kRect.Right)
                local below = unitView and unitView.bg
                if not below or IsDestroyed(below) then
                    return LayoutHelpers.ScaleNumber(kRect.Top), LayoutHelpers.ScaleNumber(kRect.Bottom), left, right
                end
                local bottom = below.Top() - math.floor(6 * px())
                local top = math.max(parent.Top() + LayoutHelpers.ScaleNumber(100), bottom - height)
                local map = minimap and minimap.displayGroup
                if map and not IsDestroyed(map) and not map:IsHidden() and map.Left() < right and map.Right() > left and
                    map.Bottom() < bottom then
                    top = math.max(top, map.Bottom() + math.floor(6 * px()))
                end
                return top, bottom, left, right
            end
            local top, bottom, left, right = win._scfaWanted()
            win.Left:Set(left)
            win.Right:Set(right)
            win.Top:Set(top)
            win.Bottom:Set(bottom)
        end

        for _, key in { 'tl', 'tr', 'tm', 'ml', 'm', 'mr', 'bl', 'bm', 'br' } do
            Mute(win['window_' .. key])
        end
        for _, control in { win.DragTL, win.DragTR, win.DragBL, win.DragBR, win._closeBtn, win._configBtn, win._pinBtn,
            win.ResetPositionBtn, edit.ChatBubble, edit.CamCheckbox } do
            Mute(control)
        end

        -- the head: drag area 42 design pixels tall, the title in the game's title face
        win.TitleGroup.Height:Set(function() return math.floor(42 * px()) end)
        win._title:SetFont(Glass.TitleFont, 19 * 0.8)
        win._title:SetColor('fff4fbfc')
        win._title:SetText(LOC('<LOC scfa_chat_0004>Chat'))
        win._title:SetDropShadow(false)
        win._title.Left:Set(function() return win.Left() + math.floor(16 * px()) end)
        win._title.Top:Set(function() return win.Top() + math.floor((26 - 19 * 0.92) * px()) end)

        -- the messages: from under the head to over the line being written, no scroll bar (the wheel scrolls)
        lines.Left:Set(function() return win.Left() + math.floor(16 * px()) end)
        lines.Right:Set(function() return win.Right() - math.floor(16 * px()) end)
        lines.Top:Set(function() return win.Top() + math.floor(48 * px()) end)
        lines.Bottom:Set(function() return edit.Top() - math.floor(18 * px()) end)
        lines.Pool.Right:Set(lines.Right)
        lines.Scrollbar.Left:Set(-10000)
        lines.Scrollbar.Right:Set(-9990)

        -- the line being written: 30 design pixels tall, 12 over the bottom edge
        edit.Left:Set(function() return win.Left() + math.floor(12 * px()) end)
        edit.Right:Set(function() return win.Right() - math.floor(16 * px()) end)
        edit.Top:Set(function() return win.Bottom() - math.floor(42 * px()) end)
        edit.Height:Set(function() return math.floor(30 * px()) end)
        edit.RecipientLabel:SetFont(UIUtil.titleFont, 13.5 * 0.8)
        edit.RecipientLabel:SetDropShadow(false)
        edit.RecipientLabel.Left:Set(function()
            return edit.Left() + math.floor(48 * px()) - math.floor(edit.RecipientLabel.Width() / 2)
        end)
        edit.RecipientLabel:DisableHitTest()
        local ToChip
        local fafRefresh = edit.RefreshRecipient
        edit.RefreshRecipient = function(self, recipient)
            fafRefresh(self, recipient)
            self.RecipientLabel:SetText((string.gsub(self.RecipientLabel:GetText(), ':%s*$', '')))
            if ToChip then
                ToChip()
            end
        end
        edit:RefreshRecipient(model.Recipient())
        edit.EditBox:SetFont(UIUtil.bodyFont, 15 * 0.8)
        edit.EditBox:SetForegroundColor('fff1f6f7')
        edit.EditBox:SetDropShadow(false)
        edit.EditBox.Left:Set(function() return edit.Left() + math.floor(116 * px()) end)
        edit.EditBox.Right:Set(function() return edit.Right() - math.floor(50 * px()) end)

        local built = {}
        local chips = {}
        local toChip = {}
        local Build
        local drawnWidth, drawnHeight -- the window's size the frame was drawn for
        -- the chip of whom the line goes to: lit when it goes to allies
        ToChip = function()
            canvas.Clear(toChip)
            local H = win.Height() / px()
            local on = model.Recipient() == ChatModel.RecipientAllies
            canvas.Picture(toChip, 11, H - 43, 98, 32, 6, 'chatto' .. (on and 'on' or ''), function()
                return '<path d="' .. P.Box(12, H - 42, 96, 30, 5) .. '" fill="#' .. (on and T.glow or '04080a') ..
                    '" fill-opacity="' .. (on and '.24' or '.6') .. '" stroke="#' .. (on and T.core or T.dim) .. '"/>'
            end)
            edit.RecipientLabel:SetColor(on and 'ffffffff' or Glass.Argb(T.text))
        end
        local function Chips(W)
            canvas.Clear(chips)
            for i, label in kFilters do
                local index = i
                local on = filter == i
                local cx = 92 + (i - 1) * 86
                canvas.Picture(chips, cx - 1, 8, 80, 26, 6, 'chatchip' .. (on and 'on' or ''), function()
                    return '<path d="' .. P.Box(cx, 9, 78, 24, 5) .. '" fill="#' .. (on and T.glow or '04080a') ..
                        '" fill-opacity="' .. (on and '.24' or '.55') .. '" stroke="#' .. (on and T.core or T.dim) ..
                        '" stroke-opacity="' .. (on and '.95' or '.6') .. '"/>'
                end)
                local text = canvas.Text(chips, cx + 39, 25.5, LOC(label), 13, on and 'ffffffff' or Glass.Argb(T.text), true,
                    'middle')
                canvas.Area(chips, cx, 9, 78, 24, 20, function(event)
                    if event.Type == 'MouseEnter' and not on then
                        text:SetColor('ffffffff')
                    elseif event.Type == 'MouseExit' and not on then
                        text:SetColor(Glass.Argb(T.text))
                    elseif event.Type == 'ButtonPress' and event.Modifiers.Left then
                        if filter ~= index then
                            filter = index
                            lines:RefreshVirtualSize()
                            lines:ScrollToBottom()
                            lines:CalcVisible()
                            Chips(W)
                        end
                        ChatController.NotifyActivity()
                        return true
                    end
                end)
            end
        end

        -- An icon button of the head or the input line: lit while the mouse is on it, `onClick` on a left click.
        local function IconButton(x, y, w, h, icon, ix, iy, color, onClick, tooltip, frame)
            local looks = {}
            for k, lit in { false, true } do
                local over = lit
                looks[k] = canvas.Picture(built, x - 1, y - 1, w + 2, h + 2, 6, 'chaticon', function()
                    local s = ''
                    if frame == 'on' then
                        s = '<path d="' .. P.Box(x, y, w, h, 5) .. '" fill="#' .. T.glow .. '" fill-opacity="' ..
                            (over and '.36' or '.24') .. '" stroke="#' .. T.core .. '" stroke-opacity=".95"/>'
                    elseif frame then
                        s = '<path d="' .. P.Box(x, y, w, h, 5) .. '" fill="#' .. (over and T.glow or '04080a') ..
                            '" fill-opacity="' .. (over and '.3' or '.6') .. '" stroke="#' .. T.dim .. '"/>'
                    end
                    return s .. Icons[icon](ix, iy, over and 'ffffff' or color())
                end)
            end
            looks[2]:Hide()
            local area = canvas.Area(built, x, y, w, h, 20, function(event)
                -- a look shown while the window is hidden would stay on screen (a control's hidden flag is its own)
                if event.Type == 'MouseEnter' and not win:IsHidden() then
                    looks[1]:Hide() looks[2]:Show()
                elseif event.Type == 'MouseExit' then
                    looks[2]:Hide()
                    if not win:IsHidden() then looks[1]:Show() end
                elseif event.Type == 'ButtonPress' and event.Modifiers.Left then
                    onClick()
                    return true
                end
            end)
            if tooltip then
                Tooltip.AddControlTooltip(area, tooltip)
            end
            return looks
        end

        Build = function()
            canvas.Clear(built)
            drawnWidth, drawnHeight = win.Width(), win.Height()
            local W, H = win.Width() / px(), win.Height() / px()
            local L, Rr, iy = 16, W - 16, H - 42
            canvas.Glass(W, H, 10)
            canvas.Picture(built, -12, -12, W + 24, H + 24, 1, 'chatframe', function()
                local d = P.Box(0, 0, W, H, 10)
                return P.Glass(d, 0.92) .. P.Coat(d, 0.42) .. P.Wash(T, d, 18, 0.18) ..
                    P.Tube(T, d, 1.3, 0.8) .. P.Hair(T, 10, 42, W - 10, 42, 0.45) .. '<path d="' .. P.Box(L + 100, iy, Rr - L - 146, 30, 5) .. '" fill="#04080a" fill-opacity=".75" ' ..
                    'stroke="#' .. T.glow .. '" stroke-opacity=".7"/>'
            end)
            -- keep open, settings, close
            IconButton(Rr - 88, 9, 24, 24, 'pin', Rr - 85, 12, function()
                return model.Pinned() and 'ffffff' or T.soft
            end, function()
                ChatController.SetPinned(not model.Pinned())
                edit:AcquireFocus()
                Build()
            end, model.Pinned() and 'chat_pinned' or 'chat_pin', model.Pinned() and 'on' or nil)
            IconButton(Rr - 58, 9, 24, 24, 'gear', Rr - 55, 12, function() return T.arrow end, function()
                win:OnConfigClick()
            end, 'chat_config')
            IconButton(Rr - 24, 9, 24, 24, 'close', Rr - 20, 13, function() return T.soft end, function()
                win:OnClose()
            end, 'chat_close')
            -- to whom: a click switches between allies and everyone (a name's click in the feed whispers)
            canvas.Area(built, L - 4, iy, 96, 30, 20, function(event)
                if event.Type == 'MouseEnter' then
                    edit.RecipientLabel:SetColor('ffffffff')
                elseif event.Type == 'MouseExit' then
                    ToChip()
                elseif event.Type == 'ButtonPress' and event.Modifiers.Left then
                    ChatController.SetRecipient(model.Recipient() == ChatModel.RecipientAllies and ChatModel.RecipientAll
                        or ChatModel.RecipientAllies)
                    edit:AcquireFocus()
                    return true
                end
            end)
            ToChip()
            IconButton(Rr - 38, iy, 38, 30, 'send', Rr - 27, iy + 7, function() return T.arrow end, function()
                local text = edit.EditBox:GetText()
                if text and text ~= '' then
                    edit.EditBox:OnEnterPressed(text)
                    edit.EditBox:SetText('')
                end
                edit:AcquireFocus()
            end, nil, true)
            Chips(W)
        end

        Build()
        lines:OnResizeFinished()
        local fafResizeSet = win.OnResizeSet
        win.OnResizeSet = function(self)
            self._scfaWanted = nil -- the player's own size and place from now on
            fafResizeSet(self)
            Build()
        end
        local fafMoveSet = win.OnMoveSet
        win.OnMoveSet = function(self)
            self._scfaWanted = nil
            fafMoveSet(self)
        end
        -- The design's place again when it changed (the UI scale, the minimap shown or hidden), drawn for the new size.
        local ChatPlace = import('/scfa/modules/lua/ui/game/chatplace.lua')
        local function AutoPlace()
            -- the parts are pinned to the window's corner: a move needs nothing more, a new size new drawings
            if ChatPlace.Follow(win) then
                Build()
                lines:OnResizeFinished()
            end
        end
        -- asked every frame, also while the window is closed: the lines shown then (the feed) stand in its place, and the
        -- window is often made before the unit view has its place
        if win._scfaWanted then
            local ticker = import('/lua/maui/group.lua').Group(GetFrame(0))
            ticker:DisableHitTest()
            ticker.Left:Set(0)
            ticker.Top:Set(0)
            ticker.Width:Set(0)
            ticker.Height:Set(0)
            ticker:SetNeedsFrameUpdate(true)
            ticker.OnFrame = function(self)
                if IsDestroyed(win) or not win._scfaWanted then
                    self:Destroy()
                    return
                end
                AutoPlace()
            end
        end

        -- As the game always did: the window closes the fade time after it opened or the last line was sent or typed,
        -- also with the cursor still in the field (FAF's chat keeps it open for as long as the field has the keys);
        -- the mouse over it or the pin keeps it open.
        win.OnFrame = function(self, delta)
            local model = ChatModel.GetSingleton()
            -- while an edge is dragged FAF's controls follow the window at once: its frame and buttons with them
            if self._sizeLock and (self.Width() ~= drawnWidth or self.Height() ~= drawnHeight) then
                Build()
            end
            if model.Pinned() then
                return
            end
            if self.MouseIsInWindow then
                ChatController.NotifyActivity()
                return
            end
            local fadeTime = ChatConfigModel.GetOptions().fade_time or 15
            if GetSystemTimeSeconds() - model.LastActivity() >= fadeTime then
                ChatController.CloseWindow()
            end
        end
    end

    function ScfaRestyle(win)
        local ok, err = pcall(Restyle, win)
        if not ok then
            WARN('chat: updated visuals failed: ' .. tostring(err))
        end
    end

    local fafEnsureInstance = EnsureInstance
    function EnsureInstance()
        local fresh = not Instance and Remaster.Enabled()
        if fresh then
            for key, value in kRect do
                DefaultRect[key] = value
            end
        end
        fafEnsureInstance()
        if fresh and Instance then
            ScfaRestyle(Instance)
        end
    end

    --- The option was switched: the window is built again in the look it now asks for, and shown if it was.
    function ScfaReset()
        if not Instance then
            return
        end
        local shown = not IsDestroyed(Instance) and not Instance:IsHidden()
        if not IsDestroyed(Instance) then
            Instance:Destroy()
        end
        Instance = nil
        EnsureInstance()
        if shown then
            ChatController.CloseWindow()
            Open()
        end
    end
end
