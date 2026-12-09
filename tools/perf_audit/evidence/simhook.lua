

-- Test hook (not part of the engine): runs /scfa/lua/test/ev_sim.lua in the sim after BeginSession when it exists.
do
    local oldBeginSession = BeginSession

    function BeginSession()
        oldBeginSession()

        local script = '/scfa/lua/test/ev_sim.lua'
        if DiskGetFileInfo(script) then
            doscript(script)
        end
    end
end
