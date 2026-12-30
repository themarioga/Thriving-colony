#include "IO.h"
#include <algorithm>
#include <OBDEngine/ResourceManager/ResourceIMG.h>
IO* IO::pinstance = 0;

IO* IO::Instance() {
    if (pinstance == 0) {
        pinstance = new IO();
    }
    return pinstance;
}

IO::IO() {
    timersPaused = false;
}

IO::~IO() {
    delete cursor;
    delete keyboard;
    delete events;
    delete resourceManager;
}

void IO::Init() {
    cursor = new Mouse();
    keyboard = new Keyboard();

    events = new EventSystem();

    resourceManager = new ResourceManager();
}

void IO::Update() {
    cursor -> refreshStates();
    if (timersPaused) return;
	for (int i = 0; i < timers.size(); i++) {
		timers[i]->tick();
	}
}

void IO::setTimersPaused(bool paused) {
    timersPaused = paused;
}

void IO::registerTimer(Timer* t) {
	timers.push_back(t);
}

void IO::unregisterTimer(Timer* t) {
	std::vector<Timer*>::iterator it = std::find(timers.begin(), timers.end(), t);
	if (it != timers.end()) {
		timers.erase(it);
	}
}

Keyboard *IO::getKeyboard() {
    return keyboard;
}

Mouse *IO::getMouse() {
    return cursor;
}

EventSystem *IO::getEventManager() {
    return events;
}

ResourceManager *IO::getResourceManager() {
    return resourceManager;
}

void IO::loadImageIcon(std::string _path) {
    ResourceIMG *tmp = (ResourceIMG*)resourceManager->getResource(_path, true);
    cursor->loadCursorIcon(tmp->getResource(), tmp->getWidth(), tmp->getHeight(), tmp->getChannels());
}
