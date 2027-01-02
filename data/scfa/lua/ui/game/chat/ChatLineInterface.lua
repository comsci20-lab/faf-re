-- Engine hook (data/scfa, mounted at /scfa): appended to FAF's /lua/ui/game/chat/ChatLineInterface.lua.
--
-- Remastered UI look (Options > Interface): a message's first row is its header, as the design draws it (social.js
-- chat()): the game time it came in, the sender's faction sign in their colour, the name in that colour and to whom
-- it went; the words take the rows under it, indented to the name. A line takes the look when it is made, and
-- ChatUtils.WrapEntry gives the header row no words for lines that have it.
do
    local Remaster = import('/scfa/modules/lua/ui/remaster/remaster.lua')
    local fafPostInit = ChatLineInterface.__post_init
    local fafSetHeader = ChatLineInterface.SetHeader
    local fafSetContinuation = ChatLineInterface.SetContinuation
    local fafClear = ChatLineInterface.Clear
    local fafSetFontSize = ChatLineInterface.SetFontSize
    local kBold, kBody, kNotice = 'Exo 2 Bold', 'Exo 2 SemiBold', 'Exo 2 SemiBold Italic'

    local function Clock(seconds)
        seconds = math.max(0, math.floor(seconds or 0))
        return string.format('%d:%02d', math.floor(seconds / 60), math.mod(seconds, 60))
    end

    -- units from the row's left edge to where names and words start
    local function ScfaIndent(line)
        return line._scfaTime:GetStringAdvance('00:00') + LayoutHelpers.ScaleNumber(28)
    end

    -- FAF puts the camera sign of a message with a place right of the name, where the tag stands: the tag then starts
    -- after the sign.
    local function ScfaCamera(line, shown)
        local s = LayoutHelpers.ScaleNumber
        if shown then
            line._scfaTag.Left:Set(function() return line.CamIcon.Right() + s(4) end)
        else
            line._scfaTag.Left:Set(function() return line.Name.Right() + s(6) end)
        end
    end

    ChatLineInterface.__post_init = function(self, parent)
        fafPostInit(self, parent)
        if not Remaster.Enabled() then
            return
        end
        self._scfa = true
        local s = LayoutHelpers.ScaleNumber
        self._scfaTime = UIUtil.CreateText(self, '', 11, kBody)
        self._scfaTime:SetColor('ff8fb4bc')
        self._scfaTime:DisableHitTest()
        -- a notice (what no player wrote) has a dot in the light where a message has its sign
        self._scfaDot = Bitmap(self)
        self._scfaDot:SetSolidColor('00000000')
        self._scfaDot:DisableHitTest()
        self._scfaTag = UIUtil.CreateText(self, '', 11, kBold)
        self._scfaTag:SetColor('ff8ed3de')
        self._scfaTag:DisableHitTest()
        self._scfaSize = 16
        self.Name:SetFont(kBold, 14)
        self.Text:SetFont(kBody, 14)
        -- the window's glass keeps the words readable; the feed's lines (FAF's ChatFeedInterface, its rows over the
        -- world while the window is closed) keep FAF's shadow
        local feed = type(parent) == 'table' and parent.AppendRow ~= nil
        self.Name:SetDropShadow(feed)
        self.Text:SetDropShadow(feed)
        self._scfaTime:SetDropShadow(feed)
        self._scfaTag:SetDropShadow(feed)
        local row = self
        Layouter(self._scfaTime):AtLeftIn(self):AtVerticalCenterIn(self):Over(self, 10):End()
        -- the sign: a square of the team colour under the faction's mask, after the time
        self.TeamColor.Left:Set(function() return row.Left() + row._scfaTime:GetStringAdvance('00:00') + s(8) end)
        self.TeamColor.Width:Set(function() return math.floor(row.Height() * 0.8) end)
        self.TeamColor.Height:Set(function() return math.floor(row.Height() * 0.8) end)
        self.TeamColor.Top:Set(function() return row.Top() + math.floor(row.Height() * 0.1) end)
        self.Name.Left:Set(function() return row.Left() + ScfaIndent(row) end)
        Layouter(self._scfaDot):AtVerticalCenterIn(self):Width(4):Height(4):Over(self, 10):End()
        self._scfaDot.Left:Set(function() return row.Left() + ScfaIndent(row) - s(9) end)
        Layouter(self._scfaTag):AtVerticalCenterIn(self):Over(self, 10):End()
        ScfaCamera(self, false)
    end

    ChatLineInterface.SetHeader = function(self, entry, wrappedText)
        fafSetHeader(self, entry, wrappedText)
        if not self._scfa then
            return
        end
        local camera = (entry.Camera or entry.Location) and true or false
        ScfaCamera(self, camera)
        -- FAF's name is "<sender> to allies:"; the design shows the sender in their colour and the rest apart.
        local name = entry.Name or ''
        local descriptor = ChatUtils.ToStrings and (ChatUtils.ToStrings[entry.Recipient] or ChatUtils.ToStrings.private)
        local tag = descriptor and LOC(descriptor.text) or ''
        if tag ~= '' and string.sub(name, -string.len(tag)) == tag then
            name = string.sub(name, 1, string.len(name) - string.len(tag) - 1)
            tag = string.gsub(tag, ':$', '')
        else
            tag = ''
        end
        self._scfaTime:SetText(Clock(entry.ScfaTime))
        if not (entry.ArmyID and entry.ArmyID > 0) then
            -- a notice: its words on the header row, in the light
            self.Name:SetText('')
            self._scfaTag:SetText('')
            self.TeamColor:SetSolidColor('00000000')
            self.FactionIcon:SetSolidColor('00000000')
            self._scfaDot:SetSolidColor('ff8ed3de')
            -- the design sets what no player wrote in italics
            self.Text:SetFont(kNotice, self._scfaSize - 2)
            self.Text:SetText(wrappedText or '')
            self.Text:SetColor(entry.BodyColor or 'ff8ed3de')
            if camera then
                self.Text.Left:Set(function() return self.CamIcon.Right() + LayoutHelpers.ScaleNumber(4) end)
            else
                self.Text.Left:Set(function() return self.Left() + ScfaIndent(self) end)
            end
            return
        end
        self._scfaDot:SetSolidColor('00000000')
        self.Text:SetFont(kBody, self._scfaSize - 2)
        -- the sign as the design draws it: the faction's shape in the player's colour, no square behind it
        local sign = import('/scfa/modules/lua/ui/remaster/glass.lua').Sign(entry.Faction, entry.Color,
            self.TeamColor.Width())
        if sign then
            self.TeamColor:SetSolidColor('00000000')
            self.FactionIcon:SetTexture(sign)
        end
        if entry.ArmyID == GetFocusArmy() then
            name = name .. ' ' .. LOC('<LOC scfa_chat_0005>(you)')
        end
        -- a taunt (marked by the taunt hook): "taunt" in gold for whom it went to, the words in gold
        local taunt = entry.Type == 'Taunt'
        if taunt then
            tag = LOC('<LOC scfa_chat_0010>taunt')
        end
        self.Name:SetText(name)
        self.Name:SetColor(entry.Color or 'ffffffff')
        self._scfaTag:SetText(tag)
        self._scfaTag:SetColor(taunt and 'ffffcf3a' or (entry.Recipient == 'allies' and 'ff8ed3de' or 'ff8fb4bc'))
        -- the words are on the rows under the header
        self.Text:SetText(wrappedText or '')
        self.Text:SetColor(entry.BodyColor or (taunt and 'ffffe7a8' or 'ffeef4f5'))
        self.Text.Left:Set(function() return self._scfaTag.Right() + LayoutHelpers.ScaleNumber(6) end)
    end

    ChatLineInterface.SetContinuation = function(self, entry, wrappedText)
        fafSetContinuation(self, entry, wrappedText)
        if not self._scfa then
            return
        end
        self._scfaTime:SetText('')
        self._scfaTag:SetText('')
        self._scfaDot:SetSolidColor('00000000')
        local notice = not (entry.ArmyID and entry.ArmyID > 0)
        self.Text:SetFont(notice and kNotice or kBody, self._scfaSize - 2)
        self.Text:SetColor(entry.BodyColor or (notice and 'ff8ed3de' or (entry.Type == 'Taunt' and 'ffffe7a8' or 'ffeef4f5')))
        self.Text.Left:Set(function() return self.Left() + ScfaIndent(self) end)
    end

    ChatLineInterface.Clear = function(self)
        fafClear(self)
        if self._scfa then
            self._scfaTime:SetText('')
            self._scfaTag:SetText('')
            self._scfaDot:SetSolidColor('00000000')
        end
    end

    ChatLineInterface.SetFontSize = function(self, size)
        if not self._scfa then
            return fafSetFontSize(self, size)
        end
        -- the design's 14.5 / 15 / 12.5 pixel faces at the default size 14
        self._scfaSize = size
        self.Name:SetFont(kBold, size - 2.4)
        self.Text:SetFont(kBody, size - 2)
        self._scfaTime:SetFont(kBody, size - 4)
        self._scfaTag:SetFont(kBold, size - 4)
    end
end
