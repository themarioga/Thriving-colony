#include "symbols.h"

#include <cmath>
#include <map>
#include <random>

struct Point { float x, y; };

// Line, or polygon if it has fill. The symbols are drawn in a square of 24x24
struct Shape {
    std::vector<Point> points;
    bool closed;
    float fill;
};

static std::vector<Point> arc(float cx, float cy, float rx, float ry, float from, float to) {
    std::vector<Point> points;
    for (int i = 0; i <= 32; i++) {
        const float a = (from + (to - from) * i / 32) * M_PI / 180;
        points.push_back({cx + rx * std::cos(a), cy + ry * std::sin(a)});
    }
    return points;
}

static const std::map<std::string, std::vector<Shape>> SYMBOLS = {
    {"metal", {{{{6, 8}, {18, 8}, {22, 17}, {2, 17}}, true, 0.65f}, {{{6, 8}, {8, 12}, {16, 12}, {18, 8}}, false, 0}}},
    {"crystal", {{{{12, 2}, {17, 8}, {12, 22}, {7, 8}}, true, 0.45f}, {{{7, 8}, {17, 8}}, false, 0}, {{{12, 2}, {12, 22}}, false, 0}}},
    {"people", {{{{3, 11}, {12, 3}, {21, 11}, {21, 21}, {3, 21}}, true, 0}, {{{9, 21}, {9, 14}, {15, 14}, {15, 21}}, false, 0}}},
    {"citizens", {{arc(12, 7, 4, 4, 0, 360), true, 0}, {arc(12, 21, 8, 8, 180, 360), false, 0}}},
    {"warriors", {{{{20, 3}, {19, 8}, {9, 18}, {6, 15}, {16, 5}}, true, 0}, {{{4, 14}, {10, 20}}, false, 0}, {{{7, 17}, {3, 21}}, false, 0}}},
    {"happiness", {{arc(12, 12, 9, 9, 0, 360), true, 0}, {arc(12, 13, 4.5f, 3.5f, 20, 160), false, 0}, {{{9, 9}, {9, 9.5f}}, false, 0}, {{{15, 9}, {15, 9.5f}}, false, 0}}},
    {"expand", {{{{9, 9}, {15, 9}, {15, 15}, {9, 15}}, true, 0}, {{{12, 6}, {12, 2}}, false, 0}, {{{10, 4}, {12, 2}, {14, 4}}, false, 0},
        {{{12, 18}, {12, 22}}, false, 0}, {{{10, 20}, {12, 22}, {14, 20}}, false, 0}, {{{6, 12}, {2, 12}}, false, 0}, {{{4, 10}, {2, 12}, {4, 14}}, false, 0},
        {{{18, 12}, {22, 12}}, false, 0}, {{{20, 10}, {22, 12}, {20, 14}}, false, 0}}},
    {"down", {{{{5, 8.5f}, {12, 15.5f}, {19, 8.5f}}, false, 0}}},
    {"up", {{{{5, 15.5f}, {12, 8.5f}, {19, 15.5f}}, false, 0}}},
    {"close", {{{{6, 6}, {18, 18}}, false, 0}, {{{18, 6}, {6, 18}}, false, 0}}},
    {"bow", {{arc(6, 12, 11, 9.5f, -90, 90), false, 0}, {{{6, 2.5f}, {6, 21.5f}}, false, 0}, {{{3, 12}, {21, 12}}, false, 0}, {{{18, 9}, {21, 12}, {18, 15}}, false, 0}}},
};

static float distance(Point p, Point a, Point b) {
    const float dx = b.x - a.x, dy = b.y - a.y, length = dx * dx + dy * dy;
    const float t = length > 0 ? std::clamp(((p.x - a.x) * dx + (p.y - a.y) * dy) / length, 0.0f, 1.0f) : 0;
    return std::hypot(p.x - a.x - t * dx, p.y - a.y - t * dy);
}

static bool inside(Point p, const std::vector<Point> &polygon) {
    bool in = false;
    for (std::size_t i = 0, j = polygon.size() - 1; i < polygon.size(); j = i++) {
        const Point &a = polygon[i], &b = polygon[j];
        if ((a.y > p.y) != (b.y > p.y) && p.x < (b.x - a.x) * (p.y - a.y) / (b.y - a.y) + a.x) in = !in;
    }
    return in;
}

void drawSymbol(Image &image, const std::string &name, float left, float top, float side) {
    const float white[3] = {1, 1, 1}, scale = 24 / side;
    for (int y = std::max(0, (int)top); y < std::min(image.height, (int)std::ceil(top + side)); y++) {
        for (int x = std::max(0, (int)left); x < std::min(image.width, (int)std::ceil(left + side)); x++) {
            const Point p = {(x + 0.5f - left) * scale, (y + 0.5f - top) * scale};
            float alpha = 0;
            for (const Shape &shape : SYMBOLS.at(name)) {
                if (shape.fill > 0 && inside(p, shape.points)) alpha = std::max(alpha, shape.fill);
                const std::size_t count = shape.points.size();
                for (std::size_t i = 0; i + (shape.closed ? 0 : 1) < count; i++) {
                    const float d = distance(p, shape.points[i], shape.points[(i + 1) % count]);
                    alpha = std::max(alpha, std::clamp((1 - d) / scale + 0.5f, 0.0f, 1.0f));
                }
            }
            image.blend(x, y, white, alpha);
        }
    }
}

struct Frame {
    // In pixels, for a side of size
    int size;
    float corner, border;
    float top[3], bottom[3], metal[3];
    // Light next to the border. Its strength is 0 if there is not any
    float glow[3], strength;
};

/* The corners are not stretched, and the sides are. So the metal only changes across the side, never
   along it, and the color of the stone only changes in the part of the middle */
static void createFrame(const std::string &path, const Frame &f) {
    // Light of each side: top, left, right, bottom and the four corners
    static const float LIGHT[8] = {1.25f, 0.95f, 0.8f, 0.55f, 1.35f, 1.1f, 0.72f, 0.6f};
    Image image(f.size, f.size);
    for (int j = 0; j < f.size; j++) for (int i = 0; i < f.size; i++) {
        const float x = i + 0.5f, y = j + 0.5f, X = f.size - x, Y = f.size - y, r = std::sqrt(2.0f);
        const float sides[8] = {y, x, X, Y, (x + y - f.corner) / r, (X + y - f.corner) / r, (x + Y - f.corner) / r, (X + Y - f.corner) / r};
        const int side = std::min_element(sides, sides + 8) - sides;
        const float d = sides[side];
        float *p = image.at(i, j);
        p[3] = std::clamp(d + 0.5f, 0.0f, 1.0f);
        if (d < f.border) {
            const float t = d / f.border;
            const float edge = t < 0.18f ? 1.12f : t < 0.62f ? 1.0f : t < 0.9f ? 0.62f : 0.3f;
            const float brushed = 1 + 0.05f * std::sin(d * 2.6f);
            for (int c = 0; c < 3; c++) p[c] = f.metal[c] / 255 * LIGHT[side] * edge * brushed;
        } else {
            const float slice = f.size * 0.375f, t = std::clamp((y - slice) / (f.size - 2 * slice), 0.0f, 1.0f);
            const float shadow = 1 - 0.55f * std::max(0.0f, 1 - (d - f.border) / 14);
            const float near = std::max(0.0f, 1 - (d - f.border) / 18), light = near * near * f.strength;
            for (int c = 0; c < 3; c++) {
                const float stone = (f.top[c] + (f.bottom[c] - f.top[c]) * t) * shadow;
                p[c] = (stone + (f.glow[c] - stone) * light) / 255;
            }
        }
    }
    image.save(path);
}

static void createGrain(const std::string &path) {
    std::mt19937 random(2);
    std::uniform_real_distribution<float> number(0, 1);
    Image image(256, 256);
    for (int y = 0; y < image.height; y++) for (int x = 0; x < image.width; x++) {
        const float n = number(random) * 2 - 1;
        const float color[3] = {n > 0 ? 1.0f : 0.0f, n > 0 ? 1.0f : 0.0f, n > 0 ? 1.0f : 0.0f};
        image.blend(x, y, color, std::abs(n) * (n > 0 ? 0.025f : 0.2f));
        if (number(random) < 0.012f) image.blend(x, y, color, n > 0 ? 0.03f + 0.12f * number(random) : 0);
    }
    image.save(path);
}

static void createCrystals(const std::string &path) {
    const int s = 8;
    Image image(300 * s / 2, 132 * s / 2);
    auto polygon = [&](const std::vector<Point> &points, float r, float g, float b) {
        const float color[3] = {r / 255, g / 255, b / 255};
        for (int y = 0; y < image.height; y++) for (int x = 0; x < image.width; x++) {
            if (inside({(x + 0.5f) * 2 / s, (y + 0.5f) * 2 / s}, points)) image.blend(x, y, color, 1);
        }
    };
    // Center, height and width, from the ones of the back to the one of the front
    static const float CRYSTALS[][3] = {{56, 68, 48}, {244, 68, 48}, {100, 96, 56}, {200, 96, 56}, {150, 128, 72}};
    for (const auto &[x, h, w] : CRYSTALS) {
        const float t = 132 - h, m = t + h * 0.3f, a = x - w / 2, b = x + w / 2;
        polygon({{x, t - 3}, {b + 2, m - 1}, {b - 6, 132}, {a + 6, 132}, {a - 2, m - 1}}, 10, 59, 72);
        polygon({{x, t}, {b, m}, {b - 8, 132}, {a + 8, 132}, {a, m}}, 15, 127, 144);
        polygon({{x, t}, {x - w * 0.16f, m + 8}, {x, 132}, {a + 8, 132}, {a, m}}, 63, 223, 230);
        polygon({{x, t}, {x - w * 0.16f, m + 8}, {x + w * 0.22f, m + 6}}, 189, 251, 251);
    }
    image.reduced(s / 2).save(path);
}

void createCommonImages(const std::string &folder) {
    createFrame(folder + "/panel.tga", {128, 44, 12, {24, 26, 26}, {24, 26, 26}, {140, 143, 143}, {}, 0});
    createFrame(folder + "/button.tga", {64, 24, 6, {58, 63, 64}, {30, 34, 35}, {128, 132, 132}, {}, 0});
    createFrame(folder + "/button-on.tga", {64, 24, 6, {24, 116, 124}, {16, 84, 90}, {150, 205, 208}, {70, 235, 240}, 0.75f});
    createFrame(folder + "/button-play.tga", {64, 24, 6, {158, 112, 26}, {112, 74, 14}, {226, 204, 150}, {255, 205, 90}, 0.6f});
    createFrame(folder + "/button-play-on.tga", {64, 24, 6, {196, 142, 38}, {146, 100, 22}, {250, 232, 184}, {255, 220, 120}, 0.9f});
    createFrame(folder + "/slot.tga", {64, 22, 5, {40, 46, 47}, {16, 18, 18}, {112, 116, 116}, {}, 0});
    createFrame(folder + "/slot-on.tga", {64, 22, 5, {20, 74, 80}, {14, 60, 66}, {130, 215, 220}, {60, 225, 232}, 0.75f});
    createGrain(folder + "/grain.tga");
    createCrystals(folder + "/crystals.tga");
    for (const auto &symbol : SYMBOLS) {
        if (symbol.first == "bow") continue;
        Image image(256, 256);
        drawSymbol(image, symbol.first, 0, 0, 256);
        image.reduced(4).save(folder + "/" + symbol.first + ".tga");
    }
}
