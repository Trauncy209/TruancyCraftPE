#ifndef TCPE_NETHER_AUDIO_BRIDGE_H
#define TCPE_NETHER_AUDIO_BRIDGE_H
#include "NetherSoundBank.h"
#include <set>
#include <vector>
// PCM and WAV payloads use identical samples on native OpenAL and Android.
inline std::vector<unsigned char> netherSoundWav(const SoundDesc& sound) {
    std::vector<unsigned char> out;out.reserve(sound.size+44);
    auto text=[&](const char* p){out.insert(out.end(),p,p+4);};
    auto le=[&](unsigned value,int n){for(int i=0;i<n;++i)out.push_back(value>>(8*i));};
    text("RIFF");le(sound.size+36,4);text("WAVE");text("fmt ");le(16,4);le(1,2);le(sound.channels,2);
    le(sound.frameRate,4);le(sound.frameRate*sound.channels*2,4);le(sound.channels*2,2);le(16,2);
    text("data");le(sound.size,4);out.insert(out.end(),sound.frames,sound.frames+sound.size);return out;
}
inline std::string netherPlayCommand(const std::string& event) {
    auto found=netherSoundFiles().find(event);if(found==netherSoundFiles().end())return {};
    return "play|-1|tcpe:"+event+"|"+found->second;
}
#endif
