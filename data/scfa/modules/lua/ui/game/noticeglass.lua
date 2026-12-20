-- Remastered UI look (Options > Interface): what the game announces, as the design draws it (social.js notice(),
-- resultBanner()). A notice is a glass bar under the top menu with the title between the light's lines and, when
-- there is one, a line under it; it fades in, stays as long as FAF's announcement would, and fades out. The player's
-- own result is a banner in the middle with the way to the score, for a few seconds.

local Group = import('/lua/maui/group.lua').Group
local UIUtil = import('/lua/ui/uiutil.lua')
local Frame = import('/scfa/modules/lua/ui/remaster/frame.lua')
local Vector = import('/scfa/modules/lua/ui/remaster/vector.lua')
local Glass = import('/scfa/modules/lua/ui/remaster/glass.lua')

local P = Vector.Parts
local N = P.N
local Argb = Glass.Argb

local kTop = 126
local notice = false -- the notice on screen: { panel, thread }
local banner = false -- the result banner on screen
local hidden = false -- the game's interface is hidden (FAF's Contract / Expand)

local function Skin()
    return Frame.Faction(UIUtil.GetCurrentSkinName and UIUtil.GetCurrentSkinName() or 'uef')
end

local function Layer(depth)
    local frame = GetFrame(0)
    local panel = Group(frame)
    panel.Depth:Set(function() return frame.Depth() + depth end)
    panel:DisableHitTest()
    return panel
end

local function Place(panel, cx, y, w, h)
    local frame = GetFrame(0)
    local px = Glass.Px()
    panel.Left:Set(function() return frame.Left() + math.floor(frame.Width() / 2 + (cx - 960 - w / 2) * px) end)
    panel.Top:Set(function() return frame.Top() + math.floor(y * px) end)
    panel.Width:Set(math.floor(w * px))
    panel.Height:Set(math.floor(h * px))
end

-- Fades `panel` from `from` to `to` over `seconds`.
local function Fade(panel, from, to, seconds)
    local steps = math.max(1, math.floor(seconds / 0.03))
    for i = 1, steps do
        if IsDestroyed(panel) then
            return
        end
        panel:SetAlpha(from + (to - from) * i / steps, true)
        WaitSeconds(seconds / steps)
    end
end

local function Remove(entry)
    if entry and entry.thread then
        KillThread(entry.thread)
        entry.thread = false
    end
    if entry and not IsDestroyed(entry.panel) then
        entry.panel:Destroy()
    end
end

--- Takes the notice off at once (a new announcement replaces it, as FAF's do).
function Abort()
    Remove(notice)
    notice = false
end

--- A notice: `title`, and `body` under it when given; stays `hold` seconds, then `onComplete`.
function Notice(title, body, hold, onComplete)
    Abort()
    local panel = Layer(3800)
    local canvas = Glass.Canvas(panel, Skin())
    local T = canvas.T
    local list = {}
    local hasBody = body ~= nil and body ~= ''
    local text = canvas.Text(list, 0, 42, title or '', 22, 'fff4fbfc', 'title', 'middle')
    local tw = text.Width() / Glass.Px()
    local w = math.max(hasBody and 620 or 600, math.ceil(tw + 220))
    local h = hasBody and 104 or 66
    Place(panel, 960, kTop, w, h)
    local px = Glass.Px()
    local ox = math.floor(w / 2 * px)
    text.Left:Set(function() return panel.Left() + ox - math.floor(text.Width() / 2) end)
    canvas.Glass(w, h, 12)
    canvas.Picture(list, -12, -12, w + 24, h + 24, 1, 'nframe', function()
        local d = P.Box(0, 0, w, h, 12)
        return P.Glass(d, 0.92) .. '<path d="' .. d .. '" fill="#05090b" opacity=".45"/>' .. P.Wash(T, d, 18, 0.2) ..
            P.Tube(T, d, 1.3, 0.9)
    end)
    canvas.Picture(list, 18, 28, w - 36, 16, 5, 'ntitle', function()
        return P.HoloTitle(T, w / 2, 42 - 22 * 0.34, w - 60, tw / 2 + 24)
    end)
    if hasBody then
        canvas.Text(list, w / 2, 78, body, 15, Argb(T.text), false, 'middle')
    end
    local entry = { panel = panel }
    notice = entry
    panel:SetAlpha(0, true)
    if hidden then
        panel:Hide()
    end
    entry.thread = ForkThread(function()
        Fade(panel, 0, 1, 0.25)
        WaitSeconds(hold or 3)
        Fade(panel, 1, 0, 0.35)
        entry.thread = false
        if notice == entry then
            notice = false
        end
        if not IsDestroyed(panel) then
            panel:Destroy()
        end
        if onComplete then
            onComplete()
        end
    end)
    return entry
end

--- The player's own result: `won`, and `onScore` for the banner's Score button. Leaves after `hold` seconds.
function Result(won, onScore, hold)
    if banner then
        Remove(banner)
        banner = false
    end
    local panel = Layer(3850)
    local skin = Skin()
    local canvas = Glass.Canvas(panel, skin)
    local T = canvas.T
    local L = won and T or { glow = 'ff5a4a', core = 'ffd9d3' }
    local list = {}
    local w, h = 640, 176
    Place(panel, 960, 400, w, h)
    canvas.Glass(w, h, 'menuwin')
    canvas.Picture(list, -22, -14, w + 44, h + 28, 1, 'rframe', function()
        local d = P.Notched(0, 0, w, h, 18, 110, 6)
        return '<path d="' .. d .. '" fill="#000" opacity=".6" filter="blur(9)"/>' .. P.Glass(d, 0.9, 0) ..
            '<path d="' .. d .. '" fill="#05090b" opacity=".4"/>' .. P.Wash(T, d, 30, 0.3) .. P.Tube(L, d, 1.5, 1) ..
            P.Bracket(L, -8, 28, h - 56, -1, 16) .. P.Bracket(L, w + 8, 28, h - 56, 1, 16)
    end)
    canvas.Area(list, 0, 0, w, h, 2, function(event) return event.Type == 'ButtonPress' end)
    canvas.Text(list, w / 2, 70, won and LOC('<LOC scfa_note_0001>Victory!') or LOC('<LOC scfa_note_0002>Defeat'), 46,
        'ff' .. L.core, 'title', 'middle')
    canvas.Text(list, w / 2, 102, won and LOC('<LOC scfa_note_0003>You have won the battle') or
        LOC('<LOC scfa_note_0004>You have been defeated'), 16, Argb(T.text), false, 'middle')
    canvas.Button(list, w / 2 - 90, 118, 180, 44, LOC('<LOC _Score>Score'), 18, function()
        if banner then
            Remove(banner)
            banner = false
        end
        if onScore then
            onScore()
        end
    end, { rim = not won and 'ff5a4a' or nil, c = 8, inset = 6, color = 'ffeef8fa' })
    local entry = { panel = panel }
    banner = entry
    panel:SetAlpha(0, true)
    if hidden then
        panel:Hide()
    end
    entry.thread = ForkThread(function()
        Fade(panel, 0, 1, 0.3)
        WaitSeconds(hold or 8)
        Fade(panel, 1, 0, 0.4)
        entry.thread = false
        if banner == entry then
            banner = false
        end
        if not IsDestroyed(panel) then
            panel:Destroy()
        end
    end)
    return entry
end

--- FAF's Contract / Expand: the game's interface hidden or shown again.
function SetHidden(hide)
    hidden = hide
    for _, entry in { notice, banner } do
        if entry and not IsDestroyed(entry.panel) then
            if hide then entry.panel:Hide() else entry.panel:Show() end
        end
    end
end

--- What is on screen (tests).
function Current()
    return notice, banner
end
