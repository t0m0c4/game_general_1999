#include "WorldPanel.h"

#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QSplitter>
#include <QVBoxLayout>
#include <algorithm>

namespace General {

WorldPanel::WorldPanel(QWidget* parent) : QWidget(parent) {
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(8, 8, 8, 8);

    auto* splitter = new QSplitter(Qt::Vertical, this);

    // Top: Standings Table
    m_table = new QTableWidget(0, 9, splitter);
    m_table->setHorizontalHeaderLabels({
        QStringLiteral("Nation"), QStringLiteral("Land"), QStringLiteral("Pop"),
        QStringLiteral("Army"), QStringLiteral("Treasury"), QStringLiteral("Science"),
        QStringLiteral("Gens"), QStringLiteral("W/L"), QStringLiteral("Score")
    });
    m_table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setAlternatingRowColors(true);
    m_table->verticalHeader()->setVisible(false);
    splitter->addWidget(m_table);

    // Bottom: History Graph
    auto* chartBox = new QWidget(splitter);
    auto* cbLayout = new QVBoxLayout(chartBox);
    cbLayout->setContentsMargins(0, 4, 0, 0);

    auto* ctrlRow = new QHBoxLayout();
    ctrlRow->addWidget(new QLabel(QStringLiteral("<b>Historical Graph:</b>"), chartBox));
    m_metricCombo = new QComboBox(chartBox);
    m_metricCombo->addItem(QStringLiteral("Territory (Land)"), static_cast<int>(ChartMetric::Land));
    m_metricCombo->addItem(QStringLiteral("Population"), static_cast<int>(ChartMetric::Population));
    m_metricCombo->addItem(QStringLiteral("Army Size (Soldiers)"), static_cast<int>(ChartMetric::Soldiers));
    m_metricCombo->addItem(QStringLiteral("Treasury ($)"), static_cast<int>(ChartMetric::Money));
    m_metricCombo->addItem(QStringLiteral("Total Science Level"), static_cast<int>(ChartMetric::Science));
    m_metricCombo->addItem(QStringLiteral("Grain Market Price"), static_cast<int>(ChartMetric::GrainPrice));
    ctrlRow->addWidget(m_metricCombo);
    ctrlRow->addStretch();
    cbLayout->addLayout(ctrlRow);

    m_chart = new ChartWidget(chartBox);
    cbLayout->addWidget(m_chart, 1);
    splitter->addWidget(chartBox);
    splitter->setStretchFactor(0, 1);
    splitter->setStretchFactor(1, 1);

    root->addWidget(splitter);

    connect(m_metricCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](int) {
        m_chart->setMetric(static_cast<ChartMetric>(m_metricCombo->currentData().toInt()));
    });

    connect(m_table, &QTableWidget::cellClicked, this, [this](int row, int) {
        if (m_table->item(row, 0)) {
            emit nationSelected(m_table->item(row, 0)->data(Qt::UserRole).toInt());
        }
    });
}

void WorldPanel::setEngine(const GameEngine* engine) {
    m_engine = engine;
    m_chart->setEngine(engine);
    refresh();
}

void WorldPanel::setThemeMode(Theme::Mode mode) {
    m_chart->setThemeMode(mode);
}

void WorldPanel::refresh() {
    if (!m_engine) return;

    QVector<int> order;
    for (int i = 0; i < m_engine->nations().size(); ++i) order.append(i);
    std::sort(order.begin(), order.end(), [&](int a, int b) {
        const Nation& na = m_engine->nations()[a];
        const Nation& nb = m_engine->nations()[b];
        if (na.alive != nb.alive) return na.alive;
        return na.totalScore() > nb.totalScore();
    });

    m_table->setRowCount(order.size());
    for (int r = 0; r < order.size(); ++r) {
        const Nation& n = m_engine->nations()[order[r]];
        QString label = n.name;
        if (n.isHuman) label = QStringLiteral("★ ") + label;
        if (!n.alive) label += QStringLiteral(" (Eliminated)");

        auto* nameItem = new QTableWidgetItem(label);
        nameItem->setData(Qt::UserRole, n.id);
        QPixmap dot(12, 12);
        dot.fill(n.alive ? n.color : QColor(90, 96, 108));
        nameItem->setIcon(QIcon(dot));
        m_table->setItem(r, 0, nameItem);

        auto numItem = [](const QString& txt) {
            auto* it = new QTableWidgetItem(txt);
            it->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
            return it;
        };

        m_table->setItem(r, 1, numItem(QString::number(n.land)));
        m_table->setItem(r, 2, numItem(QString::number(n.totalPopulation())));
        m_table->setItem(r, 3, numItem(QString::number(n.soldiers)));
        m_table->setItem(r, 4, numItem(QStringLiteral("$%1").arg(static_cast<int>(n.money))));
        m_table->setItem(r, 5, numItem(QString::number(n.totalScienceLevel())));
        m_table->setItem(r, 6, numItem(QString::number(n.aliveGeneralCount())));
        m_table->setItem(r, 7, numItem(QStringLiteral("%1/%2").arg(n.totalBattlesWon).arg(n.totalBattlesLost)));
        m_table->setItem(r, 8, numItem(QString::number(n.totalScore())));

        if (!n.alive) {
            for (int c = 0; c < 9; ++c) {
                m_table->item(r, c)->setForeground(QColor(130, 140, 155));
            }
        }
    }

    m_chart->refresh();
}

} // namespace General
