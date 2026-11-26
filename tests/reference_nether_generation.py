#!/usr/bin/env python3
"""Compile and execute real local 529a366 reference bodies against the port.
No game build/shared objects; no candidate-self goldens. Output is a byte comparison.
Linux shims: array wrapper, __int64 alias, clock shim, -fwrapv for reference LCG.
"""
from pathlib import Path
import argparse, subprocess, re, hashlib, json
p=argparse.ArgumentParser(); p.add_argument('--reference',type=Path,default=Path('/home/truancy/storage-main/RecoveredProjects/4jcraft/Minecraft.World')); p.add_argument('--out',type=Path,required=True); a=p.parse_args()
root=Path(__file__).resolve().parents[1]; r=a.reference; a.out.mkdir(parents=True,exist_ok=True)
consumed={}
def raw(n):
 data=(r/n).read_bytes(); consumed[n]=hashlib.sha256(data).hexdigest(); return data.decode()
def clean(s): return '\n'.join(l for l in s.splitlines() if not l.startswith('#include') and not l.startswith('#pragma') and 'MemSect(' not in l).replace('__int64','int64_t')
def method(s,name):
 pos=s.index(name+'('); start=s.rfind('\n',0,pos)+1; b=s.index('{',pos); end=b+1; d=1
 while d:
  d += (s[end]=='{')-(s[end]=='}'); end+=1
 return s[start:end]
s='''#include <cmath>
#include <cassert>
#include <algorithm>
#include <vector>
#include <fstream>
#include <iostream>
#include "NetherReferenceTerrain.h"
#include "NetherReferencePopulation.h"
namespace Gold {
using std::min;
typedef unsigned char byte;
#define PI (3.141592654f)
struct LARGE_INTEGER { int64_t value; };
void QueryPerformanceCounter(LARGE_INTEGER* v) { v->value=0; }
template<class T> struct Array { T* data; unsigned int length; Array():data(0),length(0) {} explicit Array(unsigned int n):data(new T[n]()),length(n) {} T& operator[](unsigned int i) const {return data[i];} };
typedef Array<double> doubleArray;
typedef byte* byteArray;
struct Level {
 enum {genDepth=128,genDepthMinusOne=127,genDepthBits=7,genDepthBitsPlusFour=11}; int64_t seed; int64_t getSeed(){return seed;}
 std::vector<byte> blocks;
 Level():blocks(48*48*128,87) { for(int x=0;x<48;++x)for(int z=0;z<48;++z)for(int y=21;y<100;++y) setTile(x,y,z,0); }
 int getTile(int x,int y,int z) {return x>=0&&x<48&&z>=0&&z<48&&y>=0&&y<128?blocks[(x*48+z)*128+y]:7;}
 bool isEmptyTile(int x,int y,int z){return getTile(x,y,z)==0;}
 bool setTile(int x,int y,int z,int tile){if(x<0||x>=48||z<0||z>=48||y<0||y>=128)return false;blocks[(x*48+z)*128+y]=tile;return true;}
 bool setTileNoUpdate(int x,int y,int z,int tile){return setTile(x,y,z,tile);}
 bool setTileNoUpdateNoLightCheck(int x,int y,int z,int tile){return setTile(x,y,z,tile);}
 int getHeightmap(int,int){return 128;}
};
struct Tile { enum {rock_Id=1,fire_Id=51,lightGem_Id=89,lava_Id=10,calmLava_Id=11,hellRock_Id=87,unbreakable_Id=7,gravel_Id=13,hellSand_Id=88,netherStalk_Id=115,dirt_Id=3,grass_Id=2}; };
class Synth {};
'''
s+=clean(raw('Random.h'))+'\n'+clean(raw('Random.cpp'))+'\n'
# Reference Mth table and arithmetic, not TCPE Mth.
s+='''struct Mth {
 static float *_sin; static const float sinScale;
 static void init(); static float sin(float); static float cos(float);
 static int floor(double x) { return int(std::floor(x)); }
 static int64_t lfloor(double x) { return int64_t(std::floor(x)); }
};
float *Mth::_sin=0; const float Mth::sinScale=65536.0f/(float)(PI*2);
'''
m=raw('Mth.cpp')
for n in ['Mth::init','Mth::sin','Mth::cos']: s+=method(m,n)+'\n'
for n in ['ImprovedNoise','PerlinNoise']:
 s+=clean(raw(n+'.h'))+'\n'
for n in ['ImprovedNoise','PerlinNoise']:
 s+=clean(raw(n+'.cpp'))+'\n'
s+='''class LargeHellCaveFeature {
public:
 int radius; Random* random;
 LargeHellCaveFeature():radius(8),random(new Random(0)) {} ~LargeHellCaveFeature(){delete random;}
 void addRoom(int,int,byteArray,double,double,double);
 void addTunnel(int,int,byteArray,double,double,double,float,float,float,int,int,double);
 void addFeature(Level*,int,int,int,int,byteArray);
 void apply(Level* level,int xOffs,int zOffs,byteArray blocks);
};
'''
s+=clean(raw('LargeHellCaveFeature.cpp'))+'\n'
apply=method(raw('LargeFeature.cpp'),'LargeFeature::apply').replace('LargeFeature::apply(ChunkSource *ChunkSource, Level *level','LargeHellCaveFeature::apply(Level *level').replace('this->level = level;','')
s+=clean(apply)+'\n'
s+='''class HellRandomLevelSource {
public:
 static const int CHUNK_WIDTH=4,CHUNK_HEIGHT=8;
 Random *random; int m_XZSize;
 PerlinNoise *lperlinNoise1,*lperlinNoise2,*perlinNoise1,*perlinNoise2,*perlinNoise3,*scaleNoise,*depthNoise;
 explicit HellRandomLevelSource(int64_t seed):m_XZSize(16) {
 random=new Random(seed);
 lperlinNoise1=new PerlinNoise(random,16); lperlinNoise2=new PerlinNoise(random,16);
 perlinNoise1=new PerlinNoise(random,8); perlinNoise2=new PerlinNoise(random,4); perlinNoise3=new PerlinNoise(random,4);
 scaleNoise=new PerlinNoise(random,10); depthNoise=new PerlinNoise(random,16);
 }
 ~HellRandomLevelSource(){ delete random; delete lperlinNoise1;delete lperlinNoise2;delete perlinNoise1;delete perlinNoise2;delete perlinNoise3;delete scaleNoise;delete depthNoise; }
 void prepareHeights(int,int,byteArray); void buildSurfaces(int,int,byteArray);
 doubleArray getHeights(doubleArray,int,int,int,int,int,int);
};
'''
h=raw('HellRandomLevelSource.cpp')
for n in ['prepareHeights','buildSurfaces','getHeights']:s+=method(h,'HellRandomLevelSource::'+n)+'\n'
s+='''
#define PIXBeginNamedEvent(...)
#define PIXEndNamedEvent(...)
struct LevelGenerationOptions {bool checkIntersects(int,int,int,int,int,int){return false;}};
struct App {LevelGenerationOptions* getLevelGenerationOptions(){return NULL;}} app;
class OreFeature {
 int tile,count,targetTile;
public:
 OreFeature(int t,int c,int r):tile(t),count(c),targetTile(r){}
 bool place(Level*,Random*,int,int,int);
};
class LightGemFeature {public:bool place(Level*,Random*,int,int,int);};
class HellFireFeature {public:bool place(Level*,Random*,int,int,int);};
'''
for n in ['OreFeature','LightGemFeature','HellFireFeature']: s+=method(raw(n+'.cpp'),n+'::place')+'\n'
s+='''}
#undef PI
int main(int argc,char**argv) {
 assert(argc==3); std::ofstream gold(argv[1],std::ios::binary); std::ofstream origins(argv[2]);
 const int64_t seeds[]={0,1,12345,987654321,-1,INT64_MIN};
 unsigned long comparisons=0;
 for(auto seed:seeds) {
  { Gold::Random selection(seed); selection.nextInt(); int chunk=selection.nextInt(49); origins<<seed<<" "<<chunk%7+8<<" "<<chunk/7+8<<"\\n"; }
  Gold::Random r(seed); ReferenceNether::Random c(seed);
  const int bounds[]={1,2,49,1000,1073741825,2147483647};
  for(int n:bounds) for(int i=0;i<200;++i) { assert(r.nextInt(n)==c.nextInt(n)); ++comparisons; }
  for(int i=0;i<100;++i) { assert(r.nextLong()==c.nextLong()); assert(r.nextDouble()==c.nextDouble()); assert(r.nextFloat()==c.nextFloat()); comparisons+=3; }
  for(int kind=0;kind<3;++kind) {
   Gold::Level expectedWorld,actualWorld; Gold::Random original(seed); ReferenceNether::Random portRandom(seed);
   if(kind==0) {Gold::LightGemFeature().place(&expectedWorld,&original,24,99,24); ReferenceNether::glow(&actualWorld,&portRandom,24,99,24);}
   if(kind==1) {Gold::HellFireFeature().place(&expectedWorld,&original,24,21,24); ReferenceNether::fire(&actualWorld,&portRandom,24,21,24);}
   if(kind==2) {Gold::OreFeature(153,13,87).place(&expectedWorld,&original,16,108,16); ReferenceNether::ore(&actualWorld,&portRandom,16,108,16,153,13,87);}
   const int placedTile=kind==0?89:(kind==1?51:153);
   assert(std::count(expectedWorld.blocks.begin(),expectedWorld.blocks.end(),placedTile)>0);
   assert(expectedWorld.blocks==actualWorld.blocks);assert(original.nextInt()==portRandom.nextInt());comparisons+=2;
  }
  Gold::HellRandomLevelSource ref(seed); ReferenceNether::Terrain port(seed);
  const int chunks[][2]={{0,0},{0,15},{15,0},{15,15},{7,7},{8,8},{8,9},{3,12},{14,14}};
  for(auto& chunk:chunks) {
   int x=chunk[0],z=chunk[1],rx=x-8,rz=z-8;
   std::vector<unsigned char> expected(32768),actual(32768);
   ref.random->setSeed(rx*341873128712LL+rz*132897987541LL);
   ref.prepareHeights(rx,rz,expected.data()); ref.buildSurfaces(rx,rz,expected.data());
   port.generate(x,z,actual.data());
   assert(expected==actual); ++comparisons;
   Gold::Level level;level.seed=seed; Gold::LargeHellCaveFeature cave;
   cave.apply(&level,rx,rz,expected.data());
   ReferenceNether::Caves actualCave;actualCave.apply(seed,rx,rz,actual.data());
   if(expected!=actual) { std::cerr<<"cave mismatch seed "<<seed<<" chunk "<<x<<","<<z<<"\\n"; return 2; }
   gold.write(reinterpret_cast<const char*>(expected.data()),expected.size()); ++comparisons;
  }
 }
 assert(gold.good());
 std::cout<<"PASS "<<comparisons<<" independent reference comparisons; 54 raw terrain+cave chunk goldens\\n";
}
'''
source=a.out/'reference_generation.cpp';source.write_text(s)
cmd=['g++','-std=c++11','-O1','-fwrapv','-ffp-contract=off','-I'+str(root/'src/world/level/levelgen'),str(source),str(root/'src/world/level/levelgen/NetherReferenceTerrain.cpp'),'-o',str(a.out/'reference_generation')]
subprocess.run(cmd,check=True)
result=subprocess.run([str(a.out/'reference_generation'),str(a.out/'reference-terrain-caves.bin'),str(a.out/'reference-fortress-origins.txt')],check=True,capture_output=True,text=True)
print(result.stdout,end='')
(a.out/'run.log').write_text(result.stdout+result.stderr)
(a.out/'manifest.json').write_text(json.dumps({'reference_root':str(r),'reference_sources_sha256':consumed,'compile_command':cmd,'exit_code':result.returncode,'output':result.stdout,'goldens':{n:hashlib.sha256((a.out/n).read_bytes()).hexdigest() for n in ['reference-terrain-caves.bin','reference-fortress-origins.txt']}},indent=2)+'\n')
