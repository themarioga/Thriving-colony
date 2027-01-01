#include "StartMenu.h"
#include "Language.h"
#include "Game.h"
#include <SoundEngine/SoundSystem.h>

static void playClick() {
    SoundSystem::Instance() -> playSFXEvent("MenuClick");
}

StartMenu::StartMenu() : UIScreen("media/ui/start.rml") {
#ifdef USEVIDEO
    video = new Video("media/videos/Pantalla_menu.mp4");
    video -> play();
    video -> setLoop(true);
#endif

    races = {"Drorania", "Kaonov"};

    ResourceJSON *r = (ResourceJSON*)IO::Instance() -> getResourceManager() -> getResource("media/maps/maplist.json", true);
    json j = *r -> getJSON();
    for (auto& element : j["list"]) {
        maps . push_back(element["name"].get<std::string>());
        mapPaths . push_back(element["map"].get<std::string>());
    }

    chooseRace(0);
    chooseMap(0);
    setContent();
}

StartMenu::~StartMenu() {
#ifdef USEVIDEO
    delete video;
#endif
}

void StartMenu::setContent() {
    //Main
    onClick("open-play", [this] { playClick(); showMenu("play"); });
    // Always with the same breeds. The menu is created again after it, so "Play" is not affected
    onClick("tutorial", [] {
        playClick();
        Map *map = Game::Instance() -> getGameState() -> getMap();
        map -> setMap("media/maps/tutorial/map.json");
        map -> setBreeds("Drorania", "Kaonov");
        Game::Instance() -> changeState(Enumeration::State::GameState);
    });
    onClick("open-options", [this] { playClick(); showMenu("options"); });
    onClick("quit", [] { playClick(); Window::Instance() -> close(); });

    //Options
    std::vector<std::string> resolutions;
    for (const Resolution &r : Window::Instance() -> getResolutions()) {
        resolutions . push_back(r.name + " (" + std::to_string(r.width) + "x" + std::to_string(r.height) + ")");
    }
    setOptions("language", getLanguages(), getLanguage());
    setOptions("resolution", resolutions, Window::Instance() -> getCurrentResolution());
    setOptions("screen-mode", {"Full screen", "Window"}, Window::Instance() -> isWindowed() ? 1 : 0);
    onClick("accept", [this] { playClick(); acceptOptions(); });

    //Play
    for (i32 i = 0; i < (i32)races.size(); i++) {
        onClick(races[i], [this, i] { playClick(); chooseRace(i); showRace(); });
    }
    showRace();
    setOptions("map", maps, map);
    onChange("map", [this] { playClick(); chooseMap(getSelected("map")); });
    onClick("start", [] { playClick(); Game::Instance() -> changeState(Enumeration::State::GameState); });
    onClick("back", [this] { playClick(); showMenu("main"); });
}

void StartMenu::showMenu(const std::string &menu) {
    for (const char *m : {"main", "options", "play"}) setVisible(m, menu == m);
}

void StartMenu::acceptOptions() {
    setLanguage(getSelected("language"));
    Window::Instance() -> setResolution(getSelected("resolution"), getSelected("screen-mode") == 1);

    // Again in the main menu, with the texts in the new language. The resolution can also be a
    // smaller one than the chosen one, if the window did not fit
    reload();
    setContent();
}

void StartMenu::chooseRace(i32 r) {
    if (r < 0 || r >= (i32)races.size()) return;
    race = r;
    Game::Instance() -> getGameState() -> getMap() -> setBreeds(races[r], races[r] == "Drorania" ? "Kaonov" : "Drorania");
}

void StartMenu::showRace() {
    for (i32 i = 0; i < (i32)races.size(); i++) setClass(races[i], "on", i == race);
}

void StartMenu::chooseMap(i32 m) {
    if (m < 0 || m >= (i32)maps.size()) return;
    map = m;
    Game::Instance() -> getGameState() -> getMap() -> setMap(mapPaths[m]);
}
