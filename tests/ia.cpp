/* Plays a match without the player doing anything, and writes what the AI has every few seconds.
 *
 * Usage: ia [personality] [normal|rich] [seconds] [map] [breed of the AI]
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
    if (auto build = dynamic_cast<CBuild *>(node)) return build->type;
    if (auto recruit = dynamic_cast<CRecruit *>(node)) return recruit->type;
    return "-";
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

int main(int argc, char **argv) {
    const std::string behaviour = argc > 1 ? argv[1] : "VeryHappy";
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

    IA *ia = IA::Instance();
    const i32 frames = seconds * FPS;
    for (i32 i = 0; i <= frames && !game->changePending; i++) {
        if (rich) {
            ia->metalAmount = ia->crystalAmount = 20000;
            ia->citizens = 100;
            ia->maxPeople = 400;
        }
        if (i % (REPORT_SECONDS * FPS) == 0) report(i / FPS);
        frame();
        // It is drawn from time to time, only to check that it can be
        if (i % (10 * FPS) == 0) game->Render();
        else if (i % FPS == 0) glfwPollEvents();
    }
    std::cout << "FIN";
    if (game->changePending) std::cout << ": ha ganado " << (game->nextState == Enumeration::State::WinState ? "el jugador" : "la IA");
    std::cout << std::endl;
    game->CleanUp();
    return 0;
}
