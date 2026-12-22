#include "GeneralsPanel.h"
#include "HireGeneralDialog.h"
#include "core/GameData.h"

#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QMessageBox>
#include <QVBoxLayout>
#include <algorithm>

namespace General {

GeneralsPanel::GeneralsPanel(QWidget* parent) : QWidget(parent) {
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(10, 10, 10, 10);
    root->setSpacing(10);

    auto* topRow = new QHBoxLayout();
    m_headerLbl = new QLabel(this);
    m_hireBtn = new QPushButton(QStringLiteral("+ Hire General"), this);
    m_hireBtn->setObjectName(QStringLiteral("accentButton"));
    m_dismissBtn = new QPushButton(QStringLiteral("Retire"), this);
    m_dismissBtn->setObjectName(QStringLiteral("dangerButton"));
    topRow->addWidget(m_headerLbl, 1);
    topRow->addWidget(m_hireBtn);
    topRow->addWidget(m_dismissBtn);
    root->addLayout(topRow);

    m_table = new QTableWidget(0, 8, this);
    m_table->setHorizontalHeaderLabels({
        QStringLiteral("Name"), QStringLiteral("Age"), QStringLiteral("Skill"),
        QStringLiteral("Speed"), QStringLiteral("Mind"), QStringLiteral("Morale"),
        QStringLiteral("Record"), QStringLiteral("Order")
    });
    m_table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    m_table->horizontalHeader()->setSectionResizeMode(7, QHeaderView::Stretch);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setAlternatingRowColors(true);
    m_table->verticalHeader()->setVisible(false);
    root->addWidget(m_table, 1);

    // Order Editor
    auto* editorGroup = new QGroupBox(QStringLiteral("General Orders"), this);
    auto* edLayout = new QVBoxLayout(editorGroup);

    m_selectedNameLbl = new QLabel(QStringLiteral("Select a general to issue orders."), editorGroup);
    edLayout->addWidget(m_selectedNameLbl);

    auto* orderRow = new QHBoxLayout();
    orderRow->addWidget(new QLabel(QStringLiteral("Action:"), editorGroup));
    m_orderCombo = new QComboBox(editorGroup);
    m_orderCombo->addItem(QStringLiteral("Defend Homeland (slow morale recovery)"), static_cast<int>(GeneralOrderType::Defend));
    m_orderCombo->addItem(QStringLiteral("Attack Border Neighbor"), static_cast<int>(GeneralOrderType::Attack));
    m_orderCombo->addItem(QStringLiteral("Study at Academy (improves stats)"), static_cast<int>(GeneralOrderType::Study));
    m_orderCombo->addItem(QStringLiteral("Rest & Recuperate (fast morale recovery)"), static_cast<int>(GeneralOrderType::Rest));
    orderRow->addWidget(m_orderCombo, 1);
    edLayout->addLayout(orderRow);

    m_attackRow = new QWidget(editorGroup);
    auto* atkLayout = new QHBoxLayout(m_attackRow);
    atkLayout->setContentsMargins(0, 0, 0, 0);
    atkLayout->addWidget(new QLabel(QStringLiteral("Target:"), m_attackRow));
    m_targetCombo = new QComboBox(m_attackRow);
    m_targetCombo->setMinimumWidth(140);
    atkLayout->addWidget(m_targetCombo);
    atkLayout->addWidget(new QLabel(QStringLiteral("Troops:"), m_attackRow));
    m_soldiersSlider = new QSlider(Qt::Horizontal, m_attackRow);
    m_soldiersSpin = new QSpinBox(m_attackRow);
    m_soldiersSpin->setMinimumWidth(78);
    m_allInBtn = new QPushButton(QStringLiteral("75%"), m_attackRow);
    m_allInBtn->setFixedWidth(48);
    atkLayout->addWidget(m_soldiersSlider, 1);
    atkLayout->addWidget(m_soldiersSpin);
    atkLayout->addWidget(m_allInBtn);
    edLayout->addWidget(m_attackRow);

    m_studyRow = new QWidget(editorGroup);
    auto* stLayout = new QHBoxLayout(m_studyRow);
    stLayout->setContentsMargins(0, 0, 0, 0);
    stLayout->addWidget(new QLabel(QStringLiteral("Study Focus:"), m_studyRow));
    m_studyCombo = new QComboBox(m_studyRow);
    m_studyCombo->addItem(QStringLiteral("Combat Skill (Mastery)"), static_cast<int>(StudyFocus::Skill));
    m_studyCombo->addItem(QStringLiteral("Campaign Speed (Land Seized & Initiative)"), static_cast<int>(StudyFocus::Speed));
    m_studyCombo->addItem(QStringLiteral("Intelligence (Learning & Battle XP)"), static_cast<int>(StudyFocus::Intelligence));
    stLayout->addWidget(m_studyCombo, 1);
    edLayout->addWidget(m_studyRow);

    m_orderHintLbl = new QLabel(editorGroup);
    m_orderHintLbl->setObjectName(QStringLiteral("muted"));
    m_orderHintLbl->setWordWrap(true);
    edLayout->addWidget(m_orderHintLbl);

    root->addWidget(editorGroup);

    // Connections
    connect(m_table, &QTableWidget::itemSelectionChanged, this, [this]() {
        if (m_updating) return;
        loadSelectedGeneralIntoEditor();
    });
    connect(m_orderCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](int) {
        if (m_updating) return;
        updateOrderWidgetVisibility();
        applyEditorToGeneral();
    });
    connect(m_targetCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](int) {
        if (m_updating) return;
        applyEditorToGeneral();
    });
    connect(m_studyCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](int) {
        if (m_updating) return;
        applyEditorToGeneral();
    });
    connect(m_soldiersSlider, &QSlider::valueChanged, this, [this](int v) {
        if (m_updating) return;
        m_updating = true;
        m_soldiersSpin->setValue(v);
        m_updating = false;
        applyEditorToGeneral();
    });
    connect(m_soldiersSpin, QOverload<int>::of(&QSpinBox::valueChanged), this, [this](int v) {
        if (m_updating) return;
        m_updating = true;
        m_soldiersSlider->setValue(v);
        m_updating = false;
        applyEditorToGeneral();
    });
    connect(m_allInBtn, &QPushButton::clicked, this, [this]() {
        if (!m_engine) return;
        const int avail = m_soldiersSpin->maximum();
        m_soldiersSpin->setValue(static_cast<int>(avail * 0.75));
    });

    connect(m_hireBtn, &QPushButton::clicked, this, [this]() {
        if (!m_engine) return;
        HireGeneralDialog dlg(m_engine, this);
        if (dlg.exec() == QDialog::Accepted) {
            refresh();
            emit ordersChanged();
        }
    });

    connect(m_dismissBtn, &QPushButton::clicked, this, [this]() {
        if (!m_engine) return;
        const int gid = selectedGeneralId();
        if (gid < 0) return;
        if (QMessageBox::question(this, QStringLiteral("Retire General"),
                                  QStringLiteral("Retire this general from active duty?")) == QMessageBox::Yes) {
            m_engine->dismissGeneral(m_engine->playerNationId(), gid);
            refresh();
            emit ordersChanged();
        }
    });
}

void GeneralsPanel::setEngine(GameEngine* engine) {
    m_engine = engine;
    refresh();
}

int GeneralsPanel::selectedGeneralId() const {
    const int row = m_table->currentRow();
    if (row < 0 || !m_table->item(row, 0)) return -1;
    return m_table->item(row, 0)->data(Qt::UserRole).toInt();
}

void GeneralsPanel::refresh() {
    if (!m_engine) return;
    m_updating = true;

    const int prevGid = selectedGeneralId();
    const Nation& n = m_engine->playerNation();

    int committed = 0;
    for (const auto& g : n.generals) {
        if (g.alive && g.order.type == GeneralOrderType::Attack) committed += g.order.assignedSoldiers;
    }
    m_headerLbl->setText(QStringLiteral(
        "<b>Active Generals:</b> %1  •  <b>Available Army:</b> %2  •  <b>Committed to Attack:</b> %3")
        .arg(n.aliveGeneralCount()).arg(n.soldiers + std::max(0, n.plan.recruitSoldiers)).arg(committed));

    m_table->setRowCount(n.generals.size());
    int selectRow = 0;
    for (int i = 0; i < n.generals.size(); ++i) {
        const auto& g = n.generals[i];
        if (g.id == prevGid) selectRow = i;

        auto* nameItem = new QTableWidgetItem(g.name);
        nameItem->setData(Qt::UserRole, g.id);
        m_table->setItem(i, 0, nameItem);
        m_table->setItem(i, 1, new QTableWidgetItem(QString::number(g.age)));
        m_table->setItem(i, 2, new QTableWidgetItem(QString::number(g.skill)));
        m_table->setItem(i, 3, new QTableWidgetItem(QString::number(g.speed)));
        m_table->setItem(i, 4, new QTableWidgetItem(QString::number(g.intelligence)));
        m_table->setItem(i, 5, new QTableWidgetItem(QStringLiteral("%1%").arg(static_cast<int>(g.morale))));
        m_table->setItem(i, 6, new QTableWidgetItem(QStringLiteral("%1W/%2L").arg(g.battlesWon).arg(g.battlesLost)));

        QString ordStr;
        switch (g.order.type) {
            case GeneralOrderType::Defend: ordStr = QStringLiteral("Defend"); break;
            case GeneralOrderType::Rest:   ordStr = QStringLiteral("Rest"); break;
            case GeneralOrderType::Study:  ordStr = QStringLiteral("Study"); break;
            case GeneralOrderType::Attack: {
                const QString tname = (g.order.targetNationId >= 0 && g.order.targetNationId < m_engine->nations().size())
                                          ? m_engine->nations()[g.order.targetNationId].name
                                          : QStringLiteral("?");
                ordStr = QStringLiteral("Attack %1 (%2)").arg(tname).arg(g.order.assignedSoldiers);
                break;
            }
        }
        m_table->setItem(i, 7, new QTableWidgetItem(ordStr));
    }

    if (n.generals.size() > 0) {
        m_table->selectRow(std::clamp(selectRow, 0, static_cast<int>(n.generals.size()) - 1));
    }

    m_updating = false;
    loadSelectedGeneralIntoEditor();
}

void GeneralsPanel::loadSelectedGeneralIntoEditor() {
    if (!m_engine) return;
    m_updating = true;

    const int gid = selectedGeneralId();
    Nation& n = m_engine->playerNation();
    const GeneralUnit* sel = nullptr;
    for (const auto& g : n.generals) {
        if (g.id == gid) { sel = &g; break; }
    }

    const bool hasSel = (sel != nullptr);
    m_orderCombo->setEnabled(hasSel);
    m_dismissBtn->setEnabled(hasSel);
    m_attackRow->setEnabled(hasSel);
    m_studyRow->setEnabled(hasSel);

    if (!sel) {
        m_selectedNameLbl->setText(QStringLiteral("No generals available. Click \"+ Hire General\" to recruit one."));
        m_attackRow->setVisible(false);
        m_studyRow->setVisible(false);
        m_orderHintLbl->clear();
        m_updating = false;
        return;
    }

    m_selectedNameLbl->setText(QStringLiteral("<b>Gen. %1</b> — Age %2, Skill %3, Speed %4, Mind %5, Morale %6%")
        .arg(sel->name).arg(sel->age).arg(sel->skill).arg(sel->speed).arg(sel->intelligence)
        .arg(static_cast<int>(sel->morale)));

    m_orderCombo->setCurrentIndex(static_cast<int>(sel->order.type));

    // Populate adjacent targets
    m_targetCombo->clear();
    const auto neighbors = m_engine->map().neighborsOf(n.id);
    int matchedIdx = 0;
    for (int i = 0; i < neighbors.size(); ++i) {
        const Nation& rival = m_engine->nations()[neighbors[i]];
        if (!rival.alive) continue;
        m_targetCombo->addItem(QStringLiteral("%1 (%2 ⚔, %3 L)").arg(rival.name).arg(rival.soldiers).arg(rival.land), rival.id);
        if (rival.id == sel->order.targetNationId) matchedIdx = m_targetCombo->count() - 1;
    }
    if (m_targetCombo->count() > 0) m_targetCombo->setCurrentIndex(matchedIdx);

    const int availArmy = std::max(0, n.soldiers + std::max(0, n.plan.recruitSoldiers));
    m_soldiersSpin->setRange(0, availArmy);
    m_soldiersSlider->setRange(0, availArmy);
    const int curSoldiers = (sel->order.assignedSoldiers > 0) ? sel->order.assignedSoldiers : static_cast<int>(availArmy * 0.6);
    m_soldiersSpin->setValue(std::clamp(curSoldiers, 0, availArmy));
    m_soldiersSlider->setValue(m_soldiersSpin->value());

    m_studyCombo->setCurrentIndex(static_cast<int>(sel->order.studyFocus));
    updateOrderWidgetVisibility();

    m_updating = false;
}

void GeneralsPanel::updateOrderWidgetVisibility() {
    const auto type = static_cast<GeneralOrderType>(m_orderCombo->currentData().toInt());
    m_attackRow->setVisible(type == GeneralOrderType::Attack);
    m_studyRow->setVisible(type == GeneralOrderType::Study);

    if (!m_engine) return;
    const int gid = selectedGeneralId();
    for (const auto& g : m_engine->playerNation().generals) {
        if (g.id != gid) continue;
        switch (type) {
            case GeneralOrderType::Defend:
                m_orderHintLbl->setText(QStringLiteral("Guards your homeland (+15% defense bonus) and restores modest morale each turn."));
                break;
            case GeneralOrderType::Attack:
                m_orderHintLbl->setText(m_targetCombo->count() > 0
                    ? QStringLiteral("Higher Speed captures more territory on victory and strikes first. Morale drops during warfare.")
                    : QStringLiteral("No bordering rival nations remain."));
                break;
            case GeneralOrderType::Study:
                m_orderHintLbl->setText(QStringLiteral("Academy tuition: $%1 this turn. Higher Mind yields faster stat growth.")
                    .arg(GameData::generalStudyCost(g)));
                break;
            case GeneralOrderType::Rest:
                m_orderHintLbl->setText(QStringLiteral("Fastest morale recovery (especially for younger generals). Won't lead offensive attacks."));
                break;
        }
        break;
    }
}

void GeneralsPanel::applyEditorToGeneral() {
    if (!m_engine) return;
    const int gid = selectedGeneralId();
    Nation& n = m_engine->playerNation();
    for (auto& g : n.generals) {
        if (g.id != gid) continue;
        const auto type = static_cast<GeneralOrderType>(m_orderCombo->currentData().toInt());
        g.order.type = type;
        if (type == GeneralOrderType::Attack && m_targetCombo->count() > 0) {
            g.order.targetNationId = m_targetCombo->currentData().toInt();
            g.order.assignedSoldiers = m_soldiersSpin->value();
        } else {
            g.order.targetNationId = -1;
            g.order.assignedSoldiers = 0;
        }
        g.order.studyFocus = static_cast<StudyFocus>(m_studyCombo->currentData().toInt());
        break;
    }
    updateOrderWidgetVisibility();
    // Update the order column text without resetting selection
    const int row = m_table->currentRow();
    if (row >= 0) {
        for (const auto& g : n.generals) {
            if (g.id != gid) continue;
            QString ordStr;
            switch (g.order.type) {
                case GeneralOrderType::Defend: ordStr = QStringLiteral("Defend"); break;
                case GeneralOrderType::Rest:   ordStr = QStringLiteral("Rest"); break;
                case GeneralOrderType::Study:  ordStr = QStringLiteral("Study"); break;
                case GeneralOrderType::Attack: {
                    const QString tname = (g.order.targetNationId >= 0) ? m_engine->nations()[g.order.targetNationId].name : QStringLiteral("?");
                    ordStr = QStringLiteral("Attack %1 (%2)").arg(tname).arg(g.order.assignedSoldiers);
                    break;
                }
            }
            m_table->setItem(row, 7, new QTableWidgetItem(ordStr));
            break;
        }
    }
    emit ordersChanged();
}

void GeneralsPanel::prepareQuickAttack(int targetNationId) {
    if (!m_engine) return;
    Nation& n = m_engine->playerNation();
    if (!m_engine->map().areNeighbors(n.id, targetNationId)) {
        QMessageBox::information(this, QStringLiteral("Not a Neighbor"),
                                 QStringLiteral("You can only attack nations that share a border with your territory."));
        return;
    }
    if (n.generals.isEmpty()) {
        QMessageBox::information(this, QStringLiteral("No General"),
                                 QStringLiteral("Hire a general first before launching an attack."));
        return;
    }

    // Pick best morale idle general
    int bestRow = 0;
    double bestScore = -1.0;
    for (int i = 0; i < n.generals.size(); ++i) {
        const auto& g = n.generals[i];
        if (g.morale > bestScore) {
            bestScore = g.morale;
            bestRow = i;
        }
    }

    m_table->selectRow(bestRow);
    m_updating = true;
    m_orderCombo->setCurrentIndex(static_cast<int>(GeneralOrderType::Attack));
    for (int i = 0; i < m_targetCombo->count(); ++i) {
        if (m_targetCombo->itemData(i).toInt() == targetNationId) {
            m_targetCombo->setCurrentIndex(i);
            break;
        }
    }
    const int avail = m_soldiersSpin->maximum();
    m_soldiersSpin->setValue(static_cast<int>(avail * 0.65));
    m_soldiersSlider->setValue(m_soldiersSpin->value());
    m_updating = false;
    updateOrderWidgetVisibility();
    applyEditorToGeneral();
}

} // namespace General
