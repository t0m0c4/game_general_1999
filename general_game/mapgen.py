"""Procedural contiguous territory map & dynamic border engine."""

from __future__ import annotations

import random
from collections import deque
from dataclasses import dataclass
from typing import Dict, List, Set, Tuple


@dataclass
class WorldMap:
    """Grid-based territory map where each cell belongs to a state_id (or -1 for sea)."""

    cols: int
    rows: int
    owners: List[int]  # length = cols * rows; -1 = water/impassable, >=0 = state_id
    km2_per_cell: int

    def idx(self, x: int, y: int) -> int:
        return y * self.cols + x

    def coords(self, index: int) -> Tuple[int, int]:
        return index % self.cols, index // self.cols

    def neighbors_of_cell(self, index: int) -> List[int]:
        x, y = self.coords(index)
        res = []
        for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
            nx, ny = x + dx, y + dy
            if 0 <= nx < self.cols and 0 <= ny < self.rows:
                res.append(self.idx(nx, ny))
        return res

    def state_cells(self, state_id: int) -> List[int]:
        return [i for i, o in enumerate(self.owners) if o == state_id]

    def state_centroid(self, state_id: int) -> Tuple[float, float]:
        cells = self.state_cells(state_id)
        if not cells:
            return (self.cols / 2.0, self.rows / 2.0)
        sx = sy = 0.0
        for c in cells:
            x, y = self.coords(c)
            sx += x + 0.5
            sy += y + 0.5
        return (sx / len(cells), sy / len(cells))

    def neighboring_states(self, state_id: int) -> Set[int]:
        """Return all living enemy state_ids that share a land border (or sea crossing if landlocked island)."""
        adj: Set[int] = set()
        for idx, owner in enumerate(self.owners):
            if owner != state_id:
                continue
            for n in self.neighbors_of_cell(idx):
                no = self.owners[n]
                if no >= 0 and no != state_id:
                    adj.add(no)
        if adj:
            return adj

        # Fallback: if a state is an isolated island, allow naval reach to nearest living states
        my_cells = self.state_cells(state_id)
        if not my_cells:
            return set()
        cx, cy = self.state_centroid(state_id)
        other_ids = {o for o in self.owners if o >= 0 and o != state_id}
        if not other_ids:
            return set()
        ranked = sorted(
            other_ids,
            key=lambda oid: (
                (self.state_centroid(oid)[0] - cx) ** 2
                + (self.state_centroid(oid)[1] - cy) ** 2
            ),
        )
        return set(ranked[:2])

    def transfer_territory(
        self, winner_id: int, loser_id: int, km2_amount: int, rng: random.Random
    ) -> int:
        """Transfer border cells from loser_id to winner_id, returning actual km2 transferred."""
        loser_cells = self.state_cells(loser_id)
        if not loser_cells or km2_amount <= 0:
            return 0

        cells_needed = max(1, round(km2_amount / self.km2_per_cell))
        cells_to_take = min(cells_needed, len(loser_cells))

        # Prefer loser cells directly bordering winner_id; expand via BFS from border
        frontier: List[int] = []
        loser_set = set(loser_cells)
        for c in loser_cells:
            if any(self.owners[n] == winner_id for n in self.neighbors_of_cell(c)):
                frontier.append(c)

        if not frontier:
            # Naval landing: pick loser cell closest to winner centroid
            wx, wy = self.state_centroid(winner_id)
            closest = min(
                loser_cells,
                key=lambda c: (self.coords(c)[0] - wx) ** 2
                + (self.coords(c)[1] - wy) ** 2,
            )
            frontier = [closest]

        rng.shuffle(frontier)
        visited: Set[int] = set(frontier)
        queue: deque[int] = deque(frontier)
        captured: List[int] = []

        while queue and len(captured) < cells_to_take:
            cur = queue.popleft()
            if cur in loser_set:
                captured.append(cur)
                neighbors = self.neighbors_of_cell(cur)
                rng.shuffle(neighbors)
                for n in neighbors:
                    if n in loser_set and n not in visited:
                        visited.add(n)
                        queue.append(n)

        for c in captured:
            self.owners[c] = winner_id

        return len(captured) * self.km2_per_cell

    def count_territory_km2(self, state_id: int) -> int:
        return sum(1 for o in self.owners if o == state_id) * self.km2_per_cell

    def to_dict(self) -> dict:
        return {
            "cols": self.cols,
            "rows": self.rows,
            "owners": self.owners,
            "km2_per_cell": self.km2_per_cell,
        }

    @classmethod
    def from_dict(cls, data: dict) -> "WorldMap":
        return cls(
            cols=data["cols"],
            rows=data["rows"],
            owners=list(data["owners"]),
            km2_per_cell=data["km2_per_cell"],
        )


def generate_world_map(
    num_states: int, starting_territory: int, rng: random.Random
) -> WorldMap:
    """Generate a contiguous continent where every state starts with equal territory."""
    cells_per_state = 25
    km2_per_cell = max(1, starting_territory // cells_per_state)
    total_land_cells = num_states * cells_per_state

    # Size grid with ~30% surrounding ocean margin for natural continent silhouette
    aspect = 1.45
    land_area_target = total_land_cells / 0.68
    rows = max(16, int((land_area_target / aspect) ** 0.5) + 4)
    cols = max(22, int(rows * aspect) + 4)

    # 1. Grow a single connected organic continent of exact size `total_land_cells`
    cx, cy = cols // 2, rows // 2
    land: Set[int] = {cy * cols + cx}
    frontier: List[int] = []

    def add_neighbors(idx: int) -> None:
        x, y = idx % cols, idx // cols
        for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
            nx, ny = x + dx, y + dy
            if 1 <= nx < cols - 1 and 1 <= ny < rows - 1:
                nidx = ny * cols + nx
                if nidx not in land and nidx not in frontier:
                    frontier.append(nidx)

    add_neighbors(cy * cols + cx)
    while len(land) < total_land_cells and frontier:
        # Bias slightly toward center to keep continent compact
        if rng.random() < 0.72:
            pick_i = rng.randrange(len(frontier))
        else:
            # Prefer cells with more land neighbors for smoother coastline
            sample_indices = rng.sample(
                range(len(frontier)), min(6, len(frontier))
            )
            pick_i = max(
                sample_indices,
                key=lambda i: sum(
                    1
                    for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1))
                    if ((frontier[i] % cols + dx) + (frontier[i] // cols + dy) * cols)
                    in land
                ),
            )
        cell = frontier.pop(pick_i)
        land.add(cell)
        add_neighbors(cell)

    # If still short (tiny grid edge case), expand bounds
    if len(land) < total_land_cells:
        for y in range(rows):
            for x in range(cols):
                idx = y * cols + x
                if idx not in land:
                    land.add(idx)
                    if len(land) >= total_land_cells:
                        break
            if len(land) >= total_land_cells:
                break

    # 2. Partition `land` into `num_states` equal-sized compact regions using balanced flood-fill
    land_list = sorted(land)
    owners: Dict[int, int] = {}

    # Pick well-spaced seeds via farthest-point sampling
    seeds: List[int] = [rng.choice(land_list)]
    while len(seeds) < num_states:
        best_cell = max(
            (c for c in land_list if c not in seeds),
            key=lambda c: min(
                (c % cols - s % cols) ** 2 + (c // cols - s // cols) ** 2
                for s in seeds
            ),
        )
        seeds.append(best_cell)

    state_queues: List[List[int]] = []
    for sid, s_cell in enumerate(seeds):
        owners[s_cell] = sid
        state_queues.append([s_cell])

    # Round-robin multi-source expansion until all cells assigned, keeping sizes balanced
    counts = [1] * num_states
    unassigned = set(land_list) - set(seeds)

    def land_neighbors(idx: int) -> List[int]:
        x, y = idx % cols, idx // cols
        res = []
        for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
            nx, ny = x + dx, y + dy
            if 0 <= nx < cols and 0 <= ny < rows:
                nidx = ny * cols + nx
                if nidx in land:
                    res.append(nidx)
        return res

    while unassigned:
        progressed = False
        order = list(range(num_states))
        order.sort(key=lambda s: counts[s])
        for sid in order:
            if counts[sid] >= cells_per_state:
                continue
            q = state_queues[sid]
            added = False
            while q and not added:
                cur = q[0]
                nbrs = [n for n in land_neighbors(cur) if n in unassigned]
                if nbrs:
                    pick = rng.choice(nbrs)
                    owners[pick] = sid
                    unassigned.remove(pick)
                    q.append(pick)
                    counts[sid] += 1
                    added = True
                    progressed = True
                else:
                    q.pop(0)
            if not added and unassigned:
                # Re-seed from existing territory border or unassigned cell
                border = [
                    n
                    for c, o in owners.items()
                    if o == sid
                    for n in land_neighbors(c)
                    if n in unassigned
                ]
                if border:
                    pick = rng.choice(border)
                    owners[pick] = sid
                    unassigned.remove(pick)
                    q.append(pick)
                    counts[sid] += 1
                    progressed = True
        if not progressed:
            # Assign any stranded pockets to nearest state below cap (or any state)
            for c in list(unassigned):
                cx0, cy0 = c % cols, c // cols
                target = min(
                    range(num_states),
                    key=lambda s: (
                        counts[s] >= cells_per_state,
                        min(
                            (oc % cols - cx0) ** 2 + (oc // cols - cy0) ** 2
                            for oc, oo in owners.items()
                            if oo == s
                        ),
                    ),
                )
                owners[c] = target
                unassigned.remove(c)
                counts[target] += 1

    # Build flat owner list
    owner_array = [-1] * (cols * rows)
    for idx, sid in owners.items():
        owner_array[idx] = sid

    return WorldMap(
        cols=cols,
        rows=rows,
        owners=owner_array,
        km2_per_cell=km2_per_cell,
    )
