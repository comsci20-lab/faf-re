-- FAF's patch notes, read: Markdown lines into blocks (headings, paragraphs, bullets, code, tables) and, per unit, a
-- card of the values a version changed, each with the way it moved. Added in our engine implementation.

local kArrowByte = '\1' -- every arrow form ("-->", "->", "=>", the arrow sign) becomes this byte before matching
local kArrowSign = '\226\134\146'
local kTimes = '\195\151'

local function Trim(s)
    return (string.gsub(s, '^%s*(.-)%s*$', '%1'))
end

local function IsWordChar(c)
    return c ~= '' and string.find(c, '^[%w_]') ~= nil
end

local function Arrows(s)
    s = string.gsub(s, '%-%->', kArrowByte)
    s = string.gsub(s, '%->', kArrowByte)
    s = string.gsub(s, '=>', kArrowByte)
    s = string.gsub(s, kArrowSign, kArrowByte)
    return s
end

local function Unarrow(s)
    return (string.gsub(s, kArrowByte, kArrowSign))
end

--- End of a number at `i` ("-1,200.5"), or nil.
local function NumberEnd(s, i)
    local j = i
    local c = string.sub(s, j, j)
    if c == '-' or c == '+' then
        j = j + 1
    end
    if not string.find(string.sub(s, j, j), '^%d') then
        return nil
    end
    local _, e = string.find(s, '^[%d,]*', j)
    j = e + 1
    local _, e2 = string.find(s, '^%.%d+', j)
    if e2 then
        j = e2 + 1
    end
    return j - 1
end

local kUnitWords = { 'E/s', 'M/s', 'E', 'M', 'HP', 'DPS' }

--- End of a unit word at `i` ("%", "seconds", "deg/s", "E", "HP"), or nil.
local function UnitWordEnd(s, i)
    if string.sub(s, i, i) == '%' then
        return i
    end
    local _, e = string.find(s, '^[a-z][a-z/]*', i)
    if e then
        -- The longest run of letters that ends on a word boundary.
        for stop = e, i, -1 do
            if IsWordChar(string.sub(s, stop, stop)) ~= IsWordChar(string.sub(s, stop + 1, stop + 1)) then
                return stop
            end
        end
    end
    for _, word in ipairs(kUnitWords) do
        local stop = i + string.len(word) - 1
        if string.sub(s, i, stop) == word and not IsWordChar(string.sub(s, stop + 1, stop + 1)) then
            return stop
        end
    end
    return nil
end

--- End of a value at `i`: a figure (10, 4/2.5, 5x2), up to two unit words, any bracketed notes; or "infinite",
--- "unlimited", "none". Nil when none starts there.
local function ValueEnd(s, i)
    local e = NumberEnd(s, i)
    if e then
        while true do
            local _, sep = string.find(s, '^%s*[x/]%s*', e + 1)
            if not sep then
                _, sep = string.find(s, '^%s*' .. kTimes .. '%s*', e + 1)
            end
            local after = sep and NumberEnd(s, sep + 1)
            if not after then
                break
            end
            e = after
        end
        for _ = 1, 2 do
            local _, spaces = string.find(s, '^%s*', e + 1)
            local word = UnitWordEnd(s, spaces + 1)
            if not word then
                break
            end
            e = word
        end
    else
        local head = string.lower(string.sub(s, i, i + 8))
        if string.sub(head, 1, 8) == 'infinite' then
            e = i + 7
        elseif string.sub(head, 1, 9) == 'unlimited' then
            e = i + 8
        elseif string.sub(head, 1, 4) == 'none' then
            e = i + 3
        else
            return nil
        end
        -- The pattern takes the first letter in either case and the rest in lower case only.
        if string.find(string.sub(s, i + 1, e), '%u') then
            return nil
        end
    end
    while true do
        local _, close = string.find(s, '^%s*%([^()' .. kArrowByte .. ']*%)', e + 1)
        if not close then
            break
        end
        e = close
    end
    return e
end

--- `s` is a whole value (spaces around it aside).
local function IsValue(s)
    s = Trim(s)
    local e = s ~= '' and ValueEnd(s, 1)
    return e == string.len(s)
end

--- The figures of `s` in order (commas dropped, signs not read).
local function Figures(s)
    local out = {}
    local from = 1
    while true do
        local at, e = string.find(s, '%d[%d,]*', from)
        if not at then
            break
        end
        local _, frac = string.find(s, '^%.%d+', e + 1)
        e = frac or e
        table.insert(out, tonumber((string.gsub(string.sub(s, at, e), ',', ''))))
        from = e + 1
    end
    return out
end

local function Sign(x)
    if x > 0 then
        return 1
    elseif x < 0 then
        return -1
    end
    return 0
end

local function Fig(v)
    local _, _, inside = string.find(v, '%(([^()]*)%)')
    local main = Trim((string.gsub(v, '%([^()]*%)', '')))
    local lowered = string.lower(main)
    local a
    if string.find(lowered, '^infinite') or string.find(lowered, '^unlimited') then
        a = { 1e300 }
    else
        a = Figures(main)
    end
    if table.getn(a) == 2 and (string.find(main, '%d%s*[x]%s*%d') or string.find(main, '%d%s*' .. kTimes .. '%s*%d')) then
        a = { a[1] * a[2] }
    end
    return { a = a, slash = string.find(main, '%d%s*/%s*%d') ~= nil, p = inside and Figures(inside)[1] }
end

--- Which way a value moved: 1, -1, 0, or nil (mixed or unreadable). "10/33 (97)" is a rate whose bracket is its
--- DPS, compared by the bracket; "4/2.5" are two units' values, each compared; "5x2" is a product.
function Direction(old, new)
    local A, B = Fig(old), Fig(new)
    if (A.slash or B.slash) and A.p and B.p then
        return Sign(B.p - A.p)
    end
    local na, nb = table.getn(A.a), table.getn(B.a)
    if na == 0 or nb == 0 then
        return nil
    end
    local seen, count, last = {}, 0, nil
    local function Add(d)
        if not seen[d] then
            seen[d] = true
            count = count + 1
            last = d
        end
    end
    if na == nb then
        for i = 1, na do
            Add(Sign(B.a[i] - A.a[i]))
        end
    else
        for i = 1, na do
            for j = 1, nb do
                Add(Sign(B.a[j] - A.a[i]))
            end
        end
    end
    return count == 1 and last or nil
end

-- A blueprint id: u (the original game), x (Forged Alliance), d or b (added later), then the faction letter.
local function IsId(w)
    if not (string.find(w, '^%a%a%a%d%d%d%d$') or string.find(w, '^%a%a%a%a%d%d%d$')) then
        return false
    end
    local first, second = string.lower(string.sub(w, 1, 1)), string.lower(string.sub(w, 2, 2))
    return string.find('uxdb', first, 1, true) ~= nil and string.find('eras', second, 1, true) ~= nil
end

--- The unit ids `t` names, lower case, each once, in order.
function Ids(t)
    local out, seen = {}, {}
    local from = 1
    while true do
        local at, e = string.find(t, '[%w_]+', from)
        if not at then
            break
        end
        local word = string.sub(t, at, e)
        if (string.find(word, '^%a%a%a%a?%d%d%d%d?$')) and IsId(word) then
            word = string.lower(word)
            if not seen[word] then
                seen[word] = true
                table.insert(out, word)
            end
        end
        from = e + 1
    end
    return out
end

local function Spaces(n)
    return string.rep(' ', n)
end

local function Indent(raw)
    local _, e = string.find(raw, '^%s*')
    return e
end

--- Markdown lines into flat blocks {k, lv, t}: h1-h3, p, li, code (lines), table (rows), hr, mark (FAF's
--- "{% unit ID %} Name {% endunit %}"). A block's level is its indentation in steps of two spaces.
function Blocks(lines)
    local out = {}
    local last, blank, fence = nil, true, nil
    for _, raw0 in ipairs(lines) do
        local raw = string.gsub(raw0, '\t', '    ')
        if fence then
            if string.find(raw, '^%s*```') then
                fence = nil
            else
                table.insert(fence.lines, string.sub(raw, math.min(fence.ind, Indent(raw)) + 1))
            end
        else
            local ind = Indent(raw)
            local hard = string.find(raw, '  $') ~= nil
            local line = Trim(raw)
            local skip = false
            if line == '' then
                blank = true
                if last and last.k == 'table' then
                    last = nil
                end
                skip = true
            end
            if not skip then
                local _, _, id, name, after = string.find(line,
                    '^{%%%s*unit%s+([%w_]+)%s*%%}%s*(.-)%s*{%%%s*endunit%s*%%}%s*(.*)$')
                if id then
                    -- FAF's unit mark: its own block, the words after it a paragraph.
                    table.insert(out, { k = 'mark', lv = math.floor(ind / 2), id = id, t = name })
                    last = nil
                    blank = false
                    if after == '' then
                        skip = true
                    else
                        line = after
                        raw = Spaces(ind) .. line
                    end
                end
            end
            if not skip then
                line = string.gsub(line, '{%%%s*unit%s+[%w_]+%s*%%}%s*(.-)%s*{%%%s*endunit%s*%%}', '%1')
                local _, _, hashes, heading = string.find(line, '^(#+)%s+(.*)$')
                local _, _, listSpaces, bulletText = string.find(raw, '^(%s*)[-*+]%s+(.*)$')
                local numberText
                if not listSpaces then
                    _, _, listSpaces, numberText, bulletText = string.find(raw, '^(%s*)(%d+)[.)]%s+(.*)$')
                end
                local ruleChar = string.sub(line, 1, 1)
                local ruleRest = string.gsub(line, '%s', '')
                local isRule = (ruleChar == '-' or ruleChar == '*' or ruleChar == '_') and string.len(ruleRest) >= 3 and
                    string.gsub(ruleRest, '%' .. ruleChar, '') == ''
                if string.find(line, '^```') then
                    fence = { k = 'code', lv = math.floor(ind / 2), ind = ind, lines = {} }
                    table.insert(out, fence)
                    last = nil
                    blank = false
                elseif hashes and string.len(hashes) <= 6 and ind < 4 then
                    table.insert(out, { k = 'h' .. math.min(3, string.len(hashes)), lv = 0,
                        t = (string.gsub(heading, '%s+#+$', '')) })
                    last = nil
                    blank = false
                elseif isRule then
                    table.insert(out, { k = 'hr', lv = 0 })
                    last = nil
                    blank = false
                elseif string.find(line, '^|.*|$') and string.len(line) >= 2 then
                    local cells = {}
                    local inner = string.sub(line, 2, -2) .. '|'
                    for cell in string.gfind(inner, '([^|]*)|') do
                        table.insert(cells, Trim(cell))
                    end
                    if last and last.k == 'table' then
                        local separator = true
                        for _, cell in ipairs(cells) do
                            if not string.find(cell, '^:?%-%-+:?$') then
                                separator = false
                            end
                        end
                        if not separator then
                            table.insert(last.rows, cells)
                        end
                    else
                        last = { k = 'table', lv = math.floor(ind / 2), rows = { cells } }
                        table.insert(out, last)
                    end
                    blank = false
                elseif listSpaces then
                    last = { k = 'li', lv = math.floor(string.len(listSpaces) / 2),
                        t = (numberText and (numberText .. '. ') or '') .. Trim(bulletText) .. (hard and '\\' or '') }
                    table.insert(out, last)
                    blank = false
                elseif last and not blank and (last.k == 'p' or last.k == 'li') then
                    if string.find(last.t, '\\$') then
                        last.t = string.sub(last.t, 1, -2) .. '\n' .. line
                    else
                        last.t = last.t .. ' ' .. line
                    end
                    if hard then
                        last.t = last.t .. '\\'
                    end
                else
                    last = { k = 'p', lv = math.floor(ind / 2), t = line .. (hard and '\\' or '') }
                    table.insert(out, last)
                    blank = false
                end
            end
        end
    end
    for _, b in ipairs(out) do
        if b.t then
            b.t = string.gsub(b.t, '\\$', '')
        end
    end
    return out
end

--- "(#6414) text": the pull requests a note starts with, and the text after them.
function PullRequests(t)
    if string.sub(t, 1, 1) ~= '(' then
        return '', t
    end
    local depth = 0
    for i = 1, string.len(t) do
        local c = string.sub(t, i, i)
        if c == '(' then
            depth = depth + 1
        elseif c == ')' then
            depth = depth - 1
            if depth == 0 then
                local inner = string.sub(t, 2, i - 1)
                local at, count = 1, 0
                while true do
                    local _, e = string.find(inner, '^%s*,?%s*#%d+', at)
                    if not e then
                        _, e = string.find(inner, '^%s*,?%s*%[#%d+%]%([^)]*%)', at)
                    end
                    if not e then
                        break
                    end
                    count = count + 1
                    at = e + 1
                end
                if count > 0 and string.find(inner, '^%s*$', at) then
                    return string.sub(t, 1, i), Trim(string.sub(t, i + 1))
                end
                return '', t
            end
        end
    end
    return '', t
end

local function TechOf(rest)
    local lowered = string.lower(rest)
    local _, e = string.find(lowered, '^t[1-4]')
    if e then
        return 'T' .. string.sub(lowered, e, e), e
    end
    _, e = string.find(lowered, '^tech %d')
    if e then
        return 'T' .. string.sub(lowered, e, e), e
    end
    if string.sub(lowered, 1, 12) == 'experimental' then
        return 'EXP', 12
    end
    return nil
end

--- A line that heads a unit's changes: a whole-line bold ("**Cooper: T2 Torpedo Boat (XES0102):**"), FAF's unit
--- mark, or a bullet that ends in a colon and names a unit. Nil for anything else.
function Head(b)
    local t = Trim(b.t or '')
    local pr = ''
    if b.k == 'mark' then
        t = b.t .. ' (' .. b.id .. ')'
    elseif b.k == 'p' then
        local _, _, inner = string.find(t, '^%*%*([^*]+)%*%*%s*:?$')
        if not inner then
            return nil
        end
        t = Trim(inner)
    elseif b.k == 'li' then
        pr, t = PullRequests(t)
        if not string.find(t, ':$') or string.len(t) > 90 or string.find(t, '**', 1, true) or
            string.find(t, '`', 1, true) or table.getn(Ids(t)) == 0 then
            return nil
        end
    else
        return nil
    end
    t = Trim((string.gsub(t, ':$', '')))
    local ids = Ids(t)
    local h = { ids = ids, pr = pr, title = t, part = '', name = '', tech = '', kind = '', lead = '' }
    local named = false
    local _, _, name, rest = string.find(t, '^([^:()]+):%s*(.*)$')
    if name and string.find(name, '%S') then
        local tech, e = TechOf(rest)
        local afterTech = tech and string.sub(rest, e + 1)
        if afterTech and string.find(afterTech, '^%s') then
            local _, _, kind, id, part = string.find(afterTech, '^%s+([^()]-)%s*%((%a%a%a%a?%d%d%d%d?)%)%s*(.*)$')
            if kind and kind ~= '' then
                h.name, h.tech, h.kind, h.part = Trim(name), tech, Trim(kind), part
                named = true
            end
        end
    end
    if not named then
        if table.getn(ids) == 1 then
            local _, _, lead, _, part = string.find(t, '^(.-)%((%a%a%a%a?%d%d%d%d?)%)%s*(.*)$')
            if lead then
                h.lead = Trim(lead)
                h.part = part
            end
        elseif table.getn(ids) > 1 then
            -- The engine's gsub drops a match the function returns nil for, so a kept match is returned whole.
            local title = string.gsub(t, '(%s*%(([^()]*)%))', function(whole, inside)
                local rest2 = string.gsub(inside, '%s*,?%s*and%s+', ',')
                rest2 = string.gsub(rest2, '[%s,]', '')
                if rest2 ~= '' and string.gsub(rest2, '%a%a%a%a?%d%d%d%d?', '') == '' then
                    return ''
                end
                return whole
            end)
            h.title = Trim((string.gsub(title, '%s+', ' ')))
        end
    end
    h.part = Trim((string.gsub(h.part, ':$', '')))
    return h
end

local kVerbs = { 'increased', 'increase', 'decreased', 'decrease', 'reduced', 'reduce', 'raised', 'raise',
    'lowered', 'lower', 'changed', 'change' }

--- The label without the verb FAF sometimes writes around it: "Increased build time" -> "Build time".
local function Label(l)
    l = Trim(l)
    local lowered = string.lower(l)
    for _, verb in ipairs(kVerbs) do
        local _, e = string.find(lowered, '^' .. verb .. '%s+')
        if e then
            l = string.sub(l, e + 1)
            break
        end
    end
    lowered = string.lower(l)
    for _, verb in { 'increased', 'decreased', 'reduced', 'raised', 'lowered', 'changed' } do
        local at = string.find(lowered, '%s+' .. verb .. '$')
        if at then
            l = string.sub(l, 1, at - 1)
            break
        end
    end
    return string.upper(string.sub(l, 1, 1)) .. string.sub(l, 2)
end

local function LabelOk(l)
    local t = Trim(l)
    return t ~= '' and string.len(l) <= 60 and not string.find(t, '^%(') and not string.find(t, '%.%s') and
        not string.find(t, '`', 1, true) and not string.find(t, '^%d')
end

--- "Label old" before an arrow: the shortest label (a letter first, a letter or ")" last) the rest of which is
--- a whole value. Returns label, old or nil.
local function SplitBare(left, maxLabel)
    local from = 1
    while true do
        local at, e = string.find(left, '%s+', from)
        if not at then
            return nil
        end
        local label = string.sub(left, 1, at - 1)
        local old = string.sub(left, e + 1)
        if string.len(label) >= 2 and string.len(label) <= maxLabel and string.find(label, '^%a') and
            string.find(label, '[%a)]$') and not string.find(label, '[:>' .. kArrowByte .. ']') and IsValue(old) and
            not string.find(old, '^%s') then
            return label, old
        end
        from = e + 1
    end
end

--- A new value at the start of `s` and what follows it.
local function TakeValue(s)
    local e = ValueEnd(s, 1)
    if not e then
        return nil
    end
    return string.sub(s, 1, e), string.sub(s, e + 1)
end

local function Rest(r, stat)
    r = Trim(r)
    local _, _, pct, after = string.find(r, '^%(([-+]?%d[%d.]*%s*%%)%)%s*(.*)$')
    if pct then
        stat.pct = string.gsub(pct, '%s', '')
        r = after
    end
    -- "(DPS 156 -> 184)": a value the change moves with it.
    if string.sub(r, 1, 1) == '(' then
        local inner = Trim(string.sub(r, 2))
        local arrow = string.find(inner, kArrowByte, 1, true)
        if arrow then
            local label, old = SplitBare(Trim(string.sub(inner, 1, arrow - 1)), 200)
            if label and not string.find(label, '[()]') then
                local afterArrow = Trim(string.sub(inner, arrow + 1))
                local new, tail = TakeValue(afterArrow)
                local _, _, more = string.find(tail or '', '^%s*%)%s*(.*)$')
                if new and more then
                    stat.sub = { label = Trim(label), old = Trim(old), new = Trim(new) }
                    stat.sub.dir = Direction(stat.sub.old, stat.sub.new)
                    r = Trim(more)
                end
            end
        end
    end
    if r ~= '' then
        stat.note = Unarrow(r)
    end
    return stat
end

local function SplitPct(stat)
    local _, _, value, pct = string.find(stat.new, '^(.-)%s*%(([-+]%d[%d.]*%s*%%)%)$')
    if value and not stat.pct then
        stat.new = value
        stat.pct = string.gsub(pct, '%s', '')
    end
    return stat
end

--- A stat line: {label, old, new, dir, pct, sub, note, form}; with `inCard` also "Label: value" (a value stated,
--- not changed). Nil for any other line.
function Stat(text, inCard)
    local t = Trim(Arrows((string.gsub(string.gsub(string.gsub(text, '%*%*', ''), '__', ''), '`', ''))))
    local arrow = string.find(t, kArrowByte, 1, true)
    local colon = string.find(t, ':', 1, true)
    if arrow and colon and colon < arrow then
        local label = string.sub(t, 1, colon - 1)
        local old = Trim(string.sub(t, colon + 1, arrow - 1))
        local new, rest = TakeValue(Trim(string.sub(t, arrow + 1)))
        if string.len(label) >= 1 and string.len(label) <= 60 and IsValue(old) and new and LabelOk(label) then
            return SplitPct(Rest(rest, { label = Trim(label), old = old, new = Trim(new),
                dir = Direction(old, new), form = 'colon' }))
        end
    end
    if arrow then
        local left = string.gsub(string.sub(t, 1, arrow - 1), '%s*:?%s*$', '')
        local label, old = SplitBare(left, 60)
        local new, rest = TakeValue(Trim(string.sub(t, arrow + 1)))
        if label and new and LabelOk(label) then
            local words = 0
            for _ in string.gfind(label, '%S+') do
                words = words + 1
            end
            if words <= 7 then
                return SplitPct(Rest(rest, { label = Label(label), old = Trim(old), new = Trim(new),
                    dir = Direction(old, new), form = 'bare' }))
            end
        end
    end
    if inCard and colon then
        local label = string.sub(t, 1, colon - 1)
        local value = Trim(string.sub(t, colon + 1))
        if string.len(label) <= 60 and value ~= '' and IsValue(value) and LabelOk(label) then
            return { label = Trim(label), new = value, only = true, form = 'value' }
        end
    end
    return nil
end

--- "Jester: T1 Light Gunship (XRA0105)": a line of a unit list in a code block, or nil.
function UnitLine(line)
    local _, _, name, rest = string.find(line, '^(.-):%s*(.*)$')
    if not name or name == '' then
        return nil
    end
    local tech, e = TechOf(rest)
    if tech then
        rest = string.sub(rest, e + 1)
    end
    local _, _, kind, id = string.find(rest, '^%s*(.-)%s*%((%a%a%a%a?%d%d%d%d?)%)%s*$')
    if not id then
        return nil
    end
    return { name = Trim(name), tech = tech or '', kind = kind, id = string.lower(id) }
end

local function OldNew(t, word)
    local _, _, label, value = string.find(t, '^' .. word .. '%s+(.-):%s*(%S+)$')
    return label, value
end

--- Blocks with cards: a head line and the bullets under it (deeper, or at its level for a bold line or a mark)
--- until a heading, the next head, or a paragraph at the head's level. A card needs a unit id or one stat.
function Cards(B)
    local out = {}
    local n = table.getn(B)
    local i = 1
    while i <= n do
        local b, nx = B[i], B[i + 1]
        local done = false
        if b.k == 'li' and nx and nx.k == 'li' then
            local ol, ov = OldNew(string.gsub(b.t, '^[Oo][Ll][Dd]', 'Old'), 'Old')
            local nl, nv = OldNew(string.gsub(nx.t, '^[Nn][Ee][Ww]', 'New'), 'New')
            if ol and nl and string.lower(ol) == string.lower(nl) then
                table.insert(out, { k = 'chips', lv = b.lv,
                    stats = { { label = ol, old = ov, new = nv, dir = Direction(ov, nv), form = 'oldnew' } } })
                i = i + 2
                done = true
            end
        end
        if not done then
            local h = Head(b)
            if not h then
                if b.k == 'mark' then
                    table.insert(out, { k = 'p', lv = b.lv, t = b.t })
                else
                    table.insert(out, b)
                end
                i = i + 1
            else
                local lc = b.k == 'li' and b.lv + 1 or b.lv
                local items = {}
                local j = i + 1
                if b.k == 'mark' and B[j] and B[j].k == 'p' and B[j].lv == b.lv then
                    h.about = B[j].t
                    j = j + 1
                end
                while j <= n do
                    local c = B[j]
                    if (c.k ~= 'li' and c.k ~= 'p') or c.lv < lc or Head(c) or (c.k == 'p' and b.k ~= 'li' and c.lv <= b.lv) then
                        break
                    end
                    table.insert(items, c)
                    j = j + 1
                end
                local groups = {}
                local stats = 0
                local body = {}
                for k, c in ipairs(items) do
                    local rel = c.lv - lc
                    local st = c.k == 'li' and Stat(c.t, true)
                    if st then
                        for g = table.getn(groups), rel + 1, -1 do
                            groups[g] = nil
                        end
                        local group = ''
                        for g = 0, rel - 1 do
                            if groups[g] then
                                group = groups[g]
                            end
                        end
                        st.group = group
                        st.rel = rel
                        stats = stats + (st.only and 0 or 1) + (st.sub and 1 or 0)
                        st.k = 'stat'
                        table.insert(body, st)
                    else
                        local label = Trim((string.gsub(c.t, ':$', '')))
                        local nextItem = items[k + 1]
                        if c.k == 'li' and ((nextItem and nextItem.lv > c.lv) or string.find(c.t, ':$')) and
                            string.len(label) <= 48 and not string.find(label, '[.!?]$') then
                            for g = table.getn(groups), rel, -1 do
                                groups[g] = nil
                            end
                            groups[rel] = label
                            table.insert(body, { k = 'group', rel = rel, t = label })
                        else
                            table.insert(body, { k = 'note', rel = rel, t = c.t })
                        end
                    end
                end
                if table.getn(h.ids) == 0 and stats == 0 then
                    if b.k == 'mark' then
                        table.insert(out, { k = 'p', lv = b.lv, t = b.t })
                    else
                        table.insert(out, b)
                    end
                    i = i + 1
                else
                    table.insert(out, { k = 'card', lv = b.lv, h = h, body = body, stats = stats, from = b.k })
                    i = j
                end
            end
        end
    end
    return out
end

--- A patch's Markdown lines read into blocks with cards.
function Parse(lines)
    return Cards(Blocks(lines))
end

-- Labels whose lower value is the better one, and labels that are neither better nor worse (the design's lists).
local kLowerBetter = { 'cost', 'build time', 'buildtime', 'reload', 'delay', 'randomness', 'energy usage', 'energy drain',
    'energy use', 'upkeep', 'consumption', 'cooldown', 'recharge', 'charge time', 'charge cost', 'charge drain' }
local kNeutral = { 'size', 'scale', 'lifebar', 'selection', 'collision', 'offset', 'hitbox', 'footprint',
    'number of' }
local kPerVolley = { 'torpedoes', 'projectiles', 'missiles', 'bombs', 'shells', 'bolts' }

--- How a stat's direction reads as better (1) or worse (-1): 1 when higher is better, -1 when lower is, 0 when
--- neither.
function Polarity(label, group)
    local l = string.lower(label or '')
    if string.find(string.lower(group or ''), 'death', 1, true) then
        return 0
    end
    for _, word in ipairs(kNeutral) do
        if string.find(l, word, 1, true) then
            return 0
        end
    end
    -- "Torpedoes per volley": how a weapon splits its damage, not more or less of it.
    local _, _, first = string.find(l, '^(%a+)')
    if first and string.find(l, '%f[%a]per%f[%A]') then
        for _, word in ipairs(kPerVolley) do
            if first == word then
                return 0
            end
        end
    end
    for _, word in ipairs(kLowerBetter) do
        if string.find(l, word, 1, true) then
            return -1
        end
    end
    return 1
end
