#include "AStar.h"
#include <WorldEngine/WorldGeometry.h>
#include <WorldEngine/Cell.h>
#include <priorityqueue/PriorityQueue.h>
AStar::AStar(Cell* source, Cell* target) {
    worldGeometry = WorldGeometry::Instance();
    
    sourceCell = source;
    targetCell = target;
    sourceIndex = source->getIndex();
    targetIndex = target->getIndex();
    
    const std::size_t amount = worldGeometry->getCells().size();
    GCosts = std::vector<f32>(amount, 0);
    FCosts = std::vector<f32>(amount, 0);

    shortestPath = std::vector<Cell*>(amount, nullptr);
    searchFrontier = std::vector<Cell*>(amount, nullptr);
}
AStar::~AStar() {
    shortestPath.clear();
    searchFrontier.clear();
    GCosts.clear();
    FCosts.clear();
}

bool AStar::Search() {
    IndexedPriorityQLow<f32> pq(FCosts, FCosts.size());
    pq.insert(sourceIndex);
    searchFrontier[sourceIndex] = sourceCell;
    // The explored cell that is nearest to the target, in case there is no way to it
    Cell* nearestCell = sourceCell;
    f32 nearestDistance = worldGeometry->calculateDistance(sourceCell->getPosition(), targetCell->getPosition());
    while(!pq.empty()) {
        i32 closestIndex = pq.Pop();
        //std::cout << "Selected index: " << closestIndex << "\n";
    /* Adds the cell to the path vector */
        shortestPath[closestIndex] = searchFrontier[closestIndex];

    /* Stop condition, research about a system of conditions */
        if (closestIndex == targetIndex) {
            //std::cout << "Path finded. \n";
            return true;
        }

        Cell* closestCell = worldGeometry->indexToCell(closestIndex);
        f32 distance = worldGeometry->calculateDistance(closestCell->getPosition(), targetCell->getPosition());
        if (distance < nearestDistance) {
            nearestDistance = distance;
            nearestCell = closestCell;
        }
    /* Get neighbors of the chosen cell */
        const std::vector<Cell*>& neighbors = worldGeometry->getNeighbors(closestIndex);
        //std::cout << "Checking neighbors \n";
    /* Calculate the cost for each neighbor to the targetCell */
        for (i32 i = 0; i < neighbors.size(); i++) {
            if (!neighbors[i]->isBlocked() && !worldGeometry->isCornerClosed(worldGeometry->indexToCell(closestIndex), neighbors[i])) {
                i32 potentialNode = neighbors[i]->getIndex();
                f32 HCost = worldGeometry->calculateDistance(neighbors[i]->getPosition(), targetCell->getPosition());
                f32 GCost = GCosts[closestIndex] + worldGeometry->getCost(closestIndex, i);
                //std::cout << "Distancia H: " << HCost << "\n";
                //std::cout << "Distancia G: " << GCost << "\n";
                if (searchFrontier[potentialNode] == nullptr) {
                    FCosts[potentialNode] = GCost + HCost;
                    GCosts[potentialNode] = GCost;

                    pq.insert(potentialNode);
                    searchFrontier[potentialNode] = worldGeometry->indexToCell(closestIndex);
                }
            /* There is a shorter way to a cell that is still in the queue */
                else if ((GCost < GCosts[potentialNode]) && (shortestPath[potentialNode] == nullptr)) {
                    FCosts[potentialNode] = GCost + HCost;
                    GCosts[potentialNode] = GCost;

                    searchFrontier[potentialNode] = worldGeometry->indexToCell(closestIndex);
                    pq.ChangePriority(potentialNode);
                }    
            }
        }
    }

    // There is no way: the path goes as near as possible
    targetCell = nearestCell;
    targetIndex = nearestCell->getIndex();
    return false;
}
std::list< Vector2<f32> > AStar::getPath() {
    std::list< Vector2<f32> > dummyPath;
/* Maybe there's no need to include this if */
    if (targetIndex < 0)  return dummyPath;    

    i32 nd = targetIndex;
    //std::cout << "The path is: " << nd << "\n";
    dummyPath.push_front(targetCell->getPosition());

    while ((nd != sourceIndex) && ( searchFrontier[nd] != 0))
    {
        nd =  shortestPath[nd]->getIndex();
        //std::cout << "The path is: " << nd << "\n";

        dummyPath.push_front(worldGeometry->indexToCell(nd)->getPosition());
    }

    return dummyPath;
}