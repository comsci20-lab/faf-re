-- Engine hook (data/scfa, appended to FAF's /lua/ui/game/buildmodedata.lua): build mode (B, then a letter) knows
-- every builder FAF's table misses (issue #555). Build mode looks the selected unit up in buildModeKeys by blueprint,
-- and when the unit has no entry, or the key names a unit the selection can't build, the letter only plays the error
-- sound and leaves build mode. Build mode still offers only what the selection can build (buildmode.lua CanBuild).
do
    -- Builders: the UEF engineering drones. The commander's drone builds what the commander builds (uea0001,
    -- BUILTBYCOMMANDER UEF), the support commander's drone what a T3 engineer builds (uea0003, BUILTBYTIER3ENGINEER UEF).
    for drone, builder in { uea0001 = 'uel0001', uea0003 = 'uel0309' } do
        if not buildModeKeys[drone] and buildModeKeys[builder] then
            buildModeKeys[drone] = buildModeKeys[builder]
        end
    end

    -- Upgrades (B, then U), each the one unit in the building's BuildableCategory: the Aeon T2 shield (no entry), the
    -- UEF and Cybran engineering stations (no entries), and the Seraphim T2 shield, whose U names xsb4204, a unit that
    -- doesn't exist. A key FAF already points at an existing unit is kept, and nothing is added for an upgrade the
    -- game doesn't have.
    local upgrades = {
        uab4202 = 'uab4301',
        xeb0104 = 'xeb0204',
        xrb0104 = 'xrb0204',
        xrb0204 = 'xrb0304',
        xsb4202 = 'xsb4301',
    }
    for building, upgrade in upgrades do
        if __blueprints[upgrade] then
            local entry = buildModeKeys[building]
            if not entry then
                buildModeKeys[building] = { ['U'] = upgrade }
            elseif not entry['U'] or not __blueprints[entry['U']] then
                entry['U'] = upgrade
            end
        end
    end
end
