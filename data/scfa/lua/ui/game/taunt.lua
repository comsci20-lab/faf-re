-- Engine hook (data/scfa, mounted at /scfa): appended to FAF's /lua/ui/game/taunt.lua.
--
-- Remastered UI look (Options > Interface): a taunt's chat line is marked as one (Type 'Taunt'), so the chat draws it
-- as the design does (social.js chat()): "taunt" where "to all" stands and the commander's words in gold, "Hall: ..."
-- for FAF's "[Hall]: ...". Who may taunt, the voice and its pause are FAF's.
do
    local Remaster = import('/scfa/modules/lua/ui/remaster/remaster.lua')

    -- Runs `call` with the chat's OnReceive marking what it is given as a taunt.
    local function Marked(call)
        local Controller = import('/lua/ui/game/chat/ChatController.lua')
        local onReceive = Controller.OnReceive
        Controller.OnReceive = function(sender, msg)
            if type(msg) == 'table' and type(msg.text) == 'string' then
                msg.Type = 'Taunt'
                msg.text = string.gsub(msg.text, '^%[(.-)%]:', '%1:')
            end
            return onReceive(sender, msg)
        end
        local ok, why = pcall(call)
        Controller.OnReceive = onReceive
        if not ok then
            WARN('taunt: ' .. tostring(why))
        end
    end

    local fafRecieveTaunt = RecieveTaunt
    RecieveTaunt = function(sender, msg)
        if not Remaster.Enabled() then
            return fafRecieveTaunt(sender, msg)
        end
        Marked(function() fafRecieveTaunt(sender, msg) end)
    end

    local fafRecieveAITaunt = RecieveAITaunt
    function RecieveAITaunt(sender, msg)
        if not Remaster.Enabled() then
            return fafRecieveAITaunt(sender, msg)
        end
        Marked(function() fafRecieveAITaunt(sender, msg) end)
    end
end
