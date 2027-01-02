-- Engine hook (data/scfa, appended to FAF's /lua/ui/game/chat/ChatFeedInterface.lua): the lines shown while the chat's
-- window is closed stand where its messages are. Where that is on the unit view, the orders or the construction panel,
-- which are see-through, the lines end over the panel instead (/scfa/modules/lua/ui/game/feedplace.lua).
do
    local fafPostInit = ChatFeedInterface.__post_init
    ChatFeedInterface.__post_init = function(self, parent, window)
        fafPostInit(self, parent, window)
        if window then
            local lines = window.ChatLinesInterface.Pool
            self.Bottom:Set(function()
                return import('/scfa/modules/lua/ui/game/feedplace.lua').Bottom(lines)
            end)
        end
    end
end
