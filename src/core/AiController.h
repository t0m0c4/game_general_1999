#pragma once

#include "Types.h"
#include "WorldMap.h"

#include <random>

namespace General::AiController {

void planNationTurn(
    Nation& ai,
    const QVector<Nation>& allNations,
    const WorldMap& map,
    double grainPrice,
    Difficulty difficulty,
    int turn,
    std::mt19937& rng);

} // namespace General::AiController
