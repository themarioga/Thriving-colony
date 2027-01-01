#include "PathManager.h"
#include "AStar.h"
#include <Unit.h>
#include <WorldEngine/WorldGeometry.h>
#include <WorldEngine/Cell.h>

PathManager::PathManager(Unit* unitPtr):propietary(unitPtr) {}

PathManager::~PathManager() {

}

bool PathManager::createPathTo(Vector2<f32> targetPos) {
    Vector2<f32> initPos(propietary->getPosition());
    targetPos = WorldGeometry::Instance()->clampToMap(targetPos);

    Cell* origin = WorldGeometry::Instance()->positionToCell(initPos);
    Cell* end = WorldGeometry::Instance()->getValidCell(targetPos, initPos, propietary->getHitbox());
    
    // There is not any free place in the whole map
    if (end == nullptr) {
        propietary->setPath(std::list< Vector2<f32> >());
        return false;
    }

    AStar astar(origin, end);
    bool reached = astar.Search();
    std::list< Vector2<f32> > finalPath = astar.getPath();

    finalPath.push_front(initPos);
    /* Check for final path */
    Box2D tmp = propietary->getHitbox();
    tmp.moveHitbox(targetPos);

    if (reached && !WorldGeometry::Instance()->positionToCell(targetPos)->isTerrainClosed() && WorldGeometry::Instance()->checkHitBoxCollision(tmp, false)) {
        finalPath.push_back(targetPos);
    }

    /* Smooth the path */
    //std::cout << "Path sin smooth: " << finalPath.size();
    if (finalPath.size() > 2) {
        /* Maybe make a hitbox test collision instead */
        smoothPath(finalPath);
    }    
    //std::cout << ". Con smooth: " << finalPath.size() << ".\n";
    propietary->setPath(finalPath);

    return reached;
}

void PathManager::smoothPath(std::list< Vector2<f32> >& _path) {
    std::list< Vector2<f32> >::iterator v1(_path.begin()), 
                                        v2(_path.begin()),
                                        v3(_path.begin());
    v2++;
    v3++;
    v3++;
    while(v3 != _path.end()) {
        if (!WorldGeometry::Instance()->checkLineCollision(*v1, *v3)) {
            v2 = _path.erase(v2);
            v3++;
        }
        else {
            v1 = v2;
            v2++;
            v3++;
        }
    }
}