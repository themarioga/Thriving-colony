/* Draws a piece of rocky ground that can be repeated without seams, for the detail of the maps.
 *
 * Usage: groundGenerator file.tga
 *
 * It has no colors, because they come from the texture of each map. What it has in each channel is:
 *   red and green: slope of the surface, 128 is flat
 *   blue: how light it is, 128 is the color of the map. The cracks are darker
 *   alpha: how much crystal there is
 */
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <thread>
#include <vector>

static const int SIZE = 1024;
static const float PI = 3.14159265f;

struct Point {
    float x, y;
};

static float clamp01(float v) {
    return std::max(0.0f, std::min(1.0f, v));
}

static float smooth(float from, float to, float v) {
    v = clamp01((v - from) / (to - from));
    return v * v * (3 - 2 * v);
}

// Number from 0 to 1 that is always the same for a cell. The cells start again after each period
static float random(int x, int y, int period, uint32_t seed) {
    x = ((x % period) + period) % period;
    y = ((y % period) + period) % period;
    uint32_t h = x * 374761393u + y * 668265263u + seed * 2246822519u;
    h = (h ^ (h >> 13)) * 1274126177u;
    h = (h ^ (h >> 16)) * 2654435761u;
    return (h ^ (h >> 15)) / 4294967296.0f;
}

// Gradient noise, from -1 to 1 more or less. x and y go from 0 to 1 in the whole image
static float noise(float x, float y, int period, uint32_t seed) {
    x *= period;
    y *= period;
    const int cellX = std::floor(x), cellY = std::floor(y);
    const float fx = x - cellX, fy = y - cellY;
    auto corner = [&](int i, int j) {
        const float angle = 2 * PI * random(cellX + i, cellY + j, period, seed);
        return std::cos(angle) * (fx - i) + std::sin(angle) * (fy - j);
    };
    const float u = fx * fx * fx * (fx * (fx * 6 - 15) + 10), v = fy * fy * fy * (fy * (fy * 6 - 15) + 10);
    const float top = corner(0, 0) + u * (corner(1, 0) - corner(0, 0));
    const float bottom = corner(0, 1) + u * (corner(1, 1) - corner(0, 1));
    return 1.5f * (top + v * (bottom - top));
}

static float fractal(float x, float y, int period, int octaves, uint32_t seed) {
    float sum = 0, amplitude = 0.5f;
    for (int i = 0; i < octaves; i++, period *= 2, amplitude *= 0.5f) sum += amplitude * noise(x, y, period, seed + i);
    return sum;
}

// Each cell has a point, and each place belongs to the nearest one
struct Cells {
    // Distances, in cells, to the nearest point and to the limit with the next one
    float distance, border;
    // From the nearest point
    Point from;
    // Of the nearest point
    int x, y;
};

static Cells findCell(float x, float y, int period, uint32_t seed) {
    x *= period;
    y *= period;
    const int cellX = std::floor(x), cellY = std::floor(y);
    Cells result = {1e9f, 1e9f, {0, 0}, 0, 0};
    auto toPoint = [&](int i, int j) {
        return Point{x - i - 0.1f - 0.8f * random(i, j, period, seed), y - j - 0.1f - 0.8f * random(i, j, period, seed + 1)};
    };
    for (int j = cellY - 1; j <= cellY + 1; j++) for (int i = cellX - 1; i <= cellX + 1; i++) {
        const Point p = toPoint(i, j);
        const float distance = std::hypot(p.x, p.y);
        if (distance < result.distance) result = {distance, 1e9f, p, i, j};
    }
    for (int j = result.y - 2; j <= result.y + 2; j++) for (int i = result.x - 2; i <= result.x + 2; i++) {
        if (i == result.x && j == result.y) continue;
        const Point p = toPoint(i, j);
        const Point way = {result.from.x - p.x, result.from.y - p.y};
        const float length = std::hypot(way.x, way.y);
        // To the line that is in the middle of both points
        const float border = -((result.from.x + p.x) * way.x + (result.from.y + p.y) * way.y) / (2 * length);
        result.border = std::min(result.border, std::abs(border));
    }
    return result;
}

struct Ground {
    float height, light, crystal;
};

static Ground getGround(float x, float y) {
    // Nothing is completely straight
    const float warpX = x + 0.030f * fractal(x, y, 5, 4, 11), warpY = y + 0.030f * fractal(x, y, 5, 4, 23);
    const float rough = fractal(x, y, 8, 7, 31), fine = fractal(x, y, 64, 4, 47);

    // Big plates of rock, each one with its height and its inclination, and with sand in the lowest ones
    const Cells plate = findCell(warpX, warpY, 6, 101);
    const float plateHeight = random(plate.x, plate.y, 6, 103);
    const float tilt = (random(plate.x, plate.y, 6, 105) - 0.5f) * plate.from.x + (random(plate.x, plate.y, 6, 107) - 0.5f) * plate.from.y;
    const float crackWidth = 0.035f + 0.05f * clamp01(0.5f + fractal(x, y, 4, 3, 53));
    const float solid = smooth(0, crackWidth, plate.border);
    float height = solid * (0.45f + 0.35f * plateHeight + 0.30f * tilt) + 0.30f * rough + 0.10f * fine;
    float light = 0.50f + 0.10f * (plateHeight - 0.5f) + 0.22f * rough + 0.22f * fine - 0.24f * (1 - solid);

    // Thinner cracks inside of the plates
    const Cells piece = findCell(warpX + 0.01f * fine, warpY, 19, 151);
    const float cracked = smooth(-0.05f, 0.25f, fractal(x, y, 5, 3, 61));
    const float thin = (1 - smooth(0, 0.07f, piece.border)) * cracked * solid;
    height -= 0.10f * thin;
    light -= 0.14f * thin;

    const float sand = smooth(0.40f, 0.20f, height);
    height = height * (1 - 0.7f * sand) + 0.7f * sand * (0.27f + 0.05f * fractal(x, y, 24, 3, 71));
    light += 0.03f * sand;

    // Loose stones
    for (int i = 0; i < 2; i++) {
        const int period = i == 0 ? 22 : 47;
        const uint32_t seed = 201 + 20 * i;
        const Cells stone = findCell(x + 0.004f * fine, y + 0.004f * rough, period, seed);
        if (random(stone.x, stone.y, period, seed + 3) > 0.30f) continue;
        const float radius = 0.16f + 0.22f * random(stone.x, stone.y, period, seed + 5);
        const float inside = stone.distance / radius;
        // Its shadow on the ground around it
        light -= 0.07f * (1 - smooth(1.0f, 1.5f, inside)) * smooth(0.8f, 1.0f, inside);
        if (inside >= 1) continue;
        const float round = std::sqrt(1 - inside * inside);
        height += (i == 0 ? 0.20f : 0.09f) * round;
        light += 0.05f * round + 0.12f * (random(stone.x, stone.y, period, seed + 7) - 0.5f);
    }

    // Groups of crystals: each one is a pyramid that is longer than wide, with flat sides
    float crystal = 0;
    const Cells group = findCell(x, y, 5, 301);
    if (random(group.x, group.y, 5, 303) < 0.42f) {
        const int amount = 3 + 4 * random(group.x, group.y, 5, 305);
        for (int i = 0; i < amount; i++) {
            auto value = [&](int k) { return random(group.x, group.y, 5, 311 + 10 * i + k); };
            const float angle = 2 * PI * value(0), turn = 2 * PI * value(1), away = 0.15f * value(2);
            const Point p = {group.from.x - away * std::cos(angle), group.from.y - away * std::sin(angle)};
            const float length = 0.07f + 0.10f * value(3), width = length * (0.30f + 0.20f * value(4));
            const float a = std::abs(p.x * std::cos(turn) + p.y * std::sin(turn)) / length;
            const float b = std::abs(p.y * std::cos(turn) - p.x * std::sin(turn)) / width;
            const float top = 1 - std::max(b, 0.55f * b + a);
            if (top <= 0) continue;
            const float tall = 0.35f + 0.45f * top;
            crystal = std::max(crystal, smooth(0, 0.10f, top));
            height = std::max(height, 0.45f + tall);
            light = std::max(light, 0.55f + 0.30f * top);
        }
    }
    // And dust of crystal, that shines here and there
    const Cells dust = findCell(x, y, 90, 401);
    const float dusty = smooth(0.02f, 0.30f, fractal(x, y, 4, 3, 83));
    if (random(dust.x, dust.y, 90, 403) < 0.25f * dusty) {
        const float size = 0.05f + 0.13f * random(dust.x, dust.y, 90, 405);
        crystal = std::max(crystal, 0.7f * (1 - smooth(0.4f * size, size, dust.distance)));
    }

    return {height, light, crystal};
}

int main(int argc, char **argv) {
    if (argc != 2) {
        std::cerr << "Uso: groundGenerator archivo.tga" << std::endl;
        return 1;
    }

    std::vector<Ground> ground(SIZE * SIZE);
    std::vector<std::thread> threads;
    const int amount = std::max(1u, std::thread::hardware_concurrency());
    for (int t = 0; t < amount; t++) threads.emplace_back([&, t] {
        for (int y = t; y < SIZE; y += amount) for (int x = 0; x < SIZE; x++) ground[y * SIZE + x] = getGround((x + 0.5f) / SIZE, (y + 0.5f) / SIZE);
    });
    for (std::thread &t : threads) t.join();

    auto toByte = [](float v) { return (char)(uint8_t)std::lround(255 * clamp01(v)); };
    auto height = [&](int x, int y) { return ground[(y + SIZE) % SIZE * SIZE + (x + SIZE) % SIZE].height; };

    // Without compression, with the first row at the top
    std::vector<char> tga = {0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, (char)(SIZE & 255), (char)(SIZE >> 8), (char)(SIZE & 255), (char)(SIZE >> 8), 32, 0x28};
    for (int y = 0; y < SIZE; y++) for (int x = 0; x < SIZE; x++) {
        // In the whole height of the image. 40 pixels is how much the highest rocks rise
        const float slopeX = 40 * (height(x - 1, y) - height(x + 1, y)) / 2, slopeY = 40 * (height(x, y - 1) - height(x, y + 1)) / 2;
        const float length = std::sqrt(slopeX * slopeX + slopeY * slopeY + 1);
        const Ground &g = ground[y * SIZE + x];
        for (float v : {g.light, 0.5f + 0.5f * slopeY / length, 0.5f + 0.5f * slopeX / length, g.crystal}) tga.push_back(toByte(v));
    }
    std::ofstream file(argv[1], std::ios::binary);
    file.write(tga.data(), tga.size());
    if (!file) {
        std::cerr << "Error: no se ha podido escribir " << argv[1] << std::endl;
        return 1;
    }
    return 0;
}
