#ifndef IMAGE_H
#define IMAGE_H

#include <algorithm>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

/**
 * @brief Image with alpha, not premultiplied and from 0 to 1. The first row is the top one.
 */
struct Image {
    int width, height;
    std::vector<float> data;

    Image(int w, int h) : width(w), height(h), data(w * h * 4, 0.0f) {}

    float *at(int x, int y) { return &data[(y * width + x) * 4]; }

    // Put a color over the one of a pixel
    void blend(int x, int y, const float *rgb, float alpha) {
        if (x < 0 || y < 0 || x >= width || y >= height || alpha <= 0) return;
        float *p = at(x, y);
        const float total = alpha + p[3] * (1 - alpha);
        for (int i = 0; i < 3; i++) p[i] = (rgb[i] * alpha + p[i] * p[3] * (1 - alpha)) / total;
        p[3] = total;
    }

    // Average of each block of n x n pixels
    Image reduced(int n) {
        Image r(width / n, height / n);
        for (int y = 0; y < r.height; y++) for (int x = 0; x < r.width; x++) {
            float sum[4] = {0, 0, 0, 0};
            for (int j = 0; j < n; j++) for (int i = 0; i < n; i++) {
                const float *p = at(x * n + i, y * n + j);
                for (int c = 0; c < 3; c++) sum[c] += p[c] * p[3];
                sum[3] += p[3];
            }
            float *q = r.at(x, y);
            for (int c = 0; c < 3; c++) q[c] = sum[3] > 0 ? sum[c] / sum[3] : 0;
            q[3] = sum[3] / (n * n);
        }
        return r;
    }

    // RmlUi only loads TGA without compression
    void save(const std::string &path) {
        const unsigned char header[18] = {0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0,
            (unsigned char)(width & 255), (unsigned char)(width >> 8), (unsigned char)(height & 255), (unsigned char)(height >> 8), 32, 0x28};
        std::ofstream file(path, std::ios::binary);
        file.write((const char*)header, sizeof(header));
        for (std::size_t i = 0; i < data.size(); i += 4) {
            for (int c : {2, 1, 0, 3}) file.put((char)(unsigned char)(std::clamp(data[i + c], 0.0f, 1.0f) * 255 + 0.5f));
        }
        if (!file) {
            std::cerr << "No se puede escribir " << path << std::endl;
            exit(1);
        }
        std::cout << path << std::endl;
    }
};

#endif
