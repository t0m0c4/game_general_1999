"""Cairo multi-line historical chart widget (World Standings Graph)."""

from __future__ import annotations

from typing import Tuple

import cairo
import gi

gi.require_version("Gtk", "4.0")
from gi.repository import Gtk

from ..engine import GameEngine


def _hex_to_rgb(hex_color: str) -> Tuple[float, float, float]:
    h = hex_color.lstrip("#")
    return (
        int(h[0:2], 16) / 255.0,
        int(h[2:4], 16) / 255.0,
        int(h[4:6], 16) / 255.0,
    )


METRIC_LABELS = {
    "territory": "Territory (km²)",
    "population": "Population",
    "soldiers": "Total Soldiers",
    "science_total": "Total Science Level",
    "treasury": "Treasury ($)",
}


class StandingsChartWidget(Gtk.DrawingArea):
    """Renders turn-by-turn line curves for all states across a selected metric."""

    def __init__(self, engine: GameEngine) -> None:
        super().__init__()
        self.engine = engine
        self.metric = "territory"
        self.set_hexpand(True)
        self.set_vexpand(True)
        self.set_content_height(300)
        self.set_draw_func(self._on_draw)

    def set_engine(self, engine: GameEngine) -> None:
        self.engine = engine
        self.queue_draw()

    def set_metric(self, metric: str) -> None:
        self.metric = metric
        self.queue_draw()

    def _on_draw(
        self, _area: Gtk.DrawingArea, cr: cairo.Context, width: int, height: int
    ) -> None:
        # Dark slate plot card
        cr.set_source_rgb(0.11, 0.12, 0.15)
        cr.rectangle(0, 0, width, height)
        cr.fill()

        pad_l, pad_r, pad_t, pad_b = 64.0, 150.0, 30.0, 36.0
        plot_w = max(60.0, width - pad_l - pad_r)
        plot_h = max(60.0, height - pad_t - pad_b)

        max_turn = max(2, self.engine.turn)
        max_val = 10
        for st in self.engine.states:
            for pt in st.history:
                v = getattr(pt, self.metric, 0)
                if v > max_val:
                    max_val = v
        max_val = max(10, int(max_val * 1.1))

        # Grid lines
        cr.select_font_face("Sans", cairo.FONT_SLANT_NORMAL, cairo.FONT_WEIGHT_NORMAL)
        cr.set_font_size(10.5)
        for i in range(5):
            frac = i / 4.0
            y = pad_t + plot_h - frac * plot_h
            cr.set_source_rgba(1.0, 1.0, 1.0, 0.10)
            cr.set_line_width(1.0)
            cr.move_to(pad_l, y)
            cr.line_to(pad_l + plot_w, y)
            cr.stroke()

            val_label = f"{int(round(max_val * frac)):,}"
            cr.set_source_rgba(0.80, 0.84, 0.90, 0.75)
            ext = cr.text_extents(val_label)
            cr.move_to(pad_l - ext.width - 8, y + ext.height / 2)
            cr.show_text(val_label)

        # Axes
        cr.set_source_rgba(1.0, 1.0, 1.0, 0.25)
        cr.set_line_width(1.4)
        cr.move_to(pad_l, pad_t)
        cr.line_to(pad_l, pad_t + plot_h)
        cr.line_to(pad_l + plot_w, pad_t + plot_h)
        cr.stroke()

        # Title
        cr.set_font_size(12.5)
        cr.set_source_rgba(1.0, 1.0, 1.0, 0.92)
        cr.move_to(pad_l, 19)
        cr.show_text(METRIC_LABELS.get(self.metric, self.metric))

        # Lines per state
        for st in self.engine.states:
            if not st.history:
                continue
            r, g, b = _hex_to_rgb(st.color)
            cr.set_source_rgba(r, g, b, 0.95 if not st.eliminated else 0.40)
            cr.set_line_width(2.8 if st.is_player else 1.8)
            for idx, pt in enumerate(st.history):
                x = pad_l + ((pt.turn - 1) / max(1, max_turn - 1)) * plot_w
                v = getattr(pt, self.metric, 0)
                y = pad_t + plot_h - (v / max_val) * plot_h
                if idx == 0:
                    cr.move_to(x, y)
                else:
                    cr.line_to(x, y)
            cr.stroke()

        # Right-side Legend (sorted by latest value)
        sorted_states = sorted(
            self.engine.states,
            key=lambda s: (not s.eliminated, getattr(s.history[-1], self.metric, 0) if s.history else 0),
            reverse=True,
        )
        lx = pad_l + plot_w + 14
        ly = pad_t + 8
        cr.set_font_size(10.5)
        for st in sorted_states[:14]:
            r, g, b = _hex_to_rgb(st.color)
            cr.set_source_rgba(r, g, b, 1.0 if not st.eliminated else 0.4)
            cr.rectangle(lx, ly - 8, 10, 10)
            cr.fill()

            cr.set_source_rgba(
                1.0, 1.0, 1.0, 0.92 if st.is_player else (0.78 if not st.eliminated else 0.40)
            )
            tag = f"★ {st.name}" if st.is_player else st.name
            if st.eliminated:
                tag += " (X)"
            cr.move_to(lx + 15, ly + 1)
            cr.show_text(tag[:18])
            ly += 18
