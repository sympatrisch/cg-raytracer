#pragma once

struct Color {
    float r, g, b;

    explicit Color(float r = 0, float g = 0, float b = 0) : r(r), g(g), b(b) {
    }
};

inline Color operator*(const Color &c, float f) {
    return Color(c.r * f, c.g * f, c.b * f);
}

inline Color operator*(float f, const Color &c) {
    return c * f;
}

inline Color operator*(const Color &c1, const Color &c2) {
    return Color(c1.r * c2.r, c1.g * c2.g, c1.b * c2.b);
}

inline Color operator+(const Color &a, const Color &b) {
    return Color(a.r + b.r, a.g + b.g, a.b + b.b);
}
