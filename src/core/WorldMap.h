#pragma once

#include <QPoint>
#include <QPointF>
#include <QVector>
#include <random>

namespace General {

class WorldMap {
public:
    WorldMap() = default;
    WorldMap(int width, int height);

    void generate(int width, int height, int nationCount, std::mt19937& rng);

    int width() const { return m_width; }
    int height() const { return m_height; }
    int cellOwner(int x, int y) const;
    void setCellOwner(int x, int y, int ownerId);
    bool isValid(int x, int y) const {
        return x >= 0 && y >= 0 && x < m_width && y < m_height;
    }

    // Returns cell counts per nation
    QVector<int> nationLandCounts(int nationCount) const;
    int countCells(int nationId) const;

    // Adjacency & visualization helpers
    bool areNeighbors(int nationA, int nationB) const;
    QVector<int> neighborsOf(int nationId) const;
    QPointF nationCentroid(int nationId) const;

    // Transfers up to `amount` border cells from loserId to winnerId,
    // staying contiguous along the shared front. Returns actual cells moved.
    int transferBorderCells(int winnerId, int loserId, int amount, std::mt19937& rng);

    // Serialization
    QVector<int> rawCells() const { return m_cells; }
    void setRawCells(int width, int height, const QVector<int>& cells);

private:
    int m_width = 0;
    int m_height = 0;
    QVector<int> m_cells; // -1 = ocean/impassable, >=0 = nationId
};

} // namespace General
