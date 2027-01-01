#include "WorldGeometry.h"
#include "Cell.h"
#include "Quadtree.h"
#include <MathEngine/Vector2.h>
#include <Map.h>
#include <MathEngine/Box2D.h>
#include <Building.h>
#include <Unit.h>
#include <priorityqueue/PriorityQueue.h>
#include <algorithm>
#include <cstdlib> 

WorldGeometry* WorldGeometry::pinstance = 0;
WorldGeometry* WorldGeometry::Instance() {
    if (pinstance == 0) {
        pinstance = new WorldGeometry();
    }
    return pinstance;
}
WorldGeometry::WorldGeometry():mCells(),
                               quadTree(nullptr),
                               cellsDistance(),
                               squadPosition(),
                               maxGameUnits(10),
                               cellSize(0),
                               maxCellsX(0),
                               maxCellsY(0),
                               maxCells(0),
                               mapAxis(0,0),
                               mapArea(0)
{}

WorldGeometry::~WorldGeometry() {
    Clear();
}

const f32 PI = 3.14159265359f;

void WorldGeometry::Init(i32 _cellSize, i32 _mapX, i32 _mapY, i32 _quadDepth) {
/* Calculates the maximun N cells and reserve memory */
    cellSize = _cellSize;
    mapAxis = Vector2<i32>(_mapX, _mapY);
    mapArea = mapAxis.x * mapAxis.y;
    maxCellsX = mapAxis.x / cellSize;
    maxCellsY = mapAxis.y / cellSize;
    maxCells = maxCellsX * maxCellsY;
    mCells = std::vector< Cell* >(maxCells);
    cellsDistance = std::vector< std::vector<f32> >(maxCells);
    quadTree = nullptr;
    squadPosition = std::vector< std::vector< Vector2<f32> > >(maxGameUnits);
    f32 gradesPerUnit;
    const f32 radius = cellSize / 2;
/* Pre-calculates postions for unitFighters */
    for (i32 i = 0; i < maxGameUnits; i++) {
        squadPosition[i] = std::vector< Vector2<f32> >(i + 1);
        for (std::size_t j = 0; j < squadPosition[i].size(); j++) {
            if (squadPosition[i].size() == 1) {
                squadPosition[i][j] = Vector2<f32>(0, 0);
            }
            else {
                gradesPerUnit = (360.0f / squadPosition[i].size()) * j * (PI / 180.0f);
                squadPosition[i][j] = Vector2<f32>(radius * std::cos(gradesPerUnit), radius * std::sin(gradesPerUnit));
            }
        }
    }
/* Especifies the N cells each axis has */    
    for (i32 y = 0; y < maxCellsY; y++) {
        for (i32 x = 0; x < maxCellsX; x++) {
        /* Calculates the index */
            i32 index = y * maxCellsX + x;
        /* Especifies the center where the cell is allocated */
            f32 dX = x * cellSize + cellSize / 2.0f;
            f32 dY = y * cellSize + cellSize / 2.0f;
            Vector2<f32> tmp(dX, dY);
        /* Creates the hitbox */
            Vector2<f32> topLeft(tmp - cellSize / 2.0f);
            Vector2<f32> botRight(tmp + cellSize / 2.0f);
            Box2D hitBox(topLeft, botRight);
        /* Creates the cell, and copy it to the WorldGeometry vector */
            Cell* cell = new Cell(tmp, hitBox, index);
            mCells[index] = cell;
        }
    }
/* Creates the hitbox for the Quadtree, and creates it */
    Vector2<f32> topLeft(0, 0);
    Vector2<f32> botRight(mapAxis.x, mapAxis.y);
    Box2D hitBox(topLeft, botRight);
    Vector2<f32> center(botRight / 2);
    quadTree = new Quadtree(center, hitBox, _quadDepth);
/* Adds each cell in the quadtree */
    for (i32 i = 0; i < maxCells; i++) {
        quadTree->insertCell(mCells[i]);
    }
/* Calculate neighbors for each cell (apparently working) */
    for (i32 i = 0; i < mCells.size(); i++) {
        quadTree->assignNeighbors(mCells[i]);
    }
/* Debug system, quadtree insertion works fine */
    //for (i32 i = 0; i < maxCellsY; i++) {
    //    for (i32 x = 0; x < maxCellsX; x++) {
    //        std::cout << mCells[i * maxCellsX + x]->getNeighbors().size();
    //    }
    //    std::cout << "\n";
    //}
/* Pre-calculate the distance between each cell and his neighbors */
    for (i32 j = 0; j < maxCells; j++) {
        std::vector<Cell*> neighbors = mCells[j]->getNeighbors();
        i32 size = neighbors.size();
        cellsDistance[j] = std::vector<f32>(size);
        for (i32 k = 0; k < size; k++) {
            cellsDistance[j][k] = calculateDistance(mCells[j]->getPosition(), neighbors[k]->getPosition());
            // Debug intended
            if (cellsDistance[j][k] == 0) {
                //std::cout << "Weird stuff happens at init at: " << j << "," << k << "\n";
            }
        }
    }
}

void WorldGeometry::closeSteepTerrain(Terrain *terrain, f32 maxSlope, f32 edge, const std::vector< Vector2<f32> > &starts) {
    // Heights in the corners of the cells, in the middle of their sides and in their centers
    const i32 width = 2 * maxCellsX + 1, height = 2 * maxCellsY + 1;
    const f32 step = cellSize / 2.0f;
    std::vector<f32> heights(width * height);
    for (i32 y = 0; y < height; y++) {
        for (i32 x = 0; x < width; x++) {
            // There is no terrain exactly in the edges of the map
            heights[y * width + x] = terrain->getY(std::max(1.0f, std::min(x * step, mapAxis.x - 1.0f)),
                                                   std::max(1.0f, std::min(y * step, mapAxis.y - 1.0f)));
        }
    }

    // The slope of the whole cell, and not the one of each bump
    const f32 maxGradient = std::tan(maxSlope * PI / 180.0f);
    std::vector<bool> steep(maxCells);
    for (i32 i = 0; i < maxCells; i++) {
        const i32 corner = 2 * (i / maxCellsX) * width + 2 * (i % maxCellsX);
        f32 x = 0, y = 0;
        for (i32 j = 0; j < 3; j++) {
            x += heights[corner + j * width + 2] - heights[corner + j * width];
            y += heights[corner + 2 * width + j] - heights[corner + j];
        }
        const Vector2<f32> center = mCells[i]->getPosition();
        const f32 toEdge = std::min({center.x, center.y, mapAxis.x - center.x, mapAxis.y - center.y});
        steep[i] = toEdge < edge || std::hypot(x, y) / (3 * cellSize) > maxGradient;
        if (steep[i]) mCells[i]->closeTerrain();
    }

    // A flat summit is also closed: a building there could not be attacked
    std::vector<bool> reached(maxCells, false);
    std::vector<Cell*> pending;
    for (std::size_t i = 0; i < starts.size(); i++) pending.push_back(positionToCell(starts[i]));
    for (std::size_t i = 0; i < pending.size(); i++) reached[pending[i]->getIndex()] = true;
    while (!pending.empty()) {
        Cell *cell = pending.back();
        pending.pop_back();
        const std::vector<Cell*> &neighbors = cell->getNeighbors();
        for (std::size_t i = 0; i < neighbors.size(); i++) {
            const i32 index = neighbors[i]->getIndex();
            if (reached[index] || steep[index] || isCornerClosed(cell, neighbors[i])) continue;
            reached[index] = true;
            pending.push_back(neighbors[i]);
        }
    }
    for (i32 i = 0; i < maxCells; i++) {
        if (!reached[i]) mCells[i]->closeTerrain();
    }
}

bool WorldGeometry::isCornerClosed(const Cell *from, const Cell *to) const{
    const i32 a = from->getIndex(), b = to->getIndex();
    // If they are in the same row or column, these are the same two cells
    return mCells[a / maxCellsX * maxCellsX + b % maxCellsX]->isTerrainClosed()
        || mCells[b / maxCellsX * maxCellsX + a % maxCellsX]->isTerrainClosed();
}

void WorldGeometry::Clear() {
    for (std::size_t i = 0; i < mCells.size(); i++) {
        delete mCells[i];
    }
    mCells.clear();
    cellsDistance.clear();
    delete quadTree;
    quadTree = nullptr;
}

void WorldGeometry::build(Building* buildingPtr) {
    quadTree->insertBuilding(buildingPtr);
}

void WorldGeometry::updateUnitCell(Vector2<f32> oldPosition, Vector2<f32> newPosition, Unit* unitPtr) {
    Cell* oldCell = positionToCell(oldPosition);
    Cell* newCell = positionToCell(newPosition);
    if (oldCell != newCell) {
        oldCell->clearInhabitingUnit(unitPtr);
        newCell->setInhabitingUnit(unitPtr);
    }
}
void WorldGeometry::clearUnitCell(Vector2<f32> positionVector, Unit* unitPtr) {
    positionToCell(positionVector)->clearInhabitingUnit(unitPtr);
}

void WorldGeometry::clearBuildingCell(Building* buildingPtr) {
    quadTree->clearBuilding(buildingPtr);
}

void WorldGeometry::setUnitCell(Vector2<f32> positionVector, Unit* unitPtr) {
    positionToCell(positionVector)->setInhabitingUnit(unitPtr);
}

bool WorldGeometry::checkHitBoxCollision(const Box2D& hitBox, bool amplifyBox) const{
    if (amplifyBox) {
        Box2D dummy = hitBox.getAmplifiedBox(cellSize / 2.0f);
        return quadTree->checkCollision(dummy, true);
    }
    else {
        return quadTree->checkCollision(hitBox, false);
    }
}

bool WorldGeometry::checkWallCollision(const Box2D& hitBox) const{
    if (hitBox.Left() < 0 || hitBox.Top() < 0 || hitBox.Right() > mapAxis.x || hitBox.Bottom() > mapAxis.y) return false;
    if (!quadTree->checkCollision(hitBox, true)) return false;

    const Box2D around = hitBox.getAmplifiedBox(cellSize / 2.0f);
    for (std::size_t i = 0; i < mCells.size(); i++) {
        Building *neighbor = mCells[i]->getInhabitingBuilding();
        if (neighbor != nullptr && neighbor->getType() != "Wall" && mCells[i]->getHitbox().isOverlappedWith(around)) return false;
    }
    return true;
}

Vector2<f32> WorldGeometry::correctBuildingPosition(Vector2<f32> targetPos, const Box2D& hitbox) const{
    const Box2D& cell = positionToCell(targetPos)->getHitbox();
    // With an even number of cells the center of the building is between two of them.
    // Each axis goes on its own, because there are buildings that are not square
    return Vector2<f32>(
        (hitbox.getCellsX() % 2 == 0) ? cell.Left() : cell.Center().x,
        (hitbox.getCellsY() % 2 == 0) ? cell.Top() : cell.Center().y
    );
}

/* Semms that is working (yay) */
/* NEEDS A HARD CLEAN !!! */
Cell* WorldGeometry::getValidCell(Vector2<f32> referenceTarget, Vector2<f32> referenceOrigin, const Box2D& entityHitbox, bool amplifyBox) const{
    Vector2<f32> correctPosition(0,0);
    Box2D dummyHitbox = entityHitbox;
    /* The wanted Cell */
    Cell* validCell = nullptr;
    /* Intended swap */
    Cell* sourceCell = positionToCell(referenceTarget);
    Cell* targetCell = positionToCell(referenceOrigin);
    /* Check what's needed and what's not */
    std::vector<f32> GCosts = std::vector<f32>(maxCells, 0);
    std::vector<f32> FCosts = std::vector<f32>(maxCells, 0);

    std::vector< Cell* > shortestPath = std::vector<Cell*>(maxCells, nullptr);
    std::vector< Cell* > searchFrontier = std::vector<Cell*>(maxCells, nullptr);
    /* Priority queue, that orders the weights of each iterated Cell */
    IndexedPriorityQLow<float> pq(FCosts, maxCells);
    pq.insert(sourceCell->getIndex());
    searchFrontier[sourceCell->getIndex()] = sourceCell;
    /* Algorithm start */ 
    while(!pq.empty()) {
        i32 closestIndex = pq.Pop();
    /* Adds the cell to the path vector */
        shortestPath[closestIndex] = searchFrontier[closestIndex];
    /* Stop condition, research about a system of conditions */
        if (amplifyBox) {
            correctPosition = correctBuildingPosition(indexToCell(closestIndex)->getPosition(), dummyHitbox);
            dummyHitbox.moveHitbox(correctPosition);
        }
        else {
            dummyHitbox.moveHitbox(indexToCell(closestIndex)->getPosition());
        }
        if (!indexToCell(closestIndex)->isTerrainClosed() && checkHitBoxCollision(dummyHitbox, amplifyBox)) {
            validCell = indexToCell(closestIndex);
            return validCell; 
        }
    /* Get neighbors of the chosen cell */
        const std::vector<Cell*>& neighbors = getNeighbors(closestIndex);
    /* Calculate the cost for each neighbor to the targetCell */
        for (i32 i = 0; i < neighbors.size(); i++) {
            i32 potentialNode = neighbors[i]->getIndex();
            f32 HCost = calculateDistance(neighbors[i]->getPosition(), targetCell->getPosition());
            f32 GCost = GCosts[closestIndex] + getCost(closestIndex, i);
            if (searchFrontier[potentialNode] == nullptr) {
                FCosts[potentialNode] = GCost + HCost;
                GCosts[potentialNode] = GCost;

                pq.insert(potentialNode);
                searchFrontier[potentialNode] = indexToCell(closestIndex);
            }
        /* There is a shorter way to a cell that is still in the queue */
            else if ((GCost < GCosts[potentialNode]) && (shortestPath[potentialNode] == nullptr)) {
                FCosts[potentialNode] = GCost + HCost;
                GCosts[potentialNode] = GCost;

                searchFrontier[potentialNode] = indexToCell(closestIndex);
                pq.ChangePriority(potentialNode);
            }    
        }
    }
    return validCell;
}

Vector2<f32> WorldGeometry::clampToMap(Vector2<f32> position) const{
    return Vector2<f32>(
        std::max(0.0f, std::min((f32)mapAxis.x, position.x)),
        std::max(0.0f, std::min((f32)mapAxis.y, position.y))
    );
}

Cell* WorldGeometry::positionToCell(Vector2<f32> position) const{
    position = clampToMap(position);
    // The last edge of the map belongs to the last cell
    const i32 x = std::min((i32)(maxCellsX * position.x / mapAxis.x), maxCellsX - 1);
    const i32 y = std::min((i32)(maxCellsY * position.y / mapAxis.y), maxCellsY - 1);

    return mCells.at(y * maxCellsX + x);
}

Cell* WorldGeometry::indexToCell(i32 index) const{
    return mCells[index];
}

f32 WorldGeometry::calculateDistance(Vector2<f32> a, Vector2<f32> b) const{
    f32 dX = b.x - a.x;
    f32 dY = b.y - a.y;
    return std::sqrt(std::pow(dX, 2) + std::pow(dY,2));
}

f32 WorldGeometry::getCost(i32 indexA, i32 indexB) const{
    return cellsDistance[indexA][indexB];
}

std::vector< Unit* > WorldGeometry::getNeighborUnits(Vector2<f32> positionVector) {
    std::vector< Unit* > neighborUnits;
    std::vector< Cell* > neighborCells = positionToCell(positionVector)->getNeighbors();
    neighborCells.push_back(positionToCell(positionVector));
    for (size_t i = 0; i < neighborCells.size(); i++) {
        if (neighborCells[i]->getTotalInhabitingUnits() != 0) {
            std::vector< Unit* > tmp = neighborCells[i]->getInhabitingUnits();
            neighborUnits.insert(neighborUnits.end(), tmp.begin(),  tmp.end());
        }
    }
    return neighborUnits;
}

const std::vector<Cell*>& WorldGeometry::getNeighbors(i32 index) const{
    return mCells[index]->getNeighbors();
}

const std::vector<Cell*>& WorldGeometry::getCells() const{
    return mCells;
}

const std::vector< std::vector<f32> >& WorldGeometry::getCellsDistance() const{
    return cellsDistance;
}

const Vector2<f32> WorldGeometry::getSquadPosition(i32 _size, i32 _index) const{
    return squadPosition[_size][_index];
}

// Line collision test (faster, but less precise) - maybe is not working properly (can crash)
bool WorldGeometry::checkLineCollision(Vector2<f32> _orig, Vector2<f32> _end) const{
    // Test precision
    const f32 speed(10.0f);
    f32 totalDistance(0.0f);
    Vector2<f32> vectorOrig(_orig);
    Vector2<f32> vectorDirection(_end - _orig);
    
    if (vectorDirection.x != 0 || vectorDirection.y != 0) {
        // Normalize vector 
        f32 length(std::sqrt(std::pow(vectorDirection.x, 2) + 
                             std::pow(vectorDirection.y, 2)));
        
        // Calculate speed vector
        vectorDirection = (vectorDirection / length) * speed;
        Cell* previous = positionToCell(_orig);
        // Iterate line collision
        while(totalDistance < length) {
            vectorOrig += vectorDirection;
            totalDistance += speed;
            Cell* cell = positionToCell(vectorOrig);
            if (cell->isBlocked() || isCornerClosed(previous, cell)) {
                return true;
            }
            previous = cell;
        }
    }
    return false;
}

void WorldGeometry::getCollidingEntities(const Box2D& hitbox, Entity** priorityEntity, Enumeration::Team teamTarget) const{
    quadTree->getCollidingEntities(hitbox, priorityEntity, teamTarget);
}