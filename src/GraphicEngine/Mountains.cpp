#include "Mountains.h"
#include "Window.h"

#include <algorithm>
#include <cmath>
#include <vector>

// Side of the squares of the terrain, and where it starts and ends: it has one vertex less than squares has the map
static const f32 SQUARE = 40, MAP = 10240;
static const f32 LEFT = SQUARE, RIGHT = MAP, TOP = 0, BOTTOM = MAP - SQUARE;

// How far they reach, so that from the highest camera there is nothing behind them but the sky
static const f32 DISTANCE = 25200;

// Out of the map, this part of the texture that is next to the border is repeated like in a mirror
static const f32 BAND = 700;

static f32 smooth(f32 from, f32 to, f32 v) {
	v = std::max(0.0f, std::min(1.0f, (v - from) / (to - from)));
	return v * v * (3 - 2 * v);
}

// Always the same number, from 0 to 1, for each place
static f32 random(i32 x, i32 y) {
	u32 h = x * 374761393u + y * 668265263u;
	h = (h ^ (h >> 13)) * 1274126177u;
	return (h ^ (h >> 16)) / 4294967296.0f;
}

static f32 noise(f32 x, f32 y) {
	const i32 cellX = std::floor(x), cellY = std::floor(y);
	const f32 u = smooth(0, 1, x - cellX), v = smooth(0, 1, y - cellY);
	const f32 top = random(cellX, cellY) * (1 - u) + random(cellX + 1, cellY) * u;
	const f32 bottom = random(cellX, cellY + 1) * (1 - u) + random(cellX + 1, cellY + 1) * u;
	return top * (1 - v) + bottom * v;
}

// The squares are bigger the further they are. The mirror of the texture turns in the multiples of BAND
static std::vector<f32> getLines(f32 start, f32 end) {
	std::vector<f32> out;
	for (f32 distance = SQUARE; distance <= DISTANCE;) {
		out.push_back(distance);
		if (distance < 140) distance = distance < 80 ? 80 : 140;
		else if (distance < 4200) distance += 140;
		else distance += BAND;
	}
	std::vector<f32> lines;
	for (std::size_t i = out.size(); i > 0; i--) lines.push_back(start - out[i - 1]);
	for (f32 v = start; v <= end; v += SQUARE) lines.push_back(v);
	for (f32 distance : out) lines.push_back(end + distance);
	return lines;
}

static f32 mirror(f32 v, f32 start, f32 end) {
	if (v >= start && v <= end) return v;
	const f32 distance = std::fmod(v < start ? start - v : v - end, 2 * BAND);
	const f32 inside = distance < BAND ? distance : 2 * BAND - distance;
	return v < start ? start + inside : end - inside;
}

Mountains::Mountains(Terrain *terrain) {
	const std::vector<f32> xs = getLines(LEFT, RIGHT), zs = getLines(TOP, BOTTOM);
	const i32 width = xs.size(), depth = zs.size();

	// Exactly in the border there may be no terrain
	auto getBorder = [&](f32 x, f32 z) {
		return terrain->getY(std::max(LEFT + 0.05f, std::min(x, RIGHT - 0.05f)), std::max(TOP + 0.05f, std::min(z, BOTTOM - 0.05f)));
	};
	f32 average = 0;
	for (i32 i = 0; i < 64; i++) {
		const f32 v = MAP * (i + 0.5f) / 64;
		average += (getBorder(v, TOP) + getBorder(v, BOTTOM) + getBorder(LEFT, v) + getBorder(RIGHT, v)) / 256;
	}

	auto isInside = [](f32 x, f32 z) { return x > LEFT && x < RIGHT && z > TOP && z < BOTTOM; };
	auto isInJoint = [](f32 x, f32 z, f32 size) { return std::min({x - LEFT, RIGHT - x, z - TOP, BOTTOM - z}) < size + 1; };
	std::vector<f32> heights(width * depth, 0);
	for (i32 i = 0; i < width; i++) for (i32 j = 0; j < depth; j++) {
		const f32 x = xs[i], z = zs[j];
		if (isInside(x, z)) {
			// The first squares go on under the terrain, or the sky would be seen through the joint
			if (isInJoint(x, z, SQUARE)) heights[i * depth + j] = terrain->getY(x, z) - 30;
			continue;
		}
		const f32 distance = std::hypot(std::max({LEFT - x, x - RIGHT, 0.0f}), std::max({TOP - z, z - BOTTOM, 0.0f}));
		const f32 border = getBorder(x, z), far = smooth(0, 5000, distance);
		const f32 ridge = 1 - std::abs(2 * noise(x / 2600 + 50, z / 2600 + 50) - 1);
		const f32 rise = 500 + 1500 * ridge + 500 * noise(x / 850 + 90, z / 850 + 90) + 120 * noise(x / 300 + 20, z / 300 + 20);
		heights[i * depth + j] = border * (1 - far) + average * far + smooth(0, 1900, distance) * rise + 0.06f * distance;
	}

	// Position, normal and texture, like in the terrain. In the engine the z goes the other way round
	std::vector<f32> vertices;
	std::vector<u32> indices;
	glslMesh *data = new glslMesh();
	data->hasBounds = true;
	data->aabbMin = glm::vec3(xs.front(), 0, -zs.back());
	data->aabbMax = glm::vec3(xs.back(), 0, -zs.front());
	for (i32 i = 0; i < width; i++) for (i32 j = 0; j < depth; j++) {
		const i32 left = std::max(i - 1, 0), right = std::min(i + 1, width - 1), up = std::max(j - 1, 0), down = std::min(j + 1, depth - 1);
		// In the border, only with what is outside
		auto slope = [&](i32 i1, i32 j1, i32 i2, i32 j2, f32 gap) {
			if (isInside(xs[i1], zs[j1])) { gap = xs[i2] - xs[i] + zs[j2] - zs[j]; i1 = i; j1 = j; }
			else if (isInside(xs[i2], zs[j2])) { gap = xs[i] - xs[i1] + zs[j] - zs[j1]; i2 = i; j2 = j; }
			return gap > 0 ? (heights[i2 * depth + j2] - heights[i1 * depth + j1]) / gap : 0;
		};
		const f32 y = heights[i * depth + j];
		const glm::vec3 normal = glm::normalize(glm::vec3(-slope(left, j, right, j, xs[right] - xs[left]), 1, slope(i, up, i, down, zs[down] - zs[up])));
		const f32 u = (MAP - mirror(xs[i], LEFT, RIGHT)) / MAP, v = mirror(zs[j], TOP, BOTTOM) / MAP;
		for (f32 value : {xs[i], y, -zs[j], normal.x, normal.y, normal.z, u, v}) vertices.push_back(value);
		data->aabbMin.y = std::min(data->aabbMin.y, y);
		data->aabbMax.y = std::max(data->aabbMax.y, y);

		if (i + 1 == width || j + 1 == depth || !isInJoint((xs[i] + xs[i + 1]) / 2, (zs[j] + zs[j + 1]) / 2, SQUARE / 2)) continue;
		const u32 a = i * depth + j, b = a + depth;
		for (u32 index : {a, b, a + 1, a + 1, b, b + 1}) indices.push_back(index);
	}
	data->num_indices = indices.size();

	glGenVertexArrays(1, &vao);
	glGenBuffers(1, &vertexBuffer);
	glGenBuffers(1, &indexBuffer);
	glBindVertexArray(vao);
	glBindBuffer(GL_ARRAY_BUFFER, vertexBuffer);
	glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(f32), vertices.data(), GL_STATIC_DRAW);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, indexBuffer);
	glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(u32), indices.data(), GL_STATIC_DRAW);
	const i32 sizes[] = {3, 3, 2};
	for (i32 i = 0, offset = 0; i < 3; offset += sizes[i++]) {
		glEnableVertexAttribArray(i);
		glVertexAttribPointer(i, sizes[i], GL_FLOAT, GL_FALSE, 8 * sizeof(f32), (void*)(offset * sizeof(f32)));
	}
	glBindVertexArray(0);
	data->VAO = vao;

	mesh = new OBDMesh(data, terrain->getMaterial());
	Window::Instance()->getEngine()->getDefaultLayer()->addChild(mesh);
}

Mountains::~Mountains() {
	// It deletes its data, but not what is in the GPU
	delete mesh;
	glDeleteBuffers(1, &vertexBuffer);
	glDeleteBuffers(1, &indexBuffer);
	glDeleteVertexArrays(1, &vao);
}
