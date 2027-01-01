#include "Tutorial.h"
#include "Human.h"
#include "Language.h"
#include "Map.h"
#include "GraphicEngine/Window.h"
#include "IOEngine/IO.h"

#include <algorithm>
#include <cmath>

// Seconds that a finished step is still shown
static const f32 DONE_SECONDS = 1.0f;

// What has to be done with the camera
static const f32 MOVE_DISTANCE = 600.0f;
static const f32 TURN_DEGREES = 45.0f;
static const f32 TILT_DEGREES = 10.0f;
// From the town hall
static const f32 HOME_DISTANCE = 50.0f;

Tutorial::Tutorial() : current(0), doneTime(0), lastZoom(0), screen(nullptr) {
    createSteps();
    screen = new TutorialScreen([this] { startStep(current + 1); });
    startStep(0);
}

Tutorial::~Tutorial() {
    delete screen;
}

void Tutorial::createSteps() {
    steps = {
        {"Welcome", "This is your <em>town hall</em>, the heart of your city. If it is destroyed, you lose the match.", {}},
        {"Move the camera", "Take the cursor to the <em>edge of the screen</em> to move around the map.", {
            {"Move around the map", [this] { return camera.moved >= MOVE_DISTANCE; }},
        }},
        {"Turn the camera", "Hold the <em>middle button</em> of the mouse and move it: to the sides to turn, and up or down to tilt.", {
            {"Turn to one side", [this] { return camera.turned >= TURN_DEGREES; }},
            {"Tilt up or down", [this] { return camera.tilted >= TILT_DEGREES; }},
        }},
        {"Zoom", "Use the <em>wheel</em> of the mouse to see your city from nearer or from further away.", {
            {"Zoom in", [this] { return camera.zoomedIn; }},
            {"Zoom out", [this] { return camera.zoomedOut; }},
        }},
        {"Back home", "Press <em>Space</em> to go back to your town hall. If you have chosen a troop, the camera goes to it.", {
            {"Go back to your town hall", [this] { return camera.centered; }},
        }},
    };
}

void Tutorial::startStep(std::size_t step) {
    current = step;
    doneTime = 0;
    if (current >= steps.size()) {
        delete screen;
        screen = nullptr;
        return;
    }

    CameraController *controller = Map::Instance() -> getCamera();
    camera = CameraUse();
    lastTarget = controller -> getTargetPosition().toVector2();
    lastRotation = controller -> rotateDegrees;
    lastZoom = controller -> zoomDistanceFromTarget;

    std::vector<std::string> objectives;
    for (const Objective &o : steps[current].objectives) objectives.push_back(tr(o.text));
    screen -> setStep(tr("Step") + " " + std::to_string(current + 1) + " " + tr("of") + " " + std::to_string(steps.size()),
                      tr(steps[current].title), tr(steps[current].text), objectives);
}

void Tutorial::watchCamera() {
    CameraController *controller = Map::Instance() -> getCamera();

    // Only with the edges of the screen: Space also moves it
    const Vector2<f32> target = controller -> getTargetPosition().toVector2();
    if (controller -> isMoving()) camera.moved += std::hypot(target.x - lastTarget.x, target.y - lastTarget.y);
    lastTarget = target;

    const Vector2<f32> rotation = controller -> rotateDegrees;
    const f32 turned = std::abs(rotation.x - lastRotation.x);
    // From 359 to 1 there are 2 degrees
    camera.turned += std::min(turned, 360 - turned);
    camera.tilted += std::abs(rotation.y - lastRotation.y);
    lastRotation = rotation;

    const f32 zoom = controller -> zoomDistanceFromTarget;
    if (zoom < lastZoom) camera.zoomedIn = true;
    if (zoom > lastZoom) camera.zoomedOut = true;
    lastZoom = zoom;

    const Vector2<f32> hall = Human::Instance() -> hallPosition.toVector2();
    if (IO::Instance() -> getKeyboard() -> keyPressed(GLFW_KEY_SPACE) && std::hypot(target.x - hall.x, target.y - hall.y) < HOME_DISTANCE) {
        camera.centered = true;
    }
}

void Tutorial::Update() {
    if (current >= steps.size()) return;
    watchCamera();

    const std::vector<Objective> &objectives = steps[current].objectives;
    if (objectives.empty()) return;

    bool all = true;
    for (std::size_t i = 0; i < objectives.size(); i++) {
        const bool done = objectives[i].done();
        screen -> setObjectiveDone(i, done);
        all = all && done;
    }

    doneTime = all ? doneTime + Window::Instance() -> getDeltaTime() : 0;
    if (doneTime >= DONE_SECONDS) startStep(current + 1);
}
