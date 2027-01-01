#include "ABuild.h"
#include "../IA.h"
#include "../Map.h"
#include <algorithm>
#include <cmath>

ABuild::ABuild(): Action() {

}

ABuild::~ABuild() {

}

Enumeration::BehaviourState ABuild::Update() {
    return Enumeration::BehaviourState::Failure;
}

Enumeration::BehaviourState ABuild::Update(std::string type) {
    IA *ia = IA::Instance();
    const BuildingData &data = ia -> getBuildingManager() -> getBuildingData(type);
    Vector2<f32> position;
    const Box2D hitbox(Vector2<f32>(0, 0), Vector2<f32>(data.cellsX * cSize, data.cellsY * cSize));
    if (!(type == "Tower" ? ia -> determinatePositionTower(hitbox, position) : ia -> determinatePositionBuilding(hitbox, position))) {
        return Enumeration::BehaviourState::Failure;
    }

    // The same limit that the player has. The terrain is only expanded if the building can also be paid
    const f32 distance = ia -> getDistanceToHall(position);
    const i32 expansions = std::max(0.0f, std::ceil((distance - ia -> buildableRange) / Map::Instance() -> getInfluenceRangeIncrement()));
    if (expansions > ia -> getExpansionsLeft()) return Enumeration::BehaviourState::Failure;
    if (!ia -> isSolvent(data.metalCost + expansions * Player::EXPANSION_COST, data.crystalCost, 0)) return Enumeration::BehaviourState::Failure;
    for (i32 i = 0; i < expansions; i++) ia -> increaseBuildableRange();

    ia -> getBuildingManager() -> createBuilding(position, type);
    if (type == "House") ia -> getTree() -> setRequireCitizens(false);
    if (type == "Quarry") ia -> getTree() -> setRequireCrystal(false);

    return Enumeration::BehaviourState::Success;
}
