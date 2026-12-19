-- Engine hook (data/scfa, mounted at /scfa): appended to FAF's /lua/ui/game/connectivity.lua.
--
-- Updated UI visuals (Options > Interface): the Connectivity window is a glass panel
-- (/scfa/modules/lua/ui/game/netglass.lua) with a row a client: sign, name, ping, how long it has been quiet, state.
-- It opens and closes as FAF's does (multiplayer only, the network stats on while it is open, the clients read fast).
do
    local Remaster = import('/scfa/modules/lua/ui/remaster/remaster.lua')
    local function Net()
        return import('/scfa/modules/lua/ui/game/netglass.lua')
    end
    local fafCreateUI = CreateUI
    local fafCloseWindow = CloseWindow

    local function Closed()
        SessionClients.ResetInterval()
        ConExecute('ren_shownetworkstats false')
    end

    --- Opens the glass window with `clients()` as the rows (tests; the game's clients when nil).
    function ScfaOpen(clients)
        ConExecute('ren_shownetworkstats true')
        SessionClients.FastInterval()
        return Net().Open(clients, Closed)
    end

    function CreateUI()
        if not Remaster.Enabled() then
            return fafCreateUI()
        end
        if Net().Current() then
            Net().Close()
            return
        end
        if not SessionIsMultiplayer() then
            return
        end
        local _, isSession = UIUtil.GetNetworkBool()
        if not isSession then
            return
        end
        ScfaOpen()
    end

    function CloseWindow()
        if Net().Current() then
            Net().Close()
            return
        end
        return fafCloseWindow()
    end
end
