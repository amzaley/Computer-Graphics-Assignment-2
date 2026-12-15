#include "raytracer.hpp"
#include <stdexcept>

namespace rt {
double checkerFactor(Vec3 p, double scale, bool sampleBoundaries) {
    if (!(scale>0) || !std::isfinite(scale)) throw std::runtime_error("Checker scale must be finite and positive");
    // Floor gives half-open cells on both sides of zero, including boundaries.
    auto cell=[scale,sampleBoundaries](double x) {
        return std::floor((sampleBoundaries && x<0 ? scale-x : x)/scale);
    };
    double parity=std::fmod(cell(p.x)+cell(p.y),2.0);
    return std::abs(parity)>0.5 ? 0.5 : 1.0;
}
double planarCheckerFactor(Vec3 p, Vec3 normal, double scale) {
    if (!(scale>0) || !std::isfinite(scale)) throw std::runtime_error("Invalid checker scale");
    Vec3 n=unit(normal);
    Vec3 helper=std::abs(n.y)<.9 ? Vec3{0,1,0} : Vec3{0,0,1};
    Vec3 u=unit(cross(helper,n)), v=cross(n,u);
    // Orthonormal coordinates preserve square sizes on any plane.
    double parity=std::fmod(std::floor(dot(p,u)/scale)+std::floor(dot(p,v)/scale),2.0);
    return std::abs(parity)>0.5 ? 0.5 : 1.0;
}
bool lightSample(const Light& light, Vec3 point, Vec3& toward, double& distance) {
    if (!light.spot) {
        toward=-light.direction;
        distance=infinity;
        return true;
    }
    Vec3 delta=light.position-point;
    distance=length(delta);
    if (distance<=epsilon) return false;
    toward=delta/distance;
    return dot(-toward,light.direction)>=light.cutoff;
}
static Vec3 offset(Vec3 p, Vec3 n, Vec3 direction) {
    return p+n*(dot(direction,n)>=0 ? epsilon : -epsilon);
}
static bool transmitted(const Object& object, const Hit& hit, const Ray& ray, Ray& outgoing) {
    // A glass traversal is one recursive step, including its entry and exit.
    Vec3 d=ray.direction;
    Vec3 p=hit.point;
    if (hit.front) {
        if (!refract(d,hit.normal,1.0/1.5,d)) return false;
        p=offset(p,hit.normal,d);
    } else {
        Vec3 next;
        if (refract(d,-hit.normal,1.5,next)) {
            outgoing={offset(p,hit.normal,next),next};
            return true;
        }
        d=unit(reflect(d,hit.normal));
        p=offset(p,hit.normal,d);
    }
    for (int bounce=0; bounce<5; ++bounce) {
        double t;
        if (!intersect(object,{p,d},epsilon,infinity,t)) return false;
        Vec3 exit=p+d*t;
        Vec3 n=unit(exit-object.centerOrNormal);
        Vec3 next;
        if (refract(d,-n,1.5,next)) {
            outgoing={offset(exit,n,next),next};
            return true;
        }
        d=unit(reflect(d,n));
        p=offset(exit,n,d);
    }
    return false;
}
Vec3 trace(const Scene& scene, const Ray& ray, int depth) {
    if (depth>5) return {};
    Hit hit;
    if (!closestHit(scene,ray,epsilon,infinity,hit)) return {};
    const Object& object=scene.objects[hit.object];
    const Material& mat=object.material;
    Vec3 n=hit.front ? hit.normal : -hit.normal;
    if (mat.type==MaterialType::Mirror) {
        if (depth==5) return {};
        Vec3 d=unit(reflect(ray.direction,n));
        // Move along the reflected ray to preserve its line through repeated bounces.
        return trace(scene,{hit.point+d*(2*epsilon),d},depth+1);
    }
    if (mat.type==MaterialType::Glass) {
        if (depth==5) return {};
        Ray next;
        if (!transmitted(object,hit,ray,next)) return {};
        return trace(scene,next,depth+1);
    }
    double diffuseScale=object.sphere ? 1.0 : scene.planarChecks
        ? planarCheckerFactor(hit.point,hit.normal) : checkerFactor(hit.point,0.5,scene.referenceChecker);
    Vec3 color=scene.ambient*mat.color*(scene.referenceChecker ? diffuseScale : 1.0);
    Vec3 view=unit(-ray.direction);
    for (const Light& light:scene.lights) {
        Vec3 l;
        double distance;
        if (!lightSample(light,hit.point,l,distance)) continue;
        double ndotl=std::max(0.0,dot(n,l));
        if (ndotl<=0) continue;
        Vec3 origin=offset(hit.point,hit.normal,l);
        // Recompute the finite distance from the offset origin.
        double maxT=light.spot ? length(light.position-origin)-epsilon : infinity;
        Vec3 shadowDirection=light.spot ? unit(light.position-origin) : l;
        Hit blocker;
        if (closestHit(scene,{origin,shadowDirection},epsilon,maxT,blocker)) continue;
        double rv=std::max(0.0,dot(reflect(-l,n),view));
        double spec=rv>0 ? std::pow(rv,mat.shininess) : 0;
        color+=light.intensity*(mat.color*(diffuseScale*ndotl)+Vec3{.7,.7,.7}*spec);
    }
    return color;
}
std::vector<unsigned char> render(const Scene& scene, int width, int height, bool fixed) {
    if (width<=0 || height<=0 || width>16384 || height>16384)
        throw std::runtime_error("Invalid image size");
    std::vector<unsigned char> pixels(static_cast<size_t>(width)*height*3);
    // Cache the camera basis once per image.
    const Camera& c=scene.camera;
    Vec3 right, up, screenCenter;
    if (!fixed) {
        Vec3 f=unit(c.forward);
        right=unit(cross(f,c.up));
        up=cross(right,f);
        screenCenter=c.eye+f*c.distance;
    }
    auto byte=[](double x) {
        if (!std::isfinite(x)) throw std::runtime_error("Nonfinite pixel color");
        return static_cast<unsigned char>(std::clamp(x,0.0,1.0)*255.0+0.5);
    };
    for (int y=0;y<height;++y) for (int x=0;x<width;++x) {
        double u=(x+.5)/width, v=(y+.5)/height;
        Vec3 p=fixed ? Vec3{2*u-1,1-2*v,0}
                     : screenCenter+right*((u-.5)*c.width)+up*((.5-v)*c.height);
        Vec3 color=trace(scene,{c.eye,unit(p-c.eye)});
        size_t i=(static_cast<size_t>(y)*width+x)*3;
        pixels[i]=byte(color.x); pixels[i+1]=byte(color.y); pixels[i+2]=byte(color.z);
    }
    return pixels;
}
}
