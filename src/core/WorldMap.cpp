#include "WorldMap.h"

#include <algorithm>
#include <cmath>
#include <queue>
#include <set>

namespace General {

WorldMap::WorldMap(int width, int height)
    : m_width(width), m_height(height), m_cells(width * height, -1) {}

int WorldMap::cellOwner(int x, int y) const {
    if (!isValid(x, y)) return -1;
    return m_cells[y * m_width + x];
}

void WorldMap::setCellOwner(int x, int y, int ownerId) {
    if (!isValid(x, y)) return;
    m_cells[y * m_width + x] = ownerId;
}

void WorldMap::generate(int width, int height, int nationCount, std::mt19937& rng) {
    m_width = std::max(16, width);
    m_height = std::max(12, height);
    m_cells.fill(-1, m_width * m_height);

    // Generate an organic super-continent using radial noise
    const double cx = (m_width - 1) * 0.5;
    const double cy = (m_height - 1) * 0.5;
    const double rx = m_width * 0.45;
    const double ry = m_height * 0.44;
    std::uniform_real_distribution<double> phaseDist(0.0, 6.28318);
    const double p1 = phaseDist(rng);
    const double p2 = phaseDist(rng);

    QVector<QPoint> landCells;
    for (int y = 1; y < m_height - 1; ++y) {
        for (int x = 1; x < m_width - 1; ++x) {
            const double dx = (x - cx) / rx;
            const double dy = (y - cy) / ry;
            const double dist = std::sqrt(dx * dx + dy * dy);
            const double angle = std::atan2(dy, dx);
            const double wobble = 0.08 * std::sin(angle * 3.0 + p1)
                                + 0.06 * std::cos(angle * 5.0 + p2);
            if (dist <= 0.98 + wobble) {
                landCells.append(QPoint(x, y));
            }
        }
    }

    // Ensure landCells count is nicely divisible and enough for all nations
    const int minCellsNeeded = nationCount * 24;
    if (landCells.size() < minCellsNeeded) {
        landCells.clear();
        for (int y = 1; y < m_height - 1; ++y) {
            for (int x = 1; x < m_width - 1; ++x) {
                landCells.append(QPoint(x, y));
            }
        }
    }

    // Keep exact equal starting territory per nation!
    const int cellsPerNation = landCells.size() / nationCount;
    const int targetTotal = cellsPerNation * nationCount;

    // Seed points using farthest-point sampling for balanced spacing
    std::uniform_int_distribution<int> cellDist(0, landCells.size() - 1);
    QVector<QPoint> seeds;
    seeds.append(landCells[cellDist(rng)]);

    while (seeds.size() < nationCount) {
        double bestScore = -1.0;
        QPoint bestPoint = landCells[0];
        for (int attempt = 0; attempt < 180; ++attempt) {
            const QPoint candidate = landCells[cellDist(rng)];
            double minDistSq = 1e18;
            for (const QPoint& s : seeds) {
                const double dx = candidate.x() - s.x();
                const double dy = candidate.y() - s.y();
                minDistSq = std::min(minDistSq, dx * dx + dy * dy);
            }
            if (minDistSq > bestScore) {
                bestScore = minDistSq;
                bestPoint = candidate;
            }
        }
        seeds.append(bestPoint);
    }

    // Build lookup set of usable land cells
    QVector<bool> isLand(m_width * m_height, false);
    for (const QPoint& p : landCells) {
        isLand[p.y() * m_width + p.x()] = true;
    }

    // Simultaneous balanced BFS growth so every nation starts with the exact same land count
    QVector<QVector<QPoint>> frontiers(nationCount);
    QVector<int> owned(nationCount, 0);
    for (int i = 0; i < nationCount; ++i) {
        const QPoint s = seeds[i];
        setCellOwner(s.x(), s.y(), i);
        owned[i] = 1;
        frontiers[i].append(s);
    }

    static const int kDx[4] = {1, -1, 0, 0};
    static const int kDy[4] = {0, 0, 1, -1};

    int totalAssigned = nationCount;
    int stagnantRounds = 0;
    while (totalAssigned < targetTotal && stagnantRounds < 6) {
        bool progressed = false;
        QVector<int> order(nationCount);
        for (int i = 0; i < nationCount; ++i) order[i] = i;
        std::shuffle(order.begin(), order.end(), rng);

        for (int nid : order) {
            if (owned[nid] >= cellsPerNation) continue;
            // Try popping from frontier randomly for organic borders
            bool placed = false;
            while (!frontiers[nid].isEmpty() && !placed) {
                std::uniform_int_distribution<int> fdist(0, frontiers[nid].size() - 1);
                const int idx = fdist(rng);
                const QPoint p = frontiers[nid][idx];

                QVector<QPoint> openAdj;
                for (int d = 0; d < 4; ++d) {
                    const int nx = p.x() + kDx[d];
                    const int ny = p.y() + kDy[d];
                    if (isValid(nx, ny) && isLand[ny * m_width + nx] && cellOwner(nx, ny) == -1) {
                        openAdj.append(QPoint(nx, ny));
                    }
                }

                if (openAdj.isEmpty()) {
                    frontiers[nid].remove(idx);
                    continue;
                }

                std::uniform_int_distribution<int> adist(0, openAdj.size() - 1);
                const QPoint pick = openAdj[adist(rng)];
                setCellOwner(pick.x(), pick.y(), nid);
                frontiers[nid].append(pick);
                owned[nid]++;
                totalAssigned++;
                progressed = true;
                placed = true;
            }
        }

        if (!progressed) {
            // If any nation got boxed in before hitting cellsPerNation, steal from a neighbor's surplus or pick closest free cell
            for (int nid = 0; nid < nationCount; ++nid) {
                if (owned[nid] >= cellsPerNation) continue;
                const QPointF centroid = nationCentroid(nid);
                double bestD = 1e18;
                QPoint bestCell(-1, -1);
                for (const QPoint& p : landCells) {
                    if (cellOwner(p.x(), p.y()) != -1) continue;
                    const double dx = p.x() - centroid.x();
                    const double dy = p.y() - centroid.y();
                    const double d = dx * dx + dy * dy;
                    if (d < bestD) {
                        bestD = d;
                        bestCell = p;
                    }
                }
                if (bestCell.x() >= 0) {
                    setCellOwner(bestCell.x(), bestCell.y(), nid);
                    frontiers[nid].append(bestCell);
                    owned[nid]++;
                    totalAssigned++;
                    progressed = true;
                }
            }
            if (!progressed) break;
            stagnantRounds++;
        } else {
            stagnantRounds = 0;
        }
    }

    // Remove isolated unassigned land holes if any remain by leaving them ocean
    // and ensure equal counts by trimming any nation above minCount
    const auto counts = nationLandCounts(nationCount);
    int minCount = cellsPerNation;
    for (int c : counts) minCount = std::min(minCount, c);

    for (int nid = 0; nid < nationCount; ++nid) {
        int excess = countCells(nid) - minCount;
        while (excess > 0) {
            bool trimmed = false;
            for (int y = 0; y < m_height && excess > 0; ++y) {
                for (int x = 0; x < m_width && excess > 0; ++x) {
                    if (cellOwner(x, y) != nid) continue;
                    int sameNeighbors = 0;
                    for (int d = 0; d < 4; ++d) {
                        if (cellOwner(x + kDx[d], y + kDy[d]) == nid) sameNeighbors++;
                    }
                    if (sameNeighbors <= 2) {
                        setCellOwner(x, y, -1);
                        excess--;
                        trimmed = true;
                    }
                }
            }
            if (!trimmed) break;
        }
    }
}

QVector<int> WorldMap::nationLandCounts(int nationCount) const {
    QVector<int> counts(nationCount, 0);
    for (int owner : m_cells) {
        if (owner >= 0 && owner < nationCount) {
            counts[owner]++;
        }
    }
    return counts;
}

int WorldMap::countCells(int nationId) const {
    int c = 0;
    for (int owner : m_cells) {
        if (owner == nationId) ++c;
    }
    return c;
}

bool WorldMap::areNeighbors(int nationA, int nationB) const {
    if (nationA == nationB || nationA < 0 || nationB < 0) return false;
    for (int y = 0; y < m_height; ++y) {
        for (int x = 0; x < m_width; ++x) {
            if (cellOwner(x, y) != nationA) continue;
            if (x + 1 < m_width && cellOwner(x + 1, y) == nationB) return true;
            if (x - 1 >= 0 && cellOwner(x - 1, y) == nationB) return true;
            if (y + 1 < m_height && cellOwner(x, y + 1) == nationB) return true;
            if (y - 1 >= 0 && cellOwner(x, y - 1) == nationB) return true;
        }
    }
    return false;
}

QVector<int> WorldMap::neighborsOf(int nationId) const {
    std::set<int> result;
    for (int y = 0; y < m_height; ++y) {
        for (int x = 0; x < m_width; ++x) {
            if (cellOwner(x, y) != nationId) continue;
            static const int kDx[4] = {1, -1, 0, 0};
            static const int kDy[4] = {0, 0, 1, -1};
            for (int d = 0; d < 4; ++d) {
                const int other = cellOwner(x + kDx[d], y + kDy[d]);
                if (other >= 0 && other != nationId) {
                    result.insert(other);
                }
            }
        }
    }
    return QVector<int>(result.begin(), result.end());
}

QPointF WorldMap::nationCentroid(int nationId) const {
    double sx = 0.0;
    double sy = 0.0;
    int count = 0;
    for (int y = 0; y < m_height; ++y) {
        for (int x = 0; x < m_width; ++x) {
            if (cellOwner(x, y) == nationId) {
                sx += x + 0.5;
                sy += y + 0.5;
                ++count;
            }
        }
    }
    if (count == 0) return QPointF(m_width * 0.5, m_height * 0.5);
    return QPointF(sx / count, sy / count);
}

int WorldMap::transferBorderCells(int winnerId, int loserId, int amount, std::mt19937& rng) {
    if (amount <= 0 || winnerId < 0 || loserId < 0 || winnerId == loserId) return 0;

    static const int kDx[4] = {1, -1, 0, 0};
    static const int kDy[4] = {0, 0, 1, -1};

    int moved = 0;
    const QPointF winnerCenter = nationCentroid(winnerId);

    while (moved < amount) {
        // Find all loser cells touching winner
        QVector<QPoint> border;
        for (int y = 0; y < m_height; ++y) {
            for (int x = 0; x < m_width; ++x) {
                if (cellOwner(x, y) != loserId) continue;
                bool touchesWinner = false;
                for (int d = 0; d < 4; ++d) {
                    if (cellOwner(x + kDx[d], y + kDy[d]) == winnerId) {
                        touchesWinner = true;
                        break;
                    }
                }
                if (touchesWinner) border.append(QPoint(x, y));
            }
        }

        if (border.isEmpty()) {
            // Fallback: any remaining loser cell (closest to winner center)
            double bestD = 1e18;
            QPoint pick(-1, -1);
            for (int y = 0; y < m_height; ++y) {
                for (int x = 0; x < m_width; ++x) {
                    if (cellOwner(x, y) != loserId) continue;
                    const double dx = x - winnerCenter.x();
                    const double dy = y - winnerCenter.y();
                    const double d = dx * dx + dy * dy;
                    if (d < bestD) {
                        bestD = d;
                        pick = QPoint(x, y);
                    }
                }
            }
            if (pick.x() < 0) break;
            setCellOwner(pick.x(), pick.y(), winnerId);
            ++moved;
            continue;
        }

        // Prefer cells closest to winner centroid with precomputed jitter so sorting keeps strict weak ordering
        std::uniform_real_distribution<double> jitter(0.0, 2.2);
        QVector<std::pair<double, QPoint>> scored;
        scored.reserve(border.size());
        for (const QPoint& pt : border) {
            const double d = std::hypot(pt.x() - winnerCenter.x(), pt.y() - winnerCenter.y()) + jitter(rng);
            scored.append({d, pt});
        }
        std::sort(scored.begin(), scored.end(), [](const auto& a, const auto& b) {
            return a.first < b.first;
        });

        const int batch = std::min(static_cast<int>(scored.size()), amount - moved);
        for (int i = 0; i < batch; ++i) {
            setCellOwner(scored[i].second.x(), scored[i].second.y(), winnerId);
            ++moved;
        }
    }

    return moved;
}

void WorldMap::setRawCells(int width, int height, const QVector<int>& cells) {
    m_width = width;
    m_height = height;
    m_cells = cells;
}

} // namespace General
