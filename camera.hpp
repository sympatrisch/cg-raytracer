#include "math.h"
#include "geometry.h"

class Camera {
    public:
        Vector3df origin;      // Kameraposition
        Vector3df lowerLeftCorner; // untere linke Ecke des Bildfensters
        Vector3df horizontal;  // horizontaler Vektor über das Bildfenster
        Vector3df vertical;    // vertikaler Vektor über das Bildfenster
        Vector3df u, v, w;     // Orthonormales Basissystem (Rechts, Oben, Blickrichtung)
    
        Camera(Vector3df lookFrom, Vector3df lookAt, Vector3df vUp, float vfov, float aspect);
        Ray3df generateRay(float u, float v) const;
    };