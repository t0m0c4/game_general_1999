#include "core/Economy.h"
#include "core/GameData.h"
#include "core/GameEngine.h"
#include "core/Serialization.h"

#include <QCoreApplication>
#include <QTemporaryFile>
#include <cstdlib>
#include <iostream>

#define TEST_CHECK(expr)                                                                     \
    do {                                                                                     \
        if (!(expr)) {                                                                       \
            std::cerr << "Test check failed at line " << __LINE__ << ": " #expr << '\n';     \
            std::abort();                                                                    \
        }                                                                                    \
    } while (false)

using namespace General;

int main(int argc, char* argv[]) {
    QCoreApplication app(argc, argv);

    // 1. Test fair equal start on deterministic seed
    GameConfig cfg;
    cfg.playerNationName = QStringLiteral("TestRepublic");
    cfg.nationCount = 6;
    cfg.difficulty = Difficulty::Classic;
    cfg.seed = 421337;
    cfg.mapWidth = 40;
    cfg.mapHeight = 26;

    GameEngine engine;
    engine.newGame(cfg);

    TEST_CHECK(engine.nations().size() == 6);
    const int expectedLand = engine.nations()[0].land;
    TEST_CHECK(expectedLand > 10);
    for (const auto& n : engine.nations()) {
        TEST_CHECK(n.alive);
        TEST_CHECK(n.land == expectedLand);
        TEST_CHECK(n.aliveGeneralCount() == 1);
    }

    // 2. Test science allocation normalization always sums to 100
    engine.setScienceAllocation(0, 2, 60);
    int sum = 0;
    for (int a : engine.playerNation().science.allocation) sum += a;
    TEST_CHECK(sum == 100);

    // 3. Test custom general hiring
    GeneralUnit spec;
    spec.name = QStringLiteral("Alex Mercer");
    spec.age = 22;
    spec.skill = 50;
    spec.speed = 55;
    spec.intelligence = 50;
    const double moneyBefore = engine.playerNation().money;
    QString err;
    TEST_CHECK(engine.hireCustomGeneral(0, spec, &err));
    TEST_CHECK(engine.playerNation().money < moneyBefore);
    TEST_CHECK(engine.playerNation().aliveGeneralCount() == 2);

    // 4. Test grain economy cycle over multiple turns (harvest doubling!)
    engine.playerNation().plan.grainToSow = 500;
    engine.playerNation().plan.grainDeltaMarket = 0;
    engine.advanceTurn(); // sows 500
    TEST_CHECK(engine.turn() == 2);
    TEST_CHECK(engine.playerNation().grainSownLastTurn == 500);
    engine.advanceTurn(); // harvests ~1000
    TEST_CHECK(engine.turn() == 3);
    TEST_CHECK(engine.playerNation().lastHarvest >= 800.0);

    // 5. Run 25 simulated turns and verify invariants (map cell counts match nation.land)
    for (int i = 0; i < 25 && engine.status() == GameStatus::Running; ++i) {
        engine.advanceTurn();
        for (const auto& n : engine.nations()) {
            const int mapCells = engine.map().countCells(n.id);
            TEST_CHECK(mapCells == n.land);
            if (!n.alive) TEST_CHECK(n.land == 0);
        }
    }

    // 6. Test Save / Load round-trip
    QTemporaryFile tmp;
    TEST_CHECK(tmp.open());
    const QString savePath = tmp.fileName();
    tmp.close();

    TEST_CHECK(Serialization::saveGame(engine, savePath, &err));

    GameEngine loaded;
    TEST_CHECK(Serialization::loadGame(loaded, savePath, &err));
    TEST_CHECK(loaded.turn() == engine.turn());
    TEST_CHECK(loaded.nations().size() == engine.nations().size());
    TEST_CHECK(loaded.playerNation().land == engine.playerNation().land);
    TEST_CHECK(loaded.map().rawCells() == engine.map().rawCells());

    // 7. Test hidden god mode actions on a fresh campaign
    GameEngine godEngine;
    godEngine.newGame(cfg);
    godEngine.setGodModeEnabled(true);
    godEngine.godSetInvincible(true);
    const double cashBefore = godEngine.playerNation().money;
    godEngine.godAddResources(50000.0, 5000, 1000, 1000, 200);
    TEST_CHECK(godEngine.playerNation().money == cashBefore + 50000.0);
    godEngine.godSpawnLegendGeneral();
    bool hasLegend = false;
    for (const auto& g : godEngine.playerNation().generals) {
        if (g.skill == 99 && g.speed == 99 && g.intelligence == 99) hasLegend = true;
    }
    TEST_CHECK(hasLegend);
    const int agBefore = godEngine.playerNation().science.level[static_cast<int>(ScienceTrack::Agriculture)];
    godEngine.godBoostScience(3);
    TEST_CHECK(godEngine.playerNation().science.level[static_cast<int>(ScienceTrack::Agriculture)] == agBefore + 3);

    // Attack a neighbor with invincibility active -> must win with 0 losses
    const auto nbrs = godEngine.map().neighborsOf(godEngine.playerNationId());
    TEST_CHECK(!nbrs.isEmpty());
    auto& lead = godEngine.playerNation().generals.last();
    lead.order.type = GeneralOrderType::Attack;
    lead.order.targetNationId = nbrs.first();
    lead.order.assignedSoldiers = 100;
    const int armyBefore = godEngine.playerNation().soldiers;
    godEngine.advanceTurn();
    TEST_CHECK(godEngine.playerNation().soldiers >= armyBefore);
    TEST_CHECK(godEngine.playerNation().totalBattlesWon >= 1);

    godEngine.godAnnexAllRivals();
    TEST_CHECK(godEngine.aliveNationCount() == 1);
    TEST_CHECK(godEngine.status() == GameStatus::PlayerVictory);

    std::cout << "All core simulation tests passed! (Final turn=" << engine.turn()
              << ", alive nations=" << engine.aliveNationCount() << ")\n";
    return 0;
}
