#pragma once

#include "core/GameEngine.h"

#include <QComboBox>
#include <QTextEdit>
#include <QWidget>

namespace General {

class LogPanel : public QWidget {
    Q_OBJECT
public:
    explicit LogPanel(QWidget* parent = nullptr);

    void setEngine(const GameEngine* engine);
    void refresh();

private:
    const GameEngine* m_engine = nullptr;
    QComboBox* m_filterCombo = nullptr;
    QTextEdit* m_text = nullptr;
};

} // namespace General
