#pragma once
// Isolated port of 4jcraft HEAD 529a366: ImprovedNoise, PerlinNoise,
// HellRandomLevelSource terrain/surfaces and LargeHellCaveFeature.
// Preserve double buffers, float PI/sine table, array indexing and draw order.
// Full population orchestration is separately scoped in generation-RESULT.md.
#include "NetherJavaRandom.h"
#include <cmath>
#include <algorithm>
namespace ReferenceNether {
// Non-owning reference-style array; explicit allocation/free in the pinned bodies.
template<class T> struct Array {
 T* data; unsigned int length;
 Array():data(0),length(0) {} explicit Array(unsigned int n):data(new T[n]()),length(n) {}
 T& operator[](unsigned int i) const { return data[i]; }
};
typedef Array<double> doubleArray;
typedef unsigned char* byteArray;
typedef unsigned char byte;
struct Mth {
 static int64_t lfloor(double x) { return int64_t(std::floor(x)); }
 static int floor(double x) { return int(std::floor(x)); }
 static float sin(float x);
 static float cos(float x);
};
struct Level { enum {genDepth=128,genDepthMinusOne=127,genDepthBits=7,genDepthBitsPlusFour=11}; };
struct Tile { enum {lava_Id=10,dirt_Id=3,grass_Id=2,calmLava_Id=11,hellRock_Id=87,unbreakable_Id=7,gravel_Id=13,hellSand_Id=88,netherStalk_Id=115}; };
class Caves {
 Random rng; Random* random; int radius;
 void addRoom(int,int,byteArray,double,double,double);
 void addTunnel(int,int,byteArray,double,double,double,float,float,float,int,int,double);
 void addFeature(Level*,int,int,int,int,byteArray);
public:
 Caves():random(&rng),radius(8) {}
 void apply(int64_t seed,int x,int z,byteArray blocks);
};


class ImprovedNoise
{
	friend class PerlinNoise_SPU;
private:
    int *p;

public:
    double scale;
    double xo, yo, zo;

    ImprovedNoise();
    ImprovedNoise(Random *random);
	void init(Random *random);

	~ImprovedNoise();

    double noise(double _x, double _y, double _z);

    double lerp(double t, double a, double b);
    double grad2(int hash, double x, double z);
    double grad(int hash, double x, double y, double z);
    virtual double getValue(double x, double y);
    double getValue(double x, double y, double z);

    void add(doubleArray buffer, double _x, double _y, double _z, int xSize, int ySize, int zSize, double xs, double ys, double zs, double pow);
};



class PerlinNoise
{
	friend class PerlinNoise_SPU;
private:
    ImprovedNoise **noiseLevels;
    int levels;

public:
    PerlinNoise(int levels);
    PerlinNoise(Random *random, int levels);

	void init(Random *random, int levels);
	~PerlinNoise();

    virtual double getValue(double x, double y);
    double getValue(double x, double y, double z);
    doubleArray getRegion(doubleArray buffer, int x, int y, int z, int xSize, int ySize, int zSize, double xScale, double yScale, double zScale);
    doubleArray getRegion(doubleArray sr, int x, int z, int xSize, int zSize, double xScale, double zScale, double pow);
};
class Terrain {
 static const int CHUNK_WIDTH=4, CHUNK_HEIGHT=8;
 Random rng;
 Random* random;
 PerlinNoise n1,n2,n3,n4,n5,n6,n7;
 PerlinNoise *lperlinNoise1,*lperlinNoise2,*perlinNoise1,*perlinNoise2,*perlinNoise3,*scaleNoise,*depthNoise;
 int m_XZSize;
 bool infinite;
 void prepareHeights(int,int,byteArray);
 void buildSurfaces(int,int,byteArray);
 doubleArray getHeights(doubleArray,int,int,int,int,int,int);
public:
 explicit Terrain(int64_t seed,bool unlimited=false):rng(seed),random(&rng),n1(random,16),n2(random,16),n3(random,8),n4(random,4),n5(random,4),n6(random,10),n7(random,16),lperlinNoise1(&n1),lperlinNoise2(&n2),perlinNoise1(&n3),perlinNoise2(&n4),perlinNoise3(&n5),scaleNoise(&n6),depthNoise(&n7),m_XZSize(16),infinite(unlimited) {}
 // TCPE chunk [0,15] maps to reference chunk [-8,7]. No wrapping.
 void generate(int x,int z,unsigned char* blocks) {
  int rx=x-8,rz=z-8;
  random->setSeed(int64_t(uint64_t(int64_t(rx))*UINT64_C(341873128712)+uint64_t(int64_t(rz))*UINT64_C(132897987541)));
  prepareHeights(rx,rz,blocks); buildSurfaces(rx,rz,blocks);
 }
};
}
