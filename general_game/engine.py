"""Core turn-based simulation engine for General (1999)."""

from __future__ import annotations

import random
from typing import Dict, List, Optional, Tuple

from .mapgen import WorldMap, generate_world_map
from .models import (
    AIPersonality,
    GameConfig,
    General,
    GeneralOrderType,
    SCIENCE_BRANCH_META,
    ScienceBranch,
    State,
    StateHistoryPoint,
    TurnLogEntry,
)

STATE_PALETTE = [
    "#3584e4",  # Adwaita Blue (Player default)
    "#e01b24",  # Red
    "#2ec27e",  # Emerald
    "#f5c211",  # Gold
    "#9141ac",  # Purple
    "#ff7800",  # Orange
    "#00b4d8",  # Cyan
    "#c64600",  # Rust
    "#613583",  # Deep Violet
    "#26a269",  # Forest
    "#e66100",  # Amber
    "#1c71d8",  # Cobalt
    "#ed333b",  # Crimson
    "#57e389",  # Mint
    "#f6d32d",  # Sun
    "#c061cb",  # Orchid
    "#986a44",  # Bronze
    "#63452c",  # Umber
    "#77767b",  # Slate
    "#1a5fb4",  # Navy
]

AI_STATE_NAMES = [
    "Valoria", "Krasnia", "Norden", "Ostmark", "Tarkis", "Vesperia",
    "Solaria", "Zemlya", "Aurelia", "Drakonia", "Boreal", "Karth",
    "Mirelia", "Sarmatia", "Valken", "Eldoria", "Rivia", "Caledon",
    "Thule", "Novaria",
]

AI_RULER_NAMES = [
    "Marshal Voron", "General Kael", "Duke Orlov", "Commander Vance",
    "Baron Stern", "Marshal Drago", "General Alaric", "Prince Volkov",
    "Marshal Soren", "General Helena", "Count Falk", "Marshal Rurik",
    "General Darius", "Lady Astrid", "Marshal Korin", "General Cassian",
    "Duke Vane", "Marshal Bogdan", "General Tarek", "Baroness Kira",
]

GENERAL_FIRST_NAMES = [
    "Alexei", "Victor", "Marcus", "Ivan", "Konrad", "Dmitry", "Julian",
    "Nikolai", "Soren", "Roman", "Erik", "Leonid", "Anton", "Maxim",
    "Arthur", "Oleg", "Stefan", "Boris", "Sergei", "Lukas", "Hector",
]

GENERAL_LAST_NAMES = [
    "Volkov", "Petrov", "Vance", "Keller", "Morozov", "Richter", "Novikov",
    "Berg", "Orlov", "Sokolov", "Mercer", "Kuznetsov", "Wagner", "Lebedev",
    "Steiner", "Fedorov", "Grant", "Pavlov", "Kovacs", "Bauer", "Tarasov",
]

SOLDIER_HIRE_COST = 12
SCIENTIST_HIRE_COST = 35
SOLDIER_WAGE = 2
SCIENTIST_WAGE = 5
GENERAL_UPKEEP = 15


class GameEngine:
    """Self-contained simulation state and simultaneous turn resolver."""

    def __init__(self, config: Optional[GameConfig] = None) -> None:
        self.config = config or GameConfig()
        seed = (
            self.config.seed
            if self.config.seed is not None
            else random.SystemRandom().randrange(1, 2**31 - 1)
        )
        self.seed = seed
        self.rng = random.Random(seed)
        self.turn: int = 1
        self.grain_price: float = 2.4
        self.states: List[State] = []
        self.world_map: WorldMap
        self.candidates: List[General] = []
        self.turn_logs: List[TurnLogEntry] = []
        self.next_general_id: int = 1
        self.winner_id: Optional[int] = None
        self.game_over: bool = False
        self.god_mode_enabled: bool = False

        self._init_new_game()

    def _init_new_game(self) -> None:
        n = max(2, min(20, self.config.num_states))
        self.world_map = generate_world_map(n, self.config.starting_territory, self.rng)

        names = list(AI_STATE_NAMES)
        rulers = list(AI_RULER_NAMES)
        self.rng.shuffle(names)
        self.rng.shuffle(rulers)

        personalities = [
            AIPersonality.BALANCED,
            AIPersonality.RAIDER,
            AIPersonality.SCIENTIST,
            AIPersonality.ECONOMIST,
        ]

        self.states = []
        for sid in range(n):
            is_player = sid == 0
            actual_km2 = self.world_map.count_territory_km2(sid)
            s_name = self.config.player_state_name if is_player else names[sid % len(names)]
            r_name = self.config.player_ruler_name if is_player else rulers[sid % len(rulers)]
            pers = (
                AIPersonality.BALANCED
                if is_player
                else personalities[(sid - 1) % len(personalities)]
            )
            st = State(
                id=sid,
                name=s_name,
                ruler=r_name,
                color=STATE_PALETTE[sid % len(STATE_PALETTE)],
                is_player=is_player,
                personality=pers,
                territory=actual_km2,
                treasury=550,
                grain=1200,
                peasants=900,
                scientists=3,
                guard_soldiers=25,
                tax_rate=15,
                stability=88,
            )
            st.normalize_science_allocation()
            st.relations = {oid: 10 for oid in range(n) if oid != sid}
            self.states.append(st)

        self._record_history()
        self.refresh_candidates()
        self.turn_logs.append(
            TurnLogEntry(
                turn=1,
                category="event",
                message=(
                    f"Year 1 begins! {n} rival states enter the struggle for hegemony, "
                    f"each starting with {self.states[0].territory} km²."
                ),
                important=True,
            )
        )

    @property
    def player(self) -> State:
        return self.states[0]

    def state_by_id(self, state_id: int) -> Optional[State]:
        for s in self.states:
            if s.id == state_id:
                return s
        return None

    def living_states(self) -> List[State]:
        return [s for s in self.states if not s.eliminated]

    def refresh_candidates(self) -> None:
        self.candidates = [self._generate_general_candidate() for _ in range(4)]

    def _generate_general_candidate(self) -> General:
        fname = self.rng.choice(GENERAL_FIRST_NAMES)
        lname = self.rng.choice(GENERAL_LAST_NAMES)
        age = self.rng.randint(21, 44)
        speed = self.rng.randint(52, 100)
        intel = self.rng.randint(45, 98)
        skill = self.rng.randint(22, 62)
        morale = self.rng.randint(85, 100)
        g = General(
            id=self.next_general_id,
            name=f"{fname} {lname}",
            age=age,
            speed=speed,
            intelligence=intel,
            skill=skill,
            morale=morale,
            experience=self.rng.randint(0, 12),
            soldiers=0,
        )
        self.next_general_id += 1
        return g

    def general_hire_cost(self, gen: General) -> int:
        score = gen.speed * 1.1 + gen.intelligence * 0.9 + gen.skill * 2.2 + gen.experience * 1.5
        age_discount = max(0.7, 1.15 - (gen.age - 20) * 0.012)
        return max(90, int(round(score * 0.72 * age_discount)))

    # --- Player / State Actions ---

    def hire_soldiers(self, state: State, count: int) -> Tuple[bool, str]:
        if count <= 0:
            return False, "Amount must be positive."
        if state.peasants - count < 10:
            return False, "Must retain at least 10 peasants."
        cost = count * SOLDIER_HIRE_COST
        if state.treasury < cost:
            return False, f"Need ${cost:,} (have ${state.treasury:,})."
        state.peasants -= count
        state.guard_soldiers += count
        state.treasury -= cost
        return True, f"Recruited {count:,} soldiers into the Home Guard for ${cost:,}."

    def dismiss_soldiers(self, state: State, count: int) -> Tuple[bool, str]:
        if count <= 0:
            return False, "Amount must be positive."
        if count > state.guard_soldiers:
            return False, "Not enough soldiers in Home Guard."
        state.guard_soldiers -= count
        state.peasants += count
        return True, f"Demobilized {count:,} soldiers back to peasantry."

    def hire_scientists(self, state: State, count: int) -> Tuple[bool, str]:
        if count <= 0:
            return False, "Amount must be positive."
        if state.peasants - count < 10:
            return False, "Must retain at least 10 peasants."
        cost = count * SCIENTIST_HIRE_COST
        if state.treasury < cost:
            return False, f"Need ${cost:,} (have ${state.treasury:,})."
        state.peasants -= count
        state.scientists += count
        state.treasury -= cost
        state.normalize_science_allocation()
        return True, f"Trained {count:,} new scientists for ${cost:,}."

    def dismiss_scientists(self, state: State, count: int) -> Tuple[bool, str]:
        if count <= 0:
            return False, "Amount must be positive."
        if count > state.scientists:
            return False, "Not enough scientists to dismiss."
        state.scientists -= count
        state.peasants += count
        state.normalize_science_allocation()
        return True, f"Dismissed {count:,} scientists."

    def recruit_candidate(self, state: State, candidate_id: int) -> Tuple[bool, str]:
        cand = next((c for c in self.candidates if c.id == candidate_id), None)
        if cand is None:
            return False, "Candidate no longer available."
        cost = self.general_hire_cost(cand)
        if state.treasury < cost:
            return False, f"Need ${cost:,} to commission {cand.name}."
        state.treasury -= cost
        self.candidates.remove(cand)
        state.generals.append(cand)
        return True, f"Commissioned General {cand.name} for ${cost:,}."

    def transfer_troops_to_general(
        self, state: State, general_id: int, delta: int
    ) -> Tuple[bool, str]:
        """Positive delta moves from Guard -> General; negative moves General -> Guard."""
        gen = next((g for g in state.generals if g.id == general_id), None)
        if gen is None:
            return False, "General not found."
        if delta > 0:
            if delta > state.guard_soldiers:
                return False, "Not enough soldiers in Home Guard."
            state.guard_soldiers -= delta
            gen.soldiers += delta
            return True, f"Assigned {delta:,} soldiers to {gen.name}."
        elif delta < 0:
            take = -delta
            if take > gen.soldiers:
                return False, f"{gen.name} only commands {gen.soldiers:,} soldiers."
            gen.soldiers -= take
            state.guard_soldiers += take
            return True, f"Returned {take:,} soldiers to Home Guard."
        return True, "No change."

    def buy_grain(self, state: State, tons: int) -> Tuple[bool, str]:
        if tons <= 0:
            return False, "Amount must be positive."
        cost = int(round(tons * self.grain_price))
        if state.treasury < cost:
            return False, f"Need ${cost:,} to buy {tons:,} t of grain."
        state.treasury -= cost
        state.grain += tons
        return True, f"Bought {tons:,} t of grain for ${cost:,}."

    def sell_grain(self, state: State, tons: int) -> Tuple[bool, str]:
        if tons <= 0:
            return False, "Amount must be positive."
        if tons > state.grain:
            return False, f"Only {state.grain:,} t of grain in granaries."
        # Selling yields 90% of market price (merchant margin)
        revenue = int(round(tons * self.grain_price * 0.9))
        state.grain -= tons
        state.treasury += revenue
        return True, f"Sold {tons:,} t of grain for ${revenue:,}."

    # --- Simulation Formulas & Forecasts ---

    def max_population(self, state: State) -> int:
        lvl = state.science_levels[ScienceBranch.POPULATION_DENSITY]
        density = 3.2 + 0.85 * (lvl - 1)
        return max(100, int(round(state.territory * density)))

    def expected_grain_harvest(self, state: State) -> int:
        agri_lvl = state.science_levels[ScienceBranch.AGRICULTURE]
        arable_workers = min(state.peasants, int(state.territory * 3.0))
        yield_per_peasant = 1.15 + 0.24 * (agri_lvl - 1)
        return int(round(arable_workers * yield_per_peasant))

    def expected_grain_consumption(self, state: State) -> int:
        return int(
            round(
                state.peasants * 0.55
                + state.total_soldiers * 0.85
                + state.scientists * 0.65
            )
        )

    def expected_tax_income(self, state: State) -> int:
        fin_lvl = state.science_levels[ScienceBranch.FINANCE]
        fin_mult = 1.45 + 0.28 * (fin_lvl - 1)
        return int(round(state.peasants * (state.tax_rate / 100.0) * fin_mult))

    def expected_wages(self, state: State) -> int:
        return (
            state.total_soldiers * SOLDIER_WAGE
            + state.scientists * SCIENTIST_WAGE
            + len(state.generals) * GENERAL_UPKEEP
        )

    def research_threshold(self, current_level: int) -> float:
        return 12.0 * (1.42 ** (current_level - 1))

    def military_multiplier(self, state: State) -> float:
        lvl = state.science_levels[ScienceBranch.MILITARY]
        return 1.0 + 0.16 * (lvl - 1)

    def neighboring_states(self, state_id: int) -> List[State]:
        adj_ids = self.world_map.neighboring_states(state_id)
        return [
            s
            for s in self.states
            if s.id in adj_ids and not s.eliminated
        ]

    # --- Turn Resolution ---

    def end_turn(self) -> List[TurnLogEntry]:
        """Run AI planning, simultaneous battle resolution, economy, science, and aging."""
        if self.game_over:
            return []

        new_logs: List[TurnLogEntry] = []
        next_turn = self.turn + 1

        # 1. AI States plan their turn fairly using the exact same rules as the player
        for st in self.living_states():
            if not st.is_player:
                self._run_ai_planning(st)

        # 2. Collect all attack orders & resolve combat
        battle_logs = self._resolve_all_battles(next_turn)
        new_logs.extend(battle_logs)

        # 3. Economy, Grain, Population, Science, General aging for all living states
        for st in self.living_states():
            st_logs = self._resolve_domestic_turn(st, next_turn)
            new_logs.extend(st_logs)

        # 4. Update global grain market price
        self._update_grain_price()

        # 5. Advance turn counter, record history, refresh general market
        self.turn = next_turn
        self._record_history()
        self.refresh_candidates()

        # 6. Check victory / defeat
        alive = self.living_states()
        if len(alive) == 1:
            self.game_over = True
            self.winner_id = alive[0].id
            new_logs.append(
                TurnLogEntry(
                    turn=self.turn,
                    category="event",
                    message=f"VICTORY! {alive[0].name} ({alive[0].ruler}) has united the entire world!",
                    important=True,
                )
            )
        elif self.player.eliminated:
            self.game_over = True
            new_logs.append(
                TurnLogEntry(
                    turn=self.turn,
                    category="event",
                    message=f"DEFEAT! {self.player.name} has fallen in Year {self.turn}.",
                    important=True,
                )
            )

        self.turn_logs.extend(new_logs)
        return new_logs

    def _resolve_all_battles(self, turn_num: int) -> List[TurnLogEntry]:
        logs: List[TurnLogEntry] = []
        attacks: List[Tuple[State, General, int]] = []

        for st in self.living_states():
            for g in st.generals:
                if (
                    g.order == GeneralOrderType.ATTACK
                    and g.target_state_id is not None
                    and g.soldiers > 0
                ):
                    attacks.append((st, g, g.target_state_id))

        # Shuffle order for simultaneous fairness
        self.rng.shuffle(attacks)

        for atk_state, gen, target_id in attacks:
            if atk_state.eliminated or gen.soldiers <= 0:
                continue
            def_state = self.state_by_id(target_id)
            if def_state is None or def_state.eliminated:
                gen.order = GeneralOrderType.REST
                gen.target_state_id = None
                continue

            # Ensure still neighbors
            if def_state not in self.neighboring_states(atk_state.id):
                if atk_state.is_player:
                    logs.append(
                        TurnLogEntry(
                            turn=turn_num,
                            category="war",
                            message=f"General {gen.name}'s march against {def_state.name} was aborted (no border).",
                        )
                    )
                gen.order = GeneralOrderType.REST
                gen.target_state_id = None
                continue

            # Diplomacy hits
            def_state.relations[atk_state.id] = max(
                -100, def_state.relations.get(atk_state.id, 0) - 45
            )
            # Nearby AIs dislike unchecked warmongering
            for other in self.neighboring_states(atk_state.id):
                if not other.is_player and other.id != def_state.id:
                    other.relations[atk_state.id] = max(
                        -100, other.relations.get(atk_state.id, 0) - 10
                    )

            # Calculate attacking and defending forces
            atk_soldiers = gen.soldiers
            def_guard = def_state.guard_soldiers
            # Reserve generals not currently attacking help defend the homeland
            def_reserve_gens = [
                dg
                for dg in def_state.generals
                if dg.order != GeneralOrderType.ATTACK and dg.soldiers > 0
            ]
            def_reserve_soldiers = sum(dg.soldiers for dg in def_reserve_gens)
            total_def_soldiers = def_guard + def_reserve_soldiers

            atk_mult = self.military_multiplier(atk_state)
            def_mult = self.military_multiplier(def_state)

            atk_gen_factor = (
                0.70 + (gen.skill / 135.0) + min(0.35, gen.experience / 250.0)
            )
            atk_morale_factor = 0.42 + 0.58 * (gen.morale / 100.0)
            atk_power = (
                atk_soldiers
                * atk_mult
                * atk_gen_factor
                * atk_morale_factor
                * self.rng.uniform(0.88, 1.12)
            )

            # Defender gets +15% fortification/home turf bonus
            if def_reserve_gens:
                best_def_gen = max(def_reserve_gens, key=lambda dg: dg.skill)
                def_gen_factor = 0.78 + (best_def_gen.skill / 160.0)
                avg_def_morale = sum(dg.morale for dg in def_reserve_gens) / len(
                    def_reserve_gens
                )
            else:
                def_gen_factor = 0.85
                avg_def_morale = float(def_state.stability)

            def_morale_factor = 0.45 + 0.55 * (avg_def_morale / 100.0)
            def_power = (
                max(1, total_def_soldiers)
                * def_mult
                * 1.15
                * def_gen_factor
                * def_morale_factor
                * self.rng.uniform(0.90, 1.12)
            )
            if total_def_soldiers == 0:
                def_power = 5.0 * def_mult

            if atk_state.god_invincible:
                atk_wins = True
                ratio = 3.0
            elif def_state.god_invincible:
                atk_wins = False
                ratio = 3.0
            else:
                atk_wins = atk_power > def_power
                ratio = (
                    min(3.0, atk_power / max(1.0, def_power))
                    if atk_wins
                    else min(3.0, def_power / max(1.0, atk_power))
                )

            if atk_wins:
                # Attacker Victory
                atk_loss_rate = (
                    0.0
                    if atk_state.god_invincible
                    else min(0.45, 0.08 + 0.22 / ratio)
                )
                def_loss_rate = min(0.75, 0.25 + 0.22 * ratio)

                atk_losses = (
                    0
                    if atk_state.god_invincible
                    else min(
                        gen.soldiers - 1 if gen.soldiers > 1 else 0,
                        int(round(gen.soldiers * atk_loss_rate)),
                    )
                )
                gen.soldiers -= atk_losses

                guard_losses = min(def_state.guard_soldiers, int(round(def_state.guard_soldiers * def_loss_rate)))
                def_state.guard_soldiers -= guard_losses
                res_losses = 0
                for dg in def_reserve_gens:
                    dl = min(dg.soldiers, int(round(dg.soldiers * def_loss_rate * 0.8)))
                    dg.soldiers -= dl
                    dg.morale = max(15, dg.morale - 14)
                    res_losses += dl

                # Territory captured depends on victory margin, army size, and General's Speed!
                base_km2 = max(
                    self.world_map.km2_per_cell,
                    int(round(def_state.territory * min(0.45, 0.14 * ratio))),
                )
                speed_km2 = int(round(base_km2 * (0.45 + 0.75 * (gen.speed / 100.0))))
                # If defender has almost no army left, allow decisive conquest
                if total_def_soldiers <= 10:
                    speed_km2 = max(speed_km2, int(round(def_state.territory * 0.55)))

                captured = self.world_map.transfer_territory(
                    atk_state.id, def_state.id, speed_km2, self.rng
                )
                atk_state.territory = self.world_map.count_territory_km2(atk_state.id)
                def_state.territory = self.world_map.count_territory_km2(def_state.id)

                # Transfer portion of civilian peasants living on conquered land
                if def_state.territory + captured > 0:
                    frac = captured / (def_state.territory + captured)
                    captured_peasants = int(round(def_state.peasants * frac * 0.6))
                    def_state.peasants = max(0, def_state.peasants - captured_peasants)
                    atk_state.peasants += captured_peasants

                # Update general XP, skill, morale
                xp_gain = int(round(6 + 4 * ratio))
                gen.experience += xp_gain
                if self.rng.random() < (gen.intelligence / 120.0):
                    gen.skill = min(100, gen.skill + self.rng.randint(1, 3))
                # Morale drops slightly from campaign weariness if losses were notable
                if atk_state.god_invincible:
                    gen.morale = 100
                else:
                    morale_delta = 3 if atk_loss_rate < 0.15 else -int(round(atk_loss_rate * 22))
                    gen.morale = max(10, min(100, gen.morale + morale_delta))

                msg = (
                    f"{atk_state.name} (Gen. {gen.name}) defeated {def_state.name}, "
                    f"capturing {captured} km²! Losses: {atk_losses:,} vs {guard_losses + res_losses:,}."
                )
                logs.append(
                    TurnLogEntry(
                        turn=turn_num,
                        category="war",
                        message=msg,
                        important=(atk_state.is_player or def_state.is_player),
                    )
                )

                # Check if defender eliminated
                if def_state.territory <= 0:
                    def_state.eliminated = True
                    loot_cash = max(0, def_state.treasury // 2)
                    loot_grain = max(0, def_state.grain // 2)
                    atk_state.treasury += loot_cash
                    atk_state.grain += loot_grain
                    def_state.treasury = 0
                    def_state.grain = 0
                    def_state.guard_soldiers = 0
                    def_state.generals.clear()
                    logs.append(
                        TurnLogEntry(
                            turn=turn_num,
                            category="war",
                            message=(
                                f"{def_state.name} has been completely conquered by {atk_state.name}! "
                                f"Spoils: ${loot_cash:,} and {loot_grain:,} t grain."
                            ),
                            important=True,
                        )
                    )
            else:
                # Defender Victory (Attack repelled)
                atk_loss_rate = min(0.68, 0.22 + 0.20 * ratio)
                def_loss_rate = (
                    0.0
                    if def_state.god_invincible
                    else min(0.35, 0.06 + 0.16 / ratio)
                )

                atk_losses = min(gen.soldiers, max(1, int(round(gen.soldiers * atk_loss_rate))))
                gen.soldiers -= atk_losses
                gen.morale = max(5, gen.morale - self.rng.randint(16, 28))
                gen.experience += 2

                guard_losses = (
                    0
                    if def_state.god_invincible
                    else min(
                        def_state.guard_soldiers,
                        int(round(def_state.guard_soldiers * def_loss_rate)),
                    )
                )
                def_state.guard_soldiers -= guard_losses
                for dg in def_reserve_gens:
                    dl = (
                        0
                        if def_state.god_invincible
                        else min(
                            dg.soldiers,
                            int(round(dg.soldiers * def_loss_rate * 0.7)),
                        )
                    )
                    dg.soldiers -= dl
                    dg.experience += 4
                    dg.morale = 100 if def_state.god_invincible else min(100, dg.morale + 5)

                logs.append(
                    TurnLogEntry(
                        turn=turn_num,
                        category="war",
                        message=(
                            f"{def_state.name} repelled {atk_state.name}'s invasion (Gen. {gen.name})! "
                            f"Losses: {guard_losses:,} vs {atk_losses:,}."
                        ),
                        important=(atk_state.is_player or def_state.is_player),
                    )
                )

            # Reset order after execution
            gen.order = GeneralOrderType.REST
            gen.target_state_id = None

        return logs

    def _resolve_domestic_turn(self, st: State, turn_num: int) -> List[TurnLogEntry]:
        logs: List[TurnLogEntry] = []

        # 1. Grain Harvest & Consumption
        weather = self.rng.uniform(0.90, 1.12)
        harvest = int(round(self.expected_grain_harvest(st) * weather))
        consumption = self.expected_grain_consumption(st)
        st.grain += harvest

        if st.god_invincible:
            st.grain = max(0, st.grain - consumption)
            st.stability = 100
            famine = False
        elif st.grain >= consumption:
            st.grain -= consumption
            famine = False
        else:
            deficit = consumption - st.grain
            st.grain = 0
            famine = True
            starvation_rate = min(0.28, deficit / max(1, consumption) * 0.35)
            deaths = max(5, int(round(st.peasants * starvation_rate)))
            st.peasants = max(10, st.peasants - deaths)
            st.stability = max(5, st.stability - self.rng.randint(14, 24))
            if st.is_player:
                logs.append(
                    TurnLogEntry(
                        turn=turn_num,
                        category="economy",
                        message=f"FAMINE! Grain ran out—{deaths:,} citizens perished and stability fell to {st.stability}%.",
                        important=True,
                    )
                )

        # 2. Taxes & Wages
        tax_income = self.expected_tax_income(st)
        wages = self.expected_wages(st)
        st.treasury += tax_income - wages

        if st.treasury < 0:
            if st.god_invincible:
                st.treasury = 0
            else:
                st.stability = max(5, st.stability - self.rng.randint(10, 18))
                # Unpaid wages cause desertion & scientist resignations
                if st.guard_soldiers > 0:
                    deserted = max(1, st.guard_soldiers // 6)
                    st.guard_soldiers -= deserted
                for g in st.generals:
                    g.morale = max(5, g.morale - 12)
                    if g.soldiers > 0:
                        g.soldiers -= max(1, g.soldiers // 8)
                if st.scientists > 0 and self.rng.random() < 0.65:
                    st.scientists = max(0, st.scientists - 1)
                    st.normalize_science_allocation()
                st.treasury = 0
                if st.is_player:
                    logs.append(
                        TurnLogEntry(
                            turn=turn_num,
                            category="economy",
                            message="TREASURY EMPTY! Unpaid wages triggered troop desertions and morale loss!",
                            important=True,
                        )
                    )

        # 3. Stability & Riots check
        # High taxes erode stability; moderate/low taxes let it recover
        if not famine and st.treasury > 0:
            if st.tax_rate <= 16:
                st.stability = min(100, st.stability + 4)
            elif st.tax_rate <= 24:
                st.stability = min(100, st.stability + 1)
            elif st.tax_rate >= 30:
                st.stability = max(5, st.stability - (st.tax_rate - 26) // 2)

        if st.stability < 35 and self.rng.random() < (40 - st.stability) / 45.0:
            riot_pop_loss = max(5, int(round(st.peasants * 0.04)))
            riot_grain_loss = int(round(st.grain * 0.12))
            st.peasants = max(10, st.peasants - riot_pop_loss)
            st.grain = max(0, st.grain - riot_grain_loss)
            st.stability = min(100, st.stability + 10)  # riot burns off tension slightly
            if st.is_player:
                logs.append(
                    TurnLogEntry(
                        turn=turn_num,
                        category="event",
                        message=(
                            f"RIOTS! Unrest damaged granaries (-{riot_grain_loss:,} t grain) "
                            f"and cost {riot_pop_loss:,} lives."
                        ),
                        important=True,
                    )
                )

        # 4. Population Growth
        if not famine:
            birth_lvl = st.science_levels[ScienceBranch.NATURAL_GROWTH]
            base_rate = 0.024 + 0.008 * (birth_lvl - 1)
            tax_penalty = max(0.35, 1.15 - st.tax_rate / 42.0)
            max_pop = self.max_population(st)
            room = max(0, max_pop - st.total_population)
            growth = min(room, max(1, int(round(st.peasants * base_rate * tax_penalty))))
            st.peasants += growth

        # 5. Science Progress (6 Branches)
        st.normalize_science_allocation()
        sci_lvl = st.science_levels[ScienceBranch.SCIENCE]
        sci_mult = 1.0 + 0.24 * (sci_lvl - 1)
        stability_eff = 0.5 + 0.5 * (st.stability / 100.0)
        for branch in ScienceBranch:
            assigned = st.science_allocation.get(branch, 0)
            if assigned <= 0:
                continue
            pts = assigned * sci_mult * stability_eff
            st.science_progress[branch] += pts
            req = self.research_threshold(st.science_levels[branch])
            while st.science_progress[branch] >= req:
                st.science_progress[branch] -= req
                st.science_levels[branch] += 1
                req = self.research_threshold(st.science_levels[branch])
                if st.is_player:
                    bname = SCIENCE_BRANCH_META[branch]["name"]
                    logs.append(
                        TurnLogEntry(
                            turn=turn_num,
                            category="science",
                            message=f"Breakthrough! {bname} reached Level {st.science_levels[branch]}.",
                            important=True,
                        )
                    )

        # 6. Generals: Rest/Study orders, Aging, Retirement/Death
        surviving_generals: List[General] = []
        for g in st.generals:
            g.age += 1
            if g.order == GeneralOrderType.REST:
                g.morale = min(100, g.morale + (12 if g.age < 55 else 7))
            elif g.order == GeneralOrderType.STUDY:
                g.morale = min(100, g.morale + 4)
                if self.rng.random() < (g.intelligence / 95.0):
                    g.skill = min(100, g.skill + self.rng.randint(1, 2))
                    g.experience += 2
            g.order = GeneralOrderType.REST
            g.target_state_id = None

            # Old age check
            died = False
            if g.age >= 64 and not st.god_invincible:
                death_prob = min(0.45, (g.age - 62) * 0.045)
                if self.rng.random() < death_prob:
                    died = True
            if died:
                st.guard_soldiers += g.soldiers
                if st.is_player:
                    logs.append(
                        TurnLogEntry(
                            turn=turn_num,
                            category="event",
                            message=(
                                f"General {g.name} passed away of old age at {g.age}. "
                                f"His {g.soldiers:,} soldiers returned to the Home Guard."
                            ),
                            important=True,
                        )
                    )
            else:
                surviving_generals.append(g)
        st.generals = surviving_generals

        return logs

    def _update_grain_price(self) -> None:
        alive = self.living_states()
        if not alive:
            return
        avg_grain_ratio = sum(
            s.grain / max(1, self.expected_grain_consumption(s)) for s in alive
        ) / len(alive)
        target_price = max(1.1, min(4.8, 3.2 - avg_grain_ratio * 0.55))
        self.grain_price = round(
            max(1.0, min(5.0, self.grain_price * 0.55 + target_price * 0.45 + self.rng.uniform(-0.18, 0.18))),
            2,
        )

    def _record_history(self) -> None:
        for st in self.states:
            st.history.append(
                StateHistoryPoint(
                    turn=self.turn,
                    territory=st.territory,
                    population=st.total_population if not st.eliminated else 0,
                    soldiers=st.total_soldiers if not st.eliminated else 0,
                    treasury=st.treasury if not st.eliminated else 0,
                    science_total=st.total_science_level if not st.eliminated else 0,
                )
            )

    # --- Fair AI Logic ---

    def _run_ai_planning(self, st: State) -> None:
        """Smart, non-cheating AI tailored to each personality."""
        # 1. Grain management: ensure enough food for upcoming turn; sell excess
        cons = self.expected_grain_consumption(st)
        harv = self.expected_grain_harvest(st)
        projected = st.grain + harv - cons
        if projected < 120:
            needed = 180 - projected
            affordable = int(st.treasury * 0.65 / max(0.5, self.grain_price))
            buy_amt = min(needed, affordable)
            if buy_amt >= 20:
                self.buy_grain(st, buy_amt)
        elif st.grain > cons * 2.4 and self.grain_price >= 2.2:
            sell_amt = int((st.grain - cons * 1.8) * 0.65)
            if sell_amt >= 40:
                self.sell_grain(st, sell_amt)

        # 2. Tax balancing
        if st.stability < 55:
            st.tax_rate = 10
        elif st.treasury < self.expected_wages(st) * 2:
            st.tax_rate = 22
        else:
            st.tax_rate = 16 if st.personality != AIPersonality.ECONOMIST else 18

        # 3. Science Allocation based on personality & turn stage
        self._assign_ai_science(st)

        # 4. Recruit Scientists & Soldiers within budget (avoiding wage bankruptcy)
        net_cashflow = self.expected_tax_income(st) - self.expected_wages(st)
        desired_scientists = {
            AIPersonality.SCIENTIST: max(4, st.peasants // 70),
            AIPersonality.ECONOMIST: max(3, st.peasants // 95),
            AIPersonality.BALANCED: max(3, st.peasants // 100),
            AIPersonality.RAIDER: max(2, st.peasants // 140),
        }[st.personality]

        if (
            st.scientists < desired_scientists
            and st.treasury > SCIENTIST_HIRE_COST + 120
            and net_cashflow > SCIENTIST_WAGE * 2
            and st.peasants > 60
        ):
            self.hire_scientists(st, 1)

        # Keep sustainable army size
        soldier_target_ratio = {
            AIPersonality.RAIDER: 0.24,
            AIPersonality.BALANCED: 0.16,
            AIPersonality.ECONOMIST: 0.14,
            AIPersonality.SCIENTIST: 0.13,
        }[st.personality]
        target_soldiers = int(st.total_population * soldier_target_ratio)
        if st.total_soldiers < target_soldiers and st.treasury > 180 and st.peasants > 80:
            max_affordable = max(0, (st.treasury - 100) // SOLDIER_HIRE_COST)
            max_wage_sustainable = max(0, (net_cashflow + st.treasury // 4) // SOLDIER_WAGE)
            recruit = min(target_soldiers - st.total_soldiers, max_affordable, max_wage_sustainable, 25)
            if recruit >= 5:
                self.hire_soldiers(st, recruit)

        # 5. Hire Generals if needed
        desired_gens = 2 if st.territory >= 500 else 1
        if st.personality == AIPersonality.RAIDER:
            desired_gens = 2
        if len(st.generals) < desired_gens and self.candidates and st.treasury > 260:
            best = max(
                self.candidates,
                key=lambda c: c.speed + c.skill * 1.5 - c.age * 0.5,
            )
            if st.treasury - self.general_hire_cost(best) >= 90:
                self.recruit_candidate(st, best.id)

        # 6. Assign troops and issue War / Study / Rest orders
        neighbors = self.neighboring_states(st.id)
        if not neighbors or not st.generals:
            return

        # Keep at least 35% of soldiers as Home Guard (Raider keeps 25%)
        guard_floor_ratio = 0.25 if st.personality == AIPersonality.RAIDER else 0.38
        guard_floor = max(12, int(st.total_soldiers * guard_floor_ratio))

        for g in st.generals:
            if st.guard_soldiers > guard_floor + 5 and g.soldiers < 45:
                move = min(st.guard_soldiers - guard_floor, 45 - g.soldiers)
                if move > 0:
                    self.transfer_troops_to_general(st, g.id, move)

            # Decide attack vs rest/study
            if g.morale < 75 or g.soldiers < 18:
                g.order = (
                    GeneralOrderType.STUDY
                    if g.skill < 55 and g.morale >= 60
                    else GeneralOrderType.REST
                )
                g.target_state_id = None
                continue

            # Evaluate neighbors (factoring threat/relations & weakness)
            scored_targets: List[Tuple[float, State]] = []
            for nb in neighbors:
                rel = st.relations.get(nb.id, 0)
                est_def = max(10, nb.guard_soldiers + sum(dg.soldiers for dg in nb.generals) // 2)
                advantage = (g.soldiers * self.military_multiplier(st)) / (
                    est_def * self.military_multiplier(nb)
                )
                # Coalition urge against runaway superpowers
                size_threat = nb.territory / max(1, st.territory)
                aggression_score = advantage * (1.25 - rel / 200.0) * (0.85 + 0.35 * size_threat)
                scored_targets.append((aggression_score, nb))

            scored_targets.sort(key=lambda t: t[0], reverse=True)
            best_score, best_target = scored_targets[0]
            threshold = 1.05 if st.personality == AIPersonality.RAIDER else 1.28
            if self.config.difficulty == "easy":
                threshold += 0.25
            elif self.config.difficulty == "hard":
                threshold -= 0.12

            if best_score >= threshold and (self.turn >= 2 or st.personality == AIPersonality.RAIDER):
                g.order = GeneralOrderType.ATTACK
                g.target_state_id = best_target.id
            elif g.skill < 65 and g.morale >= 85:
                g.order = GeneralOrderType.STUDY
            else:
                g.order = GeneralOrderType.REST

    def _assign_ai_science(self, st: State) -> None:
        if st.scientists <= 0:
            st.normalize_science_allocation()
            return
        weights: Dict[ScienceBranch, float]
        if st.personality == AIPersonality.SCIENTIST:
            weights = {
                ScienceBranch.SCIENCE: 3.0,
                ScienceBranch.FINANCE: 2.0,
                ScienceBranch.AGRICULTURE: 1.8,
                ScienceBranch.POPULATION_DENSITY: 1.2,
                ScienceBranch.NATURAL_GROWTH: 1.2,
                ScienceBranch.MILITARY: 1.6,
            }
        elif st.personality == AIPersonality.RAIDER:
            weights = {
                ScienceBranch.MILITARY: 3.2,
                ScienceBranch.AGRICULTURE: 1.6,
                ScienceBranch.FINANCE: 1.5,
                ScienceBranch.NATURAL_GROWTH: 1.2,
                ScienceBranch.POPULATION_DENSITY: 1.0,
                ScienceBranch.SCIENCE: 1.2,
            }
        elif st.personality == AIPersonality.ECONOMIST:
            weights = {
                ScienceBranch.FINANCE: 3.0,
                ScienceBranch.AGRICULTURE: 2.6,
                ScienceBranch.POPULATION_DENSITY: 1.6,
                ScienceBranch.NATURAL_GROWTH: 1.6,
                ScienceBranch.SCIENCE: 1.8,
                ScienceBranch.MILITARY: 1.2,
            }
        else:
            weights = {
                ScienceBranch.FINANCE: 2.0,
                ScienceBranch.AGRICULTURE: 2.0,
                ScienceBranch.MILITARY: 2.0,
                ScienceBranch.SCIENCE: 1.8,
                ScienceBranch.NATURAL_GROWTH: 1.3,
                ScienceBranch.POPULATION_DENSITY: 1.3,
            }

        total_w = sum(weights.values())
        allocated = 0
        branches = list(ScienceBranch)
        for b in branches:
            cnt = int(st.scientists * weights[b] / total_w)
            st.science_allocation[b] = cnt
            allocated += cnt
        # Distribute remainder by highest weight
        ranked = sorted(branches, key=lambda b: weights[b], reverse=True)
        idx = 0
        while allocated < st.scientists:
            st.science_allocation[ranked[idx % len(ranked)]] += 1
            allocated += 1
            idx += 1

    # --- Hidden God Mode Actions ---

    def set_god_mode_enabled(self, enabled: bool) -> None:
        self.god_mode_enabled = enabled
        if not enabled:
            self.player.god_invincible = False

    def god_set_invincible(self, invincible: bool) -> None:
        self.player.god_invincible = invincible
        if invincible:
            self.god_mode_enabled = True

    def god_add_resources(
        self,
        treasury: int = 0,
        grain: int = 0,
        peasants: int = 0,
        soldiers: int = 0,
        scientists: int = 0,
    ) -> None:
        p = self.player
        if p.eliminated:
            return
        p.treasury += treasury
        p.grain += grain
        p.peasants += peasants
        p.guard_soldiers += soldiers
        p.scientists += scientists
        if scientists != 0:
            p.normalize_science_allocation()

    def god_boost_science(self, add_levels: int = 3) -> None:
        p = self.player
        if p.eliminated:
            return
        for b in ScienceBranch:
            p.science_levels[b] = max(1, min(30, p.science_levels[b] + add_levels))

    def god_spawn_legend_general(self) -> Optional[General]:
        p = self.player
        if p.eliminated:
            return None
        fname = self.rng.choice(GENERAL_FIRST_NAMES)
        lname = self.rng.choice(GENERAL_LAST_NAMES)
        legend = General(
            id=self.next_general_id,
            name=f"Archon {fname} {lname}",
            age=20,
            speed=99,
            intelligence=99,
            skill=99,
            morale=100,
            experience=100,
            soldiers=0,
        )
        self.next_general_id += 1
        p.generals.append(legend)
        return legend

    def god_restore_morale(self) -> None:
        p = self.player
        if p.eliminated:
            return
        p.stability = 100
        for g in p.generals:
            g.morale = 100

    def god_weaken_state(self, target_state_id: int) -> bool:
        target = self.state_by_id(target_state_id)
        if target is None or target.id == self.player.id or target.eliminated:
            return False
        orig_total = target.total_soldiers
        target.guard_soldiers = target.guard_soldiers // 4
        for g in target.generals:
            g.soldiers = g.soldiers // 4
            g.morale = 25
        floor = min(10, orig_total)
        if target.total_soldiers < floor:
            target.guard_soldiers += floor - target.total_soldiers
        target.grain = max(0, target.grain // 4)
        target.treasury = max(0, int(target.treasury * 0.25))
        target.stability = 25
        return True

    def god_annex_state(self, target_state_id: int) -> bool:
        p = self.player
        target = self.state_by_id(target_state_id)
        if target is None or target.id == p.id or p.eliminated or target.eliminated:
            return False

        for i, owner in enumerate(self.world_map.owners):
            if owner == target.id:
                self.world_map.owners[i] = p.id

        p.territory = self.world_map.count_territory_km2(p.id)
        p.grain += target.grain
        p.treasury += max(0, target.treasury)
        p.peasants += target.peasants

        target.territory = 0
        target.grain = 0
        target.treasury = 0
        target.peasants = 0
        target.guard_soldiers = 0
        target.scientists = 0
        target.normalize_science_allocation()
        target.generals.clear()
        target.eliminated = True

        self.turn_logs.append(
            TurnLogEntry(
                turn=self.turn,
                category="war",
                message=f"{target.name} surrendered completely to {p.name}.",
                important=True,
            )
        )

        if len(self.living_states()) == 1:
            self.game_over = True
            self.winner_id = p.id
        return True

    def god_annex_all_rivals(self) -> None:
        for st in list(self.states):
            if st.id != self.player.id and not st.eliminated:
                self.god_annex_state(st.id)

    # --- Serialization ---

    def to_dict(self) -> dict:
        return {
            "version": 1,
            "seed": self.seed,
            "turn": self.turn,
            "grain_price": self.grain_price,
            "next_general_id": self.next_general_id,
            "winner_id": self.winner_id,
            "game_over": self.game_over,
            "config": {
                "num_states": self.config.num_states,
                "player_state_name": self.config.player_state_name,
                "player_ruler_name": self.config.player_ruler_name,
                "starting_territory": self.config.starting_territory,
                "difficulty": self.config.difficulty,
                "seed": self.seed,
            },
            "world_map": self.world_map.to_dict(),
            "states": [s.to_dict() for s in self.states],
            "candidates": [c.to_dict() for c in self.candidates],
            "turn_logs": [e.to_dict() for e in self.turn_logs[-120:]],
        }

    @classmethod
    def from_dict(cls, data: dict) -> "GameEngine":
        cfg = GameConfig(**data["config"])
        obj = cls.__new__(cls)
        obj.config = cfg
        obj.seed = data["seed"]
        obj.rng = random.Random(obj.seed + data["turn"] * 9973)
        obj.turn = data["turn"]
        obj.grain_price = data["grain_price"]
        obj.next_general_id = data["next_general_id"]
        obj.winner_id = data.get("winner_id")
        obj.game_over = data.get("game_over", False)
        obj.god_mode_enabled = False
        obj.world_map = WorldMap.from_dict(data["world_map"])
        obj.states = [State.from_dict(s) for s in data["states"]]
        obj.candidates = [General.from_dict(c) for c in data["candidates"]]
        obj.turn_logs = [TurnLogEntry.from_dict(e) for e in data.get("turn_logs", [])]
        return obj
