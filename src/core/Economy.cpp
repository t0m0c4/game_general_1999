#include "Economy.h"
#include "GameData.h"

#include <algorithm>
#include <cmath>
#include <random>

namespace General::Economy {

double agricultureMultiplier(const Nation& n) {
    const int lvl = n.science.level[static_cast<int>(ScienceTrack::Agriculture)];
    return 1.0 + (lvl - 1) * 0.14;
}

double financeMultiplier(const Nation& n) {
    const int lvl = n.science.level[static_cast<int>(ScienceTrack::Finance)];
    return 1.0 + (lvl - 1) * 0.13;
}

int maxSowableGrain(const Nation& n) {
    // Classic General constraint: limited by BOTH territory and peasant labor
    const double landCap = n.land * 14.0 * agricultureMultiplier(n);
    const double laborCap = std::max(0, n.citizens) * 0.85 * (1.0 + (n.science.level[static_cast<int>(ScienceTrack::Agriculture)] - 1) * 0.08);
    return std::max(0, static_cast<int>(std::floor(std::min(landCap, laborCap))));
}

int grainNeededToFeed(const Nation& n) {
    const int projectedSoldiers = std::max(0, n.soldiers + n.plan.recruitSoldiers);
    const int projectedScientists = std::max(0, n.scientists + n.plan.recruitScientists);
    const int projectedCitizens = std::max(0, n.citizens - n.plan.recruitSoldiers - n.plan.recruitScientists);
    const double need = projectedCitizens * kGrainPerCitizen
                      + projectedScientists * kGrainPerScientist
                      + projectedSoldiers * kGrainPerSoldier;
    return std::max(0, static_cast<int>(std::ceil(need)));
}

int populationCap(const Nation& n) {
    const int densityLvl = n.science.level[static_cast<int>(ScienceTrack::PopulationDensity)];
    return static_cast<int>(std::round(n.land * (36.0 + (densityLvl - 1) * 14.0)));
}

double harvestYieldMultiplier(const Nation& n, double weatherFactor) {
    // Classic General: sown grain doubles each harvest, enhanced by agriculture science
    const int agLvl = n.science.level[static_cast<int>(ScienceTrack::Agriculture)];
    return (2.0 + (agLvl - 1) * 0.15) * weatherFactor;
}

double soldierUpkeepUnit(const Nation& n) {
    const int finLvl = n.science.level[static_cast<int>(ScienceTrack::Finance)];
    return kSoldierUpkeep * std::max(0.55, 1.0 - (finLvl - 1) * 0.05);
}

double scientistUpkeepUnit(const Nation& n) {
    const int finLvl = n.science.level[static_cast<int>(ScienceTrack::Finance)];
    return kScientistUpkeep * std::max(0.55, 1.0 - (finLvl - 1) * 0.05);
}

double recruitCostSoldiers(int delta) {
    if (delta > 0) return delta * kSoldierRecruitCost;
    return delta * 20.0; // Refund small severance when demobilizing
}

double recruitCostScientists(int delta) {
    if (delta > 0) return delta * kScientistRecruitCost;
    return delta * 25.0;
}

double totalStudyCost(const Nation& n) {
    double sum = 0.0;
    for (const auto& g : n.generals) {
        if (g.alive && g.order.type == GeneralOrderType::Study) {
            sum += GameData::generalStudyCost(g);
        }
    }
    return sum;
}

double expectedTaxIncome(const Nation& n) {
    const int projectedCitizens = std::max(0, n.citizens - n.plan.recruitSoldiers - n.plan.recruitScientists);
    const double basePerCitizen = 14.0 * n.plan.taxRate; // at 15% tax -> ~2.1$ per citizen
    return projectedCitizens * basePerCitizen * financeMultiplier(n);
}

double sciencePointsPerTurn(const Nation& n) {
    const int sciLvl = n.science.level[static_cast<int>(ScienceTrack::ScienceLevel)];
    const double mult = 1.0 + (sciLvl - 1) * 0.22;
    return n.scientists * 1.15 * mult;
}

int sciencePointsRequiredForNextLevel(int currentLevel) {
    return static_cast<int>(std::round(95.0 * std::pow(1.42, currentLevel - 1)));
}

Forecast computeForecast(const Nation& n, double grainPrice, double expectedWeather) {
    Forecast f;
    f.maxSowable = maxSowableGrain(n);
    f.expectedHarvest = n.plan.grainToSow * harvestYieldMultiplier(n, expectedWeather);
    f.grainNeededToFeed = grainNeededToFeed(n);

    // Market delta: + buys grain, - sells grain
    const int availableBeforeFeed = n.grain + n.plan.grainDeltaMarket;
    const int actualSow = std::clamp(n.plan.grainToSow, 0, std::min(f.maxSowable, std::max(0, availableBeforeFeed)));
    f.grainAfterMarketAndSow = availableBeforeFeed - actualSow;
    f.expectedGrainSurplus = f.grainAfterMarketAndSow - f.grainNeededToFeed;
    f.famineWarning = (f.expectedGrainSurplus < 0);

    f.expectedTaxIncome = expectedTaxIncome(n);
    f.expectedGrainCash = -n.plan.grainDeltaMarket * grainPrice; // selling gives positive cash
    f.expectedRecruitCost = recruitCostSoldiers(n.plan.recruitSoldiers) + recruitCostScientists(n.plan.recruitScientists);
    f.expectedStudyCost = totalStudyCost(n);

    const int projSoldiers = std::max(0, n.soldiers + n.plan.recruitSoldiers);
    const int projScientists = std::max(0, n.scientists + n.plan.recruitScientists);
    f.expectedUpkeep = projSoldiers * soldierUpkeepUnit(n) + projScientists * scientistUpkeepUnit(n);

    f.projectedMoney = n.money
                     + f.expectedTaxIncome
                     + f.expectedGrainCash
                     - f.expectedRecruitCost
                     - f.expectedUpkeep
                     - f.expectedStudyCost;
    f.bankruptcyWarning = (f.projectedMoney < 0.0);

    f.populationCap = populationCap(n);
    const int growthLvl = n.science.level[static_cast<int>(ScienceTrack::NaturalGrowth)];
    const double growthRate = 0.032 + (growthLvl - 1) * 0.011;
    const int taxPenalty = (n.plan.taxRate > 0.22) ? -1 : 0;
    const double effectiveRate = std::max(0.008, growthRate + taxPenalty * 0.012);
    const int currentPop = n.totalPopulation();
    if (f.famineWarning) {
        f.projectedGrowth = f.expectedGrainSurplus * 2;
    } else if (currentPop < f.populationCap) {
        f.projectedGrowth = std::min(f.populationCap - currentPop, static_cast<int>(std::round(currentPop * effectiveRate)));
    } else {
        f.projectedGrowth = 0;
    }

    return f;
}

double nextGrainPrice(double currentPrice, int totalSurplusDelta, std::mt19937& rng) {
    // Classic dynamic grain price oscillating around $5.50 - $13.50
    std::normal_distribution<double> noise(0.0, 0.75);
    const double meanReversion = (8.8 - currentPrice) * 0.22;
    const double marketPressure = -std::clamp(totalSurplusDelta / 4500.0, -1.8, 1.8);
    const double next = currentPrice + meanReversion + marketPressure + noise(rng);
    return std::clamp(std::round(next * 100.0) / 100.0, 3.50, 18.00);
}

} // namespace General::Economy
