"""Unit tests for the General (1999) simulation engine."""

import json
import unittest

from general_game.engine import GameEngine
from general_game.models import GameConfig, GeneralOrderType, ScienceBranch


class TestGeneralEngine(unittest.TestCase):
    def test_equal_starting_conditions(self) -> None:
        for n in (2, 8, 20):
            eng = GameEngine(GameConfig(num_states=n, seed=42))
            self.assertEqual(len(eng.states), n)
            territories = {s.territory for s in eng.states}
            self.assertEqual(len(territories), 1)
            self.assertGreater(next(iter(territories)), 0)
            for s in eng.states:
                self.assertEqual(sum(s.science_allocation.values()), s.scientists)
                self.assertGreater(len(eng.neighboring_states(s.id)), 0)

    def test_hire_and_trade_grain(self) -> None:
        eng = GameEngine(GameConfig(num_states=6, seed=10))
        p = eng.player
        start_cash = p.treasury
        ok, _ = eng.hire_soldiers(p, 10)
        self.assertTrue(ok)
        self.assertEqual(p.guard_soldiers, 35)
        self.assertLess(p.treasury, start_cash)

        ok, _ = eng.hire_scientists(p, 2)
        self.assertTrue(ok)
        self.assertEqual(p.scientists, 5)
        self.assertEqual(sum(p.science_allocation.values()), 5)

        ok, _ = eng.sell_grain(p, 200)
        self.assertTrue(ok)
        self.assertEqual(p.grain, 1000)

        ok, _ = eng.buy_grain(p, 50)
        self.assertTrue(ok)
        self.assertEqual(p.grain, 1050)

    def test_science_advancement(self) -> None:
        eng = GameEngine(GameConfig(num_states=4, seed=7))
        p = eng.player
        p.treasury = 5000
        p.peasants = 2000
        eng.hire_scientists(p, 15)
        for b in ScienceBranch:
            p.science_allocation[b] = 0
        p.science_allocation[ScienceBranch.AGRICULTURE] = p.scientists
        for _ in range(4):
            eng.end_turn()
        self.assertGreater(p.science_levels[ScienceBranch.AGRICULTURE], 1)

    def test_combat_and_territory_transfer(self) -> None:
        eng = GameEngine(GameConfig(num_states=4, seed=123))
        p = eng.player
        p.treasury = 5000
        p.peasants = 3000
        eng.hire_soldiers(p, 200)
        cand = eng.candidates[0]
        ok, _ = eng.recruit_candidate(p, cand.id)
        self.assertTrue(ok)
        gen = p.generals[0]
        eng.transfer_troops_to_general(p, gen.id, 180)
        target = eng.neighboring_states(p.id)[0]
        target_start_km2 = target.territory
        player_start_km2 = p.territory

        gen.order = GeneralOrderType.ATTACK
        gen.target_state_id = target.id
        eng.end_turn()

        # Total world territory remains conserved
        total_km2 = sum(s.territory for s in eng.states)
        self.assertEqual(
            total_km2,
            sum(
                1 for o in eng.world_map.owners if o >= 0
            ) * eng.world_map.km2_per_cell,
        )
        self.assertGreater(p.territory, player_start_km2)
        self.assertLess(target.territory, target_start_km2)

    def test_multi_turn_ai_and_serialization(self) -> None:
        eng = GameEngine(GameConfig(num_states=10, seed=99))
        for _ in range(15):
            if eng.game_over:
                break
            eng.end_turn()
        self.assertGreaterEqual(eng.turn, 2)
        raw = json.dumps(eng.to_dict())
        loaded = GameEngine.from_dict(json.loads(raw))
        self.assertEqual(loaded.turn, eng.turn)
        self.assertEqual(len(loaded.states), len(eng.states))
        self.assertEqual(loaded.player.territory, eng.player.territory)
        self.assertEqual(loaded.world_map.owners, eng.world_map.owners)


if __name__ == "__main__":
    unittest.main()
