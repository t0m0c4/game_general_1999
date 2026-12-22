#include "NewGameDialog.h"
#include "core/GameData.h"

#include <QColorDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QVBoxLayout>

namespace General {

NewGameDialog::NewGameDialog(QWidget* parent) : QDialog(parent) {
    setWindowTitle(QStringLiteral("New Campaign — The General"));
    setMinimumWidth(380);

    auto* root = new QVBoxLayout(this);
    auto* form = new QFormLayout();
    form->setSpacing(10);

    m_nameEdit = new QLineEdit(QStringLiteral("Republic"), this);
    form->addRow(QStringLiteral("Your Nation Name:"), m_nameEdit);

    auto* colorRow = new QHBoxLayout();
    m_colorBtn = new QPushButton(QStringLiteral("Pick Color"), this);
    auto updateColorBtn = [this]() {
        m_colorBtn->setStyleSheet(QStringLiteral("background-color: %1; color: #ffffff; border-radius: 5px; padding: 5px 14px;")
            .arg(m_color.name()));
    };
    updateColorBtn();
    colorRow->addWidget(m_colorBtn);
    colorRow->addStretch();
    form->addRow(QStringLiteral("Banner Color:"), colorRow);

    m_nationCountSpin = new QSpinBox(this);
    m_nationCountSpin->setRange(kMinNations, kMaxNations);
    m_nationCountSpin->setValue(8);
    form->addRow(QStringLiteral("Number of Nations:"), m_nationCountSpin);

    m_difficultyCombo = new QComboBox(this);
    m_difficultyCombo->addItem(QStringLiteral("Normal (Forgiving AI)"), static_cast<int>(Difficulty::Normal));
    m_difficultyCombo->addItem(QStringLiteral("Classic Tough (Fair Strong AI)"), static_cast<int>(Difficulty::Classic));
    m_difficultyCombo->addItem(QStringLiteral("Grandmaster (Aggressive AI)"), static_cast<int>(Difficulty::Grandmaster));
    m_difficultyCombo->setCurrentIndex(1);
    form->addRow(QStringLiteral("AI Difficulty:"), m_difficultyCombo);

    m_mapSizeCombo = new QComboBox(this);
    m_mapSizeCombo->addItem(QStringLiteral("Compact (36 × 22)"), 0);
    m_mapSizeCombo->addItem(QStringLiteral("Standard (44 × 28)"), 1);
    m_mapSizeCombo->addItem(QStringLiteral("Large (56 × 34)"), 2);
    m_mapSizeCombo->setCurrentIndex(1);
    form->addRow(QStringLiteral("Map Size:"), m_mapSizeCombo);

    m_seedSpin = new QSpinBox(this);
    m_seedSpin->setRange(0, 999999999);
    m_seedSpin->setValue(0);
    m_seedSpin->setSpecialValueText(QStringLiteral("Random"));
    form->addRow(QStringLiteral("Map Seed:"), m_seedSpin);

    root->addLayout(form);

    auto* note = new QLabel(QStringLiteral("All nations begin with equal territory, population, grain, treasury, and one general — true to classic <i>The General</i>."), this);
    note->setObjectName(QStringLiteral("muted"));
    note->setWordWrap(true);
    root->addWidget(note);

    auto* btns = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    btns->button(QDialogButtonBox::Ok)->setText(QStringLiteral("Start Campaign"));
    btns->button(QDialogButtonBox::Ok)->setObjectName(QStringLiteral("primaryButton"));
    root->addWidget(btns);

    connect(m_colorBtn, &QPushButton::clicked, this, [this, updateColorBtn]() {
        const QColor picked = QColorDialog::getColor(m_color, this, QStringLiteral("Choose Nation Color"));
        if (picked.isValid()) {
            m_color = picked;
            updateColorBtn();
        }
    });
    connect(btns, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(btns, &QDialogButtonBox::rejected, this, &QDialog::reject);
}

GameConfig NewGameDialog::config() const {
    GameConfig cfg;
    cfg.playerNationName = m_nameEdit->text().trimmed().isEmpty()
                               ? QStringLiteral("Republic")
                               : m_nameEdit->text().trimmed();
    cfg.playerColor = m_color;
    cfg.nationCount = m_nationCountSpin->value();
    cfg.difficulty = static_cast<Difficulty>(m_difficultyCombo->currentData().toInt());
    switch (m_mapSizeCombo->currentData().toInt()) {
        case 0: cfg.mapWidth = 36; cfg.mapHeight = 22; break;
        case 2: cfg.mapWidth = 56; cfg.mapHeight = 34; break;
        default: cfg.mapWidth = 44; cfg.mapHeight = 28; break;
    }
    cfg.seed = static_cast<uint32_t>(m_seedSpin->value());
    return cfg;
}

} // namespace General
