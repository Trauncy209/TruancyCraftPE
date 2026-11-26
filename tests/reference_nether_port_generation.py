from pathlib import Path
import re
r=Path('/home/truancy/storage-main/RecoveredProjects/4jcraft/Minecraft.World')
o=Path('/home/truancy/services/assistant-backend/workspace/tcpe-nether-update-20261122/candidate/src/world/level/levelgen')
def clean(s):
    return '\n'.join(x for x in s.splitlines() if not x.startswith('#include') and 'MemSect(' not in x).replace('__int64','int64_t')
head='''#pragma once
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
struct Mth { static int64_t lfloor(double x) { return int64_t(std::floor(x)); } };
struct Level { enum {genDepth=128,genDepthMinusOne=127,genDepthBits=7,genDepthBitsPlusFour=11}; };
struct Tile { enum {calmLava_Id=11,hellRock_Id=87,unbreakable_Id=7,gravel_Id=13,hellSand_Id=88,netherStalk_Id=115}; };
'''
for n in ['ImprovedNoise','PerlinNoise']:
    s=clean((r/(n+'.h')).read_text()).replace('#pragma once','').replace(' : public Synth','').replace(': public Synth','')
    head+=s+'\n'
head+='''class Terrain {
 static const int CHUNK_WIDTH=4, CHUNK_HEIGHT=8;
 Random rng;
 Random* random;
 PerlinNoise n1,n2,n3,n4,n5,n6,n7;
 PerlinNoise *lperlinNoise1,*lperlinNoise2,*perlinNoise1,*perlinNoise2,*perlinNoise3,*scaleNoise,*depthNoise;
 int m_XZSize;
 void prepareHeights(int,int,byteArray);
 void buildSurfaces(int,int,byteArray);
 doubleArray getHeights(doubleArray,int,int,int,int,int,int);
public:
 explicit Terrain(int64_t seed):rng(seed),random(&rng),n1(random,16),n2(random,16),n3(random,8),n4(random,4),n5(random,4),n6(random,10),n7(random,16),lperlinNoise1(&n1),lperlinNoise2(&n2),perlinNoise1(&n3),perlinNoise2(&n4),perlinNoise3(&n5),scaleNoise(&n6),depthNoise(&n7),m_XZSize(16) {}
 // TCPE chunk [0,15] maps to reference chunk [-8,7]. No wrapping.
 void generate(int x,int z,unsigned char* blocks) {
  int rx=x-8,rz=z-8;
  random->setSeed(int64_t(uint64_t(int64_t(rx))*UINT64_C(341873128712)+uint64_t(int64_t(rz))*UINT64_C(132897987541)));
  prepareHeights(rx,rz,blocks); buildSurfaces(rx,rz,blocks);
 }
};
}
'''
(o/'NetherReferenceTerrain.h').write_text(head)
body='#include "NetherReferenceTerrain.h"\nnamespace ReferenceNether {\nusing std::min;\n'
for n in ['ImprovedNoise','PerlinNoise']:
    body+=clean((r/(n+'.cpp')).read_text())+'\n'
s=(r/'HellRandomLevelSource.cpp').read_text()
def method(name):
    p=s.index('HellRandomLevelSource::'+name+'(')
    start=s.rfind('\n',0,p)+1
    brace=s.index('{',p); i=brace+1; depth=1
    while depth:
        if s[i]=='{':depth+=1
        if s[i]=='}':depth-=1
        i+=1
    return s[start:i].replace('HellRandomLevelSource::','Terrain::')
for n in ['prepareHeights','buildSurfaces','getHeights']:
    body+=method(n)+'\n'
body+='}\n'
(o/'NetherReferenceTerrain.cpp').write_text(body)
