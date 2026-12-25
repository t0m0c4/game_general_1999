"""Main GTK 4 + libadwaita application and window for General (1999)."""

from __future__ import annotations

import json
from pathlib import Path
from typing import Optional

import gi

gi.require_version("Gtk", "4.0")
gi.require_version("Adw", "1")
from gi.repository import Adw, Gio, Gtk

from ..engine import GameEngine
from ..models import GameConfig
from .god_mode_dialog import GodModeDialog
from .panels import (
    EconomyPanel,
    GeneralsPanel,
    MapWarPanel,
    SciencePanel,
    StandingsPanel,
)


class GeneralWindow(Adw.ApplicationWindow):
    """Primary native Ubuntu/GNOME window for General."""

    def __init__(self, app: Adw.Application) -> None:
        super().__init__(application=app, title="General")
        self.set_default_size(1160, 760)
        self.engine = GameEngine(GameConfig())
        self._god_dialog: Optional[GodModeDialog] = None

        # Toast overlay wrapping ToolbarView
        self.toast_overlay = Adw.ToastOverlay()
        self.set_content(self.toast_overlay)

        toolbar_view = Adw.ToolbarView()
        self.toast_overlay.set_child(toolbar_view)

        # HeaderBar with ViewSwitcher & End Turn / Menu
        header = Adw.HeaderBar()
        toolbar_view.add_top_bar(header)

        self.view_stack = Adw.ViewStack()
        self.view_switcher = Adw.ViewSwitcher()
        self.view_switcher.set_stack(self.view_stack)
        self.view_switcher.set_policy(Adw.ViewSwitcherPolicy.WIDE)
        header.set_title_widget(self.view_switcher)

        # End Turn button in HeaderBar
        self.end_turn_btn = Gtk.Button(label="End Turn")
        self.end_turn_btn.add_css_class("suggested-action")
        self.end_turn_btn.set_tooltip_text("Resolve simultaneous turn (Ctrl+Return)")
        self.end_turn_btn.connect("clicked", self._on_end_turn)
        header.pack_end(self.end_turn_btn)

        # App Menu
        menu = Gio.Menu()
        menu.append("New Game…", "win.new-game")
        menu.append("Save Game…", "win.save-game")
        menu.append("Load Game…", "win.load-game")
        menu.append("How to Play", "win.help")

        menu_btn = Gtk.MenuButton(icon_name="open-menu-symbolic")
        menu_btn.set_menu_model(menu)
        header.pack_start(menu_btn)

        # Register window actions
        self._register_actions()

        # Main vertical layout: Status Banner + KPI bar + ViewStack
        body_box = Gtk.Box(orientation=Gtk.Orientation.VERTICAL, spacing=0)
        toolbar_view.set_content(body_box)

        self.game_banner = Adw.Banner()
        self.game_banner.set_button_label("New Game")
        self.game_banner.connect("button-clicked", lambda _b: self._show_new_game_dialog())
        body_box.append(self.game_banner)

        # Compact KPI Bar
        self.kpi_box = Gtk.Box(orientation=Gtk.Orientation.HORIZONTAL, spacing=18)
        self.kpi_box.set_margin_top(6)
        self.kpi_box.set_margin_bottom(6)
        self.kpi_box.set_margin_start(16)
        self.kpi_box.set_margin_end(16)
        self.kpi_box.add_css_class("toolbar")
        body_box.append(self.kpi_box)

        self.kpi_labels = {}
        for key, label in (
            ("year", "Year"),
            ("territory", "Territory"),
            ("treasury", "Treasury"),
            ("grain", "Grain"),
            ("pop", "Population"),
            ("army", "Soldiers"),
            ("sci", "Scientists"),
            ("stability", "Stability"),
        ):
            lbl = Gtk.Label()
            lbl.add_css_class("caption-heading")
            self.kpi_labels[key] = lbl
            self.kpi_box.append(lbl)

        body_box.append(Gtk.Separator(orientation=Gtk.Orientation.HORIZONTAL))

        self.view_stack.set_vexpand(True)
        body_box.append(self.view_stack)

        # Create the 5 game panels
        self.map_panel = MapWarPanel(self.engine, self.show_toast, self.refresh_all)
        self.economy_panel = EconomyPanel(self.engine, self.show_toast, self.refresh_all)
        self.science_panel = SciencePanel(self.engine, self.show_toast, self.refresh_all)
        self.generals_panel = GeneralsPanel(self.engine, self.show_toast, self.refresh_all)
        self.standings_panel = StandingsPanel(self.engine)

        self._add_stack_page(self.map_panel, "map", "Map & War", "mark-location-symbolic")
        self._add_stack_page(self.economy_panel, "economy", "Economy", "wallet-symbolic")
        self._add_stack_page(self.science_panel, "science", "Science", "applications-science-symbolic")
        self._add_stack_page(self.generals_panel, "generals", "Generals & Army", "security-high-symbolic")
        self._add_stack_page(self.standings_panel, "graphs", "Graphs & World", "x-office-spreadsheet-symbolic")

        self.refresh_all()

    def _add_stack_page(
        self, widget: Gtk.Widget, name: str, title: str, icon: str
    ) -> None:
        page = self.view_stack.add_titled(widget, name, title)
        page.set_icon_name(icon)

    def _register_actions(self) -> None:
        for name, cb in (
            ("new-game", lambda *_: self._show_new_game_dialog()),
            ("save-game", lambda *_: self._on_save_game()),
            ("load-game", lambda *_: self._on_load_game()),
            ("help", lambda *_: self._show_help_dialog()),
            ("end-turn", lambda *_: self._on_end_turn(None)),
            # Hidden god mode hotkey (intentionally absent from menus and Help)
            ("god-mode", lambda *_: self._show_god_mode_dialog()),
        ):
            act = Gio.SimpleAction.new(name, None)
            act.connect("activate", cb)
            self.add_action(act)

        app = self.get_application()
        if app is not None:
            app.set_accels_for_action("win.end-turn", ["<Control>Return"])
            app.set_accels_for_action("win.new-game", ["<Control>n"])
            app.set_accels_for_action("win.save-game", ["<Control>s"])
            app.set_accels_for_action("win.load-game", ["<Control>o"])
            app.set_accels_for_action(
                "win.god-mode", ["<Control><Shift>g", "<Control><Shift>G"]
            )

    def show_toast(self, message: str) -> None:
        toast = Adw.Toast.new(message)
        toast.set_timeout(3)
        self.toast_overlay.add_toast(toast)

    def refresh_all(self) -> None:
        self.set_title("General [GOD]" if self.engine.god_mode_enabled else "General")
        p = self.engine.player
        self.kpi_labels["year"].set_text(f"Year {self.engine.turn}")
        self.kpi_labels["territory"].set_text(f"Territory: {p.territory:,} km²")
        self.kpi_labels["treasury"].set_text(f"Treasury: ${p.treasury:,}")
        self.kpi_labels["grain"].set_text(f"Grain: {p.grain:,} t")
        self.kpi_labels["pop"].set_text(f"Pop: {p.total_population:,}")
        self.kpi_labels["army"].set_text(f"Soldiers: {p.total_soldiers:,}")
        self.kpi_labels["sci"].set_text(f"Scientists: {p.scientists:,}")
        self.kpi_labels["stability"].set_text(f"Stability: {p.stability}%")

        if self.engine.game_over:
            self.end_turn_btn.set_sensitive(False)
            if self.engine.winner_id == p.id:
                self.game_banner.set_title(
                    f"Victory! {p.name} has conquered the entire world in Year {self.engine.turn}!"
                )
            else:
                winner = self.engine.state_by_id(self.engine.winner_id) if self.engine.winner_id is not None else None
                wtext = f" by {winner.name}" if winner else ""
                self.game_banner.set_title(
                    f"Defeat — {p.name} fell in Year {self.engine.turn}{wtext}."
                )
            self.game_banner.set_revealed(True)
        else:
            self.end_turn_btn.set_sensitive(True)
            self.game_banner.set_revealed(False)

        self.map_panel.refresh(self.engine)
        self.economy_panel.refresh(self.engine)
        self.science_panel.refresh(self.engine)
        self.generals_panel.refresh(self.engine)
        self.standings_panel.refresh(self.engine)

    def _on_end_turn(self, _btn: Optional[Gtk.Button]) -> None:
        if self.engine.game_over:
            return
        logs = self.engine.end_turn()
        self.refresh_all()
        important = [e for e in logs if e.important]
        if important:
            self.show_toast(important[0].message)
        else:
            self.show_toast(f"Year {self.engine.turn} begins.")

    # --- Dialogs ---

    def _show_new_game_dialog(self) -> None:
        dialog = Adw.Dialog(title="New Campaign")
        dialog.set_content_width(420)

        box = Gtk.Box(orientation=Gtk.Orientation.VERTICAL, spacing=12)
        toolbar = Adw.ToolbarView()
        toolbar.add_top_bar(Adw.HeaderBar())
        toolbar.set_content(box)
        dialog.set_child(toolbar)

        box.set_margin_top(12)
        box.set_margin_bottom(16)
        box.set_margin_start(16)
        box.set_margin_end(16)

        group = Adw.PreferencesGroup(title="World Setup")
        box.append(group)

        state_entry = Adw.EntryRow(title="State Name")
        state_entry.set_text(self.engine.config.player_state_name)
        group.add(state_entry)

        ruler_entry = Adw.EntryRow(title="Ruler Name")
        ruler_entry.set_text(self.engine.config.player_ruler_name)
        group.add(ruler_entry)

        count_row = Adw.SpinRow.new_with_range(2, 20, 1)
        count_row.set_title("Number of States")
        count_row.set_subtitle("Classic General supports 2 to 20 equal rivals")
        count_row.set_value(self.engine.config.num_states)
        group.add(count_row)

        diff_row = Adw.ComboRow(title="AI Difficulty")
        diff_model = Gtk.StringList.new(["Easy", "Normal", "Hard"])
        diff_row.set_model(diff_model)
        diff_idx = {"easy": 0, "normal": 1, "hard": 2}.get(
            self.engine.config.difficulty, 1
        )
        diff_row.set_selected(diff_idx)
        group.add(diff_row)

        start_btn = Gtk.Button(label="Start New World")
        start_btn.add_css_class("suggested-action")
        start_btn.add_css_class("pill")
        start_btn.set_halign(Gtk.Align.CENTER)

        def on_start(_btn: Gtk.Button) -> None:
            diffs = ["easy", "normal", "hard"]
            cfg = GameConfig(
                num_states=int(count_row.get_value()),
                player_state_name=state_entry.get_text().strip() or "New Republic",
                player_ruler_name=ruler_entry.get_text().strip() or "Marshal",
                difficulty=diffs[diff_row.get_selected()],
            )
            self.engine = GameEngine(cfg)
            self.refresh_all()
            self.show_toast(f"Started new world with {cfg.num_states} states!")
            dialog.close()

        start_btn.connect("clicked", on_start)
        box.append(start_btn)
        dialog.present(self)

    def _on_save_game(self) -> None:
        fd = Gtk.FileDialog(title="Save General Campaign")
        fd.set_initial_name(f"general_year_{self.engine.turn}.json")
        fd.save(self, None, self._on_save_done)

    def _on_save_done(self, fd: Gtk.FileDialog, res: Gio.AsyncResult) -> None:
        try:
            gfile = fd.save_finish(res)
        except Exception:
            return
        path = gfile.get_path()
        if path:
            Path(path).write_text(
                json.dumps(self.engine.to_dict(), indent=2), encoding="utf-8"
            )
            self.show_toast(f"Saved to {Path(path).name}")

    def _on_load_game(self) -> None:
        fd = Gtk.FileDialog(title="Load General Campaign")
        fd.open(self, None, self._on_load_done)

    def _on_load_done(self, fd: Gtk.FileDialog, res: Gio.AsyncResult) -> None:
        try:
            gfile = fd.open_finish(res)
        except Exception:
            return
        path = gfile.get_path()
        if path:
            try:
                data = json.loads(Path(path).read_text(encoding="utf-8"))
                self.engine = GameEngine.from_dict(data)
                self.refresh_all()
                self.show_toast(f"Loaded Year {self.engine.turn} from {Path(path).name}")
            except Exception as exc:
                self.show_toast(f"Failed to load save: {exc}")

    def _show_god_mode_dialog(self) -> None:
        if self._god_dialog is not None:
            return
        self.engine.set_god_mode_enabled(True)
        self.refresh_all()

        def on_state_changed(toast: Optional[str]) -> None:
            self.refresh_all()
            if toast:
                self.show_toast(toast)

        dlg = GodModeDialog(self.engine, on_state_changed)
        self._god_dialog = dlg
        dlg.connect("closed", lambda *_: setattr(self, "_god_dialog", None))
        dlg.present(self)

    def _show_help_dialog(self) -> None:
        dlg = Adw.AlertDialog(
            heading="How to Play General",
            body=(
                "1. Balance Economy & Grain: Peasants harvest grain and pay taxes. "
                "Keep enough grain to feed everyone or famine will strike! Sell surplus grain "
                "to fund soldiers' and scientists' wages.\n\n"
                "2. Invest in Science: Assign scientists across the 6 classic branches "
                "(Population Density, Natural Growth, Agriculture, Finance, Military Strength, "
                "and Scientific Method).\n\n"
                "3. Generals & War: Hire young, fast generals from the Military Academy, "
                "transfer soldiers from your Home Guard, and order attacks against neighboring "
                "states. Watch morale—exhausted generals lose battles!\n\n"
                "4. Simultaneous Turns: Press 'End Turn' (Ctrl+Enter) to resolve all orders "
                "and watch the AI states evolve on the map and Graphs tab."
            ),
        )
        dlg.add_response("close", "Got It")
        dlg.set_default_response("close")
        dlg.present(self)


class GeneralApplication(Adw.Application):
    """Native libadwaita Application wrapper."""

    def __init__(self) -> None:
        super().__init__(
            application_id="io.github.general_linux.General",
            flags=Gio.ApplicationFlags.DEFAULT_FLAGS,
        )

    def do_activate(self) -> None:
        win = self.props.active_window
        if not win:
            win = GeneralWindow(self)
        win.present()


def main() -> int:
    app = GeneralApplication()
    return app.run(None)
