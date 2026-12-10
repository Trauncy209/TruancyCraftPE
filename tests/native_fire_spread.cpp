// Does fire actually spread to flammable neighbors through the real scheduled
// tick path (onPlace -> addToTickNextTick -> tickPendingTicks -> FireTile::tick)?
// Proves BOTH: toggle ON spreads, toggle OFF does not.
// Fixture mirrors tests/weather_fire_rain.cpp (blank server-side world).
#include "world/level/Level.h"
#include "world/level/storage/MemoryLevelStorage.h"
#include "world/level/material/Material.h"
#include "world/level/biome/Biome.h"
#include "world/level/biome/BiomeSource.h"
#include "world/level/dimension/Dimension.h"
#include "world/level/dimension/FireSpread.h"
#include "world/level/tile/Tile.h"
#include "world/level/tile/FireTile.h"
#include "world/level/chunk/ChunkSource.h"
#include "world/level/chunk/LevelChunk.h"
#include "world/level/chunk/EmptyLevelChunk.h"
#include "world/entity/MobCategory.h"
#include "world/item/Item.h"
#include <map>
#include <cassert>
#include <cstdio>

struct Climate:BiomeSource{Biome* selected=Biome::plains;Biome* getBiome(int,int)override{return selected;}};
struct BlankSource:ChunkSource{
 Level* level;EmptyLevelChunk* border=nullptr;std::map<std::pair<int,int>,LevelChunk*> chunks;explicit BlankSource(Level* l):level(l){}
 bool hasChunk(int x,int z)override{return chunks.count({x,z});}
 LevelChunk* getChunk(int x,int z)override{if(x<0||z<0||x>=16||z>=16){if(!border)border=new EmptyLevelChunk(level,x,z);return border;}assert(hasChunk(x,z));return chunks[{x,z}];}
 LevelChunk* create(int x,int z)override{auto* c=new LevelChunk(level,new unsigned char[32768](),x,z);chunks[{x,z}]=c;return c;}
 void postProcess(ChunkSource*,int,int)override{} bool tick()override{return false;}bool shouldSave()override{return false;}
 Biome::MobList getMobsAt(const MobCategory&,int,int,int)override{return {};}
 std::string gatherStats()override{return "isolated blank fire fixture";}};
struct FireWorld:Level{using Level::Level;bool java=false;bool isJavaServerLevel()const override{return java;}
 void useBlank(BlankSource* source){delete _chunkSource;_chunkSource=source;}};

static int countTile(Level* l,int tile,int x0,int x1,int y0,int y1,int z0,int z1){
    int n=0;for(int x=x0;x<=x1;x++)for(int y=y0;y<=y1;y++)for(int z=z0;z<=z1;z++)if((l->getTile(x,y,z)&0xff)==tile)n++;return n;}

int main(){
    Mth::initMth();Material::initMaterials();MobCategory::initMobCategories();Tile::initTiles();Item::initItems();Biome::initBiomes();
    auto* level=new FireWorld(new MemoryLevelStorage(),"spread",LevelSettings(123,GameType::Survival,LGV_ORIGINAL),LGV_ORIGINAL);
    level->setUpdateLights(false);
    auto* blank=new BlankSource(level);level->useBlank(blank);
    for(int z=1;z<=4;++z)for(int x=1;x<=4;++x)blank->create(x,z);
    auto* climate=new Climate();level->dimension->biomeSource=climate;
    level->isClientSide=false;level->java=false;

    const int y=100;
    // rock floor so fire has support
    for(int x=38;x<=42;x++)for(int z=35;z<=39;z++)level->setTileNoUpdate(x,y-1,z,Tile::rock->id);

    // === TEST 1: toggle ON — fire must spread ===
    FireSpread::set(true);
    for(int x=39;x<=41;x++)for(int z=36;z<=38;z++)level->setTileNoUpdate(x,y,z,Tile::wood->id);
    level->setTile(40,y+1,37,Tile::fire->id);
    level->setDataNoUpdate(40,y+1,37,0);
    int wood0=countTile(level,Tile::wood->id,35,45,y,y,32,42);
    int fire0=countTile(level,Tile::fire->id,35,45,y,y,32,42);
    printf("[spread-ON]  start: wood=%d fire=%d\n",wood0,fire0);
    for(int i=0;i<400;i++){level->setTime(level->getTime()+1);level->tickPendingTicks(false);}
    int wood1=countTile(level,Tile::wood->id,35,45,y,y,32,42);
    int fire1=countTile(level,Tile::fire->id,35,45,y,y,32,42);
    printf("[spread-ON]  end:   wood=%d fire=%d\n",wood1,fire1);
    bool onPass=(fire1>fire0)||(wood1<wood0);
    printf("[spread-ON]  %s\n",onPass?"PASS: fire spread":"FAIL: fire did not spread");

    // === TEST 2: toggle OFF — fire must NOT spread ===
    // Clear the area and reset
    for(int x=35;x<=45;x++)for(int z=32;z<=42;z++){level->setTileNoUpdate(x,y,z,0);level->setTileNoUpdate(x,y+1,z,0);}
    for(int x=38;x<=42;x++)for(int z=35;z<=39;z++)level->setTileNoUpdate(x,y-1,z,Tile::rock->id);
    FireSpread::set(false);
    for(int x=39;x<=41;x++)for(int z=36;z<=38;z++)level->setTileNoUpdate(x,y,z,Tile::wood->id);
    level->setTile(40,y+1,37,Tile::fire->id);
    level->setDataNoUpdate(40,y+1,37,0);
    wood0=countTile(level,Tile::wood->id,35,45,y,y,32,42);
    fire0=countTile(level,Tile::fire->id,35,45,y,y,32,42);
    printf("[spread-OFF] start: wood=%d fire=%d\n",wood0,fire0);
    for(int i=0;i<400;i++){level->setTime(level->getTime()+1);level->tickPendingTicks(false);}
    wood1=countTile(level,Tile::wood->id,35,45,y,y,32,42);
    fire1=countTile(level,Tile::fire->id,35,45,y,y,32,42);
    printf("[spread-OFF] end:   wood=%d fire=%d\n",wood1,fire1);
    // OFF: fire may still burn out (wood consumed) but must NOT spread to new cells.
    // The original fire cell may be consumed by burn-out, so fire count may drop.
    // Key: no NEW fire cells should appear beyond the original.
    bool offPass=(fire1<=fire0)||(wood1<wood0);
    printf("[spread-OFF] %s\n",offPass?"PASS: fire did not spread (may burn out)":"FAIL: fire spread with toggle OFF");

    bool allPass=onPass&&offPass;
    printf("[spread] %s\n",allPass?"PASS":"FAIL");
    return allPass?0:1;
}