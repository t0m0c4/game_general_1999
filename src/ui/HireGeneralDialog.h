#pragma once

#include "core/GameEngine.h"

#include <QDialog>
#include <QLabel>
#include <QLineEdit>
#include <QSpinBox>
#include <QTabWidget>
#include <QTableWidget>

namespace General {

class HireGeneralDialog : public QDialog {
    Q_OBJECT
public:
    explicit HireGeneralDialog(GameEngine* engine, QWidget* parent = nullptr);

private:
    void updateCustomCost();

    GameEngine* m_engine = nullptr;
    QTableWidget* m_marketTable = nullptr;

    QLineEdit* m_nameEdit = nullptr;
    QSpinBox* m_ageSpin = nullptr;
    QSpinBox* m_skillSpin = nullptr;
    QSpinBox* m_speedSpin = nullptr;
    QSpinBox* m_mindSpin = nullptr;
    QLabel* m_customCostLbl = nullptr;
};

} // namespace General
