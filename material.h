#ifndef MATERIAL_H
#define MATERIAL_H
#include "color.hpp"


struct Material {
    Color ambient;
    Color diffuse;
    Color reflectivity;

    Material(Color a, Color d, Color r)
        : ambient(a), diffuse(d), reflectivity(r) {
    }
};

inline Material default_material() {
    return {
        Color(0.1f, 0.1f, 0.1f),
        Color(0.7f, 0.7f, 0.7f),
        Color(0.05f, 0.05f, 0.05f)
    };
}

inline Material shinyMaterial() {
    return {
        Color(0.1f, 0.1f, 0.1f), // ambient
        Color(0.7f, 0.7f, 0.7f), // diffuse
        Color(0.9f, 0.9f, 0.9f) // reflectivity hoch für Spiegelung
    };
};


#endif //MATERIAL_H
