#include "MapWidget.h"

#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QToolTip>
#include <cmath>

namespace General {

MapWidget::MapWidget(QWidget* parent) : QWidget(parent) {
    setMouseTracking(true);
    setMinimumSize(460, 300);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
}

void MapWidget::setEngine(const GameEngine* engine) {
    m_engine = engine;
    update();
}

void MapWidget::setSelectedNation(int nationId) {
    m_selectedNationId = nationId;
    update();
}

void MapWidget::setThemeMode(Theme::Mode mode) {
    m_themeMode = mode;
    update();
}

void MapWidget::setShowArrows(bool show) {
    m_showArrows = show;
    update();
}

void MapWidget::refresh() {
    update();
}

QRectF MapWidget::computeMapRect() const {
    if (!m_engine) return rect().adjusted(8, 8, -8, -8);
    const int mw = m_engine->map().width();
    const int mh = m_engine->map().height();
    if (mw <= 0 || mh <= 0) return rect();

    const QRectF avail = rect().adjusted(10, 10, -10, -10);
    const double cellSize = std::min(avail.width() / mw, avail.height() / mh);
    const double w = cellSize * mw;
    const double h = cellSize * mh;
    return QRectF(avail.center().x() - w * 0.5, avail.center().y() - h * 0.5, w, h);
}

int MapWidget::nationAtPoint(const QPoint& pos) const {
    if (!m_engine) return -1;
    const QRectF mapRect = computeMapRect();
    if (!mapRect.contains(pos)) return -1;
    const auto& map = m_engine->map();
    const int x = static_cast<int>((pos.x() - mapRect.left()) / mapRect.width() * map.width());
    const int y = static_cast<int>((pos.y() - mapRect.top()) / mapRect.height() * map.height());
    return map.cellOwner(x, y);
}

void MapWidget::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);

    // Background ocean panel
    const QColor ocean = Theme::mapOceanColor(m_themeMode);
    p.fillRect(rect(), ocean);

    // Subtle ocean latitude/longitude grid
    const QColor gridCol = (m_themeMode == Theme::Mode::Dark) ? QColor(255, 255, 255, 10) : QColor(20, 45, 80, 16);
    p.setPen(QPen(gridCol, 1));
    for (int x = 0; x < width(); x += 40) p.drawLine(x, 0, x, height());
    for (int y = 0; y < height(); y += 40) p.drawLine(0, y, width(), y);

    if (!m_engine) return;
    const auto& map = m_engine->map();
    const auto& nations = m_engine->nations();
    const int mw = map.width();
    const int mh = map.height();
    const QRectF mapRect = computeMapRect();
    const double cw = mapRect.width() / mw;
    const double ch = mapRect.height() / mh;

    const QColor borderCol = Theme::mapBorderColor(m_themeMode);

    // 1. Draw territory cells with subtle shading
    for (int y = 0; y < mh; ++y) {
        for (int x = 0; x < mw; ++x) {
            const int owner = map.cellOwner(x, y);
            if (owner < 0 || owner >= nations.size()) continue;

            QColor fill = nations[owner].color;
            // Subtle checkerboard texture for classic tactical map depth
            if (((x + y) & 1) == 0) fill = fill.darker(108);
            if (owner == m_hoveredNationId) fill = fill.lighter(118);
            else if (owner == m_selectedNationId) fill = fill.lighter(108);

            const QRectF cellRect(mapRect.left() + x * cw, mapRect.top() + y * ch, cw + 0.6, ch + 0.6);
            p.fillRect(cellRect, fill);
        }
    }

    // 2. Draw crisp international & coastal borders
    p.setPen(QPen(borderCol, 1.8));
    for (int y = 0; y < mh; ++y) {
        for (int x = 0; x < mw; ++x) {
            const int owner = map.cellOwner(x, y);
            if (owner < 0) continue;

            const double lx = mapRect.left() + x * cw;
            const double ty = mapRect.top() + y * ch;
            const double rx = lx + cw;
            const double by = ty + ch;

            if (map.cellOwner(x, y - 1) != owner) p.drawLine(QPointF(lx, ty), QPointF(rx, ty));
            if (map.cellOwner(x, y + 1) != owner) p.drawLine(QPointF(lx, by), QPointF(rx, by));
            if (map.cellOwner(x - 1, y) != owner) p.drawLine(QPointF(lx, ty), QPointF(lx, by));
            if (map.cellOwner(x + 1, y) != owner) p.drawLine(QPointF(rx, ty), QPointF(rx, by));
        }
    }

    // 3. Highlight selected nation outline strongly
    if (m_selectedNationId >= 0 && m_selectedNationId < nations.size() && nations[m_selectedNationId].alive) {
        p.setPen(QPen(QColor(255, 245, 180), 2.8));
        for (int y = 0; y < mh; ++y) {
            for (int x = 0; x < mw; ++x) {
                if (map.cellOwner(x, y) != m_selectedNationId) continue;
                const double lx = mapRect.left() + x * cw;
                const double ty = mapRect.top() + y * ch;
                const double rx = lx + cw;
                const double by = ty + ch;
                if (map.cellOwner(x, y - 1) != m_selectedNationId) p.drawLine(QPointF(lx, ty), QPointF(rx, ty));
                if (map.cellOwner(x, y + 1) != m_selectedNationId) p.drawLine(QPointF(lx, by), QPointF(rx, by));
                if (map.cellOwner(x - 1, y) != m_selectedNationId) p.drawLine(QPointF(lx, ty), QPointF(lx, by));
                if (map.cellOwner(x + 1, y) != m_selectedNationId) p.drawLine(QPointF(rx, ty), QPointF(rx, by));
            }
        }
    }

    // 4. Draw planned player attack arrows (dashed amber) and last-turn battle arrows
    auto drawArrow = [&](int fromId, int toId, const QColor& color, Qt::PenStyle style, double widthPx) {
        if (fromId < 0 || toId < 0 || fromId >= nations.size() || toId >= nations.size()) return;
        const QPointF c1 = map.nationCentroid(fromId);
        const QPointF c2 = map.nationCentroid(toId);
        const QPointF p1(mapRect.left() + c1.x() * cw, mapRect.top() + c1.y() * ch);
        const QPointF p2(mapRect.left() + c2.x() * cw, mapRect.top() + c2.y() * ch);
        const QPointF vec = p2 - p1;
        const double len = std::hypot(vec.x(), vec.y());
        if (len < 12.0) return;

        const QPointF unit = vec / len;
        const QPointF start = p1 + unit * 16.0;
        const QPointF end = p2 - unit * 16.0;

        QPen pen(color, widthPx, style, Qt::RoundCap);
        p.setPen(pen);
        p.drawLine(start, end);

        const QPointF perp(-unit.y(), unit.x());
        QPolygonF head;
        head << end
             << (end - unit * 10.0 + perp * 6.0)
             << (end - unit * 10.0 - perp * 6.0);
        p.setBrush(color);
        p.setPen(Qt::NoPen);
        p.drawPolygon(head);
    };

    if (m_showArrows) {
        // Last turn battles (subtle translucent)
        for (const auto& bv : m_engine->lastTurnBattles()) {
            const QColor c = bv.attackerWon ? QColor(255, 110, 90, 175) : QColor(210, 220, 235, 130);
            drawArrow(bv.attackerId, bv.defenderId, c, Qt::SolidLine, bv.attackerWon ? 2.6 : 1.6);
        }

        // Player committed attacks for upcoming turn
        const Nation& player = m_engine->playerNation();
        for (const auto& g : player.generals) {
            if (g.alive && g.order.type == GeneralOrderType::Attack && g.order.targetNationId >= 0) {
                drawArrow(player.id, g.order.targetNationId, QColor(255, 226, 86, 235), Qt::DashLine, 3.0);
            }
        }
    }

    // 5. Nation labels (name + troops badge)
    QFont nameFont = font();
    nameFont.setBold(true);
    nameFont.setPointSizeF(8.5);
    QFont subFont = font();
    subFont.setPointSizeF(7.2);

    for (const auto& n : nations) {
        if (!n.alive) continue;
        const QPointF cent = map.nationCentroid(n.id);
        const QPointF pt(mapRect.left() + cent.x() * cw, mapRect.top() + cent.y() * ch);

        const QString title = n.isHuman ? QStringLiteral("★ %1").arg(n.name) : n.name;
        const QString sub = QStringLiteral("%1 L • %2 ⚔").arg(n.land).arg(n.soldiers);

        p.setFont(nameFont);
        const QFontMetrics fm1(nameFont);
        p.setFont(subFont);
        const QFontMetrics fm2(subFont);
        const int bw = std::max(fm1.horizontalAdvance(title), fm2.horizontalAdvance(sub)) + 14;
        const int bh = fm1.height() + fm2.height() + 4;
        const QRectF badge(pt.x() - bw * 0.5, pt.y() - bh * 0.5, bw, bh);

        p.setBrush(n.isHuman ? QColor(12, 22, 36, 210) : QColor(12, 16, 24, 165));
        p.setPen(QPen(n.isHuman ? QColor(255, 228, 120) : QColor(255, 255, 255, 70), n.isHuman ? 1.5 : 0.9));
        p.drawRoundedRect(badge, 5, 5);

        p.setFont(nameFont);
        p.setPen(n.isHuman ? QColor(255, 238, 160) : QColor(242, 246, 252));
        p.drawText(QRectF(badge.left(), badge.top() + 2, badge.width(), fm1.height()), Qt::AlignCenter, title);

        p.setFont(subFont);
        p.setPen(QColor(198, 212, 232));
        p.drawText(QRectF(badge.left(), badge.top() + fm1.height() + 1, badge.width(), fm2.height()), Qt::AlignCenter, sub);
    }

    // Frame label
    p.setFont(subFont);
    p.setPen(m_themeMode == Theme::Mode::Dark ? QColor(160, 180, 210) : QColor(42, 58, 82));
    p.drawText(QRectF(12, height() - 22, width() - 24, 18), Qt::AlignLeft | Qt::AlignVCenter,
               QStringLiteral("Click any nation to inspect • Yellow dashed = planned attack • Solid red = last-turn conquest"));
}

void MapWidget::mouseMoveEvent(QMouseEvent* event) {
    const int nid = nationAtPoint(event->pos());
    if (nid != m_hoveredNationId) {
        m_hoveredNationId = nid;
        update();
    }
    if (m_engine && nid >= 0 && nid < m_engine->nations().size()) {
        const auto& n = m_engine->nations()[nid];
        const bool isNeighbor = m_engine->map().areNeighbors(m_engine->playerNationId(), nid);
        const QString tip = QStringLiteral(
            "<b>%1</b> %2<br/>"
            "Land: %3 | Pop: %4<br/>"
            "Army: %5 soldiers | Generals: %6<br/>"
            "Treasury: $%7 | Science Total: %8<br/>"
            "%9")
            .arg(n.name,
                 n.isHuman ? QStringLiteral("(You)") : (isNeighbor ? QStringLiteral("(Border Neighbor)") : QString()))
            .arg(n.land).arg(n.totalPopulation())
            .arg(n.soldiers).arg(n.aliveGeneralCount())
            .arg(static_cast<int>(n.money)).arg(n.totalScienceLevel())
            .arg(n.isHuman ? QString() : QStringLiteral("<i>Double-click to order an attack</i>"));
        QToolTip::showText(event->globalPosition().toPoint(), tip, this);
    } else {
        QToolTip::hideText();
    }
}

void MapWidget::mousePressEvent(QMouseEvent* event) {
    if (event->button() == Qt::LeftButton) {
        const int nid = nationAtPoint(event->pos());
        if (nid >= 0) {
            m_selectedNationId = nid;
            emit nationClicked(nid);
            update();
        }
    }
}

void MapWidget::mouseDoubleClickEvent(QMouseEvent* event) {
    if (event->button() == Qt::LeftButton) {
        const int nid = nationAtPoint(event->pos());
        if (nid >= 0) {
            emit nationDoubleClicked(nid);
        }
    }
}

void MapWidget::leaveEvent(QEvent*) {
    m_hoveredNationId = -1;
    QToolTip::hideText();
    update();
}

} // namespace General
