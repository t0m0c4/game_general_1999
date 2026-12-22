#pragma once

#include "core/GameEngine.h"

#include <QComboBox>
#include <QLabel>
#include <QPushButton>
#include <QSlider>
#include <QSpinBox>
#include <QTableWidget>
#include <QWidget>

namespace General {

class GeneralsPanel : public QWidget {
    Q_OBJECT
public:
    explicit GeneralsPanel(QWidget* parent = nullptr);

    void setEngine(GameEngine* engine);
    void refresh();
    void prepareQuickAttack(int targetNationId);

signals:
    void ordersChanged();

private:
    void loadSelectedGeneralIntoEditor();
    void applyEditorToGeneral();
    void updateOrderWidgetVisibility();
    int selectedGeneralId() const;

    GameEngine* m_engine = nullptr;
    bool m_updating = false;

    QLabel* m_headerLbl = nullptr;
    QTableWidget* m_table = nullptr;
    QPushButton* m_hireBtn = nullptr;
    QPushButton* m_dismissBtn = nullptr;

    QLabel* m_selectedNameLbl = nullptr;
    QComboBox* m_orderCombo = nullptr;
    QComboBox* m_targetCombo = nullptr;
    QSpinBox* m_soldiersSpin = nullptr;
    QSlider* m_soldiersSlider = nullptr;
    QPushButton* m_allInBtn = nullptr;
    QComboBox* m_studyCombo = nullptr;
    QLabel* m_orderHintLbl = nullptr;
    QWidget* m_attackRow = nullptr;
    QWidget* m_studyRow = nullptr;
};

} // namespace General
