#include "ADeployTroops.h"
#include "ARetreat.h"
#include "../IA.h"

ADeployTroops::ADeployTroops() : Action() {

}

ADeployTroops::~ADeployTroops() {

}

Enumeration::BehaviourState ADeployTroops::Update() {
    IA *ia = IA::Instance();
    Unit *attacker = ia -> getAttacker();
    if (attacker == nullptr) return Enumeration::BehaviourState::Failure;

    // The ones that are already out can be too far to see it
    std::map<i32, Unit*> *troops = ia -> getUnitManager() -> getInMapTroops();
    for (std::map<i32, Unit*>::iterator it = troops -> begin(); it != troops -> end(); ++it) {
        if (it -> second -> getState() != Enumeration::UnitState::Idle || !ARetreat::isNearHall(it -> second)) continue;
        it -> second -> switchState(Enumeration::UnitState::AttackMove);
        it -> second -> setPathToTarget(attacker -> getPosition());
    }

    // To order them is free. It only counts as a decision if somebody comes out
    const i32 deployed = ia -> getUnitManager() -> deployAllTroops(attacker -> getPosition(), Enumeration::UnitState::AttackMove);
    return deployed > 0 ? Enumeration::BehaviourState::Success : Enumeration::BehaviourState::Failure;
}

Enumeration::BehaviourState ADeployTroops::Update(std::string) {
    return Enumeration::BehaviourState::Failure;
}
