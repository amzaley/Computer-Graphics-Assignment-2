#include "raytracer.hpp"
#include <fftw3.h>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <memory>
#include <stdexcept>

using namespace rt;
namespace fs = std::filesystem;

struct Spectrum {
    int n;
    std::unique_ptr<fftw_complex, decltype(&fftw_free)> data;
    Spectrum(const std::vector<double>& image, int size)
        : n(size), data(fftw_alloc_complex(size*(size/2+1)),fftw_free) {
        if (!data) throw std::runtime_error("FFTW allocation failed");
        std::vector<double> input=image;
        fftw_plan plan=fftw_plan_dft_r2c_2d(n,n,input.data(),data.get(),FFTW_ESTIMATE);
        if (!plan) throw std::runtime_error("FFTW plan failed");
        fftw_execute(plan);
        fftw_destroy_plan(plan);
    }
    double magnitude(int ky, int kx) const {
        ky=(ky+n)%n; kx=(kx+n)%n;
        if (kx>n/2) { kx=n-kx; ky=(n-ky)%n; }
        const auto& v=data.get()[ky*(n/2+1)+kx];
        return std::hypot(v[0],v[1])/(double(n)*n);
    }
};

// Trace rays through a front-facing checker plane covering a two-unit square.
std::vector<double> sample(int n, double scale) {
    Camera camera{{2,2,1},{0,1,0},{0,0,-1},1,2,2};
    Object plane{false,{0,0,1},0,{}};
    std::vector<double> image(size_t(n)*n);
    for (int y=0;y<n;++y) for (int x=0;x<n;++x) {
        Ray ray=camera.ray((x+.5)/n,(y+.5)/n);
        double t;
        if (!intersect(plane,ray,epsilon,infinity,t)) throw std::runtime_error("Plane missed");
        image[size_t(y)*n+x]=checkerFactor(ray.at(t),scale);
    }
    return image;
}
std::vector<double> reconstruct(const std::vector<double>& src, int n, int out) {
    std::vector<double> image(size_t(out)*out);
    auto at=[&](int x,int y) { return src[size_t((y+n)%n)*n+(x+n)%n]; };
    for (int y=0;y<out;++y) for (int x=0;x<out;++x) {
        double sx=(x+.5)*n/out-.5, sy=(y+.5)*n/out-.5;
        int ix=int(std::floor(sx)), iy=int(std::floor(sy));
        double fx=sx-ix, fy=sy-iy;
        image[size_t(y)*out+x]=(1-fy)*((1-fx)*at(ix,iy)+fx*at(ix+1,iy))
                            +fy*((1-fx)*at(ix,iy+1)+fx*at(ix+1,iy+1));
    }
    return image;
}
void saveGray(const fs::path& path, const std::vector<double>& image, int n) {
    std::vector<unsigned char> rgb(size_t(n)*n*3);
    for (size_t i=0;i<image.size();++i) {
        unsigned char v=static_cast<unsigned char>(std::clamp(image[i],0.0,1.0)*255+.5);
        rgb[3*i]=rgb[3*i+1]=rgb[3*i+2]=v;
    }
    writePng(path.string(),n,n,rgb);
}
void saveSpectrum(const fs::path& path, const Spectrum& s) {
    std::vector<double> image(size_t(s.n)*s.n);
    double peak=s.magnitude(0,0);
    double divisor=std::log1p(1000*peak);
    for (int y=0;y<s.n;++y) for (int x=0;x<s.n;++x) {
        double m=s.magnitude(y-s.n/2,x-s.n/2);
        image[size_t(y)*s.n+x]=divisor>0 ? std::log1p(1000*m)/divisor : 0;
    }
    saveGray(path,image,s.n);
}
int main(int argc, char** argv) {
    try {
        if (argc<2 || argc>5) {
            std::cerr << "Usage: fft_bonus output-dir [baseline-size [scale [threshold]]]\n";
            return 2;
        }
        auto integer=[](const std::string& text) {
            size_t end=0; int value=std::stoi(text,&end);
            if (end!=text.size()) throw std::runtime_error("Invalid size");
            return value;
        };
        auto number=[](const std::string& text) {
            size_t end=0; double value=std::stod(text,&end);
            if (end!=text.size() || !std::isfinite(value)) throw std::runtime_error("Invalid number");
            return value;
        };
        int n=argc>2 ? integer(argv[2]) : 1024;
        double scale=argc>3 ? number(argv[3]) : .5;
        double threshold=argc>4 ? number(argv[4]) : .05;
        if (n<16 || n>4096 || (n&(n-1)) || !(scale>0) || !(threshold>0 && threshold<=1))
            throw std::runtime_error("Use a power-of-two size 16..4096, positive scale, and threshold in (0,1]");
        fs::path dir=argv[1];
        fs::create_directories(dir);
        auto baseline=sample(n,scale);
        Spectrum reference(baseline,n);
        double peak=0;
        for (int y=0;y<n;++y) for (int x=0;x<=n/2;++x)
            if (x || y) peak=std::max(peak,reference.magnitude(y,x));
        int maxX=0,maxY=0;
        if (peak>0) for (int y=0;y<n;++y) for (int x=0;x<=n/2;++x) {
            if ((x || y) && reference.magnitude(y,x)>=threshold*peak) {
                maxX=std::max(maxX,x);
                maxY=std::max(maxY,std::min(y,n-y));
            }
        }
        int selected=2;
        while (selected<=2*std::max(maxX,maxY) && selected<n) selected*=2;
        auto samples=sample(selected,scale);
        Spectrum sampled(samples,selected);
        auto rebuilt=reconstruct(samples,selected,n);
        Spectrum reconstructed(rebuilt,n);
        double mae=0,mse=0, spectral=0, energy=0;
        for (size_t i=0;i<baseline.size();++i) {
            double e=rebuilt[i]-baseline[i];
            mae+=std::abs(e); mse+=e*e;
        }
        // Compare magnitudes on shared bins below the sampled Nyquist limit.
        for (int y=-selected/2+1;y<selected/2;++y)
            for (int x=0;x<selected/2;++x) {
                double a=reference.magnitude(y,x), b=sampled.magnitude(y,x);
                spectral+=(a-b)*(a-b); energy+=a*a;
            }
        saveGray(dir/"baseline.png",baseline,n);
        saveGray(dir/"samples.png",samples,selected);
        saveGray(dir/"reconstruction.png",rebuilt,n);
        saveSpectrum(dir/"baseline-spectrum.png",reference);
        saveSpectrum(dir/"sample-spectrum.png",sampled);
        saveSpectrum(dir/"reconstruction-spectrum.png",reconstructed);
        std::ofstream report(dir/"report.txt");
        if (!report) throw std::runtime_error("Cannot write report");
        report << "Baseline size: " << n << "\nSquare size (world units): " << scale
               << "\nThreshold relative to strongest AC: " << threshold
               << "\nLargest significant bins (x,y): " << maxX << ", " << maxY
               << "\nPractical Nyquist lower bound (samples per 2-unit axis): " << 2*std::max(maxX,maxY)
               << "\nSelected samples per axis: " << selected
               << "\nSelected rays: " << size_t(selected)*selected
               << "\nReconstruction MAE: " << mae/static_cast<double>(baseline.size())
               << "\nReconstruction RMSE: " << std::sqrt(mse/static_cast<double>(baseline.size()))
               << "\nShared-bin relative magnitude error: " << (energy ? std::sqrt(spectral/energy) : 0)
               << "\nReconstruction: periodic bilinear interpolation\n";
        std::cout << "Wrote " << (dir/"report.txt").string() << "\n";
    } catch (const std::exception& e) {
        std::cerr << e.what() << "\n";
        return 1;
    }
}
