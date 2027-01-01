#include "CameraController.h"
#include <algorithm>

#include "Human.h"
#include "IA.h"
#include "Map.h"
#include "IOEngine/IO.h"
#include "GraphicEngine/Window.h"

// Distance that the camera keeps from the edges of the terrain
static const f32 EDGE_DISTANCE = 200.0f;

CameraController::CameraController() {
	//Camera 
    camera = new Camera();
    camera -> setFarValue(42000.f); //JSON config

	// Helper initializations
	recipsqrt2 = 1.0 / sqrt(2);
	centerMargin = Vector2<f32>(10, 10); //JSON config
	screenMargin = Vector2<f32>(20, 20); //JSON config

	// Cam movement initializations
	direction = 0;
	camSpeed = 850.0f; //JSON config
    movementMode = false;

	// Cam zoom initializations
	zoomLevels = 10; //JSON config
	zoomDistanceFromTarget = 750.0f;
	initialZoomDistance = zoomDistanceFromTarget;
	minZoom = 400;
	maxZoom = 1000;
	mapSize = Vector2<f32>(10240, 10240);
    zoomMode = false;

	// Cam rotation and inclination initializations
	rotSpeed = 2.f; //JSON config
	inclSpeed = 2.f; //JSON config
	minInclination = 200.f;
	maxInclination = 260.f;
	rotateDegrees.x = 0.f;
	rotateDegrees.y = 230.f;
    rotationOrInclinationMode = false;

	//Center
	centerCameraMode = false;

	updateTimer = new Timer(0, true, false); //ToDo: revisar

	updateTimer -> setCallback([&]() {
        updateCamera(Window::Instance() -> getDeltaTime());
	});
}

CameraController::~CameraController() {
	delete camera;
	delete updateTimer;
}

void CameraController::Init(Vector3<f32> v) {
	//Set camera and target positions
	tarPos = v;
	placeCamera();

	// From further away, the map moves faster
	initialZoomDistance = zoomDistanceFromTarget;

	updateTimer -> start();
}

void CameraController::updateCamera(f32 deltaTime) {
	if (movementMode) {
    	Vector3<f32> tarIncr;
		i32 d = rotateDegrees.x; 
		switch (direction) {
			// up stands for update (delta)
			case 1: //arriba
				tarIncr.x = (f32)1;
				tarIncr.z = (f32)1;
				d += 0;
			break;
			case 8: //derecha
				tarIncr.x = (f32)1;
				tarIncr.z = (f32)-1;
				d += 90;
			break;
			case 4: //abajo
				tarIncr.x = (f32)-1;
				tarIncr.z = (f32)-1;
				d += 180;
			break;
			case 2: // izquierda
				tarIncr.x = (f32)-1;
				tarIncr.z = (f32)1;
				d += 270;
			break;
			case 9: // arriba derecha
				tarIncr.x = (f32)1 * recipsqrt2;
				tarIncr.z = (f32)1 * recipsqrt2;
				d+= 45;
			break;
			case 12: //abajo derecha
				tarIncr.x = (f32)1 * recipsqrt2;
				tarIncr.z = (f32)-1 * recipsqrt2;
				d += 135;
			break;
			case 6: //abajo izquierda
				tarIncr.x = (f32)-1 * recipsqrt2;
				tarIncr.z = (f32)1 * recipsqrt2;
				d += 225;
			break;
			case 3: // arriba izquierda
				tarIncr.x = (f32)1 * recipsqrt2;
				tarIncr.z = (f32)1 * recipsqrt2;
				d += 315;
			break;
		}

		tarIncr = Vector3<f32>().rotateFromPoint(
			sqrtf(powf(tarIncr.x, 2) + powf(tarIncr.z, 2)), 
			d,
			0
		) * camSpeed * std::max(1.0f, zoomDistanceFromTarget / initialZoomDistance) * deltaTime;

		// border collision + apply update
		if (tarPos.x < Map::Instance()->getMapMargins()->top) {
			if (tarIncr.x > 0) tarPos.x += tarIncr.x;
		} else if (tarPos.x > Map::Instance()->getMapMargins()->right) {
			if (tarIncr.x < 0) tarPos.x += tarIncr.x;
		} else {
			tarPos.x += tarIncr.x;
		}

		if (tarPos.z < Map::Instance()->getMapMargins()->left) {
			if (tarIncr.z > 0) tarPos.z += tarIncr.z;
		} else if (tarPos.z > Map::Instance()->getMapMargins()->bottom) {
			if (tarIncr.z < 0) tarPos.z += tarIncr.z;
		} else {
			tarPos.z += tarIncr.z;
		}
	}

	if (centerCameraMode) {
		tarPos = userPos;
	}

    if (movementMode || rotationOrInclinationMode || zoomMode || centerCameraMode) {
		placeCamera();
    }
}

void CameraController::placeCamera() {
	Terrain *terrain = Map::Instance() -> getTerrain();

	tarPos.y = terrain -> getY(tarPos.x, tarPos.z);
	Vector3<f32> offset = tarPos.rotateFromPoint(zoomDistanceFromTarget, rotateDegrees.x, rotateDegrees.y) - tarPos;

	// Out of the terrain there is no ground, and the map would be seen from below. So near the
	// edges the camera is placed more above the target, at the same distance
	f32 inside = 1.0f;
	if (offset.x < 0) inside = std::min(inside, (EDGE_DISTANCE - tarPos.x) / offset.x);
	if (offset.x > 0) inside = std::min(inside, (mapSize.x - EDGE_DISTANCE - tarPos.x) / offset.x);
	if (offset.z < 0) inside = std::min(inside, (EDGE_DISTANCE - tarPos.z) / offset.z);
	if (offset.z > 0) inside = std::min(inside, (mapSize.y - EDGE_DISTANCE - tarPos.z) / offset.z);
	if (inside < 1.0f) {
		// Never completely above, because the camera would not know where the top of the screen is
		inside = std::max(inside, 0.05f);
		offset.x *= inside;
		offset.z *= inside;
		offset.y = sqrtf(powf(zoomDistanceFromTarget, 2) - powf(offset.x, 2) - powf(offset.z, 2));
	}

	camPos = tarPos + offset;
	camPos.y = terrain -> getY(camPos.x, camPos.z) + offset.y;

	camera -> setTargetPosition(tarPos);
	camera -> setCameraPosition(camPos);
}

void CameraController::Move() {
	Window *w = Window::Instance();

	direction = 0;
	movementMode = false;

	// The player is using another program
	if (!w -> isFocused()) return;

	Vector2<i32> cursorPosCurrent = IO::Instance() -> getMouse() -> getPosition();

	bool cursorOffLimits = false;
	if (cursorPosCurrent.x <= 0) {
		cursorPosCurrent.x = 0;
		cursorOffLimits = true;
	} else if (cursorPosCurrent.x >= w -> getWindowWidth()) {
		cursorPosCurrent.x = w -> getWindowWidth();
		cursorOffLimits = true;
	}

	if (cursorPosCurrent.y <= 0) {
		cursorPosCurrent.y = 0;
		cursorOffLimits = true;
	} else if (cursorPosCurrent.y >= w -> getWindowHeight()) {
		cursorPosCurrent.y = w -> getWindowHeight();
		cursorOffLimits = true;
	}

	// In a window the cursor can go out, for example to the title bar
	if (cursorOffLimits && w -> isWindowed()) return;

	if (cursorOffLimits) IO::Instance() -> getMouse() -> setPosition(cursorPosCurrent);
	
	if (cursorPosCurrent.y < screenMargin.y) {
		direction |= 1 << 0;
        movementMode = true;
	} else if (cursorPosCurrent.y > (w -> getWindowHeight() - screenMargin.y)) {
		direction |= 1 << 2;
        movementMode = true;
	}

	if (cursorPosCurrent.x < screenMargin.x) {
		direction |= 1 << 1;
        movementMode = true;
	} else if (cursorPosCurrent.x > (w -> getWindowWidth() - screenMargin.x)) {
		direction |= 1 << 3;
        movementMode = true;
	}
}

void CameraController::Zoom() {
	zoomMode = false;

	f32 wheel = IO::Instance() -> getMouse() -> getWheelY();
	if (wheel == 0.0f) return;

	// Each step is a part of the distance, so that it looks the same from near and from far
	f32 step = 1.0f + 1.0f / zoomLevels;
	f32 distance = (wheel > 0.0f) ? zoomDistanceFromTarget / step : zoomDistanceFromTarget * step;
	distance = std::max((f32)minZoom, std::min((f32)maxZoom, distance));

	zoomMode = (distance != zoomDistanceFromTarget);
	zoomDistanceFromTarget = distance;
}

void CameraController::stopRotating() {
	// The button can also be released without having rotated, if it was pressed over the interface
	if (!rotationOrInclinationMode) return;

	IO::Instance() -> getMouse() -> setPosition(cursorPosSaved);
	IO::Instance() -> getMouse() -> show();
	rotationOrInclinationMode = false;
}

void CameraController::RotateAndInclinate() {
    // If mouse button pressed
    if (IO::Instance() -> getMouse() -> middleMousePressed()) {
		// get cursor data
        cursorPosSaved = IO::Instance() -> getMouse() -> getPosition();
        IO::Instance() -> getMouse() -> setPosition(Window::Instance()->screenCenter);

		IO::Instance() -> getMouse() -> hide();

        rotationOrInclinationMode = true;
    } else if (IO::Instance() -> getMouse() -> middleMouseReleased()) {
        stopRotating();
    }

	if (rotationOrInclinationMode) {
		Vector2<i32> cursorPosCurrent = IO::Instance() -> getMouse() -> getPosition();

		//Increase or decease rotation angle
		if (cursorPosCurrent.x < Window::Instance()->screenCenter.x - centerMargin.x) {
			rotateDegrees.x += rotSpeed;
		} else if (cursorPosCurrent.x > Window::Instance()->screenCenter.x + centerMargin.x) {
			rotateDegrees.x -= rotSpeed;
		}

		//Increase or decease inclination angle
		if (cursorPosCurrent.y < Window::Instance()->screenCenter.y - centerMargin.y) {
			rotateDegrees.y += inclSpeed;
		} else if (cursorPosCurrent.y > Window::Instance()->screenCenter.y + centerMargin.y) {
			rotateDegrees.y -= inclSpeed;
		}

        // fix if they are offlimits
        rotateDegrees.x = (rotateDegrees.x < 0) ? 360+rotateDegrees.x : rotateDegrees.x;
        rotateDegrees.x = (rotateDegrees.x > 360) ? rotateDegrees.x-360 : rotateDegrees.x;

        // fix if they are offlimits
        rotateDegrees.y = (rotateDegrees.y < minInclination) ? minInclination : rotateDegrees.y;
        rotateDegrees.y = (rotateDegrees.y > maxInclination) ? maxInclination : rotateDegrees.y;

        // reset cursor position to center
        IO::Instance() -> getMouse() -> setPosition(Window::Instance()->screenCenter); 
	}
}

void CameraController::CenterCamera() {
	centerCameraMode = false;
	if (IO::Instance() -> getKeyboard() -> keyPressed(GLFW_KEY_SPACE)) { //ToDo: fachada
		if (Human::Instance() -> getUnitManager() -> getSelectedTroop() != nullptr) {
			userPos.x = Human::Instance() -> getUnitManager() -> getSelectedTroop() -> getPosition() . x;
			userPos.z = Human::Instance() -> getUnitManager() -> getSelectedTroop() -> getPosition() . y;
			userPos.y = Map::Instance() -> getTerrain() -> getY(userPos.x, userPos.z);
		} else {
			userPos.x = Human::Instance() -> hallPosition.x;
			userPos.z = Human::Instance() -> hallPosition.z;
			userPos.y = Map::Instance() -> getTerrain() -> getY(userPos.x, userPos.z);
		}
		centerCameraMode = true;
	}
}

Camera *CameraController::getCamera() {
	return camera;
}

Vector3<f32> CameraController::getTargetPosition() {
	return tarPos;
}

Vector3<f32> CameraController::getCameraPosition() {
	return camPos;
}

bool CameraController::isMoving() const {
	return movementMode;
}
