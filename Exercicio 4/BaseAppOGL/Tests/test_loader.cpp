#include "../Engine/HouseMesh.h"
#include <cassert>
#include <iostream>
#include <cstdio>
int main(int argc,char** argv) {
    assert(argc==2);
    HouseMesh mesh; std::string error;
    assert(mesh.load(argv[1],error));
    const auto n=mesh.triangles.size(); assert(n>0);
    for (const auto& t:mesh.triangles) {
        assert(std::abs(t.nx*t.nx+t.ny*t.ny+t.nz*t.nz-1.0f)<1e-5f);
    }
    assert(mesh.load(argv[1],error)); assert(mesh.triangles.size()==n);
    assert(!mesh.load("__missing_house__.txt",error));
    const char* path="__invalid_house_test__.txt";
    for (const char* data : {"1, 2, 3,", "1, invalid, 3,", "0 0 0 0 0 0 0 0 0 0 0 0 0 0 0"}) {
        {std::ofstream f(path); f<<data;}
        assert(!mesh.load(path,error)); assert(mesh.triangles.size()==n);
    }
    std::remove(path);
    std::cout<<n<<" triangles, "<<n*3<<" vertices; all loader checks passed\n";
}
