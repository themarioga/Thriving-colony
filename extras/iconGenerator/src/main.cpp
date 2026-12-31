#define STB_IMAGE_IMPLEMENTATION
#include <stb_image/stb_image.h>
#include <json/json.hpp>

#include <array>
#include <cmath>
#include <filesystem>
#include <map>
#include <sstream>

#include "image.h"
#include "symbols.h"

using json = nlohmann::json;

// Side of the icons, and pixels that are averaged in each one of theirs
#define SIZE 128
#define SAMPLES 4

struct Vec { float x, y, z; };
static Vec operator + (Vec a, Vec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
static Vec operator - (Vec a, Vec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
static Vec operator * (Vec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
static float dot(Vec a, Vec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static Vec cross(Vec a, Vec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
static Vec normal(Vec a) { const float l = std::sqrt(dot(a, a)); return l > 0 ? a * (1 / l) : a; }

struct Texture {
    int width = 0, height = 0;
    unsigned char *data = nullptr;

    void load(const std::string &path) {
        int channels;
        data = stbi_load(path.c_str(), &width, &height, &channels, 3);
    }
    Vec at(float u, float v) const {
        if (data == nullptr) return {1, 1, 1};
        u -= std::floor(u);
        v -= std::floor(v);
        const int x = std::min(width - 1, (int)(u * width)), y = std::min(height - 1, (int)((1 - v) * height));
        const unsigned char *p = data + 3 * (y * width + x);
        return {p[0] / 255.0f, p[1] / 255.0f, p[2] / 255.0f};
    }
};

struct Vertex { Vec position, normal; float u, v; };
struct Triangle { std::array<Vertex, 3> vertices; int material; };
struct Material { Texture color, occlusion; };
struct Model { std::vector<Triangle> triangles; std::vector<Material> materials; };

static json readJSON(const std::string &path) {
    std::ifstream file(path);
    if (!file) {
        std::cerr << "No se puede abrir " << path << std::endl;
        exit(1);
    }
    return json::parse(file);
}

// The textures are in textureFolder, with the name of the material
static Model loadModel(const std::string &path, const std::string &textureFolder) {
    std::ifstream file(path);
    if (!file) {
        std::cerr << "No se puede abrir " << path << std::endl;
        exit(1);
    }

    Model model;
    std::vector<Vec> positions, normals;
    std::vector<std::array<float, 2>> coordinates;
    std::map<std::string, int> materials;
    int material = 0;
    std::string line;
    while (std::getline(file, line)) {
        std::istringstream words(line);
        std::string type;
        words >> type;
        if (type == "v" || type == "vn") {
            Vec v;
            words >> v.x >> v.y >> v.z;
            (type == "v" ? positions : normals).push_back(v);
        } else if (type == "vt") {
            float u, v;
            words >> u >> v;
            coordinates.push_back({u, v});
        } else if (type == "usemtl") {
            std::string name;
            words >> name;
            if (!materials.count(name)) {
                materials[name] = model.materials.size();
                model.materials.emplace_back();
                model.materials.back().color.load(textureFolder + name + "_Base_Color.bmp");
                model.materials.back().occlusion.load(textureFolder + name + "_Mixed_AO.bmp");
                if (model.materials.back().color.data == nullptr) std::cerr << "Sin textura: " << name << std::endl;
            }
            material = materials[name];
        } else if (type == "f") {
            std::vector<Vertex> face;
            std::string word;
            while (words >> word) {
                int index[3] = {0, 0, 0};
                std::istringstream parts(word);
                std::string part;
                for (int i = 0; i < 3 && std::getline(parts, part, '/'); i++) index[i] = part.empty() ? 0 : std::stoi(part);
                Vertex v = {positions.at(index[0] - 1), {0, 0, 0}, 0, 0};
                if (index[1] > 0) { v.u = coordinates.at(index[1] - 1)[0]; v.v = coordinates.at(index[1] - 1)[1]; }
                if (index[2] > 0) v.normal = normals.at(index[2] - 1);
                face.push_back(v);
            }
            for (std::size_t i = 2; i < face.size(); i++) {
                Triangle t = {{face[0], face[i - 1], face[i]}, material};
                const Vec flat = normal(cross(t.vertices[1].position - t.vertices[0].position, t.vertices[2].position - t.vertices[0].position));
                for (Vertex &v : t.vertices) if (dot(v.normal, v.normal) < 0.1f) v.normal = flat;
                model.triangles.push_back(t);
            }
        }
    }
    if (model.materials.empty()) model.materials.emplace_back();
    return model;
}

// Seen from above, without perspective and as big as it fits
static Image drawModel(const Model &model, float rotation) {
    const Vec forward = normal({0, -0.62f, -1}), right = normal(cross(forward, {0, 1, 0})), up = cross(right, forward);
    const Vec light = normal({-0.5f, 0.95f, 0.55f});
    const float c = std::cos(rotation), s = std::sin(rotation);
    auto rotate = [&](Vec v) { return Vec{v.x * c + v.z * s, v.y, -v.x * s + v.z * c}; };

    float left = 1e9f, rightmost = -1e9f, bottom = 1e9f, top = -1e9f;
    for (const Triangle &t : model.triangles) for (const Vertex &v : t.vertices) {
        const Vec p = rotate(v.position);
        left = std::min(left, dot(p, right));
        rightmost = std::max(rightmost, dot(p, right));
        bottom = std::min(bottom, dot(p, up));
        top = std::max(top, dot(p, up));
    }

    Image image(SIZE * SAMPLES, SIZE * SAMPLES);
    std::vector<float> depth(image.width * image.height, 1e9f);
    const float scale = image.width * 0.94f / std::max(rightmost - left, top - bottom);
    for (const Triangle &t : model.triangles) {
        Vec p[3], n[3];
        for (int i = 0; i < 3; i++) {
            const Vec q = rotate(t.vertices[i].position);
            p[i] = {image.width / 2 + (dot(q, right) - (left + rightmost) / 2) * scale, image.height / 2 - (dot(q, up) - (bottom + top) / 2) * scale, dot(q, forward)};
            n[i] = rotate(t.vertices[i].normal);
        }
        const float area = (p[1].x - p[0].x) * (p[2].y - p[0].y) - (p[2].x - p[0].x) * (p[1].y - p[0].y);
        if (std::abs(area) < 1e-6f) continue;

        const int x0 = std::max(0.0f, std::floor(std::min({p[0].x, p[1].x, p[2].x}))), x1 = std::min(image.width - 1.0f, std::ceil(std::max({p[0].x, p[1].x, p[2].x})));
        const int y0 = std::max(0.0f, std::floor(std::min({p[0].y, p[1].y, p[2].y}))), y1 = std::min(image.height - 1.0f, std::ceil(std::max({p[0].y, p[1].y, p[2].y})));
        for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) {
            const float X = x + 0.5f - p[0].x, Y = y + 0.5f - p[0].y;
            const float b = (X * (p[2].y - p[0].y) - (p[2].x - p[0].x) * Y) / area;
            const float g = ((p[1].x - p[0].x) * Y - X * (p[1].y - p[0].y)) / area;
            const float a = 1 - b - g;
            if (a < 0 || b < 0 || g < 0) continue;
            const float z = a * p[0].z + b * p[1].z + g * p[2].z;
            float &nearest = depth[y * image.width + x];
            if (z >= nearest) continue;
            nearest = z;

            const auto &v = t.vertices;
            const float tu = a * v[0].u + b * v[1].u + g * v[2].u, tv = a * v[0].v + b * v[1].v + g * v[2].v;
            Vec N = normal(n[0] * a + n[1] * b + n[2] * g);
            if (dot(N, forward) > 0) N = N * -1;
            const Vec color = model.materials[t.material].color.at(tu, tv);
            const float shade = (0.42f + 0.2f * N.y + 0.62f * std::max(0.0f, dot(N, light))) * (0.45f + 0.55f * model.materials[t.material].occlusion.at(tu, tv).x);
            float *pixel = image.at(x, y);
            pixel[0] = std::min(1.0f, color.x * shade);
            pixel[1] = std::min(1.0f, color.y * shade);
            pixel[2] = std::min(1.0f, color.z * shade);
            pixel[3] = 1;
        }
    }
    return image;
}

// Symbol in a corner, for the units that share their model
static void addMark(Image &image, const std::string &symbol) {
    const float radius = image.width * 0.18f, center = image.width - radius;
    const float dark[3] = {0.05f, 0.09f, 0.1f}, light[3] = {0.37f, 0.92f, 0.94f};
    for (int y = 0; y < image.height; y++) for (int x = 0; x < image.width; x++) {
        const float d = std::hypot(x + 0.5f - center, y + 0.5f - center);
        if (d < radius) image.blend(x, y, d < radius * 0.9f ? dark : light, 1);
    }
    drawSymbol(image, symbol, center - radius * 0.65f, center - radius * 0.65f, radius * 1.3f);
}

static void createEmblem(const std::string &race, const std::string &path) {
    std::string name = race;
    name[0] = std::tolower(name[0]);
    Texture flag;
    flag.load("media/models/" + race + "/Flags/" + name + "_flag_Base_Color.bmp");
    if (flag.data == nullptr) {
        std::cerr << "Sin bandera: " << race << std::endl;
        exit(1);
    }
    // Where the emblem is in the texture, that is the same for all the races
    const float left = 0.083f, top = 0.535f, side = 0.352f;
    Image image(64 * SAMPLES, 64 * SAMPLES);
    for (int y = 0; y < image.height; y++) for (int x = 0; x < image.width; x++) {
        const float u = (x + 0.5f) / image.width, v = (y + 0.5f) / image.height;
        if (std::min({u + v, 1 - u + v, u + 1 - v, 2 - u - v}) < 0.25f) continue;
        const Vec color = flag.at(left + u * side, 1 - (top + v * side));
        float *p = image.at(x, y);
        p[0] = color.x; p[1] = color.y; p[2] = color.z; p[3] = 1;
    }
    image.reduced(SAMPLES).save(path);
}

// The buildings of Kaonov are almost black, as the boxes where their icons are shown
static void lighten(Image &image) {
    const float WANTED = 0.33f;
    float sum = 0, count = 0;
    for (std::size_t i = 0; i < image.data.size(); i += 4) {
        const float *p = &image.data[i];
        sum += (0.21f * p[0] + 0.72f * p[1] + 0.07f * p[2]) * p[3];
        count += p[3];
    }
    if (count == 0 || sum / count >= WANTED) return;
    const float exponent = std::max(0.55f, std::log(WANTED) / std::log(sum / count));
    for (std::size_t i = 0; i < image.data.size(); i++) if (i % 4 != 3) image.data[i] = std::pow(image.data[i], exponent);
}

// Also in grey, for what can not be paid: 14 filters of RmlUi double the time of a frame
static void saveIcon(Image &big, const std::string &path) {
    Image icon = big.reduced(SAMPLES);
    icon.save(path + ".tga");
    for (std::size_t i = 0; i < icon.data.size(); i += 4) {
        float *p = &icon.data[i];
        p[0] = p[1] = p[2] = (0.21f * p[0] + 0.72f * p[1] + 0.07f * p[2]) * 0.55f;
    }
    icon.save(path + "-off.tga");
}

static void createRace(const std::string &race, const std::string &folder) {
    std::filesystem::create_directories(folder);
    createEmblem(race, folder + "/emblem.tga");

    const json buildings = readJSON("media/gameConfig/BuildingData/" + race + "Buildings.json")["Buildings"];
    for (const json &building : buildings) {
        const std::string path = building["modelPath"];
        Image image = drawModel(loadModel(path, path.substr(0, path.rfind('/') + 1)), 0.6f);
        lighten(image);
        saveIcon(image, folder + "/" + building["buildingName"].get<std::string>());
    }

    const json units = readJSON("media/gameConfig/UnitData/" + race + "Units.json")["Units"];
    std::map<std::string, int> uses;
    for (const json &unit : units) uses[unit["troopModelPath"]]++;
    for (const json &unit : units) {
        const std::string name = unit["unitName"], path = unit["troopModelPath"], root = path.substr(0, path.rfind('/') + 1);
        // First frame of its first animation, that is idle for all of them
        const json animation = readJSON(path)["animations"][0];
        Image image = drawModel(loadModel(root + animation["name"].get<std::string>() + "/" + animation["objects"][0].get<std::string>(), root), -0.78f);
        lighten(image);
        if (uses[path] > 1) addMark(image, name.back() == 'R' ? "bow" : "warriors");
        saveIcon(image, folder + "/" + name);
    }
}

int main(int argc, char **argv) {
    const std::string folder = argc > 1 ? argv[1] : "media/ui/images";
    std::filesystem::create_directories(folder);
    createCommonImages(folder);
    for (const char *race : {"Drorania", "Kaonov"}) createRace(race, folder + "/" + race);
    return 0;
}
