// Probe real generated terrain and recovery of saved zeroed light arrays.
#include "native_nether_lifecycle_fixture.h"
#include "world/level/LightLayer.h"
#include "world/level/chunk/ChunkSource.h"
#include <fstream>
#include <cstdint>
static uint64_t terrainHash(Level* l){uint64_t h=1469598103934665603ULL;for(int cx=3;cx<=6;++cx)for(int cz=3;cz<=6;++cz){auto* c=l->getChunk(cx,cz);for(int x=0;x<16;++x)for(int z=0;z<16;++z)for(int y=0;y<128;++y){h=(h^c->getTile(x,y,z))*1099511628211ULL;h=(h^c->getData(x,y,z))*1099511628211ULL;}}return h;}
int main(int argc,char** argv){
 initNativeFixture();assert(argc==3||argc==5);int policy=atoi(argv[1]),gen=atoi(argv[2])?LGV_INFINITE:LGV_ORIGINAL;
 std::string mode=argc==5?argv[3]:"natural",path=argc==5?argv[4]:"";
 LevelSettings settings(12345L,GameType::Creative,gen);settings.setNativeNetherGenerationVersion(policy);
 LevelStorage* storage=path.empty()?static_cast<LevelStorage*>(new MemoryLevelStorage()):new ExternalFileLevelStorage("generated-light",path);
 auto* l=new Level(storage,"generated-light",settings,gen,Dimension::getNew(-1));
 for(int cx=3;cx<=6;++cx)for(int cz=3;cz<=6;++cz)l->getChunk(cx,cz);
 int passes=0;while(l->updateLights())assert(++passes<20000);
 assert(l->getLevelData()->getNativeNetherGenerationVersion()==policy);assert(l->getLevelData()->getGeneratorVersion()==gen);
 int sources=0,faces=0,dark=0,minimum=15;
 for(int x=64;x<96;++x)for(int z=64;z<96;++z)for(int y=2;y<126;++y){
  int id=l->getTile(x,y,z);if(id!=Tile::lava->id&&id!=Tile::calmLava->id)continue;++sources;
  for(int axis=0;axis<6;++axis){int dx[]={1,-1,0,0,0,0},dy[]={0,0,1,-1,0,0},dz[]={0,0,0,0,1,-1};
   int xx=x+dx[axis],yy=y+dy[axis],zz=z+dz[axis];if(l->getTile(xx,yy,zz)!=0)continue;
   ++faces;int light=l->getBrightness(LightLayer::Block,xx,yy,zz);if(light<14)++dark;minimum=std::min(minimum,light);
  }
 }
 printf("GENERATED policy=%d unlimited=%d mode=%s lava=%d exposed_air=%d underlit=%d minimum=%d\n",policy,gen==LGV_INFINITE,mode.c_str(),sources,faces,dark,minimum);
 assert(sources>0&&faces>0);assert(dark==0&&"natural generated lava fails to illuminate adjacent air");
 if(mode=="write"){
  l->setTileAndData(70,100,70,Tile::obsidian->id,0);l->setUpdateLights(false);
  uint64_t h=terrainHash(l);std::ofstream(path+"/terrain-hash.txt")<<h;
  std::ofstream raw(path+"/terrain.bin",std::ios::binary);for(int cx=3;cx<=6;++cx)for(int cz=3;cz<=6;++cz){auto* c=l->getChunk(cx,cz);for(int x=0;x<16;++x)for(int z=0;z<16;++z)for(int y=0;y<128;++y){raw.put(c->getTile(x,y,z));raw.put(c->getData(x,y,z));}}raw.close();
  for(int cx=3;cx<=6;++cx)for(int cz=3;cz<=6;++cz){auto* c=l->getChunk(cx,cz);for(int x=0;x<16;++x)for(int z=0;z<16;++z)for(int y=0;y<128;++y)c->setBrightness(LightLayer::Block,x,y,z,0);c->markUnsaved();}
  l->getChunkSource()->saveAll(false);l->saveGame();delete l;puts("PASS saved disposable world with deliberately broken zeroed light arrays and unchanged terrain");
 }else if(mode=="read"){
  uint64_t before=0;std::ifstream(path+"/terrain-hash.txt")>>before;
  std::ifstream raw(path+"/terrain.bin",std::ios::binary);int differences=0;for(int cx=3;cx<=6;++cx)for(int cz=3;cz<=6;++cz){auto* c=l->getChunk(cx,cz);for(int x=0;x<16;++x)for(int z=0;z<16;++z)for(int y=0;y<128;++y){int oldId=raw.get(),oldData=raw.get(),id=c->getTile(x,y,z),data=c->getData(x,y,z);if(oldId!=id||oldData!=data){if(++differences<20)printf("DIFF %d %d %d old=%d:%d new=%d:%d\n",cx*16+x,y,cz*16+z,oldId,oldData,id,data);}}}printf("TERRAIN differences=%d oldhash=%llu newhash=%llu\n",differences,(unsigned long long)before,(unsigned long long)terrainHash(l));assert(before&&terrainHash(l)==before);assert(l->getTile(70,100,70)==Tile::obsidian->id);
  puts("PASS existing saved zero-light world repairs lighting while every block, metadata value, user marker and generation mode stay unchanged");
 }else puts("PASS natural Nether lava faces emit/propagate without a placed torch");
}
