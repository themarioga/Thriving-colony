#include "Tutorial.h"
#include "Hud.h"
#include "Human.h"
#include "Language.h"
#include "Map.h"
#include "GraphicEngine/Window.h"
#include "IOEngine/IO.h"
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

Tutorial::Tutorial() : current(0), doneTime(0), lastZoom(0), screen(nullptr) {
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
    };
}

void Tutorial::startStep(std::size_t step) {
    current = step;
    doneTime = 0;
    if (current >= steps.size()) {
        delete screen;
        screen = nullptr;
        Hud::Instance() -> setHighlight("");
        return;
    }
    for (const std::string &type : steps[current].buildings) Hud::Instance() -> setButtonStatus(type, true);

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

bool Tutorial::isDone(const Objective &objective) const {
    BuildingManager *buildings = Human::Instance() -> getBuildingManager();
    UnitManager *units = Human::Instance() -> getUnitManager();
    switch (objective.kind) {
        case Build: return buildings -> getAmount(objective.type) + buildings -> getUnfinishedAmount(objective.type) > 0;
        case Finish: return buildings -> getAmount(objective.type) > 0;
        case Train: return !units -> getInHallTroops() -> empty() || !units -> getInMapTroops() -> empty();
        default: return objective.done();
    }
}

bool Tutorial::isOrdered(const Objective &objective) const {
    if (isDone(objective)) return true;
    Human *human = Human::Instance();
    if (objective.kind == Finish) return human -> getBuildingManager() -> getUnfinishedAmount(objective.type) > 0;
    if (objective.kind == Train) return !human -> getUnitManager() -> getInQueueTroops() -> empty();
    return false;
}

void Tutorial::help(const Objective &objective) {
    if (objective.kind == Do) return;

    Human *human = Human::Instance();
    i32 metal, crystal, citizens = 0;
    if (objective.kind == Train) {
        const UnitData &data = human -> getUnitManager() -> getUnitData(objective.type);
        metal = data.metalCost;
        crystal = data.crystalCost;
        citizens = data.citizensVariation;
    } else {
        const BuildingData &data = human -> getBuildingManager() -> getBuildingData(objective.type);
        metal = data.metalCost;
        crystal = data.crystalCost;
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
    startStep(current + 1);
}

void Tutorial::give(const Objective &objective) {
    if (objective.kind == Do) return;

    Human *human = Human::Instance();
    if (objective.kind == Train) {
        human -> getUnitManager() -> giveTroop(objective.type);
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
    Cell *cell = world -> getValidCell(hall, hall, box, true);
    if (cell == nullptr) return;

    const i32 metal = human -> metalAmount, crystal = human -> crystalAmount;
    buildings -> createBuilding(world -> correctBuildingPosition(cell -> getPosition(), box), objective.type, 0);
    human -> metalAmount = metal;
    human -> crystalAmount = crystal;
}

void Tutorial::Update() {
    if (current >= steps.size()) return;
    watchCamera();

    const std::vector<Objective> &objectives = steps[current].objectives;
    if (objectives.empty()) return;

    bool all = true;
    for (std::size_t i = 0; i < objectives.size(); i++) {
        const bool done = isDone(objectives[i]);
        screen -> setObjectiveDone(i, done);
        all = all && done;
    }

    // One thing at a time: the first one that the player has not ordered yet
    const auto next = std::find_if(objectives.begin(), objectives.end(), [this](const Objective &o) { return !isOrdered(o); });
    const bool placing = Human::Instance() -> getBuildingManager() -> isBuilding();
    Hud::Instance() -> setHighlight(next != objectives.end() && !placing ? next -> type : "");
    if (next != objectives.end()) help(*next);

    doneTime = all ? doneTime + Window::Instance() -> getDeltaTime() : 0;
    if (doneTime >= DONE_SECONDS) startStep(current + 1);
}
