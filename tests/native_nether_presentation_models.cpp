// CPU geometry/UV fixture against actual model constructors. No GL context required.
#include "client/model/GhastModel.h"
#include "client/model/BlazeModel.h"
#include "client/model/MagmaCubeModel.h"
#include "client/model/geom/Polygon.h"
// Introspection of immutable generated geometry only; production access unchanged.
#define private public
#include "client/model/geom/Cube.h"
#undef private
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstdint>
static void close(float a,float b){assert(std::abs(a-b)<.0001f);}
// Independent oracle from pinned Minecraft.World/Random.cpp next(31)/nextInt(7).
// Fixed seed 1660 never encounters a rejected draw in these nine model draws.
static int referenceLength(std::uint64_t& seed) {
 seed=(seed*0x5deece66dULL+11)&((1ULL<<48)-1);
 const unsigned bits=seed>>17;assert(bits-bits%7+6<0x80000000U);
 return bits%7+8;
}
int main(){
 Mth::initMth();GhastModel ghast;BlazeModel blaze;MagmaCubeModel magma;
 assert(ghast.texWidth==64&&ghast.texHeight==32);assert(ghast.body.yTexSize==32);
 assert(ghast.body.cubes.size()==1);auto*b=ghast.body.cubes[0];
 close(b->x0,-8);close(b->y0,-8);close(b->z0,-8);close(b->x1,8);close(b->y1,8);close(b->z1,8);close(ghast.body.y,8);
 // Reference box atlas rectangles, right/left/up/down/front/back. Candidate's
 // inherited PolygonQuad has a .002-texel edge expansion, checked explicitly.
 const int rect[6][4]={{32,16,48,32},{0,16,16,32},{16,0,32,16},{32,16,48,0},{16,16,32,32},{48,16,64,32}};
 for(int f=0;f<6;++f){const auto&r=rect[f];auto*v=b->polygons[f].vertices;
  close(v[0].u,(r[2]+.002f)/64);close(v[1].u,(r[0]-.002f)/64);
  close(v[0].v,(r[1]-.002f)/32);close(v[2].v,(r[3]+.002f)/32);
 }
 std::uint64_t seed=(1660^0x5deece66dULL)&((1ULL<<48)-1);
 for(int i=0;i<9;++i){auto&t=ghast.tentacles[i];assert(t.cubes.size()==1&&t.yTexSize==32);
  const int len=referenceLength(seed);auto*c=t.cubes[0];close(c->y1-c->y0,len);close(c->x1-c->x0,2);close(c->z1-c->z0,2);
  close(t.x,((i%3-(i/3%2)*.5f+.25f)-1)*5);close(t.y,15);close(t.z,((i/3)-1)*5.f);
 }
 for(float bob:{0.f,12.f,40.f}){ghast.setupAnim(0,0,bob,0,0,0);for(int i=0;i<9;++i)close(ghast.tentacles[i].xRot,.2f*Mth::sin(bob*.3f+i)+.4f);}
 assert(blaze.texHeight==32&&magma.texHeight==32);
 for(auto&r:blaze.rods){assert(r.cubes.size()==1);close(r.cubes[0]->y1-r.cubes[0]->y0,8);}
 for(int i=0;i<8;++i){auto&s=magma.slices[i];assert(s.cubes.size()==1&&s.yTexSize==32);close(s.cubes[0]->y0,16+i);close(s.cubes[0]->y1,17+i);}
 puts("PASS production Ghast six-face 64x32 UVs, reference-LCG tentacle geometry/placement/animation, Blaze rods and magma slices");
}
