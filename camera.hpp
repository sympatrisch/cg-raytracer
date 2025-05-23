#pragma once
#include "geometry.h"

class Camera {
public:
    Vector3df origin;
    Vector3df lowerLeftCorner;
    Vector3df horizontal;
    Vector3df vertical;
    Vector3df u, v, w;

    Camera(Vector3df lookFrom, Vector3df lookAt, Vector3df vUp, float vfov, float aspect);
    Ray3df generateRay(float u, float v) const;
};
