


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
#include <fstream>
#include <string>


struct Light {
    Vector3df position;
    Color color;
    float intensity;

    Light(const Vector3df pos, const Color col, const float i)
        : position(pos), color(col), intensity(i) {}
};




class Camera {
    Vector3df position = {0.0f, 0.0f, 0.0f};
    Vector3df direction = {0.0f, 0.0f, 0.0f};
    Vector3df up = {0.0f, 0.0f, 0.0f};
    float fov;
    int imageWidth, imageHeight;

public:
    Camera(const Vector3df position, const Vector3df direction, const Vector3df up, float fov, int width, int height)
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
            }
        }

        return hit;
    }
};

class Renderer {
public:
    Scene scene;
    Light light;
    int maxDepth = 6;

    Renderer(const Scene& s, const Light& l) : scene(s), light(l) {}

    Color trace(const Ray3df& ray, int depth = 0) const {
        if (depth > maxDepth) {
            return Color(0, 0, 0); // Abbruch: zu tiefe Rekursion
        }

        Sphere3df hitObject;
        float t;
        if (scene.intersect(ray, hitObject, t)) {                                   // Ein Objekt getroffen
            Vector3df hitPoint = ray.origin + t * ray.direction;                    //Berechne den exakten Punkt auf dem Objekt, wo der Strahl auftrifft
            Vector3df normal = (hitPoint - hitObject.getCenter()).normalized();     //Berechne den Oberflächennormalenvektor am Treffpunkt
            Vector3df toLight = (light.position - hitPoint).normalized();           //Richtung vom Trefferpunkt zur Lichtquelle
            Vector3df toView = (-1.0f * ray.direction).normalized();                //Richtung zur Kamera (also entgegengesetzt zur Strahlrichtung)
            Vector3df halfVector = (toLight + toView).normalized();                 //Mittelwert von Licht- und Blickrichtung

            Material mat = hitObject.getMaterial(); //Materialienigenschaften des getroffenen Objekts abfragen

            // Ambient
            Color ambient = mat.ambient * hitObject.color;

            // Schatten prüfen
            Vector3df scaledNormal = normal;
            scaledNormal.operator*=(0.001f);
            Vector3df offsetPoint = hitPoint;
            offsetPoint.operator+=(scaledNormal);
            Ray3df shadowRay(offsetPoint, toLight); //Baue einen Schattenstrahl zur Lichtquelle
            Sphere3df blocker;
            float tShadow;


            Vector3df test = light.position; //Bestimme die Distanz zur Lichtquelle
            test.operator-=(offsetPoint);
            float lightDistance = test.length();
            if (scene.intersect(shadowRay, blocker, tShadow) && tShadow < lightDistance) {
                // Im Schatten: nur Ambient + Reflektion, keine direkte Beleuchtung

                Vector3df reflectDir = ray.direction - 2 * (ray.direction * normal) * normal; //Berechne reflektierten Strahl (spiegelnd)
                Ray3df reflectRay(offsetPoint, reflectDir.normalized());
                Color reflectedColor = trace(reflectRay, depth + 1); //Verfolge reflektierten Strahl (rekursiver Aufruf)

                Color reflectWeight(
                    1.0f - mat.reflectivity.r,
                    1.0f - mat.reflectivity.g,
                    1.0f - mat.reflectivity.b
                );

                return ambient * reflectWeight + reflectedColor * mat.reflectivity;
            }

            // Diffuse (Lambert)
            float diff = std::max(normal * toLight, 0.1f);
            Color diffuse = diff * mat.diffuse * hitObject.color * light.intensity;

            // Specular (Phong)
            float spec = pow(std::max(normal * halfVector, 0.0f), 32);
            Color specular = spec * light.color * light.intensity;

            // Reflektion
            Vector3df reflectDir = ray.direction - 2 * (ray.direction * normal) * normal;
            Ray3df reflectRay(offsetPoint, reflectDir.normalized());

            Color reflectedColor = trace(reflectRay, depth + 1);

            // Kombiniere Farbe mit Reflektion
            Color localColor = ambient + diffuse + specular;

            Color reflectWeight(
                1.0f - mat.reflectivity.r,
                1.0f - mat.reflectivity.g,
                1.0f - mat.reflectivity.b
            );

            Color finalColor = localColor * reflectWeight + reflectedColor * mat.reflectivity;

            return finalColor;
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
Image(const int w, const int h) : width(w), height(h), pixels(w * h) {}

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
        // Boden
        Sphere3df(Vector3df{0.0f, -100.5f, -1.0f}, 100.0f, Color(0.6f, 0.6f, 0.6f), Material(default_material())),

        // Decke
        Sphere3df(Vector3df{0.0f, 101.0f, -1.0f}, 100.0f, Color(0.6f, 0.6f, 0.6f), Material(default_material())),

        // Rückwand
        Sphere3df(Vector3df{0.0f, 0.0f, -101.5f}, 100.0f, Color(0.6f, 0.6f, 0.6f), Material(shinyMaterial())),

        // Vorderwand
        Sphere3df(Vector3df{0.0f, 0.0f, 101.5f}, 100.0f, Color(0.0f, 0.0f, 1.0f), Material(shinyMaterial())),

        // Rechte Wand (grün)
        Sphere3df(Vector3df{101.5f, 0.0f, -1.0f}, 100.0f, Color(0.0f, 1.0f, 0.0f), Material(default_material())),

        // Linke Wand (rot)
        Sphere3df(Vector3df{-101.5f, 0.0f, -1.0f}, 100.0f, Color(1.0f, 0.0f, 0.0f), Material(default_material())),

        // Spiegelkugel hinten rechts
        Sphere3df(Vector3df{0.5f, -0.15f, -0.4f}, 0.4f, Color(1.0f), Material(shinyMaterial())),

        // Normale grüne Kugel hinten links
        Sphere3df(Vector3df{-0.5f, -0.15f, -0.4f}, 0.4f, Color(0.0f, 1.0f, 0.0f), Material(default_material()))
    };

    // Erstellen der Szene mit den Sphären
    const Scene scene(spheres);
    const Light light(Vector3df{1.0f, 0.5f, 1.0f}, Color(1.0f, 1.0f, 1.0f), 0.5f);
    const Renderer renderer(scene, light);

    // Erstellen des Bildes
    constexpr int width = 800;
    constexpr int height = 400;
    Image image(width, height);

    const Camera camera(
        Vector3df{0, 0.5, 1},      // Position der Kamera
        Vector3df{0, 0, -1},     // Blickrichtung
        Vector3df{0, 1, 0},      // "Oben"
        90.0f * M_PI / 180.0f,   // FOV in RADIANS!
        width,
        height
    );

    // Rendern des Bildes
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            Ray3df ray = camera.get_ray(x, y);
            Color col = renderer.trace(ray);
            image.setPixel(x, y, col);
        }
    }

    // Speichern des Bildes im PPM-Format
    image.savePPM("output.ppm");
    std::cout << "Saved output.ppm" << std::endl;

    return 0;
}
