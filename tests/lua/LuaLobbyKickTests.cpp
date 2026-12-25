// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later

// Added in our engine implementation: what the host chooses in a player's menu reaches that player, also when the seat
// changed hands since (data/scfa/lua/ui/lobby/lobby.lua). A stand-in for FAF's file runs in one chunk with the hook, as
// the engine loads them: its menus and its local DoSlotBehavior know the seat alone, and read who has it when they act.
// https://github.com/Draiget/scfa-re/issues/976

#include <fstream>
#include <iterator>
#include <string>
#include <gtest/gtest.h>

#include "LuaLobbyHookSupport.h"

namespace
{
  constexpr const char* kFafFile = R"(
    local lastKickMessage = 'before'
    local function DoSlotBehavior(slot, key, name)
      local player = gameInfo.PlayerOptions[slot]
      if not player then
        table.insert(opened, slot .. ' ' .. key .. ' ' .. name)
      elseif key == 'remove_to_observer' then
        table.insert(moved, player.OwnerID)
      elseif player.Human then
        CreateInputDialog(GUI, 'Are you sure?', function(_, reason)
          lobbyComm:EjectPeer(gameInfo.PlayerOptions[slot].OwnerID, reason)
        end, lastKickMessage)
      else
        table.insert(moved, player.PlayerName .. ' ' .. slot)
      end
    end
    function FafMenu(slot, key) DoSlotBehavior(slot, key, '') end
  )";

  class LuaLobbyKick : public scfa_lua_tests::LuaFixture
  {
  protected:
    void SetUp() override
    {
      Run(scfa_lua_tests::kLobbyHookPrelude);
      Run(R"(
        function LOC(text) return (string.gsub(text, '^<LOC [^>]*>', '')) end
        UTF = { EscapeString = function(text) return text end }
        Prefs.SetToCurrentProfile = function(key, value) lobbyPrefs[key] = value end
        function UpdateFactionSelector() end
        local function Find(list, id)
          for key, player in list do
            if player.Human and player.OwnerID == id then return key end
          end
        end
        function FindSlotForID(id) return Find(gameInfo.PlayerOptions, id) end
        function IsPlayer(id) return FindSlotForID(id) ~= nil end
        function IsObserver(id) return Find(gameInfo.Observers, id) ~= nil end
        function CreateInputDialog(parent, title, listener, text)
          dialog = { title = title, text = text, confirm = function(reason) listener(nil, reason) end }
        end
        kicked, moved, opened, said, chat = {}, {}, {}, {}, {}
        function SendSystemMessage(id, name) table.insert(said, name) end
        function AddChatText(text) table.insert(chat, text) end
        lobbyComm = {
          IsHost = function() return true end,
          EjectPeer = function(self, id, reason) table.insert(kicked, id .. ':' .. reason) end,
        }
        alice = { Human = true, OwnerID = '20', PlayerName = 'Alice' }
        bob = { Human = true, OwnerID = '30', PlayerName = 'Bob' }
        gameInfo.PlayerOptions = setmetatable({}, { __index = { pairs = function(self) return pairs(self) end } })
        gameInfo.PlayerOptions[2] = alice
      )");
      const std::string path = std::string(SCFA_HOOK_LUA_DIR) + "/ui/lobby/lobby.lua";
      std::ifstream in(path, std::ios::binary);
      ASSERT_TRUE(in.good()) << path;
      Run(kFafFile + std::string{std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()});
      Run("function RoomMenu(slot, key, meant) ScfaLobbyApi.SlotAction(slot, key, 'its text', meant) end");
    }
  };

  TEST_F(
    LuaLobbyKick,
    AKickReachesThePlayerWhomItWasMeantForAndSaysTheReason
  )
  {
    Run(R"(
      FafMenu(2, 'remove_to_kik')
      assert(dialog.text == 'before' and string.find(dialog.title, 'Alice', 1, true))
      dialog.confirm('idle')
      assert(kicked[1] == '20:\n Kicked by host. \n Reason: idle' and not kicked[2])
      assert(said[1] == 'Alice' and lobbyPrefs.lastKickMessage == 'idle')
      FafMenu(2, 'remove_to_kik')
      assert(dialog.text == 'idle')
    )");
  }

  TEST_F(
    LuaLobbyKick,
    WhoeverTookTheSeatWhileTheHostWroteTheReasonIsNotKicked
  )
  {
    Run(R"(
      FafMenu(2, 'remove_to_kik')
      gameInfo.PlayerOptions[2] = bob
      dialog.confirm('idle')
      assert(not kicked[1] and not said[1] and string.find(chat[1], 'Alice', 1, true))

      gameInfo.PlayerOptions[2] = nil -- nobody took it
      dialog.confirm('idle')
      assert(not kicked[1] and chat[2])
    )");
  }

  TEST_F(
    LuaLobbyKick,
    APlayerWhoMovedMeanwhileIsKickedWhereTheyAre
  )
  {
    Run(R"(
      FafMenu(2, 'remove_to_kik')
      gameInfo.PlayerOptions[2], gameInfo.PlayerOptions[5] = bob, alice
      dialog.confirm('a')
      gameInfo.PlayerOptions[5], gameInfo.Observers[1] = nil, alice
      dialog.confirm('b')
      assert(table.getn(kicked) == 2 and string.sub(kicked[1], 1, 3) == '20:' and string.sub(kicked[2], 1, 3) == '20:')
      assert(said[1] == 'Alice' and said[2] == 'Alice')
    )");
  }

  TEST_F(
    LuaLobbyKick,
    AChoiceInAMenuThatNamesItsPlayerFollowsThatPlayer
  )
  {
    Run(R"(
      RoomMenu(2, 'remove_to_observer', alice)
      assert(moved[1] == '20')
      gameInfo.PlayerOptions[2], gameInfo.PlayerOptions[5] = bob, alice
      RoomMenu(2, 'remove_to_observer', alice)
      assert(moved[2] == '20')
      gameInfo.PlayerOptions[5] = { Human = true, OwnerID = '20', PlayerName = 'Alice' } -- as a client is told of it
      RoomMenu(2, 'remove_to_observer', alice)
      assert(table.remove(moved) == '20' and table.getn(moved) == 2)
      gameInfo.PlayerOptions[5], gameInfo.Observers[1] = nil, alice
      RoomMenu(2, 'remove_to_observer', alice)
      assert(not moved[3] and table.getn(chat) == 1)
      RoomMenu(2, 'remove_to_kik', alice) -- who is an observer by now
      dialog.confirm('idle')
      assert(string.sub(kicked[1], 1, 3) == '20:')
      gameInfo.Observers[1] = nil
      dialog.confirm('idle')
      assert(not kicked[2] and table.getn(chat) == 2)
      dialog = nil
      RoomMenu(2, 'remove_to_kik', alice) -- nobody to write a reason for
      assert(not dialog and table.getn(chat) == 3)

      -- An open seat, also one that somebody took, and a computer player that is gone, there, and in another seat.
      RoomMenu(3, 'rush', false)
      assert(opened[1] == '3 rush its text')
      RoomMenu(2, 'remove_to_observer', false)
      assert(not moved[3] and table.getn(chat) == 4)
      local computer = { Human = false, OwnerID = '10', PlayerName = 'AI' }
      RoomMenu(2, 'remove_to_kik', computer)
      assert(not moved[3] and table.getn(chat) == 5)
      gameInfo.PlayerOptions[2] = computer
      RoomMenu(2, 'remove_to_kik', computer)
      gameInfo.PlayerOptions[2], gameInfo.PlayerOptions[7] = bob, computer
      RoomMenu(2, 'remove_to_kik', computer)
      assert(moved[3] == 'AI 2' and moved[4] == 'AI 7' and not dialog)
    )");
  }
} // namespace
