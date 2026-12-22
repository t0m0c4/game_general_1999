#pragma once

#include "Theme.h"
#include "core/GameEngine.h"

#include <QWidget>

namespace General {

enum class ChartMetric : int {
    Land = 0,
    Population = 1,
    Soldiers = 2,
    Money = 3,
    Science = 4,
    GrainPrice = 5
};

class ChartWidget : public QWidget {
    Q_OBJECT
public:
    explicit ChartWidget(QWidget* parent = nullptr);

    void setEngine(const GameEngine* engine);
    void setMetric(ChartMetric metric);
    void setThemeMode(Theme::Mode mode);
    void refresh();

protected:
    void paintEvent(QPaintEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void leaveEvent(QEvent* event) override;

private:
    const GameEngine* m_engine = nullptr;
    ChartMetric m_metric = ChartMetric::Land;
    Theme::Mode m_themeMode = Theme::Mode::Dark;
    int m_hoverTurnIdx = -1;
};

} // namespace General
