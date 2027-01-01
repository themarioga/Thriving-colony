#include "Tutorial.h"
#include "Hud.h"
#include "Human.h"
#include "IA.h"
#include "Language.h"
#include "Map.h"
#include "GraphicEngine/Window.h"
#include "IOEngine/IO.h"
#include "PathPlanner/AStar.h"
#include "WorldEngine/Cell.h"
#include "WorldEngine/WorldGeometry.h"

#include <algorithm>
#include <cmath>

// Seconds that a finished step is still shown
static const f32 DONE_SECONDS = 1.0f;

// What has to be done with the camera
static const f32 MOVE_DISTANCE = 600.0f;
static const f32 TURN_DEGREES = 45.0f;
static const f32 TILT_DEGREES = 10.0f;
// From the town hall
static const f32 HOME_DISTANCE = 50.0f;

// The circles are in the line between both town halls. This one, from the one of the player
static const f32 FRONT_DISTANCE = 1000.0f;
static const f32 ZONE_RADIUS = 300.0f;
static const f32 WALLS_RADIUS = 500.0f;
// Where the patrol waits: not before, and not so near of a tower or of a troop that they fight on their own
static const f32 PATROL_DISTANCE = 1700.0f;
static const f32 PATROL_GAP = 750.0f;
// From its town hall. They are deployed here when the step is skipped
static const f32 DEPLOY_DISTANCE = 500.0f;

// Point in the line between both town halls
static Vector2<f32> towardsEnemy(f32 distance) {
    const Vector2<f32> hall = Human::Instance() -> hallPosition.toVector2();
    const Vector2<f32> way = IA::Instance() -> hallPosition.toVector2() - hall;
    return hall + way * (distance / std::hypot(way.x, way.y));
}

Tutorial::Tutorial() : current(0), doneTime(0), lastZoom(0), zoneRadius(0), lastWall(0), patrol(-1), screen(nullptr) {
    createSteps();
    screen = new TutorialScreen([this] { skip(); });
    startStep(0);
}

Tutorial::~Tutorial() {
    delete screen;
}

void Tutorial::createSteps() {
    steps = {
        {"Welcome", "This is your <em>town hall</em>, the heart of your city. If it is destroyed, you lose the match.", {}, {}},
        {"Move the camera", "Take the cursor to the <em>edge of the screen</em> to move around the map.", {
            {"Move around the map", Do, "", [this] { return camera.moved >= MOVE_DISTANCE; }},
        }, {}},
        {"Turn the camera", "Hold the <em>middle button</em> of the mouse and move it: to the sides to turn, and up or down to tilt.", {
            {"Turn to one side", Do, "", [this] { return camera.turned >= TURN_DEGREES; }},
            {"Tilt up or down", Do, "", [this] { return camera.tilted >= TILT_DEGREES; }},
        }, {}},
        {"Zoom", "Use the <em>wheel</em> of the mouse to see your city from nearer or from further away.", {
            {"Zoom in", Do, "", [this] { return camera.zoomedIn; }},
            {"Zoom out", Do, "", [this] { return camera.zoomedOut; }},
        }, {}},
        {"Back home", "Press <em>Space</em> to go back to your town hall. If you have chosen a troop, the camera goes to it.", {
            {"Go back to your town hall", Do, "", [this] { return camera.centered; }},
        }, {}},
        {"Build a home", "Choose the <em>home</em> in the bar below, and click on the ground. <em>R</em> turns it, and the <em>right button</em> cancels. If it is blue, it can not be built there.", {
            {"Place a home", Build, "House", nullptr},
        }, {"House"}},
        {"The resources", "They are at the top. To build, you need <em>metal</em>, and sometimes <em>crystal</em>. Each home has room for 5 <em>denizens</em>, and the <em>citizens</em> arrive little by little. The blue bar over the home shows how much is left.", {
            {"Wait until the home is finished", Finish, "House", nullptr},
        }, {}},
        {"A place to train", "Your troops are trained in the barrack. Choose <em>Infantry</em> in the bar, and leave some room around your town hall.", {
            {"Place a barrack", Build, "Barrack", nullptr},
        }, {"Barrack"}},
        {"Earn metal", "Each <em>siderurgy</em> gives you metal every second. With more of them, you will grow faster. Crystal comes from the quarries.", {
            {"Place a siderurgy", Build, "Siderurgy", nullptr},
            {"Wait until the barrack is finished", Finish, "Barrack", nullptr},
        }, {"Siderurgy"}},
        {"Train a troop", "Click on your barrack, or on <em>Open Panel</em> and its tab, and choose a troop. Each one costs metal and some of your citizens.", {
            {"Train any troop", Train, "StandardM", nullptr},
        }, {}},
        {"Deploy your troop", "New troops wait in your town hall. Open the panel, choose <em>Deploy selected troop</em> in its main tab, and then <em>right click</em> on the ground.", {
            {"Take a troop out to the map", Deploy, "", nullptr},
        }, {}, nullptr, 1},
        {"Move your troop", "Choose it with a <em>left click</em>, and send it with a <em>right click</em>. The yellow circle shows where to go.", {
            {"Take a troop to the circle", Do, "", [this] { return isTroopInZone(); }},
        }, {}, [this] { markFront(ZONE_RADIUS); }, 1},
        {"Defend your city", "A <em>watchtower</em> shoots at the enemies that come near: the circle is a good place for it. While it is built, train another troop. The <em>ranged</em> ones attack from far away.", {
            {"Place a watchtower", Build, "Tower", nullptr},
            {"Have two troops", Train, "StandardR", nullptr, 2},
            {"Deploy both of them", Deploy, "", nullptr, 2},
        }, {"Tower"}, [this] { markFront(ZONE_RADIUS); }},
        {"Build walls", "Choose the wall, and <em>press, drag and release</em> on the ground to build several in a row, for example in the circle. Nobody can go through them, so leave a way out for your troops.", {
            {"Build three walls", Build, "Wall", nullptr, 3},
            {"Wait until the watchtower is finished", Finish, "Tower", nullptr},
        }, {"Wall"}, [this] { markFront(WALLS_RADIUS); }},
        {"Attack", "An enemy patrol is coming to the circle. Choose a troop and <em>right click</em> on the enemy. If you hold <em>A</em> and right click on the ground, it goes there and attacks whatever it finds.", {
            {"Destroy the patrol", Do, "", [this] { return patrol != -1 && IA::Instance() -> getUnitManager() -> getInMapTroops() -> count(patrol) == 0; }},
        }, {}, [this] { sendPatrol(); }, 1},
        {"Retreat", "Choose a troop and press <em>R</em>, or right click on your town hall, and it will go back. In the panel you can retract or deploy all of them at once.", {
            {"Bring a troop back to your town hall", Do, "", [this] { return hasRetreated(); }},
        }, {}, nullptr, 0, true},
        {"The final battle", "You win when you destroy the enemy town hall, which is in the circle. A troop guards it: deploy all yours and send them holding <em>A</em>, to fight it first. You can train more.", {
            {"Destroy the enemy town hall", Do, "", [] { return IA::Instance() -> getBuildingManager() -> getAmount("MainBuilding") == 0; }},
        }, {}, [this] {
            zone = IA::Instance() -> hallPosition.toVector2();
            zoneRadius = WALLS_RADIUS;
        // One by one, the guard would win
        }, 2},
    };
}

Vector2<f32> Tutorial::getZone() const {
    return zone;
}

f32 Tutorial::getZoneRadius() const {
    return zoneRadius;
}

void Tutorial::markFront(f32 radius) {
    zone = towardsEnemy(FRONT_DISTANCE);
    zoneRadius = radius;
}

void Tutorial::startStep(std::size_t step) {
    current = step;
    doneTime = 0;
    zoneRadius = 0;
    if (current >= steps.size()) {
        delete screen;
        screen = nullptr;
        Hud::Instance() -> setHighlight("");
        return;
    }
    for (const std::string &type : steps[current].buildings) Hud::Instance() -> setButtonStatus(type, true);
    if (steps[current].start) steps[current].start();

    CameraController *controller = Map::Instance() -> getCamera();
    camera = CameraUse();
    lastTarget = controller -> getTargetPosition().toVector2();
    lastRotation = controller -> rotateDegrees;
    lastZoom = controller -> zoomDistanceFromTarget;

    std::vector<std::string> objectives;
    for (const Objective &o : steps[current].objectives) objectives.push_back(tr(o.text));
    screen -> setStep(tr("Step") + " " + std::to_string(current + 1) + " " + tr("of") + " " + std::to_string(steps.size()),
                      tr(steps[current].title), tr(steps[current].text), objectives);
}

void Tutorial::watchCamera() {
    CameraController *controller = Map::Instance() -> getCamera();

    // Only with the edges of the screen: Space also moves it
    const Vector2<f32> target = controller -> getTargetPosition().toVector2();
    if (controller -> isMoving()) camera.moved += std::hypot(target.x - lastTarget.x, target.y - lastTarget.y);
    lastTarget = target;

    const Vector2<f32> rotation = controller -> rotateDegrees;
    const f32 turned = std::abs(rotation.x - lastRotation.x);
    // From 359 to 1 there are 2 degrees
    camera.turned += std::min(turned, 360 - turned);
    camera.tilted += std::abs(rotation.y - lastRotation.y);
    lastRotation = rotation;

    const f32 zoom = controller -> zoomDistanceFromTarget;
    if (zoom < lastZoom) camera.zoomedIn = true;
    if (zoom > lastZoom) camera.zoomedOut = true;
    lastZoom = zoom;

    const Vector2<f32> hall = Human::Instance() -> hallPosition.toVector2();
    if (IO::Instance() -> getKeyboard() -> keyPressed(GLFW_KEY_SPACE) && std::hypot(target.x - hall.x, target.y - hall.y) < HOME_DISTANCE) {
        camera.centered = true;
    }
}

void Tutorial::watchTroops() {
    UnitManager *units = Human::Instance() -> getUnitManager();
    for (const auto &troop : *units -> getInMapTroops()) deployed.insert(troop.first);

    const Step &step = steps[current];
    if (step.needsTroopOutside) bringOutside();
    const i32 amount = units -> getInQueueTroops() -> size() + units -> getInHallTroops() -> size() + units -> getInMapTroops() -> size();
    if (amount < step.troops) {
        units -> giveTroop("StandardM");
        Hud::Instance() -> addToastToQueue(tr("A new troop has arrived at your town hall"));
    }
}

bool Tutorial::isTroopInZone() const {
    for (const auto &troop : *Human::Instance() -> getUnitManager() -> getInMapTroops()) {
        const Vector2<f32> gap = troop.second -> getPosition() - zone;
        if (std::hypot(gap.x, gap.y) < zoneRadius) return true;
    }
    return false;
}

bool Tutorial::hasRetreated() const {
    for (const auto &troop : *Human::Instance() -> getUnitManager() -> getInHallTroops()) {
        if (deployed.count(troop.first)) return true;
    }
    return false;
}

void Tutorial::bringOutside() {
    UnitManager *units = Human::Instance() -> getUnitManager();
    if (!units -> getInMapTroops() -> empty() || hasRetreated()) return;
    units -> placeTroop("StandardM", towardsEnemy(DEPLOY_DISTANCE));
    Hud::Instance() -> addToastToQueue(tr("A new troop has arrived near your town hall"));
}

void Tutorial::openWalls() {
    BuildingManager *buildings = Human::Instance() -> getBuildingManager();
    auto findLast = [buildings] {
        Building *last = nullptr;
        // They are in the order in which they were built
        for (const auto &building : *buildings -> getBuildings()) {
            if (building.second -> getType() == "Wall") last = building.second;
        }
        return last;
    };
    Building *wall = findLast();
    // The way is only searched when there is a new one
    if (wall == nullptr || wall -> getID() <= lastWall) return;
    lastWall = wall -> getID();

    WorldGeometry *world = WorldGeometry::Instance();
    const Vector2<f32> hall = Human::Instance() -> hallPosition.toVector2(), enemy = IA::Instance() -> hallPosition.toVector2();
    const Box2D troop(Vector2<f32>(0, 0), Vector2<f32>(cSize, cSize));
    for (; wall != nullptr; wall = findLast()) {
        Cell *from = world -> getValidCell(hall, enemy, troop), *to = world -> getValidCell(enemy, hall, troop);
        if (from != nullptr && to != nullptr && AStar(from, to).Search()) return;

        Human::Instance() -> metalAmount += wall -> getMetalCost();
        Human::Instance() -> crystalAmount += wall -> getCrystalCost();
        buildings -> deleteBuilding(wall -> getID());
        Hud::Instance() -> addToastToQueue(tr("The last wall has been removed, because your troops could not go out"));
    }
}

void Tutorial::sendPatrol() {
    Human *human = Human::Instance();
    const Vector2<f32> enemy = IA::Instance() -> hallPosition.toVector2();
    auto isNear = [](const Entity *entity, Vector2<f32> point) {
        const Vector2<f32> gap = entity -> getPosition() - point;
        return std::hypot(gap.x, gap.y) < PATROL_GAP;
    };
    auto isSeen = [&](Vector2<f32> point) {
        for (const auto &building : *human -> getBuildingManager() -> getBuildings()) {
            if (building.second -> getType() == "Tower" && isNear(building.second, point)) return true;
        }
        for (const auto &troop : *human -> getUnitManager() -> getInMapTroops()) {
            if (isNear(troop.second, point)) return true;
        }
        return false;
    };

    const Vector2<f32> hall = human -> hallPosition.toVector2();
    const f32 last = std::hypot(enemy.x - hall.x, enemy.y - hall.y) - DEPLOY_DISTANCE;
    f32 distance = PATROL_DISTANCE;
    while (distance < last && isSeen(towardsEnemy(distance))) distance += cSize;
    zone = towardsEnemy(std::min(distance, last));
    zoneRadius = ZONE_RADIUS;

    Unit *troop = IA::Instance() -> getUnitManager() -> placeTroop("StandardM", towardsEnemy(last));
    troop -> setPathToTarget(zone);
    patrol = troop -> getID();
}

bool Tutorial::isDone(const Objective &objective) const {
    BuildingManager *buildings = Human::Instance() -> getBuildingManager();
    UnitManager *units = Human::Instance() -> getUnitManager();
    const i32 inMap = units -> getInMapTroops() -> size(), inHall = units -> getInHallTroops() -> size();
    switch (objective.kind) {
        case Build: return buildings -> getAmount(objective.type) + buildings -> getUnfinishedAmount(objective.type) >= objective.amount;
        case Finish: return buildings -> getAmount(objective.type) > 0;
        case Train: return inMap + inHall >= objective.amount;
        case Deploy: return inMap >= objective.amount;
        default: return objective.done();
    }
}

bool Tutorial::isOrdered(const Objective &objective) const {
    if (isDone(objective)) return true;
    Human *human = Human::Instance();
    UnitManager *units = human -> getUnitManager();
    if (objective.kind == Finish) return human -> getBuildingManager() -> getUnfinishedAmount(objective.type) > 0;
    if (objective.kind == Train) return (i32)(units -> getInQueueTroops() -> size() + units -> getInHallTroops() -> size() + units -> getInMapTroops() -> size()) >= objective.amount;
    // Only the click on the ground is left, or there is nothing to deploy yet
    if (objective.kind == Deploy) return units -> isDeployingTroop() || units -> getInHallTroops() -> empty();
    return false;
}

void Tutorial::help(const Objective &objective) {
    if (objective.kind == Do || objective.kind == Deploy) return;

    Human *human = Human::Instance();
    i32 metal, crystal, citizens = 0;
    if (objective.kind == Train) {
        const UnitData &data = human -> getUnitManager() -> getUnitData(objective.type);
        metal = data.metalCost;
        crystal = data.crystalCost;
        citizens = data.citizensVariation;
    } else {
        BuildingManager *buildings = human -> getBuildingManager();
        const BuildingData &data = buildings -> getBuildingData(objective.type);
        const i32 left = objective.amount - buildings -> getAmount(objective.type) - buildings -> getUnfinishedAmount(objective.type);
        metal = data.metalCost * left;
        crystal = data.crystalCost * left;
    }

    if (!human -> isSolvent(metal, crystal, 0)) {
        human -> metalAmount = std::max(human -> metalAmount, metal);
        human -> crystalAmount = std::max(human -> crystalAmount, crystal);
        Hud::Instance() -> addToastToQueue(tr("You have received the resources that you needed"));
    }
    // There can be more than the ones that fit, but only until the troop is trained
    if (human -> getCitizens() < citizens) human -> modifyCitizens(citizens - human -> getCitizens());
}

void Tutorial::skip() {
    for (const Objective &objective : steps[current].objectives) {
        if (!isDone(objective)) give(objective);
    }
    // It would be in the way of the final battle
    if (patrol != -1) IA::Instance() -> getUnitManager() -> deleteUnit(patrol);
    startStep(current + 1);
}

void Tutorial::give(const Objective &objective) {
    // No other step needs the walls
    if (objective.kind == Do || objective.type == "Wall") return;

    Human *human = Human::Instance();
    if (objective.kind == Train) {
        while (!isDone(objective)) human -> getUnitManager() -> giveTroop(objective.type);
        return;
    }
    if (objective.kind == Deploy) {
        human -> getUnitManager() -> deployAllTroops(towardsEnemy(DEPLOY_DISTANCE));
        return;
    }

    BuildingManager *buildings = human -> getBuildingManager();
    for (const auto &building : *buildings -> getBuildings()) {
        if (building.second -> getType() != objective.type || building.second -> getFinished()) continue;
        building.second -> finishNow();
        return;
    }

    // The player could be placing another one
    buildings -> leaveBuildingMode();
    WorldGeometry *world = WorldGeometry::Instance();
    const BuildingData &data = buildings -> getBuildingData(objective.type);
    const Box2D box(Vector2<f32>(0, 0), Vector2<f32>(data.cellsX * cSize, data.cellsY * cSize));
    const Vector2<f32> hall = human -> hallPosition.toVector2();
    // A tower next to the town hall would not defend much
    Cell *cell = world -> getValidCell(objective.type == "Tower" ? zone : hall, hall, box, true);
    if (cell == nullptr) return;

    const i32 metal = human -> metalAmount, crystal = human -> crystalAmount;
    buildings -> createBuilding(world -> correctBuildingPosition(cell -> getPosition(), box), objective.type, 0);
    human -> metalAmount = metal;
    human -> crystalAmount = crystal;
}

void Tutorial::Update() {
    if (current >= steps.size()) return;
    watchCamera();
    watchTroops();
    openWalls();

    const std::vector<Objective> &objectives = steps[current].objectives;
    if (objectives.empty()) return;

    bool all = true;
    for (std::size_t i = 0; i < objectives.size(); i++) {
        const bool done = isDone(objectives[i]);
        screen -> setObjectiveDone(i, done);
        all = all && done;
    }

    // One thing at a time: the first one that the player has not ordered yet
    static const Objective BARRACK = {"", Build, "Barrack", nullptr};
    const auto it = std::find_if(objectives.begin(), objectives.end(), [this](const Objective &o) { return !isOrdered(o); });
    const Objective *next = it != objectives.end() ? &*it : nullptr;
    // It could have been destroyed
    if (next != nullptr && next -> kind == Train && !isOrdered(BARRACK)) next = &BARRACK;

    const bool placing = Human::Instance() -> getBuildingManager() -> isBuilding();
    std::string highlight;
    if (next != nullptr && !placing) highlight = next -> kind == Deploy ? "deploy" : next -> type;
    Hud::Instance() -> setHighlight(highlight);
    if (next != nullptr) help(*next);

    doneTime = all ? doneTime + Window::Instance() -> getDeltaTime() : 0;
    if (doneTime >= DONE_SECONDS) startStep(current + 1);
}
