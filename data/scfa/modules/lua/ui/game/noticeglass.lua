-- Remastered UI look (Options > Interface): what the game announces, as the design draws it (social.js notice(),
-- resultBanner()). A notice is a glass bar under the top menu with the title between the light's lines and, when
-- there is one, a line under it; it fades in, stays as long as FAF's announcement would, and fades out. The player's
-- own result is a banner in the middle with the way to the score, for a few seconds.

local Group = import('/lua/maui/group.lua').Group
local UIUtil = import('/lua/ui/uiutil.lua')
local Frame = import('/scfa/modules/lua/ui/remaster/frame.lua')
local Vector = import('/scfa/modules/lua/ui/remaster/vector.lua')
local Glass = import('/scfa/modules/lua/ui/remaster/glass.lua')
local UI = import('/scfa/modules/lua/ui/core/ui.lua')
local Anim = import('/scfa/modules/lua/ui/launcher/anim.lua')
local Opening = import('/scfa/modules/lua/ui/remaster/opening.lua')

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

-- Fades `panel` from `from` to `to` over `seconds`; one that comes also drops `drop` design pixels into its place.
local function Fade(panel, from, to, seconds, drop)
    if panel.Transition then
        panel:SetAlpha(1, true)
        if Anim.Moves() then
            panel:Transition({ alpha = { from, to }, y = { -(drop or 0) * Glass.Px(), 0 }, seconds = seconds,
                ease = to > from and 'out' or 'in' })
            WaitSeconds(seconds)
        end
        return
    end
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
    canvas.opening = Opening.New() -- the title and its lines unfold
    local list = {}
    local hasBody = body ~= nil and body ~= ''
    -- the title first: the bar is as wide as it needs (ui.lua Glass nodes, in drawing order)
    local text = UI.Glass(canvas, list, {
        { 'text', id = 'title', text = title or '', size = 22, color = 'fff4fbfc', face = 'title', align = 'middle',
            at = { x = 0, y = 42 } },
    }).title
    local tw = text.Width() / Glass.Px()
    local w = math.max(hasBody and 620 or 600, math.ceil(tw + 220))
    local h = hasBody and 104 or 66
    Place(panel, 960, kTop, w, h)
    local px = Glass.Px()
    local ox = math.floor(w / 2 * px)
    text.Left:Set(function() return panel.Left() + ox - math.floor(text.Width() / 2) end)
    UI.Glass(canvas, list, {
        { 'glass', w = w, h = h, cut = 12 },
        { 'picture', key = 'nframe', depth = 1, at = { x = -12, y = -12, w = w + 24, h = h + 24 }, body = function()
            local d = P.Box(0, 0, w, h, 12)
            return P.Glass(d, 0.92) .. P.Coat(d, 0.45) .. P.Wash(T, d, 18, 0.2) ..
                P.Tube(T, d, 1.3, 0.9)
        end },
        { 'picture', key = 'ntitle', depth = 5, at = { x = 18, y = 28, w = w - 36, h = 16 }, body = function()
            return P.HoloTitle(T, w / 2, 42 - 22 * 0.34, w - 60, tw / 2 + 24)
        end },
        hasBody and { 'text', text = body, size = 15, color = Argb(T.text), align = 'middle', at = { x = w / 2, y = 78 } }
            or { 'custom', make = function() end },
    })
    Opening.Sweep(canvas, 8, 6, w - 16, h - 12, 0.12, 0.4)
    local entry = { panel = panel, list = list }
    notice = entry
    panel:SetAlpha(0, true)
    if hidden then
        panel:Hide()
    end
    entry.thread = ForkThread(function()
        Fade(panel, 0, 1, 0.25, 14)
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
    canvas.Open(w, h)
    UI.Glass(canvas, list, {
        { 'glass', w = w, h = h, cut = 'menuwin' },
        { 'picture', key = 'rframe', depth = 1, at = { x = -22, y = -14, w = w + 44, h = h + 28 }, body = function()
            local d = P.Notched(0, 0, w, h, 18, 110, 6)
            return '<path d="' .. d .. '" fill="#000" opacity=".6" filter="blur(9)"/>' .. P.Glass(d, 0.9, 0) ..
                P.Coat(d, 0.4) .. P.Wash(T, d, 30, 0.3) .. P.Tube(L, d, 1.5, 1) ..
                P.Bracket(L, -8, 28, h - 56, -1, 16) .. P.Bracket(L, w + 8, 28, h - 56, 1, 16)
        end },
        { 'area', depth = 2, at = { x = 0, y = 0, w = w, h = h }, on = function(event) return event.Type == 'ButtonPress' end },
        { 'text', text = won and LOC('<LOC scfa_note_0001>Victory!') or LOC('<LOC scfa_note_0002>Defeat'), size = 46,
            color = 'ff' .. L.core, face = 'title', align = 'middle', at = { x = w / 2, y = 70 } },
        { 'text', text = won and LOC('<LOC scfa_note_0003>You have won the battle') or
            LOC('<LOC scfa_note_0004>You have been defeated'), size = 16, color = Argb(T.text), align = 'middle',
            at = { x = w / 2, y = 102 } },
        { 'button', label = LOC('<LOC _Score>Score'), size = 18, at = { x = w / 2 - 90, y = 118, w = 180, h = 44 },
            look = { rim = not won and 'ff5a4a' or nil, c = 8, inset = 6, color = 'ffeef8fa' }, onClick = function()
                if banner then
                    Remove(banner)
                    banner = false
                end
                if onScore then
                    onScore()
                end
            end },
    })
    local entry = { panel = panel, list = list }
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
