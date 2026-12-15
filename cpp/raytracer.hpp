#pragma once
#include <algorithm>
#include <cmath>
#include <limits>
#include <string>
#include <vector>

namespace rt {
constexpr double epsilon = 1e-5;
constexpr double infinity = std::numeric_limits<double>::infinity();

struct Vec3 {
    double x = 0, y = 0, z = 0;
    Vec3 operator-() const { return {-x,-y,-z}; }
    Vec3 operator+(Vec3 b) const { return {x+b.x,y+b.y,z+b.z}; }
    Vec3 operator-(Vec3 b) const { return {x-b.x,y-b.y,z-b.z}; }
    Vec3 operator*(double s) const { return {x*s,y*s,z*s}; }
    Vec3 operator/(double s) const { return *this * (1/s); }
    Vec3 operator*(Vec3 b) const { return {x*b.x,y*b.y,z*b.z}; }
    Vec3& operator+=(Vec3 b) { return *this = *this+b; }
};
inline double dot(Vec3 a, Vec3 b) { return a.x*b.x+a.y*b.y+a.z*b.z; }
inline Vec3 cross(Vec3 a, Vec3 b) {
    return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};
}
inline double length(Vec3 a) { return std::sqrt(dot(a,a)); }
Vec3 unit(Vec3 a);
inline Vec3 reflect(Vec3 d, Vec3 n) { return d-n*(2*dot(d,n)); }
// Incident direction and normal are unit vectors. Normal faces the incident ray.
bool refract(Vec3 d, Vec3 n, double eta, Vec3& result);

struct Ray {
    Vec3 origin, direction;
    Vec3 at(double t) const { return origin+direction*t; }
};
enum class MaterialType { Opaque, Mirror, Glass };
struct Material {
    Vec3 color;
    double shininess = 1;
    MaterialType type = MaterialType::Opaque;
};
struct Object {
    bool sphere = true;
    Vec3 centerOrNormal;
    double radiusOrOffset = 1; // Plane stores normalized d in n.p + d = 0.
    Material material;
};
struct Light {
    Vec3 direction, intensity, position;
    double cutoff = -1;
    bool spot = false;
};
struct Camera {
    Vec3 eye, up, forward;
    double distance = 1, height = 2, width = 2;
    Ray ray(double u, double v, bool fixed = false) const;
};
struct Scene {
    Camera camera;
    Vec3 ambient;
    bool planarChecks = false; // Optional orthonormal plane coordinates.
    bool referenceChecker = false; // PDF sample boundaries and material coloring.
    std::vector<Object> objects;
    std::vector<Light> lights;
};
struct Hit {
    double t = infinity;
    Vec3 point, normal; // Geometric outward normal.
    size_t object = 0;
    bool front = true;
};
Scene readScene(const std::string& filename, bool fixedCamera = false);
bool intersect(const Object& object, const Ray& ray, double minT, double maxT, double& t);
bool closestHit(const Scene& scene, const Ray& ray, double minT, double maxT, Hit& hit);
double checkerFactor(Vec3 point, double scale = 0.5, bool sampleBoundaries = false);
double planarCheckerFactor(Vec3 point, Vec3 normal, double scale = 0.5);
bool lightSample(const Light& light, Vec3 point, Vec3& toward, double& distance);
Vec3 trace(const Scene& scene, const Ray& ray, int depth = 0);
std::vector<unsigned char> render(const Scene& scene, int width, int height, bool fixed = false);
void writePng(const std::string& filename, int width, int height, const std::vector<unsigned char>& pixels);
}
