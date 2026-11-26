#include "world/level/Level.h"
#include "world/level/LevelSettings.h"
#include "world/level/dimension/HellDimension.h"
#include "world/level/storage/MemoryLevelStorage.h"
#include "world/level/storage/ExternalFileLevelStorage.h"
#include "world/level/chunk/LevelChunk.h"
#include "world/level/chunk/ChunkSource.h"
#include "world/level/levelgen/NetherBridgeFeature.h"
#include "world/level/levelgen/NetherBridgePieces.h"
#include "world/level/levelgen/StructurePiece.h"
#include "world/level/material/Material.h"
#include "world/level/tile/Tile.h"
#include "world/level/tile/entity/MobSpawnerTile.h"
#include "world/level/tile/entity/ChestTileEntity.h"
#include "world/entity/player/Player.h"
#include "world/entity/MobCategory.h"
#include "world/item/Item.h"
#include "world/Direction.h"
#include "nbt/CompoundTag.h"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <map>
#include <queue>
#include <set>
#include <stdint.h>
#include <vector>
#define REQUIRE(c) do { if(!(c)) { fprintf(stderr,"FAIL %s:%d: %s\n",__FILE__,__LINE__,#c); std::exit(1); } } while(0)
static uint64_t byteHash(uint64_t h,unsigned char b) { return (h^b)*UINT64_C(1099511628211); }
static uint64_t integerHash(uint64_t h,int n) { for(int i=0;i<4;++i) h=byteHash(h,(unsigned(n)>>(i*8))&255); return h; }
struct InspectBridge : NetherBridgeFeature {
    StructureStart* start() { REQUIRE(cachedStructures.size()==1); return cachedStructures.begin()->second; }
};
static int key(int x,int y,int z) { return (x*256+z)*128+y; }
static bool standable(Level& level,int x,int y,int z) {
    if(x<1 || z<1 || x>=255 || z>=255 || y<2 || y>=125) return false;
    int below=level.getTile(x,y-1,z);
    if(below!=Tile::netherBrick->id && below!=Tile::stairs_netherBricks->id) return false;
    AABB bb(x+0.2f,float(y),z+0.2f,x+0.8f,y+1.8f,z+0.8f);
    return level.getCubes(NULL,bb).empty();
}
static void traversal(Level& level,ChestTileEntity* chest,const std::vector<MobSpawnerTileEntity*>& spawners) {
    std::queue<int> q; std::set<int> seen;
    for(int dx=-1;dx<=1;++dx) for(int dz=-1;dz<=1;++dz)
        if(standable(level,chest->x+dx,chest->y,chest->z+dz)) {
            int k=key(chest->x+dx,chest->y,chest->z+dz); seen.insert(k); q.push(k);
        }
    REQUIRE(!q.empty());
    const int dirs[][2]={{1,0},{-1,0},{0,1},{0,-1}};
    while(!q.empty()) {
        int k=q.front();q.pop(); int y=k%128,z=(k/128)%256,x=k/(128*256);
        for(auto& d:dirs) for(int dy=-1;dy<=1;++dy) {
            int xx=x+d[0],yy=y+dy,zz=z+d[1],kk=key(xx,yy,zz);
            if(seen.count(kk) || !standable(level,xx,yy,zz)) continue;
            // Raised landings require clearance for a real player's jump, not
            // merely two disjoint empty cells on either side of a low roof.
            if(dy>0 && !level.isEmptyTile(x,y+2,z)) continue;
            if(dy<0 && !level.isEmptyTile(xx,yy+2,zz)) continue;
            seen.insert(kk);q.push(kk);
        }
    }
    REQUIRE(seen.size()>40);
    for(auto* sp:spawners) {
        bool reached=false;
        for(int dx=-2;dx<=2;++dx) for(int dz=-2;dz<=2;++dz)
            for(int y=sp->y-1;y<=sp->y+1;++y) if(seen.count(key(sp->x+dx,y,sp->z+dz))) reached=true;
        if(!reached) fprintf(stderr,"unreachable spawner %d,%d,%d visited=%zu chest=%d,%d,%d\n",sp->x,sp->y,sp->z,seen.size(),chest->x,chest->y,chest->z);
        REQUIRE(reached);
    }
    printf("PASS fortress traversal reachable_landings=%zu spawners=%zu\n",seen.size(),spawners.size());
}
static int livingType(Level& level,int type) {
    int n=0;for(auto* e:level.entities) if(e && !e->removed && e->isAlive() && e->getEntityTypeId()==type) ++n;return n;
}
static void spawnerTicks(Level& level,MobSpawnerTileEntity* sp) {
    REQUIRE(sp->entityType==MobTypes::Blaze);
    level.difficulty=2; sp->spawnDelay=9;
    // No player: no cooldown progress and no spawn.
    sp->tick(); REQUIRE(sp->spawnDelay==9); REQUIRE(livingType(level,MobTypes::Blaze)==0);
    Player* p=new Player(&level,false); p->moveTo(sp->x+1.5f,sp->y+1.0f,sp->z+1.5f,0,0); REQUIRE(level.addEntity(p));
    level.difficulty=0; sp->tick(); REQUIRE(sp->spawnDelay==9);
    level.difficulty=2; p->moveTo(sp->x+20.5f,sp->y,sp->z+0.5f,0,0); sp->tick(); REQUIRE(sp->spawnDelay==9);
    p->moveTo(sp->x+1.5f,sp->y+1.0f,sp->z+1.5f,0,0);
    sp->tick(); REQUIRE(sp->spawnDelay==8);
    // Verify engine tile-entity dispatch, not only direct method calls.
    int before=sp->spawnDelay; level.tickEntities(); REQUIRE(sp->spawnDelay==before-1);
    sp->spawnDelay=0;
    for(int i=0;i<200 && livingType(level,MobTypes::Blaze)==0;++i) sp->tick();
    REQUIRE(livingType(level,MobTypes::Blaze)>0); REQUIRE(sp->spawnDelay>=200 && sp->spawnDelay<800);
    for(int i=0;i<50;++i) { sp->spawnDelay=0;sp->tick(); }
    REQUIRE(livingType(level,MobTypes::Blaze)<=6);
    // Fill the local cap using real factory-created entities, never a mock list.
    while(livingType(level,MobTypes::Blaze)<6) {
        Mob* mob=MobFactory::CreateMob(MobTypes::Blaze,&level); mob->moveTo(sp->x+2.5f,sp->y,sp->z+2.5f,0,0); REQUIRE(level.addEntity(mob));
    }
    sp->spawnDelay=0; sp->tick(); REQUIRE(livingType(level,MobTypes::Blaze)==6); REQUIRE(sp->spawnDelay>=200);
    // Global enemy cap (independent of the local same-type cap).
    std::vector<Entity*> added;
    while(level.countInstanceOfBaseType(MobTypes::BaseEnemy)<60) {
        Mob* mob=MobFactory::CreateMob(MobTypes::Zombie,&level); mob->moveTo(8,90,8,0,0); REQUIRE(level.addEntity(mob));added.push_back(mob);
    }
    int total=level.entities.size();sp->spawnDelay=0;sp->tick(); REQUIRE(int(level.entities.size())==total);REQUIRE(sp->spawnDelay>=200);
    // Remove spawned test enemies before collision rejection test.
    std::vector<Entity*> copy=level.entities;
    for(auto* e:copy) if(e!=p) { level.detachEntityForTransfer(e);delete e; }
    REQUIRE(livingType(level,MobTypes::Blaze)==0);
    std::map<int,int> old;
    for(int x=sp->x-5;x<=sp->x+5;++x) for(int z=sp->z-5;z<=sp->z+5;++z)
        for(int y=sp->y-2;y<=sp->y+3;++y) {
            if(x==sp->x && y==sp->y && z==sp->z) continue;
            // Preserve special blocks in nearby fortress pieces.
            if(level.getTileEntity(x,y,z)) continue;
            old[key(x,y,z)]=level.getTile(x,y,z);level.setTileNoUpdate(x,y,z,Tile::netherBrick->id);
        }
    sp->spawnDelay=0;
    for(int i=0;i<100;++i) sp->tick();
    REQUIRE(livingType(level,MobTypes::Blaze)==0);
    for(auto kv:old) { int k=kv.first;level.setTileNoUpdate(k/(128*256),k%128,(k/128)%256,kv.second); }
    level.detachEntityForTransfer(p);delete p;
    sp->spawnDelay=137;sp->setChanged();
    CompoundTag tag;REQUIRE(sp->save(&tag));
    TileEntity* loaded=TileEntity::loadStatic(&tag);auto* restored=dynamic_cast<MobSpawnerTileEntity*>(loaded);
    REQUIRE(restored && restored->spawnDelay==137 && restored->entityType==MobTypes::Blaze && restored->spawnCount==4 && restored->minSpawnDelay==200 && restored->maxSpawnDelay==800);
    delete restored;
    printf("PASS native spawner dispatch/proximity/difficulty/collision/local+global caps/NBT\n");
}
static void rotations(Level& level) {
    for(int dir=0;dir<4;++dir) {
        Random random(77); std::list<StructurePiece*> pieces;
        auto* bridge=NetherBridgePieces::BridgeStraight::createPiece(&pieces,&random,128,100,128,dir,1);
        REQUIRE(bridge);BoundingBox* box=bridge->getBoundingBox();
        std::set<std::pair<int,int> > transformed;
        for(int x=0;x<5;++x) for(int z=0;z<19;++z) {
            int wx=bridge->getWorldX(x,z),wz=bridge->getWorldZ(x,z);
            REQUIRE(box->isInside(wx,box->y0,wz)); transformed.insert({wx,wz});
        }
        REQUIRE(transformed.size()==95);
        for(int x=box->x0/16;x<=box->x1/16;++x) for(int z=box->z0/16;z<=box->z1/16;++z) {
            BoundingBox clip(x*16,z*16,x*16+15,z*16+15);REQUIRE(bridge->postProcess(&level,&random,&clip));
        }
        for(int z=0;z<19;++z) {
            int wx=bridge->getWorldX(2,z),wy=bridge->getWorldY(5),wz=bridge->getWorldZ(2,z);
            REQUIRE(level.getTile(wx,wy-1,wz)==Tile::netherBrick->id);
            REQUIRE(standable(level,wx,wy,wz));
        }
        const int highTowardsMinusLocalZ[]={3,0,2,1};
        REQUIRE(bridge->getOrientationData(Tile::stairs_netherBricks->id,2)==highTowardsMinusLocalZ[dir]);
        delete bridge;
    }
    printf("PASS all four rotations: bijective in-box transforms, clipped stamping, continuous native collision-free corridor and stair metadata\n");
}
static uint64_t stateHash(Level& level) {
    uint64_t h=UINT64_C(14695981039346656037);
    for(int cx=0;cx<16;++cx) for(int cz=0;cz<16;++cz) {
        LevelChunk* c=level.getChunk(cx,cz);REQUIRE(c && c->getBlockData());
        unsigned char* b=c->getBlockData();for(int i=0;i<32768;++i)h=byteHash(h,b[i]);
        for(int x=0;x<16;++x)for(int z=0;z<16;++z)for(int y=0;y<128;++y)h=byteHash(h,c->getData(x,y,z));
    }
    std::map<int,TileEntity*> specials;
    for(auto* te:level.tileEntities) if(te && !te->isRemoved()) {
        REQUIRE(specials.insert({key(te->x,te->y,te->z),te}).second);
    }
    for(auto kv:specials) {
        TileEntity* te=kv.second;h=integerHash(h,kv.first);h=integerHash(h,te->type);
        if(auto* sp=dynamic_cast<MobSpawnerTileEntity*>(te)) {h=integerHash(h,sp->entityType);h=integerHash(h,sp->spawnDelay);}
        if(auto* chest=dynamic_cast<ChestTileEntity*>(te)) for(int i=0;i<27;++i) {
            ItemInstance* item=chest->getItem(i);h=integerHash(h,item?item->id:0);h=integerHash(h,item?item->count:0);h=integerHash(h,item?item->getAuxValue():0);
        }
    }
    return h;
}
int main(int argc,char**argv) {
    REQUIRE(argc==5);setbuf(stdout,NULL);
    long seed=strtol(argv[1],NULL,10);int order=atoi(argv[2]);std::string mode=argv[3],path=argv[4];
    Mth::initMth();Material::initMaterials();Tile::initTiles();Biome::initBiomes();Item::initItems();TileEntity::initTileEntities();MobCategory::initMobCategories();
    // This fails without genuine shared registration. Never patch registry flags
    // in the harness or instantiate a replacement spawner instead of production.
    REQUIRE(Tile::isEntityTile[Tile::mobSpawner->id]);
    LevelStorage* storage=mode=="check"?static_cast<LevelStorage*>(new MemoryLevelStorage()):new ExternalFileLevelStorage("nether-fortress",path);
    // Historical loot/traversal/save regression intentionally pins policy 0.
    LevelSettings settings(seed,GameType::Survival);settings.setNativeNetherGenerationVersion(0);
    Level* level=new Level(storage,"nether-fortress",settings,LGV_ORIGINAL,new HellDimension());
    std::vector<std::pair<int,int> > positions;
    for(int x=0;x<16;++x) for(int z=0;z<16;++z) positions.push_back({x,z});
    if(order==1)std::reverse(positions.begin(),positions.end());
    if(order==2){Random r(711);for(size_t i=positions.size()-1;i>0;--i)std::swap(positions[i],positions[r.nextInt(i+1)]);}
    for(auto p:positions) {LevelChunk* c=level->getChunk(p.first,p.second);REQUIRE(c && c->isAt(p.first,p.second));}
    if(mode=="read") {
        level->loadEntities();uint64_t expected=0;std::ifstream in(path+"/expected-state");in>>expected;REQUIRE(in.good() || in.eof());REQUIRE(expected);
        uint64_t actual=stateHash(*level);if(actual!=expected)fprintf(stderr,"reload expected=%016llx actual=%016llx\n",(unsigned long long)expected,(unsigned long long)actual);
        REQUIRE(actual==expected);printf("PASS production disk chunks+special-block inventory/type/cooldown reload %016llx\n",(unsigned long long)actual);return 0;
    }
    InspectBridge inspect;inspect.apply(NULL,level,0,0,NULL,0);StructureStart* start=inspect.start();BoundingBox* bb=start->getBoundingBox();
    REQUIRE(bb->x0>0 && bb->z0>0 && bb->x1<255 && bb->z1<255 && bb->y0>0 && bb->y1<127);
    for(auto* piece:*start->getPieces()) {BoundingBox* b=piece->getBoundingBox();REQUIRE(b->x0>0 && b->z0>0 && b->x1<255 && b->z1<255);REQUIRE(b->y0>0 && b->y1<127);}
    std::vector<MobSpawnerTileEntity*> spawners;std::vector<ChestTileEntity*> chests;int glow=0;
    for(int x=0;x<256;++x)for(int z=0;z<256;++z)for(int y=0;y<128;++y) {
        int t=level->getTile(x,y,z);if(t==Tile::lightGem->id)++glow;
        if(t==Tile::mobSpawner->id) {auto* sp=dynamic_cast<MobSpawnerTileEntity*>(level->getTileEntity(x,y,z));REQUIRE(sp);REQUIRE(inspect.isInsideFeature(x,y,z));spawners.push_back(sp);}
        if(t==Tile::chest->id) {auto* chest=dynamic_cast<ChestTileEntity*>(level->getTileEntity(x,y,z));REQUIRE(chest);chests.push_back(chest);}
    }
    REQUIRE(glow>0);REQUIRE(!spawners.empty());REQUIRE(chests.size()==1);
    int stacks=0;
    for(int slot=0;slot<27;++slot) {ItemInstance* item=chests[0]->getItem(slot);if(!item || item->count<=0)continue;++stacks;REQUIRE(item->id>0 && item->id<512 && Item::items[item->id]);REQUIRE(item->count<=item->getMaxStackSize());}
    REQUIRE(stacks>=2 && stacks<=4);
    traversal(*level,chests[0],spawners);
    // Read the real terrain source's dimension and fortress spawn tables.
    auto normal=level->getRandomMobSpawnAt(MobCategory::monster,0,60,0);(void)normal;
    for(auto& m:Biome::hell->getMobs(MobCategory::monster))REQUIRE(m.mobClassId==MobTypes::Ghast || m.mobClassId==MobTypes::PigZombie || m.mobClassId==MobTypes::LavaSlime);
    uint64_t original=stateHash(*level);printf("HASH fortress seed=%ld %016llx\n",seed,(unsigned long long)original);
    if(mode=="check") {printf("PASS production fortress pieces=%zu loot_stacks=%d glowstone=%d\n",start->getPieces()->size(),stacks,glow);return 0;}
    REQUIRE(mode=="write");
    spawnerTicks(*level,spawners[0]);rotations(*level);
    // Re-stamp an existing special-block chunk: preserve cooldown/inventory.
    int chestSlot=-1;for(int i=0;i<27;++i)if(chests[0]->getItem(i) && chests[0]->getItem(i)->count>0){chestSlot=i;break;}REQUIRE(chestSlot>=0);
    chests[0]->clearSlot(chestSlot);chests[0]->setChanged();
    inspect.postProcess(level,NULL,chests[0]->x/16,chests[0]->z/16);
    REQUIRE(!chests[0]->getItem(chestSlot) || chests[0]->getItem(chestSlot)->count==0);
    REQUIRE(spawners[0]->spawnDelay==137);
    std::vector<LevelChunk*> chunks;for(int x=0;x<16;++x)for(int z=0;z<16;++z)chunks.push_back(level->getChunk(x,z));
    auto* disk=dynamic_cast<ExternalFileLevelStorage*>(storage);REQUIRE(disk);disk->saveAll(level,chunks);level->saveGame();
    uint64_t expected=stateHash(*level);std::ofstream out(path+"/expected-state");out<<expected<<'\n';out.close();REQUIRE(out.good());
    delete level;delete storage;
    printf("PASS production save completed %016llx\n",(unsigned long long)expected);
}
