#pragma once

#include "Combat.h"
#include "Types.h"
#include "WorldMap.h"

#include <QMap>
#include <QVector>
#include <random>

namespace General {

enum class GameStatus : int {
    Running = 0,
    PlayerVictory = 1,
    PlayerDefeat = 2
};

class GameEngine {
public:
    GameEngine();

    void newGame(const GameConfig& config);
    GameStatus status() const { return m_status; }

    int turn() const { return m_turn; }
    int currentYear() const { return kStartingYear + m_turn; }
    double grainPrice() const { return m_grainPrice; }
    double lastWeatherFactor() const { return m_lastWeather; }
    const GameConfig& config() const { return m_config; }

    const WorldMap& map() const { return m_map; }
    WorldMap& mapMutable() { return m_map; }

    const QVector<Nation>& nations() const { return m_nations; }
    QVector<Nation>& nationsMutable() { return m_nations; }

    Nation& playerNation() { return m_nations[m_playerNationId]; }
    const Nation& playerNation() const { return m_nations[m_playerNationId]; }
    int playerNationId() const { return m_playerNationId; }

    const QVector<HistoryPoint>& nationHistory(int nationId) const;
    const QVector<double>& grainPriceHistory() const { return m_grainPriceHistory; }
    const QVector<LogEntry>& logs() const { return m_logs; }
    const QVector<BattleVisual>& lastTurnBattles() const { return m_lastTurnBattles; }
    QVector<LogEntry> logsForTurn(int turn) const;

    // Player actions
    bool hireGeneralFromMarket(int nationId, int marketIndex, QString* errorOut = nullptr);
    bool hireCustomGeneral(int nationId, const GeneralUnit& spec, QString* errorOut = nullptr);
    bool dismissGeneral(int nationId, int generalId);
    void setScienceAllocation(int nationId, int trackIndex, int value);
    void equalizeScienceAllocation(int nationId);

    // Hidden god mode actions
    bool isGodModeEnabled() const { return m_godModeEnabled; }
    void setGodModeEnabled(bool enabled);
    void godAddResources(double money, int grain, int citizens, int soldiers, int scientists);
    void godBoostScience(int addLevels);
    void godSpawnLegendGeneral();
    void godRestoreMorale();
    void godSetInvincible(bool invincible);
    bool godAnnexNation(int targetNationId);
    bool godWeakenNation(int targetNationId);
    void godAnnexAllRivals();

    // Turn progression
    void advanceTurn();

    // Serialization helpers
    uint32_t rngSeed() const { return m_seed; }
    void loadState(
        const GameConfig& config,
        int turn,
        double grainPrice,
        double lastWeather,
        GameStatus status,
        int playerNationId,
        int nextGeneralId,
        uint32_t seed,
        const WorldMap& map,
        const QVector<Nation>& nations,
        const QVector<QVector<HistoryPoint>>& histories,
        const QVector<double>& grainPriceHistory,
        const QVector<LogEntry>& logs);
    const QVector<QVector<HistoryPoint>>& allHistories() const { return m_histories; }
    int nextGeneralId() const { return m_nextGeneralId; }

    int aliveNationCount() const;

private:
    void refreshHireMarket(Nation& n);
    void recordHistory();
    void applyEconomyAndScience(Nation& n, double weather, int& totalMarketDelta);
    void updateGeneralsAfterTurn(Nation& n);
    void updatePopulationGrowth(Nation& n, bool hadFamine);
    void clampPlayerPlan(Nation& n);

    GameConfig m_config;
    uint32_t m_seed = 0;
    std::mt19937 m_rng;

    int m_turn = 1;
    double m_grainPrice = 8.50;
    double m_lastWeather = 1.0;
    GameStatus m_status = GameStatus::Running;
    int m_playerNationId = 0;
    int m_nextGeneralId = 1;
    bool m_godModeEnabled = false;

    WorldMap m_map;
    QVector<Nation> m_nations;
    QVector<QVector<HistoryPoint>> m_histories;
    QVector<double> m_grainPriceHistory;
    QVector<LogEntry> m_logs;
    QVector<BattleVisual> m_lastTurnBattles;
};

} // namespace General
