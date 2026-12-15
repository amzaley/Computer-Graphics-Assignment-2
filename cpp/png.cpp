#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "third_party/stb_image_write.h"
#include "raytracer.hpp"
#include <stdexcept>

namespace rt {
void writePng(const std::string& filename, int width, int height, const std::vector<unsigned char>& pixels) {
    if (width<=0 || height<=0 || width>16384 || height>16384 ||
        pixels.size()!=static_cast<size_t>(width)*height*3)
        throw std::runtime_error("Invalid PNG dimensions or buffer size");
    if (!stbi_write_png(filename.c_str(),width,height,3,pixels.data(),width*3))
        throw std::runtime_error("Could not write "+filename);
}
}
