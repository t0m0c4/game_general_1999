#include "HireGeneralDialog.h"
#include "core/GameData.h"

#include <QFormLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QMessageBox>
#include <QPushButton>
#include <QVBoxLayout>

namespace General {

HireGeneralDialog::HireGeneralDialog(GameEngine* engine, QWidget* parent)
    : QDialog(parent), m_engine(engine) {

    setWindowTitle(QStringLiteral("Recruit General"));
    setMinimumSize(560, 360);

    auto* root = new QVBoxLayout(this);
    auto* cashLbl = new QLabel(QStringLiteral("<b>Available Treasury:</b> $%1")
        .arg(static_cast<int>(m_engine->playerNation().money)), this);
    root->addWidget(cashLbl);

    auto* tabs = new QTabWidget(this);

    // Tab 1: Academy Candidates
    auto* mktPage = new QWidget(tabs);
    auto* mktLayout = new QVBoxLayout(mktPage);
    m_marketTable = new QTableWidget(0, 6, mktPage);
    m_marketTable->setHorizontalHeaderLabels({
        QStringLiteral("Candidate"), QStringLiteral("Age"), QStringLiteral("Skill"),
        QStringLiteral("Speed"), QStringLiteral("Mind"), QStringLiteral("Cost ($)")
    });
    m_marketTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    m_marketTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_marketTable->setSelectionMode(QAbstractItemView::SingleSelection);
    m_marketTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_marketTable->verticalHeader()->setVisible(false);

    const auto& market = m_engine->playerNation().hireMarket;
    m_marketTable->setRowCount(market.size());
    for (int i = 0; i < market.size(); ++i) {
        const auto& g = market[i];
        m_marketTable->setItem(i, 0, new QTableWidgetItem(g.name));
        m_marketTable->setItem(i, 1, new QTableWidgetItem(QString::number(g.age)));
        m_marketTable->setItem(i, 2, new QTableWidgetItem(QString::number(g.skill)));
        m_marketTable->setItem(i, 3, new QTableWidgetItem(QString::number(g.speed)));
        m_marketTable->setItem(i, 4, new QTableWidgetItem(QString::number(g.intelligence)));
        m_marketTable->setItem(i, 5, new QTableWidgetItem(QStringLiteral("$%1").arg(GameData::generalHireCost(g))));
    }
    if (!market.isEmpty()) m_marketTable->selectRow(0);
    mktLayout->addWidget(m_marketTable, 1);

    auto* hireMktBtn = new QPushButton(QStringLiteral("Hire Selected Candidate"), mktPage);
    hireMktBtn->setObjectName(QStringLiteral("primaryButton"));
    mktLayout->addWidget(hireMktBtn);
    tabs->addTab(mktPage, QStringLiteral("Academy Pool"));

    // Tab 2: Custom Commission (classic The General feature!)
    auto* custPage = new QWidget(tabs);
    auto* custLayout = new QVBoxLayout(custPage);
    auto* form = new QFormLayout();
    form->setSpacing(10);

    m_nameEdit = new QLineEdit(custPage);
    m_nameEdit->setPlaceholderText(QStringLiteral("Leave blank for random name"));
    form->addRow(QStringLiteral("Name:"), m_nameEdit);

    m_ageSpin = new QSpinBox(custPage);
    m_ageSpin->setRange(18, 65);
    m_ageSpin->setValue(24);
    form->addRow(QStringLiteral("Age (younger lasts longer & recovers faster):"), m_ageSpin);

    m_skillSpin = new QSpinBox(custPage);
    m_skillSpin->setRange(10, 90);
    m_skillSpin->setValue(45);
    form->addRow(QStringLiteral("Combat Skill (Mastery):"), m_skillSpin);

    m_speedSpin = new QSpinBox(custPage);
    m_speedSpin->setRange(10, 90);
    m_speedSpin->setValue(45);
    form->addRow(QStringLiteral("Speed (land seized & initiative):"), m_speedSpin);

    m_mindSpin = new QSpinBox(custPage);
    m_mindSpin->setRange(10, 90);
    m_mindSpin->setValue(45);
    form->addRow(QStringLiteral("Intelligence (study & battle XP):"), m_mindSpin);

    custLayout->addLayout(form);
    m_customCostLbl = new QLabel(custPage);
    custLayout->addWidget(m_customCostLbl);
    custLayout->addStretch();

    auto* hireCustBtn = new QPushButton(QStringLiteral("Commission Custom General"), custPage);
    hireCustBtn->setObjectName(QStringLiteral("primaryButton"));
    custLayout->addWidget(hireCustBtn);
    tabs->addTab(custPage, QStringLiteral("Custom Commission"));

    root->addWidget(tabs, 1);

    auto* closeRow = new QHBoxLayout();
    closeRow->addStretch();
    auto* cancelBtn = new QPushButton(QStringLiteral("Close"), this);
    closeRow->addWidget(cancelBtn);
    root->addLayout(closeRow);

    updateCustomCost();

    connect(m_ageSpin, QOverload<int>::of(&QSpinBox::valueChanged), this, [this](int) { updateCustomCost(); });
    connect(m_skillSpin, QOverload<int>::of(&QSpinBox::valueChanged), this, [this](int) { updateCustomCost(); });
    connect(m_speedSpin, QOverload<int>::of(&QSpinBox::valueChanged), this, [this](int) { updateCustomCost(); });
    connect(m_mindSpin, QOverload<int>::of(&QSpinBox::valueChanged), this, [this](int) { updateCustomCost(); });

    connect(hireMktBtn, &QPushButton::clicked, this, [this]() {
        const int row = m_marketTable->currentRow();
        if (row < 0) return;
        QString err;
        if (m_engine->hireGeneralFromMarket(m_engine->playerNationId(), row, &err)) {
            accept();
        } else {
            QMessageBox::warning(this, QStringLiteral("Cannot Hire"), err);
        }
    });

    connect(hireCustBtn, &QPushButton::clicked, this, [this]() {
        GeneralUnit spec;
        spec.name = m_nameEdit->text().trimmed();
        spec.age = m_ageSpin->value();
        spec.skill = m_skillSpin->value();
        spec.speed = m_speedSpin->value();
        spec.intelligence = m_mindSpin->value();
        QString err;
        if (m_engine->hireCustomGeneral(m_engine->playerNationId(), spec, &err)) {
            accept();
        } else {
            QMessageBox::warning(this, QStringLiteral("Cannot Commission"), err);
        }
    });

    connect(cancelBtn, &QPushButton::clicked, this, &QDialog::reject);
}

void HireGeneralDialog::updateCustomCost() {
    GeneralUnit spec;
    spec.age = m_ageSpin->value();
    spec.skill = m_skillSpin->value();
    spec.speed = m_speedSpin->value();
    spec.intelligence = m_mindSpin->value();
    const int cost = GameData::generalHireCost(spec);
    m_customCostLbl->setText(QStringLiteral("<b>Commission Cost:</b> $%1").arg(cost));
}

} // namespace General
