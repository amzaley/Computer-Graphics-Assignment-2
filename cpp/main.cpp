#include "raytracer.hpp"
#include <charconv>
#include <iostream>
#include <stdexcept>

static int dimension(const std::string& text) {
    int value=0;
    auto result=std::from_chars(text.data(),text.data()+text.size(),value);
    if (result.ec!=std::errc{} || result.ptr!=text.data()+text.size())
        throw std::runtime_error("Invalid dimension: "+text);
    return value;
}
int main(int argc, char** argv) {
    try {
        if (argc<3 || argc>8) {
            std::cerr << "Usage: raytrace scene.txt output.png [width height [fixed|free [world|planar [diffuse|reference]]]]\n";
            return 2;
        }
        int width=argc>3 ? dimension(argv[3]) : 1000;
        int height=argc>4 ? dimension(argv[4]) : width;
        bool fixed=argc>5 && std::string(argv[5])=="fixed";
        if (argc>5 && std::string(argv[5])!="fixed" && std::string(argv[5])!="free")
            throw std::runtime_error("Camera must be fixed or free");
        if (width<1 || height<1 || width>16384 || height>16384)
            throw std::runtime_error("Dimensions must be in 1..16384");
        if (argc>6 && std::string(argv[6])!="world" && std::string(argv[6])!="planar")
            throw std::runtime_error("Checker coordinates must be world or planar");
        if (argc>7 && std::string(argv[7])!="diffuse" && std::string(argv[7])!="reference")
            throw std::runtime_error("Checker lighting must be diffuse or reference");
        rt::Scene scene=rt::readScene(argv[1],fixed);
        scene.planarChecks=argc>6 && std::string(argv[6])=="planar";
        scene.referenceChecker=argc>7 && std::string(argv[7])=="reference";
        auto pixels=rt::render(scene,width,height,fixed);
        rt::writePng(argv[2],width,height,pixels);
        std::cout << "Wrote " << argv[2] << "\n";
    } catch (const std::exception& e) {
        std::cerr << e.what() << "\n";
        return 1;
    }
}
