/* Plays a match without the player doing anything, and writes what the AI has every few seconds.
 *
 * Usage: ia [personality] [normal|rich] [seconds] [map] [breed of the AI]
 *        ia checks: checks single decisions, instead of playing a match
 *        ia tutorial: checks the map of the tutorial and how the maps are won
 *        ia series: plays three matches in a row, going through the menu
 *
 * The time is simulated, so a minute of the match takes a few seconds. The window is never shown.
 * It is compiled with -fno-access-control, to see and to change the inside of the game.
 */
#include <dlfcn.h>
#include <algorithm>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <map>
#include <set>
#include <string>
#include <json/json.hpp>

#include "Game.h"
#include "Human.h"
#include "IA.h"
#include "Map.h"
#include "AIEngine/AAttack.h"
#include "AIEngine/ABuild.h"
#include "PathPlanner/AStar.h"
#include "AIEngine/CBuild.h"
#include "AIEngine/CRecruit.h"
#include "GraphicEngine/Window.h"
#include "WorldEngine/WorldGeometry.h"

static const i32 FPS = 30;
static const f32 STEP = 1.0f / FPS;
static const i32 REPORT_SECONDS = 6;

// These functions take the place of the ones of the libraries
extern "C" void glfwWindowHint(int hint, int value) {
    static auto real = (void (*)(int, int))dlsym(RTLD_NEXT, "glfwWindowHint");
    real(hint, hint == GLFW_VISIBLE ? GLFW_FALSE : value);
}

extern "C" void glfwShowWindow(GLFWwindow *) {}

// Without sound, whatever the computer has
extern "C" FMOD_RESULT F_API FMOD_System_SetOutput(FMOD_SYSTEM *system, FMOD_OUTPUTTYPE) {
    static auto real = (FMOD_RESULT (F_API *)(FMOD_SYSTEM *, FMOD_OUTPUTTYPE))dlsym(RTLD_NEXT, "FMOD_System_SetOutput");
    return real(system, FMOD_OUTPUTTYPE_NOSOUND);
}

static void frame() {
    Game *game = Game::Instance();
    game->Input();
    Window::Instance()->deltaTime = STEP;
    Window::Instance()->lastDeltaTime = STEP;
    game->Update();
}

static bool setBehaviour(const std::string &name) {
    for (const auto &[behaviour, personality] : IA::PERSONALITIES) {
        if (personality.name != name) continue;
        IA::Instance()->setBehaviour(behaviour);
        return true;
    }
    return false;
}

static std::string priority() {
    Behaviour *node = IA::Instance()->getRootNode()->getPriority();
    auto spend = dynamic_cast<CSpend *>(node);
    return spend ? spend->getName() : "-";
}

static i32 writeAll(const char *title, const std::map<std::string, i32> &amounts) {
    i32 total = 0;
    std::cout << " | " << title << ":";
    for (const auto &[type, amount] : amounts) {
        if (amount > 0) std::cout << " " << amount << " " << type;
        total += amount;
    }
    return total;
}

static void report(i32 second) {
    IA *ia = IA::Instance();
    std::map<std::string, i32> buildings, troops;
    for (const auto &building : *ia->getBuildingManager()->getBuildings()) buildings[building.second->getType()]++;
    UnitManager *units = ia->getUnitManager();
    for (auto *list : {units->getInQueueTroops(), units->getInHallTroops(), units->getInMapTroops()}) {
        for (const auto &unit : *list) troops[unit.second->getType()]++;
    }
    std::cout << "t=" << second << " metal " << ia->metalAmount << " cristal " << ia->crystalAmount
              << " ciudadanos " << ia->getCitizens() << " nivel " << ia->getCityLevel();
    i32 total = writeAll("edificios", buildings);
    std::cout << " (" << total << ")";
    total = writeAll("tropas", troops);
    std::cout << " (" << total << ", fuera " << units->getInMapTroops()->size() << ")";
    std::cout << " | prioridad " << priority() << " | " << ia->getNextChoice() << std::endl;
}

static i32 failures = 0;

static void check(bool result, const char *what) {
    std::cout << (result ? "  bien  " : "  MAL   ") << what << std::endl;
    if (!result) failures++;
}

static void setResources(i32 metal, i32 crystal, i32 citizens) {
    IA *ia = IA::Instance();
    ia->metalAmount = metal;
    ia->crystalAmount = crystal;
    ia->citizens = citizens;
    ia->maxPeople = 400;
}

static void place(Unit *unit, Vector2<f32> position) {
    WorldGeometry::Instance()->clearUnitCell(unit->getPosition(), unit);
    unit->setPath(std::list<Vector2<f32>>());
    unit->setUnitPosition(position);
    unit->setUnitCell(position);
    unit->vectorDes = position;
    unit->switchState(Enumeration::UnitState::Idle);
}

template <class F> static bool playUntil(F condition, f32 seconds) {
    for (i32 i = 0; i < seconds * FPS; i++) {
        if (condition()) return true;
        frame();
    }
    return condition();
}

static void checkDefense() {
    IA *ia = IA::Instance();
    Human *human = Human::Instance();
    BehaviourTree *tree = ia->tree;
    ActiveSelector *root = ia->rootNode;
    UnitManager *units = ia->getUnitManager(), *enemies = human->getUnitManager();
    const Vector2<f32> hall = ia->hallPosition.toVector2();
    ia->updateTimer->stop();
    tree->armyThreshold = 1;
    tree->attackThreshold = 100;

    human->metalAmount = 5000;
    human->citizens = 100;
    human->maxPeople = 400;
    human->getBuildingManager()->createBuilding(human->hallPosition.toVector2() + Vector2<f32>(-800, 0), "Barrack", 0);
    playUntil([] { return false; }, 1);
    enemies->createTroop("StandardM");
    setResources(5000, 0, 100);
    units->createTroop("StandardM");
    playUntil([] { return false; }, 3);
    setResources(5000, 0, 100);
    units->createTroop("StandardR");
    playUntil([] { return false; }, 3);
    enemies->deployAllTroops(human->hallPosition.toVector2() + Vector2<f32>(-400, -400));
    const std::size_t before = units->getInHallTroops()->size();
    check(before >= 2 && enemies->getInMapTroops()->size() == 1, "hay tropas para probar la defensa");

    Unit *enemy = enemies->getInMapTroops()->begin()->second;
    check(!ia->getUnderAttack(), "un enemigo lejos no es un ataque");
    root->Update();
    check(units->getInHallTroops()->size() == before, "no ataca hasta que las tropas del ayuntamiento son suficientes");
    place(enemy, hall + Vector2<f32>(700, 1300));
    check(!ia->getUnderAttack(), "a 1476 tampoco, aunque la resta de los cuadrados sea pequeña");
    place(enemy, hall + Vector2<f32>(100, 900));
    check(ia->getUnderAttack(), "a 906 sí");

    // One that attacked and has nothing to do, far from the city
    Unit *far = units->getInHallTroops()->begin()->second;
    units->deployTroop(far, hall);
    units->getInHallTroops()->erase(far->getID());
    place(far, Vector2<f32>(3000, 7000));

    // Saving for something that it can not pay
    setResources(0, 0, 100);
    tree->happinessThreshold = 1000;
    ia->updateTimer->restart();
    std::vector<i32> ready;
    for (const auto &troop : *units->getInHallTroops()) ready.push_back(troop.first);
    auto allOut = [&] {
        for (i32 id : ready) {
            if (units->getInHallTroops()->count(id)) return false;
        }
        return true;
    };
    check(playUntil(allOut, 2), "en menos de 2 s salen todas las que estaban listas, aunque esté ahorrando");
    check(far->getState() == Enumeration::UnitState::Retract, "y vuelve la que estaba lejos sin hacer nada");

    enemy->currentHP = 1;
    check(playUntil([&] { return enemies->getInMapTroops()->empty(); }, 30), "matan al atacante");
    check(playUntil([&] { return units->getInMapTroops()->empty(); }, 90), "y vuelven todas al ayuntamiento");
}

typedef std::set<std::string> Names;

static Names readBehaviours(const std::string &map) {
    nlohmann::json j;
    std::ifstream("media/maps/" + map + "/map.json") >> j;
    return j["IA"].value("behaviours", Names());
}

// What each map allows, and that everything that it allows can be chosen
static void checkBehaviours() {
    auto chosen = [](const std::vector<std::string> &names) {
        Names result;
        for (i32 i = 0; i < 300; i++) result.insert(IA::PERSONALITIES.at(IA::chooseBehaviour(names)).name);
        return result;
    };
    const Names all = {"VeryHappy", "Happy", "Neutral", "Unhappy", "VeryUnhappy"};
    check(chosen({"VeryHappy", "Happy"}) == Names({"VeryHappy", "Happy"}), "elige al azar entre las que lleva el mapa");
    check(chosen({}) == all, "si no lleva ninguna, entre las cinco");
    check(chosen({"Neutral", "Nada"}) == Names({"Neutral"}), "no hace caso de un nombre que no existe");
    check(readBehaviours("test_map") == all && readBehaviours("level2_map") == Names({"VeryHappy", "Happy"}), "Grim Hollow lleva las cinco, y Frozen Valley las dos pacíficas");

    // With the time of the game, it decides once each second
    IA *ia = IA::Instance();
    i32 decisions = 0;
    ia->updateTimer->setCallback([&] { decisions++; });
    ia->updateTimer->restart();
    for (i32 i = 0; i < 20 * FPS; i++) frame();
    check(decisions >= 19 && decisions <= 21, "decide una vez por segundo");
    ia->updateTimer->setCallback([ia] { ia->rootNode->Update(); });
}

// The ones that are ordered while the time does not pass
static void checkTowers() {
    IA *ia = IA::Instance();
    BehaviourTree *tree = ia->tree;
    ActiveSelector *root = ia->rootNode;
    const Vector2<f32> hall = ia->hallPosition.toVector2();
    auto towers = [&] {
        std::vector<Building *> result;
        for (const auto &building : *ia->getBuildingManager()->getBuildings()) {
            if (building.second->getType() == "Tower") result.push_back(building.second);
        }
        return result;
    };
    auto order = [&](i32 times) {
        for (i32 i = 0; i < times; i++) {
            root->setPriority(nullptr);
            setResources(1000, 0, 100);
            root->Update();
        }
    };
    tree->armyThreshold = 0;

    order(2);
    check(towers().empty(), "una ciudad pequeña no construye torres");
    tree->towerMilestone = ia->getCityLevel();
    root->setPriority(nullptr);
    setResources(299, 0, 100);
    root->Update();
    check(towers().empty() && priority() == "Tower", "ahorra para una torre que no puede pagar");
    order(3);
    check(towers().size() == 1, "construye una, y la segunda espera a que la ciudad crezca");
    tree->towerMilestone = 0;
    order(4);
    check(towers().size() == 2, "sin ataques, no pasa de dos");
    check(!ia->getEverAttacked(), "todavía no la han atacado");
    ia->everAttacked = true;
    order(6);
    check(towers().size() == 4, "después de un ataque tiene cuatro");

    bool near = true, apart = true;
    for (Building *tower : towers()) {
        const f32 distance = ia->getDistanceToHall(tower->getPosition());
        if (distance < 400 || distance > IA::DEFENSE_RANGE) near = false;
        for (Building *other : towers()) {
            const Vector2<f32> gap = other->getPosition() - tower->getPosition();
            if (other != tower && std::hypot(gap.x, gap.y) < 160) apart = false;
        }
    }
    check(near && apart, "están repartidas alrededor de la ciudad");

    // The path of a troop of the player that goes to the city
    Cell *from = WorldGeometry::Instance()->getValidCell(Human::Instance()->hallPosition.toVector2(), hall, Box2D(Vector2<f32>(0, 0), Vector2<f32>(cSize, cSize)));
    Cell *to = WorldGeometry::Instance()->getValidCell(hall, from->getPosition(), Box2D(Vector2<f32>(0, 0), Vector2<f32>(cSize, cSize)));
    AStar search(from, to);
    check(search.Search(), "las torres no cierran el camino a la ciudad");
    std::size_t covering = 0;
    for (Building *tower : towers()) {
        for (const Vector2<f32> &point : search.getPath()) {
            const Vector2<f32> gap = point - tower->getPosition();
            if (std::hypot(gap.x, gap.y) > tower->getRange()) continue;
            covering++;
            break;
        }
    }
    check(covering >= 3, "al menos tres alcanzan el camino del jugador");

    const Vector2<f32> place = towers()[0]->getPosition();
    ia->getBuildingManager()->deleteBuilding(towers()[0]->getID());
    order(2);
    bool again = false;
    for (Building *tower : towers()) {
        const Vector2<f32> gap = tower->getPosition() - place;
        if (std::hypot(gap.x, gap.y) < 160) again = true;
    }
    check(towers().size() == 4 && again, "si le destruyen una, la repone en su sitio");
    for (Building *tower : towers()) ia->getBuildingManager()->deleteBuilding(tower->getID());
    ia->everAttacked = false;
    tree->towerMilestone = 1000;
    root->setPriority(nullptr);
}

// The troops, their soldiers and their flags do not cover each other, even if they are sent to the same place
static void checkCrowd() {
    Human *human = Human::Instance();
    UnitManager *units = human->getUnitManager();
    const Vector2<f32> place = human->hallPosition.toVector2() + Vector2<f32>(700, 300);
    std::vector<Unit*> crowd;
    for (const char *type : {"StandardM", "StandardM", "StandardR", "AdvancedM", "StandardM"}) units->giveTroop(type);
    for (const auto &troop : *units->getInHallTroops()) crowd.push_back(troop.second);
    units->deployAllTroops(place);

    auto isIdle = [&] { return std::all_of(crowd.begin(), crowd.end(), [](Unit *unit) { return unit->getState() == Enumeration::UnitState::Idle; }); };
    // The smallest distances between troops, soldiers and flags
    struct Gaps { f32 troops = 1e9, soldiers = 1e9, flags = 1e9; };
    auto measure = [&] {
        Gaps gaps;
        for (std::size_t i = 0; i < crowd.size(); i++) for (std::size_t j = i + 1; j < crowd.size(); j++) {
            const Vector2<f32> troops = crowd[i]->getPosition() - crowd[j]->getPosition();
            const Vector3<f32> flags = crowd[i]->getModel()->getPosition() - crowd[j]->getModel()->getPosition();
            gaps.troops = std::min(gaps.troops, std::hypot(troops.x, troops.y));
            gaps.flags = std::min(gaps.flags, std::hypot(flags.x, flags.z));
            for (Vector2<f32> a : crowd[i]->getInnerComponentsPosition()) for (Vector2<f32> b : crowd[j]->getInnerComponentsPosition()) {
                gaps.soldiers = std::min(gaps.soldiers, std::hypot(a.x - b.x, a.y - b.y));
            }
        }
        return gaps;
    };
    auto report = [](const char *when, Gaps gaps) {
        std::cout << when << ": " << gaps.troops << " entre tropas, " << gaps.soldiers << " entre soldados, " << gaps.flags << " entre banderas" << std::endl;
        return gaps;
    };

    // All of them come out of the hall at the same time
    playUntil([] { return false; }, 1);
    Gaps walking;
    playUntil([&] {
        const Gaps now = measure();
        walking.soldiers = std::min(walking.soldiers, now.soldiers);
        walking.flags = std::min(walking.flags, now.flags);
        walking.troops = std::min(walking.troops, now.troops);
        return isIdle();
    }, 30);
    report("andando juntas", walking);
    check(walking.soldiers > 15 && walking.flags > 80, "al andar juntas, ni los soldados ni las banderas se tapan");
    playUntil([] { return false; }, 2);
    Gaps gaps = report("al llegar", measure());
    check(isIdle() && gaps.troops > 90 && gaps.soldiers > 28 && gaps.flags > 80, "enviadas al mismo punto, cada tropa se queda en su sitio");

    for (Unit *unit : crowd) {
        WorldGeometry::Instance()->clearUnitCell(unit->getPosition(), unit);
        unit->setUnitPosition(place);
        unit->setUnitCell(place);
    }
    playUntil([] { return false; }, 1);
    playUntil(isIdle, 30);
    playUntil([] { return false; }, 2);
    gaps = report("tras estar en el mismo sitio", measure());
    check(isIdle() && gaps.troops > 90 && gaps.soldiers > 28 && gaps.flags > 80, "y si acaban en el mismo sitio, se apartan y se quedan quietas");

    for (Unit *unit : crowd) units->deleteUnit(unit->getID());
}

// Nobody can be next to the edges of the map, where the mountains are
static void checkEdges() {
    WorldGeometry *world = WorldGeometry::Instance();
    const f32 edge = 800;
    i32 open = 0;
    for (Cell *cell : world->mCells) {
        const Vector2<f32> p = cell->getPosition();
        open += !cell->isTerrainClosed() && std::min({p.x, p.y, world->mapAxis.x - p.x, world->mapAxis.y - p.y}) < edge;
    }
    check(open == 0, "los bordes del mapa están cerrados");

    Human *human = Human::Instance();
    const Vector2<f32> hall = human->hallPosition.toVector2(), corner(5, 5);
    check(!world->positionToCell(hall)->isTerrainClosed() && !world->positionToCell(IA::Instance()->hallPosition.toVector2())->isTerrainClosed(), "y los ayuntamientos quedan dentro");
    human->getUnitManager()->giveTroop("StandardM");
    Unit *troop = human->getUnitManager()->getInHallTroops()->rbegin()->second;
    const i32 id = troop->getID();
    human->getUnitManager()->startDeployingTroop(id);
    human->getUnitManager()->deploySelectedTroop(corner);
    f32 nearest = world->mapAxis.x;
    // It is the same as in the match, but without waiting for it to walk
    for (const Vector2<f32> &p : troop->getPath()) nearest = std::min({nearest, p.x, p.y});
    check(nearest >= edge && !troop->getPath().empty() && human->getUnitManager()->getUnit(id) != nullptr, "una tropa enviada a la esquina se queda antes del borde");
    human->getUnitManager()->deleteUnit(id);
}

// What the player places with the mouse: turning, rows of walls and what can touch what
static void checkPlacing() {
    Human *human = Human::Instance();
    BuildingManager *buildings = human->getBuildingManager();
    WorldGeometry *world = WorldGeometry::Instance();
    Enumeration::ioStatesENUM &button = IO::Instance()->getMouse()->mouseButtonState[GLFW_MOUSE_BUTTON_LEFT];
    IA::Instance()->updateTimer->stop();
    human->buildableRange = 6000;

    auto walls = [&] {
        std::vector<Building *> result;
        for (const auto &building : *buildings->getBuildings()) {
            if (building.second->getType() == "Wall") result.push_back(building.second);
        }
        return result;
    };
    auto clear = [&] {
        for (Building *wall : walls()) buildings->deleteBuilding(wall->getID());
    };
    auto drag = [&](Vector2<f32> from, Vector2<f32> to) {
        const std::size_t before = walls().size();
        if (!buildings->isBuilding()) buildings->setBuildingMode("Wall");
        button = Enumeration::DOWN;
        buildings->drawWalls(true, from);
        buildings->drawWalls(true, to);
        button = Enumeration::UP;
        buildings->drawWalls(true, to);
        return walls().size() - before;
    };
    // Each cell is of one building, and each building has all of its cells
    auto apart = [&] {
        std::map<Building *, i32> cells;
        for (const Cell *cell : world->getCells()) cells[cell->getInhabitingBuilding()]++;
        for (Building *wall : walls()) {
            if (cells[wall] != 8) return false;
        }
        return true;
    };

    // A flat and free place for everything that is built here
    const Box2D area(Vector2<f32>(0, 0), Vector2<f32>(24 * cSize, 16 * cSize));
    const Vector2<f32> hall = human->hallPosition.toVector2();
    Cell *free = world->getValidCell(hall, hall, area, true);
    check(free != nullptr, "hay un sitio libre para construir murallas");
    if (free == nullptr) return;
    const Vector2<f32> place = world->correctBuildingPosition(free->getPosition(), area);

    buildings->setBuildingMode("Market");
    Building *market = buildings->tempBuilding;
    market->setPosition(place);
    market->rotate();
    check(market->getHitbox().getCellsX() == 4 && market->getHitbox().getCellsY() == 3 && market->getHitbox().Center().x == place.x,
          "al girar un edificio, también giran las celdas que ocupa");
    for (i32 i = 0; i < 3; i++) market->rotate();
    check(market->getHitbox().getCellsX() == 3 && market->getModel()->getRotation().y == 0, "y a la cuarta vuelve a como estaba");
    buildings->leaveBuildingMode();

    human->metalAmount = 1000;
    check(drag(place, place) == 1 && human->metalAmount == 925 && !buildings->isBuilding(), "un clic construye una muralla");
    human->metalAmount = 1000;
    check(drag(place, place) == 0 && human->metalAmount == 1000 && buildings->isBuilding(), "no se puede construir una dentro de otra");
    check(drag(place + Vector2<f32>(cSize, 0), place + Vector2<f32>(cSize, 0)) == 0, "ni a medias");
    buildings->tempBuilding->rotate();
    buildings->wallTurned = true;
    check(drag(place, place) == 0, "ni girada");
    check(drag(place + Vector2<f32>(3 * cSize, cSize), place + Vector2<f32>(3 * cSize, cSize)) == 1 && apart(), "girada, sí que puede tocar a otra");
    clear();

    human->metalAmount = 1000;
    check(drag(place, place + Vector2<f32>(2 * 320, 50)) == 3 && human->metalAmount == 775 && apart(), "arrastrando se construyen tres seguidas");
    check(drag(place - Vector2<f32>(320, 0), place + Vector2<f32>(3 * 320, 0)) == 2 && apart(), "sobre otra fila, solo se construye lo que falta");
    clear();
    check(drag(place, place + Vector2<f32>(50, -320)) == 2 && walls()[0]->getHitbox().getCellsX() == 2 && apart(), "hacia arriba, se giran solas");
    clear();
    human->metalAmount = 160;
    check(drag(place, place + Vector2<f32>(3 * 320, 0)) == 2 && human->metalAmount == 10, "solo se construyen las que se pueden pagar");
    clear();

    human->metalAmount = 1000;
    buildings->createBuilding(place, "House", 0);
    Building *house = nullptr;
    for (const auto &building : *buildings->getBuildings()) {
        if (building.second->getType() == "House" && building.second->getHitbox().isOverlappedWith(place)) house = building.second;
    }
    check(drag(place + Vector2<f32>(0, 2 * cSize), place + Vector2<f32>(0, 2 * cSize)) == 0, "entre una casa y una muralla tiene que quedar paso");
    buildings->leaveBuildingMode();
    if (house != nullptr) buildings->deleteBuilding(house->getID());
}

// A city without any way in: the troops of the AI have to make one
static void checkWalledCity() {
    Human *human = Human::Instance();
    IA *ia = IA::Instance();
    BuildingManager *buildings = human->getBuildingManager();
    WorldGeometry *world = WorldGeometry::Instance();
    const Vector2<f32> hall = human->hallPosition.toVector2();
    const Box2D cell(Vector2<f32>(0, 0), Vector2<f32>(cSize, cSize));
    ia->updateTimer->stop();

    // 4 walls of 4 cells in each side, around everything that there is
    const Vector2<f32> center = world->correctBuildingPosition(hall, Box2D(Vector2<f32>(0, 0), Vector2<f32>(2 * cSize, 2 * cSize)));
    std::vector<i32> other;
    for (const auto &building : *buildings->getBuildings()) {
        if (building.second->getType() != "MainBuilding") other.push_back(building.first);
    }
    for (i32 id : other) buildings->deleteBuilding(id);
    human->metalAmount = 20000;
    const f32 side = 9 * cSize;
    auto wall = [&](Vector2<f32> position, bool turned) {
        buildings->setBuildingMode("Wall");
        if (turned) buildings->tempBuilding->rotate();
        buildings->buildBuilding(position);
        buildings->leaveBuildingMode();
    };
    for (i32 i = 0; i < 4; i++) {
        const f32 along = -6 * cSize + i * 320;
        wall(center + Vector2<f32>(along, -side), false);
        wall(center + Vector2<f32>(along, side), false);
        wall(center + Vector2<f32>(-side, along), true);
        wall(center + Vector2<f32>(side, along), true);
    }
    for (i32 x : {-1, 1}) for (i32 y : {-1, 1}) wall(center + Vector2<f32>(x * 10 * cSize, y * side), false);
    Cell *from = world->getValidCell(ia->hallPosition.toVector2(), hall, cell), *to = world->getValidCell(hall, hall, cell);
    check(!AStar(from, to).Search(), "las murallas cierran la ciudad");

    for (i32 i = 0; i < 4; i++) {
        setResources(20000, 20000, 100);
        ia->getUnitManager()->createTroop(i % 2 ? "StandardR" : "StandardM");
        playUntil([] { return false; }, 4);
    }
    check(ia->getUnitManager()->getInHallTroops()->size() >= 2, "la IA tiene tropas para atacarla");
    UnitManager *troops = ia->getUnitManager();
    // A defender behind the walls: the troops prefer it to the buildings, but they can not reach it
    human->citizens = 100;
    human->maxPeople = 400;
    buildings->createBuilding(hall + Vector2<f32>(0, 400), "Barrack", 0);
    playUntil([] { return false; }, 1);
    human->getUnitManager()->createTroop("StandardM");
    playUntil([] { return false; }, 4);
    human->getUnitManager()->deployAllTroops(hall + Vector2<f32>(-520, 0));
    check(playUntil([&] { return human->getUnitManager()->getInMapTroops()->size() == 1; }, 1), "el jugador tiene un defensor dentro");
    Unit *defender = human->getUnitManager()->getInMapTroops()->begin()->second;
    place(defender, center + Vector2<f32>(-side + 160, 0));
    const std::size_t before = buildings->getBuildings()->size();
    Unit *attacker = nullptr;
    for (const auto &troop : *troops->getInHallTroops()) {
        if (troop.second->getType() == "StandardM") attacker = troop.second;
    }
    troops->deployTroop(attacker, hall);
    troops->getInHallTroops()->erase(attacker->getID());
    place(attacker, center + Vector2<f32>(-side - 160, 0));
    attacker->setTarget(defender);
    // The defender does not fight
    check(playUntil([&] {
        defender->currentHP = defender->getMaxHP();
        defender->switchState(Enumeration::UnitState::Move);
        return buildings->getBuildings()->size() < before;
    }, 60), "si persiguen a un defensor al que no pueden llegar, atacan la muralla");

    // The next attacks of the AI, when nobody has had anything to do for a while
    Building *main = buildings->getBuildings()->begin()->second;
    const i32 life = main->getCurrentHP();
    AAttack attack;
    i32 idle = 0;
    check(playUntil([&] {
        idle++;
        for (const auto &troop : *troops->getInMapTroops()) {
            if (troop.second->getState() != Enumeration::UnitState::Idle) idle = 0;
        }
        if (idle == 2 * FPS) attack.Update();
        return Game::Instance()->changePending || main->getCurrentHP() < life;
    }, 400), "las tropas de la IA abren paso y llegan al ayuntamiento");
    std::cout << "quedan " << buildings->getBuildings()->size() - 2 << " murallas de 20" << std::endl;
}

// The decisions are taken by hand, one by one, without letting the time pass
static void checkDecisions() {
    IA *ia = IA::Instance();
    BehaviourTree *tree = ia->tree;
    ActiveSelector *root = ia->rootNode;
    BuildingManager *buildings = ia->getBuildingManager();
    UnitManager *units = ia->getUnitManager();
    const f32 armyThreshold = tree->armyThreshold;
    auto amount = [&](const char *type) { return buildings->getAmount(type) + buildings->getUnfinishedAmount(type); };
    auto wait = [&](i32 seconds) {
        // Without decisions
        tree->armyThreshold = 0;
        ia->updateTimer->stop();
        for (i32 i = 0; i < seconds * FPS; i++) {
            frame();
        }
        tree->armyThreshold = armyThreshold;
    };
    // Only the army is missing
    tree->happinessThreshold = -1000;
    tree->metalThreshold = tree->crystalThreshold = tree->citizensThreshold = 0;
    tree->barnMilestone = tree->workshopMilestone = tree->towerMilestone = 1000;

    setResources(0, 0, 100);
    root->Update();
    check(priority() == "Barrack", "ahorra para un cuartel que no puede pagar");
    setResources(500, 0, 100);
    root->Update();
    check(amount("Barrack") == 1 && priority() == "-", "lo construye en cuanto puede, y olvida la prioridad");
    tree->barnMilestone = 0;
    root->Update();
    check(!tree->getRequireCrystal() && priority() != "Barn", "sin ningún soldado, todavía no ahorra para el establo");
    tree->barnMilestone = 1000;
    root->setPriority(nullptr);
    check(buildings->getAmount("Barrack") == 0, "tarda en construirse");
    wait(36);
    check(buildings->getAmount("Barrack") == 1, "y a los 35 s está terminado");

    setResources(0, 0, 100);
    root->Update();
    check(priority() == "StandardM", "ahorra para una tropa");
    tree->armyThreshold = 0;
    root->Update();
    check(priority() != "StandardM", "si la tropa deja de hacer falta, se olvida en la siguiente evaluación");
    tree->armyThreshold = armyThreshold;

    root->setPriority(nullptr);
    setResources(1000, 0, 100);
    root->Update();
    check(units->getInQueueTroops()->size() == 1, "entrena una tropa cuando puede");
    const i32 houses = amount("House");
    root->Update();
    check(units->getInQueueTroops()->size() == 1 && amount("House") == houses, "con la cola llena y sitio de sobra, no construye casas porque sí");
    ia->maxPeople = 100;
    root->Update();
    check(units->getInQueueTroops()->size() == 1 && amount("House") == houses + 1, "si queda poco sitio, construye una");
    wait(5);
    check(units->getInHallTroops()->size() == 1, "la tropa está lista");

    setResources(0, 0, 100);
    root->setPriority(nullptr);
    tree->happinessThreshold = 1000;
    root->Update();
    check(priority() == "School", "ahorra para una escuela");
    tree->attackThreshold = 0;
    root->Update();
    check(units->getInHallTroops()->empty() && units->getInMapTroops()->size() == 1, "ataca aunque esté ahorrando");
    check(priority() == "School", "y sigue ahorrando después");
    tree->happinessThreshold = -1000;
    tree->attackThreshold = 1000;

    root->setPriority(nullptr);
    tree->armyThreshold = 0;
    tree->barnMilestone = 0;
    setResources(1000, 0, 100);
    const i32 quarries = amount("Quarry");
    root->Update();
    root->setPriority(nullptr);
    setResources(0, 0, 100);
    root->Update();
    check(quarries == 0 && priority() == "Quarry", "si falta cristal y no hay cantera, ahorra para la cantera");
    setResources(2000, 0, 100);
    root->Update();
    check(amount("Quarry") == 1, "construye la cantera");
    wait(36);
    tree->armyThreshold = 0;
    setResources(1000, 0, 100);
    root->Update();
    check(priority() == "Barn", "con cantera, espera al cristal");
    setResources(1000, 230, 100);
    root->Update();
    check(amount("Barn") == 1, "y construye el establo");
    tree->barnMilestone = 1000;

    root->setPriority(nullptr);
    // The mounted ones cost 4 citizens
    wait(51);
    tree->armyThreshold = 1;
    tree->meleeThreshold = 1000;
    tree->mountedCreatureMilestone = 0;
    tree->creatureMilestone = 1000;
    setResources(0, 0, 2);
    ia->limitReached = true;
    root->Update();
    check(priority() == "House", "si faltan ciudadanos y no caben más, pide casas");
    root->setPriority(nullptr);
    setResources(100, 0, 2);
    const i32 before = amount("House");
    root->Update();
    check(!tree->getRequireCitizens() && amount("House") == before + 1, "y construye una");

    // Army
    typedef BehaviourTree::UnitGroup Group;
    tree->armyThreshold = 0;
    tree->meleeThreshold = 0.5f;
    tree->rangeThreshold = 0.45f;
    tree->siegeThreshold = 0.05f;
    const i32 melee = units->getTroopAmount("StandardM");
    check(melee == 1 && tree->getWantedGroup() == Group::Ranged, "con una tropa cuerpo a cuerpo, quiere una a distancia");
    setResources(1000, 0, 100);
    units->createTroop("StandardR");
    check(tree->getWantedGroup() != Group::NoGroup, "con una de cada, sigue queriendo otra");
    wait(3);
    units->deleteUnit(units->getInMapTroops()->begin()->first);
    check(units->getTroopAmount("StandardM") == 0 && tree->getWantedGroup() == Group::Melee, "si muere la primera, deja de contarla y la repone");
    check(!tree->canTrain("Launcher"), "sin taller no puede entrenar asedio");
    Vector2<f32> free;
    check(ia->determinatePositionBuilding(Box2D(Vector2<f32>(0, 0), Vector2<f32>(3 * cSize, 4 * cSize)), free), "encuentra sitio para un taller");
    buildings->createBuilding(free, "Workshop", 0);
    wait(1);
    check(tree->canTrain("Launcher") && !tree->isMissing("Workshop"), "con uno sí, y no quiere más talleres");

    for (const auto &building : *buildings->getBuildings()) {
        if (building.second->getType() != "Barrack") continue;
        buildings->deleteBuilding(building.first);
        break;
    }
    check(tree->isMissing("Barrack") && !tree->canTrain("StandardM"), "nota que le han destruido el cuartel");
    root->setPriority(nullptr);
    tree->armyThreshold = 0;
    setResources(500, 0, 100);
    root->Update();
    check(amount("Barrack") == 1, "y lo reconstruye");
    const i32 level = ia->getCityLevel();
    for (const auto &building : *buildings->getBuildings()) {
        if (building.second->getType() != "Barrack") continue;
        buildings->deleteBuilding(building.first);
        break;
    }
    check(tree->isMissing("Barrack") && ia->getCityLevel() == level - 10, "si lo destruyen en obras, deja de contar con él");
    root->setPriority(nullptr);
    setResources(500, 0, 100);
    root->Update();
    wait(36);

    // Construction
    tree->armyThreshold = 0;
    tree->metalThreshold = 1.5f * Map::Instance()->getMetalProductivity() / ia->getCityLevel();
    const i32 siderurgies = amount("Siderurgy");
    setResources(5000, 0, 100);
    root->setPriority(nullptr);
    root->Update();
    root->Update();
    check(siderurgies == 1 && amount("Siderurgy") == 2, "no encarga dos siderurgias mientras la primera está en obras");
    tree->metalThreshold = 0;

    ABuild build;
    const f32 range = ia->buildableRange;
    const i32 increment = Map::Instance()->getInfluenceRangeIncrement();
    const std::size_t total = buildings->getBuildings()->size();
    Vector2<f32> next;
    ia->determinatePositionBuilding(Box2D(Vector2<f32>(0, 0), Vector2<f32>(cSize, cSize)), next);
    ia->buildableRange = ia->getDistanceToHall(next) - increment / 2;
    const f32 small = ia->buildableRange;
    setResources(1050, 0, 100);
    check(build.Update("House") == Enumeration::BehaviourState::Failure && ia->metalAmount == 1050 && ia->buildableRange == small,
          "no amplía el terreno si no puede pagar también la casa");
    setResources(1100, 0, 100);
    check(build.Update("House") == Enumeration::BehaviourState::Success && ia->metalAmount == 0 && ia->buildableRange == small + increment
          && buildings->getBuildings()->size() == total + 1, "con lo justo, amplía y construye");
    ia->influenceRangeIncrements = Map::Instance()->getInfluenceRangeIncrementLimit();
    ia->buildableRange = 0;
    setResources(20000, 0, 100);
    check(build.Update("House") == Enumeration::BehaviourState::Failure && ia->metalAmount == 20000, "en el límite del terreno, ni paga ni construye");
    ia->buildableRange = range;
    ia->influenceRangeIncrements = 0;

    checkTowers();
    checkDefense();
    checkPlacing();
    checkWalledCity();
}

// Each match starts and ends as in the game, so the sanitizers see what one leaves to the next one
static void playSeries() {
    Game *game = Game::Instance();
    const std::vector<std::string> maps = {"test_map", "level2_map", "test_map"};
    for (const std::string &map : maps) {
        Map::Instance()->setMap("media/maps/" + map + "/map.json");
        Map::Instance()->setBreeds(map == "test_map" ? "Drorania" : "Kaonov", map == "test_map" ? "Kaonov" : "Drorania");
        game->changeState(Enumeration::State::GameState);
        frame();
        IA *ia = IA::Instance();
        std::cout << "partida en " << map << " con " << ia->getBehaviourName() << std::endl;
        checkEdges();
        for (i32 i = 0; i < 180 * FPS && !game->changePending; i++) {
            ia->metalAmount = ia->crystalAmount = 20000;
            frame();
            if (i % (10 * FPS) == 0) game->Render();
        }
        check(ia->getUnitManager()->getTotalTroopAmount() > 0, "la IA ha jugado");
        // Without waiting for the end, if nobody has won.
        if (game->changePending) frame();
        game->changeState(Enumeration::State::MenuState);
        frame();
        game->Render();
    }
}

static void startMap(const std::string &map, const std::string &human, const std::string &ia) {
    Map::Instance()->setMap("media/maps/" + map + "/map.json");
    Map::Instance()->setBreeds(human, ia);
    Game::Instance()->changeState(Enumeration::State::GameState);
    frame();
}

static void leaveMatch() {
    Game *game = Game::Instance();
    if (game->changePending) frame();
    game->changeState(Enumeration::State::MenuState);
    frame();
}

// The steps of the tutorial: their texts, and that none of them goes on alone
static void checkSteps() {
    Tutorial *tutorial = Map::Instance()->tutorial;
    check(tutorial != nullptr && tutorial->current == 0, "el tutorial empieza por el primer paso");
    if (tutorial == nullptr) return;

    nlohmann::json texts;
    std::ifstream("media/languages/es.json") >> texts;
    bool written = true, translated = true;
    auto see = [&](const std::string &text) {
        if (text.empty()) written = false;
        if (texts.count(text)) return;
        translated = false;
        std::cout << "sin traducir: " << text << std::endl;
    };
    for (const Tutorial::Step &step : tutorial->steps) {
        see(step.title);
        see(step.text);
        for (const Tutorial::Objective &objective : step.objectives) see(objective.text);
    }
    check(written && translated, "todos los pasos tienen título, texto y traducción");

    bool still = true;
    for (std::size_t i = 0; i < tutorial->steps.size(); i++) {
        if (tutorial->current != i) still = false;
        if (playUntil([&] { return tutorial->current != i; }, 30)) still = false;
        tutorial->startStep(i + 1);
    }
    check(still, "ningún paso avanza en 30 s si el jugador no hace nada");
    check(tutorial->screen == nullptr, "después del último paso, se cierra el panel");
    frame();
}

// The steps of the city: what is given when something is missing, what is done before its step, and skipping
static void checkCitySteps() {
    Tutorial *tutorial = Map::Instance()->tutorial;
    Human *human = Human::Instance();
    BuildingManager *buildings = human->getBuildingManager();
    UnitManager *units = human->getUnitManager();
    auto find = [&](const std::string &type, Tutorial::Kind kind) {
        for (std::size_t i = 0; i < tutorial->steps.size(); i++) {
            const auto &objectives = tutorial->steps[i].objectives;
            if (!objectives.empty() && objectives[0].type == type && objectives[0].kind == kind) return i;
        }
        return tutorial->steps.size();
    };
    auto visible = [&] {
        Names result;
        for (const auto &group : Hud::Instance()->screen->groups) {
            for (const auto &button : group.buttons) if (button.visible) result.insert(button.type);
        }
        return result;
    };
    const std::string &highlight = Hud::Instance()->screen->highlight;
    auto build = [&](const char *type, Vector2<f32> gap, i32 seconds) {
        buildings->createBuilding(human->hallPosition.toVector2() + gap, type, seconds);
    };

    check(tutorial->current == 0 && visible().empty(), "al principio no hay ningún edificio en la barra");
    const std::size_t home = find("House", Tutorial::Build);
    tutorial->startStep(home);
    human->metalAmount = 30;
    frame();
    check(visible() == Names({"House"}) && highlight == "House", "en el paso de la casa aparece la casa, y late");
    check(human->metalAmount == 100, "si falta metal, lo completa hasta el coste");
    buildings->setBuildingMode("House");
    frame();
    check(highlight.empty(), "mientras se coloca, no late");
    buildings->leaveBuildingMode();
    frame();
    check(tutorial->current == home && highlight == "House", "al cancelar, vuelve a latir");

    // Before its step
    build("Barrack", Vector2<f32>(-600, 40), 35);
    build("House", Vector2<f32>(0, 400), 25);
    const i32 metal = human->metalAmount;
    check(playUntil([&] { return tutorial->current == home + 1; }, 2), "con la casa en obras, pasa al siguiente");
    check(human->metalAmount == metal, "y no da metal para lo que ya está hecho");
    check(!playUntil([&] { return tutorial->current != home + 1; }, 20), "el de los recursos espera a que el jugador lo lea");
    tutorial->skip();
    check(playUntil([&] { return tutorial->current == home + 3; }, 10), "el del cuartel se completa solo si ya se había encargado");
    frame();
    check(visible() == Names({"House", "Barrack", "Siderurgy"}) && highlight == "Siderurgy", "ya están los tres edificios, y late la siderurgia");
    check(human->metalAmount == 500, "hay metal para ella, y solo para una");
    human->metalAmount = 0;
    frame();
    check(human->metalAmount == 500, "si se gasta en otra cosa, lo completa otra vez");

    build("Siderurgy", Vector2<f32>(40, -440), 35);
    check(playUntil([&] { return tutorial->current == home + 4; }, 15), "con la siderurgia en obras y el cuartel terminado, pasa a entrenar");
    human->citizens = 0;
    frame();
    check(highlight == "panel" && human->getCitizens() == units->getUnitData("StandardM").citizensVariation, "late el botón del panel, y hay ciudadanos para una tropa");
    Hud::Instance()->showPopup();
    frame();
    check(highlight == "tab-Barrack", "con el panel abierto, late la pestaña del cuartel");
    Hud::Instance()->showPopup("Barrack");
    frame();
    check(highlight == "StandardM", "y en ella, la tropa");
    units->createTroop("StandardR");
    check(playUntil([&] { return tutorial->current == home + 5; }, 5), "vale cualquier tropa");
}

// Play the last step with the troops that the tutorial gives, until the match ends. True if it takes less than 4 minutes
static bool fightFinal(bool guardFirst) {
    Game *game = Game::Instance();
    UnitManager *units = Human::Instance()->getUnitManager();
    Building *main = IA::Instance()->getBuildingManager()->getBuildings()->begin()->second;
    i32 frames = 0;
    const bool won = playUntil([&] {
        if (game->changePending) return true;
        frames++;
        // Together, or the guard meets them one by one
        if (units->getInHallTroops()->size() >= 2 || (units->getInHallTroops()->size() == 1 && units->getInMapTroops()->size() > 0)) {
            units->deployAllTroops(Map::Instance()->tutorial->zone, Enumeration::UnitState::AttackMove);
        }
        for (const auto &troop : *units->getInMapTroops()) {
            if (troop.second->getTarget() == main) continue;
            if (!guardFirst || (troop.second->getState() == Enumeration::UnitState::Idle && troop.second->getTarget() == nullptr)) troop.second->setTarget(main);
        }
        return false;
    }, 240);
    std::cout << "batalla final" << (guardFirst ? "" : ", sin hacer caso a la guardia") << ": " << frames / FPS << " s" << std::endl;
    return won;
}

// The steps of the troops, until the match is won
static void checkTroopSteps() {
    Game *game = Game::Instance();
    Tutorial *tutorial = Map::Instance()->tutorial;
    Human *human = Human::Instance();
    BuildingManager *buildings = human->getBuildingManager();
    UnitManager *units = human->getUnitManager(), *enemies = IA::Instance()->getUnitManager();
    const Vector2<f32> hall = human->hallPosition.toVector2();
    const std::string &highlight = Hud::Instance()->screen->highlight;
    auto is = [&](const char *title) { return tutorial->current < tutorial->steps.size() && tutorial->steps[tutorial->current].title == title; };
    auto wait = [](f32 seconds) { playUntil([] { return false; }, seconds); };
    auto remove = [&](const std::string &type) {
        for (const auto &building : *buildings->getBuildings()) {
            if (building.second->getType() != type) continue;
            buildings->deleteBuilding(building.first);
            return;
        }
    };
    auto killAll = [&] {
        while (!units->getInMapTroops()->empty()) units->deleteUnit(units->getInMapTroops()->begin()->first);
    };

    while (!is("Deploy your troop")) tutorial->skip();
    wait(0.2f);
    check(highlight == "panel" && tutorial->zoneRadius == 0, "para desplegar, late el botón del panel");
    Hud::Instance()->showPopup("Barrack");
    frame();
    check(highlight == "tab-main", "luego la pestaña principal");
    Hud::Instance()->showPopup("MainBuilding");
    frame();
    check(highlight == "deploy", "y luego el botón de desplegar");
    Hud::Instance()->screen->pressCity("deploy");
    frame();
    check(highlight.empty() && units->isDeployingTroop(), "hasta que solo falta el clic en el terreno");
    units->deploySelectedTroop(hall + Vector2<f32>(500, 0));
    check(playUntil([&] { return is("Move your troop"); }, 3), "con la tropa en el mapa, pasa a moverla");

    const Vector2<f32> front = tutorial->zone;
    i32 closed = 0;
    for (const Cell *cell : WorldGeometry::Instance()->getCells()) {
        const Vector2<f32> gap = cell->getPosition() - front;
        if (std::hypot(gap.x, gap.y) < 500 && cell->isTerrainClosed()) closed++;
    }
    std::cout << "celdas del frente con ladera: " << closed << std::endl;
    check(tutorial->zoneRadius > 0 && closed == 0, "la zona marcada es llana");
    killAll();
    wait(0.2f);
    check(units->getInHallTroops()->size() == 1 && units->getInMapTroops()->empty(), "si muere su tropa, llega otra al ayuntamiento, y solo una");
    units->deployAllTroops(front);
    check(playUntil([&] { return is("Defend your city"); }, 15), "al llegar a la zona, pasa a defenderse");

    frame();
    check(highlight == "Tower", "late la torre");
    buildings->createBuilding(WorldGeometry::Instance()->correctBuildingPosition(front + Vector2<f32>(200, -200), Box2D(Vector2<f32>(0, 0), Vector2<f32>(cSize, cSize))), "Tower", 50);
    remove("Barrack");
    human->metalAmount = 0;
    frame();
    check(highlight == "Barrack" && human->metalAmount == 500, "sin cuartel, late el cuartel y hay metal para él");
    buildings->createBuilding(hall + Vector2<f32>(-600, 40), "Barrack", 0);
    wait(0.2f);
    check(highlight == "panel" || highlight == "tab-Barrack", "con él, toca entrenar");
    human->maxPeople = 10;
    units->createTroop("StandardR");
    i32 fewest = 0;
    playUntil([&] { fewest = std::min(fewest, human->getCitizens()); return false; }, 6);
    check(units->getUnitFighters() == 12 && human->getMaxPeople() == 10 && fewest == 0 && human->isSolvent(0, 0, 0), "con más guerreros que sitio, los ciudadanos no bajan de 0");
    check(is("Defend your city"), "falta desplegarla");
    Unit *chosen = units->getInMapTroops()->begin()->second;
    auto flagHeight = [&] { return chosen->getModel()->getPosition().y - Map::Instance()->getTerrain()->getY(chosen->getPosition().x, chosen->getPosition().y); };
    check(std::abs(flagHeight()) < 1, "la bandera de una tropa sin elegir está en su sitio");
    units->selectTroop(chosen->getID());
    playUntil([] { return false; }, 1);
    check(flagHeight() > 30 && chosen->baseColor.b == chosen->selectedFlagColor.b, "al elegirla, la bandera sube y se ilumina");
    units->unSelectTroop();
    playUntil([] { return false; }, 1);
    check(std::abs(flagHeight()) < 1 && chosen->baseColor.b == 1, "y al soltarla, vuelve a su sitio");
    units->selectTroop(chosen->getID());
    Hud::Instance()->screen->pressCity("deploy_all");
    frame();
    check(units->isDeployingTroop() && !units->isTroopSelected(), "al desplegar se suelta la tropa elegida, que se llevaría el clic");
    units->deployAllTroops(front);
    check(playUntil([&] { return is("Build walls"); }, 3), "con la torre en obras y dos tropas fuera, pasa a las murallas");

    frame();
    check(highlight == "Wall" && human->metalAmount >= 225, "late la muralla, y hay metal para tres");
    for (i32 i = 0; i < 3; i++) buildings->createBuilding(WorldGeometry::Instance()->correctBuildingPosition(front + Vector2<f32>(-320 + 320 * i, 320), Box2D(Vector2<f32>(0, 0), Vector2<f32>(4 * cSize, 2 * cSize))), "Wall", 10);
    check(!playUntil([&] { return !is("Build walls"); }, 20), "con tres murallas, espera a la torre");
    remove("Tower");
    frame();
    check(highlight == "Tower" && !tutorial->screen->objectives[1].done && human->metalAmount >= 300, "si la destruyen, toca construirla otra vez");
    buildings->createBuilding(WorldGeometry::Instance()->correctBuildingPosition(front + Vector2<f32>(200, -200), Box2D(Vector2<f32>(0, 0), Vector2<f32>(cSize, cSize))), "Tower", 1);
    check(playUntil([&] { return is("Attack"); }, 5), "con la torre terminada, llega la patrulla");

    check(enemies->getInMapTroops()->count(tutorial->patrol) == 1, "es una tropa enemiga");
    bool inZone = false;
    check(!playUntil([&] { inZone = inZone || [&] {
        auto it = enemies->getInMapTroops()->find(tutorial->patrol);
        if (it == enemies->getInMapTroops()->end()) return false;
        const Vector2<f32> gap = it->second->getPosition() - tutorial->zone;
        return std::hypot(gap.x, gap.y) < tutorial->zoneRadius;
    }(); return !is("Attack"); }, 60), "ni la torre ni las tropas la matan solas en un minuto");
    check(inZone, "y espera en la zona marcada");
    for (const auto &troop : *units->getInMapTroops()) troop.second->setTarget(enemies->getUnit(tutorial->patrol));
    check(playUntil([&] { return is("Retreat"); }, 40), "al matarla, pasa a retirarse");

    killAll();
    frame();
    check(units->getInMapTroops()->size() == 1 && units->getInHallTroops()->empty(), "sin tropas, llega una al mapa");
    check(!playUntil([&] { return !is("Retreat"); }, 10), "y no cuenta como retirada");
    Unit *troop = units->getInMapTroops()->begin()->second;
    units->selectTroop(troop->getID());
    Enumeration::ioStatesENUM &key = IO::Instance()->getKeyboard()->keyState[GLFW_KEY_R];
    human->metalAmount = 1000;
    buildings->setBuildingMode("House");
    buildings->rotateKeyHeld = false;
    const f32 angle = buildings->tempBuilding->getModel()->getRotation().y;
    key = Enumeration::DOWN;
    frame();
    check(buildings->tempBuilding->getModel()->getRotation().y != angle && troop->getState() != Enumeration::UnitState::Retract, "mientras se coloca un edificio, la R lo gira y no retira a la tropa");
    key = Enumeration::UP;
    buildings->leaveBuildingMode();
    frame();
    key = Enumeration::DOWN;
    frame();
    check(troop->getState() == Enumeration::UnitState::Retract, "sin edificio, la retira");
    key = Enumeration::UP;
    check(playUntil([&] { return is("The final battle"); }, 20), "con la tropa de vuelta, pasa a la batalla final");

    frame();
    check(units->getTotalTroopAmount() >= 2, "para la batalla final hay al menos dos tropas");
    check(fightFinal(true), "atacando primero a la guardia, se destruye el ayuntamiento enemigo");
    check(game->nextState == Enumeration::State::WinState, "y se gana");
    frame();
    check(Map::Instance()->isTutorial() && Map::Instance()->tutorial == nullptr, "la pantalla final sabe que era el tutorial");
}

// The player can not close the city, because the walls can not be demolished
static void checkClosedCity() {
    Tutorial *tutorial = Map::Instance()->tutorial;
    Human *human = Human::Instance();
    BuildingManager *buildings = human->getBuildingManager();
    WorldGeometry *world = WorldGeometry::Instance();
    const Vector2<f32> hall = human->hallPosition.toVector2(), enemy = IA::Instance()->hallPosition.toVector2();
    for (std::size_t i = 0; i < tutorial->steps.size(); i++) if (tutorial->steps[i].title == "Build walls") tutorial->startStep(i);

    // As in checkWalledCity: 4 walls in each side, and the corners
    const Vector2<f32> center = world->correctBuildingPosition(hall, Box2D(Vector2<f32>(0, 0), Vector2<f32>(2 * cSize, 2 * cSize)));
    const f32 side = 9 * cSize;
    human->metalAmount = 20000;
    i32 built = 0;
    bool early = false;
    auto wall = [&](Vector2<f32> position, bool turned) {
        if (buildings->getUnfinishedAmount("Wall") + buildings->getAmount("Wall") != built) early = true;
        buildings->setBuildingMode("Wall");
        if (turned) buildings->tempBuilding->rotate();
        buildings->buildBuilding(position);
        buildings->leaveBuildingMode();
        built++;
        frame();
    };
    for (i32 x : {-1, 1}) for (i32 y : {-1, 1}) wall(center + Vector2<f32>(x * 10 * cSize, y * side), false);
    for (i32 i = 0; i < 4; i++) {
        const f32 along = -6 * cSize + i * 320;
        wall(center + Vector2<f32>(along, -side), false);
        wall(center + Vector2<f32>(along, side), false);
        wall(center + Vector2<f32>(-side, along), true);
        if (i == 3) human->metalAmount = 1000;
        wall(center + Vector2<f32>(side, along), true);
    }
    check(!early, "mientras quede salida, no se quita ninguna muralla");
    check(buildings->getUnfinishedAmount("Wall") + buildings->getAmount("Wall") == built - 1 && human->metalAmount == 1000, "al cerrar la ciudad, se quita solo la última y se devuelve su coste");
    const Box2D cell(Vector2<f32>(0, 0), Vector2<f32>(cSize, cSize));
    check(AStar(world->getValidCell(hall, enemy, cell), world->getValidCell(enemy, hall, cell)).Search(), "y vuelve a haber camino");
}

// The trees are obstacles, but they do not leave any part of the map alone
static void checkScenery() {
    WorldGeometry *world = WorldGeometry::Instance();
    const auto &scenery = Map::Instance()->scenery;
    bool closed = !scenery.empty();
    for (Model *model : scenery) {
        const Vector3<f32> position = model->getPosition();
        closed = closed && world->positionToCell(Vector2<f32>(position.x, position.z))->isTerrainClosed();
    }
    check(closed, "nadie puede atravesar los árboles del tutorial");

    std::set<Cell*> reached = {world->positionToCell(Human::Instance()->hallPosition.toVector2())};
    std::vector<Cell*> pending(reached.begin(), reached.end());
    while (!pending.empty()) {
        Cell *cell = pending.back();
        pending.pop_back();
        for (Cell *next : cell->getNeighbors()) {
            if (next->isTerrainClosed() || world->isCornerClosed(cell, next) || !reached.insert(next).second) continue;
            pending.push_back(next);
        }
    }
    i32 alone = 0;
    for (Cell *cell : world->mCells) alone += !cell->isTerrainClosed() && !reached.count(cell);
    check(alone == 0, "y se puede llegar a todo el mapa rodeándolos");
}

// What the player waits for: the buildings, and the citizens for more troops
static void checkWaits() {
    Human *human = Human::Instance();
    BuildingManager *buildings = human->getBuildingManager();
    UnitManager *units = human->getUnitManager();
    auto measure = [](auto condition) {
        i32 frames = 0;
        playUntil([&] { frames++; return condition(); }, 120);
        return frames / (f32)FPS;
    };
    human->metalAmount = 20000;
    const std::pair<const char *, Vector2<f32>> places[] = {{"House", {0, 600}}, {"Barrack", {-600, 40}}, {"Tower", {600, 0}}};
    f32 longest = 0;
    for (const auto &[type, gap] : places) {
        buildings->createBuilding(human->hallPosition.toVector2() + gap, type, -1);
        const f32 seconds = measure([&, type = type] { return buildings->getAmount(type) > 0; });
        std::cout << type << ": " << seconds << " s" << std::endl;
        longest = std::max(longest, seconds);
    }
    check(longest <= 16, "en el tutorial, ninguna obra pasa de 16 s");

    units->giveTroop("StandardM");
    units->giveTroop("StandardR");
    human->citizens = 0;
    const f32 seconds = measure([&] {
        units->createTroop("StandardM");
        return units->getInHallTroops()->size() >= 5;
    });
    std::cout << "de dos tropas a cinco: " << seconds << " s" << std::endl;
    check(seconds <= 25, "y para la batalla final se llega de dos tropas a cinco en menos de 25 s");
}

static void checkSkippingSteps() {
    Tutorial *tutorial = Map::Instance()->tutorial;
    Human *human = Human::Instance();
    BuildingManager *buildings = human->getBuildingManager();
    const i32 metal = human->metalAmount;
    buildings->createBuilding(human->hallPosition.toVector2() + Vector2<f32>(-600, 40), "Barrack", 35);
    human->metalAmount = metal;
    bool given = true;
    // All of them but the last one
    while (tutorial->current < tutorial->steps.size() - 1) {
        const auto objectives = tutorial->steps[tutorial->current].objectives;
        // Skipping while the player is placing something
        buildings->setBuildingMode("House");
        tutorial->skip();
        playUntil([] { return false; }, 0.2f);
        for (const auto &objective : objectives) {
            if (objective.kind != Tutorial::Do && objective.type != "Wall" && !tutorial->isDone(objective)) given = false;
        }
    }
    check(given, "al saltar un paso, da hecho lo que pedía");
    check(buildings->getAmount("House") == 1 && buildings->getAmount("Barrack") == 1 && buildings->getAmount("Siderurgy") == 1 && buildings->getAmount("Tower") == 1, "un edificio de cada, también el que estaba en obras");
    check(human->metalAmount >= metal, "sin cobrarlos");
    check(human->getUnitManager()->getInMapTroops()->size() == 2, "y dos tropas en el mapa");
    check(IA::Instance()->getUnitManager()->getInMapTroops()->size() == 1, "sin la patrulla, que estorbaría en la batalla final");
    check(fightFinal(false) && Game::Instance()->nextState == Enumeration::State::WinState, "jugando solo el último paso, y sin hacer caso a la guardia, se gana");
}

// The map of the tutorial, whose enemy does nothing, and how the other maps are won
static void checkTutorial() {
    Game *game = Game::Instance();
    startMap("tutorial", "Drorania", "Kaonov");
    checkSteps();
    leaveMatch();
    startMap("tutorial", "Drorania", "Kaonov");
    IA *ia = IA::Instance();
    Human *human = Human::Instance();
    WorldGeometry *world = WorldGeometry::Instance();
    BuildingManager *buildings = ia->getBuildingManager();
    std::map<i32, Unit *> *guards = ia->getUnitManager()->getInMapTroops();
    const Vector2<f32> hall = human->hallPosition.toVector2(), enemy = ia->hallPosition.toVector2();
    Building *main = buildings->getBuildings()->begin()->second;
    check(main->getType() == "MainBuilding" && main->getCurrentHP() == 600, "el ayuntamiento enemigo empieza con 600 de vida");
    check(guards->size() == 1, "tiene una tropa de guardia");
    playUntil([] { return false; }, 1);
    const Vector2<f32> post = guards->begin()->second->getPosition();

    // Its sensor is a square, and the biggest building of the player can be at the limit of the city
    const f32 sight = std::hypot(guards->begin()->second->getViewRadius(), guards->begin()->second->getViewRadius()) / 2;
    check(std::hypot(post.x - hall.x, post.y - hall.y) > human->buildableRange + std::hypot(sight, sight) + 400, "la guardia no ve la ciudad del jugador");

    i32 cells = 0, closed = 0;
    for (const Cell *cell : world->getCells()) {
        const Vector2<f32> gap = cell->getPosition() - hall;
        if (std::hypot(gap.x, gap.y) > human->buildableRange) continue;
        cells++;
        if (cell->isTerrainClosed()) closed++;
    }
    std::cout << "celdas de la ciudad con ladera: " << closed << " de " << cells << std::endl;
    check(closed * 20 < cells, "casi toda la zona de la ciudad es llana");
    const Box2D unit(Vector2<f32>(0, 0), Vector2<f32>(cSize, cSize));
    AStar way(world->getValidCell(hall, enemy, unit), world->getValidCell(enemy, hall, unit));
    check(way.Search(), "hay camino entre los dos ayuntamientos");

    ia->metalAmount = ia->crystalAmount = 20000;
    const std::size_t before = buildings->getBuildings()->size();
    check(!playUntil([&] {
        return game->changePending || buildings->getBuildings()->size() != before || ia->getUnitManager()->getTotalTroopAmount() != 1;
    }, 600), "en 10 minutos, el enemigo ni construye ni entrena nada, y nadie gana");
    const Vector2<f32> moved = guards->begin()->second->getPosition() - post;
    check(std::hypot(moved.x, moved.y) < cSize, "y la guardia sigue en su sitio");

    Unit *visitor = human->getUnitManager()->placeTroop("StandardM", post + Vector2<f32>(-250, 0));
    check(playUntil([&] { return guards->begin()->second->getTarget() == visitor; }, 3), "la guardia ataca a quien se acerca");
    game->Render();
    buildings->deleteBuilding(main->getID());
    frame();
    check(game->changePending && game->nextState == Enumeration::State::WinState, "se gana al destruir el ayuntamiento enemigo");
    leaveMatch();

    startMap("tutorial", "Drorania", "Kaonov");
    checkCitySteps();
    leaveMatch();
    startMap("tutorial", "Drorania", "Kaonov");
    checkTroopSteps();
    leaveMatch();
    startMap("tutorial", "Drorania", "Kaonov");
    checkClosedCity();
    leaveMatch();
    startMap("tutorial", "Drorania", "Kaonov");
    checkScenery();
    checkCrowd();
    checkEdges();
    checkWaits();
    leaveMatch();
    startMap("tutorial", "Drorania", "Kaonov");
    checkSkippingSteps();
    leaveMatch();

    startMap("level2_map", "Drorania", "Kaonov");
    human->getBuildingManager()->createBuilding(human->hallPosition.toVector2() + Vector2<f32>(-800, 0), "Hospital", 0);
    playUntil([] { return false; }, 1);
    check(human->getBuildingManager()->getAmount("Hospital") == 1 && !game->changePending, "en Frozen Valley, un hospital ya no gana la partida");
    check(human->getBuildingManager()->getBuildingData("House").buildingTime == 25 && human->getMaxPeople() == 5 && Map::Instance()->getCitizenIncrement() == 1, "las partidas normales tardan lo de siempre");
    check(Map::Instance()->tutorial == nullptr && !Map::Instance()->isTutorial() && ia->updateTimer->isRunning(), "y la IA juega, aunque antes se haya jugado el tutorial");
    ia->getBuildingManager()->deleteBuilding(ia->getBuildingManager()->getBuildings()->begin()->first);
    frame();
    check(game->changePending && game->nextState == Enumeration::State::WinState, "y destruir el ayuntamiento enemigo, sí");
    leaveMatch();
}

int main(int argc, char **argv) {
    const bool checks = argc > 1 && std::string(argv[1]) == "checks";
    const std::string behaviour = checks ? "Neutral" : argc > 1 ? argv[1] : "VeryHappy";
    const bool rich = argc > 2 && std::string(argv[2]) == "rich";
    const i32 seconds = argc > 3 ? std::atoi(argv[3]) : 60;
    const std::string map = argc > 4 ? argv[4] : "test_map";
    const std::string breed = argc > 5 ? argv[5] : "Kaonov";

    Game *game = Game::Instance();
    game->Init();
    glfwSwapInterval(0);
    const std::string mode = argc > 1 ? argv[1] : "";
    if (mode == "series" || mode == "tutorial") {
        if (mode == "series") playSeries();
        else checkTutorial();
        std::cout << (failures ? "FALLAN " + std::to_string(failures) : "TODO BIEN") << std::endl;
        game->CleanUp();
        return failures ? 1 : 0;
    }
    Map::Instance()->setMap("media/maps/" + map + "/map.json");
    Map::Instance()->setBreeds(breed == "Kaonov" ? "Drorania" : "Kaonov", breed);
    game->changeState(Enumeration::State::GameState);
    game->Input();
    if (!Map::Instance()->iaEnabled) {
        std::cerr << "La IA no está activada en " << map << std::endl;
        return 2;
    }
    std::cout << "empieza con " << IA::Instance()->getBehaviourName() << std::endl;
    check(readBehaviours(map).count(IA::Instance()->getBehaviourName()), "la partida empieza con una de las de su mapa");
    if (checks) checkBehaviours();
    if (!setBehaviour(behaviour)) {
        std::cerr << "No existe la personalidad " << behaviour << std::endl;
        return 2;
    }

    if (checks) {
        checkDecisions();
        std::cout << (failures ? "FALLAN " + std::to_string(failures) : "TODO BIEN") << std::endl;
        game->CleanUp();
        return failures ? 1 : 0;
    }

    IA *ia = IA::Instance();
    const i32 frames = seconds * FPS;
    i32 firstTroop = -1, played = 0;
    bool tooManyWorkshops = false, early = false, unpaid = false, outside = false, climbing = false, onSlope = false;
    // Saving for something counts as a decision
    i32 idle = 0, longestIdle = 0;
    ia->updateTimer->setCallback([&, ia] {
        idle = ia->rootNode->Update() == Enumeration::BehaviourState::Success ? 0 : idle + 1;
        longestIdle = std::max(longestIdle, idle);
    });
    std::map<i32, i32> started;
    for (const auto &building : *ia->getBuildingManager()->getBuildings()) started[building.first] = -1;
    for (i32 i = 0; i <= frames && !game->changePending; i++) {
        if (rich) {
            ia->metalAmount = ia->crystalAmount = 20000;
            ia->citizens = 100;
            ia->maxPeople = 400;
        }
        if (i % (REPORT_SECONDS * FPS) == 0) report(i / FPS);
        const i32 metal = ia->metalAmount + ia->getMetalProduction(), expansions = ia->influenceRangeIncrements;
        const std::size_t troops = ia->getUnitManager()->getInQueueTroops()->size();
        frame();
        played = i / FPS;
        i32 spent = (ia->influenceRangeIncrements - expansions) * Player::EXPANSION_COST;
        for (const auto &[id, building] : *ia->getBuildingManager()->getBuildings()) {
            if (!started.count(id)) {
                started[id] = i;
                spent += building->getMetalCost();
                if (ia->getDistanceToHall(building->getPosition()) > ia->buildableRange) outside = true;
                for (const Cell *cell : WorldGeometry::Instance()->getCells()) {
                    if (cell->getInhabitingBuilding() == building && cell->isTerrainClosed()) onSlope = true;
                }
            }
            if (building->getFinished() && started[id] >= 0) {
                if (i - started[id] < building->getBuildingTime() * FPS - 1) early = true;
                started[id] = -1;
            }
        }
        for (const auto &troop : *ia->getUnitManager()->getInMapTroops()) {
            if (WorldGeometry::Instance()->positionToCell(troop.second->getPosition())->isTerrainClosed()) climbing = true;
        }
        if (ia->getUnitManager()->getInQueueTroops()->size() > troops) spent += 120;
        if (spent > metal) unpaid = true;
        if (firstTroop < 0 && ia->getUnitManager()->getTotalTroopAmount() > 0) firstTroop = i / FPS;
        BuildingManager *buildings = ia->getBuildingManager();
        if (buildings->getAmount("Workshop") + buildings->getUnfinishedAmount("Workshop") > 1) tooManyWorkshops = true;
        // It is drawn from time to time, only to check that it can be
        if (i % (10 * FPS) == 0) game->Render();
        else if (i % FPS == 0) glfwPollEvents();
    }
    // Criteria of docs/specs/implemented/ia/spec.md
    BehaviourTree *tree = ia->tree;
    UnitManager *units = ia->getUnitManager();
    i32 groups[] = {0, 0, 0};
    for (const char *type : {"StandardM", "AdvancedM", "Idol", "StandardR", "AdvancedR", "Desintegrator", "Launcher"}) {
        groups[tree->getGroup(type)] += units->getTroopAmount(type);
    }
    check(!tooManyWorkshops, "no ha tenido más de un taller");
    check(!climbing && !onSlope, "ni sus tropas ni sus edificios están en las laderas");
    check(!early && !unpaid && !outside, "respeta los tiempos de obra, los costes y el límite del terreno");
    std::cout << "sin decidir nada, como mucho " << longestIdle << " s" << std::endl;
    if (!rich) check(longestIdle < 60, "no pasa 60 s sin decidir nada");
    if (rich && seconds >= 95) check(units->getTotalTroopAmount() >= 10, "tiene al menos 10 tropas");
    if (!rich && seconds >= 180) check(firstTroop >= 0 && firstTroop <= 180, "ha tenido una tropa antes de 3 minutos");
    // If it wins before, it can have no workshop yet
    if (!rich && played >= 480) {
        check(groups[0] > 0 && groups[1] > 0 && groups[2] > 0, "tiene tropas de los tres grupos");
    }
    const i32 towers = tree->countBuildings("Tower");
    std::cout << "torres " << towers << std::endl;
    check(towers <= (ia->getEverAttacked() ? 4 : 2), "no llena la ciudad de torres");
    if (!rich && played >= 480) check(towers >= 1, "tiene alguna torre");
    std::cout << "FIN";
    if (game->changePending) std::cout << ": ha ganado " << (game->nextState == Enumeration::State::WinState ? "el jugador" : "la IA");
    std::cout << std::endl;
    game->CleanUp();
    return failures ? 1 : 0;
}
