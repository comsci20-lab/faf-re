"""Unit tests of lobby.py: the reference file and the lobby's prediction (issue #779). The engine's copy of the
prediction is pinned to lobby_vectors.py's values by tests/sim/SimSpeedPredictTests.cpp."""
import os
import tempfile
import unittest

import lobby
import lobby_vectors


class Encoding(unittest.TestCase):
    def test_known_ratios(self):
        self.assertEqual(lobby.encode_ratio(1.0), "Q$")
        self.assertEqual(lobby.encode_ratio(0.5), "Nj")
        self.assertEqual(lobby.encode_ratio(2.0), "S8")

    def test_round_trip_within_half_a_step(self):
        for ratio in (0.07, 0.31, 0.999, 1.0, 1.37, 4.2, 15.0):
            back = lobby.decode_ratio(lobby.encode_ratio(ratio))
            self.assertAlmostEqual(back / ratio, 1.0, delta=0.0018)

    def test_clamped_outside_the_range(self):
        self.assertAlmostEqual(lobby.decode_ratio(lobby.encode_ratio(1e-9)), 2.0 ** -20.25, places=12)
        self.assertAlmostEqual(lobby.decode_ratio(lobby.encode_ratio(1e9)) / 2.0 ** (4049 / 200.0), 1.0, places=9)


class File(unittest.TestCase):
    def test_write_then_read(self):
        refs = lobby_vectors.synthetic()
        with tempfile.TemporaryDirectory() as folder:
            path = os.path.join(folder, "reference.txt")
            lobby.write_references(refs, path, "two synthetic games")
            back = lobby.read_references(path)
        self.assertEqual([r.id for r in back], ["1001", "1002"])
        for a, b in zip(refs, back):
            self.assertEqual((a.players, a.ai, a.map_size, a.unit_cap), (b.players, b.ai, b.map_size, b.unit_cap))
            self.assertEqual(a.collected, b.collected)
            self.assertEqual([round(u) for u in a.units], b.units)
            self.assertEqual(len(a.ratio), len(b.ratio))
            for x, y in zip(a.ratio, b.ratio):
                self.assertAlmostEqual(y / x, 1.0, delta=0.0018)


class Prediction(unittest.TestCase):
    def setUp(self):
        self.refs = lobby_vectors.synthetic()
        self.curves = [lobby.GameCurve(steps, c, k) for steps, c, k in lobby_vectors.CURVES]

    def test_pick_prefers_the_same_size_players_and_ai(self):
        self.assertEqual(lobby.pick(self.refs, 6, True, 1024.0, 1), [1])
        self.assertEqual(lobby.pick(self.refs, 2, False, 512.0, 1), [0])

    def test_game_is_its_slowest_player(self):
        out = lobby.predict(self.refs, self.curves, 6, True, 1024.0)
        self.assertEqual(out["references"], 2)
        fast, slow = out["players"]
        self.assertLessEqual(fast["p99"], slow["p99"])
        self.assertEqual(out["game"]["share"], max(fast["share"], slow["share"]))
        self.assertLessEqual(out["game"]["throughput"], min(fast["throughput"], slow["throughput"]) + 1e-9)

    def test_requested_speed_caps_the_settled_speed(self):
        out = lobby.predict(self.refs, self.curves[:1], 2, False, 512.0, requested=3)
        self.assertEqual(out["players"][0]["speed"], 3)

    def test_lowest_held_needs_a_whole_window(self):
        # -5 lasts 20 beats, less than the window, so the lowest speed held is the -2 around it
        self.assertEqual(lobby.lowest_held([0] * 50 + [-2] * 150 + [-5] * 20 + [0] * 100), -2)
        self.assertIsNone(lobby.lowest_held([-3] * (lobby.SLOW_BEATS - 1)))

    def test_one_game_slowing_down(self):
        speeds = [5] * 300 + [-3] * 200 + [5] * 500
        out = lobby.evaluate([50.0] * len(speeds), speeds, 0, 500.0)
        self.assertEqual((out["speed"], out["lowest"]), (0, -3))
        self.assertAlmostEqual(out["below"], 0.2)
        self.assertAlmostEqual(out["slow"], 0.5)
        self.assertAlmostEqual(out["slow"] / out["minutes"], 0.3)
        short = lobby.evaluate([50.0] * 50, [-3] * 50, 0, 500.0)
        self.assertEqual(short["lowest"], short["speed"])

    def test_slowed_games_take_the_middle_of_two(self):
        def outcome(below, slow):
            return {"speed": 0, "lowest": -1, "below": below, "slow": slow, "minutes": 10.0, "throughput": 1.0,
                    "p99": 50.0}
        out = lobby.aggregate([outcome(0.2, 2.0), outcome(0.4, 6.0), outcome(0.0, -1.0)], False)
        self.assertAlmostEqual(out["below"], 0.3)
        self.assertAlmostEqual(out["slow_at"], 0.4)
        self.assertEqual(out["lowest"], -1)

    def test_a_curve_measured_to_fewer_units_is_marked(self):
        short = lobby.GameCurve(lobby_vectors.CURVES[0][0][:3], 3.0, 4e-8)
        out = lobby.predict(self.refs, [short], 6, True, 1024.0, count=1)
        self.assertTrue(out["players"][0]["beyond"])


if __name__ == "__main__":
    unittest.main()
