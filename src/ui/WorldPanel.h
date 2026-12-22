#pragma once

#include "ChartWidget.h"
#include "Theme.h"
#include "core/GameEngine.h"

#include <QComboBox>
#include <QTableWidget>
#include <QWidget>

namespace General {

class WorldPanel : public QWidget {
    Q_OBJECT
public:
    explicit WorldPanel(QWidget* parent = nullptr);

    void setEngine(const GameEngine* engine);
    void setThemeMode(Theme::Mode mode);
    void refresh();

signals:
    void nationSelected(int nationId);

private:
    const GameEngine* m_engine = nullptr;
    QTableWidget* m_table = nullptr;
    QComboBox* m_metricCombo = nullptr;
    ChartWidget* m_chart = nullptr;
};

} // namespace General
