#ifndef PROJECTILE_H
#define PROJECTILE_H

#include <Types.h>
#include <GraphicEngine/Billboard.h>
#include <MathEngine/Vector3.h>

class SceneNode;

/**
 * @class Projectile.
 * @brief What is seen when a building shoots. It does not do any damage: the building has already done it.
 */
class Projectile {
    public:
        /**
         * @brief Projectile constructor. It is hidden until it is launched.
         * 
         * @param SceneNode is the layer where it will be created.
         */
        Projectile(SceneNode*);

        /**
         * @brief Launch it from a point to another one. If it was already flying, it starts again.
         */
        void launch(Vector3<f32> from, Vector3<f32> to);

        /**
         * @brief Move it, and hide it when it arrives. It has to be called in each frame.
         */
        void update();

    private:
        Billboard billboard;

        Vector3<f32> origin;
        Vector3<f32> destination;

        //Seconds since it was launched.
        f32 elapsedTime;
        bool flying;
};

#endif
