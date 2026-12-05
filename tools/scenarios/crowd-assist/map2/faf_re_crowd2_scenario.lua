version = 3
-- faf_re_crowd2: crowd pathing test map (tools/scenarios/1p-crowd-assist2.yaml). Seton's Clutch terrain:
-- the scmap and save of faf_re_lockstep, hard-linked in as faf_re_crowd2.scmap / faf_re_crowd2_save.lua.
ScenarioInfo = {
    name = "FAF RE crowd pathing 2",
    description = "60 engineers assisting a factory, 120 tanks in a formation move, one tank going round a wall; ordered by the map script.",
    type = 'skirmish',
    starts = true,
    preview = '',
    size = {1024, 1024},
    map = '/maps/faf_re_crowd2/faf_re_crowd2.scmap',
    save = '/maps/faf_re_crowd2/faf_re_crowd2_save.lua',
    script = '/maps/faf_re_crowd2/faf_re_crowd2_script.lua',
    -- simInit.SetupSession turns AI functionality on for this flag; the AI
    -- brains created by the script would turn it on anyway.
    requiresAiFunctionality = true,
    norushradius = 70.000000,
    norushoffsetX_ARMY_1 = 15.000000,
    norushoffsetY_ARMY_1 = 40.000000,
    norushoffsetX_ARMY_2 = -10.000000,
    norushoffsetY_ARMY_2 = -40.000000,
    norushoffsetX_ARMY_3 = 10.000000,
    norushoffsetY_ARMY_3 = 30.000000,
    norushoffsetX_ARMY_4 = -12.000000,
    norushoffsetY_ARMY_4 = -38.000000,
    norushoffsetX_ARMY_5 = -40.000000,
    norushoffsetY_ARMY_5 = -15.000000,
    norushoffsetX_ARMY_6 = 40.000000,
    norushoffsetY_ARMY_6 = 10.000000,
    norushoffsetX_ARMY_7 = -10.000000,
    norushoffsetY_ARMY_7 = -10.000000,
    norushoffsetX_ARMY_8 = 20.000000,
    norushoffsetY_ARMY_8 = 15.000000,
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
