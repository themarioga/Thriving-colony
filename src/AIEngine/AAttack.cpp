#include "AAttack.h"
#include "ARetreat.h"
#include "../IA.h"
#include "../Human.h"
#include "../Map.h"

AAttack::AAttack() : Action() {

}

AAttack::~AAttack() {

}

Enumeration::BehaviourState AAttack::Update() {
    UnitManager *units = IA::Instance() -> getUnitManager();
    const Vector2<f32> hall = Human::Instance() -> hallPosition.toVector2();

    // The ones of the previous attacks that have nothing to do, like after making a way through a wall
    for (const auto &troop : *units -> getInMapTroops()) {
        if (troop.second -> getState() != Enumeration::UnitState::Idle || ARetreat::isNearHall(troop.second)) continue;
        troop.second -> switchState(Enumeration::UnitState::Move);
        troop.second -> setPathToTarget(hall);
    }
    units -> deployAllTroops(hall);
    return Enumeration::BehaviourState::Success;
}

Enumeration::BehaviourState AAttack::Update(std::string) {
    return Enumeration::BehaviourState::Failure;
}