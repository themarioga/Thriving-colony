/* Draws some dry trees, without leaves, and their bark.
 *
 * Usage: treeGenerator folder
 *
 * They are in the units of the map, with the trunk in the origin. It goes on under the ground, because they
 * are in the slopes of the mountains.
 */
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <random>
#include <string>
#include <vector>

static const float PI = 3.14159265f;

struct Vector {
    float x, y, z;
    Vector operator+(Vector v) const { return {x + v.x, y + v.y, z + v.z}; }
    Vector operator*(float f) const { return {x * f, y * f, z * f}; }
};

static Vector normalize(Vector v) {
    return v * (1 / std::sqrt(v.x * v.x + v.y * v.y + v.z * v.z));
}

static Vector cross(Vector a, Vector b) {
    return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}

class Tree {
    public:
        Tree(uint32_t seed, float height, float lean): generator(seed) {
            const float radius = 0.055f * height;
            // Under the ground
            grow({0, -0.25f * height, 0}, normalize({lean, 1, 0.3f * lean}), 1.05f * height, radius, 0);
        }

        bool save(const std::string &folder, const std::string &name) const {
            std::ofstream file(folder + "/" + name + ".obj");
            file << "# extras/treeGenerator\nmtllib dry_tree.mtl\no " << name << "\n";
            for (const Vector &v : positions) file << "v " << v.x << " " << v.y << " " << v.z << "\n";
            for (const auto &uv : uvs) file << "vt " << uv.first << " " << uv.second << "\n";
            for (const Vector &v : normals) file << "vn " << v.x << " " << v.y << " " << v.z << "\n";
            file << "usemtl dry_tree\n";
            for (std::size_t i = 0; i < indices.size(); i += 3) {
                file << "f";
                for (int j = 0; j < 3; j++) file << " " << indices[i + j] << "/" << indices[i + j] << "/" << indices[i + j];
                file << "\n";
            }
            std::cout << name << ": " << indices.size() / 3 << " triangles" << std::endl;
            return (bool)file;
        }

    private:
        std::mt19937 generator;
        std::vector<Vector> positions, normals;
        std::vector< std::pair<float, float> > uvs;
        std::vector<int> indices;

        // The ones of the standard library are not the same everywhere
        float random(float from, float to) {
            return from + (to - from) * (generator() / 4294967296.0f);
        }

        void grow(Vector position, Vector direction, float length, float radius, int level) {
            static const int SIDES[] = {8, 5, 4, 3}, PARTS[] = {8, 5, 4, 2};
            static const int LEVELS = 4;
            const int sides = SIDES[level], parts = PARTS[level];
            const int first = positions.size() + 1;
            const float turn = random(0, 2 * PI);
            float along = 0, angle = random(0, 2 * PI);

            for (int part = 0; part <= parts; part++) {
                const float done = part / (float)parts;
                float width = radius * (1 - 0.85f * done);
                // The roots
                if (level == 0 && part <= 2) width *= part == 2 ? 1.15f : 1.6f;

                const Vector side = normalize(cross(direction, std::abs(direction.y) < 0.9f ? Vector{0, 1, 0} : Vector{1, 0, 0}));
                const Vector front = cross(direction, side);
                for (int i = 0; i <= sides; i++) {
                    const float a = turn + 2 * PI * i / sides;
                    const Vector normal = side * std::cos(a) + front * std::sin(a);
                    // Nothing is completely round
                    const float bump = level == 0 ? 1 + 0.16f * std::sin(3 * a + 2 * done) : 1;
                    positions.push_back(position + normal * (width * bump));
                    normals.push_back(normal);
                    uvs.push_back({i / (float)sides * (level == 0 ? 2 : 1), along / 110});
                }
                if (part == parts) break;
                for (int i = 0; i < sides; i++) {
                    const int a = first + part * (sides + 1) + i, b = a + sides + 1;
                    for (int index : {a, a + 1, b, a + 1, b + 1, b}) indices.push_back(index);
                }

                // The branches, each one towards another side
                const bool branches = level + 1 < LEVELS && done >= (level == 0 ? 0.49f : 0.3f);
                for (int i = 0; branches && i < (level == 0 ? 2 : 1); i++) {
                    angle += 2.4f + random(-0.4f, 0.4f);
                    const float open = random(0.6f, 1.05f);
                    const Vector out = side * std::cos(angle) + front * std::sin(angle);
                    const Vector way = normalize(direction * std::cos(open) + out * std::sin(open));
                    grow(position, way, length * random(0.38f, 0.58f) * (1.15f - 0.5f * done), width * 0.62f, level + 1);
                }

                // Twisted, and the branches look for the light
                const float twist = level == 0 ? 0.13f : 0.28f;
                direction = normalize(direction + Vector{random(-twist, twist), level == 0 ? 0.0f : random(0, 0.22f), random(-twist, twist)});
                position = position + direction * (length / parts);
                along += length / parts;
            }
        }
};

static bool saveBark(const std::string &path) {
    static const int WIDTH = 128, HEIGHT = 256;
    std::mt19937 generator(7);
    std::vector<float> noise(WIDTH * HEIGHT);
    for (float &v : noise) v = generator() / 4294967296.0f;
    // It is repeated without seams
    auto smooth = [&](float x, float y, int stepX, int stepY) {
        x /= stepX;
        y /= stepY;
        const int cellX = std::floor(x), cellY = std::floor(y);
        const float fx = x - cellX, fy = y - cellY;
        auto value = [&](int i, int j) {
            return noise[((cellY + j + HEIGHT) % (HEIGHT / stepY)) * WIDTH + (cellX + i + WIDTH) % (WIDTH / stepX)];
        };
        const float u = fx * fx * (3 - 2 * fx), v = fy * fy * (3 - 2 * fy);
        return (value(0, 0) * (1 - u) + value(1, 0) * u) * (1 - v) + (value(0, 1) * (1 - u) + value(1, 1) * u) * v;
    };

    std::vector<char> tga = {0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, (char)WIDTH, 0, 0, 1, 24, 0x20};
    for (int y = 0; y < HEIGHT; y++) for (int x = 0; x < WIDTH; x++) {
        // Long and thin, in the direction of the trunk
        const float grooves = 0.6f * smooth(x, y, 8, 64) + 0.4f * smooth(x, y, 4, 32);
        const float light = 0.45f + 0.75f * grooves + 0.18f * (smooth(x, y, 2, 4) - 0.5f) - 0.5f * std::max(0.0f, 0.38f - grooves) / 0.38f;
        for (float color : {0.44f, 0.50f, 0.56f}) tga.push_back((char)(uint8_t)(255 * std::max(0.0f, std::min(1.0f, color * light))));
    }
    std::ofstream file(path, std::ios::binary);
    file.write(tga.data(), tga.size());
    return (bool)file;
}

int main(int argc, char **argv) {
    if (argc != 2) {
        std::cerr << "Uso: treeGenerator carpeta" << std::endl;
        return 1;
    }
    const std::string folder = argv[1];

    bool saved = Tree(3, 420, 0.06f).save(folder, "dry_tree_1");
    saved = Tree(11, 330, 0.30f).save(folder, "dry_tree_2") && saved;
    saved = Tree(29, 500, -0.12f).save(folder, "dry_tree_3") && saved;
    saved = saveBark(folder + "/dry_tree_bark.tga") && saved;

    std::ofstream material(folder + "/dry_tree.mtl");
    material << "# extras/treeGenerator\nnewmtl dry_tree\nNs 10\nKa 1 1 1\nKd 1 1 1\nKs 0 0 0\nd 1\nillum 1\n\nmap_Kd dry_tree_bark.tga\n";
    if (!saved || !material) {
        std::cerr << "Error: no se ha podido escribir en " << folder << std::endl;
        return 1;
    }
    return 0;
}
