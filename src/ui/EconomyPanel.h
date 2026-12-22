#pragma once

#include "core/GameEngine.h"

#include <QLabel>
#include <QPushButton>
#include <QSlider>
#include <QSpinBox>
#include <QWidget>

namespace General {

class EconomyPanel : public QWidget {
    Q_OBJECT
public:
    explicit EconomyPanel(QWidget* parent = nullptr);

    void setEngine(GameEngine* engine);
    void refresh();

signals:
    void planChanged();

private:
    void syncFromInputs();
    void updateForecastLabels();

    GameEngine* m_engine = nullptr;
    bool m_updating = false;

    QLabel* m_warningBanner = nullptr;
    QLabel* m_grainStockLbl = nullptr;
    QLabel* m_grainPriceLbl = nullptr;
    QLabel* m_lastHarvestLbl = nullptr;

    QSpinBox* m_sowSpin = nullptr;
    QSlider* m_sowSlider = nullptr;
    QLabel* m_sowHintLbl = nullptr;

    QSpinBox* m_marketSpin = nullptr;
    QSlider* m_marketSlider = nullptr;
    QLabel* m_marketCashLbl = nullptr;

    QSlider* m_taxSlider = nullptr;
    QLabel* m_taxLbl = nullptr;

    QSpinBox* m_soldierSpin = nullptr;
    QSpinBox* m_scientistSpin = nullptr;
    QLabel* m_popBreakdownLbl = nullptr;

    QLabel* m_fcHarvestLbl = nullptr;
    QLabel* m_fcFeedLbl = nullptr;
    QLabel* m_fcTaxLbl = nullptr;
    QLabel* m_fcUpkeepLbl = nullptr;
    QLabel* m_fcStudyLbl = nullptr;
    QLabel* m_fcProjMoneyLbl = nullptr;
    QLabel* m_fcGrowthLbl = nullptr;
};

} // namespace General
