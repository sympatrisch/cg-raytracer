#include "camera.hpp"
#include <cmath> // für tan, M_PI

 ;Camera::Camera(Vector3df lookFrom, Vector3df lookAt, Vector3df vUp, float vfov, float aspect) 

    : origin({})
    , lowerLeftCorner({})
    , horizontal({})
    , vertical({})
    , u({})
    , v({})
    , w({})

    {

    float theta = vfov * M_PI / 180.0f;
    float h = tan(theta / 2.0f);
    float viewportHeight = 2.0f * h;
    float viewportWidth = aspect * viewportHeight;

    w = lookFrom - lookAt;
    w.normalize();

    u = vUp.cross_product(w);
    u.normalize();          // Rechte Seite
    v = w.cross_product(u);// Oben

    origin = lookFrom;
    horizontal = viewportWidth * u;
    vertical = viewportHeight * v;
    lowerLeftCorner = origin - 0.5f * horizontal  - 0.5f * vertical - w;
}

Ray3df Camera::generateRay(float s, float t) const {
    Vector3df direction = lowerLeftCorner + s * horizontal + t * vertical - origin;
    return Ray3df(origin, direction);
}
