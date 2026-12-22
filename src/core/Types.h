#pragma once

#include <QColor>
#include <QString>
#include <QVector>
#include <algorithm>
#include <array>
#include <cstdint>

namespace General {

inline constexpr int kScienceCount = 6;
inline constexpr int kMinNations = 2;
inline constexpr int kMaxNations = 20;
inline constexpr int kStartingYear = 1900;

enum class ScienceTrack : int {
    PopulationDensity = 0,
    NaturalGrowth = 1,
    Agriculture = 2,
    Finance = 3,
    ArmyHealth = 4,
    ScienceLevel = 5
};

enum class Difficulty : int {
    Normal = 0,
    Classic = 1,
    Grandmaster = 2
};

enum class AiPersonality : int {
    Balanced = 0,
    Agrarian = 1,
    Scientific = 2,
    Militarist = 3,
    Opportunist = 4
};

enum class GeneralOrderType : int {
    Defend = 0,
    Attack = 1,
    Study = 2,
    Rest = 3
};

enum class StudyFocus : int {
    Skill = 0,
    Speed = 1,
    Intelligence = 2
};

enum class LogCategory : int {
    Info = 0,
    Economy = 1,
    Science = 2,
    Battle = 3,
    Victory = 4,
    Warning = 5,
    General = 6,
    Eliminated = 7
};

struct ScienceState {
    // Continuous progress; integer level = 1 + floor(level - 1)
    std::array<double, kScienceCount> points{};
    std::array<int, kScienceCount> level{1, 1, 1, 1, 1, 1};
    // Allocation percentages summing to 100
    std::array<int, kScienceCount> allocation{15, 15, 25, 15, 15, 15};
};

struct GeneralOrder {
    GeneralOrderType type = GeneralOrderType::Defend;
    int targetNationId = -1;
    int assignedSoldiers = 0;
    StudyFocus studyFocus = StudyFocus::Skill;
};

struct GeneralUnit {
    int id = 0;
    QString name;
    int age = 24;
    int skill = 40;        // 1..100 combat mastery
    int intelligence = 45; // 1..100 study & XP speed
    int speed = 40;        // 1..100 conquest speed & initiative
    double morale = 90.0;  // 0..100 combat effectiveness
    int battlesWon = 0;
    int battlesLost = 0;
    int landConquered = 0;
    bool alive = true;
    GeneralOrder order;
};

struct PlannedEconomy {
    int grainToSow = 0;
    int grainDeltaMarket = 0; // positive = buy, negative = sell
    int recruitSoldiers = 0;  // positive = recruit citizens->soldiers, negative = demobilize
    int recruitScientists = 0;// positive = recruit citizens->scientists, negative = dismiss
    double taxRate = 0.15;    // 0.05..0.35
};

struct Nation {
    int id = 0;
    QString name;
    QColor color;
    bool isHuman = false;
    bool alive = true;
    int eliminatedTurn = -1;
    AiPersonality personality = AiPersonality::Balanced;

    // Core resources
    int land = 0;         // Matches cell count on WorldMap
    double money = 12000.0;
    int grain = 800;
    int grainSownLastTurn = 0;

    // Population
    int citizens = 1600;
    int scientists = 40;
    int soldiers = 180;

    // Tech
    ScienceState science;

    // Military leadership
    QVector<GeneralUnit> generals;

    // Candidate pool refreshed every year
    QVector<GeneralUnit> hireMarket;

    // Player/AI turn orders
    PlannedEconomy plan;

    // Stats / counters
    int totalBattlesWon = 0;
    int totalBattlesLost = 0;
    int starvationYears = 0;
    double lastHarvest = 0.0;
    double lastTaxIncome = 0.0;
    double lastUpkeep = 0.0;
    double lastGrainIncome = 0.0;
    double nationalMorale = 85.0; // 0..100
    bool godInvincible = false;   // Hidden god mode flag (not serialized unless enabled)

    int totalPopulation() const { return citizens + scientists + soldiers; }
    int aliveGeneralCount() const {
        int c = 0;
        for (const auto& g : generals) {
            if (g.alive) ++c;
        }
        return c;
    }
    int totalScienceLevel() const {
        int sum = 0;
        for (int lvl : science.level) sum += lvl;
        return sum;
    }
    int totalScore() const {
        if (!alive) return 0;
        return static_cast<int>(land * 18.0
                                + totalPopulation() * 0.25
                                + soldiers * 2.5
                                + totalScienceLevel() * 140.0
                                + std::max(0.0, money) * 0.03
                                + aliveGeneralCount() * 180.0);
    }
};

struct HistoryPoint {
    int turn = 0;
    int land = 0;
    int population = 0;
    double money = 0.0;
    int soldiers = 0;
    int scienceTotal = 0;
    int grain = 0;
};

struct BattleVisual {
    int turn = 0;
    int attackerId = -1;
    int defenderId = -1;
    bool attackerWon = false;
    int landCaptured = 0;
};

struct LogEntry {
    int turn = 0;
    int year = kStartingYear;
    LogCategory category = LogCategory::Info;
    int nationId = -1; // -1 = global
    QString text;
};

struct GameConfig {
    QString playerNationName = QStringLiteral("Republic");
    QColor playerColor = QColor(46, 160, 220);
    int nationCount = 8;
    Difficulty difficulty = Difficulty::Classic;
    int mapWidth = 44;
    int mapHeight = 28;
    uint32_t seed = 0; // 0 = random
};

struct Forecast {
    double expectedHarvest = 0.0;
    int maxSowable = 0;
    int grainNeededToFeed = 0;
    int grainAfterMarketAndSow = 0;
    int expectedGrainSurplus = 0;
    double expectedTaxIncome = 0.0;
    double expectedGrainCash = 0.0;
    double expectedRecruitCost = 0.0;
    double expectedUpkeep = 0.0;
    double expectedStudyCost = 0.0;
    double projectedMoney = 0.0;
    int populationCap = 0;
    int projectedGrowth = 0;
    bool famineWarning = false;
    bool bankruptcyWarning = false;
};

} // namespace General
