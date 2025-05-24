


// Die folgenden Kommentare beschreiben Datenstrukturen und Funktionen
// Die Datenstrukturen und Funktionen die weiter hinten im Text beschrieben sind,
// hängen höchstens von den vorhergehenden Datenstrukturen ab, aber nicht umgekehrt.

// Ein "Bildschirm", der das Setzen eines Pixels kapselt
// Der Bildschirm hat eine Auflösung (Breite x Höhe)
// Kann zur Ausgabe einer PPM-Datei verwendet werden oder
// mit SDL2 implementiert werden.



// Eine "Kamera", die von einem Augenpunkt aus in eine Richtung senkrecht auf ein Rechteck (das Bild) zeigt.
// Für das Rechteck muss die Auflösung oder alternativ die Pixelbreite und -höhe bekannt sein.
// Für ein Pixel mit Bildkoordinate kann ein Sehstrahl erzeugt werden.



// Für die "Farbe" benötigt man nicht unbedingt eine eigene Datenstruktur.
// Sie kann als Vector3df implementiert werden mit Farbanteil von 0 bis 1.
// Vor Setzen eines Pixels auf eine bestimmte Farbe (z.B. 8-Bit-Farbtiefe),
// kann der Farbanteil mit 255 multipliziert  und der Nachkommaanteil verworfen werden.




// Das "Material" der Objektoberfläche mit ambienten, diffusem und reflektiven Farbanteil.



// Ein "Objekt", z.B. eine Kugel oder ein Dreieck, und dem zugehörigen Material der Oberfläche.
// Im Prinzip ein Wrapper-Objekt, das mindestens Material und geometrisches Objekt zusammenfasst.
// Kugel und Dreieck finden Sie in geometry.h/tcc


// verschiedene Materialdefinition, z.B. Mattes Schwarz, Mattes Rot, Reflektierendes Weiss, ...
// im wesentlichen Variablen, die mit Konstruktoraufrufen initialisiert werden.


// Die folgenden Werte zur konkreten Objekten, Lichtquellen und Funktionen, wie Lambertian-Shading
// oder die Suche nach einem Sehstrahl für das dem Augenpunkt am nächsten liegenden Objekte,
// können auch zusammen in eine Datenstruktur für die gesammte zu
// rendernde "Szene" zusammengefasst werden.

// Die Cornelbox aufgebaut aus den Objekten
// Am besten verwendet man hier einen std::vector< ... > von Objekten.

// Punktförmige "Lichtquellen" können einfach als Vector3df implementiert werden mit weisser Farbe,
// bei farbigen Lichtquellen müssen die entsprechenden Daten in Objekt zusammengefaßt werden
// Bei mehreren Lichtquellen können diese in einen std::vector gespeichert werden.

// Sie benötigen eine Implementierung von Lambertian-Shading, z.B. als Funktion
// Benötigte Werte können als Parameter übergeben werden, oder wenn diese Funktion eine Objektmethode eines
// Szene-Objekts ist, dann kann auf die Werte teilweise direkt zugegriffen werden.
// Bei mehreren Lichtquellen muss der resultierende diffuse Farbanteil durch die Anzahl Lichtquellen geteilt werden.

// Für einen Sehstrahl aus allen Objekte, dasjenige finden, das dem Augenpunkt am nächsten liegt.
// Am besten einen Zeiger auf das Objekt zurückgeben. Wenn dieser nullptr ist, dann gibt es kein sichtbares Objekt.


// Die rekursive raytracing-Methode. Am besten ab einer bestimmten Rekursionstiefe (z.B. als Parameter übergeben) abbrechen.
#include "math.h"
#include "geometry.h"
#include <iostream>
#include <vector>
#include <algorithm>
#include <vector>
#include <fstream>
#include <string>
#include <algorithm>


struct Light {
    Vector3df position;
    Color color;
    float intensity;

    Light(Vector3df pos, Color col, float i)
        : position(pos), color(col), intensity(i) {}
};




class Camera {
    Vector3df position = {0.0f, 0.0f, 0.0f};
    Vector3df direction = {0.0f, 0.0f, 0.0f};
    Vector3df up = {0.0f, 0.0f, 0.0f};
    float fov;
    int imageWidth, imageHeight;

public:
    Camera(Vector3df position, Vector3df direction, Vector3df up, float fov, int width, int height)
            : position(position), direction(direction), up(up), fov(fov), imageWidth(width), imageHeight(height) {}

    [[nodiscard]] Ray3df get_ray(int x, int y) const {
        // Ray durch Pixel (x, y) berechnen
        Vector3df screenCenter = position + direction;
        float aspectRatio = static_cast<float>(imageWidth) / imageHeight;
        float scale = tan(fov / 2);

        Vector3df right = direction.cross_product(up).normalized();
        Vector3df upCorrected = right.cross_product(direction).normalized();

        float pixelX = (2 * ((x + 0.5f) / imageWidth) - 1) * aspectRatio * scale;
        float pixelY = (1 - 2 * ((y + 0.5f) / imageHeight)) * scale;

        Vector3df pixelPos = screenCenter + pixelX * right + pixelY * upCorrected;
        Vector3df rayDir = (pixelPos - position).normalized();

        return Ray3df{position, rayDir};
    }
};


class Scene {
public:
    std::vector<Sphere3df> spheres;

    Scene(const std::vector<Sphere3df>& s) : spheres(s) {}

    bool intersect(const Ray3df& ray, Sphere3df& hitObject, float& closest_t) const {
        bool hit = false;
        closest_t = std::numeric_limits<float>::max();

        for (const auto& sphere : spheres) {
            Intersection_Context<float, 3> context;
            if (sphere.intersects(ray, context) && context.t < closest_t) {
                hit = true;
                closest_t = context.t;
                hitObject = sphere;
                if (hit) std::cout << "Hit at t = " << closest_t << std::endl;

            }
        }

        return hit;
    }
};

class Renderer {
public:
    Scene scene;
    Light light;

    Renderer(const Scene& s, const Light& l) : scene(s), light(l) {}

    Color trace(const Ray3df& ray) const {
        Sphere3df hitObject;
        float t;
        if (scene.intersect(ray, hitObject, t)) {
            Vector3df hitPoint = ray.origin + t *  ray.direction;
            Vector3df normal = (hitPoint - hitObject.getCenter()).normalized();
            Vector3df toLight = (light.position - hitPoint).normalized();
            Vector3df toView = (-1.0f * ray.direction).normalized();
            Vector3df halfVector = (toLight + toView).normalized();

            // Ambient
            Color ambient = 0.1f * hitObject.color;

            // Diffuse (Lambert)
            float diff = std::max(normal * toLight, 0.0f);
            Color diffuse = diff * hitObject.color * light.intensity;

            // Specular (Phong)
            float spec = pow(std::max(normal * halfVector, 0.0f), 32);
            Color specular = spec * light.color * light.intensity;

            return ambient + diffuse + specular;
        }

        // Hintergrundfarbe
        return Color(0.5f, 0.7f, 1.0f);
    }
};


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


int main() {
    std::vector<Sphere3df> spheres = {
        Sphere3df(Vector3df{0.0f, 0.0f, -1.0f}, 0.5f, Color(1.0f, 0.0f, 0.0f)), // Rot
        Sphere3df(Vector3df{1.0f, 0.0f, -2.0f}, 0.5f, Color(0.0f, 1.0f, 0.0f)), // Grün
        Sphere3df(Vector3df{-1.0f, 0.0f, -2.0f}, 0.5f, Color(0.0f, 0.0f, 1.0f)) // Blau
    };

    Scene scene(spheres);
    Light light(Vector3df{5.0f, 5.0f, 0.0f}, Color(1.0f, 1.0f, 1.0f), 1.0f);
    Renderer renderer(scene, light);


    int width = 400;
    int height = 200;
    Image image(width, height);

    Camera camera(
        Vector3df{0, 0, 0},      // Position der Kamera
        Vector3df{0, 0, -1},     // Blickrichtung
        Vector3df{0, 1, 0},      // "Oben"
        90.0f * M_PI / 180.0f,   // FOV in RADIANS!
        width,
        height
    );

    // ✅ Jetzt: nur einmal rendern – mit Rays!
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            Ray3df ray = camera.get_ray(x, y);
            Color col = renderer.trace(ray);
            image.setPixel(x, y, col);
        }
    }

    // ✅ Jetzt korrekt: nach dem Raytracing speichern
    image.savePPM("output.ppm");

    return 0;
}
