#include "Hud.h"

Hud* Hud::pinstance = 0;

Hud* Hud::Instance() {
    if (pinstance == 0) {
        pinstance = new Hud();
    }
    return pinstance;
}

Hud::Hud() {
    screen = nullptr;
    loadingScreen = nullptr;
    playerTimer = nullptr;
    toastTimer = nullptr;
}

Hud::~Hud() {
    //Al cleanUp
}

void Hud::Init() {
    screen = new HudScreen();

    playerTimer = new Timer(0.5, true);
    playerTimer -> setCallback([&]() {
        screen -> updateResources();
    });

    toastTimer = new Timer(2, true);
    toastTimer -> setCallback([&]() {
        if (notificationQueue.size()) {
            screen -> setToast(notificationQueue.front());
            notificationQueue.pop();
        } else screen -> setToast("");
    });
}

void Hud::Update() { 
	
}

void Hud::CleanUp() {
    delete toastTimer;
    toastTimer = nullptr;
    delete playerTimer;
    playerTimer = nullptr;
    delete screen;
    screen = nullptr;

    // The next match starts without anything of this one
    notificationQueue = std::queue<std::string>();
}

void Hud::enableTab(std::string t) {
    screen -> setBuildingActive(t, true);
}

void Hud::disableTab(std::string t) {
    screen -> setBuildingActive(t, false);
}

void Hud::showPopup() {
    screen -> setCityOpen(true);
}

void Hud::showPopup(std::string t) {
    screen -> openCity(t);
}

void Hud::hidePopup() {
    screen -> setCityOpen(false);
}

void Hud::addTroopToHall(i32 idTroop, std::string t) {
    screen -> addTroopToHall(idTroop, t);
}

void Hud::removeTroopFromHall(i32 idTroop) {
    screen -> removeTroopFromHall(idTroop);
}

void Hud::addTroopToQueue(i32 idTroop, std::string t) {
    screen -> addTroopToQueue(idTroop, t);
}

void Hud::modifyTroopFromQueue(i32 idTroop, f32 newValue) {
    screen -> setTroopProgress(idTroop, newValue);
}

void Hud::removeTroopFromQueue(i32 idTroop) {
    screen -> removeTroopFromQueue(idTroop);
}

void Hud::addToastToQueue(std::string s) {
	// A row of walls is finished at the same time: once is enough
	if (!notificationQueue.empty() && notificationQueue.back() == s) return;
	notificationQueue.push(s);
}

void Hud::setHighlight(const std::string &type) {
    screen -> setHighlight(type);
}

void Hud::setBuildingHint(const std::string &s) {
	screen -> setHint(s);
}

void Hud::setProgressBar(f32 a){
	if (loadingScreen != nullptr) loadingScreen -> setProgress(a);
}

void Hud::showProgressBar(bool a){
	delete loadingScreen;
	loadingScreen = a ? new LoadingScreen() : nullptr;
}

void Hud::setButtonStatus(std::string t, bool status) {
    screen -> setButtonVisible(t, status);
}

bool Hud::getPopUpOpen() {
    return screen != nullptr && screen -> isCityOpen();
}
