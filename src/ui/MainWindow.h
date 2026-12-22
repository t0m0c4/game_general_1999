#pragma once

#include "Theme.h"
#include "core/GameEngine.h"

#include <QLabel>
#include <QMainWindow>
#include <QPushButton>
#include <QTabWidget>

namespace General {

class MapWidget;
class EconomyPanel;
class SciencePanel;
class GeneralsPanel;
class WorldPanel;
class LogPanel;

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget* parent = nullptr);

private:
    void buildMenus();
    void buildCentralUi();
    void applyTheme(Theme::Mode mode);
    void refreshAll();
    void updateKpiBar();
    void updateInspector(int nationId);

    void onNewGame();
    void onSaveGame();
    void onLoadGame();
    void onEndTurn();
    void onToggleTheme();
    void onShowHelp();
    void onShowAbout();
    void onOpenGodMode();

    GameEngine m_engine;
    Theme::Mode m_themeMode = Theme::Mode::Dark;
    int m_selectedNationId = 0;

    QLabel* m_kpiYear = nullptr;
    QLabel* m_kpiMoney = nullptr;
    QLabel* m_kpiGrain = nullptr;
    QLabel* m_kpiLand = nullptr;
    QLabel* m_kpiPop = nullptr;
    QLabel* m_kpiArmy = nullptr;
    QLabel* m_kpiScience = nullptr;
    QLabel* m_kpiAlive = nullptr;
    QPushButton* m_endTurnBtn = nullptr;

    MapWidget* m_mapWidget = nullptr;
    QLabel* m_inspectorTitle = nullptr;
    QLabel* m_inspectorBody = nullptr;
    QPushButton* m_quickAttackBtn = nullptr;

    QTabWidget* m_tabs = nullptr;
    EconomyPanel* m_economyPanel = nullptr;
    GeneralsPanel* m_generalsPanel = nullptr;
    SciencePanel* m_sciencePanel = nullptr;
    WorldPanel* m_worldPanel = nullptr;
    LogPanel* m_logPanel = nullptr;
};

} // namespace General
