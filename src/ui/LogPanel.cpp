#include "LogPanel.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QVBoxLayout>

namespace General {

LogPanel::LogPanel(QWidget* parent) : QWidget(parent) {
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(8, 8, 8, 8);
    root->setSpacing(6);

    auto* top = new QHBoxLayout();
    top->addWidget(new QLabel(QStringLiteral("<b>Chronicle Filter:</b>"), this));
    m_filterCombo = new QComboBox(this);
    m_filterCombo->addItem(QStringLiteral("All Events"), 0);
    m_filterCombo->addItem(QStringLiteral("Current Year Only"), 1);
    m_filterCombo->addItem(QStringLiteral("Battles & Conquests"), 2);
    m_filterCombo->addItem(QStringLiteral("Your Nation Highlights"), 3);
    top->addWidget(m_filterCombo);
    top->addStretch();
    root->addLayout(top);

    m_text = new QTextEdit(this);
    m_text->setReadOnly(true);
    root->addWidget(m_text, 1);

    connect(m_filterCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](int) {
        refresh();
    });
}

void LogPanel::setEngine(const GameEngine* engine) {
    m_engine = engine;
    refresh();
}

void LogPanel::refresh() {
    if (!m_engine) return;
    const int filter = m_filterCombo->currentData().toInt();
    const int curTurn = m_engine->turn();
    const int playerId = m_engine->playerNationId();

    QString html;
    const auto& logs = m_engine->logs();
    for (int i = logs.size() - 1; i >= 0; --i) {
        const auto& e = logs[i];
        if (filter == 1 && e.turn != curTurn) continue;
        if (filter == 2 && e.category != LogCategory::Battle && e.category != LogCategory::Eliminated && e.category != LogCategory::Victory) continue;
        if (filter == 3 && e.nationId != playerId && e.nationId != -1) continue;

        QString color = QStringLiteral("#c8d6ea");
        switch (e.category) {
            case LogCategory::Economy:    color = QStringLiteral("#9ee0b8"); break;
            case LogCategory::Science:    color = QStringLiteral("#8ac4ff"); break;
            case LogCategory::Battle:     color = QStringLiteral("#f5c27b"); break;
            case LogCategory::Warning:    color = QStringLiteral("#ff8c94"); break;
            case LogCategory::General:    color = QStringLiteral("#cfa8ff"); break;
            case LogCategory::Eliminated: color = QStringLiteral("#ff6b78"); break;
            case LogCategory::Victory:    color = QStringLiteral("#ffe066"); break;
            default: break;
        }
        html += QStringLiteral("<div style='margin-bottom:4px;'><span style='color:#7d90ad;'>[%1]</span> "
                               "<span style='color:%2;'>%3</span></div>")
                    .arg(e.year).arg(color, e.text.toHtmlEscaped());
    }

    if (html.isEmpty()) {
        html = QStringLiteral("<div style='color:#7d90ad;'>No events match this filter yet.</div>");
    }
    m_text->setHtml(html);
}

} // namespace General
