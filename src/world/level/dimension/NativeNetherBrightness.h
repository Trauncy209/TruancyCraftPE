#ifndef TCPE_NATIVE_NETHER_BRIGHTNESS_H
#define TCPE_NATIVE_NETHER_BRIGHTNESS_H
#include <algorithm>
// The reference's dimension ramp is a LIGHTMAP INPUT, not its displayed light.
// Port the steady (no flicker/effect), sky=0 Nether lightmap composition into
// the legacy native renderer's scalar brightness interface. Preserve the raw
// dimension ramp for generation/reference logic. RGB warmth is not represented
// by this scalar adapter; use mean RGB, not an arbitrary gamma/fullbright boost.
namespace NativeNetherBrightness {
inline float display(float ramp){
 const float skyDarken=0.2f; // fixed Hell time 0.5, getSkyDarken() minimum
 const float sky=0.1f*(skyDarken*0.95f+0.05f);
 const float skyRG=sky*(skyDarken*0.65f+0.35f);
 const float block=ramp*1.5f;
 float channels[]={skyRG+block,skyRG+block*((block*0.6f+0.4f)*0.6f+0.4f),sky+block*(block*block*0.6f+0.4f)};
 float sum=0;
 for(float value:channels){
  value=value*0.96f+0.03f;
  value=std::min(1.f,value); // reference gamma=0 clamping before final remap
  value=value*0.96f+0.03f;
  sum+=std::max(0.f,std::min(1.f,value));
 }
 return sum/3.f;
}
}
#endif
