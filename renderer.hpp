#include "math.h"
#include "geometry.h"
#include "color.hpp"


class Renderer {
public:
std::vector<Sphere3df> objects;

Renderer(const std::vector<Sphere3df>& sceneObjects)
    : objects(sceneObjects) {}

Color trace(const Ray3df& ray) const {
    float closest = std::numeric_limits<float>::max();
    const Sphere3df* hitObject = nullptr;

    for (const Sphere3df& obj : objects) {
        float t = 0.0;
        if (obj.intersects( ray) && t < closest) {
            closest = t;
            hitObject = &obj;
        }
    }

    if (hitObject != nullptr) {
        return hitObject->color;
    }

    // Hintergrundfarbe (hellblau)
    return Color(0.5f, 0.7f, 1.0f);
}

};