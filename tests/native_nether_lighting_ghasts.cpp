// Real Level, Ghast and spawning regressions for the phone report.
#include "native_nether_lifecycle_fixture.h"
#include "world/entity/monster/Ghast.h"
#include "world/level/LevelListener.h"
#include "world/level/LightLayer.h"
#include "world/level/MobSpawner.h"
#include "world/level/chunk/ChunkSource.h"
#include <string>
#include <chrono>
#include <thread>
struct LightListener: LevelListener { int changes=0; void tileBrightnessChanged(int,int,int) override {++changes;} };
struct BlockListener: LevelListener { int edits=0; void tileChanged(int,int,int) override {++edits;} };
struct FlightProbe: Ghast { using Ghast::Ghast; using Ghast::canReach; using Ghast::updateAi; };
static int liveGhasts(Level* l){int n=0;for(auto* e:l->entities)if(!e->removed&&e->isAlive()&&e->getEntityTypeId()==MobTypes::Ghast)++n;return n;}
static void poll(Level* l){for(int tick=0;tick<200;++tick){MobSpawner::tick(l,true,false);std::this_thread::sleep_for(std::chrono::milliseconds(1));}}
int main(int argc,char** argv){
 initNativeFixture();assert(argc==2);std::string test=argv[1];
 bool unlimited=test=="spawn-unlimited";int offset=unlimited?-512:0;int gen=unlimited?LGV_INFINITE:LGV_ORIGINAL;
 auto* l=new Level(new MemoryLevelStorage(),"lighting-ghast-fixture",LevelSettings(12345L,GameType::Creative,gen),gen,Dimension::getNew(-1));
 l->setUpdateLights(false);l->difficulty=2;
 for(int cx=5;cx<=10;++cx)for(int cz=5;cz<=10;++cz)l->getChunkSource()->create(cx+offset/16,cz+offset/16);
 for(int x=80;x<176;++x)for(int z=80;z<176;++z)for(int y=38;y<100;++y)l->setTile(x+offset,y,z+offset,0);
 if(test=="light"){
  LightListener listener;BlockListener blocks;l->addListener(&listener);l->addListener(&blocks);
  l->setBrightness(LightLayer::Block,128,65,128,14);
  assert(l->getBrightness(LightLayer::Block,128,65,128)==14);
  assert(listener.changes==1&&"light changed without notifying renderer");
  l->setBrightness(LightLayer::Block,128,65,128,14);assert(listener.changes==1);
  l->setBrightness(LightLayer::Block,128,65,128,0);assert(listener.changes==2);
  assert(blocks.edits==0&&"pure light update must not become a network block edit");
  l->removeListener(&listener);l->removeListener(&blocks);
  puts("PASS changed light notifies once; unchanged nibble silent; light is not a network block edit");
  for(int x=120;x<=136;++x)for(int z=120;z<=136;++z)for(int y=60;y<=76;++y)l->setBrightness(LightLayer::Block,x,y,z,0);
  l->setTile(128,65,128,Tile::calmLava->id);l->setUpdateLights(true);
  l->updateLight(LightLayer::Block,120,60,120,136,76,136);
  int passes=0;while(l->updateLights())assert(++passes<1000);
  assert(l->getBrightness(LightLayer::Block,128,65,128)==15);
  assert(l->getBrightness(LightLayer::Block,129,65,128)==14);
  assert(l->getBrightness(LightLayer::Block,130,65,128)==13);
  l->setTile(128,65,128,0);l->updateLight(LightLayer::Block,120,60,120,136,76,136);
  passes=0;while(l->updateLights())assert(++passes<1000);
  assert(l->getBrightness(LightLayer::Block,129,65,128)==0);
  puts("PASS actual lava propagation 15 -> 14 -> 13; removing source clears neighboring light");
 }else if(test=="flight"){
  for(int x=112;x<145;++x)for(int z=112;z<145;++z)l->setTile(x,50,z,Tile::calmLava->id);
  FlightProbe g(l);g.moveTo(128,55,128,0,0);assert(g.canReach(140,55,128,12));
  assert(!g.canReach(128,48,128,7)&&"ghast flight accepts lava as empty air");
  g.moveTo(128,49,128,0,0);g.xd=.2f;g.yd=-.5f;g.zd=.2f;g.updateAi();
  assert(g.yd>0&&!g.removed&&"submerged ghast must rise instead of sinking");
  for(int i=0;i<100;++i)g.tick();assert(g.bb.y0>51&&!l->containsAnyLiquid(g.bb));
  puts("PASS open-air flight, lava-route rejection, old immersed ghast recovers without deletion");
 }else if(test=="spawn"||unlimited){
  // Isolate the species budget from unrelated mobs filling the shared cap.
  auto& table=Biome::hell->getMobs(MobCategory::monster);table.clear();table.push_back(Biome::MobSpawnerData(MobTypes::Ghast,100,1,1));
  auto* app=new NinecraftApp();auto* p=new LocalPlayer(app,l,NULL,0,true);p->moveTo(128+offset,70,128+offset,0,0);l->addEntity(p);
  Ghast* original[2];for(int i=0;i<2;++i){original[i]=new Ghast(l);original[i]->moveTo(90+i*70+offset,65,90+offset,0,0);assert(l->addEntity(original[i]));}
  poll(l);assert(liveGhasts(l)==2&&"single-player ghast population exceeds dedicated budget");
  assert(!original[0]->removed&&!original[1]->removed);
  original[0]->remove();original[1]->remove();
  // Fortress enemies can independently fill the shared hostile cap. In the
  // positive control retire those unrelated fixture mobs between polls, so a
  // failed Ghast replacement cannot merely mean the shared cap is full.
  for(int tick=0;tick<200;++tick){
   auto copy=l->entities;for(auto* e:copy)if(!e->isPlayer()&&(e->removed||e->getEntityTypeId()!=MobTypes::Ghast))l->detachEntityForTransfer(e);
   MobSpawner::tick(l,true,false);std::this_thread::sleep_for(std::chrono::milliseconds(1));
  }
  int replenished=liveGhasts(l);printf("Natural replacement ghasts (%s): %d\n",unlimited?"Unlimited negative coordinates":"finite",replenished);
  assert(replenished>0&&replenished<=2&&"natural spawns must remain enabled, bounded and location-correct");
  puts("PASS budget bounds natural ghasts, preserves existing mobs, and permits replacements");
 }else return 2;
 return 0;
}
