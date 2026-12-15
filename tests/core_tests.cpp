#include "../cpp/raytracer.hpp"
#include <iostream>
#include <stdexcept>
#include <string>

using namespace rt;
void check(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}
bool near(double a, double b) { return std::abs(a-b)<1e-8; }
int main(int argc, char** argv) {
    try {
        check(near(length(unit({3,4,0})),1),"unit length");
        Object sphere{true,{0,0,-3},1,{}};
        double t;
        check(intersect(sphere,{{0,0,0},{0,0,-1}},epsilon,infinity,t) && near(t,2),"sphere near");
        check(intersect(sphere,{{0,0,-3},{0,0,-1}},epsilon,infinity,t) && near(t,1),"sphere inside");
        check(intersect(sphere,{{1,0,0},{0,0,-1}},epsilon,infinity,t) && near(t,3),"sphere tangent");
        check(!intersect(sphere,{{2,0,0},{0,0,-1}},epsilon,infinity,t),"sphere miss");
        Object plane{false,{0,1,0},1,{}};
        check(intersect(plane,{{0,0,0},{0,-1,0}},epsilon,infinity,t) && near(t,1),"plane hit");
        check(!intersect(plane,{{0,0,0},{1,0,0}},epsilon,infinity,t),"parallel plane");
        Scene scene;
        scene.objects={sphere,{true,{0,0,-1.5},0.2,{}}};
        Hit hit;
        check(closestHit(scene,{{0,0,0},{0,0,-1}},epsilon,infinity,hit) && hit.object==1,"closest hit");
        Camera camera{{0,0,4},{0,1,0},{0,0,-1},4,2,2};
        check(near(camera.ray(.5,.5).direction.z,-1),"camera center");
        check(near(camera.ray(.25,.25).direction.x,camera.ray(.25,.25,true).direction.x),"fixed camera agreement");
        Camera tilted{{0,-.7,-.7},{0,1,1},{0,1,-1},.5,2,2};
        check(near(dot(tilted.ray(.5,.5).direction,unit(tilted.forward)),1),"tilted camera");
        Vec3 out;
        check(refract({0,0,-1},{0,0,1},1/1.5,out) && near(out.z,-1),"normal refraction");
        check(!refract(unit({.9,0,.3}),{0,0,-1},1.5,out),"total internal reflection");
        check(near(reflect(unit({1,-1,0}),{0,1,0}).y,std::sqrt(.5)),"reflection");
        Light spot{{0,0,-1},{1,1,1},{0,0,2},.8,true};
        Vec3 toward;
        double distance;
        check(lightSample(spot,{0,0,0},toward,distance) && near(distance,2),"spot center");
        check(!lightSample(spot,{3,0,0},toward,distance),"outside spot cone");
        Object beyond{true,{0,0,4},.5,{}};
        check(!intersect(beyond,{{0,0,0},{0,0,1}},epsilon,2,t),"blocker beyond light");
        check(near(checkerFactor({.1,.1,0}),1) && near(checkerFactor({.6,.1,0}),.5),"checker parity");
        Scene optical;
        optical.ambient={1,1,1};
        Object glass{true,{0,0,-3},1,{{},1,MaterialType::Glass}};
        Object target{false,{0,0,1},6,{{.2,.4,.8},1,MaterialType::Opaque}};
        optical.objects={glass,target};
        Vec3 through=trace(optical,{{0,0,0},{0,0,-1}});
        check(near(through.z,.8),"glass transmission");
        optical.objects[0].material.type=MaterialType::Mirror;
        optical.objects[1]={true,{0,0,2},.5,{{.3,.5,.7},1,MaterialType::Opaque}};
        Vec3 reflected=trace(optical,{{0,0,0},{0,0,-1}});
        check(near(reflected.y,.5),"mirror reflection");
        check(near(length(trace(optical,{{0,0,0},{0,0,-1}},5)),0),"depth limit");
        Scene lighting;
        lighting.objects={{false,{0,0,1},3,{{1,1,1},10,MaterialType::Opaque}}};
        lighting.lights={{{0,0,-1},{1,1,1},{0,0,0},-1,false}};
        Ray view{{0,0,0},{0,0,-1}};
        check(trace(lighting,view).x>1,"directional shading");
        lighting.objects.push_back({true,{0,0,-1},.25,{}});
        // Move the blocker off the viewing ray while keeping it on a light ray.
        lighting.objects.pop_back();
        lighting.lights={{{0,0,-1},{1,1,1},{2,0,0},.5,true}};
        lighting.objects.push_back({true,{1,0,-1.5},.3,{}});
        lighting.lights[0].direction=unit({-2,0,-3});
        check(near(length(trace(lighting,view)),0),"hard shadow");
        lighting.objects[1].centerOrNormal={4,0,3};
        check(trace(lighting,view).x>0,"blocker behind spotlight");
        if (argc>1) {
            for (std::string name : {"1","2","21","3","4","41","5","51","6"}) {
                Scene parsed=readScene(std::string(argv[1])+"/scene"+name+".txt");
                check(!parsed.objects.empty() && !parsed.lights.empty(),"fixture data");
            }
            bool rejected=false;
            try { readScene(std::string(argv[1])+"/../invalid-counts.txt"); }
            catch (const std::runtime_error&) { rejected=true; }
            check(rejected,"invalid scene count rejected");
            for (const char* name : {"invalid-plane.txt","invalid-camera.txt"}) {
                rejected=false;
                try { readScene(std::string(argv[1])+"/../"+name); }
                catch (const std::runtime_error&) { rejected=true; }
                check(rejected,"invalid geometry rejected");
            }
            Scene scaled=readScene(std::string(argv[1])+"/scene4.txt");
            check(near(length(scaled.objects[5].centerOrNormal),1),"normalized plane");
            check(near(scaled.objects[5].radiusOrOffset,-8.5/std::sqrt(2.0)),"normalized plane offset");
        }
        std::cout << "Core tests passed\n";
    } catch (const std::exception& e) {
        std::cerr << "Test failed: " << e.what() << '\n';
        return 1;
    }
}
