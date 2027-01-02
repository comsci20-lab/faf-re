-- What a lobby option stands at: the value the host set, or the option's default while the lobby holds none. FAF's
-- lobby keeps no value for a map's own options until the host changes one; at the launch it takes their defaults.

local function KeyOf(value)
    if type(value) == 'table' and value.key ~= nil then
        return value.key
    end
    return value
end

--- The place of the option's default in its values. A map may name the value itself instead of its place, or leave the
--- default out: then the value of that name, else the first, as FAF's launch takes them (maputil.lua).
function DefaultIndex(option)
    local default = option.default
    if type(default) == 'number' and default >= 1 and default <= table.getn(option.values) then
        return default
    end
    if default ~= nil then
        for index, value in option.values do
            if KeyOf(value) == default then
                return index
            end
        end
    end
    return 1
end

--- The place of the option's value in its values with the lobby's `gameOptions`, and whether that is the default. Nil
--- when the lobby holds a value the option doesn't have.
function Current(option, gameOptions)
    local default = DefaultIndex(option)
    local set = gameOptions[option.key]
    if set == nil then
        return default, true
    end
    local found = nil
    for index, value in option.values do
        local key = KeyOf(value)
        if key == set or tostring(key) == tostring(set) then
            found = index
        end
    end
    return found, found == default
end
