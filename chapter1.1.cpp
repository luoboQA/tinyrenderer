#include <cmath>
#include <tuple>
#include "geometry.h"
#include "model.h"
#include "tgaimage.h"

constexpr int width  = 800;
constexpr int height = 800;

constexpr TGAColor white   = {255, 255, 255, 255}; // attention, BGRA order
constexpr TGAColor green   = {  0, 255,   0, 255};
constexpr TGAColor red     = {  0,   0, 255, 255};
constexpr TGAColor blue    = {255, 128,  64, 255};
constexpr TGAColor yellow  = {  0, 200, 255, 255};

void line(int ax, int ay, int bx, int by, TGAImage &framebuffer, TGAColor color) {
    bool steep = std::abs(ax-bx) < std::abs(ay-by);
    if (steep) { // if the line is steep, we transpose the image
        std::swap(ax, ay);
        std::swap(bx, by);
    }
    if (ax>bx) { // make it left−to−right
        std::swap(ax, bx);
        std::swap(ay, by);
    }
    int y = ay;
    int ierror = 0;
    for (int x=ax; x<=bx; x++) {
        if (steep) // if transposed, de−transpose
            framebuffer.set(y, x, color);
        else
            framebuffer.set(x, y, color);
        ierror += 2 * std::abs(by-ay);
        if (ierror > bx - ax) {
            y += by > ay ? 1 : -1;
            ierror -= 2 * (bx-ax);
        }
    }
}

std::tuple<int,int> project(vec3 v) { // First of all, (x,y) is an orthogonal projection of the vector (x,y,z).
    return { (v.x + 1.) *  width/2,   // Second, since the input models are scaled to have fit in the [-1,1]^3 world coordinates,
             (v.y + 1.) * height/2 }; // we want to shift the vector (x,y) and then scale it to span the entire screen.
}

int main(int argc, char** argv) {
    if (argc != 2) {
        std::cerr << "Usage: " << argv[0] << " obj/model.obj" << std::endl;
        return 1;
    }

    std::cout << "Loading model: " << argv[1] << std::endl;
    Model model(argv[1]);
    
    std::cout << "Model loaded. Vertices: " << model.nverts() << ", Faces: " << model.nfaces() << std::endl;
    
    TGAImage framebuffer(width, height, TGAImage::RGB);

    std::cout << "Drawing wireframe..." << std::endl;
    for (int i=0; i<model.nfaces(); i++) {
        if (i % 100 == 0 && i > 0) {
            std::cout << "Processing face " << i << "/" << model.nfaces() << std::endl;
        }
        
        // 将 vec4 转换为 vec3（丢弃 w 分量）
        vec4 v4_0 = model.vert(i, 0);
        vec4 v4_1 = model.vert(i, 1);
        vec4 v4_2 = model.vert(i, 2);
        
        vec3 v3_0 = {v4_0.x, v4_0.y, v4_0.z};
        vec3 v3_1 = {v4_1.x, v4_1.y, v4_1.z};
        vec3 v3_2 = {v4_2.x, v4_2.y, v4_2.z};
        
        auto [ax, ay] = project(v3_0);
        auto [bx, by] = project(v3_1);
        auto [cx, cy] = project(v3_2);
        
        if (ax >= 0 && ax < width && ay >= 0 && ay < height &&
            bx >= 0 && bx < width && by >= 0 && by < height &&
            cx >= 0 && cx < width && cy >= 0 && cy < height) {
            line(ax, ay, bx, by, framebuffer, red);
            line(bx, by, cx, cy, framebuffer, red);
            line(cx, cy, ax, ay, framebuffer, red);
        }
    }

    std::cout << "Drawing vertices..." << std::endl;
    for (int i=0; i<model.nverts(); i++) {
        vec4 v4 = model.vert(i);
        vec3 v3 = {v4.x, v4.y, v4.z};  // 转换
        auto [x, y] = project(v3);
        if (x >= 0 && x < width && y >= 0 && y < height) {
            framebuffer.set(x, y, white);
        }
    }

    std::cout << "Saving framebuffer4.tga..." << std::endl;
    framebuffer.write_tga_file("framebuffer4.tga");
    std::cout << "Done! Output saved to framebuffer4.tga" << std::endl;
    
    return 0;
}