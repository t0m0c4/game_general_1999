"""Interactive Cairo territory map widget for General."""

from __future__ import annotations

import math
from typing import Callable, Dict, Optional, Set, Tuple

import cairo
import gi

gi.require_version("Gtk", "4.0")
from gi.repository import Gtk

from ..engine import GameEngine
from ..models import GeneralOrderType


def _hex_to_rgb(hex_color: str) -> Tuple[float, float, float]:
    h = hex_color.lstrip("#")
    return (
        int(h[0:2], 16) / 255.0,
        int(h[2:4], 16) / 255.0,
        int(h[4:6], 16) / 255.0,
    )


class WorldMapWidget(Gtk.DrawingArea):
    """Draws the procedural world map with dynamic borders, labels, and attack arrows."""

    def __init__(
        self,
        engine: GameEngine,
        on_select_state: Callable[[Optional[int]], None],
    ) -> None:
        super().__init__()
        self.engine = engine
        self.on_select_state = on_select_state
        self.selected_state_id: Optional[int] = None
        self.hovered_state_id: Optional[int] = None

        self._layout_rect: Tuple[float, float, float] = (0.0, 0.0, 1.0)  # ox, oy, cell_size

        self.set_hexpand(True)
        self.set_vexpand(True)
        self.set_content_width(520)
        self.set_content_height(380)
        self.set_draw_func(self._on_draw)

        click = Gtk.GestureClick.new()
        click.connect("pressed", self._on_click)
        self.add_controller(click)

        motion = Gtk.EventControllerMotion.new()
        motion.connect("motion", self._on_motion)
        motion.connect("leave", self._on_leave)
        self.add_controller(motion)

    def set_engine(self, engine: GameEngine) -> None:
        self.engine = engine
        self.selected_state_id = None
        self.hovered_state_id = None
        self.queue_draw()

    def set_selected_state(self, state_id: Optional[int]) -> None:
        self.selected_state_id = state_id
        self.queue_draw()

    def _hit_test(self, px: float, py: float) -> Optional[int]:
        ox, oy, cell = self._layout_rect
        wm = self.engine.world_map
        cx = int((px - ox) // cell)
        cy = int((py - oy) // cell)
        if 0 <= cx < wm.cols and 0 <= cy < wm.rows:
            owner = wm.owners[wm.idx(cx, cy)]
            if owner >= 0:
                return owner
        return None

    def _on_click(self, _gesture: Gtk.GestureClick, _n_press: int, x: float, y: float) -> None:
        sid = self._hit_test(x, y)
        self.selected_state_id = sid
        self.on_select_state(sid)
        self.queue_draw()

    def _on_motion(self, _ctrl: Gtk.EventControllerMotion, x: float, y: float) -> None:
        sid = self._hit_test(x, y)
        if sid != self.hovered_state_id:
            self.hovered_state_id = sid
            self.queue_draw()

    def _on_leave(self, _ctrl: Gtk.EventControllerMotion) -> None:
        if self.hovered_state_id is not None:
            self.hovered_state_id = None
            self.queue_draw()

    def _on_draw(
        self, _area: Gtk.DrawingArea, cr: cairo.Context, width: int, height: int
    ) -> None:
        wm = self.engine.world_map
        pad = 16.0
        avail_w = max(40.0, width - 2 * pad)
        avail_h = max(40.0, height - 2 * pad)
        cell = min(avail_w / wm.cols, avail_h / wm.rows)
        ox = (width - wm.cols * cell) / 2.0
        oy = (height - wm.rows * cell) / 2.0
        self._layout_rect = (ox, oy, cell)

        # 1. Ocean background
        pat = cairo.LinearGradient(0, 0, 0, height)
        pat.add_color_stop_rgb(0.0, 0.08, 0.14, 0.21)
        pat.add_color_stop_rgb(1.0, 0.05, 0.09, 0.15)
        cr.set_source(pat)
        cr.rectangle(0, 0, width, height)
        cr.fill()

        # Subtle sea latitude/longitude grid
        cr.set_source_rgba(1.0, 1.0, 1.0, 0.035)
        cr.set_line_width(1.0)
        step = max(24.0, cell * 4)
        gx = ox % step
        while gx < width:
            cr.move_to(gx, 0)
            cr.line_to(gx, height)
            gx += step
        gy = oy % step
        while gy < height:
            cr.move_to(0, gy)
            cr.line_to(width, gy)
            gy += step
        cr.stroke()

        # Neighbor set of player for highlight
        player_neighbors: Set[int] = {
            s.id for s in self.engine.neighboring_states(self.engine.player.id)
        }
        state_colors: Dict[int, Tuple[float, float, float]] = {
            s.id: _hex_to_rgb(s.color) for s in self.engine.states
        }

        # 2. Fill territory cells
        for y in range(wm.rows):
            for x in range(wm.cols):
                owner = wm.owners[wm.idx(x, y)]
                if owner < 0:
                    continue
                r, g, b = state_colors.get(owner, (0.5, 0.5, 0.5))
                if owner == self.selected_state_id:
                    r = min(1.0, r + 0.16)
                    g = min(1.0, g + 0.16)
                    b = min(1.0, b + 0.16)
                elif owner == self.hovered_state_id:
                    r = min(1.0, r + 0.09)
                    g = min(1.0, g + 0.09)
                    b = min(1.0, b + 0.09)

                px = ox + x * cell
                py = oy + y * cell
                cr.set_source_rgb(r, g, b)
                # +0.6 overlap eliminates anti-alias hairlines inside same country
                cr.rectangle(px, py, cell + 0.6, cell + 0.6)
                cr.fill()

                # Subtle inner texture for player-adjacent attackable neighbors
                if owner in player_neighbors and owner == self.hovered_state_id:
                    cr.set_source_rgba(1.0, 1.0, 1.0, 0.10)
                    cr.rectangle(px, py, cell, cell)
                    cr.fill()

        # 3. Draw crisp borders ONLY where adjacent cells differ
        for y in range(wm.rows):
            for x in range(wm.cols):
                owner = wm.owners[wm.idx(x, y)]
                px = ox + x * cell
                py = oy + y * cell

                # Right edge
                right_owner = wm.owners[wm.idx(x + 1, y)] if x + 1 < wm.cols else -1
                if owner != right_owner and (owner >= 0 or right_owner >= 0):
                    is_coast = owner < 0 or right_owner < 0
                    is_selected_edge = (
                        owner == self.selected_state_id
                        or right_owner == self.selected_state_id
                    )
                    if is_selected_edge:
                        cr.set_source_rgba(1.0, 1.0, 1.0, 0.95)
                        cr.set_line_width(2.4)
                    elif is_coast:
                        cr.set_source_rgba(0.04, 0.06, 0.10, 0.90)
                        cr.set_line_width(1.8)
                    else:
                        cr.set_source_rgba(0.08, 0.09, 0.12, 0.75)
                        cr.set_line_width(1.3)
                    cr.move_to(px + cell, py)
                    cr.line_to(px + cell, py + cell)
                    cr.stroke()

                # Bottom edge
                down_owner = wm.owners[wm.idx(x, y + 1)] if y + 1 < wm.rows else -1
                if owner != down_owner and (owner >= 0 or down_owner >= 0):
                    is_coast = owner < 0 or down_owner < 0
                    is_selected_edge = (
                        owner == self.selected_state_id
                        or down_owner == self.selected_state_id
                    )
                    if is_selected_edge:
                        cr.set_source_rgba(1.0, 1.0, 1.0, 0.95)
                        cr.set_line_width(2.4)
                    elif is_coast:
                        cr.set_source_rgba(0.04, 0.06, 0.10, 0.90)
                        cr.set_line_width(1.8)
                    else:
                        cr.set_source_rgba(0.08, 0.09, 0.12, 0.75)
                        cr.set_line_width(1.3)
                    cr.move_to(px, py + cell)
                    cr.line_to(px + cell, py + cell)
                    cr.stroke()

        # 4. Draw queued player attack arrows
        p = self.engine.player
        if not p.eliminated:
            pcx, pcy = wm.state_centroid(p.id)
            px0 = ox + pcx * cell
            py0 = oy + pcy * cell
            for gen in p.generals:
                if (
                    gen.order == GeneralOrderType.ATTACK
                    and gen.target_state_id is not None
                    and gen.soldiers > 0
                ):
                    tcx, tcy = wm.state_centroid(gen.target_state_id)
                    tx0 = ox + tcx * cell
                    ty0 = oy + tcy * cell
                    self._draw_arrow(cr, px0, py0, tx0, ty0)

        # 5. State labels (name + km²)
        cr.select_font_face("Sans", cairo.FONT_SLANT_NORMAL, cairo.FONT_WEIGHT_BOLD)
        for st in self.engine.living_states():
            cx, cy = wm.state_centroid(st.id)
            lx = ox + cx * cell
            ly = oy + cy * cell

            title = f"★ {st.name}" if st.is_player else st.name
            sub = f"{st.territory:,} km²"

            cr.set_font_size(max(9.5, min(13.0, cell * 0.62)))
            ext = cr.text_extents(title)
            cr.set_font_size(max(8.0, min(10.5, cell * 0.48)))
            sub_ext = cr.text_extents(sub)

            box_w = max(ext.width, sub_ext.width) + 10
            box_h = ext.height + sub_ext.height + 10
            cr.set_source_rgba(0.05, 0.07, 0.11, 0.62)
            self._rounded_rect(cr, lx - box_w / 2, ly - box_h / 2, box_w, box_h, 5)
            cr.fill()

            cr.set_font_size(max(9.5, min(13.0, cell * 0.62)))
            cr.set_source_rgba(1.0, 1.0, 1.0, 0.96)
            cr.move_to(lx - ext.width / 2, ly - 1)
            cr.show_text(title)

            cr.set_font_size(max(8.0, min(10.5, cell * 0.48)))
            cr.set_source_rgba(0.86, 0.90, 0.96, 0.88)
            cr.move_to(lx - sub_ext.width / 2, ly + sub_ext.height + 3)
            cr.show_text(sub)

    @staticmethod
    def _draw_arrow(
        cr: cairo.Context, x0: float, y0: float, x1: float, y1: float
    ) -> None:
        dx, dy = x1 - x0, y1 - y0
        dist = math.hypot(dx, dy)
        if dist < 12:
            return
        ux, uy = dx / dist, dy / dist
        sx, sy = x0 + ux * 16, y0 + uy * 16
        ex, ey = x1 - ux * 16, y1 - uy * 16

        cr.set_source_rgba(1.0, 0.28, 0.24, 0.92)
        cr.set_line_width(3.0)
        cr.move_to(sx, sy)
        cr.line_to(ex, ey)
        cr.stroke()

        # Arrowhead
        head = 10.0
        angle = math.atan2(ey - sy, ex - sx)
        cr.move_to(ex, ey)
        cr.line_to(
            ex - head * math.cos(angle - math.pi / 6),
            ey - head * math.sin(angle - math.pi / 6),
        )
        cr.line_to(
            ex - head * math.cos(angle + math.pi / 6),
            ey - head * math.sin(angle + math.pi / 6),
        )
        cr.close_path()
        cr.fill()

    @staticmethod
    def _rounded_rect(
        cr: cairo.Context, x: float, y: float, w: float, h: float, r: float
    ) -> None:
        cr.new_sub_path()
        cr.arc(x + w - r, y + r, r, -math.pi / 2, 0)
        cr.arc(x + w - r, y + h - r, r, 0, math.pi / 2)
        cr.arc(x + r, y + h - r, r, math.pi / 2, math.pi)
        cr.arc(x + r, y + r, r, math.pi, 3 * math.pi / 2)
        cr.close_path()
