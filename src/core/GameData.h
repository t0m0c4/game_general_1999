#pragma once

#include "Types.h"
#include <QColor>
#include <QString>
#include <QStringList>
#include <random>

namespace General::GameData {

QStringList countryNames();
QVector<QColor> countryColors();
QString randomGeneralName(std::mt19937& rng);
QString scienceTrackName(ScienceTrack track);
QString scienceTrackDescription(ScienceTrack track);
QString personalityName(AiPersonality personality);
QString difficultyName(Difficulty difficulty);
GeneralUnit generateCandidate(int id, std::mt19937& rng, int turn, bool elite = false);
int generalHireCost(const GeneralUnit& g);
int generalStudyCost(const GeneralUnit& g);

} // namespace General::GameData
