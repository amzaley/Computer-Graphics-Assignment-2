// Diagnostic only. Vary sample positions to investigate reference registration.
#include "raytracer.hpp"
#include <iostream>
#include <stdexcept>

int main(int argc, char** argv) {
    try {
        if (argc!=5) {
            std::cerr << "Usage: registration_probe scene.txt output.png xOffset yOffset\n";
            return 2;
        }
        constexpr int size=1000;
        double ox=std::stod(argv[3]), oy=std::stod(argv[4]);
        if (!std::isfinite(ox) || !std::isfinite(oy)) throw std::runtime_error("Invalid offsets");
        rt::Scene scene=rt::readScene(argv[1]);
        scene.referenceChecker=true;
        const rt::Camera& c=scene.camera;
        rt::Vec3 f=rt::unit(c.forward), r=rt::unit(rt::cross(f,c.up)), u=rt::cross(r,f);
        rt::Vec3 center=c.eye+f*c.distance;
        std::vector<unsigned char> pixels(size*size*3);
        auto byte=[](double x) {
            if (!std::isfinite(x)) throw std::runtime_error("Nonfinite color");
            return static_cast<unsigned char>(std::clamp(x,0.0,1.0)*255+.5);
        };
        for (int y=0;y<size;++y) for (int x=0;x<size;++x) {
            rt::Vec3 p=center+r*(((x+ox)/size-.5)*c.width)+u*((.5-(y+oy)/size)*c.height);
            rt::Vec3 color=rt::trace(scene,{c.eye,rt::unit(p-c.eye)});
            size_t i=(size_t(y)*size+x)*3;
            pixels[i]=byte(color.x); pixels[i+1]=byte(color.y); pixels[i+2]=byte(color.z);
        }
        rt::writePng(argv[2],size,size,pixels);
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
