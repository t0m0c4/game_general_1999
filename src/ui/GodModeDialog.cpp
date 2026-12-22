#include "GodModeDialog.h"

#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

namespace General {

GodModeDialog::GodModeDialog(GameEngine* engine, QWidget* parent)
    : QDialog(parent), m_engine(engine) {

    setWindowTitle(QStringLiteral("Command Console"));
    setMinimumWidth(460);

    auto* root = new QVBoxLayout(this);

    auto* banner = new QLabel(QStringLiteral("<b>Hidden God Mode Active</b> — changes apply immediately."), this);
    banner->setObjectName(QStringLiteral("warningBanner"));
    root->addWidget(banner);

    // Invincibility toggle
    m_invincibleChk = new QCheckBox(QStringLiteral("Invincibility (0 casualties, no famine, no desertion, always win battles)"), this);
    m_invincibleChk->setChecked(m_engine->playerNation().godInvincible);
    root->addWidget(m_invincibleChk);

    // Resources & Population
    auto* resGroup = new QGroupBox(QStringLiteral("Treasury, Grain & Forces"), this);
    auto* grid = new QGridLayout(resGroup);

    auto* addCashBtn = new QPushButton(QStringLiteral("+$50,000 Treasury"), resGroup);
    auto* addGrainBtn = new QPushButton(QStringLiteral("+5,000 Grain"), resGroup);
    auto* addSolBtn = new QPushButton(QStringLiteral("+1,000 Soldiers"), resGroup);
    auto* addSciBtn = new QPushButton(QStringLiteral("+200 Scientists"), resGroup);
    auto* addCitBtn = new QPushButton(QStringLiteral("+1,000 Citizens"), resGroup);
    auto* boostSciBtn = new QPushButton(QStringLiteral("+3 Levels All Science"), resGroup);

    grid->addWidget(addCashBtn, 0, 0);
    grid->addWidget(addGrainBtn, 0, 1);
    grid->addWidget(addSolBtn, 1, 0);
    grid->addWidget(addSciBtn, 1, 1);
    grid->addWidget(addCitBtn, 2, 0);
    grid->addWidget(boostSciBtn, 2, 1);
    root->addWidget(resGroup);

    // Generals
    auto* genGroup = new QGroupBox(QStringLiteral("Generals"), this);
    auto* genRow = new QHBoxLayout(genGroup);
    auto* spawnBtn = new QPushButton(QStringLiteral("Spawn Legend General (99/99/99)"), genGroup);
    auto* moraleBtn = new QPushButton(QStringLiteral("Restore All Morale 100%"), genGroup);
    genRow->addWidget(spawnBtn);
    genRow->addWidget(moraleBtn);
    root->addWidget(genGroup);

    // Rivals
    auto* warGroup = new QGroupBox(QStringLiteral("World Control"), this);
    auto* warLay = new QVBoxLayout(warGroup);
    auto* targetRow = new QHBoxLayout();
    m_targetCombo = new QComboBox(warGroup);
    auto* weakenBtn = new QPushButton(QStringLiteral("Weaken Rival"), warGroup);
    auto* annexBtn = new QPushButton(QStringLiteral("Annex Rival"), warGroup);
    annexBtn->setObjectName(QStringLiteral("dangerButton"));
    targetRow->addWidget(m_targetCombo, 1);
    targetRow->addWidget(weakenBtn);
    targetRow->addWidget(annexBtn);
    warLay->addLayout(targetRow);

    auto* winAllBtn = new QPushButton(QStringLiteral("Annex All Rivals (Instant Victory)"), warGroup);
    winAllBtn->setObjectName(QStringLiteral("primaryButton"));
    warLay->addWidget(winAllBtn);
    root->addWidget(warGroup);

    auto* closeRow = new QHBoxLayout();
    closeRow->addStretch();
    auto* closeBtn = new QPushButton(QStringLiteral("Close"), this);
    closeRow->addWidget(closeBtn);
    root->addLayout(closeRow);

    populateTargets();

    connect(m_invincibleChk, &QCheckBox::toggled, this, [this](bool on) {
        m_engine->godSetInvincible(on);
        emit stateChanged();
    });

    connect(addCashBtn, &QPushButton::clicked, this, [this]() {
        m_engine->godAddResources(50000.0, 0, 0, 0, 0);
        emit stateChanged();
    });
    connect(addGrainBtn, &QPushButton::clicked, this, [this]() {
        m_engine->godAddResources(0.0, 5000, 0, 0, 0);
        emit stateChanged();
    });
    connect(addSolBtn, &QPushButton::clicked, this, [this]() {
        m_engine->godAddResources(0.0, 0, 0, 1000, 0);
        emit stateChanged();
    });
    connect(addSciBtn, &QPushButton::clicked, this, [this]() {
        m_engine->godAddResources(0.0, 0, 0, 0, 200);
        emit stateChanged();
    });
    connect(addCitBtn, &QPushButton::clicked, this, [this]() {
        m_engine->godAddResources(0.0, 0, 1000, 0, 0);
        emit stateChanged();
    });
    connect(boostSciBtn, &QPushButton::clicked, this, [this]() {
        m_engine->godBoostScience(3);
        emit stateChanged();
    });
    connect(spawnBtn, &QPushButton::clicked, this, [this]() {
        m_engine->godSpawnLegendGeneral();
        emit stateChanged();
    });
    connect(moraleBtn, &QPushButton::clicked, this, [this]() {
        m_engine->godRestoreMorale();
        emit stateChanged();
    });
    connect(weakenBtn, &QPushButton::clicked, this, [this]() {
        if (m_targetCombo->count() == 0) return;
        m_engine->godWeakenNation(m_targetCombo->currentData().toInt());
        emit stateChanged();
    });
    connect(annexBtn, &QPushButton::clicked, this, [this]() {
        if (m_targetCombo->count() == 0) return;
        m_engine->godAnnexNation(m_targetCombo->currentData().toInt());
        populateTargets();
        emit stateChanged();
    });
    connect(winAllBtn, &QPushButton::clicked, this, [this]() {
        m_engine->godAnnexAllRivals();
        populateTargets();
        emit stateChanged();
    });
    connect(closeBtn, &QPushButton::clicked, this, &QDialog::accept);
}

void GodModeDialog::populateTargets() {
    m_targetCombo->clear();
    const int pid = m_engine->playerNationId();
    for (const auto& n : m_engine->nations()) {
        if (n.id != pid && n.alive) {
            m_targetCombo->addItem(QStringLiteral("%1 (%2 L, %3 ⚔)").arg(n.name).arg(n.land).arg(n.soldiers), n.id);
        }
    }
}

} // namespace General
