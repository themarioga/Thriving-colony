#include "Building.h"
#include "Game.h"

#include "Human.h"
#include "IA.h"
#include "GraphicEngine/Window.h"
#include "BuildingManager.h"
#include "Map.h"
#include "Projectile.h"
#include <WorldEngine/WorldGeometry.h>
#include <SoundEngine/SoundSystem.h>

// Height of the top of the towers, and of the middle of the troops
static const f32 SHOT_HEIGHT = 90.0f;
static const f32 TARGET_HEIGHT = 25.0f;

// The smallest buildings also need a bar that can be seen from far away
static const f32 PROGRESS_MIN_WIDTH = 140.0f;
static const f32 PROGRESS_HEIGHT = 18.0f;
static const Color CONSTRUCTION_COLOR(0, 1, 0, 1);
static const Color PROGRESS_BACK(0.05f, 0.07f, 0.09f, 1.0f);
static const Color PROGRESS_FRONT(0.3f, 0.85f, 1.0f, 1.0f);

Building::Building(
	SceneNode *_layer,
	i32 _id, 
	Enumeration::Team _team, 
	BuildingData baseData,
	BuildingManager* _buildingManager) :
		Entity(
			_layer,
			_id,
			_team,
			Enumeration::EntityType::Building,
			baseData.maxHP,
			baseData.viewRadius,
			baseData.attackRange,
			baseData.attackDamage,
			baseData.attackSpeed,
			baseData.metalCost,
			baseData.crystalCost,
			baseData.happinessVariation,
			baseData.citizensVariation,
			baseData.cellsX,
			baseData.cellsY,
			baseData.modelPath,
			baseData.bbOffset
		), 
		cityLevel(baseData.cityLevel),
		buildingType(baseData.type),
		buildingTime(baseData.buildingTime),
		finished(false),
		progressBar(nullptr),
		callback(nullptr),
		buildingManager(_buildingManager),
		isArmed(baseData.attackDamage > 0 && baseData.attackRange > 0),
		attackTimer(nullptr),
		searchTimer(nullptr),
		canAttack(true),
		canSearch(true),
		projectile(nullptr)
{
    if (isArmed) {
        // They only set a flag: killing a troop deletes its timers, and it can not be done while they are being updated
        attackTimer = new Timer(baseData.attackSpeed, false, false);
        attackTimer -> setCallback([&]{ canAttack = true; });
        searchTimer = new Timer(0.5, false, false);
        searchTimer -> setCallback([&]{ canSearch = true; });
        projectile = new Projectile(_layer);
    }

    // Set the building timer
    buildTimer = new Timer(baseData.buildingTime, false, false);
    buildTimer -> setCallback([&]{
        finished = true;
        delete progressBar;
        progressBar = nullptr;
        adjustCityStats();
		setBaseColor();
        if(team == Enumeration::Team::Human){
            SoundSystem::Instance() -> stopVoiceEvent();
            SoundSystem::Instance() -> playVoiceEvent("endBuilding");
        }
        if (callback != nullptr) callback(this);
    });
}

Building::~Building() {
    WorldGeometry::Instance() -> clearBuildingCell(this);
    delete progressBar;
    delete buildTimer;
    buildTimer = nullptr;
    delete attackTimer;
    delete searchTimer;
    delete projectile;
}

void Building::startBuilding() {
    taxPlayer();
	model -> setColor(CONSTRUCTION_COLOR);
    // Damage and its end change the color, and it still has to be seen that it is not finished
    tookDamageTimer -> setCallback([&]{
        if (finished) setBaseColor();
        else model -> setColor(CONSTRUCTION_COLOR);
    });
    if (buildTimer -> getMaxDuration() > 0) {
        const Vector2<f32> size(std::max(hitBox.Right() - hitBox.Left(), PROGRESS_MIN_WIDTH), PROGRESS_HEIGHT);
        progressBar = new Billboard(nullptr, Vector3<f32>(0, 0, 0), size, PROGRESS_BACK, PROGRESS_FRONT);
        updateProgressBar();
    }
    buildTimer -> start();
}

void Building::updateProgressBar() {
    progressBar -> setFrontWidth(std::min(buildTimer -> getElapsedTime() / buildTimer -> getMaxDuration(), 1.0f));

    // Towards the top of the screen. From above, more height would not separate it from the life
    CameraController *camera = Map::Instance() -> getCamera();
    const Vector3<f32> from = camera -> getCameraPosition(), to = camera -> getTargetPosition();
    const f32 x = to.x - from.x, y = to.y - from.y, z = to.z - from.z;
    const f32 flat = std::hypot(x, z), length = std::hypot(flat, y);
    Vector3<f32> up(0, 1, 0);
    if (flat > 0) up = Vector3<f32>(-y * x / (flat * length), flat / length, -y * z / (flat * length));

    const f32 lifeHeight = (hitBox.Bottom() - hitBox.Top()) * 0.1f;
    const f32 gap = (lifeHeight + PROGRESS_HEIGHT) / 2 + PROGRESS_HEIGHT / 2;
    const f32 ground = Map::Instance() -> getTerrain() -> getY(vectorPos.x, vectorPos.y);
    progressBar -> setPosition(Vector3<f32>(vectorPos.x + up.x * gap, ground + bbOffset + up.y * gap, vectorPos.y + up.z * gap));
}

void Building::taxPlayer() {
    //Tax the player
    if (getTeam() == Enumeration::Team::Human) {
        Human::Instance() -> spendResources(getMetalCost(), getCrystalCost());
    } else {
        IA::Instance() -> spendResources(getMetalCost(), getCrystalCost());
        IA::Instance() -> modifyHappinessInComing(getHappinessVariation());
        IA::Instance() -> modifyMaxPeopleInComing(getCitizensVariation());   
        IA::Instance() -> modifyCityLevelInComing(cityLevel);
    }
}

void Building::adjustCityStats() {
    // Adjust the stats of the player
    if (getTeam() == Enumeration::Team::Human) {
        Human::Instance() -> modifyHappiness(getHappinessVariation());
        Human::Instance() -> modifyMaxPeople(getCitizensVariation());   
        Human::Instance() -> modifyCityLevel(cityLevel);
    } else {
        IA::Instance() -> modifyHappiness(getHappinessVariation());
        IA::Instance() -> modifyMaxPeople(getCitizensVariation());   
        IA::Instance() -> modifyCityLevel(cityLevel);
        IA::Instance() -> modifyHappinessInComing(- getHappinessVariation());
        IA::Instance() -> modifyMaxPeopleInComing(- getCitizensVariation());   
        IA::Instance() -> modifyCityLevelInComing(- cityLevel);
    }
}

void Building::revertCityStats() {
    if (!finished) {
        // The city does not have its advantages yet, but the AI was counting on them
        if (getTeam() == Enumeration::Team::IA) {
            IA::Instance() -> modifyHappinessInComing(- getHappinessVariation());
            IA::Instance() -> modifyMaxPeopleInComing(- getCitizensVariation());
            IA::Instance() -> modifyCityLevelInComing(- cityLevel);
        }
        return;
    }

    Player *player = Human::Instance();
    if (getTeam() == Enumeration::Team::IA) player = IA::Instance();

    player -> modifyHappiness(- getHappinessVariation());
    player -> modifyMaxPeople(- getCitizensVariation());
    player -> modifyCityLevel(- cityLevel);
}

void Building::setFinishedCallback(std::function<void(Building*)> f) {
    callback = f;
}

bool Building::getFinished() {
    return finished;
}

std::string Building::getType() {
    return buildingType;
}

//ToDo: revisar billboards
void Building::takeDamage(i32 _damage) {
    f32 percentage(0);
    currentHP = currentHP - _damage;
    
    if (currentHP < 1) {
        buildingManager->deleteBuilding(ID);
        return;
    }
    else {
        percentage = (float)currentHP / (float)maxHP;
		bar->setFrontWidth(percentage);
		bar->setFrontColor(Color(1.f-percentage, percentage, 0));
        tookDamageTimer -> restart();
        // Tint the model red
        setDamageColor();
    }
}

void Building::setTarget(Entity *newTarget) {
    changeTarget(newTarget);
    // When the target dies or hides, the next one does not have to wait
    if (target == nullptr) canSearch = true;
}

void Building::update() {
    if (progressBar != nullptr) updateProgressBar();
    if (!isArmed || !finished) return;

    projectile -> update();

    if (target != nullptr && !inRangeOfAttack()) setTarget(nullptr);
    if (target == nullptr && canSearch) searchTarget();

    if (target != nullptr && canAttack) shoot();
}

void Building::shoot() {
    canAttack = false;
    attackTimer -> restart();

    // From the top of the tower to the middle of the troop
    Terrain *terrain = Map::Instance() -> getTerrain();
    const Vector2<f32> to = target -> getPosition();
    projectile -> launch(
        Vector3<f32>(vectorPos.x, terrain -> getY(vectorPos.x, vectorPos.y) + SHOT_HEIGHT, vectorPos.y),
        Vector3<f32>(to.x, terrain -> getY(to.x, to.y) + TARGET_HEIGHT, to.y)
    );

    // The last thing, because the target can die
    target -> takeDamage(attackDamage);
}

void Building::searchTarget() {
    canSearch = false;
    searchTimer -> restart();

    // The range starts at the edge of both entities. The cells that the box touches are searched whole
    const f32 reach = attackRange + hitBox.getRadius() + cSize;
    Entity *closest = nullptr;
    WorldGeometry::Instance() -> getCollidingEntities(Box2D(vectorPos - reach, vectorPos + reach), &closest, team);
    // It is only a building if there are not any troops
    if (closest == nullptr || closest -> getEntityType() != Enumeration::EntityType::Unit) return;

    changeTarget(closest);
    if (!inRangeOfAttack()) changeTarget(nullptr);
}

void Building::rotate() {
    const f32 degrees = model -> getRotation().y + 90;
    model -> setRotation(Vector3<f32>(0, degrees >= 360 ? 0 : degrees, 0));

    const Vector2<f32> half((hitBox.Bottom() - hitBox.Top()) / 2, (hitBox.Right() - hitBox.Left()) / 2);
    hitBox = Box2D(vectorPos - half, vectorPos + half);
}

void Building::finishNow() {
    // Not zero, because the progress is a part of it
    if (!finished) buildTimer -> changeDuration(0.001f);
}

void Building::setCantBuildColor() {
	model -> setColor(Color(0, 0, 1, 1));
}

i32 Building::getBuildingTime() {
	return buildingTime;
}

std::vector< Vector2<f32> > Building::getInnerComponentsPosition() const{
    std::vector< Vector2<f32> > dummy;
    dummy.push_back(vectorPos);
    return dummy;
}

bool Building::getArmed() const {
    return isArmed;
}

f32 Building::getRange() const {
    if (buildingType == "MainBuilding") {
        if (getTeam() == Enumeration::Team::Human) return Human::Instance() -> buildableRange;
        return IA::Instance() -> buildableRange;
    }
    // As in inRangeOfAttack: it starts at the edge of the building
    return isArmed ? attackRange + hitBox.getRadius() : 0;
}
