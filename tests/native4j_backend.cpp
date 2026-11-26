#include <string>
#include <vector>
#include <list>
#include <sstream>
#include <map>
#include <set>
#include <memory>
#include <fstream>
#include <iterator>
#include <iostream>
#include <cstring>
#include <cmath>
#include <cassert>
#define private public
#include "../src/platform/audio/SoundSystemAL.h"
#undef private
#include "../src/client/sound/Sound.h"
void stopJavaSounds(SoundSystemAL*,const std::string&,int);
static unsigned le(const std::vector<char>& b,size_t p,unsigned n){assert(p+n<=b.size());unsigned v=0;for(unsigned i=0;i<n;++i)v|=unsigned((unsigned char)b[p+i])<<(8*i);return v;}
static float prop(ALuint s,ALenum p){float v=-99;alGetSourcef(s,p,&v);return v;}
static ALint state(ALuint s){ALint v;alGetSourcei(s,AL_SOURCE_STATE,&v);return v;}
int main(int argc,char**argv) {
    assert(argc==2);std::ifstream in(argv[1],std::ios::binary);assert(in);
    std::vector<char> wav((std::istreambuf_iterator<char>(in)),{});
    assert(wav.size()>44&&!std::memcmp(wav.data(),"RIFF",4)&&!std::memcmp(wav.data()+8,"WAVE",4));
    unsigned channels=0,width=0,rate=0;size_t offset=0,bytes=0;
    for(size_t p=12;p+8<=wav.size();) {
        unsigned n=le(wav,p+4,4);assert(n<=wav.size()-p-8);
        if(!std::memcmp(wav.data()+p,"fmt ",4)) {assert(n>=16&&le(wav,p+8,2)==1);channels=le(wav,p+10,2);rate=le(wav,p+12,4);width=le(wav,p+22,2)/8;}
        if(!std::memcmp(wav.data()+p,"data",4)){offset=p+8;bytes=n;}
        p+=8+n+(n&1);
    }
    assert(channels==1&&width==2&&rate>0&&bytes>0&&offset>0);
    SoundDesc sample(wav.data()+offset,int(bytes),channels,width,rate);
    SoundSystemAL backend;assert(backend.isAvailable()&&backend._sourceCount>=3);
    auto clean=[&](){for(int i=0;i<backend._sourceCount;++i)alSourceStop(backend._sources[i]);};
    auto play=[&](const std::string& tag,float gain,float pitch,float distance){clean();sample.name=tag;backend.playAt(sample,distance,0,0,gain,pitch);auto s=backend._sources[0];assert(state(s)==AL_PLAYING);assert(alGetError()==AL_NO_ERROR);return s;};
    auto s=play("@native4j|30|native4j.sample.resident.34",10,.9,15);
    assert(prop(s,AL_REFERENCE_DISTANCE)==0&&prop(s,AL_MAX_DISTANCE)==30&&prop(s,AL_ROLLOFF_FACTOR)==1);
    assert(prop(s,AL_GAIN)==10&&std::abs(prop(s,AL_PITCH)-.9)<.00001f);
    stopJavaSounds(&backend,"",255);assert(state(s)==AL_PLAYING);
    s=play("@java|4|test:java|24",.5,1.1,12);
    assert(prop(s,AL_REFERENCE_DISTANCE)==0&&prop(s,AL_MAX_DISTANCE)==24&&prop(s,AL_ROLLOFF_FACTOR)==1);
    stopJavaSounds(&backend,"",8);assert(state(s)==AL_PLAYING);
    stopJavaSounds(&backend,"test:java",4);assert(state(s)==AL_STOPPED);
    // Same source re-used by native must lose stale Java stop identity.
    s=play("@native4j|16|native4j.sample.resident.27",2,1,8);
    assert(prop(s,AL_REFERENCE_DISTANCE)==0&&prop(s,AL_MAX_DISTANCE)==16&&prop(s,AL_ROLLOFF_FACTOR)==1);
    assert(prop(s,AL_GAIN)==2);
    stopJavaSounds(&backend,"test:java",255);assert(state(s)==AL_PLAYING);
    stopJavaSounds(&backend,"",255);assert(state(s)==AL_PLAYING);
    s=play("step.stone",.5,1,0);
    assert(prop(s,AL_REFERENCE_DISTANCE)==5&&prop(s,AL_MAX_DISTANCE)==16&&prop(s,AL_ROLLOFF_FACTOR)==6);
    // Both directions of native/Java tag transition preserve Java semantics.
    s=play("@java|8|test:again|40",1,1,0);stopJavaSounds(&backend,"",8);assert(state(s)==AL_STOPPED);
    assert(backend._buffers.size()==1); // tags do not duplicate PCM buffer uploads
    backend.destroy();assert(backend._buffers.empty()&&alGetError()==AL_NO_ERROR);
    std::cout<<"PASS real-WAV OpenAL: native30/16, gain10/2, pitch, reused-voice tags, Java StopSound isolation, buffer ownership\n";
}
