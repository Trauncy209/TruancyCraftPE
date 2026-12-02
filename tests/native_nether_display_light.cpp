#include "native_nether_lifecycle_fixture.h"
#include "world/level/Region.h"
#include "world/level/LightLayer.h"
#include "world/level/dimension/NativeNetherBrightness.h"
#include "reference_nether_display.h"
int main(){
 initNativeFixture();auto* l=new Level(new MemoryLevelStorage(),"nether-display",LevelSettings(12345L,GameType::Creative),LGV_ORIGINAL,Dimension::getNew(-1));l->setUpdateLights(false);
 for(int cx=3;cx<=5;++cx)for(int cz=3;cz<=5;++cz)l->getChunk(cx,cz);
 Region region(l,63,0,63,81,127,81);
 l->setTile(70,70,70,0);l->setBrightness(LightLayer::Sky,70,70,70,0);l->skyDarken=0;
 for(int light=0;light<16;++light){
  float input=l->dimension->brightnessRamp[light],expected=referenceNetherDisplay(l,light);
  assert(std::abs(NativeNetherBrightness::display(input)-expected)<1e-6f);
  l->setBrightness(LightLayer::Block,70,70,70,light);
  printf("DISPLAY block=%d input=%.6f reference=%.6f level=%.6f region=%.6f\n",light,input,expected,l->getBrightness(70,70,70),region.getBrightness(70,70,70));
  assert(std::abs(l->getBrightness(70,70,70)-input)<1e-6f&&"AI/gameplay must keep raw brightness, not display composition");
  assert(std::abs(region.getBrightness(70,70,70)-expected)<1e-6f&&"terrain mesh skips final Nether lightmap composition");
 }
 assert(l->dimension->brightnessRamp[0]==.1f&&l->dimension->brightnessRamp[15]==1.f);
 auto* over=new Level(new MemoryLevelStorage(),"overworld-control",LevelSettings(12345L,GameType::Creative),LGV_ORIGINAL);over->setUpdateLights(false);over->getChunk(4,4);over->skyDarken=15;over->setTile(70,70,70,0);over->setBrightness(LightLayer::Block,70,70,70,0);over->setBrightness(LightLayer::Sky,70,70,70,0);
 assert(std::abs(over->getBrightness(70,70,70)-over->dimension->brightnessRamp[0])<1e-6f);
 puts("PASS all 16 native Nether terrain display intensities match pinned reference mean RGB; AI/gameplay brightness, raw ramps and Overworld brightness unchanged");
}
