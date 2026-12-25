-- T4: which part of the water makes the white speckled discs around ships and explosions, and the hard-edged lighter
-- region at mid zoom (scene 'navalbattle', game running). Each step switches one part off, then it comes back.
AB_PRESETS = {
    top_mid = { 70, 1.0, 0, 0, 0 },
    strategic = { 180, 1.2, 0, 0, 0 },
}
AB_STEPS = {
    { 'warm', { 'ren_CloudShadows 0' }, 'top_mid' },
    { 'all', {}, 'top_mid' },
    { 'foam0', { 'ren_WaterSimFoam 0' }, 'top_mid' },
    { 'bodyfoam0', { 'ren_WaterSimFoam 1', 'ren_WaterSimBodyFoam 0' }, 'top_mid' },
    { 'impact0', { 'ren_WaterSimBodyFoam 1', 'ren_WaterSimImpact 0' }, 'top_mid' },
    { 'sim0', { 'ren_WaterSimImpact 1', 'ren_WaterSim 0' }, 'top_mid' },
    { 'caustics0', { 'ren_WaterSim 1', 'ren_WaterCaustics 0' }, 'top_mid' },
    { 'detail0', { 'ren_WaterCaustics 3', 'ren_WaterDetail 0' }, 'top_mid' },
    { 'strat_all', { 'ren_WaterDetail 1' }, 'strategic' },
    { 'strat_sim0', { 'ren_WaterSim 0' }, 'strategic' },
    { 'strat_detail0', { 'ren_WaterSim 1', 'ren_WaterDetail 0' }, 'strategic' },
    { 'strat_caustics0', { 'ren_WaterDetail 1', 'ren_WaterCaustics 0' }, 'strategic' },
}
