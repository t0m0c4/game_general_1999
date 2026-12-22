#include "MainWindow.h"
#include "EconomyPanel.h"
#include "GeneralsPanel.h"
#include "GodModeDialog.h"
#include "LogPanel.h"
#include "MapWidget.h"
#include "NewGameDialog.h"
#include "SciencePanel.h"
#include "WorldPanel.h"
#include "core/GameData.h"
#include "core/Serialization.h"

#include <QAction>
#include <QApplication>
#include <QFileDialog>
#include <QFrame>
#include <QHBoxLayout>
#include <QMenuBar>
#include <QMessageBox>
#include <QShortcut>
#include <QSplitter>
#include <QStatusBar>
#include <QVBoxLayout>

namespace General {

namespace {

QFrame* makeKpiCard(const QString& title, QLabel** outValue, QWidget* parent) {
    auto* card = new QFrame(parent);
    card->setObjectName(QStringLiteral("kpiCard"));
    auto* lay = new QVBoxLayout(card);
    lay->setContentsMargins(10, 5, 10, 5);
    lay->setSpacing(1);

    auto* t = new QLabel(title, card);
    t->setObjectName(QStringLiteral("kpiTitle"));
    auto* v = new QLabel(QStringLiteral("-"), card);
    v->setObjectName(QStringLiteral("kpiValue"));
    lay->addWidget(t);
    lay->addWidget(v);
    *outValue = v;
    return card;
}

} // namespace

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
    setWindowTitle(QStringLiteral("The General — Modern Qt 6 Edition"));
    resize(1340, 820);
    setMinimumSize(980, 620);

    buildMenus();
    buildCentralUi();
    applyTheme(Theme::Mode::Dark);

    // Wire engines
    m_mapWidget->setEngine(&m_engine);
    m_economyPanel->setEngine(&m_engine);
    m_generalsPanel->setEngine(&m_engine);
    m_sciencePanel->setEngine(&m_engine);
    m_worldPanel->setEngine(&m_engine);
    m_logPanel->setEngine(&m_engine);

    // Keyboard shortcuts
    connect(new QShortcut(QKeySequence(Qt::Key_F9), this), &QShortcut::activated, this, &MainWindow::onEndTurn);
    connect(new QShortcut(QKeySequence(QStringLiteral("1")), this), &QShortcut::activated, this, [this]() { m_tabs->setCurrentIndex(0); });
    connect(new QShortcut(QKeySequence(QStringLiteral("2")), this), &QShortcut::activated, this, [this]() { m_tabs->setCurrentIndex(1); });
    connect(new QShortcut(QKeySequence(QStringLiteral("3")), this), &QShortcut::activated, this, [this]() { m_tabs->setCurrentIndex(2); });
    connect(new QShortcut(QKeySequence(QStringLiteral("4")), this), &QShortcut::activated, this, [this]() { m_tabs->setCurrentIndex(3); });
    connect(new QShortcut(QKeySequence(QStringLiteral("5")), this), &QShortcut::activated, this, [this]() { m_tabs->setCurrentIndex(4); });
    // Hidden god mode hotkey (intentionally absent from menus and Help)
    connect(new QShortcut(QKeySequence(QStringLiteral("Ctrl+Shift+G")), this), &QShortcut::activated, this, &MainWindow::onOpenGodMode);

    refreshAll();
    statusBar()->showMessage(QStringLiteral("Welcome to The General! Plan your harvest, science & generals, then press End Turn (F9)."));
}

void MainWindow::buildMenus() {
    auto* gameMenu = menuBar()->addMenu(QStringLiteral("&Game"));
    gameMenu->addAction(QStringLiteral("&New Campaign..."), QKeySequence::New, this, &MainWindow::onNewGame);
    gameMenu->addAction(QStringLiteral("&Save Game..."), QKeySequence::Save, this, &MainWindow::onSaveGame);
    gameMenu->addAction(QStringLiteral("&Load Game..."), QKeySequence::Open, this, &MainWindow::onLoadGame);
    gameMenu->addSeparator();
    gameMenu->addAction(QStringLiteral("&End Turn"), QKeySequence(Qt::Key_F9), this, &MainWindow::onEndTurn);
    gameMenu->addSeparator();
    gameMenu->addAction(QStringLiteral("E&xit"), QKeySequence::Quit, this, &QWidget::close);

    auto* viewMenu = menuBar()->addMenu(QStringLiteral("&View"));
    viewMenu->addAction(QStringLiteral("Toggle Dark / Light Theme"), this, &MainWindow::onToggleTheme);
    auto* arrowsAct = viewMenu->addAction(QStringLiteral("Show Battle & Order Arrows"));
    arrowsAct->setCheckable(true);
    arrowsAct->setChecked(true);
    connect(arrowsAct, &QAction::toggled, this, [this](bool checked) {
        m_mapWidget->setShowArrows(checked);
    });

    auto* helpMenu = menuBar()->addMenu(QStringLiteral("&Help"));
    helpMenu->addAction(QStringLiteral("How to Play"), this, &MainWindow::onShowHelp);
    helpMenu->addAction(QStringLiteral("About The General"), this, &MainWindow::onShowAbout);
}

void MainWindow::buildCentralUi() {
    auto* central = new QWidget(this);
    auto* root = new QVBoxLayout(central);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    // Top KPI Bar
    auto* kpiBar = new QFrame(central);
    kpiBar->setObjectName(QStringLiteral("kpiBar"));
    auto* kpiLay = new QHBoxLayout(kpiBar);
    kpiLay->setContentsMargins(10, 8, 10, 8);
    kpiLay->setSpacing(8);

    kpiLay->addWidget(makeKpiCard(QStringLiteral("YEAR"), &m_kpiYear, kpiBar));
    kpiLay->addWidget(makeKpiCard(QStringLiteral("TREASURY"), &m_kpiMoney, kpiBar));
    kpiLay->addWidget(makeKpiCard(QStringLiteral("GRAIN / PRICE"), &m_kpiGrain, kpiBar));
    kpiLay->addWidget(makeKpiCard(QStringLiteral("TERRITORY"), &m_kpiLand, kpiBar));
    kpiLay->addWidget(makeKpiCard(QStringLiteral("POPULATION"), &m_kpiPop, kpiBar));
    kpiLay->addWidget(makeKpiCard(QStringLiteral("ARMY"), &m_kpiArmy, kpiBar));
    kpiLay->addWidget(makeKpiCard(QStringLiteral("SCIENCE"), &m_kpiScience, kpiBar));
    kpiLay->addWidget(makeKpiCard(QStringLiteral("NATIONS"), &m_kpiAlive, kpiBar));
    kpiLay->addStretch();

    m_endTurnBtn = new QPushButton(QStringLiteral("End Turn (F9) ▸"), kpiBar);
    m_endTurnBtn->setObjectName(QStringLiteral("primaryButton"));
    m_endTurnBtn->setMinimumHeight(44);
    kpiLay->addWidget(m_endTurnBtn);
    root->addWidget(kpiBar);

    // Main Splitter
    auto* splitter = new QSplitter(Qt::Horizontal, central);
    splitter->setContentsMargins(8, 8, 8, 8);

    // Left Side: Map + Selected Nation Inspector
    auto* leftWidget = new QWidget(splitter);
    auto* leftLay = new QVBoxLayout(leftWidget);
    leftLay->setContentsMargins(0, 0, 4, 0);
    leftLay->setSpacing(6);

    m_mapWidget = new MapWidget(leftWidget);
    leftLay->addWidget(m_mapWidget, 1);

    auto* inspector = new QFrame(leftWidget);
    inspector->setObjectName(QStringLiteral("kpiCard"));
    auto* inspLay = new QHBoxLayout(inspector);
    inspLay->setContentsMargins(12, 8, 12, 8);
    auto* inspText = new QVBoxLayout();
    m_inspectorTitle = new QLabel(inspector);
    m_inspectorTitle->setObjectName(QStringLiteral("sectionTitle"));
    m_inspectorBody = new QLabel(inspector);
    m_inspectorBody->setWordWrap(true);
    inspText->addWidget(m_inspectorTitle);
    inspText->addWidget(m_inspectorBody);
    inspLay->addLayout(inspText, 1);

    m_quickAttackBtn = new QPushButton(QStringLiteral("Prepare Attack ⚔"), inspector);
    m_quickAttackBtn->setObjectName(QStringLiteral("dangerButton"));
    inspLay->addWidget(m_quickAttackBtn);
    leftLay->addWidget(inspector);

    splitter->addWidget(leftWidget);

    // Right Side: Tabbed Command Deck
    m_tabs = new QTabWidget(splitter);
    m_tabs->setMinimumWidth(480);

    m_economyPanel = new EconomyPanel(m_tabs);
    m_generalsPanel = new GeneralsPanel(m_tabs);
    m_sciencePanel = new SciencePanel(m_tabs);
    m_worldPanel = new WorldPanel(m_tabs);
    m_logPanel = new LogPanel(m_tabs);

    m_tabs->addTab(m_economyPanel, QStringLiteral("Economy"));
    m_tabs->addTab(m_generalsPanel, QStringLiteral("Generals"));
    m_tabs->addTab(m_sciencePanel, QStringLiteral("Science"));
    m_tabs->addTab(m_worldPanel, QStringLiteral("World & Graphs"));
    m_tabs->addTab(m_logPanel, QStringLiteral("Chronicle"));

    splitter->addWidget(m_tabs);
    splitter->setStretchFactor(0, 56);
    splitter->setStretchFactor(1, 44);
    root->addWidget(splitter, 1);

    setCentralWidget(central);

    // Signals
    connect(m_endTurnBtn, &QPushButton::clicked, this, &MainWindow::onEndTurn);

    connect(m_mapWidget, &MapWidget::nationClicked, this, [this](int nid) {
        m_selectedNationId = nid;
        updateInspector(nid);
    });
    connect(m_mapWidget, &MapWidget::nationDoubleClicked, this, [this](int nid) {
        if (nid != m_engine.playerNationId()) {
            m_selectedNationId = nid;
            updateInspector(nid);
            m_tabs->setCurrentWidget(m_generalsPanel);
            m_generalsPanel->prepareQuickAttack(nid);
        }
    });
    connect(m_quickAttackBtn, &QPushButton::clicked, this, [this]() {
        m_tabs->setCurrentWidget(m_generalsPanel);
        m_generalsPanel->prepareQuickAttack(m_selectedNationId);
    });

    connect(m_economyPanel, &EconomyPanel::planChanged, this, [this]() {
        m_generalsPanel->refresh();
        updateKpiBar();
    });
    connect(m_generalsPanel, &GeneralsPanel::ordersChanged, this, [this]() {
        m_economyPanel->refresh();
        m_mapWidget->refresh();
        updateKpiBar();
    });
    connect(m_sciencePanel, &SciencePanel::allocationChanged, this, [this]() {
        updateKpiBar();
    });
    connect(m_worldPanel, &WorldPanel::nationSelected, this, [this](int nid) {
        m_selectedNationId = nid;
        m_mapWidget->setSelectedNation(nid);
        updateInspector(nid);
    });
}

void MainWindow::applyTheme(Theme::Mode mode) {
    m_themeMode = mode;
    qApp->setStyleSheet(Theme::styleSheet(mode));
    if (m_mapWidget) m_mapWidget->setThemeMode(mode);
    if (m_worldPanel) m_worldPanel->setThemeMode(mode);
}

void MainWindow::refreshAll() {
    m_mapWidget->setSelectedNation(m_selectedNationId);
    m_mapWidget->refresh();
    m_economyPanel->refresh();
    m_generalsPanel->refresh();
    m_sciencePanel->refresh();
    m_worldPanel->refresh();
    m_logPanel->refresh();
    updateKpiBar();
    updateInspector(m_selectedNationId);
    m_endTurnBtn->setEnabled(m_engine.status() == GameStatus::Running);
}

void MainWindow::updateKpiBar() {
    const Nation& p = m_engine.playerNation();
    m_kpiYear->setText(QStringLiteral("%1").arg(m_engine.currentYear()));
    m_kpiMoney->setText(QStringLiteral("$%1").arg(static_cast<int>(p.money)));
    m_kpiGrain->setText(QStringLiteral("%1 ($%2)").arg(p.grain).arg(m_engine.grainPrice(), 0, 'f', 2));
    m_kpiLand->setText(QString::number(p.land));
    m_kpiPop->setText(QString::number(p.totalPopulation()));
    m_kpiArmy->setText(QString::number(p.soldiers));
    m_kpiScience->setText(QString::number(p.totalScienceLevel()));
    m_kpiAlive->setText(QStringLiteral("%1 / %2").arg(m_engine.aliveNationCount()).arg(m_engine.nations().size()));
}

void MainWindow::updateInspector(int nationId) {
    if (nationId < 0 || nationId >= m_engine.nations().size()) return;
    const Nation& n = m_engine.nations()[nationId];
    const bool isPlayer = n.isHuman;
    const bool isNeighbor = m_engine.map().areNeighbors(m_engine.playerNationId(), n.id);

    QString badge = isPlayer ? QStringLiteral(" (Your Nation)")
                             : (!n.alive ? QStringLiteral(" (Eliminated)")
                                         : (isNeighbor ? QStringLiteral(" (Border Neighbor)") : QStringLiteral(" (Distant Rival)")));
    m_inspectorTitle->setText(QStringLiteral("%1%2").arg(n.name, badge));
    m_inspectorTitle->setStyleSheet(QStringLiteral("color: %1; font-weight: 700; font-size: 10.5pt;").arg(n.color.lighter(125).name()));

    if (!n.alive) {
        m_inspectorBody->setText(QStringLiteral("Conquered in %1.").arg(kStartingYear + n.eliminatedTurn));
        m_quickAttackBtn->setVisible(false);
        return;
    }

    m_inspectorBody->setText(QStringLiteral(
        "Land: <b>%1</b>  •  Pop: <b>%2</b>  •  Army: <b>%3</b>  •  Generals: <b>%4</b>  •  Science: <b>%5</b>  •  Score: <b>%6</b>")
        .arg(n.land).arg(n.totalPopulation()).arg(n.soldiers)
        .arg(n.aliveGeneralCount()).arg(n.totalScienceLevel()).arg(n.totalScore()));
    m_quickAttackBtn->setVisible(!isPlayer && isNeighbor && m_engine.status() == GameStatus::Running);
}

void MainWindow::onNewGame() {
    NewGameDialog dlg(this);
    if (dlg.exec() == QDialog::Accepted) {
        m_engine.newGame(dlg.config());
        m_selectedNationId = m_engine.playerNationId();
        refreshAll();
        statusBar()->showMessage(QStringLiteral("New campaign started! Year %1, %2 nations.")
            .arg(m_engine.currentYear()).arg(m_engine.nations().size()));
    }
}

void MainWindow::onSaveGame() {
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("Save Campaign"), QStringLiteral("campaign.general.json"),
        QStringLiteral("The General Saves (*.json)"));
    if (path.isEmpty()) return;

    QString err;
    if (Serialization::saveGame(m_engine, path, &err)) {
        statusBar()->showMessage(QStringLiteral("Game saved to %1").arg(path), 4000);
    } else {
        QMessageBox::warning(this, QStringLiteral("Save Failed"), err);
    }
}

void MainWindow::onLoadGame() {
    const QString path = QFileDialog::getOpenFileName(
        this, QStringLiteral("Load Campaign"), QString(),
        QStringLiteral("The General Saves (*.json);;All Files (*)"));
    if (path.isEmpty()) return;

    QString err;
    if (Serialization::loadGame(m_engine, path, &err)) {
        m_selectedNationId = m_engine.playerNationId();
        refreshAll();
        statusBar()->showMessage(QStringLiteral("Loaded campaign from %1").arg(path), 4000);
    } else {
        QMessageBox::warning(this, QStringLiteral("Load Failed"), err);
    }
}

void MainWindow::onEndTurn() {
    if (m_engine.status() != GameStatus::Running) return;

    m_engine.advanceTurn();
    refreshAll();

    const int battles = m_engine.lastTurnBattles().size();
    statusBar()->showMessage(
        QStringLiteral("Year %1 resolved — Weather ×%2, Grain $%3, %4 battle(s) fought.")
            .arg(m_engine.currentYear())
            .arg(m_engine.lastWeatherFactor(), 0, 'f', 2)
            .arg(m_engine.grainPrice(), 0, 'f', 2)
            .arg(battles));

    if (m_engine.status() == GameStatus::PlayerVictory) {
        const auto choice = QMessageBox::information(
            this, QStringLiteral("Victory!"),
            QStringLiteral("Congratulations! %1 conquered the entire continent in %2!\n\nFinal Score: %3\n\nStart a new campaign?")
                .arg(m_engine.playerNation().name)
                .arg(m_engine.currentYear())
                .arg(m_engine.playerNation().totalScore()),
            QMessageBox::Yes | QMessageBox::No);
        if (choice == QMessageBox::Yes) onNewGame();
    } else if (m_engine.status() == GameStatus::PlayerDefeat) {
        const auto choice = QMessageBox::warning(
            this, QStringLiteral("Empire Fallen"),
            QStringLiteral("%1 was defeated in %2.\n\nStart a new campaign?")
                .arg(m_engine.playerNation().name)
                .arg(m_engine.currentYear()),
            QMessageBox::Yes | QMessageBox::No);
        if (choice == QMessageBox::Yes) onNewGame();
    }
}

void MainWindow::onToggleTheme() {
    applyTheme(m_themeMode == Theme::Mode::Dark ? Theme::Mode::Light : Theme::Mode::Dark);
    refreshAll();
}

void MainWindow::onShowHelp() {
    QMessageBox::information(this, QStringLiteral("How to Play — The General"),
        QStringLiteral(
            "<h3>Core Gameplay Loop</h3>"
            "<ol>"
            "<li><b>Grain Economy:</b> Each turn you <i>sow</i> grain (limited by land &amp; peasants). Next year it harvests at <b>×2+</b> yield. Keep enough to feed your people or famine strikes! Sell surplus on the market for cash.</li>"
            "<li><b>Population:</b> Convert Citizens into <b>Soldiers</b> ($100) for war or <b>Scientists</b> ($120) for research. Balance tax rates and upkeep.</li>"
            "<li><b>Science (6 Tracks):</b> Allocate 100% of research across Population Density, Natural Growth, Agriculture, Finance, Army Health, and Scientific Level.</li>"
            "<li><b>Generals:</b> Hire from the Academy or commission custom generals. Assign them to <b>Attack</b> bordering neighbors, <b>Defend</b>, <b>Study</b>, or <b>Rest</b>. Higher <i>Speed</i> seizes more territory on victory!</li>"
            "<li><b>Simultaneous Turns:</b> Press <b>End Turn (F9)</b>. All nations resolve harvest, economy, research, and battles simultaneously.</li>"
            "</ol>"
            "<p><i>Tip: Double-click any bordering rival nation on the map to quickly prepare an attack order!</i></p>"));
}

void MainWindow::onShowAbout() {
    QMessageBox::about(this, QStringLiteral("About The General"),
        QStringLiteral(
            "<h3>The General — Modern Qt 6 Edition</h3>"
            "<p>A modern native Windows C++20 / Qt 6 port inspired by <b>The General</b> (<i>«Генерал»</i>, 1999) by NewGame Software / Dmitry Gusarov.</p>"
            "<p>Built with Qt %1 Widgets.</p>").arg(QString::fromLatin1(qVersion())));
}

void MainWindow::onOpenGodMode() {
    m_engine.setGodModeEnabled(true);
    setWindowTitle(QStringLiteral("The General — Modern Qt 6 Edition [GOD]"));
    GodModeDialog dlg(&m_engine, this);
    connect(&dlg, &GodModeDialog::stateChanged, this, [this]() {
        refreshAll();
        if (m_engine.status() == GameStatus::PlayerVictory) {
            statusBar()->showMessage(QStringLiteral("Victory achieved!"));
        }
    });
    dlg.exec();
    refreshAll();
}

} // namespace General
