-- The launcher's motion: short eased tweens on a control's opacity and position, all driven from one frame update
-- (a hidden control on the root whose OnFrame runs while any tween does). What moves, and why:
--   * a page coming in fades in and slides a little from the side it comes from, so the player sees where they went;
--   * a dialog fades in and rises a little; its cover darkens with it;
--   * a list's rows fade in one after another when the list fills, so new content reads as new;
--   * a toast fades in.
-- Every tween is short (120 to 260 ms) and eases out (fast start, soft stop), and none blocks input: a click during a
-- tween acts on the end state. "Reduce motion" (Options, scfa_reduce_motion, or the startup switch /reducemotion)
-- puts everything at its end at once.

local LayoutHelpers = import('/lua/maui/layouthelpers.lua')
local Group = import('/lua/maui/group.lua').Group
local Prefs = import('/lua/user/prefs.lua')

local driver = false
local tweens = {}
local count = 0

--- Easing curves on 0..1.
Ease = {
    out = function(t)
        local u = 1 - t
        return 1 - u * u * u
    end,
    inOut = function(t)
        if t < 0.5 then
            return 4 * t * t * t
        end
        local u = -2 * t + 2
        return 1 - u * u * u / 2
    end,
    linear = function(t) return t end,
}

--- Whether motion is off: the player's option, or the startup switch.
function ReduceMotion()
    if HasCommandLineArg('/reducemotion') then
        return true
    end
    local value = Prefs.GetOption('scfa_reduce_motion')
    return value == true or value == 1 or value == 'on'
end

local function Step(delta)
    -- The finished ones' done() run after the walk: a done() may start the next tween (a fade out after a fade in),
    -- and a table must not get new keys while it is walked.
    local finished = {}
    for key, tween in tweens do
        tween.elapsed = tween.elapsed + delta
        local progress = math.min(1, tween.elapsed / tween.duration)
        if progress > 0 then
            local ok = pcall(tween.apply, tween.ease(progress))
            if not ok then
                progress = 1
            end
        end
        if progress >= 1 then
            table.insert(finished, { key = key, tween = tween })
        end
    end
    for _, entry in finished do
        if tweens[entry.key] == entry.tween then
            tweens[entry.key] = nil
            count = count - 1
        end
    end
    for _, entry in finished do
        if entry.tween.done then
            pcall(entry.tween.done)
        end
    end
    if count <= 0 and driver then
        count = 0
        driver:SetNeedsFrameUpdate(false)
    end
end

--- Makes the driver on `root` (once; the launcher's root).
function Attach(root)
    if driver then
        driver:Destroy()
    end
    tweens = {}
    count = 0
    driver = Group(root, 'launcher motion')
    driver:DisableHitTest()
    LayoutHelpers.AtLeftTopIn(driver, root)
    driver.Width:Set(1)
    driver.Height:Set(1)
    driver.OnFrame = function(self, delta)
        Step(delta)
    end
    driver.OnDestroy = function(self)
        driver = false
        tweens = {}
        count = 0
    end
end

-- Until this time (GetSystemTimeSeconds) tweens land at once unless opts.always: a launcher built again for the
-- battle's load shows what was already on screen, so its pages and rows must not come in a second time.
local quietUntil = 0

--- Tweens land at once for the next `seconds` (Run's opts.always still move).
function Quiet(seconds)
    quietUntil = GetSystemTimeSeconds() + (seconds or 0.5)
end

--- Runs apply(eased progress 0..1) over `seconds` (after `delay`), then done(); a later tween with the same key
--- takes this one's place. With motion off, or no driver, apply(1) and done() run at once; so they do in a Quiet
--- time unless opts.always.
function Run(key, seconds, apply, done, opts)
    opts = opts or {}
    if tweens[key] then
        local old = tweens[key]
        tweens[key] = nil
        count = count - 1
        if old.done then
            pcall(old.done)
        end
    end
    if ReduceMotion() or not driver or seconds <= 0 or (not opts.always and GetSystemTimeSeconds() < quietUntil) then
        pcall(apply, 1)
        if done then
            pcall(done)
        end
        return
    end
    pcall(apply, 0)
    tweens[key] = { duration = seconds, elapsed = -(opts.delay or 0), apply = apply, done = done,
        ease = opts.ease or Ease.out }
    count = count + 1
    driver:SetNeedsFrameUpdate(true)
end

--- How many tweens run (tests).
function Running()
    return count
end

--- Fades `control` (and its children) in from transparent.
function FadeIn(control, seconds, delay)
    Run(control, seconds or 0.18, function(t)
        control:SetAlpha(t, true)
    end, function()
        control:SetAlpha(1, true)
    end, { delay = delay })
end

--- A page coming in: from `from` units to its side (positive: from the right), fading in, over its parent's place.
--- The page's left and right edges return to `parent`'s at the end.
function PageIn(page, parent, from)
    local offset = 0
    local Scale = LayoutHelpers.ScaleNumber
    page.Left:Set(function() return parent.Left() + offset end)
    page.Right:Set(function() return parent.Right() + offset end)
    Run(page, 0.22, function(t)
        offset = math.floor(Scale(from or 24) * (1 - t))
        page.Left:Set(function() return parent.Left() + offset end)
        page.Right:Set(function() return parent.Right() + offset end)
        page:SetAlpha(t, true)
    end, function()
        page.Left:Set(parent.Left)
        page.Right:Set(parent.Right)
        page:SetAlpha(1, true)
    end)
end

--- A dialog opening: its cover darkens in and its panel rises a little into place while it fades in.
--- `place(panel, rise)`, when given, puts the panel where it rests, `rise` pixels lower while it comes in; else it
--- rests in the middle of `root`.
function DialogIn(cover, panel, root, place)
    local Scale = LayoutHelpers.ScaleNumber
    Run(cover, 0.2, function(t)
        cover:SetAlpha(t, true)
        local rise = math.floor(Scale(16) * (1 - t))
        if place then
            place(panel, rise)
        else
            panel.Top:Set(function() return root.Top() + math.floor((root.Height() - panel.Height()) / 2) + rise end)
        end
    end, function()
        cover:SetAlpha(1, true)
        if place then
            place(panel, 0)
        else
            LayoutHelpers.AtCenterIn(panel, root)
        end
    end)
end

--- Rows filling a list: each fades in a little after the one above it (at most `limit` rows staggered).
function RowsIn(rows, limit)
    for i, row in rows do
        if i > (limit or 12) then
            break
        end
        local control = row
        Run(control, 0.16, function(t)
            control:SetAlpha(t, true)
        end, function()
            control:SetAlpha(1, true)
        end, { delay = (i - 1) * 0.02 })
    end
end
