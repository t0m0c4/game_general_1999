"""Hidden God Mode / Command Console dialog for GTK 4 + libadwaita."""

from __future__ import annotations

from typing import Callable, List, Optional

import gi

gi.require_version("Gtk", "4.0")
gi.require_version("Adw", "1")
from gi.repository import Adw, Gtk

from ..engine import GameEngine


class GodModeDialog(Adw.Dialog):
    """Hidden sandbox / god console opened via Ctrl+Shift+G."""

    def __init__(
        self,
        engine: GameEngine,
        on_state_changed: Callable[[Optional[str]], None],
    ) -> None:
        super().__init__(title="Command Console")
        self.set_content_width(480)
        self.engine = engine
        self.on_state_changed = on_state_changed
        self._target_ids: List[int] = []

        toolbar = Adw.ToolbarView()
        toolbar.add_top_bar(Adw.HeaderBar())
        self.set_child(toolbar)

        scroll = Gtk.ScrolledWindow()
        scroll.set_propagate_natural_height(True)
        scroll.set_policy(Gtk.PolicyType.NEVER, Gtk.PolicyType.AUTOMATIC)
        toolbar.set_content(scroll)

        root = Gtk.Box(orientation=Gtk.Orientation.VERTICAL, spacing=14)
        root.set_margin_top(12)
        root.set_margin_bottom(16)
        root.set_margin_start(16)
        root.set_margin_end(16)
        scroll.set_child(root)

        # Banner
        banner = Gtk.Label()
        banner.set_markup(
            "<b>Hidden God Mode Active</b> — changes apply immediately."
        )
        banner.set_wrap(True)
        banner.set_xalign(0.0)
        banner.add_css_class("warning")
        root.append(banner)

        # Invincibility toggle
        inv_group = Adw.PreferencesGroup()
        self.inv_row = Adw.SwitchRow(
            title="Invincibility",
            subtitle="0 casualties, no famine, no desertion, always win battles",
        )
        self.inv_row.set_active(self.engine.player.god_invincible)
        self.inv_row.connect("notify::active", self._on_invincible_toggled)
        inv_group.add(self.inv_row)
        root.append(inv_group)

        # Treasury, Grain & Forces
        res_group = Adw.PreferencesGroup(title="Treasury, Grain & Forces")
        res_grid = Gtk.Grid(column_spacing=8, row_spacing=8)
        res_grid.set_column_homogeneous(True)

        res_buttons = [
            (
                "+$50,000 Treasury",
                0,
                0,
                lambda: self._apply(
                    lambda: self.engine.god_add_resources(treasury=50000),
                    "Added $50,000 to treasury.",
                ),
            ),
            (
                "+5,000 Grain",
                1,
                0,
                lambda: self._apply(
                    lambda: self.engine.god_add_resources(grain=5000),
                    "Added 5,000 t of grain.",
                ),
            ),
            (
                "+1,000 Soldiers",
                0,
                1,
                lambda: self._apply(
                    lambda: self.engine.god_add_resources(soldiers=1000),
                    "Added 1,000 soldiers to Home Guard.",
                ),
            ),
            (
                "+200 Scientists",
                1,
                1,
                lambda: self._apply(
                    lambda: self.engine.god_add_resources(scientists=200),
                    "Added 200 scientists.",
                ),
            ),
            (
                "+1,000 Peasants",
                0,
                2,
                lambda: self._apply(
                    lambda: self.engine.god_add_resources(peasants=1000),
                    "Added 1,000 peasants.",
                ),
            ),
            (
                "+3 Levels All Science",
                1,
                2,
                lambda: self._apply(
                    lambda: self.engine.god_boost_science(3),
                    "Boosted all 6 science branches by +3 levels.",
                ),
            ),
        ]
        for label, col, row, handler in res_buttons:
            btn = Gtk.Button(label=label)
            btn.connect("clicked", lambda _b, h=handler: h())
            res_grid.attach(btn, col, row, 1, 1)

        res_group.add(res_grid)
        root.append(res_group)

        # Generals
        gen_group = Adw.PreferencesGroup(title="Generals")
        gen_box = Gtk.Box(orientation=Gtk.Orientation.HORIZONTAL, spacing=8)
        gen_box.set_homogeneous(True)

        spawn_btn = Gtk.Button(label="Spawn Legend General (99/99/99)")
        spawn_btn.connect("clicked", self._on_spawn_legend)
        morale_btn = Gtk.Button(label="Restore All Morale 100%")
        morale_btn.connect(
            "clicked",
            lambda _b: self._apply(
                self.engine.god_restore_morale,
                "Restored stability and all generals' morale to 100%.",
            ),
        )
        gen_box.append(spawn_btn)
        gen_box.append(morale_btn)
        gen_group.add(gen_box)
        root.append(gen_group)

        # World Control
        war_group = Adw.PreferencesGroup(title="World Control")

        self.target_row = Adw.ComboRow(title="Target Rival")
        war_group.add(self.target_row)

        war_actions = Gtk.Box(orientation=Gtk.Orientation.HORIZONTAL, spacing=8)
        war_actions.set_homogeneous(True)
        war_actions.set_margin_top(8)

        self.weaken_btn = Gtk.Button(label="Weaken Rival")
        self.weaken_btn.connect("clicked", self._on_weaken_rival)
        self.annex_btn = Gtk.Button(label="Annex Rival")
        self.annex_btn.add_css_class("destructive-action")
        self.annex_btn.connect("clicked", self._on_annex_rival)

        war_actions.append(self.weaken_btn)
        war_actions.append(self.annex_btn)
        war_group.add(war_actions)

        self.annex_all_btn = Gtk.Button(label="Annex All Rivals (Instant Victory)")
        self.annex_all_btn.add_css_class("suggested-action")
        self.annex_all_btn.set_margin_top(8)
        self.annex_all_btn.connect("clicked", self._on_annex_all)
        war_group.add(self.annex_all_btn)

        root.append(war_group)

        # Close button
        close_btn = Gtk.Button(label="Close")
        close_btn.set_halign(Gtk.Align.END)
        close_btn.connect("clicked", lambda _b: self.close())
        root.append(close_btn)

        self._populate_targets()

    def _populate_targets(self) -> None:
        self._target_ids = []
        labels: List[str] = []
        pid = self.engine.player.id
        for st in self.engine.states:
            if st.id != pid and not st.eliminated:
                self._target_ids.append(st.id)
                labels.append(f"{st.name} ({st.territory:,} km², {st.total_soldiers:,} ⚔)")

        has_targets = bool(labels)
        if not has_targets:
            labels = ["No living rivals"]

        self.target_row.set_model(Gtk.StringList.new(labels))
        self.target_row.set_selected(0)
        self.target_row.set_sensitive(has_targets)
        self.weaken_btn.set_sensitive(has_targets)
        self.annex_btn.set_sensitive(has_targets)
        self.annex_all_btn.set_sensitive(has_targets)

    def _selected_target_id(self) -> Optional[int]:
        if not self._target_ids:
            return None
        idx = self.target_row.get_selected()
        if 0 <= idx < len(self._target_ids):
            return self._target_ids[idx]
        return None

    def _apply(self, action: Callable[[], None], toast: Optional[str] = None) -> None:
        action()
        self.on_state_changed(toast)

    def _on_invincible_toggled(self, row: Adw.SwitchRow, _param: object) -> None:
        active = row.get_active()
        self.engine.god_set_invincible(active)
        self.on_state_changed(
            "Invincibility enabled." if active else "Invincibility disabled."
        )

    def _on_spawn_legend(self, _btn: Gtk.Button) -> None:
        gen = self.engine.god_spawn_legend_general()
        msg = f"Spawned legend general {gen.name} (99/99/99)." if gen else None
        self.on_state_changed(msg)

    def _on_weaken_rival(self, _btn: Gtk.Button) -> None:
        tid = self._selected_target_id()
        if tid is None:
            return
        target = self.engine.state_by_id(tid)
        if self.engine.god_weaken_state(tid):
            self._populate_targets()
            name = target.name if target else "rival"
            self.on_state_changed(f"Weakened {name}.")

    def _on_annex_rival(self, _btn: Gtk.Button) -> None:
        tid = self._selected_target_id()
        if tid is None:
            return
        target = self.engine.state_by_id(tid)
        if self.engine.god_annex_state(tid):
            self._populate_targets()
            name = target.name if target else "rival"
            self.on_state_changed(f"Annexed {name}.")

    def _on_annex_all(self, _btn: Gtk.Button) -> None:
        self.engine.god_annex_all_rivals()
        self._populate_targets()
        self.on_state_changed("Annexed all rivals — victory achieved!")
