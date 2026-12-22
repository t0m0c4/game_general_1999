#include "AiController.h"
#include "Economy.h"
#include "GameData.h"

#include <algorithm>
#include <cmath>

namespace General::AiController {

void planNationTurn(
    Nation& ai,
    const QVector<Nation>& allNations,
    const WorldMap& map,
    double grainPrice,
    Difficulty difficulty,
    int turn,
    std::mt19937& rng) {

    if (!ai.alive) return;

    // Reset previous plan
    ai.plan = PlannedEconomy{};
    ai.plan.taxRate = (ai.personality == AiPersonality::Militarist) ? 0.17 : 0.14;

    // Difficulty controls tactical sharpness (NOT resource cheating!)
    const double caution = (difficulty == Difficulty::Normal) ? 1.28
                         : (difficulty == Difficulty::Classic) ? 1.05
                                                               : 0.96;

    // 1. Science Allocation tailored to personality & phase
    if (turn <= 4) {
        ai.science.allocation = {15, 15, 32, 14, 6, 18};
    } else {
        switch (ai.personality) {
            case AiPersonality::Agrarian:
                ai.science.allocation = {18, 16, 30, 16, 8, 12};
                break;
            case AiPersonality::Scientific:
                ai.science.allocation = {14, 14, 18, 14, 10, 30};
                break;
            case AiPersonality::Militarist:
                ai.science.allocation = {12, 14, 18, 14, 28, 14};
                break;
            case AiPersonality::Opportunist:
                ai.science.allocation = {14, 15, 22, 18, 16, 15};
                break;
            default:
                ai.science.allocation = {16, 16, 22, 15, 15, 16};
                break;
        }
    }

    // 2. Smart Grain Strategy (never starve voluntarily!)
    const int needToFeed = Economy::grainNeededToFeed(ai);
    const int maxSow = Economy::maxSowableGrain(ai);
    const int safetyBuffer = static_cast<int>(std::ceil(needToFeed * 1.15));

    // Decide how much grain to sow for next harvest doubling
    int targetSow = std::min(maxSow, std::max(0, ai.grain - needToFeed));
    if (ai.grain < safetyBuffer + 120) {
        // Emergency buy if we can afford it
        const int deficit = (safetyBuffer + 180) - ai.grain;
        const int affordable = std::max(0, static_cast<int>(std::floor(ai.money * 0.65 / std::max(1.0, grainPrice))));
        const int buy = std::min(deficit, affordable);
        ai.plan.grainDeltaMarket = buy;
        targetSow = std::min(maxSow, std::max(0, ai.grain + buy - needToFeed));
    } else {
        // Sell surplus grain, selling more aggressively when prices are high
        const int surplusAfterSow = ai.grain - safetyBuffer - targetSow;
        if (surplusAfterSow > 0) {
            const double sellFrac = (grainPrice >= 10.5) ? 0.92 : (grainPrice >= 8.0 ? 0.65 : 0.35);
            ai.plan.grainDeltaMarket = -static_cast<int>(std::floor(surplusAfterSow * sellFrac));
        }
    }
    ai.plan.grainToSow = std::clamp(targetSow, 0, maxSow);

    // 3. Calculate available cash budget after market & expected upkeep
    const Forecast baseForecast = Economy::computeForecast(ai, grainPrice);
    double spendable = std::max(0.0, baseForecast.projectedMoney - 900.0);

    // 4. Hire a General if none alive or we are wealthy enough to expand
    const int aliveGens = ai.aliveGeneralCount();
    const int desiredGens = std::clamp(1 + ai.land / 65, 1, (difficulty == Difficulty::Normal) ? 2 : 4);
    if (aliveGens < desiredGens && !ai.hireMarket.isEmpty()) {
        int bestIdx = -1;
        double bestValue = -1.0;
        for (int i = 0; i < ai.hireMarket.size(); ++i) {
            const auto& cand = ai.hireMarket[i];
            const int cost = GameData::generalHireCost(cand);
            if (cost > spendable * 0.85 && aliveGens > 0) continue;
            if (cost > ai.money + std::max(0.0, baseForecast.expectedGrainCash) - 400.0) continue;
            const double score = (cand.skill * 1.3 + cand.speed * 1.2 + cand.intelligence * 0.9)
                               * (1.3 - std::max(0, cand.age - 20) * 0.012) / std::max(500.0, static_cast<double>(cost));
            if (score > bestValue) {
                bestValue = score;
                bestIdx = i;
            }
        }
        if (bestIdx >= 0) {
            const GeneralUnit hired = ai.hireMarket[bestIdx];
            const int cost = GameData::generalHireCost(hired);
            if (ai.money + std::max(0.0, baseForecast.expectedGrainCash) >= cost + 300.0) {
                ai.money -= cost;
                spendable = std::max(0.0, spendable - cost);
                ai.generals.append(hired);
                ai.hireMarket.remove(bestIdx);
            }
        }
    }

    // 5. Population specialization (Scientists vs Soldiers)
    const int neighbors = map.neighborsOf(ai.id).size();
    const int maxSafeRecruit = std::max(0, static_cast<int>(ai.citizens * 0.35));

    // Estimate strongest neighbor army
    int strongestNeighborArmy = 120;
    for (int nid : map.neighborsOf(ai.id)) {
        if (allNations[nid].alive) {
            strongestNeighborArmy = std::max(strongestNeighborArmy, allNations[nid].soldiers);
        }
    }

    double soldierTargetRatio = 0.14;
    double sciTargetRatio = 0.06;
    if (ai.personality == AiPersonality::Militarist) { soldierTargetRatio = 0.22; sciTargetRatio = 0.04; }
    if (ai.personality == AiPersonality::Scientific) { soldierTargetRatio = 0.12; sciTargetRatio = 0.11; }
    if (ai.personality == AiPersonality::Agrarian)   { soldierTargetRatio = 0.11; sciTargetRatio = 0.08; }

    const int desiredSoldiers = std::max(
        static_cast<int>(ai.totalPopulation() * soldierTargetRatio),
        static_cast<int>(strongestNeighborArmy * 0.72));
    const int desiredScientists = static_cast<int>(ai.totalPopulation() * sciTargetRatio);

    int needSoldiers = std::clamp(desiredSoldiers - ai.soldiers, 0, maxSafeRecruit);
    int needScientists = std::clamp(desiredScientists - ai.scientists, 0, maxSafeRecruit / 2);

    // Don't recruit into bankruptcy
    if (baseForecast.projectedMoney < 0.0 && ai.soldiers > 60) {
        const int disband = std::min(ai.soldiers - 40, static_cast<int>(std::ceil(-baseForecast.projectedMoney / 30.0)));
        ai.plan.recruitSoldiers = -std::max(0, disband);
    } else if (spendable > 350.0) {
        const double solBudget = spendable * (neighbors > 0 ? 0.62 : 0.30);
        const int canBuySol = static_cast<int>(std::floor(solBudget / Economy::kSoldierRecruitCost));
        ai.plan.recruitSoldiers = std::min(needSoldiers, canBuySol);
        spendable = std::max(0.0, spendable - ai.plan.recruitSoldiers * Economy::kSoldierRecruitCost);

        const int canBuySci = static_cast<int>(std::floor(spendable * 0.55 / Economy::kScientistRecruitCost));
        ai.plan.recruitScientists = std::min(needScientists, std::min(canBuySci, std::max(0, maxSafeRecruit - ai.plan.recruitSoldiers)));
    }

    // 6. General Orders: Attack weakest viable neighbor, Study, Rest, or Defend
    const QVector<int> adjIds = map.neighborsOf(ai.id);
    int bestTargetId = -1;
    double bestTargetScore = -1.0;

    for (int nid : adjIds) {
        const Nation& rival = allNations[nid];
        if (!rival.alive) continue;
        const double ratio = static_cast<double>(ai.soldiers) / std::max(30.0, static_cast<double>(rival.soldiers));
        if (ratio >= caution) {
            const double score = ratio * (1.0 + rival.land * 0.005);
            if (score > bestTargetScore) {
                bestTargetScore = score;
                bestTargetId = nid;
            }
        }
    }

    int remainingPool = ai.soldiers + std::max(0, ai.plan.recruitSoldiers);
    bool launchedAttack = false;
    std::uniform_real_distribution<double> roll(0.0, 1.0);

    for (auto& g : ai.generals) {
        if (!g.alive) continue;
        g.order = GeneralOrder{};

        if (g.morale < 52.0) {
            g.order.type = GeneralOrderType::Rest;
            continue;
        }

        if (!launchedAttack && bestTargetId >= 0 && turn >= 2 && remainingPool >= 90 && g.morale >= 68.0) {
            const double sendFrac = (ai.personality == AiPersonality::Militarist) ? 0.72 : 0.60;
            const int commit = std::min(remainingPool - 25, std::max(50, static_cast<int>(remainingPool * sendFrac)));
            if (commit >= 40) {
                g.order.type = GeneralOrderType::Attack;
                g.order.targetNationId = bestTargetId;
                g.order.assignedSoldiers = commit;
                remainingPool -= commit;
                launchedAttack = true;
                continue;
            }
        }

        // Train young/smart generals if we have spare treasury
        const double studyCost = GameData::generalStudyCost(g);
        if (g.age <= 50 && g.skill < 82 && spendable > studyCost + 450.0 && roll(rng) < 0.45) {
            g.order.type = GeneralOrderType::Study;
            g.order.studyFocus = (g.speed < g.skill - 10) ? StudyFocus::Speed : StudyFocus::Skill;
            spendable -= studyCost;
        } else if (g.morale < 80.0) {
            g.order.type = GeneralOrderType::Rest;
        } else {
            g.order.type = GeneralOrderType::Defend;
        }
    }
}

} // namespace General::AiController
