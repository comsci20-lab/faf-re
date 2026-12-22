"""Exercise the launcher and room in Lua without a live FAF session."""

from pathlib import Path
import unittest

from lupa.lua51 import LuaRuntime


SCFA = Path(__file__).resolve().parents[2] / "data/scfa"
UI = SCFA / "modules/lua/ui"


class LobbyStartupTests(unittest.TestCase):
    def test_battle_sound_controls_movie_ambience_without_restarting_music(self):
        lua = LuaRuntime()
        lua.execute("""
            options, played, stopped, battle = {}, {}, {}, {}
            function LOG() end
            function noop() end
            function import(path)
                if path:find('/lang.lua', 1, true) then
                    local function identity(text) return text end
                    return {T=identity, Mark=identity}
                end
                if path:find('/prefs.lua', 1, true) then
                    return {GetOption=function(key) return options[key] end}
                end
                if path:find('/battle.lua', 1, true) then return battle end
                if path:find('/optionsLogic.lua', 1, true) then
                    return {SetSummonRestartDialogCallback=noop, SetSummonVerifyDialogCallback=noop,
                        SetCurrent=function(values) options = values end}
                end
                return {}
            end
            function HasCommandLineArg(arg) return arg == '/nomovie' and noMovie end
            function Sound(spec) return spec.Cue end
            function PlaySound(cue) table.insert(played, cue); return cue end
            function StopSound(handle) table.insert(stopped, handle) end
        """)
        lua.execute((UI / 'launcher/battle.lua').read_text(encoding='utf-8'))
        lua.execute("battle.SoundWanted = SoundWanted")
        lua.execute((UI / 'launcher/optionspage.lua').read_text(encoding='utf-8'))
        lua.execute((UI / 'launcher/launcher.lua').read_text(encoding='utf-8') + """
            local menu = setmetatable({movie=true}, {__index=Launcher})
            local page = {launcher=menu, Paint=noop}
            Model(page)
            page.Load, page.MergeSaved = noop, noop
            local function apply(enabled)
                page.current = options
                -- The stock Lua test runtime needs an iterator in place of FAF's table iteration.
                page.pending = function(_,key)
                    if not key then return 'scfa_menu_battle_sound', enabled end
                end
                page:Apply()
            end
            menu:StartSounds()
            assert(#played == 1 and menu.music == 'Main_Menu' and not menu.ambient)
            apply(true)
            assert(menu.ambient == 'AMB_Menu_Loop')
            menu:StartSounds()
            assert(#played == 2 and menu.ambient == 'AMB_Menu_Loop')
            apply(false)
            assert(#stopped == 1 and stopped[1] == 'AMB_Menu_Loop' and not menu.ambient)
            assert(menu.music == 'Main_Menu' and #played == 2)
            options.scfa_menu_battle_sound = 'on'
            noMovie = true
            menu:StartSounds()
            assert(not menu.ambient)
            noMovie = false
            menu:StartSounds()
            menu:StopSounds()
            assert(not menu.music and not menu.ambient and #stopped == 3)
        """)

    def test_joined_menu_returns_without_leaving_and_confirms_guest_exit(self):
        lua = LuaRuntime()
        lua.execute("""
            local function noop() end
            local function control()
                return {Depth={Set=noop}, Destroy=function(self) if self.OnDestroy then self.OnDestroy() end end,
                    SetLabel=function(_, s) returnLabel=s end}
            end
            buttons, escapes, exits = {}, 1, 0
            local ui = setmetatable({
                Group=control, Rect=control, Colors={}, Cell=control, FrameUnits=function() return 1280,720 end,
                Button=function(_, label, click) buttons[label]=click; return control() end,
                Dialog=function(_, spec)
                    for _, item in ipairs(spec.children) do
                        if item[1] == 'button' then buttons[item.label]=item.onClick end
                    end
                    return control()
                end,
                PushEscapeHandler=function() escapes=escapes+1 end,
                PopEscapeHandler=function() escapes=escapes-1 end,
                OpenHostedMenu=function(_, back, confirm) switch=confirm end,
                ReturnToMenu=function() exits=exits+1 end,
                FindListedGame=function(uid) return {uid=uid} end,
            }, {__index=function() return noop end})
            function import() return ui end
            function FafOnline_Status() return {lobby='signedin',match='running',matchGame='1'} end
            function IsDestroyed() return false end
            function HasCommandLineArg() return false end
            function GetSystemTimeSeconds() return 12 end
            function SetFrontEndData(_, target) pending=target end
            local players = {{Human=true,PlayerName='Host'}, {Human=true,PlayerName='Guest'}, {Human=false}}
            local info = {PlayerOptions={pairs=function() return ipairs(players) end},
                          Observers={pairs=function() return ipairs({{PlayerName='Observer'}}) end}}
            view = {root=control(),title={shown='Game'},match={state='open'},api={
                IsHost=function() return host end, IsSinglePlayer=function() return false end,
                GameInfo=function() return info end, NumSlots=function() return 12 end}}
            host=false
        """)
        lua.execute((UI / 'room/hostbrowser.lua').read_text(encoding='utf-8') + """
            Open(view)
            assert(returnLabel == 'Return to Lobby (2/12)' and not buttons['Close lobby'])
            buttons['Leave lobby']()
            buttons.Cancel()
            buttons['Return to Lobby']()
            assert(not view.browser and exits == 0 and escapes == 1 and not pending)
            Open(view)
            view.browser:Destroy() -- the host launches while we are browsing
            assert(not view.browser and exits == 0 and escapes == 1)
            Open(view)
            switch({uid='2',source='faf',title='Next',host='Other'})
            buttons['Leave and join']()
            assert(exits == 1 and escapes == 0 and pending.uid == '2' and pending.at == 12)
            host, escapes, pending, buttons = true, 1, nil, {}
            Open(view)
            assert(buttons['Close lobby'] and not buttons['Leave lobby'])
            buttons['Close lobby']()
            buttons['Close lobby']()
            assert(exits == 2 and escapes == 0 and not pending)
        """)

    def test_hosted_launcher_keeps_room_and_routes_switches_through_confirmation(self):
        lua = LuaRuntime()
        lua.execute("""
            function import(path)
                if path:find('/lang.lua', 1, true) then
                    local function identity(text) return text end
                    return {T=identity, Mark=identity}
                end
                if path:find('gamecards.lua', 1, true) then
                    return {WhyNotJoinable = function(g) if g.full then return 'Full' end end}
                end
                return {Message = function() end, Low = function() return false end}
            end
            function FafOnline_Status() return {match='running', matchGame='1', lobby='signedin'} end
            function FafOnline_Games() return {{uid='2', password=true}} end
            function FafOnline_ServerGames() return {{key='2', name='Server game', state='lobby'}} end
            function LOG() end
        """)
        lua.execute((UI / 'launcher/launcher.lua').read_text(encoding='utf-8') + """
            local returned, switched = 0, 0
            -- Stub only the window construction and painting. Use the launcher's real selection and join handlers.
            Build = function(menu)
                assert(menu.hosted and menu.root)
                menu.low, menu.online = false, {}
                menu.ShowPage = function(self, page) self.page = page; self:Refresh() end
            end
            RefreshOnline = function(menu) assert(menu.hosted) end
            Launcher.TakePendingJoin = function() error('must not consume a join while hosting') end
            local menu = OpenHostedMenu({}, function() returned = returned + 1 end,
                function(game) assert(game.uid == '2'); switched = switched + 1 end)
            assert(menu.page == 'online' and menu.lastStatus.match == 'running')
            assert(not menu:WatchReplay('example') and not menu:HostRequest({}))
            menu:JoinGame({uid='3', full=true})
            assert(switched == 0 and returned == 0)
            menu.online.selected = FindListedGame('2', false)
            assert(menu.online.selected.password)
            menu:JoinSelected()
            menu:JoinGame(FindListedGame('2', true))
            assert(switched == 2 and returned == 0)
            menu:JoinGame({uid='1'})
            assert(returned == 1)
        """)

    def test_join_leaves_room_build_to_the_lobby(self):
        lua = LuaRuntime()
        lua.execute("""
            function LOG() end
            function FafOnline_Status() return {loadedMod = 'faf'} end
            function FafOnline_Join() sent = true; return accepted, 'refused' end
            function FafOnline_JoinServer() return true end
            loads = 0
            function import(path)
                if path:find('/lang.lua', 1, true) then
                    local function identity(text) return text end
                    return {T=identity, Mark=identity}
                end
                if path:find('/joinobserve.lua', 1, true) then
                    return {Uid=function() end, Pending=function() return false end, Clear=function() end}
                end
                if path == '/scfa/modules/lua/ui/room/roomview.lua' then
                    loads = loads + 1
                end
                return {Leave = function() return false end}
            end
        """)
        lua.execute((UI / "launcher/launcher.lua").read_text(encoding="utf-8") + """
            local launcher = setmetatable({Refresh = function() end}, Launcher)
            launcher:Join({uid = '1', source = 'server'})
            assert(loads == 0)
            accepted = false
            launcher:Join({uid = '2'})
            assert(loads == 0 and launcher.lastError)
            sent, accepted = false, true
            launcher:Join({uid = '3'})
            assert(sent and loads == 0 and not launcher.lastError)
        """)

    def test_new_room_paints_at_entry_and_first_frame_and_classic_defers_until_shown(self):
        lua = LuaRuntime()
        lua.execute("""
            function LOG() end
            function FafOnline_Status() return {match='running',matchGame='1'} end
            function FafOnline_Games() return {} end
            local prop = setmetatable({Set = function() end}, {__call = function() return 100 end})
            function GetFrame()
                return setmetatable({SetNeedsFrameUpdate = function(self) ticker = self end},
                    {__index = function() return prop end})
            end
            function import()
                return setmetatable({
                    Colors = {}, Low = function() return false end, GetFromCurrentProfile = function() return classic end,
                    Button = function(_, label, click)
                        if label == 'Main menu' then mainMenu = click end
                        return GetFrame()
                    end,
                    FrameUnits = function() return 1600, 900 end,
                    InvScaleNumber = function(n) return n end,
                }, {__index = function() return GetFrame end})
            end
        """)
        lua.execute((UI / "room/roomview.lua").read_text(encoding="utf-8") + """
            function LobbyView:BuildRows() end
            function LobbyView:BuildMap() self.mapCard = GetFrame() end
            function LobbyView:Refresh() paints = paints + 1 end
            local api = {GUI = GetFrame, IsHost = function() return false end,
                IsSinglePlayer = function() return false end}
            paints, classic = 0, false
            Create(api)
            assert(mainMenu, 'joined players can open the main menu')
            assert(paints == 1)
            ticker:OnFrame(0.016)
            assert(paints == 2)
            ticker:OnFrame(0.3)
            assert(paints == 3)
            paints, classic = 0, true
            local room = Create(api)
            assert(paints == 0)
            room:SetClassic(false)
            assert(paints == 1)
            -- A host disconnect puts FAF's popup above the guest menu on the Escape stack.
            room.root.IsHidden = function() return false end
            local dismissed, returned = false, false
            room.browser = {Back = function() assert(dismissed); returned = true end}
            assert(OnClosed('Host left', function() end, {Close = function() dismissed = true end}))
            assert(returned)
        """)

    def test_deferred_ping_labels_follow_their_own_group(self):
        hook = (SCFA / "lua/ui/lobby/lobby.lua").read_text(encoding="utf-8")
        start = hook.index("local function StartClassicPingReadings()")
        end = hook.index("local originalCreateUI = CreateUI", start)
        LuaRuntime().execute(hook[start:end] + """
            GUI = {slots = {}}
            function ForkThread() end
            LayoutHelpers = {AtCenterIn = function() end}
            function noop() end
            UIUtil = {CreateText = function(group)
                return {SetDropShadow = noop, DisableHitTest = noop,
                    Depth = {Set = function(_, read) group.read = read end}}
            end}
            for i = 1, 16 do
                -- Each status bar is one level above its group. Its label belongs two levels above it.
                GUI.slots[i] = {pingGroup = {Depth = function() return i end},
                    pingStatus = {Depth = function() return i + 1 end}}
            end
            StartClassicPingReadings()
            for i, slot in ipairs(GUI.slots) do
                assert(slot.pingGroup.read() == i + 3)
            end
        """)
