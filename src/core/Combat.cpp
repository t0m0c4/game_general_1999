#include "Combat.h"

#include <algorithm>
#include <cmath>

namespace General::Combat {

namespace {

double healthBonus(const Nation& n) {
    const int lvl = n.science.level[static_cast<int>(ScienceTrack::ArmyHealth)];
    return 1.0 + (lvl - 1) * 0.11;
}

GeneralUnit* findGeneral(Nation& n, int genId) {
    for (auto& g : n.generals) {
        if (g.id == genId && g.alive) return &g;
    }
    return nullptr;
}

GeneralUnit* pickBestDefender(Nation& n) {
    GeneralUnit* best = nullptr;
    double bestScore = -1.0;
    for (auto& g : n.generals) {
        if (!g.alive) continue;
        if (g.order.type == GeneralOrderType::Attack) continue; // Out on campaign
        const double bonus = (g.order.type == GeneralOrderType::Defend) ? 1.15 : 0.85;
        const double score = (g.skill * 1.2 + g.morale * 0.8) * bonus;
        if (score > bestScore) {
            bestScore = score;
            best = &g;
        }
    }
    return best;
}

int committedAttackers(const Nation& n) {
    int sum = 0;
    for (const auto& g : n.generals) {
        if (g.alive && g.order.type == GeneralOrderType::Attack) {
            sum += std::max(0, g.order.assignedSoldiers);
        }
    }
    return sum;
}

struct PendingAttack {
    int attackerId = -1;
    int defenderId = -1;
    int generalId = -1;
    int soldiers = 0;
    int initiative = 0;
};

} // namespace

QVector<BattleResult> resolveAllBattles(
    QVector<Nation>& nations,
    WorldMap& map,
    std::mt19937& rng,
    int turn,
    QVector<LogEntry>& logs) {

    QVector<BattleResult> results;
    QVector<PendingAttack> attacks;

    // Collect valid attacks (ensure total assigned doesn't exceed available soldiers)
    for (auto& n : nations) {
        if (!n.alive) continue;
        int totalCommitted = committedAttackers(n);
        const double scale = (totalCommitted > n.soldiers && totalCommitted > 0)
                                 ? static_cast<double>(n.soldiers) / totalCommitted
                                 : 1.0;

        for (auto& g : n.generals) {
            if (!g.alive || g.order.type != GeneralOrderType::Attack) continue;
            const int targetId = g.order.targetNationId;
            if (targetId < 0 || targetId >= nations.size() || targetId == n.id) continue;
            if (!nations[targetId].alive) continue;
            if (!map.areNeighbors(n.id, targetId)) continue;

            const int force = static_cast<int>(std::floor(g.order.assignedSoldiers * scale));
            if (force <= 0) continue;

            std::uniform_int_distribution<int> initNoise(0, 15);
            attacks.append({n.id, targetId, g.id, force, g.speed + initNoise(rng)});
        }
    }

    // Higher speed general strikes first (classic General initiative advantage)
    std::sort(attacks.begin(), attacks.end(), [](const PendingAttack& a, const PendingAttack& b) {
        return a.initiative > b.initiative;
    });

    std::uniform_real_distribution<double> rollDist(0.86, 1.15);
    std::uniform_real_distribution<double> deathRoll(0.0, 1.0);

    for (const auto& atk : attacks) {
        Nation& attacker = nations[atk.attackerId];
        Nation& defender = nations[atk.defenderId];
        if (!attacker.alive || !defender.alive) continue;
        if (!map.areNeighbors(attacker.id, defender.id)) continue;

        GeneralUnit* atkGen = findGeneral(attacker, atk.generalId);
        if (!atkGen) continue;

        const int atkSoldiers = std::min(atk.soldiers, attacker.soldiers);
        if (atkSoldiers <= 0) continue;

        GeneralUnit* defGen = pickBestDefender(defender);

        // Garrison defending = defender's soldiers not currently attacking elsewhere
        int outOnAttack = committedAttackers(defender);
        int defSoldiers = std::max(0, defender.soldiers - static_cast<int>(outOnAttack * 0.5));
        defSoldiers = std::min(defSoldiers, defender.soldiers);

        // Calculate effective combat power
        const double atkMorale = 0.55 + (atkGen->morale / 100.0) * 0.65;
        const double atkSkill = 0.75 + (atkGen->skill / 100.0) * 0.80;
        const double atkSpeed = 0.90 + (atkGen->speed / 100.0) * 0.25;
        const double atkHealth = healthBonus(attacker);
        const double atkPower = atkSoldiers * atkMorale * atkSkill * atkSpeed * atkHealth * rollDist(rng);

        // Defender gets modest home-territory bonus (+12%)
        const double defMorale = defGen ? (0.55 + (defGen->morale / 100.0) * 0.65)
                                        : (0.50 + (defender.nationalMorale / 100.0) * 0.40);
        const double defSkill = defGen ? (0.75 + (defGen->skill / 100.0) * 0.78) : 0.72;
        const double defHealth = healthBonus(defender);
        const double defPower = std::max(1.0, defSoldiers * defMorale * defSkill * defHealth * 1.12 * rollDist(rng));

        // Even unguarded land has slight local militia resistance
        const double militiaPower = std::max(5.0, defender.land * 0.35);
        const double totalDefPower = defPower + militiaPower;

        BattleResult br;
        br.attackerNationId = attacker.id;
        br.defenderNationId = defender.id;
        br.attackerGeneralId = atkGen->id;
        br.attackerGeneralName = atkGen->name;
        br.defenderGeneralName = defGen ? defGen->name : QStringLiteral("Local Garrison");
        br.attackingSoldiers = atkSoldiers;
        br.defendingSoldiers = defSoldiers;

        const double ratio = attacker.godInvincible ? 10.0
                           : defender.godInvincible ? 0.05
                                                    : (atkPower / std::max(1.0, totalDefPower));
        br.attackerWon = (ratio >= 1.0);

        if (br.attackerWon) {
            const double defLossFrac = std::clamp(0.32 + (ratio - 1.0) * 0.28, 0.30, 0.82);
            const double atkLossFrac = attacker.godInvincible ? 0.0 : std::clamp(0.30 / std::max(0.7, ratio), 0.08, 0.48);
            br.defenderLosses = std::min(defender.soldiers, static_cast<int>(std::round(defSoldiers * defLossFrac)));
            br.attackerLosses = std::min(attacker.soldiers, static_cast<int>(std::round(atkSoldiers * atkLossFrac)));

            attacker.soldiers -= br.attackerLosses;
            defender.soldiers -= br.defenderLosses;

            // Classic General mechanic: Speed determines how much territory is overrun!
            const double speedFactor = 0.22 + (atkGen->speed / 100.0) * 0.42;
            const double marginFactor = std::clamp(0.55 + (ratio - 1.0) * 0.40, 0.55, 1.35);
            const int desiredLand = std::max(2, static_cast<int>(std::round(
                std::min(static_cast<double>(defender.land),
                         std::max(3.0, defender.land * 0.16 * speedFactor * marginFactor + (atkGen->speed / 12.0))))));

            br.landCaptured = map.transferBorderCells(attacker.id, defender.id, desiredLand, rng);
            attacker.land = map.countCells(attacker.id);
            defender.land = map.countCells(defender.id);

            // Plunder a fraction of captured grain & treasury proportional to land seized
            if (defender.land + br.landCaptured > 0) {
                const double share = std::clamp(static_cast<double>(br.landCaptured) / (defender.land + br.landCaptured), 0.0, 1.0);
                const int lootGrain = static_cast<int>(std::round(defender.grain * share * 0.35));
                const double lootMoney = std::max(0.0, defender.money) * share * 0.25;
                const int capturedCitizens = static_cast<int>(std::round(defender.citizens * share * 0.45));
                defender.grain = std::max(0, defender.grain - lootGrain);
                attacker.grain += lootGrain;
                defender.money -= lootMoney;
                attacker.money += lootMoney;
                defender.citizens = std::max(0, defender.citizens - capturedCitizens);
                attacker.citizens += capturedCitizens;
            }

            // General experience & morale
            atkGen->battlesWon++;
            atkGen->landConquered += br.landCaptured;
            atkGen->morale = std::clamp(atkGen->morale - 3.0, 15.0, 100.0); // net war fatigue after victory boost
            if (atkGen->intelligence >= 35 && deathRoll(rng) < (atkGen->intelligence / 180.0)) {
                atkGen->skill = std::min(100, atkGen->skill + 1);
            }
            if (defGen) {
                defGen->battlesLost++;
                defGen->morale = std::clamp(defGen->morale - 14.0, 10.0, 100.0);
                if (deathRoll(rng) < 0.04) {
                    defGen->alive = false;
                    br.defenderGeneralDied = true;
                }
            }

            attacker.totalBattlesWon++;
            defender.totalBattlesLost++;
            attacker.nationalMorale = std::min(100.0, attacker.nationalMorale + 2.5);
            defender.nationalMorale = std::max(15.0, defender.nationalMorale - 5.0);

            if (defender.land <= 0) {
                defender.alive = false;
                defender.eliminatedTurn = turn;
                defender.soldiers = 0;
                defender.scientists = 0;
                defender.citizens = 0;
                br.defenderEliminated = true;
            }

            logs.append({turn, kStartingYear + turn, LogCategory::Battle, attacker.id,
                QStringLiteral("%1 (Gen. %2, %3 troops) defeated %4 (%5 troops) — captured %6 land (losses: %7 vs %8).")
                    .arg(attacker.name, atkGen->name)
                    .arg(atkSoldiers)
                    .arg(defender.name)
                    .arg(defSoldiers)
                    .arg(br.landCaptured)
                    .arg(br.attackerLosses)
                    .arg(br.defenderLosses)});

            if (br.defenderEliminated) {
                logs.append({turn, kStartingYear + turn, LogCategory::Eliminated, defender.id,
                    QStringLiteral("%1 has been conquered and eliminated by %2!")
                        .arg(defender.name, attacker.name)});
            }
        } else {
            // Defender held the line!
            const double atkLossFrac = std::clamp(0.32 + (1.0 / std::max(0.25, ratio) - 1.0) * 0.22, 0.28, 0.78);
            const double defLossFrac = defender.godInvincible ? 0.0 : std::clamp(0.28 * ratio, 0.06, 0.44);
            br.attackerLosses = std::min(attacker.soldiers, static_cast<int>(std::round(atkSoldiers * atkLossFrac)));
            br.defenderLosses = std::min(defender.soldiers, static_cast<int>(std::round(defSoldiers * defLossFrac)));

            attacker.soldiers -= br.attackerLosses;
            defender.soldiers -= br.defenderLosses;

            atkGen->battlesLost++;
            atkGen->morale = std::clamp(atkGen->morale - 18.0, 10.0, 100.0);
            if (deathRoll(rng) < 0.045) {
                atkGen->alive = false;
                br.attackerGeneralDied = true;
            }
            if (defGen) {
                defGen->battlesWon++;
                defGen->morale = std::clamp(defGen->morale, 20.0, 100.0);
                if (defGen->intelligence >= 40 && deathRoll(rng) < (defGen->intelligence / 200.0)) {
                    defGen->skill = std::min(100, defGen->skill + 1);
                }
            }

            attacker.totalBattlesLost++;
            defender.totalBattlesWon++;
            attacker.nationalMorale = std::max(15.0, attacker.nationalMorale - 4.0);
            defender.nationalMorale = std::min(100.0, defender.nationalMorale + 3.0);

            logs.append({turn, kStartingYear + turn, LogCategory::Battle, attacker.id,
                QStringLiteral("%1 (Gen. %2, %3 troops) was repelled by %4 (%5 troops) — losses: %6 vs %7.")
                    .arg(attacker.name, atkGen->name)
                    .arg(atkSoldiers)
                    .arg(defender.name)
                    .arg(defSoldiers)
                    .arg(br.attackerLosses)
                    .arg(br.defenderLosses)});
        }

        if (br.attackerGeneralDied) {
            logs.append({turn, kStartingYear + turn, LogCategory::General, attacker.id,
                QStringLiteral("Gen. %1 of %2 fell in battle!").arg(atkGen->name, attacker.name)});
        }
        if (br.defenderGeneralDied && defGen) {
            logs.append({turn, kStartingYear + turn, LogCategory::General, defender.id,
                QStringLiteral("Gen. %1 of %2 fell defending the homeland!").arg(defGen->name, defender.name)});
        }

        results.append(br);
    }

    return results;
}

} // namespace General::Combat
