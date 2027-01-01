#include "BehaviourTree.h"
#include <IA.h>
#include <Map.h>
#include <algorithm>

BehaviourTree::BehaviourTree() {
    requireCitizens = false;

    requireCrystal = false;
}



BehaviourTree::~BehaviourTree() {

}

/**
 * Decision making methods
 */

 /**
  * Dictates wether or not one must invest in resource production
  */
bool BehaviourTree::needResourcesInvestment() {
    shortOnMetal = calculateMetalProductionRate() < metalThreshold;
    shortOnCrystal = requireCrystal || ((IA::Instance() -> getCityLevel() >= quarryMilestone) && (calculateCrystalProductionRate() < crystalThreshold));
    return (shortOnMetal || shortOnCrystal);
}

/**
* Calculates the ratio between metal production and city level
*/
f32 BehaviourTree::calculateMetalProductionRate() {
    f32 cityLvl = IA::Instance() -> getCityLevel();
    // With the ones that are being built, not to order the same twice
    f32 metalPr = countBuildings("Siderurgy") * Map::Instance() -> getMetalProductivity();
    return (metalPr / cityLvl);
}

/**
* Calculates the ratio between crystal production and city level
*/
f32 BehaviourTree::calculateCrystalProductionRate() {
    f32 cityLvl = IA::Instance() -> getCityLevel();
    f32 crystalPr = countBuildings("Quarry") * Map::Instance() -> getCrystalProductivity();
    return (crystalPr / cityLvl);
}

/**
* Calculates the ratio between citizens and city level
*/
f32 BehaviourTree::calculateCitizensRate() {
    f32 cityLvl = IA::Instance() -> getCityLevel();
    f32 citizens = IA::Instance() -> getMaxPeople();
    return (citizens / cityLvl);
}

/**
* Calculates the ratio between citizens and army
*/
f32 BehaviourTree::calculateArmyCitizensRate() {
    f32 armySize = IA::Instance() -> getUnitManager() -> getTotalTroopAmount();
    // Numbers of soldiers / Number of total cicitzens (citizens + soldiers)
    f32 totalCitizens = IA::Instance() -> getCitizens() + armySize;
    return (armySize / totalCitizens);
}

/**
 * Recruiting. The goal of each group is its threshold
 */
BehaviourTree::UnitGroup BehaviourTree::getGroup(const std::string &type) {
    if (type == "StandardM" || type == "AdvancedM" || type == "Idol") return Melee;
    if (type == "StandardR" || type == "AdvancedR") return Ranged;
    if (type == "Desintegrator" || type == "Launcher") return Siege;
    return NoGroup;
}

bool BehaviourTree::canTrain(const std::string &type) {
    IA *ia = IA::Instance();
    if (ia -> getBuildingManager() -> getAmount(ia -> getUnitManager() -> getUnitData(type).buildingType) == 0) return false;
    if (type == "AdvancedM" || type == "AdvancedR") return ia -> getCityLevel() >= mountedCreatureMilestone;
    if (type == "Idol") return ia -> getCityLevel() >= creatureMilestone;
    return true;
}

BehaviourTree::UnitGroup BehaviourTree::getWantedGroup() {
    static const char *UNITS[] = {"StandardM", "AdvancedM", "Idol", "StandardR", "AdvancedR", "Desintegrator", "Launcher"};
    const f32 goals[] = {meleeThreshold, rangeThreshold, siegeThreshold};
    UnitManager *units = IA::Instance() -> getUnitManager();

    i32 amounts[] = {0, 0, 0};
    bool trainable[] = {false, false, false};
    for (const char *type : UNITS) {
        const UnitGroup group = getGroup(type);
        amounts[group] += units -> getTroopAmount(type);
        if (canTrain(type)) trainable[group] = true;
    }

    const f32 army = std::max(units -> getTotalTroopAmount(), 1);
    UnitGroup wanted = NoGroup;
    f32 farthest = 0;
    for (i32 i = 0; i < NoGroup; i++) {
        const f32 missing = goals[i] - amounts[i] / army;
        if (trainable[i] && (wanted == NoGroup || missing > farthest)) {
            wanted = (UnitGroup)i;
            farthest = missing;
        }
    }
    return wanted;
}

i32 BehaviourTree::countBuildings(const std::string &type) {
    BuildingManager *buildings = IA::Instance() -> getBuildingManager();
    return buildings -> getAmount(type) + buildings -> getUnfinishedAmount(type);
}

bool BehaviourTree::isMissing(const std::string &building) {
    return countBuildings(building) == 0;
}

bool BehaviourTree::needsTower() {
    static const i32 PEACE_TOWERS = 2, WAR_TOWERS = 4;
    // City level between the first tower and the second one
    static const i32 TOWER_STEP = 40;

    IA *ia = IA::Instance();
    const i32 towers = countBuildings("Tower");
    if (ia -> getEverAttacked()) return towers < WAR_TOWERS;
    return towers < PEACE_TOWERS && ia -> getCityLevel() >= towerMilestone + towers * TOWER_STEP;
}

bool BehaviourTree::readyToAttack() {
    // Only the ones that would go together
    i32 strength = 0;
    std::map<i32, Unit*> *troops = IA::Instance() -> getUnitManager() -> getInHallTroops();
    for (std::map<i32, Unit*>::iterator it = troops -> begin(); it != troops -> end(); ++it) {
        strength += it -> second -> getArmyLevel();
    }
    return strength >= attackThreshold;
}

/**
 * GETTERS
 */
i32 BehaviourTree::getHospitalMilestone() {
    return hospitalMilestone;
}

i32 BehaviourTree::getMarketMilestone() {
    return marketMilestone;
}

i32 BehaviourTree::getQuarryMilestone() {
    return quarryMilestone;
}

i32 BehaviourTree::getMountedCreatureMilestone() {
    return mountedCreatureMilestone;
}

i32 BehaviourTree::getCreatureMilestone() {
    return creatureMilestone;
}

i32 BehaviourTree::getHappinessThreshold() {
    return happinessThreshold;
}

i32 BehaviourTree::getAttackThreshold() {
    return attackThreshold;
}

f32 BehaviourTree::getCitizensThreshold() {
    return citizensThreshold;
}


bool BehaviourTree::getNeedSoldiers() {
    needSoldiers = calculateArmyCitizensRate() < armyThreshold;
    return needSoldiers;
}

bool BehaviourTree::getShortOnCrystal() {
    shortOnCrystal = requireCrystal || ((IA::Instance() -> getCityLevel() >= quarryMilestone) && (calculateCrystalProductionRate() < crystalThreshold));
    return shortOnCrystal;
}

bool BehaviourTree::getShortOnMetal() {
    shortOnMetal = calculateMetalProductionRate() < metalThreshold;
    return shortOnMetal;
}

//Goal oriented
void BehaviourTree::setRequireCrystal(bool requirementStatus) {
    requireCrystal = requirementStatus;
}

bool BehaviourTree::getRequireCrystal() {
    return requireCrystal;
}

void BehaviourTree::setRequireCitizens(bool requirementStatus) {
    requireCitizens = requirementStatus;
}

bool BehaviourTree::getRequireCitizens() {
    return requireCitizens;
}

// Down here so it doesnt clutter the top
void BehaviourTree::init(i32 behaviour) {
    // Set the variables' values according to the behaviour choosen by the AI
    switch (behaviour) {
        case Enumeration::IABehaviour::VeryHappy:
            // Happiness thresholds
            happinessThreshold = 50;
            attackThreshold = 100;
            // Service milestones
            marketMilestone = 150;
            hospitalMilestone = 450;
            // Resource milestones
            quarryMilestone = 120;
            // Unit milestones
            mountedCreatureMilestone = 80;
            creatureMilestone = 100;
            // Military buildings milestones
            wallMilestone = 150;
            towerMilestone = 200;
            barnMilestone = 150;
            workshopMilestone = 150;
            // Resource generation thresholds
            metalThreshold = 0.2;
            crystalThreshold = 0.2;
            citizensThreshold = 0.3;
            // Army thresholds
            armyThreshold = 0.3;
            meleeThreshold = 0.5;
            rangeThreshold = 0.45;
            siegeThreshold = 0.05;
        break;
        case Enumeration::IABehaviour::Happy: 
            // Happiness thresholds
            happinessThreshold = 25;
            attackThreshold = 100;
            // Service milestones
            marketMilestone = 150;
            hospitalMilestone = 450;
            // Resource milestones
            quarryMilestone = 300;
            // Unit milestones
            mountedCreatureMilestone = 80;
            creatureMilestone = 100;
            // Military buildings milestones
            wallMilestone = 70;
            towerMilestone = 90;
            barnMilestone = 60;
            workshopMilestone = 65;
            // Resource generation thresholds
            metalThreshold = 0.2;
            crystalThreshold = 0.2;
            citizensThreshold = 0.3;
            // Army thresholds
            armyThreshold = 0.2;
            meleeThreshold = 0.5;
            rangeThreshold = 0.45;
            siegeThreshold = 0.05;
        break;
        case Enumeration::IABehaviour::Neutral:
            // Happiness thresholds
            happinessThreshold = 0;
            attackThreshold = 100;
            // Service milestones
            marketMilestone = 150;
            hospitalMilestone = 450;
            // Resource milestones
            quarryMilestone = 300;
            // Unit milestones
            mountedCreatureMilestone = 80;
            creatureMilestone = 100;
            // Military buildings milestones
            wallMilestone = 70;
            towerMilestone = 90;
            barnMilestone = 60;
            workshopMilestone = 65;
            // Resource generation thresholds
            metalThreshold = 0.25;
            crystalThreshold = 0.2;
            citizensThreshold = 0.3;
            // Army thresholds
            armyThreshold = 0.25;
            meleeThreshold = 0.5;
            rangeThreshold = 0.45;
            siegeThreshold = 0.05;
        break;
        case Enumeration::IABehaviour::Unhappy: 
            // Happiness thresholds
            happinessThreshold = -25;
            attackThreshold = 100;
            // Service milestones
            marketMilestone = 150;
            hospitalMilestone = 450;
            // Resource milestones
            quarryMilestone = 300;
            // Unit milestones
            mountedCreatureMilestone = 90;
            creatureMilestone = 130;
            // Military buildings milestones
            wallMilestone = 70;
            towerMilestone = 90;
            barnMilestone = 60;
            workshopMilestone = 65;
            // Resource generation thresholds
            metalThreshold = 0.2;
            crystalThreshold = 0.2;
            citizensThreshold = 0.3;
            // Army thresholds
            armyThreshold = 0.3;
            meleeThreshold = 0.5;
            rangeThreshold = 0.45;
            siegeThreshold = 0.05;
        break;
        case Enumeration::IABehaviour::VeryUnhappy: 
            // Happiness thresholds
            happinessThreshold = -50;
            attackThreshold = 100;
            // Service milestones
            marketMilestone = 150;
            hospitalMilestone = 450;
            // Resource milestones
            quarryMilestone = 350;
            // Unit milestones
            mountedCreatureMilestone = 100;
            creatureMilestone = 150;
            // Military buildings milestones
            wallMilestone = 70;
            towerMilestone = 90;
            barnMilestone = 80;
            workshopMilestone = 110;
            // Resource generation thresholds
            metalThreshold = 0.2;
            crystalThreshold = 0.2;
            citizensThreshold = 0.3;
            // Army thresholds
            armyThreshold = 0.4;
            meleeThreshold = 0.6;
            rangeThreshold = 0.4;
            siegeThreshold = 0.05;
        break;
    }
}
