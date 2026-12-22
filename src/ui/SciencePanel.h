#pragma once

#include "core/GameEngine.h"

#include <QLabel>
#include <QProgressBar>
#include <QSlider>
#include <QWidget>
#include <array>

namespace General {

class SciencePanel : public QWidget {
    Q_OBJECT
public:
    explicit SciencePanel(QWidget* parent = nullptr);

    void setEngine(GameEngine* engine);
    void refresh();

signals:
    void allocationChanged();

private:
    GameEngine* m_engine = nullptr;
    bool m_updating = false;

    QLabel* m_summaryLbl = nullptr;
    std::array<QLabel*, kScienceCount> m_levelLbls{};
    std::array<QProgressBar*, kScienceCount> m_bars{};
    std::array<QSlider*, kScienceCount> m_sliders{};
    std::array<QLabel*, kScienceCount> m_pctLbls{};
    std::array<QLabel*, kScienceCount> m_rateLbls{};
};

} // namespace General
