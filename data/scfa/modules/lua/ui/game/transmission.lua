-- Remastered UI look (Options > Interface): a mission's speaker (FAF's /lua/ui/game/missiontext.lua PlayMFDMovie) as
-- the design draws it (index.html txSmall, txBig): one glass panel under the minimap with the speaker's sign and
-- name, the film as a hologram in the light of the player's side (scan lines, a glow, corner marks), the speaker's
-- side, a voice level, the time, the words, and how far the line has got. Enlarge shows the larger panel beside the
-- minimap; Log opens FAF's transmission log. It keeps FAF's contract: missiontext's controls.movieBrackets is this
-- panel while it shows (IsHeadPlaying, OnGamePause's Pause), the same sounds and voice, and at its end the log entry
-- and the sim's OnMovieFinished.

local Group = import('/lua/maui/group.lua').Group
local Movie = import('/lua/maui/movie.lua').Movie
local UIUtil = import('/lua/ui/uiutil.lua')
local WrapText = import('/lua/maui/text.lua').WrapText
local Frame = import('/scfa/modules/lua/ui/remaster/frame.lua')
local Vector = import('/scfa/modules/lua/ui/remaster/vector.lua')
local Glass = import('/scfa/modules/lua/ui/remaster/glass.lua')
local Anim = import('/scfa/modules/lua/ui/launcher/anim.lua')

local P = Vector.Parts
local N = P.N
local Argb = Glass.Argb

--- FAF's sounds and signs per speaker side (missiontext.lua `prefix`), with the side's index in /lua/factions.lua.
local Sides = {
    UEF = { cue = 'UI_Comm_UEF', index = 1 },
    Aeon = { cue = 'UI_Comm_AEON', index = 2 },
    Cybran = { cue = 'UI_Comm_CYB', index = 3 },
    Seraphim = { cue = 'UI_Comm_SER', index = 4 },
    NONE = { cue = 'UI_Comm_UEF' },
}

--- The two sizes (design pixels at 1080 lines): the panel's width, the film's size and where it sits, the text sizes.
local Sizes = {
    small = { w = 282, film = 84, filmY = 34, sign = 16, name = 14.5, nameY = 23, side = 11.5, time = 14, words = 13.5,
        step = 18, cut = 9, bars = 22 },
    big = { w = 392, film = 240, filmY = 46, sign = 20, name = 17, nameY = 30, side = 12.5, time = 18, words = 15.5,
        step = 21, cut = 10, bars = 46 },
}
local kLevels = { 0.3, 0.55, 0.9, 0.7, 1, 0.6, 0.8, 0.45, 0.25, 0.5, 0.35 }

local big = false -- the larger panel was chosen (kept for the next speaker)

local function Skin()
    return Frame.Faction(UIUtil.GetCurrentSkinName and UIUtil.GetCurrentSkinName() or 'uef')
end

--- The speaker's name from the film's file: FA's speakers have a film each (Dostya.sfd, EvaluatorKael.sfd), the
--- tutorial's are X1T_<speaker>_<line>.sfd. Words run together are spaced; a name it can't read is nil.
function SpeakerName(file)
    if type(file) ~= 'string' then
        return nil
    end
    local _, _, stem = string.find(file, '([^/\\]+)%.[sS][fF][dD]$')
    if not stem then
        return nil
    end
    local _, _, tutor = string.find(stem, '^%w+_(%a+)_')
    if tutor then
        return tutor
    end
    if stem == 'AllyCom' then
        return LOC('<LOC scfa_tx_0001>Allied Commander')
    end
    if not string.find(stem, '^%a+%d*$') then
        return nil
    end
    return (string.gsub(stem, '(%l)(%u)', '%1 %2'))
end

--- A line as the campaign writes it, '[speaker] words' (FAF's transmission log reads the name there): the speaker's
--- name and the words; nil and the whole line when it has no speaker.
function SpeakerLine(line)
    local _, close = string.find(line, '^%[[^%]]+%]')
    if not close then
        return nil, line
    end
    local key = string.sub(line, 2, close - 1)
    local name = LOC('<LOC ' .. key .. '>')
    if name == nil or name == '' then
        name = key
    end
    local words = string.gsub(string.sub(line, close + 1), '^[:%s]+', '')
    return name, words
end

local function SideName(side)
    local data = Sides[side] and Sides[side].index and import('/lua/factions.lua').Factions[Sides[side].index]
    if data and data.DisplayName then
        return LOC(data.DisplayName)
    end
    return LOC('<LOC scfa_tx_0002>Allied')
end

local function Clock(seconds)
    seconds = math.max(0, math.floor(seconds or 0))
    return string.format('%d:%02d', math.floor(seconds / 60), math.mod(seconds, 60))
end

--- The hologram over the film, `s` design pixels square at x, y: a glow, scan lines, a slipped band, corner marks.
local function Hologram(T, x, y, s)
    local out = '<rect x="' .. N(x) .. '" y="' .. N(y + s * 0.82) .. '" width="' .. N(s) .. '" height="2" fill="#' ..
        T.core .. '" opacity=".3"/>'
    out = out .. '<ellipse cx="' .. N(x + s / 2) .. '" cy="' .. N(y + s * 0.45) .. '" rx="' .. N(s * 0.55) .. '" ry="' ..
        N(s * 0.5) .. '" fill="#' .. T.glow .. '" opacity=".16" filter="blur(' .. N(s * 0.1) .. ')"/>'
    for row = 0, math.floor(s / 3) - 1 do
        out = out .. '<rect x="' .. N(x) .. '" y="' .. N(y + row * 3) .. '" width="' .. N(s) ..
            '" height="1.2" fill="#000" opacity=".4"/>'
    end
    out = out .. '<rect x="' .. N(x) .. '" y="' .. N(y + s * 0.5) .. '" width="' .. N(s) .. '" height="' ..
        N(s * 0.05) .. '" fill="#' .. T.glow .. '" opacity=".12"/>'
    for _, c in { { x, y, 1, 1 }, { x + s, y, -1, 1 }, { x, y + s, 1, -1 }, { x + s, y + s, -1, -1 } } do
        local a, b, i, j = c[1], c[2], c[3], c[4]
        out = out .. '<path d="M' .. N(a) .. ' ' .. N(b + j * 16) .. 'V' .. N(b) .. 'H' .. N(a + i * 16) ..
            '" fill="none" stroke="#' .. T.core .. '" stroke-width="1.6"/>'
    end
    return out
end

--- A small square button `s` wide at x, y with `icon` (SVG path in 18 x 18), lit under the mouse.
local function IconButton(canvas, list, x, y, s, icon, label, onClick)
    local T = canvas.T
    local looks = {}
    for i, lit in { false, true } do
        local on = lit
        looks[i] = canvas.Picture(list, x - 2, y - 2, s + 4, s + 4, 14, 'txicon' .. s .. icon .. tostring(on), function()
            local k = (s - 18) / 2
            return '<path d="' .. P.Box(x, y, s, s, 5) .. '" fill="#' .. (on and T.glow or '04080a') ..
                '" fill-opacity="' .. (on and '.25' or '.6') .. '" stroke="#' .. (on and T.core or T.dim) .. '"/>' ..
                '<g transform="translate(' .. N(x + k) .. ' ' .. N(y + k) .. ')"><path d="' .. icon ..
                '" fill="none" stroke="#' .. T.core .. '" stroke-width="1.6"/></g>'
        end)
    end
    local Light = Glass.Lights(looks[1], looks[2])
    local hit = canvas.Area(list, x, y, s, s, 20, function(event)
        if event.Type == 'MouseEnter' then
            Light(true)
        elseif event.Type == 'MouseExit' then
            Light(false)
        elseif event.Type == 'ButtonPress' and event.Modifiers.Left then
            onClick()
            return true
        end
    end)
    hit._scfaLabel = label
end

local kLogIcon = 'M3 3h12M3 7h12M3 11h12M3 15h8'
local kBigIcon = 'M1 6V1h5M17 6V1h-5M1 12v5h5M17 12v5h-5'
local kSmallIcon = 'M6 1v5H1M12 1v5h5M6 17v-5H1M12 17v-5h5'

--- Where the panel goes: under the minimap (the larger one beside it), in a cinematic at the bottom left; FAF's own
--- place when the minimap is hidden or the panel would leave the screen.
local function Place(root, w, h)
    local frame = GetFrame(0)
    local px = Glass.Px()
    local W, H = math.floor(w * px), math.floor(h * px)
    root.Width:Set(W)
    root.Height:Set(H)
    if import('/lua/ui/game/gamemain.lua').IsNISMode() then
        root.Left:Set(function() return frame.Left() + math.floor(20 * px) end)
        root.Top:Set(function() return frame.Bottom() - H - math.floor(14 * px) end)
        return
    end
    local ok, mm = pcall(function() return import('/lua/ui/game/minimap.lua').controls.displayGroup end)
    if ok and mm and not IsDestroyed(mm) and not mm:IsHidden() then
        if big and mm.Right() + math.floor(12 * px) + W <= frame.Right() then
            root.Left:Set(function() return mm.Right() + math.floor(12 * px) end)
            root.Top:Set(function() return mm.Top() end)
            return
        end
        if not big and mm.Bottom() + math.floor(8 * px) + H <= frame.Bottom() then
            root.Left:Set(function() return mm.Left() end)
            root.Top:Set(function() return mm.Bottom() + math.floor(8 * px) end)
            return
        end
    end
    root.Left:Set(function() return frame.Left() + math.floor(10 * px) end)
    root.Top:Set(function() return frame.Top() + math.floor(147 * px) end)
end

--- Builds the panel's parts for the current size; the film stays (it is the root's own child).
local function Build(root)
    local S = big and Sizes.big or Sizes.small
    local canvas = root.canvas
    local T = canvas.T
    if root.list then
        canvas.Clear(root.list)
    end
    local list = {}
    root.list = list
    local w, fs, fy = S.w, S.film, S.filmY
    local fx = 12
    -- the words, wrapped to the panel
    local first = canvas.Text(list, 13, 0, '', S.words, 'ffeef4f5')
    local lines = WrapText(root.words, (w - 26) * Glass.Px(), function(t) return first:GetStringAdvance(t) end)
    local n = math.max(1, table.getn(lines))
    local wordsY = fy + fs + (big and 30 or 22)
    local h = wordsY + (n - 1) * S.step + (big and 30 or 24)
    Place(root, w, h)
    canvas.Glass(w, h, S.cut)
    canvas.Picture(list, -12, -12, w + 24, h + 24, 1, 'txframe' .. w .. 'x' .. h, function()
        local d = P.Box(0, 0, w, h, S.cut)
        return P.Glass(d, 0.94) .. P.Coat(d, 0.45) ..
            P.Wash(T, d, big and 16 or 12, big and 0.18 or 0.16) .. P.Tube(T, d, big and 1.4 or 1.3, big and 0.95 or 0.9) ..
            P.Bracket(T, w + 6, 14, h - 28, 1, 8) ..
            '<path d="M13 ' .. N(h - (big and 16 or 9)) .. 'H' .. N(w - 13) .. '" stroke="#' .. T.dim ..
            '" stroke-width="1.4" opacity=".6"/>'
    end)
    -- the film and the hologram over it
    local px = Glass.Px()
    canvas.Pin(root.movie, fx, fy, fs, fs)
    canvas.Depth(root.movie, 4)
    canvas.Solid(list, fx, fy, fs, fs, 3, 'ff020608')
    root.holo = canvas.Picture(list, fx - 2, fy - 2, fs + 4, fs + 4, 6, 'txholo' .. fs, function()
        return Hologram(T, fx, fy, fs)
    end)
    -- who speaks
    canvas.Sign(list, root.sideIndex and root.sideIndex - 1 or 0, 'ff' .. T.core, fx, big and 13 or 10, S.sign, 8)
    canvas.Text(list, fx + S.sign + 8, S.nameY, root.name, S.name, 'ffffffff', true)
    -- beside the film: what it is, the side, the voice, the time, the buttons
    local cx = fx + fs + (big and 14 or 12)
    local cw = w - 12 - cx
    local barsY = fy + (big and 112 or 32)
    if big then
        canvas.Text(list, cx, fy + 14, LOC('<LOC scfa_tx_0003>Transmission'), S.side, Argb(T.glow), true)
        canvas.Text(list, cx, fy + 32, root.side, S.side, Argb(T.soft))
    else
        canvas.Text(list, cx, fy + 11, root.side, S.side, Argb(T.soft))
    end
    root.bars = {}
    local step = cw / table.getn(kLevels)
    for i, level in kLevels do
        local bar = canvas.Solid(list, cx + (i - 1) * step, barsY - S.bars * level / 2, step - 2.5, S.bars * level, 9,
            Argb(T.glow, 0.5 + level * 0.5))
        bar.cy, bar.max, bar.level = barsY, S.bars, level
        table.insert(root.bars, bar)
    end
    local timeY = fy + (big and 168 or 66)
    root.time = canvas.Text(list, cx, timeY, Clock(root.played), S.time, 'ffffffff', true)
    canvas.Text(list, cx + (big and 46 or 34), timeY, '/ ' .. Clock(root.length), big and 13.5 or 11.5, Argb(T.soft))
    if big then
        IconButton(canvas, list, cx + cw - 30, fy - 2, 30, kSmallIcon, 'Back to the small panel', function()
            big = false
            Build(root)
        end)
        IconButton(canvas, list, cx + cw - 30, fy + 196, 30, kLogIcon, 'Transmission log', function()
            import('/lua/ui/game/transmissionlog.lua').ToggleTransmissionLog()
        end)
    else
        IconButton(canvas, list, w - 12 - 58, fy + 54, 26, kLogIcon, 'Transmission log', function()
            import('/lua/ui/game/transmissionlog.lua').ToggleTransmissionLog()
        end)
        IconButton(canvas, list, w - 12 - 26, fy + 54, 26, kBigIcon, 'Enlarge', function()
            big = true
            Build(root)
        end)
    end
    -- the words, and how far the line has got
    first:SetText(lines[1] or '')
    first.Top:Set(function() return root.Top() + math.floor((wordsY - S.words * 0.8) * px) end)
    root.wordLines = { first }
    for i = 2, n do
        table.insert(root.wordLines, canvas.Text(list, 13, wordsY + (i - 1) * S.step, lines[i], S.words, 'ffeef4f5'))
    end
    local lineY = h - (big and 16 or 9)
    root.progress = canvas.Solid(list, 13, lineY - 1, 1, 2, 10, 'ff' .. T.core)
    root.progressWidth = w - 26
    root.progress.Width:Set(math.max(1, math.floor(root.progressWidth * px * root:Done())))
    for _, t in root.wordLines do
        t:SetAlpha(root.wordsShown and 1 or 0)
    end
end

--- Shows `movie` ({ film, voice bank, voice cue, side }) with `text` ({ words }); `onEnd()` once it has gone.
function Play(movie, text, onEnd)
    local frame = GetFrame(0)
    local root = Group(frame)
    root.Depth:Set(frame:GetTopmostDepth() + 1)
    root:DisableHitTest()
    root.scfaGlass = true
    root.canvas = Glass.Canvas(root, Skin())
    local side = Sides[movie[4]] and movie[4] or 'NONE'
    root.sideIndex = Sides[side].index
    root.side = SideName(side)
    root.name, root.words = SpeakerLine(LOC(text and text[1] or ''))
    root.name = root.name or SpeakerName(movie[1]) or LOC('<LOC scfa_tx_0003>Transmission')
    root.length = GetMovieDuration(movie[1]) or 0
    root.played = 0
    root.playing = false
    root._paused = false
    root.Done = function(self)
        return self.length > 0 and math.min(1, self.played / self.length) or 0
    end

    root.movie = Movie(root, movie[1])
    root.movie:SetAlpha(0)
    root.movie:DisableHitTest()
    Build(root)
    root:SetAlpha(0, true)
    root.movie:SetAlpha(0)

    local cue = Sides[side].cue
    -- `control`'s alpha from `from` to `to` over `seconds`; a pause holds it where it is
    local function Fade(control, from, to, seconds, children)
        local elapsed, last = 0, GetSystemTimeSeconds()
        while true do
            if IsDestroyed(control) then
                return false
            end
            local now = GetSystemTimeSeconds()
            if not root._paused then
                elapsed = elapsed + (now - last)
            end
            last = now
            local k = math.min(1, elapsed / seconds)
            control:SetAlpha(from + (to - from) * k, children)
            if k >= 1 then
                return true
            end
            WaitFrames(1)
        end
    end

    -- The frame opens from a bright line in its middle and folds back to it (Control:Transition).
    local function Fold(open, seconds)
        root:SetAlpha(1, true)
        root.movie:SetAlpha(open and 0 or 1)
        for _, t in root.wordLines do
            t:SetAlpha(open and 0 or 1)
        end
        if Anim.Moves() then
            local from, to = open and 0.02 or 1, open and 1 or 0.02
            root:Transition({ alpha = open and { 0.6, 1 } or { 1, 0.5 }, scaley = { from, to }, seconds = seconds,
                ease = open and 'out' or 'in' })
            WaitSeconds(seconds)
        end
        return not IsDestroyed(root)
    end

    local function Finish()
        if root.closing then
            return
        end
        root.closing = true
        root.playing = false
        PlaySound(Sound { Bank = 'Interface', Cue = cue .. '_Out' })
        root.thread = ForkThread(function()
            if root.Transition then Fold(false, 0.3) else Fade(root, 1, 0, 0.35, true) end
            if not IsDestroyed(root) then
                root:Destroy()
            end
            if onEnd then
                onEnd()
            end
        end)
    end

    root.movie.OnFinished = function(self)
        if not self:IsLoaded() and self.loadCheck == nil then
            self.loadCheck = true
            ForkThread(function()
                WaitSeconds(root.length)
                Finish()
            end)
            return
        end
        Finish()
    end

    root.Pause = function(self, state)
        PauseVoice('VO', state)
        self._paused = state
        if self.playing then
            if state then self.movie:Stop() else self.movie:Play() end
        end
    end

    root:SetNeedsFrameUpdate(true)
    root.OnFrame = function(self, delta)
        if self._paused or not self.playing then
            return
        end
        self.played = self.played + delta
        self.time:SetText(Clock(self.played))
        self.progress.Width:Set(math.max(1, math.floor(self.progressWidth * Glass.Px() * self:Done())))
        local now = GetSystemTimeSeconds()
        local px = Glass.Px()
        for i, bar in self.bars do
            local v = 0.25 + 0.75 * math.abs(math.sin(now * (5 + i * 0.7) + i * 1.3)) * bar.level
            local hgt = math.max(1, math.floor(bar.max * v * px))
            bar.Height:Set(hgt)
            bar.Top:Set(self.Top() + math.floor(bar.cy * px - hgt / 2))
        end
    end

    -- opens: the panel, then the film flickers on and the words come; the voice with the film
    PlaySound(Sound { Bank = 'Interface', Cue = cue .. '_In' })
    root.thread = ForkThread(function()
        if root.Transition then
            if not Fold(true, 0.3) then
                return
            end
        elseif not Fade(root, 0, 1, 0.3, true) then
            return
        end
        for _, t in root.wordLines do
            t:SetAlpha(0)
        end
        root.movie:SetAlpha(0)
        for _, a in { 0.75, 0.25, 1 } do
            if IsDestroyed(root) then
                return
            end
            root.movie:SetAlpha(a)
            WaitSeconds(0.05)
        end
        if IsDestroyed(root) or root.closing then
            return
        end
        root.playing = true
        root.movie:Play()
        root.movie.sound = PlayVoice(Sound { Bank = movie[2], Cue = movie[3] }, true)
        root.wordsShown = true
        for _, t in root.wordLines do
            Fade(t, 0, 1, 0.2)
        end
    end)
    return root
end

--- FAF's SetLayout (a new layout, a cinematic starting or ending): the panel placed and built again.
function Relayout(root)
    if root and not IsDestroyed(root) and not root.closing then
        Build(root)
    end
end
