#pragma once

#include "Types.h"
#include <random>

namespace General::Economy {

inline constexpr double kSoldierRecruitCost = 100.0;
inline constexpr double kScientistRecruitCost = 120.0;
inline constexpr double kSoldierUpkeep = 16.0;
inline constexpr double kScientistUpkeep = 22.0;
inline constexpr double kGrainPerCitizen = 0.20;
inline constexpr double kGrainPerScientist = 0.25;
inline constexpr double kGrainPerSoldier = 0.35;

int maxSowableGrain(const Nation& n);
int grainNeededToFeed(const Nation& n);
int populationCap(const Nation& n);
double agricultureMultiplier(const Nation& n);
double financeMultiplier(const Nation& n);
double harvestYieldMultiplier(const Nation& n, double weatherFactor = 1.0);
double soldierUpkeepUnit(const Nation& n);
double scientistUpkeepUnit(const Nation& n);
double recruitCostSoldiers(int delta);
double recruitCostScientists(int delta);
double totalStudyCost(const Nation& n);
double expectedTaxIncome(const Nation& n);
double sciencePointsPerTurn(const Nation& n);
int sciencePointsRequiredForNextLevel(int currentLevel);
Forecast computeForecast(const Nation& n, double grainPrice, double expectedWeather = 1.0);
double nextGrainPrice(double currentPrice, int totalSurplusDelta, std::mt19937& rng);

} // namespace General::Economy
