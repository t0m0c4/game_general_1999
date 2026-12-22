#include "ChartWidget.h"

#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <algorithm>
#include <cmath>

namespace General {

ChartWidget::ChartWidget(QWidget* parent) : QWidget(parent) {
    setMouseTracking(true);
    setMinimumHeight(240);
}

void ChartWidget::setEngine(const GameEngine* engine) {
    m_engine = engine;
    update();
}

void ChartWidget::setMetric(ChartMetric metric) {
    m_metric = metric;
    update();
}

void ChartWidget::setThemeMode(Theme::Mode mode) {
    m_themeMode = mode;
    update();
}

void ChartWidget::refresh() {
    update();
}

void ChartWidget::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);

    const QColor bg = Theme::chartBackground(m_themeMode);
    const QColor grid = Theme::chartGridColor(m_themeMode);
    const QColor txt = Theme::chartTextColor(m_themeMode);
    p.fillRect(rect(), bg);

    if (!m_engine) return;
    const auto& nations = m_engine->nations();
    const auto& gpHist = m_engine->grainPriceHistory();
    const int nPoints = gpHist.size();
    if (nPoints == 0) return;

    const int leftPad = 64;
    const int rightPad = 148;
    const int topPad = 24;
    const int bottomPad = 34;
    const QRectF plot(leftPad, topPad, std::max(40, width() - leftPad - rightPad), std::max(40, height() - topPad - bottomPad));

    // Determine Y range
    double minVal = 0.0;
    double maxVal = 10.0;
    auto valueAt = [&](int nid, int idx) -> double {
        if (m_metric == ChartMetric::GrainPrice) return gpHist[idx];
        const auto& nh = m_engine->nationHistory(nid);
        if (idx >= nh.size()) return 0.0;
        const auto& hp = nh[idx];
        switch (m_metric) {
            case ChartMetric::Land:       return hp.land;
            case ChartMetric::Population: return hp.population;
            case ChartMetric::Soldiers:   return hp.soldiers;
            case ChartMetric::Money:      return hp.money;
            case ChartMetric::Science:    return hp.scienceTotal;
            case ChartMetric::GrainPrice: return gpHist[idx];
        }
        return 0.0;
    };

    if (m_metric == ChartMetric::GrainPrice) {
        minVal = 2.0;
        maxVal = 18.0;
    } else {
        minVal = 0.0;
        maxVal = 10.0;
        for (int i = 0; i < nations.size(); ++i) {
            for (int t = 0; t < nPoints; ++t) {
                const double v = valueAt(i, t);
                if (v < minVal) minVal = v;
                if (v > maxVal) maxVal = v;
            }
        }
        maxVal *= 1.12;
        if (minVal < 0.0) minVal *= 1.12;
    }
    if (std::abs(maxVal - minVal) < 1e-6) maxVal = minVal + 10.0;

    // Draw grid lines
    QFont axisFont = font();
    axisFont.setPointSizeF(8.0);
    p.setFont(axisFont);

    const int hSteps = 5;
    for (int i = 0; i <= hSteps; ++i) {
        const double frac = static_cast<double>(i) / hSteps;
        const double y = plot.bottom() - frac * plot.height();
        const double val = minVal + frac * (maxVal - minVal);
        p.setPen(QPen(grid, 1));
        p.drawLine(QPointF(plot.left(), y), QPointF(plot.right(), y));
        p.setPen(txt);
        const QString lbl = (m_metric == ChartMetric::GrainPrice)
                                ? QStringLiteral("$%1").arg(val, 0, 'f', 1)
                                : QString::number(static_cast<int>(std::round(val)));
        p.drawText(QRectF(4, y - 9, leftPad - 10, 18), Qt::AlignRight | Qt::AlignVCenter, lbl);
    }

    // X-axis labels
    const int xStep = std::max(1, nPoints / 8);
    for (int t = 0; t < nPoints; t += xStep) {
        const double x = (nPoints == 1) ? plot.left() : plot.left() + (plot.width() * t) / (nPoints - 1);
        p.setPen(QPen(grid, 1, Qt::DotLine));
        p.drawLine(QPointF(x, plot.top()), QPointF(x, plot.bottom()));
        p.setPen(txt);
        p.drawText(QRectF(x - 24, plot.bottom() + 6, 48, 18), Qt::AlignCenter, QString::number(kStartingYear + 1 + t));
    }

    // Plot border
    p.setPen(QPen(grid.lighter(125), 1.2));
    p.drawRect(plot);

    auto toScreen = [&](int t, double val) -> QPointF {
        const double x = (nPoints == 1) ? plot.left() + plot.width() * 0.5
                                        : plot.left() + (plot.width() * t) / (nPoints - 1);
        const double y = plot.bottom() - ((val - minVal) / (maxVal - minVal)) * plot.height();
        return QPointF(x, y);
    };

    // Draw series lines
    if (m_metric == ChartMetric::GrainPrice) {
        QPainterPath path;
        for (int t = 0; t < nPoints; ++t) {
            const QPointF pt = toScreen(t, gpHist[t]);
            if (t == 0) path.moveTo(pt); else path.lineTo(pt);
        }
        p.setPen(QPen(QColor(238, 186, 62), 2.8, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.drawPath(path);

        // Legend
        p.setPen(txt);
        p.drawText(QRectF(plot.right() + 12, plot.top(), 130, 20), Qt::AlignLeft | Qt::AlignVCenter,
                   QStringLiteral("Grain Price ($/unit)"));
    } else {
        for (int i = 0; i < nations.size(); ++i) {
            const auto& n = nations[i];
            QPainterPath path;
            for (int t = 0; t < nPoints; ++t) {
                const QPointF pt = toScreen(t, valueAt(i, t));
                if (t == 0) path.moveTo(pt); else path.lineTo(pt);
            }
            p.setPen(QPen(n.color, n.isHuman ? 3.2 : 1.9, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
            p.drawPath(path);
        }

        // Right-side legend
        double ly = plot.top();
        for (int i = 0; i < nations.size(); ++i) {
            const auto& n = nations[i];
            if (ly + 18 > height() - 8) break;
            p.fillRect(QRectF(plot.right() + 12, ly + 4, 10, 10), n.color);
            p.setPen(n.isHuman ? QColor(255, 224, 118) : txt);
            const double latest = valueAt(i, nPoints - 1);
            p.drawText(QRectF(plot.right() + 26, ly, 118, 18), Qt::AlignLeft | Qt::AlignVCenter,
                       QStringLiteral("%1 (%2)").arg(n.name.left(9)).arg(static_cast<int>(latest)));
            ly += 19;
        }
    }

    // Hover crosshair
    if (m_hoverTurnIdx >= 0 && m_hoverTurnIdx < nPoints) {
        const double x = toScreen(m_hoverTurnIdx, minVal).x();
        p.setPen(QPen(QColor(255, 255, 255, 110), 1, Qt::DashLine));
        p.drawLine(QPointF(x, plot.top()), QPointF(x, plot.bottom()));
        p.setPen(txt);
        p.drawText(QRectF(x - 32, 4, 64, 16), Qt::AlignCenter,
                   QStringLiteral("Yr %1").arg(kStartingYear + 1 + m_hoverTurnIdx));
    }
}

void ChartWidget::mouseMoveEvent(QMouseEvent* event) {
    if (!m_engine) return;
    const int nPoints = m_engine->grainPriceHistory().size();
    if (nPoints <= 1) return;
    const int leftPad = 64;
    const int rightPad = 148;
    const double plotW = std::max(40, width() - leftPad - rightPad);
    const double rel = (event->pos().x() - leftPad) / plotW;
    if (rel >= 0.0 && rel <= 1.0) {
        m_hoverTurnIdx = std::clamp(static_cast<int>(std::round(rel * (nPoints - 1))), 0, nPoints - 1);
    } else {
        m_hoverTurnIdx = -1;
    }
    update();
}

void ChartWidget::leaveEvent(QEvent*) {
    m_hoverTurnIdx = -1;
    update();
}

} // namespace General
