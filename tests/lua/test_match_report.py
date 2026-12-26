"""Run the post-game Lua with a small stand-in for the glass canvas."""
import csv
from pathlib import Path
import unittest

from lupa.lua51 import LuaRuntime


ROOT = Path(__file__).resolve().parents[2] / "data/scfa"
GAME = ROOT / "modules/lua/ui/game"


class MatchReport(unittest.TestCase):
    def setUp(self):
        self.lua = LuaRuntime()
        self.run_lua = self.lua.execute
        self.run_lua((GAME / "matchanalysis.lua").read_text(encoding="utf8"))
        self.run_lua("""
            function sample(i)
                return { resources = { massin = { rate = i, total = 10*i, reclaimed = 2*i } },
                    general = { kills = { mass = i }, lost = { mass = 2*i } } }
            end
            players, data = {}, { focusArmyIndex = 3, history = {}, current = {}, interval = 30 }
            for i = 1, 16 do
                players[i] = { name = 'Player'..i, team = i <= 3 and 2 or 3, index = i }
            end
            for i = 0, 7 do
                data.history[i+1] = { [3] = sample(i), [4] = i < 4 and sample(i) or nil }
            end
            data.current = { [3] = sample(9), [4] = sample(3) }
            timeline = Timeline(data, 221)
        """)

    def test_data_and_windows(self):
        self.run_lua("""
            local p = Select(players, data.focusArmyIndex)
            assert(p[1].index == 3 and p[2].index == 4)
            local v = Series(timeline, p[1], Groups[1][2][1])
            assert(v[1] == 0 and v[9] == 90 and Swing(timeline, v, 180) == 7)
            assert(Window(timeline, 9, 180) == 3 and Nearest(timeline, 219) == 9)
            assert(Series(timeline, p[1], Groups[3][2][1])[9] == -9)
            local share = Series(timeline, p[1], Groups[1][2][5])
            assert(share[1] == nil and share[9] == 20)
            local gap = Series(timeline, p[2], Groups[1][2][1])
            assert(gap[5] == nil and gap[9] == 30 and not Swing(timeline, gap, 180))
            local exact = Timeline(data, 210)
            assert(exact.count == 8 and exact.points[8] == data.current)
            assert(Timeline({current = {}}, 0).count == 1)
        """)

    def test_replay_uses_observer_ticks_and_armies(self):
        self.run_lua("""
            local a = {index = 7, name = 'Scout', score = sample(1)}
            local b = {index = 2, name = 'Pilot', score = sample(4)}
            local c = {index = 7, name = 'Scout', score = sample(6)}
            local data, roster = Replay({{tick = 17, armies = {a,b}}, {tick = 308, armies = {c}}},
                {{name = 'Pilot', team = '2'}, {name = 'Scout', team = '3'}})
            assert(roster[1].index == 2 and roster[2].team == 3)
            local timeline = Timeline(data, data.seconds)
            assert(timeline.count == 2 and timeline.times[1] == 1.7 and timeline.times[2] == 30.8)
            assert(Series(timeline, roster[2], Groups[1][2][1])[2] == 60)
            assert(Series(timeline, roster[1], Groups[1][2][1])[2] == nil)
            local uneven = Timeline({times = {1.4, 182}, history = {{}, {}}, current = {}}, 182)
            assert(Swing(uneven, {1, 9}, 180) == 2 and Window(uneven, 2, 180) == 1)
        """)

    def test_export(self):
        rows = self.run_lua("""players[3].name = '=a,"b"'
            return Export(timeline, {players[3]})""")
        parsed = list(csv.reader(rows.splitlines()))
        self.assertIn(["221", "3", "'=a,\"b\"", "Mass", "Income/s", "90"], parsed)
        self.assertTrue(all(len(r) == 6 and r[1] == "3" for r in parsed[1:]))

    def test_controls(self):
        self.run_lua("""
            function import(path)
                if path:find('glass') then return {Argb = tostring, Px = function() return 1 end} end
                if path:find('vector') then return {Parts = {N = tostring}} end
                return _G
            end
            function ForkThread(f) f() end
            function CopyToClipboard(text) copied = text end
            canvas = {
                T = {}, Text = function() return {GetStringAdvance = function() return 10 end} end,
                Solid = function(x,y,z,w,h) assert(w > 0 and h > 0) end,
                Picture = function(_,x,y,w,h,d,key,body) svg = body() end,
                Chip = function(_,x,y,w,label,on,click) chips[label] = click end,
                Area = function(_,x,y,w,h,d,click) table.insert(areas, click) end
            }
        """)
        self.run_lua((GAME / "matchreport.lua").read_text(encoding="utf8"))
        self.run_lua("""
            local state = Create(data, players, 221)
            local screen = {report = state, panel = {Left = function() return 0 end}}
            function screen.Repaint()
                chips, areas = {}, {}
                Draw(screen, canvas, players, 40, 170, 1070, 430)
            end
            screen.Repaint()
            assert(svg:find('<path'))
            local click = {Type = 'ButtonPress', Modifiers = {Left = true}, MouseX = 400}
            areas[1](click)
            areas[2](click)
            areas[5](click)
            assert(table.getn(state.selected) == 4 and state.selected[4] == players[2])
            chips['>']()
            assert(state.offset > 0)
            chips['P1 biggest 3m swing  03:00']()
            assert(state.finish == 7)
            areas[table.getn(areas)](click)
            assert(state.finish == 1)
            chips['Full game']()
            assert(state.finish == 9)
            for i, group in ipairs(Groups) do
                chips[group[1]]()
                for j, metric in ipairs(group[2]) do
                    chips[metric[1]]()
                    assert(state.group == i and state.metric == j)
                end
            end
            chips['Copy selected data (CSV)']()
            assert(copied:find('Player3'))
        """)

    def test_live_history_batches(self):
        self.run_lua("""
            local history, work = {}, {times = {}, points = {}}
            for i = 1, 129 do history[i] = {i} end
            local scores = {history = history, current = {}, interval = 30}
            assert(not Timeline(scores, 3900, work) and #work.points == 64)
            assert(not Timeline(scores, 3900, work) and #work.points == 128)
            local result = Timeline(scores, 3900, work)
            local full = Timeline(scores, 3900)
            assert(result.count == full.count)
            for i = 1, full.count do
                assert(result.times[i] == full.times[i] and result.points[i] == full.points[i])
            end
        """)

    def test_wait_for_final_scores(self):
        self.run_lua("""
            now, requests, warnings, opened = 0, 0, 0, 0
            ScfaUi_Svg = true
            scoreData = {}
            function GetSessionClients() return {} end
            function import(path)
                if path == '/lua/ui/dialogs/disconnect.lua' then
                    assert(rawget(_G, 'ScfaMatchEnded') ~= nil, 'FAF rejects undeclared module fields')
                end
                return _G
            end
            function GetSystemTimeSeconds() return now end
            function GetFrame() return {GetTopmostDepth = function() return 1 end} end
            function LOG() end
            function WARN() warnings = warnings + 1 end
            function CreateText()
                label = {Depth = {Set = LOG}, DisableHitTest = LOG, SetNeedsFrameUpdate = LOG,
                    SetText = function(self, msg) self.text = msg end,
                    Destroy = function(self) self.destroyed = true end}
                return label
            end
            AtCenterIn, DisableWorldSounds, StopAllSounds, BeginScore = LOG, LOG, LOG, LOG
            function SessionEndGame() requests = requests + 1 end
            function SessionIsPaused() return true end
            function SessionResume() resumed = true end
            function CreateDialog2(won) assert(won) opened = opened + 1 end
            function CreateDialog() original = true end
        """)
        self.run_lua((ROOT / "lua/ui/dialogs/disconnect.lua").read_text(encoding="utf8").replace("!=", "~="))
        self.run_lua((ROOT / "lua/ui/dialogs/score.lua").read_text(encoding="utf8"))
        self.run_lua("""
            CreateDialog(true, true)
            assert(original and requests == 0)
            CreateDialog(true)
            CreateDialog(true)
            assert(requests == 1 and scoreScreenActive)
            label:OnFrame()
            now = 11
            scoreData = {interval = 30, current = {}}
            label:OnFrame()
            label:OnFrame()
            assert(resumed and label.text and warnings == 1 and opened == 0)
            scoreData.history = {}
            label:OnFrame()
            assert(label.destroyed and opened == 1)
        """)

    def test_end_signal_releases_peers_once(self):
        self.run_lua("""
            Sync = {}
            updates, closed, ended, reported = 0, 0, 0, 0
            function LOG() end
            function import(path) return _G end
            function GetSessionClients() return {} end
            function Enabled() return false end
            function Close() end
            function Update() updates = updates + 1 end
            function DestroyDialog() closed = closed + 1 end
            function SessionIsReplay() return replay end
            function SessionIsMultiplayer() return multiplayer end
            function SessionIsGameOver() return false end
            function OnSync() if Sync.GameEnded and multiplayer and not replay then reported = reported + 1 end end
            function SessionEndGame()
                assert(reported == 1)
                ended = ended + 1
            end
        """)
        hooks = ROOT / "lua"
        self.run_lua((hooks / "ui/dialogs/disconnect.lua").read_text(encoding="utf8").replace("!=", "~="))
        self.run_lua((hooks / "UserSync.lua").read_text(encoding="utf8"))
        self.run_lua("""
            assert(ScfaMatchEnded == false)
            multiplayer = true
            Sync = {GameResult = {{1, "defeat -10"}}}
            OnSync()
            Update()
            Sync = {GameEnded = true}
            replay = true
            OnSync()
            replay, multiplayer = false, false
            OnSync()
            assert(updates == 1 and ended == 0 and closed == 0)
            multiplayer = true
            OnSync()
            OnSync()
            Update()
            assert(ended == 1 and closed == 1 and updates == 1)
            assert(reported == 2)
            -- A score request made before the final packet already disconnected.
            ScfaMatchEnded, scoreScreenActive = false, true
            OnSync()
            assert(ended == 1 and closed == 2)
        """)

    def test_classic_fallback(self):
        self.run_lua("""
            function CreateSkirmishScreen() classic = (classic or 0) + 1 end
            function WARN() end
            function import() return report end
            report = {Close = function() closed = true end, Open = function() error('fail') end}
        """)
        self.run_lua((ROOT / "lua/ui/dialogs/score.lua").read_text(encoding="utf8"))
        self.run_lua("""
            CreateSkirmishScreen(true, false)
            ScfaUi_Svg = true
            CreateSkirmishScreen(true, true)
            CreateSkirmishScreen(true, false)
            assert(closed and classic == 3)
            report.Open = function(_,_,_,back) goBack = back return {root = 42} end
            CreateSkirmishScreen(true, false)
            assert(dialog == 42)
            goBack()
            assert(not dialog and classic == 4)
        """)
