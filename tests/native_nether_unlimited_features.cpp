#include "native_nether_lifecycle_fixture.h"
#include "world/level/chunk/ChunkCache.h"
#include "world/level/levelgen/NetherBridgeFeature.h"
#include "world/level/levelgen/StructureStart.h"
#include "world/level/levelgen/StructurePiece.h"
#include "world/level/levelgen/BoundingBox.h"
struct OldDimensionMetadata:MemoryLevelStorage {
    LevelData data;
    OldDimensionMetadata():data(LevelSettings(12345L,GameType::Survival),"old-dimension",LGV_ORIGINAL) {}
    LevelData* prepareLevel(Level*) override {return &data;}
};
struct InspectUnlimitedBridge:NetherBridgeFeature {
    std::pair<int,int> first() {assert(!cachedStructures.empty());return cachedStructures.begin()->first;}
    void validate() {
        assert(!cachedStructures.empty());
        for(auto& entry:cachedStructures) {
            assert(entry.second&&entry.second->getPieces()->size()>1);
            assert(entry.second->getBoundingBox()->x0<0&&entry.second->getBoundingBox()->z1>256);
        }
    }
};
int main() {
    initNativeFixture();
    OldDimensionMetadata old;
    Level migrated(&old,"old-dimension",LevelSettings(12345L,GameType::Survival),LGV_INFINITE,Dimension::getNew(-1));
    migrated.setUpdateLights(false);migrated.isGeneratingTerrain=true;
    assert(migrated.getLevelData()->getGeneratorVersion()==LGV_INFINITE);
    auto* cache=dynamic_cast<ChunkCache*>(migrated.getChunkSource());assert(cache&&cache->fits(-20,41));
    InspectUnlimitedBridge bridge;bridge.setGenerationPolicy(NetherGenerationPolicy::ReferenceFiniteV1);
    bridge.apply(migrated.getChunkSource(),&migrated,-20,41,NULL,0);bridge.validate();
    auto origin=bridge.first();migrated.isGeneratingTerrain=false;
    size_t bricks=0;
    for(int cx=origin.first-1;cx<=origin.first+2;++cx)for(int cz=origin.second-1;cz<=origin.second+2;++cz) {
        LevelChunk* chunk=migrated.getChunk(cx,cz);assert(chunk&&chunk->isAt(cx,cz)&&chunk->terrainPopulated);
        for(int x=0;x<16;++x)for(int z=0;z<16;++z)for(int y=32;y<100;++y)if(chunk->getTile(x,y,z)==112)++bricks;
    }
    assert(bricks>128);
    assert(!migrated.getChunkSource()->getMobsAt(MobCategory::monster,-315,64,661).empty());
    assert(PortalForcer::clamp(&migrated,-315.5f)==-315.5f&&PortalForcer::clamp(&migrated,661.5f)==661.5f);
    MemoryLevelStorage remoteStorage;
    Level remote(&remoteStorage,"network",LevelSettings(12345L,GameType::Survival),LGV_INFINITE,Dimension::getNew(-1));
    remote.isClientSide=true;remote.setUpdateLights(false);
    auto* network=dynamic_cast<ChunkCache*>(remote.getChunkSource());assert(network);
    assert(!network->hasChunkNow(-20,41));network->getChunk(-20,41);assert(!network->hasChunkNow(-20,41));
    LevelChunk* negative=network->create(-20,41);assert(negative&&negative->isAt(-20,41));
    assert(network->hasChunkNow(-20,41)&&network->getChunk(-20,41)==negative);
    InspectUnlimitedBridge oldProfile;oldProfile.setGenerationPolicy(NetherGenerationPolicy::LegacyCandidate);
    oldProfile.apply(migrated.getChunkSource(),&migrated,8,8,NULL,0);
    Random oldSelect(12345);oldSelect.nextInt();int oldPick=oldSelect.nextInt(25);
    assert(oldProfile.first()==std::make_pair(5+oldPick%5,5+oldPick/5));
    printf("PASS saved finite DIM-1 metadata adopts parent Unlimited mode, remote fortress graph/stamping (%zu bricks), legacy unlimited selector, exterior mobs/portal coordinates, negative network cache\n",bricks);
}
