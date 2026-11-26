// Fresh production objects required. argv[1]: reference_nether_generation.py output directory.
#include "world/level/Level.h"
#include "world/level/LevelSettings.h"
#include "world/level/dimension/HellDimension.h"
#include "world/level/storage/MemoryLevelStorage.h"
#include "world/level/levelgen/HellRandomLevelSource.h"
#include "world/level/material/Material.h"
#include "world/level/tile/Tile.h"
#include "world/level/biome/Biome.h"
#include "world/entity/MobCategory.h"
#include "world/item/Item.h"
#include "util/Mth.h"
#include <fstream>
#include <climits>
#include <cstdio>
#include <cstdlib>
#include <vector>
#define REQUIRE(c) do { if(!(c)) {std::fprintf(stderr,"FAIL %s:%d %s\n",__FILE__,__LINE__,#c);std::exit(1);} } while(0)
struct NativeNetherGenerationFinishProbe {
 static const std::vector<unsigned char>& base(HellRandomLevelSource& g,int x,int z) { return g.getBaseTerrain(x,z); }
 static bool legacy(HellRandomLevelSource& g) { return g.generationPolicy==NetherGenerationPolicy::LegacyCandidate && !g.referenceTerrain; }
};
struct InspectReferenceBridge:NetherBridgeFeature {
 bool selected(int x,int z) {return isFeatureChunk(x,z,false);}
};
int main(int argc,char**argv) {
 REQUIRE(argc==2);
 Mth::initMth(); Material::initMaterials();Tile::initTiles();Biome::initBiomes();Item::initItems();MobCategory::initMobCategories();
 REQUIRE(netherGenerationPolicyFromSaved(-1)==NetherGenerationPolicy::LegacyCandidate);
 REQUIRE(netherGenerationPolicyFromSaved(0)==NetherGenerationPolicy::LegacyCandidate);
 REQUIRE(netherGenerationPolicyFromSaved(99)==NetherGenerationPolicy::LegacyCandidate);
 REQUIRE(netherGenerationPolicyFromSaved(1)==NetherGenerationPolicy::ReferenceFiniteV1);
 std::ifstream gold(std::string(argv[1])+"/reference-terrain-caves.bin",std::ios::binary);
 std::ifstream origins(std::string(argv[1])+"/reference-fortress-origins.txt"); REQUIRE(gold && origins);
 const long seeds[]={0,1,12345,987654321,-1,LONG_MIN};
 const int chunks[][2]={{0,0},{0,15},{15,0},{15,15},{7,7},{8,8},{8,9},{3,12},{14,14}};
 for(long seed:seeds) {
  MemoryLevelStorage storage;
  Level level(&storage,"reference-generation-disposable",LevelSettings(seed,GameType::Survival),LGV_ORIGINAL,new HellDimension());
  HellRandomLevelSource legacy(&level,seed);
  REQUIRE(NativeNetherGenerationFinishProbe::legacy(legacy));
  HellRandomLevelSource corrected(&level,seed,NetherGenerationPolicy::ReferenceFiniteV1);
  std::vector<unsigned char> expected(32768);
  for(auto& p:chunks) {
   gold.read(reinterpret_cast<char*>(expected.data()),expected.size());REQUIRE(gold.gcount()==32768);
   REQUIRE(NativeNetherGenerationFinishProbe::base(corrected,p[0],p[1])==expected);
  }
  long savedSeed;int x,z;origins>>savedSeed>>x>>z; REQUIRE(origins && savedSeed==seed);
  InspectReferenceBridge bridge; bridge.setGenerationPolicy(NetherGenerationPolicy::ReferenceFiniteV1);bridge.setLevel(&level);
  int found=0;
  for(int cx=0;cx<16;++cx) for(int cz=0;cz<16;++cz) if(bridge.selected(cx,cz)) {REQUIRE(cx==x && cz==z);++found;}
  REQUIRE(found==1);
 }
 REQUIRE(gold.peek()==std::char_traits<char>::eof());
 std::puts("PASS production version defaults, 54 independent reference terrain+cave chunks and six forced origins");
}
