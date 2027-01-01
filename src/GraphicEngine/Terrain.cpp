#include "Terrain.h"
#include "Window.h"

//ToDo: no deberian haber datos aqui
Terrain::Terrain(const char* heightMap) {
	t = Window::Instance()->getEngine()->createTerrain(heightMap, 1, 100, 1);
	t->rotate(glm::vec3(0, 1, 0), 180);
	t->translate(glm::vec3(256, 0, 0));
	terrainTex = nullptr;
	detailTex = nullptr;
}

Terrain::~Terrain() {
	hideRange();
	delete t;
	t = nullptr;
	if (terrainTex != nullptr) delete terrainTex;
	if (detailTex != nullptr) delete detailTex;
}

void Terrain::setTexture(Texture* terrainTexture, Texture* detailTexture) {
	terrainTex = terrainTexture;
	detailTex = detailTexture;
	t->setTexture(terrainTexture->getTexture());
	if (detailTexture->getTexture() == nullptr) return;
	t->setTexture(detailTexture->getTexture());
	// This is how the shader knows that it is the detail of the ground, and not ambient oclusions
	getMaterial()->setDiffuseColor(OBDColor(1, 1, 1, 0));
}

void Terrain::setSize(Vector3<f32> s) {
	t->setScale(glm::vec3(s.x, s.y, s.z));
	// The engine does not scale the position
	t->setPosition(glm::vec3(256 * s.x, 0, 0));
}

void Terrain::setBrightness(f32 brightness) {
	// The alpha says if it has detail
	const f32 alpha = getMaterial()->getDiffuseColor().getRGBA().a;
	getMaterial()->setDiffuseColor(OBDColor(brightness, brightness, brightness, alpha));
}

OBDMaterial *Terrain::getMaterial() {
	return t->getTerrainMesh()->getMaterial();
}

bool Terrain::getPointCollision(Vector2<i32> cursor, Vector3<f32> &point) {
	OBDLine l = Window::Instance()->getEngine()->getRaycastFromScreenCoordinates(glm::vec2(cursor.x, cursor.y));
	glm::vec3 c;
	if (!t->getRayCollision(l, c)) return false;
	point = Vector3<f32>(c.x, c.y, -c.z);
	return true;
}

f32 Terrain::getY(f32 x, f32 z) {
	if (z > 0) z *= -1;
	f32 y = t->getY(x, z);
	return y;
}

void Terrain::showRange(Vector2<f32> center, f32 radius, Color color) {
	const GLuint program = Window::Instance()->getEngine()->getRegisteredShaderProgram("defaultProgram")->getShaderProgram();
	GLint previous = 0;
	glGetIntegerv(GL_CURRENT_PROGRAM, &previous);
	glUseProgram(program);
	// The z of the game goes the other way round in the engine
	glUniform3f(glGetUniformLocation(program, "rangeCircle"), center.x, -center.y, radius);
	glUniform3f(glGetUniformLocation(program, "rangeColor"), color.r, color.g, color.b);
	glUseProgram(previous);
}

void Terrain::hideRange() {
	showRange(Vector2<f32>(0, 0), 0, Color(0, 0, 0, 1));
}

/*scene::ITerrainSceneNode* Terrain::getTerrain() {
	return terrain;
}*/