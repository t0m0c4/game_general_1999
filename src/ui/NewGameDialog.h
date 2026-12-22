#pragma once

#include "core/Types.h"

#include <QColor>
#include <QComboBox>
#include <QDialog>
#include <QLineEdit>
#include <QPushButton>
#include <QSpinBox>

namespace General {

class NewGameDialog : public QDialog {
    Q_OBJECT
public:
    explicit NewGameDialog(QWidget* parent = nullptr);

    GameConfig config() const;

private:
    QLineEdit* m_nameEdit = nullptr;
    QPushButton* m_colorBtn = nullptr;
    QColor m_color = QColor(46, 158, 224);
    QSpinBox* m_nationCountSpin = nullptr;
    QComboBox* m_difficultyCombo = nullptr;
    QComboBox* m_mapSizeCombo = nullptr;
    QSpinBox* m_seedSpin = nullptr;
};

} // namespace General
