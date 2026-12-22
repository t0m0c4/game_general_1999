#pragma once

#include "core/GameEngine.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDialog>

namespace General {

class GodModeDialog : public QDialog {
    Q_OBJECT
public:
    explicit GodModeDialog(GameEngine* engine, QWidget* parent = nullptr);

signals:
    void stateChanged();

private:
    void populateTargets();

    GameEngine* m_engine = nullptr;
    QCheckBox* m_invincibleChk = nullptr;
    QComboBox* m_targetCombo = nullptr;
};

} // namespace General
