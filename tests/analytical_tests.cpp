#include "../cpp/raytracer.hpp"
#include <iostream>
#include <stdexcept>

using namespace rt;
static void require(bool ok, const char* name) {
    if (!ok) throw std::runtime_error(name);
}
static bool close(double a, double b, double tolerance=1e-8) {
    return std::abs(a-b)<tolerance;
}
static Scene mirrorPath(int count) {
    Scene s;
    s.ambient={1,1,1};
    auto point=[](int i) { return Vec3{double(i%2)*2,0,-2.0-2*i}; };
    Vec3 incoming={0,0,-1};
    for (int i=0;i<count;++i) {
        Vec3 outgoing=unit(point(i+1)-point(i));
        Vec3 normal=unit(outgoing-incoming);
        s.objects.push_back({true,point(i)-normal*.2,.2,{{},1,MaterialType::Mirror}});
        incoming=outgoing;
    }
    s.objects.push_back({true,point(count),.3,{{0,1,0},10,MaterialType::Opaque}});
    return s;
}
int main(int argc, char** argv) {
    try {
        double t;
        Object sphere{true,{0,0,0},1,{}};
        require(intersect(sphere,{{0,0,1e8},{0,0,-2}},epsilon,infinity,t)
                && close(t,49999999.5,1e-6),"distant nonunit sphere ray");
        require(!intersect(sphere,{{0,0,1e8},{0,0,-1}},epsilon,1e8-2,t),"sphere interval");
        require(argc==2,"provide analytical scene path");
        Scene parsed=readScene(argv[1]);
        std::string fixedPath=std::string(argv[1]);
        fixedPath.replace(fixedPath.find_last_of("/\\")+1,std::string::npos,"fixed_scene.txt");
        Scene fixedScene=readScene(fixedPath,true);
        auto fixedPixel=render(fixedScene,1,1,true);
        require(fixedPixel[0]==51 && fixedPixel[1]==102 && fixedPixel[2]==204,"fixed camera without free parameters");
        require(intersect(parsed.objects[0],{{0,5,0},{0,-2,0}},epsilon,infinity,t)
                && close(t,1.5),"scaled plane equation");
        Camera c{{0,0,4},{0,1,0},{0,0,-1},2,2,4};
        Vec3 free=unit({1,.5,-2}), fixed=unit({.5,.5,-4});
        require(length(c.ray(.75,.25).direction-free)<1e-8,"free camera screen");
        require(length(c.ray(.75,.25,true).direction-fixed)<1e-8,"fixed camera screen");
        c.up={0,2,1};
        require(length(c.ray(.75,.25).direction-free)<1e-8,"orthogonal camera up");
        Vec3 refracted;
        require(refract({.5,0,-std::sqrt(.75)},{0,0,1},2.0/3,refracted)
                && close(refracted.x,1.0/3) && close(refracted.z,-std::sqrt(8.0)/3),
                "Snell at 30 degrees");
        require(!refract({std::sqrt(.75),0,-.5},{0,0,1},1.5,refracted),"TIR above critical angle");
        Scene glass;
        glass.ambient={1,1,1};
        glass.objects={{true,{0,0,-3},1,{{},1,MaterialType::Glass}},
                       {false,{0,0,1},6,{{.2,.4,.8},1,MaterialType::Opaque}}};
        require(close(trace(glass,{{0,0,-3},{0,0,-1}}).z,.8),"ray starting inside glass");
        Vec3 insideExit={.5,0,-std::sqrt(.75)};
        double bend=1.5*std::sqrt(.75)-std::sqrt(1-2.25*.25);
        Vec3 insideDirection=Vec3{0,0,-1}*1.5-insideExit*bend;
        glass.objects={{true,{0,0,0},1,{{},1,MaterialType::Glass}},
                       {true,insideExit+insideDirection*3,.08,{{0,1,0},1,MaterialType::Opaque}}};
        require(close(trace(glass,{{.5,0,0},{0,0,-1}}).y,1),"oblique exit from inside glass");
        // An interior ray at impact parameter 0.9 exceeds the critical angle.
        glass.objects={{true,{0,0,0},1,{{},1,MaterialType::Glass}},
                       {true,{.9,0,-3},.1,{{0,1,0},1,MaterialType::Opaque}}};
        require(close(length(trace(glass,{{.9,0,0},{0,0,-1}})),0),"internal TIR remains trapped");
        // An off-axis ray bends by 2*(alpha-beta) through a unit sphere.
        double alpha=std::asin(.5), beta=std::asin(.5/1.5), theta=alpha-beta;
        Vec3 entry={0,0,std::sqrt(.75)};
        Vec3 exit=entry+Vec3{std::sin(theta),0,-std::cos(theta)}*(2*std::cos(beta));
        Vec3 outgoing={std::sin(2*theta),0,-std::cos(2*theta)};
        glass.objects={{true,{.5,0,0},1,{{},1,MaterialType::Glass}},
                       {true,exit+outgoing*3,.05,{{0,1,0},1,MaterialType::Opaque}}};
        require(close(trace(glass,{{0,0,3},{0,0,-1}}).y,1),"oblique glass traversal");
        require(close(trace(mirrorPath(5),{{0,0,0},{0,0,-1}}).y,1),"five mirror steps");
        require(close(length(trace(mirrorPath(6),{{0,0,0},{0,0,-1}})),0),"sixth step bounded");
        Scene phong;
        phong.camera={{0,0,0},{0,1,0},{0,0,-1},1,2,2};
        phong.ambient={.1,.2,.3};
        phong.objects={{false,{0,0,1},3,{{.3,.5,.7},10,MaterialType::Opaque}}};
        phong.lights={{{0,0,-1},{.2,.4,.6},{},-1,false}};
        Vec3 color=trace(phong,{{0,0,0},{0,0,-1}});
        require(close(color.x,.23) && close(color.y,.58) && close(color.z,1.05),"closed-form Phong");
        auto pixel=render(phong,1,1);
        require(pixel[0]==59 && pixel[1]==148 && pixel[2]==255,"RGB quantization and clamp");
        require(close(checkerFactor({-.1,.1,0},.25),.5)
                && close(checkerFactor({-.3,.1,0},.25),1),"scaled negative checker");
        require(close(checkerFactor({-.25,.1,0},.25),.5)
                && close(checkerFactor({-.250001,.1,0},.25),1),"negative half-open cell boundaries");
        Scene checker;
        checker.ambient={.2,.4,.6};
        checker.objects={{false,{0,0,1},3,{{.5,.5,.5},10,MaterialType::Opaque}}};
        Ray dark{{.6,.1,0},{0,0,-1}};
        require(close(trace(checker,dark).x,.1),"diffuse-only checker preserves ambient");
        checker.referenceChecker=true;
        require(close(trace(checker,dark).x,.05),"reference checker scales ambient");
        require(close(checkerFactor({-.5,.1,0},.5,true),1),"PDF sample boundary compatibility");
        Vec3 n=unit({0,1,1}), u={-1,0,0}, v=cross(n,u);
        require(close(planarCheckerFactor(u*.1+v*.1,n),1)
                && close(planarCheckerFactor(u*.6+v*.1,n),.5)
                && close(planarCheckerFactor(u*.1+v*.6,n),.5)
                && close(planarCheckerFactor(u*(-.1)+v*.1,n),.5),"tilted planar squares");
        std::cout << "Analytical tests passed\n";
    } catch (const std::exception& e) {
        std::cerr << "Analytical test failed: " << e.what() << '\n';
        return 1;
    }
}
