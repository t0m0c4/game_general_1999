"""Native GTK 4 + libadwaita panels for General (1999)."""

from __future__ import annotations

from typing import Callable, Dict, List, Optional

import gi

gi.require_version("Gtk", "4.0")
gi.require_version("Adw", "1")
from gi.repository import Adw, GLib, Gtk

from ..engine import (
    GENERAL_UPKEEP,
    GameEngine,
    SCIENTIST_HIRE_COST,
    SCIENTIST_WAGE,
    SOLDIER_HIRE_COST,
    SOLDIER_WAGE,
)
from ..models import (
    GeneralOrderType,
    SCIENCE_BRANCH_META,
    ScienceBranch,
    State,
)
from .charts_widget import METRIC_LABELS, StandingsChartWidget
from .map_widget import WorldMapWidget


def _clear_box(box: Gtk.Box) -> None:
    child = box.get_first_child()
    while child is not None:
        nxt = child.get_next_sibling()
        box.remove(child)
        child = nxt


def _clear_listbox(lb: Gtk.ListBox) -> None:
    row = lb.get_first_child()
    while row is not None:
        nxt = row.get_next_sibling()
        lb.remove(row)
        row = nxt


class MapWarPanel(Gtk.Box):
    """Map & War Room view: Cairo map + selected state intel + turn chronicle."""

    def __init__(
        self,
        engine: GameEngine,
        on_toast: Callable[[str], None],
        on_refresh: Callable[[], None],
    ) -> None:
        super().__init__(orientation=Gtk.Orientation.HORIZONTAL, spacing=12)
        self.engine = engine
        self.on_toast = on_toast
        self.on_refresh = on_refresh
        self.selected_state_id: Optional[int] = None

        self.set_margin_top(12)
        self.set_margin_bottom(12)
        self.set_margin_start(12)
        self.set_margin_end(12)

        # Left: Map Frame
        map_frame = Gtk.Frame()
        map_frame.set_hexpand(True)
        map_frame.set_vexpand(True)
        self.map_widget = WorldMapWidget(engine, self._on_map_select)
        map_frame.set_child(self.map_widget)
        self.append(map_frame)

        # Right Sidebar
        sidebar = Gtk.Box(orientation=Gtk.Orientation.VERTICAL, spacing=12)
        sidebar.set_size_request(340, -1)
        sidebar.set_hexpand(False)
        self.append(sidebar)

        # Selected Territory Card
        self.intel_group = Adw.PreferencesGroup()
        self.intel_group.set_title("Territory Intel")
        self.intel_group.set_description("Click any country on the map to inspect or attack")
        sidebar.append(self.intel_group)

        self.intel_box = Gtk.Box(orientation=Gtk.Orientation.VERTICAL, spacing=6)
        self.intel_group.add(self.intel_box)

        # Turn Chronicle Log
        log_header = Gtk.Label(label="World Chronicle")
        log_header.add_css_class("heading")
        log_header.set_halign(Gtk.Align.START)
        sidebar.append(log_header)

        scroll = Gtk.ScrolledWindow()
        scroll.set_vexpand(True)
        scroll.set_policy(Gtk.PolicyType.NEVER, Gtk.PolicyType.AUTOMATIC)
        self.log_list = Gtk.ListBox()
        self.log_list.set_selection_mode(Gtk.SelectionMode.NONE)
        self.log_list.add_css_class("boxed-list")
        scroll.set_child(self.log_list)
        sidebar.append(scroll)

        self.refresh(engine)

    def _on_map_select(self, state_id: Optional[int]) -> None:
        self.selected_state_id = state_id
        self._rebuild_intel()

    def refresh(self, engine: GameEngine) -> None:
        self.engine = engine
        self.map_widget.set_engine(engine)
        if self.selected_state_id is not None:
            st = engine.state_by_id(self.selected_state_id)
            if st is None or st.eliminated:
                self.selected_state_id = None
            else:
                self.map_widget.set_selected_state(self.selected_state_id)
        self._rebuild_intel()
        self._rebuild_logs()

    def _rebuild_intel(self) -> None:
        _clear_box(self.intel_box)
        st = (
            self.engine.state_by_id(self.selected_state_id)
            if self.selected_state_id is not None
            else self.engine.player
        )
        if st is None:
            st = self.engine.player

        card = Gtk.ListBox()
        card.set_selection_mode(Gtk.SelectionMode.NONE)
        card.add_css_class("boxed-list")

        role_tag = "Your State" if st.is_player else f"AI ({st.personality.value.title()})"
        r1 = Adw.ActionRow(
            title=GLib.markup_escape_text(f"{st.name} — {st.ruler}"),
            subtitle=GLib.markup_escape_text(role_tag),
        )
        dot = Gtk.DrawingArea()
        dot.set_content_width(14)
        dot.set_content_height(14)
        dot.set_valign(Gtk.Align.CENTER)
        color_hex = st.color
        dot.set_draw_func(
            lambda _a, cr, w, h, c=color_hex: (
                cr.set_source_rgb(
                    int(c[1:3], 16) / 255.0,
                    int(c[3:5], 16) / 255.0,
                    int(c[5:7], 16) / 255.0,
                ),
                cr.arc(w / 2, h / 2, 6, 0, 6.283),
                cr.fill(),
            )
        )
        r1.add_prefix(dot)
        card.append(r1)

        r2 = Adw.ActionRow(
            title="Territory &amp; Population",
            subtitle=f"{st.territory:,} km²  •  {st.total_population:,} citizens",
        )
        card.append(r2)

        neighbors = self.engine.neighboring_states(self.engine.player.id)
        is_neighbor = (not st.is_player) and any(n.id == st.id for n in neighbors)
        est_army = f"~{st.total_soldiers:,} soldiers" if is_neighbor or st.is_player else "Hidden (far)"
        r3 = Adw.ActionRow(
            title="Estimated Military &amp; Science",
            subtitle=f"{est_army}  •  Tech Total Lv.{st.total_science_level}",
        )
        card.append(r3)

        if not st.is_player:
            rel = st.relations.get(self.engine.player.id, 0)
            mood = "Hostile" if rel < -25 else ("Wary" if rel < 10 else "Neutral")
            r4 = Adw.ActionRow(
                title="Diplomatic Stance",
                subtitle=f"{mood} ({rel:+d})  •  {'Border Neighbor' if is_neighbor else 'Not Adjacent'}",
            )
            card.append(r4)

        self.intel_box.append(card)

        # Quick Attack Assignment if selected state is an adjacent neighbor
        if is_neighbor and not self.engine.game_over:
            player = self.engine.player
            ready_gens = [g for g in player.generals if g.soldiers > 0]
            if ready_gens:
                order_box = Gtk.Box(orientation=Gtk.Orientation.HORIZONTAL, spacing=8)
                order_box.set_margin_top(4)

                names = [f"{g.name} ({g.soldiers:,}, M:{g.morale}%)" for g in ready_gens]
                dd = Gtk.DropDown.new_from_strings(names)
                dd.set_hexpand(True)
                order_box.append(dd)

                btn = Gtk.Button(label="Order Attack")
                btn.add_css_class("destructive-action")
                btn.connect("clicked", self._on_quick_attack, dd, ready_gens, st)
                order_box.append(btn)
                self.intel_box.append(order_box)
            else:
                hint = Gtk.Label(
                    label="Commission a General & assign troops in 'Generals & Army' to invade."
                )
                hint.set_wrap(True)
                hint.add_css_class("dim-label")
                hint.set_halign(Gtk.Align.START)
                self.intel_box.append(hint)

    def _on_quick_attack(
        self,
        _btn: Gtk.Button,
        dd: Gtk.DropDown,
        ready_gens: list,
        target: State,
    ) -> None:
        idx = dd.get_selected()
        if idx < len(ready_gens):
            gen = ready_gens[idx]
            gen.order = GeneralOrderType.ATTACK
            gen.target_state_id = target.id
            self.on_toast(
                f"General {gen.name} ({gen.soldiers:,} troops) ordered to attack {target.name}!"
            )
            self.map_widget.queue_draw()
            self.on_refresh()

    def _rebuild_logs(self) -> None:
        _clear_listbox(self.log_list)
        entries = list(reversed(self.engine.turn_logs[-35:]))
        for entry in entries:
            row = Adw.ActionRow(
                title=f"Year {entry.turn} [{entry.category.upper()}]",
                subtitle=GLib.markup_escape_text(entry.message),
            )
            if entry.important:
                row.add_css_class("accent")
            self.log_list.append(row)


class EconomyPanel(Adw.PreferencesPage):
    """Economy, Taxes, Population Recruitment & Grain Market."""

    def __init__(
        self,
        engine: GameEngine,
        on_toast: Callable[[str], None],
        on_refresh: Callable[[], None],
    ) -> None:
        super().__init__()
        self.engine = engine
        self.on_toast = on_toast
        self.on_refresh = on_refresh
        self._updating = False

        # Group 1: Treasury & Fiscal Policy
        self.fiscal_group = Adw.PreferencesGroup(
            title="Treasury &amp; Fiscal Forecast",
            description="Balance taxes, wages, and stability to prevent desertions or riots.",
        )
        self.add(self.fiscal_group)

        self.treasury_row = Adw.ActionRow(title="Treasury Balance")
        self.fiscal_group.add(self.treasury_row)

        self.cashflow_row = Adw.ActionRow(title="Projected Net Income Next Year")
        self.fiscal_group.add(self.cashflow_row)

        self.stability_row = Adw.ActionRow(title="Public Stability")
        self.fiscal_group.add(self.stability_row)

        self.tax_row = Adw.ActionRow(
            title="Tax Rate (%)",
            subtitle="Higher taxes raise revenue, but >25% hurts population growth and stability.",
        )
        self.tax_scale = Gtk.Scale.new_with_range(Gtk.Orientation.HORIZONTAL, 0, 40, 1)
        self.tax_scale.set_size_request(210, -1)
        self.tax_scale.set_draw_value(True)
        self.tax_scale.set_value_pos(Gtk.PositionType.RIGHT)
        self.tax_scale.connect("value-changed", self._on_tax_changed)
        self.tax_row.add_suffix(self.tax_scale)
        self.fiscal_group.add(self.tax_row)

        # Group 2: Population & Recruitment
        self.pop_group = Adw.PreferencesGroup(
            title="Population &amp; Recruitment",
            description=(
                f"Peasants farm grain and pay taxes. Soldiers cost ${SOLDIER_HIRE_COST} "
                f"(${SOLDIER_WAGE}/yr wage); Scientists cost ${SCIENTIST_HIRE_COST} (${SCIENTIST_WAGE}/yr wage)."
            ),
        )
        self.add(self.pop_group)

        self.peasants_row = Adw.ActionRow(title="Peasants")
        self.pop_group.add(self.peasants_row)

        self.soldiers_row = Adw.ActionRow(title="Home Guard Soldiers")
        sol_box = Gtk.Box(spacing=6)
        sol_box.set_valign(Gtk.Align.CENTER)
        for delta, lbl in ((-10, "-10"), (1, "+1"), (10, "+10"), (50, "+50")):
            b = Gtk.Button(label=lbl)
            if delta > 0:
                b.add_css_class("suggested-action")
            b.connect("clicked", self._on_soldier_delta, delta)
            sol_box.append(b)
        self.soldiers_row.add_suffix(sol_box)
        self.pop_group.add(self.soldiers_row)

        self.scientists_row = Adw.ActionRow(title="Scientists")
        sci_box = Gtk.Box(spacing=6)
        sci_box.set_valign(Gtk.Align.CENTER)
        for delta, lbl in ((-1, "-1"), (1, "+1"), (5, "+5"), (10, "+10")):
            b = Gtk.Button(label=lbl)
            if delta > 0:
                b.add_css_class("suggested-action")
            b.connect("clicked", self._on_scientist_delta, delta)
            sci_box.append(b)
        self.scientists_row.add_suffix(sci_box)
        self.pop_group.add(self.scientists_row)

        # Group 3: Agriculture & Grain Market
        self.grain_group = Adw.PreferencesGroup(
            title="Agriculture &amp; Grain Market",
            description="Ensure granaries cover annual consumption to avoid devastating famine.",
        )
        self.add(self.grain_group)

        self.grain_stock_row = Adw.ActionRow(title="Granary Reserves")
        self.grain_group.add(self.grain_stock_row)

        self.grain_forecast_row = Adw.ActionRow(title="Harvest vs. Consumption Forecast")
        self.grain_group.add(self.grain_forecast_row)

        self.market_row = Adw.ActionRow(title="Trade Grain on World Market")
        mkt_box = Gtk.Box(spacing=6)
        mkt_box.set_valign(Gtk.Align.CENTER)
        for tons, lbl in ((-200, "Sell 200t"), (-50, "Sell 50t"), (50, "Buy 50t"), (200, "Buy 200t")):
            b = Gtk.Button(label=lbl)
            b.connect("clicked", self._on_trade_grain, tons)
            mkt_box.append(b)
        self.market_row.add_suffix(mkt_box)
        self.grain_group.add(self.market_row)

        self.refresh(engine)

    def refresh(self, engine: GameEngine) -> None:
        self.engine = engine
        p = engine.player
        self._updating = True
        try:
            tax_inc = engine.expected_tax_income(p)
            wages = engine.expected_wages(p)
            net = tax_inc - wages

            self.treasury_row.set_subtitle(f"${p.treasury:,} in state vaults")
            self.cashflow_row.set_subtitle(
                f"Taxes: +${tax_inc:,}  |  Wages &amp; Upkeep: -${wages:,}  |  Net: {net:+,}$/yr"
            )
            self.stability_row.set_subtitle(
                f"{p.stability}%  ({'Stable' if p.stability >= 60 else 'Unrest Risk!'})"
            )
            self.tax_scale.set_value(p.tax_rate)

            max_pop = engine.max_population(p)
            self.peasants_row.set_subtitle(
                f"{p.peasants:,} peasants  (Total pop {p.total_population:,} / {max_pop:,} capacity)"
            )
            self.soldiers_row.set_subtitle(
                f"{p.guard_soldiers:,} in Guard  (+ {p.total_soldiers - p.guard_soldiers:,} with Generals)"
            )
            self.scientists_row.set_subtitle(
                f"{p.scientists:,} active researchers (${p.scientists * SCIENTIST_WAGE:,}/yr)"
            )

            harv = engine.expected_grain_harvest(p)
            cons = engine.expected_grain_consumption(p)
            diff = harv - cons
            self.grain_stock_row.set_subtitle(
                f"{p.grain:,} tons stored  •  Market price: ${engine.grain_price:.2f}/t"
            )
            self.grain_forecast_row.set_subtitle(
                f"Est. Harvest: +{harv:,} t  |  Consumption: -{cons:,} t  |  Balance: {diff:+,} t/yr"
            )
        finally:
            self._updating = False

    def _on_tax_changed(self, scale: Gtk.Scale) -> None:
        if self._updating or self.engine.game_over:
            return
        self.engine.player.tax_rate = int(round(scale.get_value()))
        self.refresh(self.engine)

    def _on_soldier_delta(self, _btn: Gtk.Button, delta: int) -> None:
        if self.engine.game_over:
            return
        if delta > 0:
            ok, msg = self.engine.hire_soldiers(self.engine.player, delta)
        else:
            ok, msg = self.engine.dismiss_soldiers(self.engine.player, -delta)
        self.on_toast(msg)
        if ok:
            self.on_refresh()

    def _on_scientist_delta(self, _btn: Gtk.Button, delta: int) -> None:
        if self.engine.game_over:
            return
        if delta > 0:
            ok, msg = self.engine.hire_scientists(self.engine.player, delta)
        else:
            ok, msg = self.engine.dismiss_scientists(self.engine.player, -delta)
        self.on_toast(msg)
        if ok:
            self.on_refresh()

    def _on_trade_grain(self, _btn: Gtk.Button, tons: int) -> None:
        if self.engine.game_over:
            return
        if tons > 0:
            ok, msg = self.engine.buy_grain(self.engine.player, tons)
        else:
            ok, msg = self.engine.sell_grain(self.engine.player, -tons)
        self.on_toast(msg)
        if ok:
            self.on_refresh()


class SciencePanel(Adw.PreferencesPage):
    """Research allocation across the 6 classic General science branches."""

    def __init__(
        self,
        engine: GameEngine,
        on_toast: Callable[[str], None],
        on_refresh: Callable[[], None],
    ) -> None:
        super().__init__()
        self.engine = engine
        self.on_toast = on_toast
        self.on_refresh = on_refresh

        self.header_group = Adw.PreferencesGroup(
            title="National Academy of Sciences",
            description="Assign your scientists across the 6 state research departments.",
        )
        self.add(self.header_group)

        self.summary_row = Adw.ActionRow(title="Scientists Assigned")
        auto_btn = Gtk.Button(label="Distribute Evenly")
        auto_btn.set_valign(Gtk.Align.CENTER)
        auto_btn.connect("clicked", self._on_even_split)
        self.summary_row.add_suffix(auto_btn)
        self.header_group.add(self.summary_row)

        self.branches_group = Adw.PreferencesGroup(title="6 Research Branches")
        self.add(self.branches_group)

        self.branch_widgets: Dict[ScienceBranch, dict] = {}
        for branch in ScienceBranch:
            meta = SCIENCE_BRANCH_META[branch]
            row = Adw.ActionRow(title=meta["name"], subtitle=meta["desc"])

            right_box = Gtk.Box(orientation=Gtk.Orientation.HORIZONTAL, spacing=10)
            right_box.set_valign(Gtk.Align.CENTER)

            prog_box = Gtk.Box(orientation=Gtk.Orientation.VERTICAL, spacing=4)
            prog_box.set_valign(Gtk.Align.CENTER)
            lvl_lbl = Gtk.Label(label="Lv. 1")
            lvl_lbl.add_css_class("heading")
            lvl_lbl.set_halign(Gtk.Align.END)
            pbar = Gtk.ProgressBar()
            pbar.set_size_request(140, -1)
            prog_box.append(lvl_lbl)
            prog_box.append(pbar)
            right_box.append(prog_box)

            minus_btn = Gtk.Button(label="−")
            minus_btn.connect("clicked", self._on_adjust, branch, -1)
            cnt_lbl = Gtk.Label(label="0")
            cnt_lbl.set_size_request(34, -1)
            cnt_lbl.add_css_class("numeric")
            plus_btn = Gtk.Button(label="+")
            plus_btn.connect("clicked", self._on_adjust, branch, 1)

            right_box.append(minus_btn)
            right_box.append(cnt_lbl)
            right_box.append(plus_btn)

            row.add_suffix(right_box)
            self.branches_group.add(row)
            self.branch_widgets[branch] = {
                "lvl": lvl_lbl,
                "pbar": pbar,
                "cnt": cnt_lbl,
            }

        self.refresh(engine)

    def refresh(self, engine: GameEngine) -> None:
        self.engine = engine
        p = engine.player
        p.normalize_science_allocation()
        assigned = sum(p.science_allocation.values())
        sci_mult = 1.0 + 0.24 * (p.science_levels[ScienceBranch.SCIENCE] - 1)
        self.summary_row.set_subtitle(
            f"{assigned} / {p.scientists} scientists assigned  •  Output: {sci_mult:.2f} pts/scientist/yr"
        )
        for branch in ScienceBranch:
            w = self.branch_widgets[branch]
            lvl = p.science_levels[branch]
            prog = p.science_progress[branch]
            req = engine.research_threshold(lvl)
            w["lvl"].set_text(f"Lv. {lvl}")
            w["pbar"].set_fraction(min(1.0, max(0.0, prog / max(1.0, req))))
            w["cnt"].set_text(str(p.science_allocation.get(branch, 0)))

    def _on_adjust(self, _btn: Gtk.Button, branch: ScienceBranch, delta: int) -> None:
        if self.engine.game_over:
            return
        p = self.engine.player
        cur = p.science_allocation.get(branch, 0)
        if delta > 0:
            # Pull 1 from the largest other branch if all scientists assigned
            others = [b for b in ScienceBranch if b != branch and p.science_allocation.get(b, 0) > 0]
            if sum(p.science_allocation.values()) < p.scientists:
                p.science_allocation[branch] = cur + 1
            elif others:
                donor = max(others, key=lambda b: p.science_allocation[b])
                p.science_allocation[donor] -= 1
                p.science_allocation[branch] = cur + 1
            else:
                self.on_toast("Hire more scientists in Economy & People first.")
                return
        elif delta < 0 and cur > 0:
            # Give 1 to Scientific Method (or next branch)
            other = ScienceBranch.SCIENCE if branch != ScienceBranch.SCIENCE else ScienceBranch.FINANCE
            p.science_allocation[branch] = cur - 1
            p.science_allocation[other] += 1
        self.refresh(self.engine)

    def _on_even_split(self, _btn: Gtk.Button) -> None:
        p = self.engine.player
        for b in ScienceBranch:
            p.science_allocation[b] = 0
        p.normalize_science_allocation()
        self.refresh(self.engine)


class GeneralsPanel(Adw.PreferencesPage):
    """Military Command: Home Guard, Active Generals, Troop Assignment & Recruitment."""

    def __init__(
        self,
        engine: GameEngine,
        on_toast: Callable[[str], None],
        on_refresh: Callable[[], None],
    ) -> None:
        super().__init__()
        self.engine = engine
        self.on_toast = on_toast
        self.on_refresh = on_refresh

        self.guard_group = Adw.PreferencesGroup(
            title="Home Guard &amp; Garrison",
            description="Home Guard soldiers defend your borders against enemy invasions.",
        )
        self.add(self.guard_group)
        self.guard_row = Adw.ActionRow(title="Available Garrison")
        self.guard_group.add(self.guard_row)

        self.active_group = Adw.PreferencesGroup(
            title="Active Generals",
            description=f"Each general costs ${GENERAL_UPKEEP}/yr upkeep. Speed controls land captured on win.",
        )
        self.add(self.active_group)
        self.active_box = Gtk.ListBox()
        self.active_box.set_selection_mode(Gtk.SelectionMode.NONE)
        self.active_box.add_css_class("boxed-list")
        self.active_group.add(self.active_box)

        self.market_group = Adw.PreferencesGroup(
            title="Military Academy (Recruit Candidates)",
            description="New candidates appear each year. Young, high-speed officers make great conquerors.",
        )
        self.add(self.market_group)
        self.market_box = Gtk.ListBox()
        self.market_box.set_selection_mode(Gtk.SelectionMode.NONE)
        self.market_box.add_css_class("boxed-list")
        self.market_group.add(self.market_box)

        self.refresh(engine)

    def refresh(self, engine: GameEngine) -> None:
        self.engine = engine
        p = engine.player
        mil_mult = engine.military_multiplier(p)
        self.guard_row.set_subtitle(
            f"{p.guard_soldiers:,} Home Guard  •  {p.total_soldiers:,} total soldiers  •  Combat Tech x{mil_mult:.2f}"
        )

        # Active generals
        _clear_listbox(self.active_box)
        neighbors = engine.neighboring_states(p.id)
        if not p.generals:
            self.active_box.append(
                Adw.ActionRow(
                    title="No Generals Commissioned",
                    subtitle="Recruit a general from the Military Academy below to launch invasions.",
                )
            )
        else:
            for gen in p.generals:
                row = Adw.ActionRow(
                    title=f"Gen. {gen.name}  (Age {gen.age}) — {gen.soldiers:,} troops",
                    subtitle=(
                        f"Speed {gen.speed}  •  Skill {gen.skill}  •  Int {gen.intelligence}  •  "
                        f"Morale {gen.morale}%  •  XP {gen.experience}"
                    ),
                )
                ctrl_box = Gtk.Box(spacing=6)
                ctrl_box.set_valign(Gtk.Align.CENTER)

                for delta, lbl in ((-10, "-10"), (10, "+10"), (25, "+25")):
                    b = Gtk.Button(label=lbl)
                    b.connect("clicked", self._on_transfer, gen.id, delta)
                    ctrl_box.append(b)

                # Order dropdown: Rest, Study, Attack <Neighbor>
                order_labels = ["Rest (+Morale)", "Study (+Skill)"]
                order_map: List[tuple] = [
                    (GeneralOrderType.REST, None),
                    (GeneralOrderType.STUDY, None),
                ]
                selected_idx = 0 if gen.order == GeneralOrderType.REST else 1
                for nb in neighbors:
                    order_labels.append(f"Attack {nb.name}")
                    order_map.append((GeneralOrderType.ATTACK, nb.id))
                    if (
                        gen.order == GeneralOrderType.ATTACK
                        and gen.target_state_id == nb.id
                    ):
                        selected_idx = len(order_map) - 1

                dd = Gtk.DropDown.new_from_strings(order_labels)
                dd.set_selected(selected_idx)
                dd.connect("notify::selected", self._on_order_changed, gen.id, order_map)
                ctrl_box.append(dd)

                row.add_suffix(ctrl_box)
                self.active_box.append(row)

        # Recruitment candidates
        _clear_listbox(self.market_box)
        if not engine.candidates:
            self.market_box.append(
                Adw.ActionRow(
                    title="No Candidates Remaining This Year",
                    subtitle="New officers will graduate next year.",
                )
            )
        else:
            for cand in engine.candidates:
                cost = engine.general_hire_cost(cand)
                row = Adw.ActionRow(
                    title=f"{cand.name} (Age {cand.age})",
                    subtitle=(
                        f"Speed {cand.speed}  •  Skill {cand.skill}  •  "
                        f"Intelligence {cand.intelligence}  •  Morale {cand.morale}%"
                    ),
                )
                btn = Gtk.Button(label=f"Hire ${cost:,}")
                btn.set_valign(Gtk.Align.CENTER)
                btn.add_css_class("suggested-action")
                btn.connect("clicked", self._on_hire_candidate, cand.id)
                row.add_suffix(btn)
                self.market_box.append(row)

    def _on_transfer(self, _btn: Gtk.Button, gen_id: int, delta: int) -> None:
        if self.engine.game_over:
            return
        ok, msg = self.engine.transfer_troops_to_general(
            self.engine.player, gen_id, delta
        )
        self.on_toast(msg)
        if ok:
            self.on_refresh()

    def _on_order_changed(
        self,
        dd: Gtk.DropDown,
        _pspec,
        gen_id: int,
        order_map: List[tuple],
    ) -> None:
        if self.engine.game_over:
            return
        idx = dd.get_selected()
        if idx >= len(order_map):
            return
        gen = next((g for g in self.engine.player.generals if g.id == gen_id), None)
        if gen is None:
            return
        otype, tid = order_map[idx]
        if otype == GeneralOrderType.ATTACK and gen.soldiers <= 0:
            self.on_toast(f"Assign troops to Gen. {gen.name} before ordering an attack!")
            dd.set_selected(0)
            return
        gen.order = otype
        gen.target_state_id = tid
        self.on_refresh()

    def _on_hire_candidate(self, _btn: Gtk.Button, cand_id: int) -> None:
        if self.engine.game_over:
            return
        ok, msg = self.engine.recruit_candidate(self.engine.player, cand_id)
        self.on_toast(msg)
        if ok:
            self.on_refresh()


class StandingsPanel(Gtk.Box):
    """Graphs & World Standings (classic General comparative chart & table)."""

    def __init__(self, engine: GameEngine) -> None:
        super().__init__(orientation=Gtk.Orientation.VERTICAL, spacing=12)
        self.engine = engine
        self.set_margin_top(12)
        self.set_margin_bottom(12)
        self.set_margin_start(12)
        self.set_margin_end(12)

        # Metric buttons
        bar = Gtk.Box(orientation=Gtk.Orientation.HORIZONTAL, spacing=8)
        lbl = Gtk.Label(label="Graph Metric:")
        lbl.add_css_class("heading")
        bar.append(lbl)

        self.metric_keys = list(METRIC_LABELS.keys())
        dd = Gtk.DropDown.new_from_strings([METRIC_LABELS[k] for k in self.metric_keys])
        dd.connect("notify::selected", self._on_metric_changed)
        bar.append(dd)
        self.append(bar)

        frame = Gtk.Frame()
        self.chart = StandingsChartWidget(engine)
        frame.set_child(self.chart)
        self.append(frame)

        # Table of World Standings
        lbl2 = Gtk.Label(label="World Standings")
        lbl2.add_css_class("heading")
        lbl2.set_halign(Gtk.Align.START)
        self.append(lbl2)

        scroll = Gtk.ScrolledWindow()
        scroll.set_vexpand(True)
        self.table_list = Gtk.ListBox()
        self.table_list.set_selection_mode(Gtk.SelectionMode.NONE)
        self.table_list.add_css_class("boxed-list")
        scroll.set_child(self.table_list)
        self.append(scroll)

        self.refresh(engine)

    def _on_metric_changed(self, dd: Gtk.DropDown, _pspec) -> None:
        idx = dd.get_selected()
        if idx < len(self.metric_keys):
            self.chart.set_metric(self.metric_keys[idx])

    def refresh(self, engine: GameEngine) -> None:
        self.engine = engine
        self.chart.set_engine(engine)
        _clear_listbox(self.table_list)

        ranked = sorted(
            engine.states,
            key=lambda s: (not s.eliminated, s.territory, s.total_population),
            reverse=True,
        )
        for rank, st in enumerate(ranked, start=1):
            if st.eliminated:
                sub = "Conquered / Eliminated"
            else:
                sub = (
                    f"Territory: {st.territory:,} km²  •  Pop: {st.total_population:,}  •  "
                    f"Army: {st.total_soldiers:,}  •  Tech Lv.{st.total_science_level}  •  "
                    f"Treasury: ${st.treasury:,}"
                )
            title = GLib.markup_escape_text(
                f"#{rank}  {'★ ' if st.is_player else ''}{st.name} ({st.ruler})"
            )
            row = Adw.ActionRow(title=title, subtitle=sub)
            if st.is_player:
                row.add_css_class("accent")
            self.table_list.append(row)
