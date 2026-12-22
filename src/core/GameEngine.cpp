#include "GameEngine.h"
#include "AiController.h"
#include "Economy.h"
#include "GameData.h"

#include <algorithm>
#include <chrono>
#include <cmath>

namespace General {

GameEngine::GameEngine() {
    newGame(GameConfig{});
}

void GameEngine::newGame(const GameConfig& config) {
    m_config = config;
    m_config.nationCount = std::clamp(config.nationCount, kMinNations, kMaxNations);
    m_seed = (config.seed != 0)
               ? config.seed
               : static_cast<uint32_t>(std::chrono::high_resolution_clock::now().time_since_epoch().count() & 0xFFFFFFFFu);
    m_rng.seed(m_seed);

    m_turn = 1;
    m_grainPrice = 8.50;
    m_lastWeather = 1.0;
    m_status = GameStatus::Running;
    m_playerNationId = 0;
    m_nextGeneralId = 1;
    m_logs.clear();
    m_lastTurnBattles.clear();
    m_grainPriceHistory.clear();

    m_map.generate(m_config.mapWidth, m_config.mapHeight, m_config.nationCount, m_rng);
    const auto landCounts = m_map.nationLandCounts(m_config.nationCount);

    QStringList names = GameData::countryNames();
    QVector<QColor> colors = GameData::countryColors();

    // Shuffle AI names & colors while reserving player color/name
    QStringList aiNames;
    for (const QString& nm : names) {
        if (nm.compare(m_config.playerNationName, Qt::CaseInsensitive) != 0) {
            aiNames.append(nm);
        }
    }
    std::shuffle(aiNames.begin(), aiNames.end(), m_rng);

    QVector<QColor> aiColors;
    for (const QColor& c : colors) {
        const int dist = std::abs(c.red() - m_config.playerColor.red())
                       + std::abs(c.green() - m_config.playerColor.green())
                       + std::abs(c.blue() - m_config.playerColor.blue());
        if (dist > 60) aiColors.append(c);
    }

    m_nations.clear();
    m_nations.reserve(m_config.nationCount);
    m_histories.clear();
    m_histories.resize(m_config.nationCount);

    std::uniform_int_distribution<int> persDist(0, 4);

    for (int i = 0; i < m_config.nationCount; ++i) {
        Nation n;
        n.id = i;
        n.isHuman = (i == m_playerNationId);
        n.name = n.isHuman ? m_config.playerNationName.trimmed()
                           : (i - 1 < aiNames.size() ? aiNames[i - 1] : QStringLiteral("Nation %1").arg(i + 1));
        if (n.name.isEmpty()) n.name = QStringLiteral("Republic");
        n.color = n.isHuman ? m_config.playerColor
                            : (i - 1 < aiColors.size() ? aiColors[i - 1] : colors[i % colors.size()]);
        n.personality = n.isHuman ? AiPersonality::Balanced
                                  : static_cast<AiPersonality>(persDist(m_rng));
        n.alive = true;
        n.land = landCounts[i];
        n.money = 12000.0;
        n.grain = 1400;
        n.citizens = 1800;
        n.scientists = 45;
        n.soldiers = 200;
        n.science.allocation = {15, 15, 25, 15, 15, 15};

        // Everyone starts with 1 young capable General (classic fair start)
        GeneralUnit starter;
        starter.id = m_nextGeneralId++;
        starter.name = GameData::randomGeneralName(m_rng);
        starter.age = 24;
        starter.skill = 42;
        starter.intelligence = 46;
        starter.speed = 42;
        starter.morale = 92.0;
        starter.alive = true;
        starter.order.type = GeneralOrderType::Defend;
        n.generals.append(starter);

        // Pre-fill a sensible default sowing plan so new players see healthy numbers immediately
        n.plan.grainToSow = std::min(Economy::maxSowableGrain(n), 700);
        n.plan.taxRate = 0.15;

        refreshHireMarket(n);
        m_nations.append(n);
    }

    m_logs.append({m_turn, currentYear(), LogCategory::Info, -1,
        QStringLiteral("Year %1: %2 nations enter the contest for supremacy (seed %3, %4).")
            .arg(currentYear())
            .arg(m_config.nationCount)
            .arg(m_seed)
            .arg(GameData::difficultyName(m_config.difficulty))});

    recordHistory();
}

const QVector<HistoryPoint>& GameEngine::nationHistory(int nationId) const {
    static const QVector<HistoryPoint> kEmpty;
    if (nationId < 0 || nationId >= m_histories.size()) return kEmpty;
    return m_histories[nationId];
}

QVector<LogEntry> GameEngine::logsForTurn(int turn) const {
    QVector<LogEntry> out;
    for (const auto& entry : m_logs) {
        if (entry.turn == turn) out.append(entry);
    }
    return out;
}

void GameEngine::refreshHireMarket(Nation& n) {
    n.hireMarket.clear();
    if (!n.alive) return;
    n.hireMarket.append(GameData::generateCandidate(m_nextGeneralId++, m_rng, m_turn, false));
    n.hireMarket.append(GameData::generateCandidate(m_nextGeneralId++, m_rng, m_turn, false));
    n.hireMarket.append(GameData::generateCandidate(m_nextGeneralId++, m_rng, m_turn, false));
    n.hireMarket.append(GameData::generateCandidate(m_nextGeneralId++, m_rng, m_turn, true));
}

bool GameEngine::hireGeneralFromMarket(int nationId, int marketIndex, QString* errorOut) {
    if (nationId < 0 || nationId >= m_nations.size()) return false;
    Nation& n = m_nations[nationId];
    if (!n.alive || marketIndex < 0 || marketIndex >= n.hireMarket.size()) return false;

    const GeneralUnit cand = n.hireMarket[marketIndex];
    const int cost = GameData::generalHireCost(cand);
    if (n.money < cost) {
        if (errorOut) *errorOut = QStringLiteral("Not enough funds ($%1 required).").arg(cost);
        return false;
    }

    n.money -= cost;
    n.generals.append(cand);
    n.hireMarket.remove(marketIndex);

    m_logs.append({m_turn, currentYear(), LogCategory::General, nationId,
        QStringLiteral("%1 commissioned Gen. %2 (Age %3, Skill %4, Speed %5, Mind %6) for $%7.")
            .arg(n.name, cand.name)
            .arg(cand.age).arg(cand.skill).arg(cand.speed).arg(cand.intelligence)
            .arg(cost)});
    return true;
}

bool GameEngine::hireCustomGeneral(int nationId, const GeneralUnit& spec, QString* errorOut) {
    if (nationId < 0 || nationId >= m_nations.size()) return false;
    Nation& n = m_nations[nationId];
    if (!n.alive) return false;

    GeneralUnit g = spec;
    g.id = m_nextGeneralId++;
    if (g.name.trimmed().isEmpty()) g.name = GameData::randomGeneralName(m_rng);
    g.age = std::clamp(g.age, 18, 65);
    g.skill = std::clamp(g.skill, 10, 90);
    g.speed = std::clamp(g.speed, 10, 90);
    g.intelligence = std::clamp(g.intelligence, 10, 90);
    g.morale = 92.0;
    g.alive = true;
    g.order = GeneralOrder{};

    const int cost = GameData::generalHireCost(g);
    if (n.money < cost) {
        if (errorOut) *errorOut = QStringLiteral("Not enough funds ($%1 required).").arg(cost);
        return false;
    }

    n.money -= cost;
    n.generals.append(g);
    m_logs.append({m_turn, currentYear(), LogCategory::General, nationId,
        QStringLiteral("%1 recruited custom Gen. %2 (Age %3, Skill %4, Speed %5, Mind %6) for $%7.")
            .arg(n.name, g.name)
            .arg(g.age).arg(g.skill).arg(g.speed).arg(g.intelligence)
            .arg(cost)});
    return true;
}

bool GameEngine::dismissGeneral(int nationId, int generalId) {
    if (nationId < 0 || nationId >= m_nations.size()) return false;
    Nation& n = m_nations[nationId];
    for (int i = 0; i < n.generals.size(); ++i) {
        if (n.generals[i].id == generalId && n.generals[i].alive) {
            const QString nm = n.generals[i].name;
            n.generals.remove(i);
            m_logs.append({m_turn, currentYear(), LogCategory::General, nationId,
                QStringLiteral("%1 retired Gen. %2 from active duty.").arg(n.name, nm)});
            return true;
        }
    }
    return false;
}

void GameEngine::setScienceAllocation(int nationId, int trackIndex, int value) {
    if (nationId < 0 || nationId >= m_nations.size()) return;
    if (trackIndex < 0 || trackIndex >= kScienceCount) return;

    auto& alloc = m_nations[nationId].science.allocation;
    value = std::clamp(value, 0, 100);
    const int delta = value - alloc[trackIndex];
    alloc[trackIndex] = value;

    // Distribute -delta proportionally across the other tracks so sum is always 100
    int remaining = -delta;
    if (remaining != 0) {
        int guard = 0;
        while (remaining != 0 && guard < 200) {
            bool changed = false;
            for (int i = 0; i < kScienceCount && remaining != 0; ++i) {
                if (i == trackIndex) continue;
                if (remaining > 0 && alloc[i] < 100) {
                    alloc[i]++;
                    remaining--;
                    changed = true;
                } else if (remaining < 0 && alloc[i] > 0) {
                    alloc[i]--;
                    remaining++;
                    changed = true;
                }
            }
            if (!changed) break;
            ++guard;
        }
    }
}

void GameEngine::equalizeScienceAllocation(int nationId) {
    if (nationId < 0 || nationId >= m_nations.size()) return;
    m_nations[nationId].science.allocation = {17, 17, 17, 17, 16, 16};
}

void GameEngine::clampPlayerPlan(Nation& n) {
    n.plan.taxRate = std::clamp(n.plan.taxRate, 0.05, 0.35);

    // Clamp recruitment to available citizens / existing troops
    const int maxNew = std::max(0, n.citizens - 50);
    n.plan.recruitSoldiers = std::clamp(n.plan.recruitSoldiers, -n.soldiers, maxNew);
    const int remainingForSci = std::max(0, maxNew - std::max(0, n.plan.recruitSoldiers));
    n.plan.recruitScientists = std::clamp(n.plan.recruitScientists, -n.scientists, remainingForSci);

    // Clamp grain market sell to available stock
    n.plan.grainDeltaMarket = std::max(-n.grain, n.plan.grainDeltaMarket);
    if (n.plan.grainDeltaMarket > 0) {
        const int affordable = std::max(0, static_cast<int>(std::floor(std::max(0.0, n.money) / std::max(1.0, m_grainPrice))));
        n.plan.grainDeltaMarket = std::min(n.plan.grainDeltaMarket, affordable);
    }

    const int availGrain = std::max(0, n.grain + n.plan.grainDeltaMarket);
    n.plan.grainToSow = std::clamp(n.plan.grainToSow, 0, std::min(availGrain, Economy::maxSowableGrain(n)));
}

void GameEngine::applyEconomyAndScience(Nation& n, double weather, int& totalMarketDelta) {
    if (!n.alive) return;

    // 1. Harvest grain sown last turn (turn 1 sowing is harvested on turn 2)
    if (n.grainSownLastTurn > 0) {
        const double mult = Economy::harvestYieldMultiplier(n, weather);
        const int harvest = static_cast<int>(std::round(n.grainSownLastTurn * mult));
        n.lastHarvest = harvest;
        n.grain += harvest;
        if (n.isHuman) {
            m_logs.append({m_turn, currentYear(), LogCategory::Economy, n.id,
                QStringLiteral("Harvest yielded %1 grain (from %2 sown, weather ×%3).")
                    .arg(harvest).arg(n.grainSownLastTurn).arg(weather, 0, 'f', 2)});
        }
    } else {
        n.lastHarvest = 0.0;
    }

    // 2. Clamp plan safely & apply market trades
    clampPlayerPlan(n);
    const int trade = n.plan.grainDeltaMarket;
    if (trade != 0) {
        n.grain += trade;
        const double cash = -trade * m_grainPrice;
        n.money += cash;
        n.lastGrainIncome = cash;
        totalMarketDelta -= trade; // net grain sold increases supply
    } else {
        n.lastGrainIncome = 0.0;
    }

    // 3. Sow grain for next year's harvest
    const int sow = std::clamp(n.plan.grainToSow, 0, std::min(n.grain, Economy::maxSowableGrain(n)));
    n.grain -= sow;
    n.grainSownLastTurn = sow;

    // 4. Recruitment / Demobilization
    if (n.plan.recruitSoldiers != 0) {
        const double cost = Economy::recruitCostSoldiers(n.plan.recruitSoldiers);
        n.citizens -= n.plan.recruitSoldiers;
        n.soldiers += n.plan.recruitSoldiers;
        n.money -= cost;
    }
    if (n.plan.recruitScientists != 0) {
        const double cost = Economy::recruitCostScientists(n.plan.recruitScientists);
        n.citizens -= n.plan.recruitScientists;
        n.scientists += n.plan.recruitScientists;
        n.money -= cost;
    }

    // 5. Taxes, Upkeep & General Study tuition
    const double actualTax = n.citizens * (14.0 * n.plan.taxRate) * Economy::financeMultiplier(n);
    const double upkeep = n.soldiers * Economy::soldierUpkeepUnit(n)
                        + n.scientists * Economy::scientistUpkeepUnit(n);
    const double study = Economy::totalStudyCost(n);

    n.lastTaxIncome = actualTax;
    n.lastUpkeep = upkeep + study;
    n.money += actualTax - upkeep - study;

    // Handle bankruptcy/deficit gracefully with desertion penalty
    if (n.money < 0.0 && !n.godInvincible) {
        n.nationalMorale = std::max(10.0, n.nationalMorale - 8.0);
        const int desert = std::min(n.soldiers, std::max(5, static_cast<int>(std::ceil(-n.money / 60.0))));
        n.soldiers -= desert;
        n.citizens += desert;
        if (n.isHuman) {
            m_logs.append({m_turn, currentYear(), LogCategory::Warning, n.id,
                QStringLiteral("Treasury deficit ($%1)! %2 unpaid soldiers deserted back to civilian life.")
                    .arg(static_cast<int>(n.money)).arg(desert)});
        }
    }

    // 6. Feed population
    const int need = static_cast<int>(std::ceil(
        n.citizens * Economy::kGrainPerCitizen
        + n.scientists * Economy::kGrainPerScientist
        + n.soldiers * Economy::kGrainPerSoldier));

    bool famine = false;
    if (n.godInvincible) {
        n.grain = std::max(n.grain - need, 0);
        n.nationalMorale = 100.0;
    } else if (n.grain >= need) {
        n.grain -= need;
        n.nationalMorale = std::min(100.0, n.nationalMorale + 1.5);
    } else {
        famine = true;
        const int deficit = need - n.grain;
        n.grain = 0;
        n.starvationYears++;
        n.nationalMorale = std::max(10.0, n.nationalMorale - 14.0);
        const int deathsCit = std::min(n.citizens, std::max(10, deficit * 2));
        const int deathsSol = std::min(n.soldiers, std::max(2, deficit / 4));
        const int deathsSci = std::min(n.scientists, std::max(1, deficit / 8));
        n.citizens = std::max(0, n.citizens - deathsCit);
        n.soldiers = std::max(0, n.soldiers - deathsSol);
        n.scientists = std::max(0, n.scientists - deathsSci);
        m_logs.append({m_turn, currentYear(), LogCategory::Warning, n.id,
            QStringLiteral("FAMINE in %1! Short %2 grain — lost %3 citizens, %4 soldiers, %5 scientists.")
                .arg(n.name).arg(deficit).arg(deathsCit).arg(deathsSol).arg(deathsSci)});
    }

    // 7. Science Research
    const double totalPts = Economy::sciencePointsPerTurn(n);
    for (int t = 0; t < kScienceCount; ++t) {
        const double share = totalPts * (n.science.allocation[t] / 100.0);
        n.science.points[t] += share;
        int req = Economy::sciencePointsRequiredForNextLevel(n.science.level[t]);
        while (n.science.points[t] >= req && n.science.level[t] < 30) {
            n.science.points[t] -= req;
            n.science.level[t]++;
            req = Economy::sciencePointsRequiredForNextLevel(n.science.level[t]);
            if (n.isHuman) {
                m_logs.append({m_turn, currentYear(), LogCategory::Science, n.id,
                    QStringLiteral("Breakthrough! %1 reached Level %2.")
                        .arg(GameData::scienceTrackName(static_cast<ScienceTrack>(t)))
                        .arg(n.science.level[t])});
            }
        }
    }

    // 8. Population growth
    updatePopulationGrowth(n, famine);
}

void GameEngine::updatePopulationGrowth(Nation& n, bool hadFamine) {
    if (!n.alive || hadFamine) return;
    const int cap = Economy::populationCap(n);
    const int total = n.totalPopulation();
    if (total >= cap) return;

    const int growthLvl = n.science.level[static_cast<int>(ScienceTrack::NaturalGrowth)];
    double rate = 0.032 + (growthLvl - 1) * 0.011;
    if (n.plan.taxRate > 0.22) rate -= 0.012;
    if (n.plan.taxRate < 0.12) rate += 0.008;
    rate = std::max(0.008, rate);

    const int gain = std::min(cap - total, std::max(1, static_cast<int>(std::round(total * rate))));
    n.citizens += gain;
}

void GameEngine::updateGeneralsAfterTurn(Nation& n) {
    if (!n.alive) return;
    std::uniform_real_distribution<double> roll(0.0, 1.0);

    for (auto& g : n.generals) {
        if (!g.alive) continue;

        g.age++;

        // Morale recovery depends on orders & youth
        const double youthRec = std::clamp(1.25 - (g.age - 20) * 0.01, 0.70, 1.25);
        if (g.order.type == GeneralOrderType::Rest) {
            g.morale = std::min(100.0, g.morale + 14.0 * youthRec);
        } else if (g.order.type == GeneralOrderType::Defend) {
            g.morale = std::min(100.0, g.morale + 6.0 * youthRec);
        } else if (g.order.type == GeneralOrderType::Study) {
            g.morale = std::min(100.0, g.morale + 4.0 * youthRec);
            const int gain = std::max(1, static_cast<int>(std::round(1.5 + g.intelligence / 28.0)));
            switch (g.order.studyFocus) {
                case StudyFocus::Skill:
                    g.skill = std::min(100, g.skill + gain);
                    break;
                case StudyFocus::Speed:
                    g.speed = std::min(100, g.speed + gain);
                    break;
                case StudyFocus::Intelligence:
                    g.intelligence = std::min(100, g.intelligence + std::max(1, gain - 1));
                    break;
            }
            if (n.isHuman) {
                const QString statName = (g.order.studyFocus == StudyFocus::Skill) ? QStringLiteral("Skill")
                                       : (g.order.studyFocus == StudyFocus::Speed) ? QStringLiteral("Speed")
                                                                                   : QStringLiteral("Intelligence");
                m_logs.append({m_turn, currentYear(), LogCategory::General, n.id,
                    QStringLiteral("Gen. %1 completed studies (+%2 %3).").arg(g.name).arg(gain).arg(statName)});
            }
        }

        // Old age mortality (accelerated above age 58)
        if (g.age >= 58 && !n.godInvincible) {
            const double deathChance = std::min(0.45, (g.age - 57) * 0.032);
            if (roll(m_rng) < deathChance) {
                g.alive = false;
                m_logs.append({m_turn, currentYear(), LogCategory::General, n.id,
                    QStringLiteral("Gen. %1 of %2 passed away at age %3.").arg(g.name, n.name).arg(g.age)});
            }
        }

        // Reset attack orders after resolution so players don't accidentally repeat doomed attacks
        if (g.order.type == GeneralOrderType::Attack) {
            g.order.type = GeneralOrderType::Defend;
            g.order.targetNationId = -1;
            g.order.assignedSoldiers = 0;
        }
    }

    // Prune fallen generals from active roster
    n.generals.erase(
        std::remove_if(n.generals.begin(), n.generals.end(), [](const GeneralUnit& g) { return !g.alive; }),
        n.generals.end());
}

void GameEngine::advanceTurn() {
    if (m_status != GameStatus::Running) return;

    m_lastTurnBattles.clear();

    // 1. AI plans its turn fairly (same rules, same visibility!)
    for (auto& n : m_nations) {
        if (!n.isHuman && n.alive) {
            AiController::planNationTurn(n, m_nations, m_map, m_grainPrice, m_config.difficulty, m_turn, m_rng);
        }
    }

    // Advance calendar to the resolving year
    m_turn++;

    // Weather affects everyone equally (0.88 .. 1.14)
    std::uniform_real_distribution<double> weatherDist(0.88, 1.14);
    m_lastWeather = std::round(weatherDist(m_rng) * 100.0) / 100.0;

    // 2. Economy, harvest, upkeep, feeding, science, growth
    int totalMarketDelta = 0;
    for (auto& n : m_nations) {
        if (n.alive) {
            applyEconomyAndScience(n, m_lastWeather, totalMarketDelta);
        }
    }

    // 3. Simultaneous Combat Resolution
    const auto battles = Combat::resolveAllBattles(m_nations, m_map, m_rng, m_turn, m_logs);
    for (const auto& br : battles) {
        m_lastTurnBattles.append({m_turn, br.attackerNationId, br.defenderNationId, br.attackerWon, br.landCaptured});
    }

    // 4. General aging, study, morale drift & market refresh
    for (auto& n : m_nations) {
        if (!n.alive) continue;
        updateGeneralsAfterTurn(n);
        refreshHireMarket(n);
        // Reset one-shot trade/recruit inputs for the player so they don't accidentally double-buy next year
        if (n.isHuman) {
            n.plan.grainDeltaMarket = 0;
            n.plan.recruitSoldiers = 0;
            n.plan.recruitScientists = 0;
            const int autoSow = std::min(Economy::maxSowableGrain(n),
                                         std::max(0, n.grain - Economy::grainNeededToFeed(n)));
            n.plan.grainToSow = autoSow;
        }
    }

    // 5. Update dynamic grain price
    m_grainPrice = Economy::nextGrainPrice(m_grainPrice, totalMarketDelta, m_rng);

    // 6. Check victory / defeat
    const int aliveCount = aliveNationCount();
    if (!playerNation().alive) {
        m_status = GameStatus::PlayerDefeat;
        m_logs.append({m_turn, currentYear(), LogCategory::Eliminated, m_playerNationId,
            QStringLiteral("Your empire has fallen in %1. Better luck in your next campaign!").arg(currentYear())});
    } else if (aliveCount == 1) {
        m_status = GameStatus::PlayerVictory;
        m_logs.append({m_turn, currentYear(), LogCategory::Victory, m_playerNationId,
            QStringLiteral("VICTORY! %1 united the entire continent in %2!").arg(playerNation().name).arg(currentYear())});
    }

    recordHistory();
}

void GameEngine::recordHistory() {
    m_grainPriceHistory.append(m_grainPrice);
    for (int i = 0; i < m_nations.size(); ++i) {
        const Nation& n = m_nations[i];
        HistoryPoint hp;
        hp.turn = m_turn;
        hp.land = n.alive ? n.land : 0;
        hp.population = n.alive ? n.totalPopulation() : 0;
        hp.money = n.alive ? n.money : 0.0;
        hp.soldiers = n.alive ? n.soldiers : 0;
        hp.scienceTotal = n.alive ? n.totalScienceLevel() : 0;
        hp.grain = n.alive ? n.grain : 0;
        m_histories[i].append(hp);
    }
}

int GameEngine::aliveNationCount() const {
    int c = 0;
    for (const auto& n : m_nations) {
        if (n.alive) ++c;
    }
    return c;
}

void GameEngine::loadState(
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
    const QVector<LogEntry>& logs) {

    m_config = config;
    m_turn = turn;
    m_grainPrice = grainPrice;
    m_lastWeather = lastWeather;
    m_status = status;
    m_playerNationId = playerNationId;
    m_nextGeneralId = nextGeneralId;
    m_seed = seed;
    m_rng.seed(seed ^ static_cast<uint32_t>(turn * 2654435761u));
    m_map = map;
    m_nations = nations;
    m_histories = histories;
    m_grainPriceHistory = grainPriceHistory;
    m_logs = logs;
    m_lastTurnBattles.clear();
}

void GameEngine::setGodModeEnabled(bool enabled) {
    m_godModeEnabled = enabled;
    if (!enabled) {
        playerNation().godInvincible = false;
    }
}

void GameEngine::godAddResources(double money, int grain, int citizens, int soldiers, int scientists) {
    Nation& p = playerNation();
    if (!p.alive) return;
    p.money += money;
    p.grain += grain;
    p.citizens += citizens;
    p.soldiers += soldiers;
    p.scientists += scientists;
}

void GameEngine::godBoostScience(int addLevels) {
    Nation& p = playerNation();
    if (!p.alive) return;
    for (int i = 0; i < kScienceCount; ++i) {
        p.science.level[i] = std::clamp(p.science.level[i] + addLevels, 1, 30);
    }
}

void GameEngine::godSpawnLegendGeneral() {
    Nation& p = playerNation();
    if (!p.alive) return;
    GeneralUnit legend;
    legend.id = m_nextGeneralId++;
    legend.name = QStringLiteral("Archon ") + GameData::randomGeneralName(m_rng);
    legend.age = 20;
    legend.skill = 99;
    legend.speed = 99;
    legend.intelligence = 99;
    legend.morale = 100.0;
    legend.alive = true;
    legend.order.type = GeneralOrderType::Defend;
    p.generals.append(legend);
}

void GameEngine::godRestoreMorale() {
    Nation& p = playerNation();
    if (!p.alive) return;
    p.nationalMorale = 100.0;
    for (auto& g : p.generals) {
        if (g.alive) g.morale = 100.0;
    }
}

void GameEngine::godSetInvincible(bool invincible) {
    Nation& p = playerNation();
    p.godInvincible = invincible;
    if (invincible) m_godModeEnabled = true;
}

bool GameEngine::godAnnexNation(int targetNationId) {
    if (targetNationId < 0 || targetNationId >= m_nations.size() || targetNationId == m_playerNationId) {
        return false;
    }
    Nation& p = playerNation();
    Nation& target = m_nations[targetNationId];
    if (!p.alive || !target.alive) return false;

    for (int y = 0; y < m_map.height(); ++y) {
        for (int x = 0; x < m_map.width(); ++x) {
            if (m_map.cellOwner(x, y) == targetNationId) {
                m_map.setCellOwner(x, y, m_playerNationId);
            }
        }
    }
    p.land = m_map.countCells(m_playerNationId);
    p.grain += target.grain;
    p.money += std::max(0.0, target.money);
    p.citizens += target.citizens;

    target.land = 0;
    target.grain = 0;
    target.money = 0.0;
    target.citizens = 0;
    target.soldiers = 0;
    target.scientists = 0;
    target.alive = false;
    target.eliminatedTurn = m_turn;

    m_logs.append({m_turn, currentYear(), LogCategory::Eliminated, targetNationId,
        QStringLiteral("%1 surrendered completely to %2.").arg(target.name, p.name)});

    if (aliveNationCount() == 1) {
        m_status = GameStatus::PlayerVictory;
    }
    return true;
}

bool GameEngine::godWeakenNation(int targetNationId) {
    if (targetNationId < 0 || targetNationId >= m_nations.size() || targetNationId == m_playerNationId) {
        return false;
    }
    Nation& target = m_nations[targetNationId];
    if (!target.alive) return false;
    target.soldiers = std::max(10, target.soldiers / 4);
    target.grain = std::max(0, target.grain / 4);
    target.money *= 0.25;
    target.nationalMorale = 25.0;
    for (auto& g : target.generals) g.morale = 25.0;
    return true;
}

void GameEngine::godAnnexAllRivals() {
    for (int i = 0; i < m_nations.size(); ++i) {
        if (i != m_playerNationId && m_nations[i].alive) {
            godAnnexNation(i);
        }
    }
}

} // namespace General
