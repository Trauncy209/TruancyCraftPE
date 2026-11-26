#pragma once
#include <cmath>
// Reference TileRenderer.cpp:702-776. Units are sixteenths, not collision boxes.
namespace NativeBrewingStandVisual {
// Batch owners must call this at draw time, never during chunk tessellation.
inline const char* terrainAtlas(bool nativeWorld) {
    return nativeWorld ? "native-brewing-terrain.png" : "terrain.png";
}
struct Box {float x0,y0,z0,x1,y1,z1;};
inline Box box(int part) {
    static const Box boxes[]={{7,0,7,9,14,9},{9,0,5,15,2,11},
                              {2,0,1,8,2,7},{2,0,9,8,2,15}};
    Box b=boxes[part]; b.x0/=16; b.y0/=16; b.z0/=16;
    b.x1/=16; b.y1/=16; b.z1/=16; return b;
}
struct Arm {float x0,z0,x1,z1,u0,u1,v0,v1;};
inline Arm arm(int index,int data,int texture=157) {
    const float pi=3.14159265358979323846f;
    float angle=index*pi*2.f/3.f+pi*.5f;
    Arm a={.5f,.5f,.5f+std::sin(angle)*.5f,.5f+std::cos(angle)*.5f,
           ((texture%16)*16+8)/256.f,
           ((texture%16)*16+((data&(1<<index))?0:15.99f))/256.f,
           ((texture/16)*16)/256.f,((texture/16)*16+15.99f)/256.f};
    return a;
}
}
