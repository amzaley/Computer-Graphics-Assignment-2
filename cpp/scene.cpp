#include "raytracer.hpp"
#include <fstream>
#include <sstream>
#include <stdexcept>

namespace rt {
struct Record { char type; Vec3 xyz; double w; };
Scene readScene(const std::string& filename, bool fixedCamera) {
    std::ifstream file(filename);
    if (!file) throw std::runtime_error("Cannot open scene: "+filename);
    Scene s;
    std::vector<Record> colors, directions, positions, intensities;
    bool eye=false, up=false, forward=false, ambient=false;
    std::string line;
    size_t lineNo=0;
    while (std::getline(file,line)) {
        ++lineNo;
        line = line.substr(0,line.find('#'));
        std::istringstream in(line);
        char type;
        if (!(in >> type)) continue;
        Record r{type,{},0};
        std::string extra;
        if (!(in >> r.xyz.x >> r.xyz.y >> r.xyz.z >> r.w) || (in >> extra) ||
            !std::isfinite(r.xyz.x) || !std::isfinite(r.xyz.y) ||
            !std::isfinite(r.xyz.z) || !std::isfinite(r.w))
            throw std::runtime_error("Invalid record at line "+std::to_string(lineNo));
        switch(type) {
        case 'e': if (eye || (!fixedCamera && r.w<=0)) throw std::runtime_error("Invalid eye"); eye=true; s.camera.eye=r.xyz; s.camera.distance=r.w; break;
        case 'u': if (up || (!fixedCamera && r.w<=0)) throw std::runtime_error("Invalid up"); up=true; s.camera.up=r.xyz; s.camera.height=r.w; break;
        case 'f': if (forward || (!fixedCamera && r.w<=0)) throw std::runtime_error("Invalid forward"); forward=true; s.camera.forward=r.xyz; s.camera.width=r.w; break;
        case 'a': if (ambient) throw std::runtime_error("Duplicate ambient"); ambient=true; s.ambient=r.xyz*r.w; break;
        case 'o': case 'r': case 't': {
            Object o;
            o.sphere=r.w>0;
            o.centerOrNormal=r.xyz;
            o.radiusOrOffset=r.w;
            if (!o.sphere) {
                double n=length(r.xyz);
                o.centerOrNormal=unit(r.xyz);
                o.radiusOrOffset=r.w/n;
                if (type=='t') throw std::runtime_error("Transparent planes are unsupported");
            }
            o.material.type=type=='o'?MaterialType::Opaque:type=='r'?MaterialType::Mirror:MaterialType::Glass;
            s.objects.push_back(o);
            break;
        }
        case 'c': colors.push_back(r); break;
        case 'd':
            if (r.w!=0 && r.w!=1) throw std::runtime_error("Light type must be 0 or 1");
            directions.push_back(r); break;
        case 'p': positions.push_back(r); break;
        case 'i': intensities.push_back(r); break;
        default: throw std::runtime_error("Unknown record at line "+std::to_string(lineNo));
        }
    }
    if (!eye || (!fixedCamera && (!up || !forward)) || !ambient) throw std::runtime_error("Missing camera or ambient");
    if (!fixedCamera) unit(cross(unit(s.camera.forward),s.camera.up));
    if (colors.size()!=s.objects.size() || intensities.size()!=directions.size())
        throw std::runtime_error("Object/color or light/intensity count mismatch");
    size_t spots=0;
    for (const auto& d:directions) if (d.w==1) ++spots;
    if (spots!=positions.size()) throw std::runtime_error("Spotlight position count mismatch");
    for (size_t i=0;i<colors.size();++i) {
        if (colors[i].w<0) throw std::runtime_error("Negative shininess");
        s.objects[i].material.color=colors[i].xyz;
        s.objects[i].material.shininess=colors[i].w;
    }
    size_t p=0;
    for (size_t i=0;i<directions.size();++i) {
        Light l;
        l.direction=unit(directions[i].xyz);
        l.intensity=intensities[i].xyz*intensities[i].w;
        l.spot=directions[i].w==1;
        if (l.spot) {
            l.position=positions[p].xyz;
            l.cutoff=positions[p++].w;
            if (l.cutoff < -1 || l.cutoff > 1) throw std::runtime_error("Invalid spotlight cutoff");
        }
        s.lights.push_back(l);
    }
    return s;
}
}
