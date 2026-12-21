version = 3
-- scfa_probe: the sim-speed probe of issue #779 (tools/simspeed/README.md). Added in our engine implementation.
-- Hanna Oasis' terrain and armies (the stock SCMP_028 map and save) with a script of its own. The probe's
-- replay header carries the same table with the folder it was mounted at; this file lets a vault folder mount it.
ScenarioInfo = {
    name = 'scfa sim-speed probe',
    description = 'Sim-speed probe workload: units added in steps, ordered by the map script.',
    type = 'skirmish',
    starts = true,
    preview = '',
    size = {2048, 2048},
    map = '/maps/scmp_028/scmp_028.scmap',
    save = '/maps/scmp_028/scmp_028_save.lua',
    script = '/maps/scfa_probe/scfa_probe_script.lua',
    norushradius = 0.000000,
    Configurations = {
        ['standard'] = {
            teams = {
                { name = 'FFA', armies = {'ARMY_1','ARMY_2',} },
            },
            customprops = {
            },
        },
    }}
