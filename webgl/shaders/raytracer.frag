#version 300 es
precision highp float;
precision highp int;

struct Camera {
    vec3 pos;
    vec3 forward;
    vec3 right;
    vec3 up;
};
struct Plane {
    vec3 point;
    vec3 normal;
    vec3 color;
    float shininess;
};
struct Sphere {
    vec3 center;
    float radius;
    vec3 color;
    int type;
    float shininess;
};
struct Light {
    vec3 position;
    vec3 direction;
    vec3 color;
    float shininess;
    float cutoff;
};
struct HitInfo {
    vec3 rayOrigin;
    vec3 rayDir;
    float t;
    vec3 baseColor;
    int inside;
    vec3 hitPoint;
    vec3 normal;
    int type;
    int sphereIndex; // -1 for the plane
    float shininess;
};

const int TYPE_DIFFUSE = 0;
const int TYPE_REFLECTIVE = 1;
const int TYPE_REFRACTIVE = 2;
const int MAX_SPHERES = 16;
const int MAX_LIGHTS = 4;
const int MAX_DEPTH = 5;
const float EPS = 0.0001;
const float FAR = 1e20;
const vec3 AMBIENT = vec3(0.1);

in vec2 vUV;
out vec4 FragColor;
uniform float uTime;
uniform ivec2 uResolution;
uniform Camera cam;
uniform Sphere uSpheres[MAX_SPHERES];
uniform int uNumSpheres;
uniform Light uLights[MAX_LIGHTS];
uniform int uNumLights;
uniform Plane uPlane;

vec3 checkerboardColor(vec3 color, vec3 point, vec3 normal) {
    // The floor uses x/z. An orthonormal basis also supports tilted planes.
    vec3 n=normalize(normal);
    vec3 helper=abs(n.z)<0.9 ? vec3(0,0,1) : vec3(0,1,0);
    vec3 u=normalize(cross(n,helper));
    vec3 v=cross(u,n);
    vec2 uv=vec2(dot(point,u),dot(point,v));
    float x = floor(uv.x < 0.0 ? (2.0-uv.x)/2.0 : uv.x/2.0);
    float z = floor(uv.y < 0.0 ? (2.0-uv.y)/2.0 : uv.y/2.0);
    return mod(x+z, 2.0) > 0.5 ? color*0.5 : color;
}

bool sphereIntersection(Sphere sphere, vec3 origin, vec3 dir, out float t) {
    vec3 oc = origin-sphere.center;
    float centerT = -dot(oc, dir); // dir is normalized
    vec3 perpendicular = oc+centerT*dir;
    float radial = sphere.radius*sphere.radius-dot(perpendicular,perpendicular);
    if (radial < 0.0) return false;
    float halfChord = sqrt(radial);
    t = centerT-halfChord;
    if (t <= EPS) t = centerT+halfChord;
    return t > EPS;
}

HitInfo intersectScene(vec3 origin, vec3 dir) {
    HitInfo hit;
    hit.rayOrigin = origin;
    hit.rayDir = dir;
    hit.t = FAR;
    hit.baseColor = vec3(0.0);
    hit.inside = 0;
    hit.hitPoint = vec3(0.0);
    hit.normal = vec3(0.0);
    hit.type = TYPE_DIFFUSE;
    hit.sphereIndex = -1;
    hit.shininess = 1.0;
    for (int i=0; i<MAX_SPHERES; ++i) {
        if (i >= uNumSpheres) break;
        float t;
        if (sphereIntersection(uSpheres[i],origin,dir,t) && t < hit.t) {
            hit.t = t;
            hit.hitPoint = origin+t*dir;
            hit.normal = normalize(hit.hitPoint-uSpheres[i].center);
            hit.inside = dot(dir,hit.normal)>0.0 ? 1 : 0;
            hit.baseColor = uSpheres[i].color;
            hit.type = uSpheres[i].type;
            hit.sphereIndex = i;
            hit.shininess = uSpheres[i].shininess;
        }
    }
    float denominator = dot(uPlane.normal,dir);
    if (abs(denominator)>0.000001) {
        float t = dot(uPlane.point-origin,uPlane.normal)/denominator;
        if (t>EPS && t<hit.t) {
            hit.t=t;
            hit.hitPoint=origin+t*dir;
            hit.normal=normalize(uPlane.normal);
            hit.inside=dot(dir,hit.normal)>0.0 ? 1 : 0;
            hit.baseColor=checkerboardColor(uPlane.color,hit.hitPoint,hit.normal);
            hit.type=TYPE_DIFFUSE;
            hit.sphereIndex=-1;
            hit.shininess=uPlane.shininess;
        }
    }
    return hit;
}

vec3 offsetOrigin(vec3 p, vec3 n, vec3 dir) {
    return p+n*(dot(n,dir)>=0.0 ? 2.0*EPS : -2.0*EPS);
}

vec3 shade(HitInfo hit) {
    vec3 n = hit.inside==1 ? -hit.normal : hit.normal;
    vec3 color = AMBIENT*hit.baseColor;
    vec3 view = -hit.rayDir;
    for (int i=0; i<MAX_LIGHTS; ++i) {
        if (i >= uNumLights) break;
        Light light = uLights[i];
        vec3 l;
        float distanceToLight = FAR;
        if (light.cutoff>0.0) {
            vec3 delta = light.position-hit.hitPoint;
            distanceToLight=length(delta);
            if (distanceToLight<=EPS) continue;
            l=delta/distanceToLight;
            if (dot(-l,normalize(light.direction))<light.cutoff) continue;
        } else {
            l=-normalize(light.direction);
        }
        float diffuse=max(dot(n,l),0.0);
        if (diffuse<=0.0) continue;
        vec3 origin=offsetOrigin(hit.hitPoint,hit.normal,l);
        vec3 shadowDir=l;
        if (light.cutoff>0.0) {
            vec3 toLight=light.position-origin;
            distanceToLight=length(toLight);
            shadowDir=toLight/distanceToLight;
        }
        HitInfo blocker=intersectScene(origin,shadowDir);
        if (blocker.t < distanceToLight-EPS) continue;
        float rv=max(dot(reflect(-l,n),view),0.0);
        float specular=rv>0.0 ? pow(rv,hit.shininess) : 0.0;
        color+=light.color*(hit.baseColor*diffuse+vec3(0.7)*specular);
    }
    return color;
}

// One glass traversal includes entry and exit. Internal reflections are bounded.
bool throughGlass(HitInfo hit, out vec3 origin, out vec3 dir) {
    dir=hit.rayDir;
    vec3 p=hit.hitPoint;
    if (hit.inside==0) {
        dir=refract(dir,hit.normal,1.0/1.5);
        if (dot(dir,dir)<0.5) return false;
        p=offsetOrigin(p,hit.normal,dir);
    } else {
        vec3 next=refract(dir,-hit.normal,1.5);
        if (dot(next,next)>0.5) {
            origin=offsetOrigin(p,hit.normal,next);
            dir=normalize(next);
            return true;
        }
        dir=normalize(reflect(dir,hit.normal));
        p=offsetOrigin(p,hit.normal,dir);
    }
    Sphere sphere=uSpheres[hit.sphereIndex];
    for (int i=0; i<MAX_DEPTH; ++i) {
        float t;
        if (!sphereIntersection(sphere,p,dir,t)) return false;
        vec3 exitPoint=p+t*dir;
        vec3 n=normalize(exitPoint-sphere.center);
        vec3 next=refract(dir,-n,1.5);
        if (dot(next,next)>0.5) {
            origin=offsetOrigin(exitPoint,n,next);
            dir=normalize(next);
            return true;
        }
        dir=normalize(reflect(dir,n));
        p=offsetOrigin(exitPoint,n,dir);
    }
    return false;
}

vec3 calcColor(HitInfo hit) {
    for (int depth=0; depth<=MAX_DEPTH; ++depth) {
        if (hit.t>=FAR) return vec3(0.0);
        if (hit.type==TYPE_DIFFUSE) return shade(hit);
        if (depth==MAX_DEPTH) return vec3(0.0);
        vec3 origin, dir;
        if (hit.type==TYPE_REFLECTIVE) {
            dir=normalize(reflect(hit.rayDir,hit.normal));
            origin=hit.hitPoint+dir*(2.0*EPS);
        } else if (hit.type==TYPE_REFRACTIVE && hit.sphereIndex>=0) {
            if (!throughGlass(hit,origin,dir)) return vec3(0.0);
        } else {
            return vec3(0.0);
        }
        hit=intersectScene(origin,dir);
    }
    return vec3(0.0);
}

vec2 scaleUV(vec2 uv) {
    vec2 p=uv*2.0-1.0;
    p.x*=float(uResolution.x)/max(float(uResolution.y),1.0);
    return p;
}

void main() {
    vec2 uv=scaleUV(vUV);
    vec3 dir=normalize(cam.forward+uv.x*cam.right+uv.y*cam.up);
    FragColor=vec4(clamp(calcColor(intersectScene(cam.pos,dir)),0.0,1.0),1.0);
}
