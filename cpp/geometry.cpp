#include "raytracer.hpp"
#include <stdexcept>

namespace rt {
Vec3 unit(Vec3 a) {
    double len = length(a);
    if (!(len > 1e-14) || !std::isfinite(len)) throw std::runtime_error("Invalid zero or nonfinite vector");
    return a/len;
}
bool refract(Vec3 d, Vec3 n, double eta, Vec3& result) {
    double cosine = std::clamp(-dot(d,n), 0.0, 1.0);
    double k = 1-eta*eta*(1-cosine*cosine);
    if (k < 0) return false;
    result = unit(d*eta+n*(eta*cosine-std::sqrt(k)));
    return true;
}
Ray Camera::ray(double u, double v, bool fixed) const {
    if (fixed) return {eye, unit(Vec3{2*u-1, 1-2*v, 0}-eye)};
    Vec3 f = unit(forward);
    Vec3 right = unit(cross(f, up));
    Vec3 vertical = cross(right, f);
    Vec3 screen = eye+f*distance+right*((u-0.5)*width)+vertical*((0.5-v)*height);
    return {eye, unit(screen-eye)};
}
bool intersect(const Object& o, const Ray& ray, double minT, double maxT, double& t) {
    if (o.sphere) {
        Vec3 oc = ray.origin-o.centerOrNormal;
        double a = dot(ray.direction,ray.direction);
        if (a <= 0) return false;
        // Project onto the ray first to avoid subtracting two large squared distances.
        double centerT = -dot(oc,ray.direction)/a;
        Vec3 perpendicular = oc+ray.direction*centerT;
        double radial = o.radiusOrOffset*o.radiusOrOffset-dot(perpendicular,perpendicular);
        if (radial < 0) return false;
        double halfChord = std::sqrt(radial/a);
        double candidate = centerT-halfChord;
        if (candidate <= minT || candidate >= maxT) candidate = centerT+halfChord;
        if (candidate <= minT || candidate >= maxT) return false;
        t = candidate;
        return true;
    }
    double denom = dot(o.centerOrNormal,ray.direction);
    if (std::abs(denom) < 1e-10) return false;
    double candidate = -(dot(o.centerOrNormal,ray.origin)+o.radiusOrOffset)/denom;
    if (candidate <= minT || candidate >= maxT) return false;
    t = candidate;
    return true;
}
bool closestHit(const Scene& scene, const Ray& ray, double minT, double maxT, Hit& hit) {
    bool found = false;
    for (size_t i=0; i<scene.objects.size(); ++i) {
        double t;
        const Object& o = scene.objects[i];
        if (!intersect(o,ray,minT,maxT,t)) continue;
        found = true;
        maxT = t;
        hit.t = t;
        hit.object = i;
        hit.point = ray.at(t);
        hit.normal = o.sphere ? unit(hit.point-o.centerOrNormal) : o.centerOrNormal;
        hit.front = dot(ray.direction,hit.normal)<0;
    }
    return found;
}
}
