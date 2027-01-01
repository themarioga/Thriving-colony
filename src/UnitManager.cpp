#include "UnitManager.h"
#include "Game.h"
#include <WorldEngine/WorldGeometry.h>
#include <WorldEngine/Cell.h>

#include "Human.h"
#include "IA.h"
#include "Map.h"
#include "Hud.h"
#include "IOEngine/IO.h"
#include <OBDEngine/ResourceManager/ResourceJSON.h>
#include "EntityData.h"

//ToDo: revisar esta clase

//Constructor
UnitManager::UnitManager(Enumeration::Team t, std::string b) {
    ResourceJSON *r = (ResourceJSON*)IO::Instance() -> getResourceManager() -> getResource("media/gameConfig/UnitData/"+b+"Units.json", true);
    json j = *r -> getJSON();

    baseUnits = new std::map<std::string, UnitData>();
    inQueueTroopsByBuilding = new std::map<std::string, i32>();

    const auto &flagColor = j["selectedFlagColor"];
    for (auto& element : j["Units"]) {
        UnitData tmp;
            tmp.type = element["unitName"].get<std::string>();
            tmp.buildingType = element["buildingType"].get<std::string>();
            tmp.troopModel = element["troopModelPath"].get<std::string>();
            tmp.flagModel = element["flagModelPath"].get<std::string>();
            tmp.selectedFlagColor = Color(flagColor[0].get<f32>(), flagColor[1].get<f32>(), flagColor[2].get<f32>(), 1);
            tmp.metalCost = element["metalCost"].get<i32>();
            tmp.crystalCost = element["crystalCost"].get<i32>();
            tmp.maxHP = element["maxHP"].get<i32>();
            tmp.viewRadius = element["viewRadius"].get<i32>();
            tmp.attackRange = element["attackRange"].get<i32>();
            tmp.attackDamage = element["attackDamage"].get<i32>();
            tmp.attackSpeed = element["attackSpeed"].get<i32>();
            tmp.happinessVariation = element["happiness"].get<i32>();
            tmp.citizensVariation = element["citizens"].get<i32>();
            tmp.recruitingTime = element["recruitingTime"].get<i32>();
            tmp.armyLevel = element["armyLevel"].get<i32>();
            tmp.moveSpeed = element["moveSpeed"].get<i32>();
            tmp.troops = element["troops"].get<i32>();
            tmp.cellsX = element["cellsX"].get<i32>();
            tmp.cellsY = element["cellsY"].get<i32>();
            tmp.bbOffset = element["bbOffset"].get<f32>();
            tmp.attackEvent = element["attackEvent"].get<std::string>();
            tmp.moveEvent = element["moveEvent"].get<std::string>();
            tmp.selectEvent = element["selectEvent"].get<std::string>();
			Window::Instance() -> getEngineResourceManager() -> loadResource(element["flagModelPath"].get<std::string>());
			Animation::preloadAnimation(element["troopModelPath"].get<std::string>());
        baseUnits->insert(std::pair<std::string, UnitData>(tmp.type, tmp));
		inQueueTroopsByBuilding->insert(std::pair<std::string, i32>(tmp.buildingType, 0));
    }
    
    selectedTroop = 0; 
    nextTroopId = 1;
    totalUnitFighters = 0;
    team = t;

    unitLayer = new SceneNode();

    inQueueTroops = new std::map<i32, Unit*>();
    inHallTroops = new std::map<i32, Unit*>();
    inMapTroops = new std::map<i32, Unit*>();

	currentCollisionID = -1;

    deployingTroop = false;
    currentDeployingTroop = -1;

    selectedTroop = nullptr;
}

//Destroyer
UnitManager::~UnitManager() {
    for (std::map<i32, Unit*>::iterator it = inQueueTroops -> begin(); it != inQueueTroops -> end(); ++it) {
        delete it -> second;
    }
    inQueueTroops -> clear();
    delete inQueueTroops;

    for (std::map<i32, Unit*>::iterator it = inHallTroops -> begin(); it != inHallTroops -> end(); ++it) {
        delete it -> second;
    }
    inHallTroops -> clear();
    delete inHallTroops;

    for (std::map<i32, Unit*>::iterator it = inMapTroops -> begin(); it != inMapTroops -> end(); ++it) {
		delete it -> second;
    }
    inMapTroops -> clear();
    delete inMapTroops;

    delete unitLayer;

	delete baseUnits;
	delete inQueueTroopsByBuilding;
}

Unit *UnitManager::newTroop(const UnitData &data) {
    Unit *newUnit = new Unit(unitLayer, nextTroopId, team, data, this);
    newUnit -> setVisible(false);
    adjustUnitFighter(data.troops);
    newUnit -> setRecruitedCallback([&] (Unit* u) {
        //Delete in Queue
        inQueueTroops->erase(inQueueTroops->find(u->getID()));

        //Remove from queue size
        inQueueTroopsByBuilding->at(u->getBuildingName())--;

        //Add in Hall
        inHallTroops->insert(std::pair<i32, Unit*>(u->getID(), u));

        //Añadir al HUD
        if (team == Enumeration::Team::Human) {
            Hud::Instance()->removeTroopFromQueue(u->getID());
            Hud::Instance()->addTroopToHall(u->getID(), u->getType());

            //Mostrar texto de reclutamiento
            IO::Instance() -> getEventManager() -> triggerEvent("showRecruitedText");  
        }
    });
    newUnit -> setRetractedCallback([&] (Unit *u) {
        //Add in Hall
        inHallTroops->insert(std::pair<i32, Unit*>(u->getID(), u));
        //Delete in Map
        inMapTroops->erase(u->getID());
        if (selectedTroop == u) unSelectTroop();

        //Añadir al HUD
        if (team == Enumeration::Team::Human) {
            Hud::Instance()->addTroopToHall(u->getID(), u->getType());
        }
    });

    nextTroopId++;
    return newUnit;
}

Unit *UnitManager::newFreeTroop(const std::string &type) {
    Unit *unit = newTroop(baseUnits -> at(type));
    unit -> skipRecruiting();

    Player *player = team == Enumeration::Team::Human ? (Player*)Human::Instance() : (Player*)IA::Instance();
    player -> modifyArmyLevel(unit -> getArmyLevel());
    return unit;
}

Unit *UnitManager::giveTroop(const std::string &type) {
    Unit *unit = newFreeTroop(type);
    unit -> switchState(Enumeration::UnitState::InHome);
    inHallTroops -> insert(std::pair<i32, Unit*>(unit -> getID(), unit));
    if (team == Enumeration::Team::Human) Hud::Instance() -> addTroopToHall(unit -> getID(), type);
    return unit;
}

Unit *UnitManager::placeTroop(const std::string &type, Vector2<f32> p) {
    Unit *unit = newFreeTroop(type);
    Cell *cell = WorldGeometry::Instance() -> getValidCell(p, p, unit -> getHitbox());
    if (cell != nullptr) p = cell -> getPosition();
    inMapTroops -> insert(std::pair<i32, Unit*>(unit -> getID(), unit));
    unit -> setUnitPosition(p);
    unit -> setUnitCell(p);
    unit -> setVisible(true);
    unit -> switchState(Enumeration::UnitState::AttackMove);
    unit -> setPathToTarget(p);
    return unit;
}

//Create a new troops
//In order to add a new unit, you must specify which one
bool UnitManager::createTroop(std::string type) {
	//ToDo: This method is just so fucking weird, I just can't get it
    std::map<std::string, UnitData>::iterator it = baseUnits->find(type);
    if (it != baseUnits->end()) {
		//Check if there are space in the queue
		if (isQueueFull(type)) return false;
		//Check if can pay it
        if (checkCanPay(type)) {
            Unit *newUnit = newTroop(it->second);

			//Tax player
			newUnit->preTaxPlayer();

			//Add to queues
            inQueueTroops -> insert(std::pair<i32, Unit*>(newUnit->getID(), newUnit));
			inQueueTroopsByBuilding->at(it->second.buildingType)++;
            if (team == Enumeration::Team::Human) {
                Hud::Instance()->addTroopToQueue(newUnit->getID(), newUnit->getType());
            }

            return true;
        }
    } else {
        //std::cout << "No existe ese tipo de tropa" << std::endl;
        exit(0);
    }
    return false;
}

//Update all troops
void UnitManager::updateUnitManager() {
    // Retractear una sola unidad. While a building is being placed, the same key turns it
    Player *player = team == Enumeration::Team::Human ? (Player*)Human::Instance() : (Player*)IA::Instance();
    if (selectedTroop != nullptr && !player -> getBuildingManager() -> isBuilding() && IO::Instance() -> getKeyboard() -> keyPressed(GLFW_KEY_R)) { //ToDo: fachada
        retractSelectedTroop();
    }

    updateTroops(inQueueTroops);
    updateTroops(inHallTroops);
    updateTroops(inMapTroops);
}

void UnitManager::updateTroops(std::map<i32, Unit*> *troops) {
    std::map<i32,Unit*>::iterator it = troops -> begin();
    while (it != troops -> end()) {
        // Before the update, because the unit leaves the map when it enters in the hall
        Unit *unit = it -> second;
        ++it;
        if (unit != nullptr) unit -> update();
    }
}

void UnitManager::testRaycastCollisions() {
	if (!deployingTroop) {
		currentCollisionID = unitLayer -> getNodeCollision(IO::Instance() -> getMouse()->getPosition());
	} else {
		// Or the troop that was under the cursor when the deployment started would get all the clicks
		currentCollisionID = -1;
	}
}

void UnitManager::startDeployingTroop(i32 troopID) {
    if (!deployingTroop) {
        deployingTroop = true;
        currentDeployingTroop = troopID;
        // Or the click on the ground would move it, and the other one would never come out
        unSelectTroop();
    }
}

void UnitManager::startDeployingAllTroops() {
    if (!deployingTroop) {
        deployingTroop = true;
        currentDeployingTroop = 0;
        unSelectTroop();
    }
} 

Vector2<f32> UnitManager::getHallPosition() {
    if (team == Enumeration::Team::IA) return IA::Instance() -> hallPosition.toVector2();
    return Human::Instance() -> hallPosition.toVector2();
}

//Take a troop out of the hall. It does not change inHallTroops
bool UnitManager::deployTroop(Unit *unit, Vector2<f32> p, Enumeration::UnitState state) {
    Cell* cell = WorldGeometry::Instance() -> getValidCell(getHallPosition(), p, unit -> getHitbox());
    // There is not any free place
    if (cell == nullptr) return false;

    //Insert in map
    inMapTroops -> insert(std::pair<i32, Unit*>(unit -> getID(), unit));

    unit -> setUnitPosition(cell -> getPosition());
    unit -> setUnitCell(cell -> getPosition());
    unit -> setVisible(true);
    unit -> switchState(state);
    unit -> setPathToTarget(p);

    if (team == Enumeration::Team::Human) {
        Hud::Instance() -> removeTroopFromHall(unit -> getID());
    }
    return true;
}

void UnitManager::deploySelectedTroop(Vector2<f32> p) {
    if (!deployingTroop) return;

    std::map<i32,Unit*>::iterator it = inHallTroops -> find(currentDeployingTroop);
    if (it != inHallTroops -> end() && deployTroop(it -> second, p)) {
        inHallTroops -> erase(it);
    }

    currentDeployingTroop = -1;
    deployingTroop = false;
}

i32 UnitManager::deployAllTroops(Vector2<f32> p, Enumeration::UnitState state) {
    i32 deployed = 0;
    std::map<i32,Unit*>::iterator it = inHallTroops -> begin();
    while (it != inHallTroops -> end()) {
        if (deployTroop(it -> second, p, state)) {
            it = inHallTroops -> erase(it);
            deployed++;
        }
        else ++it;
    }

    currentDeployingTroop = -1;
    deployingTroop = false;
    return deployed;
}

void UnitManager::retractAllTroops() {
    for (std::map<i32,Unit*>::iterator it = inMapTroops -> begin(); it != inMapTroops -> end(); ++it) {
        it -> second -> retract(getHallPosition());
    }
}

void UnitManager::retractSelectedTroop() {
    if (selectedTroop != nullptr) selectedTroop -> retract(getHallPosition());
}

//Select a troop
void UnitManager::selectTroop(i32 troopID) {
    std::map<i32,Unit*>::iterator it = inMapTroops -> find(troopID);
    if (it != inMapTroops -> end()) {
        selectedTroop = it -> second;
        //SELECT VOICE
        //SoundSystem::Instance() -> playVoiceEvent(selectedTroop -> getSelectEvent());
    }
}

//Select a troop
void UnitManager::unSelectTroop() {
    if (selectedTroop != nullptr) {
        selectedTroop = nullptr;
        IO::Instance() -> getMouse() -> changeIcon(CURSOR_NORMAL);
    }
}

//Pass the order to the selected unit
bool UnitManager::moveOrder() {
    Vector3<f32> point;
    if (selectedTroop != nullptr && Map::Instance() -> getTerrain() -> getPointCollision(IO::Instance() -> getMouse()->getPosition(), point)) {
        if (IO::Instance() -> getKeyboard() -> keyPressed(GLFW_KEY_A)) { //ToDo: fachada
            selectedTroop->switchState(Enumeration::UnitState::AttackMove);

            selectedTroop->setPathToTarget(point.toVector2());
        } else {
            selectedTroop->switchState(Enumeration::UnitState::Move);

            selectedTroop->setPathToTarget(point.toVector2());
        }
        //MOVEMENT VOICE
        //SoundSystem::Instance() -> playVoiceEvent(selectedTroop -> getMoveEvent());
        return true;
    }
    return false;
}

/**
 * This method is responsible for managing calls to isSolvent() for the human, registering the type
 * of the desired building and sending the aforementhioned method the prices. It has its own method
 * to avoid cluttering the setBuildingMode() method, as it used to be there in the first place.
 */
bool UnitManager::checkCanPay(std::string type) {
	std::map<std::string,UnitData>::iterator it = baseUnits->find(type);
	if (it != baseUnits->end()) {
		if (team == Enumeration::Team::Human)
			return Human::Instance() -> isSolvent(it->second.metalCost, it->second.crystalCost, it->second.citizensVariation);
		else
			return IA::Instance() -> isSolvent(it->second.metalCost, it->second.crystalCost, it->second.citizensVariation);
	}
	return false;
}

bool UnitManager::isQueueFull(std::string type) {
	const std::string building = baseUnits->at(type).buildingType;
	Player *player = team == Enumeration::Team::Human ? (Player*)Human::Instance() : (Player*)IA::Instance();
	return inQueueTroopsByBuilding->at(building) >= player->getBuildingManager()->getAmount(building);
}

bool UnitManager::isTroopSelected() {
    if (selectedTroop != nullptr) return true;
    else return false;
}

bool UnitManager::isDeployingTroop() {
    return deployingTroop;
}

void UnitManager::deleteUnit(i32 id) {
    std::map<i32, Unit*>::iterator it = inMapTroops->find(id);
    if (it != inMapTroops->end()) {
        if (team == Enumeration::Team::Human) {
            Human::Instance() -> modifyArmyLevel(-it -> second -> getArmyLevel());
        } else {
            IA::Instance() -> modifyArmyLevel(-it -> second -> getArmyLevel());
        }
        if (selectedTroop == it->second) {
            selectedTroop = nullptr;
        }
        delete it -> second;
        inMapTroops -> erase(id);
    }
}

i32 UnitManager::getCollisionID() {
	return currentCollisionID;
}

i32 UnitManager::getDeployingTroopID() {
    if (deployingTroop) {
        return currentDeployingTroop;
    } else {
        return -1;
    }
}

std::map<i32, Unit*> *UnitManager::getInQueueTroops() {
    return inQueueTroops;
}

std::map<i32, Unit*> *UnitManager::getInHallTroops() {
    return inHallTroops;
}

std::map<i32, Unit*> *UnitManager::getInMapTroops() {
    return inMapTroops;
}

Unit* UnitManager::getSelectedTroop() {
    return selectedTroop;
}

i32 UnitManager::getTroopAmount(std::string t) {
    i32 amount = 0;
    for (std::map<i32, Unit*> *troops : {inQueueTroops, inHallTroops, inMapTroops}) {
        for (std::map<i32, Unit*>::iterator it = troops -> begin(); it != troops -> end(); ++it) {
            if (it -> second -> getType() == t) amount++;
        }
    }
    return amount;
}

bool UnitManager::isHallEmpty() {
    return (inHallTroops -> empty());
}

bool UnitManager::areTroopsInMap() {
    return (inMapTroops -> size() != 0);
}

//Returns the amount of troops
i32 UnitManager::getTotalTroopAmount() {
    return inQueueTroops -> size() + inHallTroops -> size() + inMapTroops -> size();
} 

const UnitData& UnitManager::getUnitData(std::string type) const{
	std::map<std::string, UnitData>::const_iterator it = baseUnits->find(type);
	/*if (it != baseUnits->end()) {
		//return &it->second;
	}*/ if (it == baseUnits->end()) {
		//std::cout << "El tipo de unidad " << type << " no es valido." << std::endl;
		exit(0);
		//return &it->second;
	}
    return it->second;
}

Unit* UnitManager::getUnit(i32 _id) {
    std::map<i32, Unit*>::iterator it = inMapTroops->find(_id);
    if (it != inMapTroops->end()) {
        return it->second;
    }
    else {
        return nullptr;
    }
}

void UnitManager::adjustUnitFighter(i32 qnty) {
    totalUnitFighters += qnty;
}

i32 UnitManager::getUnitFighters() {
	return totalUnitFighters;
}