#include "ARecruit.h"
#include "../IA.h"

ARecruit::ARecruit() : Action() {

}

ARecruit::~ARecruit() {

}

Enumeration::BehaviourState ARecruit::Update(std::string type) {
    // It is not trained if the queue is full
    if (!IA::Instance() -> getUnitManager() -> createTroop(type)) return Enumeration::BehaviourState::Failure;
    return Enumeration::BehaviourState::Success;
}

Enumeration::BehaviourState ARecruit::Update() {
    return Enumeration::BehaviourState::Failure;
}