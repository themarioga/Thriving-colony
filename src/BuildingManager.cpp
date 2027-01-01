#include "BuildingManager.h"
#include <algorithm>
#include <cmath>
#include "Game.h"
#include "Language.h"
#include <WorldEngine/WorldGeometry.h>
#include <GraphicEngine/Window.h>
#include <OBDEngine/ResourceManager/ResourceJSON.h>
#include <SoundEngine/SoundSystem.h>

BuildingManager::BuildingManager(Enumeration::Team t, std::string b) {
	team = t;

	nextBuildingId = 1;
    buildingMode = false;
    rotateKeyHeld = false;
	dragging = false;
	wallTurned = false;

	buildingLayer = new SceneNode();
	currentCollisionID = -1;
	inMapBuildings = new std::map<i32, Building*>();
	tempBuilding = nullptr;

    ResourceJSON *r = (ResourceJSON*)IO::Instance() -> getResourceManager() -> getResource("media/gameConfig/BuildingData/"+b+"Buildings.json", true);
    json j = *r -> getJSON();

    for (auto& element : j["Buildings"]) {
		BuildingData tmp;
			tmp.type = element["buildingName"].get<std::string>();
			tmp.modelPath = element["modelPath"].get<std::string>();
			tmp.metalCost = element["metalCost"].get<i32>();
			tmp.crystalCost = element["crystalCost"].get<i32>();
			tmp.maxHP = element["maxHP"].get<i32>();
			tmp.viewRadius = element["viewRadius"].get<i32>();
			tmp.attackRange = element["attackRange"].get<i32>();
			tmp.attackDamage = element["attackDamage"].get<i32>();
			tmp.attackSpeed = element["attackSpeed"].get<i32>();
			tmp.happinessVariation = element["happinessVariation"].get<i32>();
			tmp.citizensVariation = element["citizensVariation"].get<i32>();
			tmp.bbOffset = element["bbOffset"].get<f32>();
			tmp.buildingTime = element["buildingTime"].get<f32>();
			tmp.cityLevel = element["cityLevel"].get<i32>();
			tmp.cellsX = element["cellsX"].get<i32>();
			tmp.cellsY = element["cellsY"].get<i32>();
			Window::Instance() -> getEngineResourceManager() -> loadResource(element["modelPath"].get<std::string>());
		baseBuildings.insert(std::pair<std::string, BuildingData>(tmp.type, tmp));
	}
}

BuildingManager::~BuildingManager() {
	delete tempBuilding;
	for (Building *wall : row) delete wall;
	for (std::map<i32,Building*>::iterator it = inMapBuildings -> begin(); it != inMapBuildings -> end(); ++it) {
		delete it -> second;
    }
	delete buildingLayer;
	inMapBuildings -> clear();
	delete inMapBuildings;
}

void BuildingManager::testRaycastCollisions() {
	if (!buildingMode) {
		currentCollisionID = buildingLayer -> getNodeCollision(IO::Instance() -> getMouse() -> getPosition());
	}
}

void BuildingManager::updateBuildings() {
	for (std::map<i32, Building*>::iterator it = inMapBuildings -> begin(); it != inMapBuildings -> end(); ++it) {
		it -> second -> update();
	}
}

bool BuildingManager::setBuildingMode(std::string type) {
	std::map<std::string, BuildingData>::iterator it = baseBuildings.find(type);
	if (it != baseBuildings.end() && checkCanPay(type)) {
		if (!buildingMode) {
			buildingMode = true;
			dragging = false;
			wallTurned = false;
			tempBuilding = new Building(buildingLayer, nextBuildingId++, team, it -> second, this);
			return true;
		}
	}
	return false;
}

void BuildingManager::scaleBuildingTime(f32 factor) {
	for (auto &building : baseBuildings) building.second.buildingTime *= factor;
}

bool BuildingManager::isBuilding() const {
	return buildingMode;
}

void BuildingManager::leaveBuildingMode() {
	buildingMode = false;
	dragging = false;
	delete tempBuilding;
	tempBuilding = nullptr;
	for (Building *wall : row) delete wall;
	row.clear();
	Hud::Instance() -> setBuildingHint("");
}

bool BuildingManager::canBePlaced(Building *building) const {
	const Vector2<f32> gap = building -> getPosition() - Human::Instance() -> hallPosition.toVector2();
	if (std::hypot(gap.x, gap.y) > Human::Instance() -> buildableRange) return false;

	if (building -> getType() == "Wall") return WorldGeometry::Instance() -> checkWallCollision(building -> getHitbox());
	return WorldGeometry::Instance() -> checkHitBoxCollision(building -> getHitbox(), true);
}

void BuildingManager::drawBuilding() {
	if (!buildingMode || tempBuilding == nullptr) return;

	//Pressing the right mouse button cancels the building
	if (IO::Instance() -> getMouse() -> rightMouseDown()) {
		leaveBuildingMode();
		return;
	}

	const bool isWall = tempBuilding -> getType() == "Wall";

	// Once each time that the key is pressed, even if it is held
	const bool rotateKey = IO::Instance() -> getKeyboard() -> keyPressed(GLFW_KEY_R);
	if (rotateKey && !rotateKeyHeld && !dragging) {
		tempBuilding -> rotate();
		wallTurned = !wallTurned;
	}
	rotateKeyHeld = rotateKey;

	//Get position where the cursor is pointing to the terrain
	// Out of the terrain it stays in its last position, and it can not be built
	Vector3<f32> collisionPoint;
	const bool onTerrain = Map::Instance() -> getTerrain() -> getPointCollision(IO::Instance() -> getMouse() -> getPosition(), collisionPoint);

	if (isWall) {
		drawWalls(onTerrain, collisionPoint.toVector2());
		return;
	}

	Hud::Instance() -> setBuildingHint(tr("R: rotate") + "  ·  " + tr("Right click: cancel"));
	if (onTerrain) {
		tempBuilding -> setPosition(WorldGeometry::Instance() -> correctBuildingPosition(collisionPoint.toVector2(), tempBuilding -> getHitbox()));
	}

	const bool click = IO::Instance() -> getMouse() -> leftMouseDown();
	if (onTerrain && canBePlaced(tempBuilding)) {
		tempBuilding -> setBaseColor();
		//If there is no collision and the player press left button of the mouse, build the building
		if (click) {
			buildBuilding(tempBuilding -> getPosition());
			leaveBuildingMode();
		}
	} else {
		tempBuilding -> setCantBuildColor();
		if (click) SoundSystem::Instance() -> playVoiceEvent("cantBuild01");
	}
}

void BuildingManager::drawWalls(bool onTerrain, Vector2<f32> point) {
	const bool pressed = IO::Instance() -> getMouse() -> leftMouseDown();
	if (pressed && !dragging && onTerrain) {
		dragging = true;
		dragStart = point;
	}
	if (onTerrain) {
		if (!dragging) dragStart = point;
		// When the button is released, what is built is what was being shown
		if (pressed || !dragging) placeRow(point);
	}

	// The ones that do not fit, or that can not be paid, are left out
	std::vector<Building*> walls(1, tempBuilding);
	walls.insert(walls.end(), row.begin(), row.end());
	std::vector<Building*> valid;
	for (Building *wall : walls) {
		const i32 amount = valid.size() + 1;
		const bool paid = Human::Instance() -> isSolvent(amount * wall -> getMetalCost(), amount * wall -> getCrystalCost(), 0);
		if ((onTerrain || dragging) && paid && canBePlaced(wall)) {
			wall -> setBaseColor();
			valid.push_back(wall);
		}
		else wall -> setCantBuildColor();
	}

	std::string hint = tr("Drag: several in a row") + "  ·  " + tr("R: rotate");
	if (dragging) {
		hint = tr("Wall") + " ×" + std::to_string(valid.size()) + "  ·  " + tr("Metal") + " " + std::to_string(valid.size() * tempBuilding -> getMetalCost());
	}
	Hud::Instance() -> setBuildingHint(hint + "  ·  " + tr("Right click: cancel"));

	if (!dragging || pressed) return;

	dragging = false;
	if (valid.empty()) {
		SoundSystem::Instance() -> playVoiceEvent("cantBuild01");
		return;
	}
	// buildBuilding takes them from tempBuilding. The rest are deleted
	row.clear();
	for (Building *wall : walls) {
		if (std::find(valid.begin(), valid.end(), wall) == valid.end()) row.push_back(wall);
	}
	for (Building *wall : valid) {
		tempBuilding = wall;
		buildBuilding(wall -> getPosition());
	}
	leaveBuildingMode();
}

void BuildingManager::placeRow(Vector2<f32> end) {
	const Box2D &box = tempBuilding -> getHitbox();
	const f32 length = std::max(box.Right() - box.Left(), box.Bottom() - box.Top());
	const Vector2<f32> distance = end - dragStart;
	const bool vertical = std::abs(distance.y) > std::abs(distance.x);
	const f32 along = vertical ? distance.y : distance.x;
	const std::size_t amount = std::round(std::abs(along) / length);

	while (row.size() > amount) {
		delete row.back();
		row.pop_back();
	}
	while (row.size() < amount) {
		row.push_back(new Building(buildingLayer, nextBuildingId++, team, baseBuildings.at(tempBuilding -> getType()), this));
	}

	// Only one wall keeps the direction that the player has chosen
	const bool turned = amount > 0 ? vertical : wallTurned;
	auto turn = [turned](Building *wall) {
		const Box2D &box = wall -> getHitbox();
		if ((box.Bottom() - box.Top() > box.Right() - box.Left()) != turned) wall -> rotate();
	};
	turn(tempBuilding);
	const Vector2<f32> first = WorldGeometry::Instance() -> correctBuildingPosition(dragStart, tempBuilding -> getHitbox());
	tempBuilding -> setPosition(first);
	const f32 step = along < 0 ? -length : length;
	for (std::size_t i = 0; i < row.size(); i++) {
		turn(row[i]);
		row[i] -> setPosition(first + Vector2<f32>(vertical ? 0 : step * (i + 1), vertical ? step * (i + 1) : 0));
	}
}

void BuildingManager::createBuilding(Vector2<f32> pos, std::string type, i32 buildTime) {
	std::map<std::string, BuildingData>::iterator it = baseBuildings.find(type);
	if (it != baseBuildings.end()) {
		BuildingData b = it -> second;
		if (buildTime >= 0) b.buildingTime = buildTime;
		tempBuilding = new Building(buildingLayer, nextBuildingId++, team, b, this);
		
		buildBuilding(pos);
	}
}

void BuildingManager::buildBuilding(Vector2<f32> pos) {
	if (tempBuilding != nullptr) {
		//Establece la posicion inicial del edificio
		tempBuilding -> setPosition(pos);
		//Establece un callback que se ejecutará al acabar de construir
		tempBuilding -> setFinishedCallback([&](Building *b) {
			buildingAmounts[b -> getType()]++;
			
			if (team == Enumeration::Team::Human) {
				if (buildingAmounts[b -> getType()] == 1 
					&& (b -> getType() == "Barrack" || b -> getType() == "Barn" || b -> getType() == "Workshop")) {
					Hud::Instance() -> enableTab(b -> getType());
				}
				if (b -> getBuildingTime()) IO::Instance() -> getEventManager() -> triggerEvent("showBuiltText");  
			}
		});

		//Insert building in a map
		inMapBuildings -> insert(std::pair<i32,Building*>(tempBuilding->getID(), tempBuilding));
		
		//Start the construction of the building
		tempBuilding -> startBuilding();
		
		//Build
		WorldGeometry::Instance() -> build(tempBuilding);
		//Finish everything
		tempBuilding = nullptr;
	} else {
		std::cerr << "Error: se ha intentado construir un edificio inexistente" << std::endl;
		exit(0);
	}
}

/**
 * This method is responsible for managing calls to isSolvent() for the human, registering the type
 * of the desired building and sending the aforementhioned method the prices. It has its own method
 * to avoid cluttering the setBuildingMode() method, as it used to be there in the first place.
 */
bool BuildingManager::checkCanPay(std::string type) {
	std::map<std::string, BuildingData>::iterator it = baseBuildings.find(type);
	if (it != baseBuildings.end()) {
		if (team == Enumeration::Team::Human)
			return Human::Instance() -> isSolvent(it->second.metalCost, it->second.crystalCost, 0);
		else
			return IA::Instance() -> isSolvent(it->second.metalCost, it->second.crystalCost, 0);
	}
	return false;
}

bool BuildingManager::checkFinished(i32 _id) {	
	return (inMapBuildings -> find(_id) -> second -> getFinished());	
}

i32 BuildingManager::getAmount(std::string type) {
	std::map<std::string, BuildingData>::iterator it = baseBuildings.find(type);
	if (it != baseBuildings.end()) {
		return buildingAmounts[type];
	} 
	return 0;
}

i32 BuildingManager::getUnfinishedAmount(std::string type) {
	i32 amount = 0;
	for (std::map<i32, Building*>::iterator it = inMapBuildings -> begin(); it != inMapBuildings -> end(); ++it) {
		if (it -> second -> getType() == type && !it -> second -> getFinished()) amount++;
	}
	return amount;
}

i32 BuildingManager::getCollisionID() {
	return currentCollisionID;
}

std::map<i32, Building*>* BuildingManager::getBuildings() {
	return inMapBuildings;
}

SceneNode* BuildingManager::getBuildingLayer() {
	return buildingLayer;
}

void BuildingManager::deleteBuilding(i32 id) {
    std::map<i32, Building*>::iterator it = inMapBuildings->find(id);
    if (it != inMapBuildings->end()) {
		it -> second -> revertCityStats();
		// Until it is finished, it is not counted
		if (it -> second -> getFinished()) {
			const std::string type = it -> second -> getType();
			buildingAmounts[type]--;
			if (team == Enumeration::Team::Human && buildingAmounts[type] == 0) {
				Hud::Instance() -> disableTab(type);
			}
		}
		delete it -> second;
		inMapBuildings -> erase(id);
		SoundSystem::Instance() -> playSFXEvent("Destruction");
	}
} 

Building *BuildingManager::getBuilding(i32 id) {
  	std::map<i32,Building*>::iterator it;
	it = inMapBuildings->find(id);
  	if (it != inMapBuildings->end())
		return it->second;
	else 
		return nullptr;
}

const BuildingData& BuildingManager::getBuildingData(std::string type) const{
	std::map<std::string, BuildingData>::const_iterator it = baseBuildings.find(type);
	if (it == baseBuildings.end()) {
		std::cerr << "Error: el tipo de edificio " << type << " no es valido." << std::endl;
		exit(0);
	}
	return it->second;
}