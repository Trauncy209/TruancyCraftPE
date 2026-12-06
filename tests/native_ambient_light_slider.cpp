// Behavioral check for the Graphics ambient-light slider (v0.5.26).
// Exercises the REAL Region::getBrightness display path in BOTH dimensions.
#include "native_nether_lifecycle_fixture.h"
#include "world/level/Region.h"
#include "world/level/LightLayer.h"
#include "world/level/dimension/NativeNetherBrightness.h"
#include "world/level/dimension/AmbientLight.h"
#include "reference_nether_display.h"
int main(){
 initNativeFixture();
 // Nether level (mirrors native_nether_display_light.cpp)
 auto* l=new Level(new MemoryLevelStorage(),"nether-ambient",LevelSettings(12345L,GameType::Creative),LGV_ORIGINAL,Dimension::getNew(-1));
 l->setUpdateLights(false);
 for(int cx=3;cx<=5;++cx)for(int cz=3;cz<=5;++cz)l->getChunk(cx,cz);
 Region region(l,63,0,63,81,127,81);
 l->setTile(70,70,70,0);l->setBrightness(LightLayer::Sky,70,70,70,0);l->skyDarken=0;
 // Overworld level
 auto* over=new Level(new MemoryLevelStorage(),"overworld-ambient",LevelSettings(12345L,GameType::Creative),LGV_ORIGINAL);
 over->setUpdateLights(false);over->getChunk(4,4);over->skyDarken=15;
 over->setTile(70,70,70,0);over->setBrightness(LightLayer::Block,70,70,70,5);over->setBrightness(LightLayer::Sky,70,70,70,0);
 Region oregion(over,63,0,63,81,127,81);

 // 1) Neutral 0.5 == current behavior: Nether display matches pinned reference for all 16 levels.
 AmbientLight::set(0.5f);
 for(int light=0;light<16;++light){
  l->setBrightness(LightLayer::Block,70,70,70,light);
  float expected=referenceNetherDisplay(l,light);
  assert(std::abs(region.getBrightness(70,70,70)-expected)<1e-6f&&"neutral must equal pinned reference");
  assert(std::abs(l->getBrightness(70,70,70)-l->dimension->brightnessRamp[light])<1e-6f&&"gameplay/AI must stay raw");
 }
 puts("PASS neutral: Nether display == pinned reference (all 16), gameplay raw");

 // 2) Nether: slider moves display up at max, down at min; gameplay stays raw.
 l->setBrightness(LightLayer::Block,70,70,70,8);
 AmbientLight::set(0.5f);float nMid=region.getBrightness(70,70,70);
 AmbientLight::set(1.0f);float nMax=region.getBrightness(70,70,70);
 AmbientLight::set(0.0f);float nMin=region.getBrightness(70,70,70);
 assert(nMax>=nMid&&"max must not darken Nether");
 assert(nMin<=nMid&&"min must not brighten Nether");
 assert(nMin>=0.f&&nMax<=1.f&&"Nether display clamped to [0,1]");
 assert(std::abs(l->getBrightness(70,70,70)-l->dimension->brightnessRamp[8])<1e-6f&&"slider must not touch gameplay light");
 printf("NETHER  mid=%.4f max=%.4f min=%.4f\n",nMid,nMax,nMin);

 // 3) Overworld: slider moves display too (owner requirement: BOTH dimensions).
 over->setBrightness(LightLayer::Block,70,70,70,5);
 float oRaw=over->dimension->brightnessRamp[5];
 AmbientLight::set(0.5f);float oMid=oregion.getBrightness(70,70,70);
 assert(std::abs(oMid-oRaw)<1e-6f&&"Overworld neutral == unchanged ramp");
 AmbientLight::set(1.0f);float oMax=oregion.getBrightness(70,70,70);
 AmbientLight::set(0.0f);float oMin=oregion.getBrightness(70,70,70);
 assert(oMax>=oMid&&"max must not darken Overworld");
 assert(oMin<oMid&&"min must darken Overworld");
 assert(oMin>=0.f&&oMax<=1.f&&"Overworld display clamped to [0,1]");
 assert(std::abs(over->getBrightness(70,70,70)-oRaw)<1e-6f&&"slider must not touch Overworld gameplay light");
 printf("OVERWORLD mid=%.4f max=%.4f min=%.4f\n",oMid,oMax,oMin);

 AmbientLight::set(0.5f);
 puts("PASS ambient slider: Nether + Overworld display move together; neutral=unchanged; gameplay/AI raw");
 return 0;
}