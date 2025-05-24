#pragma once

struct Color {
float r, g, b;
Color(float r = 0, float g = 0, float b = 0) : r(r), g(g), b(b) {}


};

Color operator*(const Color& c, float f) {
    return Color(c.r * f, c.g * f, c.b * f);
}
Color operator*(float f, const Color& c) {
    return c * f;
}
Color operator*(const Color& c1, const Color& c2) {
    return Color(c1.r * c2.r, c1.g * c2.g, c1.b * c2.b);
}
Color operator+(const Color& a, const Color& b) {
    return Color(a.r + b.r, a.g + b.g, a.b + b.b);
}
