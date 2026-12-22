#include "EconomyPanel.h"
#include "core/Economy.h"

#include <QFormLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QScrollArea>
#include <QStyle>
#include <QVBoxLayout>
#include <algorithm>
#include <cmath>

namespace General {

EconomyPanel::EconomyPanel(QWidget* parent) : QWidget(parent) {
    auto* outer = new QVBoxLayout(this);
    outer->setContentsMargins(6, 6, 6, 6);

    auto* scroll = new QScrollArea(this);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    auto* container = new QWidget(scroll);
    auto* root = new QVBoxLayout(container);
    root->setSpacing(10);

    m_warningBanner = new QLabel(container);
    m_warningBanner->setWordWrap(true);
    root->addWidget(m_warningBanner);

    // --- Grain & Harvest Group ---
    auto* grainGroup = new QGroupBox(QStringLiteral("Grain Economy & Sowing"), container);
    auto* grainLayout = new QVBoxLayout(grainGroup);

    auto* grainStats = new QHBoxLayout();
    m_grainStockLbl = new QLabel(grainGroup);
    m_grainPriceLbl = new QLabel(grainGroup);
    m_lastHarvestLbl = new QLabel(grainGroup);
    grainStats->addWidget(m_grainStockLbl);
    grainStats->addStretch();
    grainStats->addWidget(m_grainPriceLbl);
    grainStats->addStretch();
    grainStats->addWidget(m_lastHarvestLbl);
    grainLayout->addLayout(grainStats);

    // Market trade
    auto* mktLabel = new QLabel(QStringLiteral("Grain Market Trade (− Sell surplus  /  + Buy grain)"), grainGroup);
    mktLabel->setObjectName(QStringLiteral("muted"));
    grainLayout->addWidget(mktLabel);

    auto* mktRow = new QHBoxLayout();
    m_marketSlider = new QSlider(Qt::Horizontal, grainGroup);
    m_marketSpin = new QSpinBox(grainGroup);
    m_marketSpin->setMinimumWidth(92);
    auto* sellSurplusBtn = new QPushButton(QStringLiteral("Sell Surplus"), grainGroup);
    auto* resetTradeBtn = new QPushButton(QStringLiteral("0"), grainGroup);
    resetTradeBtn->setFixedWidth(36);
    mktRow->addWidget(m_marketSlider, 1);
    mktRow->addWidget(m_marketSpin);
    mktRow->addWidget(sellSurplusBtn);
    mktRow->addWidget(resetTradeBtn);
    grainLayout->addLayout(mktRow);

    m_marketCashLbl = new QLabel(grainGroup);
    m_marketCashLbl->setObjectName(QStringLiteral("muted"));
    grainLayout->addWidget(m_marketCashLbl);

    // Sow grain
    auto* sowLabel = new QLabel(QStringLiteral("Grain to Sow (harvests next year at ×2+ yield)"), grainGroup);
    sowLabel->setObjectName(QStringLiteral("muted"));
    grainLayout->addWidget(sowLabel);

    auto* sowRow = new QHBoxLayout();
    m_sowSlider = new QSlider(Qt::Horizontal, grainGroup);
    m_sowSpin = new QSpinBox(grainGroup);
    m_sowSpin->setMinimumWidth(92);
    auto* maxSafeSowBtn = new QPushButton(QStringLiteral("Safe Max"), grainGroup);
    sowRow->addWidget(m_sowSlider, 1);
    sowRow->addWidget(m_sowSpin);
    sowRow->addWidget(maxSafeSowBtn);
    grainLayout->addLayout(sowRow);

    m_sowHintLbl = new QLabel(grainGroup);
    m_sowHintLbl->setObjectName(QStringLiteral("muted"));
    grainLayout->addWidget(m_sowHintLbl);

    root->addWidget(grainGroup);

    // --- Population & Taxes Group ---
    auto* popGroup = new QGroupBox(QStringLiteral("Population, Taxes & Recruitment"), container);
    auto* popLayout = new QVBoxLayout(popGroup);

    m_popBreakdownLbl = new QLabel(popGroup);
    popLayout->addWidget(m_popBreakdownLbl);

    auto* form = new QGridLayout();
    form->setHorizontalSpacing(12);
    form->setVerticalSpacing(8);

    form->addWidget(new QLabel(QStringLiteral("Tax Rate:"), popGroup), 0, 0);
    m_taxSlider = new QSlider(Qt::Horizontal, popGroup);
    m_taxSlider->setRange(5, 35);
    m_taxLbl = new QLabel(popGroup);
    m_taxLbl->setMinimumWidth(52);
    form->addWidget(m_taxSlider, 0, 1);
    form->addWidget(m_taxLbl, 0, 2);

    form->addWidget(new QLabel(QStringLiteral("Recruit / Disband Soldiers ($100):"), popGroup), 1, 0);
    m_soldierSpin = new QSpinBox(popGroup);
    m_soldierSpin->setSingleStep(10);
    form->addWidget(m_soldierSpin, 1, 1);
    auto* solQuick = new QHBoxLayout();
    auto* sPlus50 = new QPushButton(QStringLiteral("+50"), popGroup);
    auto* sMinus50 = new QPushButton(QStringLiteral("-50"), popGroup);
    sPlus50->setFixedWidth(48);
    sMinus50->setFixedWidth(48);
    solQuick->addWidget(sPlus50);
    solQuick->addWidget(sMinus50);
    form->addLayout(solQuick, 1, 2);

    form->addWidget(new QLabel(QStringLiteral("Recruit / Dismiss Scientists ($120):"), popGroup), 2, 0);
    m_scientistSpin = new QSpinBox(popGroup);
    m_scientistSpin->setSingleStep(5);
    form->addWidget(m_scientistSpin, 2, 1);
    auto* sciQuick = new QHBoxLayout();
    auto* scPlus20 = new QPushButton(QStringLiteral("+20"), popGroup);
    auto* scMinus20 = new QPushButton(QStringLiteral("-20"), popGroup);
    scPlus20->setFixedWidth(48);
    scMinus20->setFixedWidth(48);
    sciQuick->addWidget(scPlus20);
    sciQuick->addWidget(scMinus20);
    form->addLayout(sciQuick, 2, 2);

    popLayout->addLayout(form);
    root->addWidget(popGroup);

    // --- Annual Forecast Group ---
    auto* fcGroup = new QGroupBox(QStringLiteral("End-of-Year Budget & Harvest Forecast"), container);
    auto* fcGrid = new QGridLayout(fcGroup);
    fcGrid->setHorizontalSpacing(18);
    fcGrid->setVerticalSpacing(6);

    m_fcHarvestLbl = new QLabel(fcGroup);
    m_fcFeedLbl = new QLabel(fcGroup);
    m_fcTaxLbl = new QLabel(fcGroup);
    m_fcUpkeepLbl = new QLabel(fcGroup);
    m_fcStudyLbl = new QLabel(fcGroup);
    m_fcProjMoneyLbl = new QLabel(fcGroup);
    m_fcGrowthLbl = new QLabel(fcGroup);

    fcGrid->addWidget(new QLabel(QStringLiteral("Next Year Harvest:"), fcGroup), 0, 0);
    fcGrid->addWidget(m_fcHarvestLbl, 0, 1);
    fcGrid->addWidget(new QLabel(QStringLiteral("Food Needed / Balance:"), fcGroup), 0, 2);
    fcGrid->addWidget(m_fcFeedLbl, 0, 3);

    fcGrid->addWidget(new QLabel(QStringLiteral("Tax Revenue:"), fcGroup), 1, 0);
    fcGrid->addWidget(m_fcTaxLbl, 1, 1);
    fcGrid->addWidget(new QLabel(QStringLiteral("Army & Science Upkeep:"), fcGroup), 1, 2);
    fcGrid->addWidget(m_fcUpkeepLbl, 1, 3);

    fcGrid->addWidget(new QLabel(QStringLiteral("General Tuition:"), fcGroup), 2, 0);
    fcGrid->addWidget(m_fcStudyLbl, 2, 1);
    fcGrid->addWidget(new QLabel(QStringLiteral("Projected Population Δ:"), fcGroup), 2, 2);
    fcGrid->addWidget(m_fcGrowthLbl, 2, 3);

    fcGrid->addWidget(new QLabel(QStringLiteral("Projected Treasury:"), fcGroup), 3, 0);
    fcGrid->addWidget(m_fcProjMoneyLbl, 3, 1, 1, 3);

    root->addWidget(fcGroup);
    root->addStretch();

    scroll->setWidget(container);
    outer->addWidget(scroll);

    // Connections
    connect(m_sowSlider, &QSlider::valueChanged, this, [this](int v) {
        if (m_updating) return;
        m_updating = true;
        m_sowSpin->setValue(v);
        m_updating = false;
        syncFromInputs();
    });
    connect(m_sowSpin, QOverload<int>::of(&QSpinBox::valueChanged), this, [this](int v) {
        if (m_updating) return;
        m_updating = true;
        m_sowSlider->setValue(v);
        m_updating = false;
        syncFromInputs();
    });

    connect(m_marketSlider, &QSlider::valueChanged, this, [this](int v) {
        if (m_updating) return;
        m_updating = true;
        m_marketSpin->setValue(v);
        m_updating = false;
        syncFromInputs();
    });
    connect(m_marketSpin, QOverload<int>::of(&QSpinBox::valueChanged), this, [this](int v) {
        if (m_updating) return;
        m_updating = true;
        m_marketSlider->setValue(v);
        m_updating = false;
        syncFromInputs();
    });

    connect(m_taxSlider, &QSlider::valueChanged, this, [this](int) {
        if (m_updating) return;
        syncFromInputs();
    });
    connect(m_soldierSpin, QOverload<int>::of(&QSpinBox::valueChanged), this, [this](int) {
        if (m_updating) return;
        syncFromInputs();
    });
    connect(m_scientistSpin, QOverload<int>::of(&QSpinBox::valueChanged), this, [this](int) {
        if (m_updating) return;
        syncFromInputs();
    });

    connect(sellSurplusBtn, &QPushButton::clicked, this, [this]() {
        if (!m_engine) return;
        Nation& n = m_engine->playerNation();
        const int need = Economy::grainNeededToFeed(n);
        const int safeKeep = n.plan.grainToSow + static_cast<int>(std::ceil(need * 1.05));
        const int surplus = std::max(0, n.grain - safeKeep);
        n.plan.grainDeltaMarket = -surplus;
        refresh();
        emit planChanged();
    });

    connect(resetTradeBtn, &QPushButton::clicked, this, [this]() {
        if (!m_engine) return;
        m_engine->playerNation().plan.grainDeltaMarket = 0;
        refresh();
        emit planChanged();
    });

    connect(maxSafeSowBtn, &QPushButton::clicked, this, [this]() {
        if (!m_engine) return;
        Nation& n = m_engine->playerNation();
        const int need = Economy::grainNeededToFeed(n);
        const int avail = std::max(0, n.grain + n.plan.grainDeltaMarket - need);
        n.plan.grainToSow = std::min(avail, Economy::maxSowableGrain(n));
        refresh();
        emit planChanged();
    });

    connect(sPlus50, &QPushButton::clicked, this, [this]() {
        m_soldierSpin->setValue(m_soldierSpin->value() + 50);
    });
    connect(sMinus50, &QPushButton::clicked, this, [this]() {
        m_soldierSpin->setValue(m_soldierSpin->value() - 50);
    });
    connect(scPlus20, &QPushButton::clicked, this, [this]() {
        m_scientistSpin->setValue(m_scientistSpin->value() + 20);
    });
    connect(scMinus20, &QPushButton::clicked, this, [this]() {
        m_scientistSpin->setValue(m_scientistSpin->value() - 20);
    });
}

void EconomyPanel::setEngine(GameEngine* engine) {
    m_engine = engine;
    refresh();
}

void EconomyPanel::syncFromInputs() {
    if (!m_engine) return;
    Nation& n = m_engine->playerNation();
    n.plan.grainDeltaMarket = m_marketSpin->value();
    n.plan.grainToSow = m_sowSpin->value();
    n.plan.taxRate = m_taxSlider->value() / 100.0;
    n.plan.recruitSoldiers = m_soldierSpin->value();
    n.plan.recruitScientists = m_scientistSpin->value();
    updateForecastLabels();
    emit planChanged();
}

void EconomyPanel::refresh() {
    if (!m_engine) return;
    m_updating = true;

    const Nation& n = m_engine->playerNation();
    const double price = m_engine->grainPrice();
    const int maxBuy = std::max(0, static_cast<int>(std::floor(std::max(0.0, n.money) / std::max(1.0, price))));
    const int maxSow = Economy::maxSowableGrain(n);

    m_grainStockLbl->setText(QStringLiteral("<b>Grain Stock:</b> %1").arg(n.grain));
    m_grainPriceLbl->setText(QStringLiteral("<b>Market Price:</b> $%1 / unit").arg(price, 0, 'f', 2));
    m_lastHarvestLbl->setText(QStringLiteral("<b>Last Harvest:</b> %1").arg(static_cast<int>(n.lastHarvest)));

    m_marketSpin->setRange(-n.grain, maxBuy);
    m_marketSlider->setRange(-n.grain, maxBuy);
    m_marketSpin->setValue(std::clamp(n.plan.grainDeltaMarket, -n.grain, maxBuy));
    m_marketSlider->setValue(m_marketSpin->value());

    const int availForSow = std::max(0, n.grain + m_marketSpin->value());
    const int sowUpper = std::min(maxSow, availForSow);
    m_sowSpin->setRange(0, sowUpper);
    m_sowSlider->setRange(0, sowUpper);
    m_sowSpin->setValue(std::clamp(n.plan.grainToSow, 0, sowUpper));
    m_sowSlider->setValue(m_sowSpin->value());

    m_taxSlider->setValue(static_cast<int>(std::round(n.plan.taxRate * 100.0)));

    const int maxRecruit = std::max(0, n.citizens - 50);
    m_soldierSpin->setRange(-n.soldiers, maxRecruit);
    m_soldierSpin->setValue(std::clamp(n.plan.recruitSoldiers, -n.soldiers, maxRecruit));
    m_scientistSpin->setRange(-n.scientists, maxRecruit);
    m_scientistSpin->setValue(std::clamp(n.plan.recruitScientists, -n.scientists, maxRecruit));

    m_updating = false;
    updateForecastLabels();
}

void EconomyPanel::updateForecastLabels() {
    if (!m_engine) return;
    const Nation& n = m_engine->playerNation();
    const double price = m_engine->grainPrice();
    const Forecast f = Economy::computeForecast(n, price);

    m_taxLbl->setText(QStringLiteral("%1%").arg(static_cast<int>(std::round(n.plan.taxRate * 100.0))));

    const int trade = n.plan.grainDeltaMarket;
    if (trade == 0) {
        m_marketCashLbl->setText(QStringLiteral("No market trade scheduled."));
    } else if (trade < 0) {
        m_marketCashLbl->setText(QStringLiteral("Selling %1 grain → <b>+$%2</b>")
            .arg(-trade).arg(static_cast<int>(std::round(-trade * price))));
    } else {
        m_marketCashLbl->setText(QStringLiteral("Buying %1 grain → <b>-$%2</b>")
            .arg(trade).arg(static_cast<int>(std::round(trade * price))));
    }

    m_sowHintLbl->setText(QStringLiteral("Max sowable capacity: %1 (limited by land & peasants) • Yield multiplier: ×%2")
        .arg(f.maxSowable)
        .arg(Economy::harvestYieldMultiplier(n, 1.0), 0, 'f', 2));

    m_popBreakdownLbl->setText(QStringLiteral(
        "<b>Citizens:</b> %1  •  <b>Scientists:</b> %2  •  <b>Soldiers:</b> %3  •  <b>Capacity:</b> %4 / %5")
        .arg(n.citizens).arg(n.scientists).arg(n.soldiers)
        .arg(n.totalPopulation()).arg(f.populationCap));

    m_fcHarvestLbl->setText(QStringLiteral("~%1 grain").arg(static_cast<int>(std::round(f.expectedHarvest))));
    m_fcFeedLbl->setText(QStringLiteral("%1 / %2%3 surplus")
        .arg(f.grainNeededToFeed)
        .arg(f.expectedGrainSurplus >= 0 ? QStringLiteral("+") : QString())
        .arg(f.expectedGrainSurplus));
    m_fcTaxLbl->setText(QStringLiteral("+$%1").arg(static_cast<int>(std::round(f.expectedTaxIncome))));
    m_fcUpkeepLbl->setText(QStringLiteral("-$%1").arg(static_cast<int>(std::round(f.expectedUpkeep))));
    m_fcStudyLbl->setText(QStringLiteral("-$%1").arg(static_cast<int>(std::round(f.expectedStudyCost))));
    m_fcGrowthLbl->setText(QStringLiteral("%1%2").arg(f.projectedGrowth >= 0 ? QStringLiteral("+") : QString()).arg(f.projectedGrowth));
    m_fcProjMoneyLbl->setText(QStringLiteral("<b>$%1</b> (recruitment: %2$%3)")
        .arg(static_cast<int>(std::round(f.projectedMoney)))
        .arg(f.expectedRecruitCost >= 0 ? QStringLiteral("-") : QStringLiteral("+"))
        .arg(static_cast<int>(std::round(std::abs(f.expectedRecruitCost)))));

    if (f.famineWarning && f.bankruptcyWarning) {
        m_warningBanner->setObjectName(QStringLiteral("warningBanner"));
        m_warningBanner->setText(QStringLiteral("⚠ FAMINE & DEFICIT WARNING: Short %1 grain and projected treasury is $%2!")
            .arg(-f.expectedGrainSurplus).arg(static_cast<int>(f.projectedMoney)));
    } else if (f.famineWarning) {
        m_warningBanner->setObjectName(QStringLiteral("warningBanner"));
        m_warningBanner->setText(QStringLiteral("⚠ FAMINE WARNING: Reduce sowing or buy at least %1 grain to feed your people.")
            .arg(-f.expectedGrainSurplus));
    } else if (f.bankruptcyWarning) {
        m_warningBanner->setObjectName(QStringLiteral("warningBanner"));
        m_warningBanner->setText(QStringLiteral("⚠ DEFICIT WARNING: Projected treasury is $%1. Sell surplus grain or reduce upkeep.")
            .arg(static_cast<int>(f.projectedMoney)));
    } else {
        m_warningBanner->setObjectName(QStringLiteral("okBanner"));
        m_warningBanner->setText(QStringLiteral("✓ Economy looks healthy: +%1 grain reserve and $%2 projected treasury.")
            .arg(f.expectedGrainSurplus).arg(static_cast<int>(f.projectedMoney)));
    }
    m_warningBanner->style()->unpolish(m_warningBanner);
    m_warningBanner->style()->polish(m_warningBanner);
}

} // namespace General
