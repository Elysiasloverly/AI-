// Offline light-space depth bake. UE centimetres, Z up. Input is the triangle
// stream from world.py. Output is unsigned little-endian height, 0 = open sky.
// cl /std:c++17 /O2 /EHsc bake.cpp    or    c++ -std=c++17 -O3 bake.cpp -o bake
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <vector>
#include <stdexcept>
#include <string>

struct Point { float x, y, z; };
using Tri = std::array<Point, 3>;
static_assert(sizeof(Tri) == 36);

int main(int argc, char** argv) try {
    if (argc != 6) throw std::runtime_error("bake world.tri output.u16 resolution altitude azimuth");
    const int n = std::stoi(argv[3]);
    if (n < 256 || n > 8192) throw std::runtime_error("invalid resolution");
    constexpr double rad = 3.141592653589793 / 180.;
    const double elev = std::stod(argv[4]) * rad, az = std::stod(argv[5]) * rad;
    const float sx = float(std::cos(az) / std::tan(elev)), sy = float(std::sin(az) / std::tan(elev));
    std::ifstream input(argv[1],std::ios::binary | std::ios::ate);
    if (!input || input.tellg() <= 0 || size_t(input.tellg()) % sizeof(Tri))
        throw std::runtime_error("invalid input");
    const size_t count = size_t(input.tellg()) / sizeof(Tri);
    input.seekg(0);
    std::vector<uint16_t> depth(size_t(n)*n);
    std::vector<Tri> block(8192);
    for (size_t index=0; index<count; index+=block.size()) {
        const size_t amount=std::min(block.size(),count-index);
        if (!input.read(reinterpret_cast<char*>(block.data()), amount*sizeof(Tri)))
            throw std::runtime_error("short read");
        for (size_t i=0; i<amount; ++i) {
            // Orthographic projection sheared onto z=0. Along a light ray
            // these xy coordinates are constant and greatest z is nearest.
            auto& t = block[i];
            for (auto& p : t) {
                p.x = (.5f + (p.x - p.z*sx)/36864.f)*n - .5f;
                p.y = (.5f + (p.y - p.z*sy)/36864.f)*n - .5f;
            }
            const auto& a=t[0]; const auto& b=t[1]; const auto& c=t[2];
            const float bx=b.x-a.x, by=b.y-a.y, cx=c.x-a.x, cy=c.y-a.y;
            const float det=bx*cy-by*cx;
            // Both windings are needed for leaves, roof tiles and railings.
            if (std::abs(det) < 1.e-6f) continue;
            const int x0=std::max(0,int(std::ceil(std::min({a.x,b.x,c.x}))));
            const int x1=std::min(n-1,int(std::floor(std::max({a.x,b.x,c.x}))));
            if (x1<x0) continue;
            const int y0=std::max(0,int(std::ceil(std::min({a.y,b.y,c.y}))));
            const int y1=std::min(n-1,int(std::floor(std::max({a.y,b.y,c.y}))));
            const float f=1.f/det;
            for (int y=y0; y<=y1; ++y) {
                for (int x=x0; x<=x1; ++x) {
                    const float u=((x-a.x)*cy-(y-a.y)*cx)*f;
                    const float v=((y-a.y)*bx-(x-a.x)*by)*f;
                    if (u<-.000002f || v<-.000002f || u+v>1.000002f) continue;
                    const float z=a.z+u*(b.z-a.z)+v*(c.z-a.z);
                    uint16_t& current=depth[size_t(y)*n+x];
                    current=std::max(current,uint16_t(std::clamp(z*4.f+8192.5f,1.f,65535.f)));
                }
            }
        }
    }
    std::ofstream out(argv[2],std::ios::binary);
    if (!out.write(reinterpret_cast<const char*>(depth.data()),depth.size()*2))
        throw std::runtime_error("write failed");
    std::cout << argv[2] << " triangles=" << count << " side=" << n << " slope=" << sx << "," << sy << "\n";
    return 0;
} catch (const std::exception& error) {
    std::cerr << error.what() << "\n";
    return 1;
}
