#include <vector>
#include <fstream>
#include <string>
#include <algorithm>
#include "color.hpp"

class Image {
private:
int width, height;
std::vector<Color> pixels;

// Helfer zum Clampen (0–255)
static int toByte(float value) {
    return static_cast<int>(256 * std::clamp(value, 0.0f, 0.999f));
}

public:
Image(int w, int h) : width(w), height(h), pixels(w * h) {}

void setPixel(int x, int y, const Color& c) {
    if (x < 0 || x >= width || y < 0 || y >= height) return;
    pixels[y * width + x] = c;
}

void savePPM(const std::string& filename) const {
    std::ofstream out(filename);
    out << "P3\n" << width << ' ' << height << "\n255\n";
    for (int y = height - 1; y >= 0; --y) {
        for (int x = 0; x < width; ++x) {
            const Color& c = pixels[y * width + x];
            out << toByte(c.r) << ' ' << toByte(c.g) << ' ' << toByte(c.b) << '\n';
        }
    }
    out.close();
}

};