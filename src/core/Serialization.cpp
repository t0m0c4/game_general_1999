#include "Serialization.h"

#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

namespace General::Serialization {

namespace {

QJsonObject generalToJson(const GeneralUnit& g) {
    QJsonObject o;
    o[QStringLiteral("id")] = g.id;
    o[QStringLiteral("name")] = g.name;
    o[QStringLiteral("age")] = g.age;
    o[QStringLiteral("skill")] = g.skill;
    o[QStringLiteral("intelligence")] = g.intelligence;
    o[QStringLiteral("speed")] = g.speed;
    o[QStringLiteral("morale")] = g.morale;
    o[QStringLiteral("battlesWon")] = g.battlesWon;
    o[QStringLiteral("battlesLost")] = g.battlesLost;
    o[QStringLiteral("landConquered")] = g.landConquered;
    o[QStringLiteral("alive")] = g.alive;
    QJsonObject ord;
    ord[QStringLiteral("type")] = static_cast<int>(g.order.type);
    ord[QStringLiteral("target")] = g.order.targetNationId;
    ord[QStringLiteral("soldiers")] = g.order.assignedSoldiers;
    ord[QStringLiteral("focus")] = static_cast<int>(g.order.studyFocus);
    o[QStringLiteral("order")] = ord;
    return o;
}

GeneralUnit generalFromJson(const QJsonObject& o) {
    GeneralUnit g;
    g.id = o[QStringLiteral("id")].toInt();
    g.name = o[QStringLiteral("name")].toString();
    g.age = o[QStringLiteral("age")].toInt(25);
    g.skill = o[QStringLiteral("skill")].toInt(40);
    g.intelligence = o[QStringLiteral("intelligence")].toInt(40);
    g.speed = o[QStringLiteral("speed")].toInt(40);
    g.morale = o[QStringLiteral("morale")].toDouble(90.0);
    g.battlesWon = o[QStringLiteral("battlesWon")].toInt();
    g.battlesLost = o[QStringLiteral("battlesLost")].toInt();
    g.landConquered = o[QStringLiteral("landConquered")].toInt();
    g.alive = o[QStringLiteral("alive")].toBool(true);
    const QJsonObject ord = o[QStringLiteral("order")].toObject();
    g.order.type = static_cast<GeneralOrderType>(ord[QStringLiteral("type")].toInt());
    g.order.targetNationId = ord[QStringLiteral("target")].toInt(-1);
    g.order.assignedSoldiers = ord[QStringLiteral("soldiers")].toInt(0);
    g.order.studyFocus = static_cast<StudyFocus>(ord[QStringLiteral("focus")].toInt());
    return g;
}

} // namespace

bool saveGame(const GameEngine& engine, const QString& filePath, QString* errorOut) {
    QJsonObject root;
    root[QStringLiteral("version")] = 1;
    root[QStringLiteral("turn")] = engine.turn();
    root[QStringLiteral("grainPrice")] = engine.grainPrice();
    root[QStringLiteral("lastWeather")] = engine.lastWeatherFactor();
    root[QStringLiteral("status")] = static_cast<int>(engine.status());
    root[QStringLiteral("playerNationId")] = engine.playerNationId();
    root[QStringLiteral("nextGeneralId")] = engine.nextGeneralId();
    root[QStringLiteral("seed")] = static_cast<qint64>(engine.rngSeed());

    const auto& cfg = engine.config();
    QJsonObject cfgObj;
    cfgObj[QStringLiteral("playerNationName")] = cfg.playerNationName;
    cfgObj[QStringLiteral("playerColor")] = cfg.playerColor.name(QColor::HexRgb);
    cfgObj[QStringLiteral("nationCount")] = cfg.nationCount;
    cfgObj[QStringLiteral("difficulty")] = static_cast<int>(cfg.difficulty);
    cfgObj[QStringLiteral("mapWidth")] = cfg.mapWidth;
    cfgObj[QStringLiteral("mapHeight")] = cfg.mapHeight;
    cfgObj[QStringLiteral("seed")] = static_cast<qint64>(cfg.seed);
    root[QStringLiteral("config")] = cfgObj;

    QJsonObject mapObj;
    mapObj[QStringLiteral("width")] = engine.map().width();
    mapObj[QStringLiteral("height")] = engine.map().height();
    QJsonArray cellsArr;
    for (int c : engine.map().rawCells()) cellsArr.append(c);
    mapObj[QStringLiteral("cells")] = cellsArr;
    root[QStringLiteral("map")] = mapObj;

    QJsonArray nationsArr;
    for (const auto& n : engine.nations()) {
        QJsonObject no;
        no[QStringLiteral("id")] = n.id;
        no[QStringLiteral("name")] = n.name;
        no[QStringLiteral("color")] = n.color.name(QColor::HexRgb);
        no[QStringLiteral("isHuman")] = n.isHuman;
        no[QStringLiteral("alive")] = n.alive;
        no[QStringLiteral("eliminatedTurn")] = n.eliminatedTurn;
        no[QStringLiteral("personality")] = static_cast<int>(n.personality);
        no[QStringLiteral("land")] = n.land;
        no[QStringLiteral("money")] = n.money;
        no[QStringLiteral("grain")] = n.grain;
        no[QStringLiteral("grainSownLastTurn")] = n.grainSownLastTurn;
        no[QStringLiteral("citizens")] = n.citizens;
        no[QStringLiteral("scientists")] = n.scientists;
        no[QStringLiteral("soldiers")] = n.soldiers;
        no[QStringLiteral("totalBattlesWon")] = n.totalBattlesWon;
        no[QStringLiteral("totalBattlesLost")] = n.totalBattlesLost;
        no[QStringLiteral("starvationYears")] = n.starvationYears;
        no[QStringLiteral("nationalMorale")] = n.nationalMorale;
        no[QStringLiteral("lastHarvest")] = n.lastHarvest;
        no[QStringLiteral("lastTaxIncome")] = n.lastTaxIncome;
        no[QStringLiteral("lastUpkeep")] = n.lastUpkeep;
        no[QStringLiteral("lastGrainIncome")] = n.lastGrainIncome;

        QJsonArray sciPts, sciLvl, sciAlloc;
        for (int i = 0; i < kScienceCount; ++i) {
            sciPts.append(n.science.points[i]);
            sciLvl.append(n.science.level[i]);
            sciAlloc.append(n.science.allocation[i]);
        }
        no[QStringLiteral("sciPoints")] = sciPts;
        no[QStringLiteral("sciLevel")] = sciLvl;
        no[QStringLiteral("sciAlloc")] = sciAlloc;

        QJsonObject pl;
        pl[QStringLiteral("grainToSow")] = n.plan.grainToSow;
        pl[QStringLiteral("grainDeltaMarket")] = n.plan.grainDeltaMarket;
        pl[QStringLiteral("recruitSoldiers")] = n.plan.recruitSoldiers;
        pl[QStringLiteral("recruitScientists")] = n.plan.recruitScientists;
        pl[QStringLiteral("taxRate")] = n.plan.taxRate;
        no[QStringLiteral("plan")] = pl;

        QJsonArray gens, mkt;
        for (const auto& g : n.generals) gens.append(generalToJson(g));
        for (const auto& g : n.hireMarket) mkt.append(generalToJson(g));
        no[QStringLiteral("generals")] = gens;
        no[QStringLiteral("hireMarket")] = mkt;
        nationsArr.append(no);
    }
    root[QStringLiteral("nations")] = nationsArr;

    QJsonArray histArr;
    for (const auto& nh : engine.allHistories()) {
        QJsonArray arr;
        for (const auto& hp : nh) {
            QJsonObject hpo;
            hpo[QStringLiteral("t")] = hp.turn;
            hpo[QStringLiteral("l")] = hp.land;
            hpo[QStringLiteral("p")] = hp.population;
            hpo[QStringLiteral("m")] = hp.money;
            hpo[QStringLiteral("s")] = hp.soldiers;
            hpo[QStringLiteral("sc")] = hp.scienceTotal;
            hpo[QStringLiteral("g")] = hp.grain;
            arr.append(hpo);
        }
        histArr.append(arr);
    }
    root[QStringLiteral("histories")] = histArr;

    QJsonArray gpHist;
    for (double p : engine.grainPriceHistory()) gpHist.append(p);
    root[QStringLiteral("grainPriceHistory")] = gpHist;

    QJsonArray logsArr;
    for (const auto& entry : engine.logs()) {
        QJsonObject lo;
        lo[QStringLiteral("t")] = entry.turn;
        lo[QStringLiteral("y")] = entry.year;
        lo[QStringLiteral("c")] = static_cast<int>(entry.category);
        lo[QStringLiteral("n")] = entry.nationId;
        lo[QStringLiteral("msg")] = entry.text;
        logsArr.append(lo);
    }
    root[QStringLiteral("logs")] = logsArr;

    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        if (errorOut) *errorOut = file.errorString();
        return false;
    }
    file.write(QJsonDocument(root).toJson(QJsonDocument::Compact));
    return true;
}

bool loadGame(GameEngine& engine, const QString& filePath, QString* errorOut) {
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly)) {
        if (errorOut) *errorOut = file.errorString();
        return false;
    }

    QJsonParseError pe;
    const QJsonDocument doc = QJsonDocument::fromJson(file.readAll(), &pe);
    if (pe.error != QJsonParseError::NoError || !doc.isObject()) {
        if (errorOut) *errorOut = QStringLiteral("Invalid save file: %1").arg(pe.errorString());
        return false;
    }

    const QJsonObject root = doc.object();
    const QJsonObject cfgObj = root[QStringLiteral("config")].toObject();
    GameConfig cfg;
    cfg.playerNationName = cfgObj[QStringLiteral("playerNationName")].toString(QStringLiteral("Republic"));
    cfg.playerColor = QColor(cfgObj[QStringLiteral("playerColor")].toString(QStringLiteral("#2ea0dc")));
    cfg.nationCount = cfgObj[QStringLiteral("nationCount")].toInt(8);
    cfg.difficulty = static_cast<Difficulty>(cfgObj[QStringLiteral("difficulty")].toInt(1));
    cfg.mapWidth = cfgObj[QStringLiteral("mapWidth")].toInt(44);
    cfg.mapHeight = cfgObj[QStringLiteral("mapHeight")].toInt(28);
    cfg.seed = static_cast<uint32_t>(cfgObj[QStringLiteral("seed")].toInteger());

    const QJsonObject mapObj = root[QStringLiteral("map")].toObject();
    const int mw = mapObj[QStringLiteral("width")].toInt();
    const int mh = mapObj[QStringLiteral("height")].toInt();
    QVector<int> cells;
    for (const auto& v : mapObj[QStringLiteral("cells")].toArray()) cells.append(v.toInt());
    if (mw <= 0 || mh <= 0 || cells.size() != mw * mh) {
        if (errorOut) *errorOut = QStringLiteral("Corrupted map data in save file.");
        return false;
    }
    WorldMap map;
    map.setRawCells(mw, mh, cells);

    QVector<Nation> nations;
    for (const auto& nv : root[QStringLiteral("nations")].toArray()) {
        const QJsonObject no = nv.toObject();
        Nation n;
        n.id = no[QStringLiteral("id")].toInt();
        n.name = no[QStringLiteral("name")].toString();
        n.color = QColor(no[QStringLiteral("color")].toString());
        n.isHuman = no[QStringLiteral("isHuman")].toBool();
        n.alive = no[QStringLiteral("alive")].toBool(true);
        n.eliminatedTurn = no[QStringLiteral("eliminatedTurn")].toInt(-1);
        n.personality = static_cast<AiPersonality>(no[QStringLiteral("personality")].toInt());
        n.land = no[QStringLiteral("land")].toInt();
        n.money = no[QStringLiteral("money")].toDouble();
        n.grain = no[QStringLiteral("grain")].toInt();
        n.grainSownLastTurn = no[QStringLiteral("grainSownLastTurn")].toInt();
        n.citizens = no[QStringLiteral("citizens")].toInt();
        n.scientists = no[QStringLiteral("scientists")].toInt();
        n.soldiers = no[QStringLiteral("soldiers")].toInt();
        n.totalBattlesWon = no[QStringLiteral("totalBattlesWon")].toInt();
        n.totalBattlesLost = no[QStringLiteral("totalBattlesLost")].toInt();
        n.starvationYears = no[QStringLiteral("starvationYears")].toInt();
        n.nationalMorale = no[QStringLiteral("nationalMorale")].toDouble(85.0);
        n.lastHarvest = no[QStringLiteral("lastHarvest")].toDouble();
        n.lastTaxIncome = no[QStringLiteral("lastTaxIncome")].toDouble();
        n.lastUpkeep = no[QStringLiteral("lastUpkeep")].toDouble();
        n.lastGrainIncome = no[QStringLiteral("lastGrainIncome")].toDouble();

        const auto sciPts = no[QStringLiteral("sciPoints")].toArray();
        const auto sciLvl = no[QStringLiteral("sciLevel")].toArray();
        const auto sciAlloc = no[QStringLiteral("sciAlloc")].toArray();
        for (int i = 0; i < kScienceCount; ++i) {
            if (i < sciPts.size()) n.science.points[i] = sciPts[i].toDouble();
            if (i < sciLvl.size()) n.science.level[i] = sciLvl[i].toInt(1);
            if (i < sciAlloc.size()) n.science.allocation[i] = sciAlloc[i].toInt(15);
        }

        const QJsonObject pl = no[QStringLiteral("plan")].toObject();
        n.plan.grainToSow = pl[QStringLiteral("grainToSow")].toInt();
        n.plan.grainDeltaMarket = pl[QStringLiteral("grainDeltaMarket")].toInt();
        n.plan.recruitSoldiers = pl[QStringLiteral("recruitSoldiers")].toInt();
        n.plan.recruitScientists = pl[QStringLiteral("recruitScientists")].toInt();
        n.plan.taxRate = pl[QStringLiteral("taxRate")].toDouble(0.15);

        for (const auto& gv : no[QStringLiteral("generals")].toArray()) n.generals.append(generalFromJson(gv.toObject()));
        for (const auto& gv : no[QStringLiteral("hireMarket")].toArray()) n.hireMarket.append(generalFromJson(gv.toObject()));
        nations.append(n);
    }

    QVector<QVector<HistoryPoint>> histories;
    for (const auto& hv : root[QStringLiteral("histories")].toArray()) {
        QVector<HistoryPoint> nh;
        for (const auto& hpv : hv.toArray()) {
            const QJsonObject o = hpv.toObject();
            nh.append({
                o[QStringLiteral("t")].toInt(),
                o[QStringLiteral("l")].toInt(),
                o[QStringLiteral("p")].toInt(),
                o[QStringLiteral("m")].toDouble(),
                o[QStringLiteral("s")].toInt(),
                o[QStringLiteral("sc")].toInt(),
                o[QStringLiteral("g")].toInt()
            });
        }
        histories.append(nh);
    }

    QVector<double> gpHist;
    for (const auto& v : root[QStringLiteral("grainPriceHistory")].toArray()) gpHist.append(v.toDouble());

    QVector<LogEntry> logs;
    for (const auto& lv : root[QStringLiteral("logs")].toArray()) {
        const QJsonObject lo = lv.toObject();
        logs.append({
            lo[QStringLiteral("t")].toInt(),
            lo[QStringLiteral("y")].toInt(),
            static_cast<LogCategory>(lo[QStringLiteral("c")].toInt()),
            lo[QStringLiteral("n")].toInt(-1),
            lo[QStringLiteral("msg")].toString()
        });
    }

    engine.loadState(
        cfg,
        root[QStringLiteral("turn")].toInt(1),
        root[QStringLiteral("grainPrice")].toDouble(8.5),
        root[QStringLiteral("lastWeather")].toDouble(1.0),
        static_cast<GameStatus>(root[QStringLiteral("status")].toInt(0)),
        root[QStringLiteral("playerNationId")].toInt(0),
        root[QStringLiteral("nextGeneralId")].toInt(1),
        static_cast<uint32_t>(root[QStringLiteral("seed")].toInteger()),
        map, nations, histories, gpHist, logs);
    return true;
}

} // namespace General::Serialization
