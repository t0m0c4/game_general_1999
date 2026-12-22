#include "GameData.h"

#include <algorithm>
#include <cmath>

namespace General::GameData {

QStringList countryNames() {
    return {
        QStringLiteral("Russia"),
        QStringLiteral("Germany"),
        QStringLiteral("France"),
        QStringLiteral("Britain"),
        QStringLiteral("Japan"),
        QStringLiteral("China"),
        QStringLiteral("USA"),
        QStringLiteral("Italy"),
        QStringLiteral("Spain"),
        QStringLiteral("Poland"),
        QStringLiteral("Sweden"),
        QStringLiteral("Austria"),
        QStringLiteral("Turkey"),
        QStringLiteral("India"),
        QStringLiteral("Brazil"),
        QStringLiteral("Egypt"),
        QStringLiteral("Greece"),
        QStringLiteral("Persia"),
        QStringLiteral("Canada"),
        QStringLiteral("Korea")
    };
}

QVector<QColor> countryColors() {
    return {
        QColor(46, 158, 224),   // cerulean blue
        QColor(219, 76, 76),    // crimson
        QColor(72, 187, 120),   // emerald
        QColor(232, 168, 56),   // amber gold
        QColor(156, 102, 224),  // royal violet
        QColor(235, 114, 62),   // terracotta
        QColor(56, 196, 196),   // teal
        QColor(224, 96, 168),   // rose
        QColor(150, 194, 62),   // olive lime
        QColor(112, 134, 232),  // indigo
        QColor(204, 146, 92),   // bronze
        QColor(138, 178, 204),  // steel blue
        QColor(186, 68, 104),   // wine
        QColor(68, 148, 112),   // pine
        QColor(212, 198, 72),   // ochre
        QColor(120, 96, 168),   // plum
        QColor(204, 104, 104),  // salmon
        QColor(82, 152, 184),   // fjord
        QColor(168, 168, 124),  // khaki
        QColor(106, 204, 164)   // mint
    };
}

QString randomGeneralName(std::mt19937& rng) {
    static const QStringList kFirst = {
        QStringLiteral("Alexander"), QStringLiteral("Marcus"), QStringLiteral("Viktor"),
        QStringLiteral("Elena"), QStringLiteral("Heinrich"), QStringLiteral("Dmitry"),
        QStringLiteral("Arthur"), QStringLiteral("Sofia"), QStringLiteral("Julian"),
        QStringLiteral("Ivan"), QStringLiteral("Claire"), QStringLiteral("Taro"),
        QStringLiteral("Karim"), QStringLiteral("Lukas"), QStringLiteral("Nadia"),
        QStringLiteral("Stefan"), QStringLiteral("Henrik"), QStringLiteral("Mateo"),
        QStringLiteral("Oleg"), QStringLiteral("Anton"), QStringLiteral("Mikhail"),
        QStringLiteral("Friedrich"), QStringLiteral("Konrad"), QStringLiteral("Tomas")
    };
    static const QStringList kLast = {
        QStringLiteral("Suvorov"), QStringLiteral("Vance"), QStringLiteral("Keller"),
        QStringLiteral("Volkov"), QStringLiteral("Moreau"), QStringLiteral("Sato"),
        QStringLiteral("Mercer"), QStringLiteral("Lindholm"), QStringLiteral("Novak"),
        QStringLiteral("Petrov"), QStringLiteral("Albrecht"), QStringLiteral("Romero"),
        QStringLiteral("Haldane"), QStringLiteral("Orlov"), QStringLiteral("Kovacs"),
        QStringLiteral("Bauer"), QStringLiteral("Takahashi"), QStringLiteral("Valdez"),
        QStringLiteral("Morozov"), QStringLiteral("Lang"), QStringLiteral("Korsakov"),
        QStringLiteral("Richter"), QStringLiteral("Sokolov"), QStringLiteral("Bramwell")
    };
    std::uniform_int_distribution<int> d1(0, kFirst.size() - 1);
    std::uniform_int_distribution<int> d2(0, kLast.size() - 1);
    return kFirst[d1(rng)] + QLatin1Char(' ') + kLast[d2(rng)];
}

QString scienceTrackName(ScienceTrack track) {
    switch (track) {
        case ScienceTrack::PopulationDensity: return QStringLiteral("Population Density");
        case ScienceTrack::NaturalGrowth:     return QStringLiteral("Natural Growth");
        case ScienceTrack::Agriculture:       return QStringLiteral("Agriculture");
        case ScienceTrack::Finance:           return QStringLiteral("Finance");
        case ScienceTrack::ArmyHealth:        return QStringLiteral("Army Health");
        case ScienceTrack::ScienceLevel:      return QStringLiteral("Scientific Level");
    }
    return {};
}

QString scienceTrackDescription(ScienceTrack track) {
    switch (track) {
        case ScienceTrack::PopulationDensity: return QStringLiteral("Raises maximum citizens your territory can hold.");
        case ScienceTrack::NaturalGrowth:     return QStringLiteral("Increases yearly population birth rate.");
        case ScienceTrack::Agriculture:       return QStringLiteral("Boosts max grain sown and harvest yield.");
        case ScienceTrack::Finance:           return QStringLiteral("Improves tax revenue and lowers upkeep.");
        case ScienceTrack::ArmyHealth:        return QStringLiteral("Reduces battle losses and boosts combat stamina.");
        case ScienceTrack::ScienceLevel:      return QStringLiteral("Multiplies all research output across tracks.");
    }
    return {};
}

QString personalityName(AiPersonality p) {
    switch (p) {
        case AiPersonality::Balanced:    return QStringLiteral("Balanced");
        case AiPersonality::Agrarian:    return QStringLiteral("Agrarian");
        case AiPersonality::Scientific:  return QStringLiteral("Scientific");
        case AiPersonality::Militarist:  return QStringLiteral("Militarist");
        case AiPersonality::Opportunist: return QStringLiteral("Opportunist");
    }
    return QStringLiteral("Balanced");
}

QString difficultyName(Difficulty d) {
    switch (d) {
        case Difficulty::Normal:      return QStringLiteral("Normal");
        case Difficulty::Classic:     return QStringLiteral("Classic Tough");
        case Difficulty::Grandmaster: return QStringLiteral("Grandmaster");
    }
    return QStringLiteral("Classic Tough");
}

GeneralUnit generateCandidate(int id, std::mt19937& rng, int turn, bool elite) {
    GeneralUnit g;
    g.id = id;
    g.name = randomGeneralName(rng);
    const int ageMin = elite ? 24 : 19;
    const int ageMax = elite ? 42 : 48;
    std::uniform_int_distribution<int> ageDist(ageMin, ageMax);
    g.age = ageDist(rng);

    const int eraBonus = std::min(18, turn / 3);
    const int baseMin = (elite ? 48 : 26) + eraBonus / 2;
    const int baseMax = (elite ? 74 : 58) + eraBonus;
    std::uniform_int_distribution<int> statDist(baseMin, baseMax);

    g.skill = std::clamp(statDist(rng), 10, 95);
    g.intelligence = std::clamp(statDist(rng), 10, 95);
    g.speed = std::clamp(statDist(rng), 10, 95);
    g.morale = elite ? 95.0 : 88.0;
    g.alive = true;
    return g;
}

int generalHireCost(const GeneralUnit& g) {
    const double statScore = (g.skill * 1.15 + g.speed * 1.05 + g.intelligence * 0.95);
    const double youthFactor = std::clamp(1.38 - (g.age - 18) * 0.015, 0.72, 1.38);
    const double raw = (statScore * statScore) * 0.19 * youthFactor + 600.0;
    return static_cast<int>(std::round(raw / 50.0) * 50.0);
}

int generalStudyCost(const GeneralUnit& g) {
    return 350 + (g.skill + g.speed + g.intelligence) * 3;
}

} // namespace General::GameData
