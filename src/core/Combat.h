#pragma once

#include "Types.h"
#include "WorldMap.h"

#include <QVector>
#include <random>

namespace General::Combat {

struct BattleResult {
    int attackerNationId = -1;
    int defenderNationId = -1;
    int attackerGeneralId = -1;
    QString attackerGeneralName;
    QString defenderGeneralName;
    int attackingSoldiers = 0;
    int defendingSoldiers = 0;
    int attackerLosses = 0;
    int defenderLosses = 0;
    bool attackerWon = false;
    int landCaptured = 0;
    bool defenderEliminated = false;
    bool attackerGeneralDied = false;
    bool defenderGeneralDied = false;
};

QVector<BattleResult> resolveAllBattles(
    QVector<Nation>& nations,
    WorldMap& map,
    std::mt19937& rng,
    int turn,
    QVector<LogEntry>& logs);

} // namespace General::Combat
