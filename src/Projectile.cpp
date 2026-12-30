#include "Projectile.h"
#include <GraphicEngine/Window.h>

// Seconds that it takes to arrive, whatever the distance is
static const f32 FLIGHT_TIME = 0.2f;
static const f32 SIZE = 16.0f;
static const Color COLOR(1.0f, 0.55f, 0.0f, 1.0f);

Projectile::Projectile(SceneNode *layer) :
    billboard(layer, Vector3<f32>(), Vector2<f32>(SIZE, SIZE), COLOR, COLOR),
    origin(),
    destination(),
    elapsedTime(0),
    flying(false)
{
    billboard.setActive(false);
}

void Projectile::launch(Vector3<f32> from, Vector3<f32> to) {
    origin = from;
    destination = to;
    elapsedTime = 0;
    flying = true;
    billboard.setPosition(origin);
    billboard.setActive(true);
}

void Projectile::update() {
    if (!flying) return;

    elapsedTime += Window::Instance() -> getDeltaTime();
    if (elapsedTime >= FLIGHT_TIME) {
        flying = false;
        billboard.setActive(false);
        return;
    }
    billboard.setPosition(origin + (destination - origin) * (elapsedTime / FLIGHT_TIME));
}
