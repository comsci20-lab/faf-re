version = 3
-- faf_re_meshlod: mesh LOD benchmark map (tools/scenarios/1p-meshlod-*.yaml).
-- Seton's Clutch terrain: the scmap and save of faf_re_lockstep, copied or hard-linked in as
-- faf_re_meshlod.scmap / faf_re_meshlod_save.lua.
ScenarioInfo = {
    name = "FAF RE mesh lod",
    description = "A battle pack, a base and experimentals for the mesh LOD benchmark.",
    type = 'skirmish',
    starts = true,
    preview = '',
    size = {1024, 1024},
    map = '/maps/faf_re_meshlod/faf_re_meshlod.scmap',
    save = '/maps/faf_re_meshlod/faf_re_meshlod_save.lua',
    script = '/maps/faf_re_meshlod/faf_re_meshlod_script.lua',
    norushradius = 0.000000,
    Configurations = {
        ['standard'] = {
            teams = {
                { name = 'FFA', armies = {'ARMY_1','ARMY_2','ARMY_3','ARMY_4','ARMY_5','ARMY_6','ARMY_7','ARMY_8',} },
            },
            customprops = {
                ['ExtraArmies'] = STRING( 'ARMY_9 NEUTRAL_CIVILIAN' ),
            },
        },
    }}
