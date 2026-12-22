#include "SciencePanel.h"
#include "core/Economy.h"
#include "core/GameData.h"

#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QPushButton>
#include <QVBoxLayout>
#include <algorithm>

namespace General {

SciencePanel::SciencePanel(QWidget* parent) : QWidget(parent) {
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(10, 10, 10, 10);
    root->setSpacing(10);

    auto* topRow = new QHBoxLayout();
    m_summaryLbl = new QLabel(this);
    m_summaryLbl->setWordWrap(true);
    auto* eqBtn = new QPushButton(QStringLiteral("Equalize (100%)"), this);
    topRow->addWidget(m_summaryLbl, 1);
    topRow->addWidget(eqBtn);
    root->addLayout(topRow);

    auto* group = new QGroupBox(QStringLiteral("Research Tracks (Allocations automatically balance to 100%)"), this);
    auto* grid = new QGridLayout(group);
    grid->setHorizontalSpacing(12);
    grid->setVerticalSpacing(14);

    for (int i = 0; i < kScienceCount; ++i) {
        const auto track = static_cast<ScienceTrack>(i);
        auto* titleBox = new QVBoxLayout();
        auto* nameLbl = new QLabel(QStringLiteral("<b>%1</b>").arg(GameData::scienceTrackName(track)), group);
        auto* descLbl = new QLabel(GameData::scienceTrackDescription(track), group);
        descLbl->setObjectName(QStringLiteral("muted"));
        titleBox->addWidget(nameLbl);
        titleBox->addWidget(descLbl);
        grid->addLayout(titleBox, i, 0);

        m_levelLbls[i] = new QLabel(group);
        m_levelLbls[i]->setMinimumWidth(58);
        m_levelLbls[i]->setAlignment(Qt::AlignCenter);
        grid->addWidget(m_levelLbls[i], i, 1);

        m_bars[i] = new QProgressBar(group);
        m_bars[i]->setMinimumWidth(140);
        grid->addWidget(m_bars[i], i, 2);

        m_sliders[i] = new QSlider(Qt::Horizontal, group);
        m_sliders[i]->setRange(0, 100);
        m_sliders[i]->setMinimumWidth(130);
        grid->addWidget(m_sliders[i], i, 3);

        m_pctLbls[i] = new QLabel(group);
        m_pctLbls[i]->setMinimumWidth(42);
        m_pctLbls[i]->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
        grid->addWidget(m_pctLbls[i], i, 4);

        m_rateLbls[i] = new QLabel(group);
        m_rateLbls[i]->setObjectName(QStringLiteral("muted"));
        m_rateLbls[i]->setMinimumWidth(68);
        grid->addWidget(m_rateLbls[i], i, 5);

        connect(m_sliders[i], &QSlider::valueChanged, this, [this, i](int val) {
            if (m_updating || !m_engine) return;
            m_engine->setScienceAllocation(m_engine->playerNationId(), i, val);
            refresh();
            emit allocationChanged();
        });
    }

    root->addWidget(group);
    root->addStretch();

    connect(eqBtn, &QPushButton::clicked, this, [this]() {
        if (!m_engine) return;
        m_engine->equalizeScienceAllocation(m_engine->playerNationId());
        refresh();
        emit allocationChanged();
    });
}

void SciencePanel::setEngine(GameEngine* engine) {
    m_engine = engine;
    refresh();
}

void SciencePanel::refresh() {
    if (!m_engine) return;
    m_updating = true;

    const Nation& n = m_engine->playerNation();
    const double ptsPerTurn = Economy::sciencePointsPerTurn(n);
    m_summaryLbl->setText(QStringLiteral(
        "<b>Scientists:</b> %1  •  <b>Research Output:</b> %2 pts/year  •  <b>Total Science Level:</b> %3")
        .arg(n.scientists)
        .arg(ptsPerTurn, 0, 'f', 1)
        .arg(n.totalScienceLevel()));

    for (int i = 0; i < kScienceCount; ++i) {
        const int lvl = n.science.level[i];
        const int req = Economy::sciencePointsRequiredForNextLevel(lvl);
        const int cur = static_cast<int>(n.science.points[i]);
        const int alloc = n.science.allocation[i];
        const double rate = ptsPerTurn * (alloc / 100.0);

        m_levelLbls[i]->setText(QStringLiteral("<b>Lv %1</b>").arg(lvl));
        m_bars[i]->setRange(0, req);
        m_bars[i]->setValue(std::min(cur, req));
        m_bars[i]->setFormat(QStringLiteral("%1 / %2").arg(cur).arg(req));
        m_sliders[i]->setValue(alloc);
        m_pctLbls[i]->setText(QStringLiteral("%1%").arg(alloc));
        m_rateLbls[i]->setText(QStringLiteral("+%1/yr").arg(rate, 0, 'f', 1));
    }

    m_updating = false;
}

} // namespace General
