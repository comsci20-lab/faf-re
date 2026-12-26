-- Remastered UI look (Options > Interface): how a window opens, as the design plays it (ANIMATIONS.md of the design,
-- "Window opens"): two lights run from the middle of the top edge down both sides to the middle of the bottom, a band of
-- light sweeps down the glass, the title unfolds from its middle, and the buttons unfold one after another. The engine
-- moves all of it as drawn (Control:Transition), so no Lua runs each frame and every button can be clicked from the
-- start. The window itself fades and rises (anim.lua DialogIn). None of it plays with "Reduce motion".

local Anim = import('/scfa/modules/lua/ui/launcher/anim.lua')

local kBuild = 0.6 -- parts drawn within this long after the start belong to the opening window
local kUnfold = { alpha = { 0, 1 }, scalex = { 0.03, 1 } }
local kTitleDelay, kButtonDelay, kButtonStep, kUnfoldSeconds = 0.1, 0.2, 0.04, 0.34
local kRimDelay, kRimSeconds, kBackSeconds = 0.06, 0.36, 0.12

--- Unfolds `control` from a line in its middle to its width, after `delay` seconds.
function Unfold(control, delay, seconds)
    if control.Transition and Anim.Moves() then
        control:Transition({ alpha = kUnfold.alpha, scalex = kUnfold.scalex, seconds = seconds or kUnfoldSeconds,
            delay = delay or 0 })
    end
end

-- Destroys `control` when its transition ends, then runs `after`.
local function Once(control, spec, after)
    spec.notify = true
    control.OnTransitionDone = function(self)
        self:Destroy()
        if after then
            after()
        end
    end
    control:Transition(spec)
end

--- A band of light that runs down the `w` x `h` design pixels at x, y of `canvas` once.
function Sweep(canvas, x, y, w, h, delay, seconds)
    if not canvas.panel.Transition or not Anim.Moves() then
        return
    end
    local high = math.min(30, h / 2)
    local band = canvas.Picture({}, x, y, w, high, 11, 'opsweep', function()
        local lines = ''
        for i = 0, math.floor(high / 3) - 1 do
            lines = lines .. '<rect x="' .. x .. '" y="' .. (y + i * 3) .. '" width="' .. w .. '" height="1.4" fill="#' ..
                canvas.T.core .. '" opacity="' .. string.format('%.2f', 0.5 * (i + 1) / (high / 3)) .. '"/>'
        end
        return lines
    end)
    Once(band, { y = { 0, (h - high) * import('/scfa/modules/lua/ui/remaster/glass.lua').Px() }, alpha = { 0.6, 0 },
        seconds = seconds, delay = delay, ease = 'linear' })
end

-- The light on the rim: along the top from the middle, down a side, along the bottom to the middle; `k` is the side.
local function Rim(canvas, W, H, k)
    local px = import('/scfa/modules/lua/ui/remaster/glass.lua').Px()
    local T, long = canvas.T, math.min(130, W / 4, H / 3)
    local function Light(x, y, w, h, line)
        return canvas.Picture({}, x, y, w, h, 25, 'oprim', function()
            return '<path d="' .. line .. '" stroke="#' .. T.glow .. '" stroke-width="7" stroke-linecap="round" ' ..
                'opacity=".6" filter="blur(3)"/><path d="' .. line .. '" stroke="#ffffff" stroke-width="2" ' ..
                'stroke-linecap="round"/>'
        end)
    end
    local function N(v) return string.format('%.1f', v) end
    local function Along(x, y) -- a light lying on an edge, from x
        return Light(x - 12, y - 10, long + 24, 20, 'M' .. N(x) .. ' ' .. N(y) .. 'h' .. N(long))
    end
    local all = W + H
    local half, side = kRimSeconds * (W / 2) / all, kRimSeconds * H / all
    local x = k > 0 and W - 2 or 2
    local far = k > 0 and W - long - 8 or 8 -- where the light lies when it reaches the corner
    local middle = W / 2 - long / 2
    local top = Along(middle, 3)
    Once(top, { x = { 0, (far - middle) * px }, seconds = half, delay = kRimDelay, ease = 'linear' }, function()
        local down = Light(x - 10, 8, 20, long + 24, 'M' .. N(x) .. ' 20v' .. N(long))
        Once(down, { y = { 0, (H - long - 40) * px }, seconds = side, ease = 'linear' }, function()
            local bottom = Along(far, H - 3)
            Once(bottom, { x = { 0, (middle - far) * px }, alpha = { 1, 0.2 }, seconds = half, ease = 'linear' })
        end)
    end)
end

-- The panels of the windows whose rim was lit; what Close needs is kept on the panel, so the list keeps none alive.
local lit = setmetatable({}, { __mode = 'k' })

--- The windows in `root` go (anim.lua DialogOut): the light runs back up both sides while they fade.
function Close(root)
    for panel in lit do
        local at = not IsDestroyed(panel) and panel or nil
        while at and at ~= root do
            at = at:GetParent()
        end
        if at then
            lit[panel] = nil
            local window = panel._scfaLit
            local canvas, W, H = window[1], window[2], window[3]
            local px = import('/scfa/modules/lua/ui/remaster/glass.lua').Px()
            local T, long = canvas.T, math.min(130, H / 3)
            for _, x in { 2, W - 2 } do
                local line = 'M' .. string.format('%.1f', x) .. ' ' .. string.format('%.1f', H - long - 20) .. 'v' ..
                    string.format('%.1f', long)
                local light = canvas.Picture({}, x - 10, H - long - 32, 20, long + 24, 25, 'opback', function()
                    return '<path d="' .. line .. '" stroke="#' .. T.glow .. '" stroke-width="7" stroke-linecap="round" ' ..
                        'opacity=".6" filter="blur(3)"/><path d="' .. line .. '" stroke="#ffffff" stroke-width="2" ' ..
                        'stroke-linecap="round"/>'
                end)
                Once(light, { y = { 0, -(H - long - 40) * px }, alpha = { 1, 0.7 }, seconds = kBackSeconds, ease = 'in' })
            end
        end
    end
end

--- What a window that opens now keeps (canvas.opening): until when its new parts unfold, and how many buttons did.
function New()
    return { ends = GetSystemTimeSeconds() + kBuild, buttons = 0 }
end

--- `canvas`'s window of `W` x `H` design pixels opens now: plays the lights and the sweep, and what is drawn next
--- (canvas.Button, a title) unfolds.
function Play(canvas, W, H)
    if not canvas.panel.Transition or not Anim.Moves() then
        return
    end
    canvas.opening = New()
    canvas.panel._scfaLit = { canvas, W, H }
    lit[canvas.panel] = true
    Rim(canvas, W, H, 1)
    Rim(canvas, W, H, -1)
    Sweep(canvas, 12, 8, W - 24, H - 16, 0.1, 0.46)
end

--- Whether `canvas`'s window is opening: its parts are being drawn for the first time.
function Opening(canvas)
    return canvas.opening ~= nil and GetSystemTimeSeconds() < canvas.opening.ends
end

--- The parts of the window's title.
function Title(canvas, control)
    if Opening(canvas) then
        Unfold(control, kTitleDelay)
    end
end

--- The parts of the window's next button.
function Button(canvas, ...)
    if Opening(canvas) then
        for i = 1, arg.n do
            Unfold(arg[i], kButtonDelay + kButtonStep * canvas.opening.buttons)
        end
        canvas.opening.buttons = math.min(canvas.opening.buttons + 1, 8)
    end
end
