#include "CRecruit.h"
#include "../IA.h"

CRecruit::CRecruit(Action* relatedAction, std::string typeUnit, i32 metalCost, i32 crystalCost, std::string name)
    : CSpend(relatedAction, typeUnit, metalCost, crystalCost, name) {

}

CRecruit::~CRecruit() {

}

bool CRecruit::isNeeded() {
    IA *ia = IA::Instance();
    BehaviourTree *tree = ia -> getTree();
    if (!tree -> getNeedSoldiers() || !tree -> canTrain(type)) return false;

    if (name == "DefenseStandardM") return ia -> getUnderAttack();
    if (BehaviourTree::getGroup(type) != tree -> getWantedGroup()) return false;

    // The two of siege in turns. In the other groups, the first one of the tree that can be trained
    UnitManager *units = ia -> getUnitManager();
    return type != "Desintegrator" || units -> getTroopAmount("Desintegrator") <= units -> getTroopAmount("Launcher");
}

i32 CRecruit::getCitizensCost() {
    return IA::Instance() -> getUnitManager() -> getUnitData(type).citizensVariation;
}

Enumeration::IAChoices CRecruit::getChoice() {
    if (type == "AdvancedM") return Enumeration::IAChoices::TrainMountedMelee;
    if (type == "AdvancedR") return Enumeration::IAChoices::TrainMountedRanged;
    if (type == "Desintegrator") return Enumeration::IAChoices::TrainRam;
    if (type == "Idol") return Enumeration::IAChoices::TrainCreature;
    if (type == "Launcher") return Enumeration::IAChoices::TrainCatapult;
    if (type == "StandardR") return Enumeration::IAChoices::TrainRangedFootman;
    return Enumeration::IAChoices::TrainMeleeFootman;
}
