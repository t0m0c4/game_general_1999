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

    def test_god_mode_resources_science_and_generals(self) -> None:
        eng = GameEngine(GameConfig(num_states=6, seed=42))
        p = eng.player
        eng.set_god_mode_enabled(True)
        self.assertTrue(eng.god_mode_enabled)

        cash_before = p.treasury
        grain_before = p.grain
        peasants_before = p.peasants
        soldiers_before = p.guard_soldiers
        sci_before = p.scientists

        eng.god_add_resources(
            treasury=50000, grain=5000, peasants=1000, soldiers=1000, scientists=200
        )
        self.assertEqual(p.treasury, cash_before + 50000)
        self.assertEqual(p.grain, grain_before + 5000)
        self.assertEqual(p.peasants, peasants_before + 1000)
        self.assertEqual(p.guard_soldiers, soldiers_before + 1000)
        self.assertEqual(p.scientists, sci_before + 200)
        self.assertEqual(sum(p.science_allocation.values()), p.scientists)

        eng.god_boost_science(3)
        for b in ScienceBranch:
            self.assertEqual(p.science_levels[b], 4)

        legend = eng.god_spawn_legend_general()
        self.assertIsNotNone(legend)
        assert legend is not None
        self.assertEqual(legend.skill, 99)
        self.assertEqual(legend.speed, 99)
        self.assertEqual(legend.intelligence, 99)
        self.assertEqual(legend.morale, 100)
        self.assertEqual(legend.age, 20)

        p.stability = 30
        legend.morale = 40
        eng.god_restore_morale()
        self.assertEqual(p.stability, 100)
        self.assertEqual(legend.morale, 100)

    def test_god_mode_invincibility_and_annexation(self) -> None:
        eng = GameEngine(GameConfig(num_states=6, seed=77))
        p = eng.player
        eng.god_set_invincible(True)
        self.assertTrue(eng.god_mode_enabled)
        self.assertTrue(p.god_invincible)

        # Attack a strongly fortified neighbor with tiny force -> still wins with 0 losses
        legend = eng.god_spawn_legend_general()
        assert legend is not None
        legend.age = 90  # should also survive old-age check while invincible
        eng.transfer_troops_to_general(p, legend.id, 10)
        target = eng.neighboring_states(p.id)[0]
        target.guard_soldiers = 5000
        target_start_km2 = target.territory

        # Force zero grain and treasury to confirm no famine or desertion
        p.grain = 0
        p.treasury = 0
        peasants_before = p.peasants
        sci_before = p.scientists
        soldiers_before = p.total_soldiers

        legend.order = GeneralOrderType.ATTACK
        legend.target_state_id = target.id
        eng.end_turn()

        self.assertEqual(legend.soldiers, 10)
        self.assertEqual(p.total_soldiers, soldiers_before)
        self.assertGreaterEqual(p.peasants, peasants_before)
        self.assertEqual(p.scientists, sci_before)
        self.assertEqual(p.stability, 100)
        self.assertLess(target.territory, target_start_km2)
        self.assertIn(legend, p.generals)

        # Weaken rival
        eng.god_weaken_state(target.id)
        self.assertEqual(target.stability, 25)

        # Annex single rival
        self.assertTrue(eng.god_annex_state(target.id))
        self.assertTrue(target.eliminated)
        self.assertEqual(target.territory, 0)
        self.assertEqual(
            p.territory, eng.world_map.count_territory_km2(p.id)
        )

        # Annex all remaining rivals -> instant victory
        eng.god_annex_all_rivals()
        self.assertEqual(len(eng.living_states()), 1)
        self.assertTrue(eng.game_over)
        self.assertEqual(eng.winner_id, p.id)

    def test_god_mode_defensive_invincibility_and_disable(self) -> None:
        eng = GameEngine(GameConfig(num_states=4, seed=55))
        p = eng.player
        eng.god_set_invincible(True)

        # Massive enemy attacks invincible player -> player takes 0 losses
        attacker = eng.neighboring_states(p.id)[0]
        cand = eng.candidates[0]
        attacker.treasury = 10000
        ok, _ = eng.recruit_candidate(attacker, cand.id)
        self.assertTrue(ok)
        enemy_gen = attacker.generals[0]
        enemy_gen.soldiers = 5000
        enemy_gen.morale = 100
        enemy_gen.order = GeneralOrderType.ATTACK
        enemy_gen.target_state_id = p.id

        p_soldiers_before = p.total_soldiers
        p_land_before = p.territory
        eng._resolve_all_battles(eng.turn + 1)
        self.assertEqual(p.total_soldiers, p_soldiers_before)
        self.assertEqual(p.territory, p_land_before)
        self.assertLess(enemy_gen.soldiers, 5000)

        # Disabling god mode turns off invincibility
        eng.set_god_mode_enabled(False)
        self.assertFalse(eng.god_mode_enabled)
        self.assertFalse(p.god_invincible)


if __name__ == "__main__":
    unittest.main()
