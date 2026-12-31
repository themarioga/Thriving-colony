#include "CDeployTroops.h"
#include "../IOEngine/IO.h"
#include "../IA.h"

CDeployTroops::CDeployTroops(Action* relatedAction) : Condition(relatedAction) {

}

CDeployTroops::~CDeployTroops() {

}

Enumeration::BehaviourState CDeployTroops::Update() {
    if (!IA::Instance() -> getUnderAttack()) return Enumeration::BehaviourState::Failure;
    if (action -> Update() != Enumeration::BehaviourState::Success) return Enumeration::BehaviourState::Failure;
    IA::Instance() -> setChoiceIndex(Enumeration::IAChoices::DeployingTroops);
    return Enumeration::BehaviourState::Success;
}
