#pragma once
#include "../../../world/entity/Mob.h"
#include "../../../world/level/Level.h"
#include "../../../util/Mth.h"
#include <algorithm>
// Pinned reference GameRenderer::getNightVisionScale and TitleUpdate/res/colours.xml.
// Do not inject native effects into Java-server presentation.
inline float nativeNightVision(const Mob* mob,float partial) {
 if(!mob||!mob->level||mob->level->isJavaServerLevel())return 0;
 for(const auto& e:mob->potionEffects.entries())if(e.id==16&&e.duration>0)
  return e.duration>200?1.f:.7f+Mth::sin(std::max(0.f,e.duration-partial)*3.141592654f*.05f)*.3f;
 return 0;
}
inline bool nativeInvisible(Entity* entity) {
 Mob* mob=dynamic_cast<Mob*>(entity);
 return mob&&mob->level&&!mob->level->isJavaServerLevel()&&mob->potionEffects.has(14);
}
inline unsigned nativePotionColor(int value) {
 static const unsigned colors[]={0,0x7cafc6,0x5a6c81,0xd9c043,0x4a4217,0x932423,0xf82423,0x430a09,0x786297,0x551d4a,0xcd5cab,0x99453a,0xe49a3a,0x2e5299,0x7f8392,0x1f1f23,0x1f1fa1,0x587653,0x484d48,0x4e9331};
 auto effects=PotionBrewing::effects(value);float r=0,g=0,b=0,count=0;
 for(const auto& e:effects)if(e.id>0&&e.id<20){unsigned c=colors[e.id];for(int potency=0;potency<=e.amplifier;++potency){r+=float((c>>16)&255)/255.f;g+=float((c>>8)&255)/255.f;b+=float(c&255)/255.f;++count;}}
 return count>0?(int((r/count)*255.f)<<16)|(int((g/count)*255.f)<<8)|int((b/count)*255.f):0x385dc6;
}
