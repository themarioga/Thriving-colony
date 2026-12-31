#include "ARetreat.h"
#include "../IA.h"

ARetreat::ARetreat() : Action() {
    
}

ARetreat::~ARetreat() {

}

Enumeration::BehaviourState ARetreat::Update() {
    IA *ia = IA::Instance();
    const bool underAttack = ia -> getUnderAttack();
    bool anyone = false;
    std::map<i32, Unit*> *troops = ia -> getUnitManager() -> getInMapTroops();
    for (std::map<i32, Unit*>::iterator it = troops -> begin(); it != troops -> end(); ++it) {
        if (it -> second -> getState() != Enumeration::UnitState::Idle) continue;
        // In an attack, the far ones come back. After it, the ones that defended enter again
        if (isNearHall(it -> second) == underAttack) continue;
        it -> second -> retract(ia -> hallPosition.toVector2());
        anyone = true;
    }
    return anyone ? Enumeration::BehaviourState::Success : Enumeration::BehaviourState::Failure;
}

Enumeration::BehaviourState ARetreat::Update(std::string) {
    return Enumeration::BehaviourState::Failure;
}

bool ARetreat::isNearHall(Unit *unit) {
    return IA::Instance() -> getDistanceToHall(unit -> getPosition()) <= IA::DEFENSE_RANGE * 1.5f;
}
