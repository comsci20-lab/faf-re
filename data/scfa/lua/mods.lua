
-- The single-player campaign (issue #573) on FAF's game data. GetCampaignMods adds the 2007 "Campaign Branch" mod
-- (mods/CampaignBranch in the retail mods.scd) to every campaign game. Its all_units.bp holds 410 whole unit blueprints
-- of the 2007 game, which replace FAF's units there, while FAF's unit scripts expect FAF's own blueprints: a commander's
-- AutoOverCharge weapon is missing, and every build it finishes stops with "attempt to call method
-- 'SetAutoOvercharge'". FAF plays its campaign (co-op) on its own units, so on FAF's game data (/lua/version.lua is
-- FAF's) a campaign game gets the game mods without that branch. Retail game data keeps it.
do
    local scfaGetCampaignMods = GetCampaignMods

    function GetCampaignMods(scenario)
        if scenario and scenario.type == 'campaign' and DiskGetFileInfo('/lua/version.lua') then
            return GetGameMods()
        end
        return scfaGetCampaignMods(scenario)
    end
end
