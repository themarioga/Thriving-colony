/* Plays a match without the player doing anything, and writes what the AI has every few seconds.
 *
 * Usage: ia [personality] [normal|rich] [seconds] [map] [breed of the AI]
 *        ia checks: checks single decisions, instead of playing a match
 *
 * The time is simulated, so a minute of the match takes a few seconds. The window is never shown.
 * It is compiled with -fno-access-control, to see and to change the inside of the game.
 */
#include <dlfcn.h>
#include <cstdlib>
#include <iostream>
#include <map>
#include <string>

#include "Game.h"
#include "Human.h"
#include "IA.h"
#include "Map.h"
#include "AIEngine/CBuild.h"
#include "AIEngine/CRecruit.h"
#include "GraphicEngine/Window.h"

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
    IA *ia = IA::Instance();
    delete ia->rootNode;
    if (name == "VeryHappy") {
        ia->behaviour = Enumeration::IABehaviour::VeryHappy;
        ia->veryHappyBehaviour();
    } else if (name == "Happy") {
        ia->behaviour = Enumeration::IABehaviour::Happy;
        ia->happyBehaviour();
    } else if (name == "Neutral") {
        ia->behaviour = Enumeration::IABehaviour::Neutral;
        ia->neutralBehaviour();
    } else if (name == "Unhappy") {
        ia->behaviour = Enumeration::IABehaviour::Unhappy;
        ia->unhappyBehaviour();
    } else if (name == "VeryUnhappy") {
        ia->behaviour = Enumeration::IABehaviour::VeryUnhappy;
        ia->veryUnhappyBehaviour();
    } else {
        return false;
    }
    ia->chosenBehaviour = name;
    ia->tree->init(ia->behaviour);
    return true;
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
        ia->updateFastTimer->stop();
        ia->updateSlowTimer->stop();
        for (i32 i = 0; i < seconds * FPS; i++) {
            ia->updateFastTimer->running = ia->updateSlowTimer->running = false;
            frame();
        }
        tree->armyThreshold = armyThreshold;
    };
    // Only the army is missing
    tree->happinessThreshold = -1000;
    tree->metalThreshold = tree->crystalThreshold = tree->citizensThreshold = 0;
    tree->barnMilestone = tree->workshopMilestone = 1000;

    setResources(0, 0, 100);
    root->Update();
    check(priority() == "Barrack", "ahorra para un cuartel que no puede pagar");
    setResources(500, 0, 100);
    root->Update();
    check(amount("Barrack") == 1 && priority() == "-", "lo construye en cuanto puede, y olvida la prioridad");
    wait(1);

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
    check(units->getInQueueTroops()->size() == 1 && amount("House") == houses + 1, "con la cola llena, hace otra cosa");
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
    wait(1);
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
    wait(1);
    tree->armyThreshold = 1;
    tree->meleeThreshold = 1000;
    tree->mountedCreatureMilestone = 0;
    tree->creatureMilestone = 1000;
    setResources(0, 0, 2);
    ia->limitReached = true;
    root->Update();
    check(tree->getRequireCitizens() && priority() != "AdvancedM", "si faltan ciudadanos y no caben más, pide casas");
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
    buildings->createBuilding(ia->determinatePositionBuilding(Box2D(Vector2<f32>(0, 0), Vector2<f32>(2 * cSize, 2 * cSize))), "Workshop", 0);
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
    Map::Instance()->setMap("media/maps/" + map + "/map.json");
    Map::Instance()->setBreeds(breed == "Kaonov" ? "Drorania" : "Kaonov", breed);
    game->changeState(Enumeration::State::GameState);
    game->Input();
    if (!Map::Instance()->iaEnabled) {
        std::cerr << "La IA no está activada en " << map << std::endl;
        return 2;
    }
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
    i32 firstTroop = -1;
    bool tooManyWorkshops = false;
    for (i32 i = 0; i <= frames && !game->changePending; i++) {
        if (rich) {
            ia->metalAmount = ia->crystalAmount = 20000;
            ia->citizens = 100;
            ia->maxPeople = 400;
        }
        if (i % (REPORT_SECONDS * FPS) == 0) report(i / FPS);
        frame();
        if (firstTroop < 0 && ia->getUnitManager()->getTotalTroopAmount() > 0) firstTroop = i / FPS;
        BuildingManager *buildings = ia->getBuildingManager();
        if (buildings->getAmount("Workshop") + buildings->getUnfinishedAmount("Workshop") > 1) tooManyWorkshops = true;
        // It is drawn from time to time, only to check that it can be
        if (i % (10 * FPS) == 0) game->Render();
        else if (i % FPS == 0) glfwPollEvents();
    }
    // Criteria of docs/specs/ia/spec.md
    BehaviourTree *tree = ia->tree;
    UnitManager *units = ia->getUnitManager();
    i32 groups[] = {0, 0, 0};
    for (const char *type : {"StandardM", "AdvancedM", "Idol", "StandardR", "AdvancedR", "Desintegrator", "Launcher"}) {
        groups[tree->getGroup(type)] += units->getTroopAmount(type);
    }
    check(!tooManyWorkshops, "no ha tenido más de un taller");
    if (rich && seconds >= 60) check(units->getTotalTroopAmount() >= 10, "tiene al menos 10 tropas");
    if (!rich && seconds >= 180) check(firstTroop >= 0 && firstTroop <= 180, "ha tenido una tropa antes de 3 minutos");
    // With less time, or if it wins before, it can have no workshop yet
    if (!rich && seconds >= 600 && !game->changePending) {
        check(groups[0] > 0 && groups[1] > 0 && groups[2] > 0, "tiene tropas de los tres grupos");
    }
    std::cout << "FIN";
    if (game->changePending) std::cout << ": ha ganado " << (game->nextState == Enumeration::State::WinState ? "el jugador" : "la IA");
    std::cout << std::endl;
    game->CleanUp();
    return failures ? 1 : 0;
}
