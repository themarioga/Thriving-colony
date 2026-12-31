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
    if (!tree -> getNeedSoldiers()) return false;

    if (name == "DefenseStandardM") return ia -> getUnderAttack() && !tree -> getRequireBarrack();

    const bool melee = tree -> calculateMeleeRate() < tree -> getMeleeThreshold();
    if (name == "StandardM") return melee && !tree -> getRequireBarrack();
    if (name == "AdvancedM") return melee && !tree -> getRequireBarn() && ia -> getCityLevel() >= tree -> getMountedCreatureMilestone();
    if (name == "Idol") return melee && !tree -> getRequireBarn() && ia -> getCityLevel() >= tree -> getCreatureMilestone();

    const bool range = tree -> calculateRangeRate() < tree -> getRangeThreshold();
    if (name == "StandardR") return range && !tree -> getRequireBarrack();
    if (name == "AdvancedR") return range && !tree -> getRequireBarn() && ia -> getCityLevel() >= tree -> getMountedCreatureMilestone();

    UnitManager *units = ia -> getUnitManager();
    if (name == "Desintegrator") return !tree -> getRequireWorkshop() && units -> getTroopAmount("Desintegrator") <= units -> getTroopAmount("Launcher");
    if (name == "Launcher") return !tree -> getRequireWorkshop();
    return false;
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
