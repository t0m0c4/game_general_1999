#pragma once

#include "GameEngine.h"
#include <QString>

namespace General::Serialization {

bool saveGame(const GameEngine& engine, const QString& filePath, QString* errorOut = nullptr);
bool loadGame(GameEngine& engine, const QString& filePath, QString* errorOut = nullptr);

} // namespace General::Serialization
