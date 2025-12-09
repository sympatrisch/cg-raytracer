/* - Bildschirm:
*     Klasse Image kapselt einen Pixelpuffer (Breite x Höhe) und
*     schreibt das Ergebnisbild als PPM-Datei (output.ppm).
*
* - Kamera:
*     Klasse Camera erzeugt für jede Pixelkoordinate einen Sehstrahl
*     aus einem Augenpunkt durch ein Bildrechteck (perspektivische Projektion).
*
* - Farbe:
*     Typ Color ist in color.hpp als Vector3df realisiert und speichert
*     RGB-Anteile im Bereich [0,1]. Vor dem Schreiben in die PPM-Datei
*     werden die Werte auf [0,255] skaliert.
*
* - Material:
*     Material ist in material.h definiert und enthält ambienten,
*     diffusen und reflektiven Anteil. Hier wird es für das Shading
*     und für Spiegelreflexion verwendet.
*
* - Geometrie / Objekte:
*     Als geometrische Primitive werden Kugeln (Sphere3df aus geometry.h/tcc)
*     benutzt. Jede Kugel besitzt zusätzlich ein Material und eine Farbe.
*     Daraus wird eine einfache Cornell-Box aus großen Kugeln aufgebaut.
*
* - Lichtquellen:
*     struct Light beschreibt eine punktförmige Lichtquelle
*     mit Position, Farbe und Intensität.
*
* - Shading:
*     In Renderer::trace werden pro Trefferpunkt berechnet:
*       * ambienter Anteil
*       * diffuse Beleuchtung nach Lambert (cosinusabhängig)
*       * Spekularlicht (Phong-Model mit Half-Vector)
*       * Schatten via Shadow Ray (objektweise Sichtprüfung zum Licht)
*       * Spiegelreflexion über rekursive Raytracing-Aufrufe
*     Die Rekursionstiefe ist nach oben begrenzt (maxDepth).
*
* - Szene:
*     Klasse Scene verwaltet alle Kugeln der Cornell-Box und stellt
*     eine Schnittfunktion für Sehstrahlen bereit.
*
* - Hauptprogramm:
*     Lege die Cornell-Box (Kugeln) und die Lichtquelle an,
*     erzeuge Kamera und Bild, trace alle Pixel und speichere
*     das Ergebnis als output.ppm.
*/

#include <cmath>
#include "geometry.h"
#include <iostream>
#include <vector>
#include <algorithm>
#include <fstream>
#include <string>
#include <limits>

// Punktförmige Lichtquelle mit Position, Farbe und Intensität
struct Light {
    Vector3df position;
    Color color;
    float intensity;

    Light(const Vector3df pos, const Color col, const float i)
        : position(pos), color(col), intensity(i) {
    }
};

// Perspektivische Kamera, die Sehstrahlen durch Bildpixel erzeugt
class Camera {
    Vector3df position = {0.0f, 0.0f, 0.0f};
    Vector3df direction = {0.0f, 0.0f, 0.0f};
    Vector3df up = {0.0f, 0.0f, 0.0f};
    float fov;
    int imageWidth, imageHeight;

public:
    Camera(const Vector3df position, const Vector3df direction, const Vector3df up, float fov, int width, int height)
        : position(position), direction(direction), up(up), fov(fov), imageWidth(width), imageHeight(height) {
    }

    // Erzeuge Sehstrahl durch Pixel (x,y) im Bild
    [[nodiscard]] Ray3df get_ray(int x, int y) const {
        // Mittelpunkt der Bildfläche vor der Kamera
        Vector3df screenCenter = position + direction;

        float aspectRatio = static_cast<float>(imageWidth) / imageHeight;
        float scale = tan(fov / 2);

        // Kamera-Basisvektoren: rechts und "korrigiertes" oben
        Vector3df right = direction.cross_product(up).normalized();
        Vector3df upCorrected = right.cross_product(direction).normalized();

        // Normalisierte Pixelkoordinaten im Bereich [-1,1]
        float pixelX = (2 * ((x + 0.5f) / imageWidth) - 1) * aspectRatio * scale;
        float pixelY = (1 - 2 * ((y + 0.5f) / imageHeight)) * scale;

        // Position des Pixelpunkts auf der Bildfläche
        Vector3df pixelPos = screenCenter + pixelX * right + pixelY * upCorrected;

        // Strahlrichtung: vom Auge durch den Pixelpunkt
        Vector3df rayDir = (pixelPos - position).normalized();

        return Ray3df{position, rayDir};
    }
};

// Szene, die alle Kugeln enthält und Ray-Intersection bereitstellt
class Scene {
public:
    std::vector<Sphere3df> spheres;

    explicit Scene(const std::vector<Sphere3df> &s) : spheres(s) {
    }

    // Finde das nächstgelegene Kugelobjekt, das vom Strahl getroffen wird.
    // Gibt true zurück, falls ein Treffer gefunden wurde.
    bool intersect(const Ray3df &ray, Sphere3df &hitObject, float &closest_t) const {
        bool hit = false;
        closest_t = std::numeric_limits<float>::max();

        for (const auto &sphere: spheres) {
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

// Renderer kapselt das Raytracing (Shading, Schatten, Rekursion)
class Renderer {
public:
    Scene scene;
    Light light;
    int maxDepth = 6; // maximale Rekursionstiefe für Spiegelreflexionen

    Renderer(const Scene &s, const Light &l) : scene(s), light(l) {
    }

    // Rekursive Raytracing-Funktion: berechnet die Farbe für einen Sehstrahl
    Color trace(const Ray3df &ray, int depth = 0) const {
        // Abbruchbedingung: zu tiefe Rekursion
        if (depth > maxDepth) {
            return Color(0, 0, 0);
        }

        Sphere3df hitObject;
        float t;
        if (scene.intersect(ray, hitObject, t)) {
            // Strahl trifft ein Objekt: Trefferpunkt und lokale Geometrie bestimmen
            Vector3df hitPoint = ray.origin + t * ray.direction;

            // Oberflächennormale am Treffpunkt
            Vector3df normal = (hitPoint - hitObject.getCenter()).normalized();

            // Richtung zur Lichtquelle und zur Kamera
            Vector3df toLight = (light.position - hitPoint).normalized(); //Richtung vom Trefferpunkt zur Lichtquelle
            Vector3df toView = (-1.0f * ray.direction).normalized();

            // Half-Vector für Phong-Specular
            Vector3df halfVector = (toLight + toView).normalized(); //Mittelwert von Licht- und Blickrichtung

            // Materialeigenschaften des getroffenen Objekts
            Material mat = hitObject.getMaterial();

            // --- Ambienter Anteil (Umgebungslicht) ---
            Color ambient = mat.ambient * hitObject.color;

            // --- Schattenberechnung per Shadow Ray ---
            // Punkt leicht entlang der Normale verschieben, um Self-Shadowing zu vermeiden
            Vector3df scaledNormal = normal;
            scaledNormal *= (0.001f);
            Vector3df offsetPoint = hitPoint;
            offsetPoint += (scaledNormal);

            // Strahl von der Oberfläche zur Lichtquelle
            Ray3df shadowRay(offsetPoint, toLight); //Baue einen Schattenstrahl zur Lichtquelle
            Sphere3df blocker;
            float tShadow;

            // Distanz zur Lichtquelle für Sichtprüfung
            Vector3df test = light.position; //Bestimme die Distanz zur Lichtquelle
            test -= (offsetPoint);
            float lightDistance = test.length();

            // Wenn ein anderes Objekt zwischen Punkt und Licht liegt → Schatten
            if (scene.intersect(shadowRay, blocker, tShadow) && tShadow < lightDistance) {
                // Im Schatten: nur Ambient + Reflektion, keine direkte Beleuchtung
                Vector3df reflectDir = ray.direction - 2 * (ray.direction * normal) * normal;
                Ray3df reflectRay(offsetPoint, reflectDir.normalized());
                Color reflectedColor = trace(reflectRay, depth + 1); //Verfolge reflektierten Strahl (rekursiver Aufruf)

                Color reflectWeight(
                    1.0f - mat.reflectivity.r,
                    1.0f - mat.reflectivity.g,
                    1.0f - mat.reflectivity.b
                );

                return ambient * reflectWeight + reflectedColor * mat.reflectivity;
            }

            // --- Diffuse Beleuchtung (Lambertian-Shading) ---
            // Skalarprodukt Normale · Licht, nach unten auf 0 begrenzt
            float diff = std::max(normal * toLight, 0.0f);
            Color diffuse = diff * mat.diffuse * hitObject.color * light.intensity;

            // --- Spekularlicht (Phong) ---
            float spec = pow(std::max(normal * halfVector, 0.0f), 32);
            Color specular = spec * light.color * light.intensity;

            // --- Spiegelnde Reflexion ---
            Vector3df reflectDir = ray.direction - 2 * (ray.direction * normal) * normal;
            Ray3df reflectRay(offsetPoint, reflectDir.normalized());
            Color reflectedColor = trace(reflectRay, depth + 1);

            // Lokale Farbe (ohne Reflexion)
            Color localColor = ambient + diffuse + specular;

            // Mischung von lokaler Farbe und reflektierter Farbe abhängig von Material.reflectivity
            Color reflectWeight(
                1.0f - mat.reflectivity.r,
                1.0f - mat.reflectivity.g,
                1.0f - mat.reflectivity.b
            );

            Color finalColor = localColor * reflectWeight + reflectedColor * mat.reflectivity;

            return finalColor;
        }

        // Hintergrundfarbe, falls kein Objekt getroffen wurde
        return Color(0.5f, 0.7f, 1.0f);
    }
};

// Einfacher "Bildschirm" mit Pixelpuffer und PPM-Ausgabe
class Image {
private:
    int width, height;
    std::vector<Color> pixels;

    // Hilfsfunktion: float [0,1] → 8-Bit-Farbkanal [0,255]
    static int toByte(float value) {
        return static_cast<int>(256 * std::clamp(value, 0.0f, 0.999f));
    }

public:
    Image(const int w, const int h) : width(w), height(h), pixels(w * h) {
    }

    // Setze die Farbe eines Pixels (x,y)
    void setPixel(int x, int y, const Color &c) {
        if (x < 0 || x >= width || y < 0 || y >= height) return;
        pixels[y * width + x] = c;
    }

    // Schreibe den Puffer im ASCII-PPM-Format (P3) in eine Datei
    void savePPM(const std::string &filename) const {
        std::ofstream out(filename);
        out << "P3\n" << width << ' ' << height << "\n255\n";
        for (int y = height - 1; y >= 0; --y) {
            for (int x = 0; x < width; ++x) {
                const Color &c = pixels[y * width + x];
                out << toByte(c.r) << ' ' << toByte(c.g) << ' ' << toByte(c.b) << '\n';
            }
        }
        out.close();
    }
};

int main() {
    // --- Aufbau der Cornell-Box aus Kugeln ---
    // Jede Sphere3df erhält Position, Radius, Farbe und Material.
    std::vector<Sphere3df> spheres = {
        // Boden (große Kugel)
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

        // Normale blaue Kugel hinten links
        Sphere3df(Vector3df{-0.5f, -0.15f, -0.4f}, 0.4f, Color(0.0f, 0.0f, 1.0f), Material(default_material()))
    };

    // Szene und punktförmige Lichtquelle erzeugen
    const Scene scene(spheres);
    const Light light(Vector3df{1.0f, 0.5f, 1.0f}, Color(1.0f, 1.0f, 1.0f), 0.5f);
    const Renderer renderer(scene, light);

    // Bildpuffer anlegen
    constexpr int width = 800;
    constexpr int height = 400;
    Image image(width, height);

    // Kamera definieren (Position, Blickrichtung, Up-Vektor und Öffnungswinkel)
    const Camera camera(
        Vector3df{0, 0.5, 1}, // Position der Kamera
        Vector3df{0, 0, -1}, // Blickrichtung
        Vector3df{0, 1, 0}, // "Oben"
        90.0f * static_cast<float>(PI) / 180.0f, // FOV in RADIANS!
        width,
        height
    );

    // --- Render-Schleife: pro Pixel einen Sehstrahl erzeugen und Farbe berechnen ---
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            Ray3df ray = camera.get_ray(x, y);
            Color col = renderer.trace(ray);
            image.setPixel(x, y, col);
        }
    }

    // Ergebnisbild im PPM-Format speichern
    image.savePPM("output.ppm");
    std::cout << "output.ppm gespeichert" << std::endl;

    return 0;
}
