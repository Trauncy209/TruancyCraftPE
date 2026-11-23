#include "client/sound/SoundEngine.h"
#include "client/sound/NetherAudioBridge.h"
#include "client/Minecraft.h"
#include "client/Options.h"
#include <AL/al.h>
#include <AL/alc.h>
#include <cassert>
#include <cstdio>
#include <cstdint>
#include <cmath>
#include <vector>
class ProbeMinecraft: public Minecraft {public: ProbeMinecraft():Minecraft(){} };
int main(){
    setbuf(stdout,nullptr);Mth::initMth();
    Minecraft* mc=new ProbeMinecraft();Options options;options.sound=1;
    SoundEngine engine(16);engine.init(mc,&options);
    assert(alcGetCurrentContext());
    SoundRepository bank;registerNetherSounds(bank);
    const char* events[]={"mob.blaze.breathe","mob.blaze.hit","mob.blaze.death","mob.ghast.moan","mob.ghast.scream","mob.ghast.death","mob.ghast.fireball","mob.ghast.charge","mob.slime.small","mob.slime.big","mob.slime.attack","mob.magmacube.small","mob.magmacube.big","mob.magmacube.jump","portal.portal","portal.travel","portal.trigger","fire.ignite","mob.slime","mob.slimeattack"};
    for(const char* event:events){
        SoundDesc sample;assert(bank.get(event,sample));assert(sample.channels==1&&sample.byteWidth==2&&sample.frameRate==22050&&sample.size>200&&sample.length()>.01f&&sample.length()<30);
        auto wav=netherSoundWav(sample);assert(wav.size()==size_t(sample.size)+44);
        assert(std::string(wav.begin(),wav.begin()+4)=="RIFF"&&std::string(wav.begin()+8,wav.begin()+12)=="WAVE");
        assert(netherPlayCommand(event)=="play|-1|tcpe:"+std::string(event)+"|"+netherSoundFiles().at(event));
        const int16_t* p=reinterpret_cast<const int16_t*>(sample.frames);double sum=0;int peak=0;
        for(int n=0;n<sample.numFrames;++n){sum+=double(p[n])*p[n];peak=std::max(peak,std::abs(int(p[n])));}
        double rms=std::sqrt(sum/sample.numFrames);assert(peak>100&&rms>10);
        for(ALuint source=1;source<1024;++source)if(alIsSource(source))alSourceStop(source);
        engine.playUI(event,1,1);
        int voices=0;ALint bytes=0,rate=0;
        for(ALuint source=1;source<1024;++source)if(alIsSource(source)){
            ALint state=0;alGetSourcei(source,AL_SOURCE_STATE,&state);if(state!=AL_PLAYING)continue;
            ++voices;ALint buffer=0;alGetSourcei(source,AL_BUFFER,&buffer);assert(buffer);alGetBufferi(buffer,AL_SIZE,&bytes);alGetBufferi(buffer,AL_FREQUENCY,&rate);
        }
        assert(voices==1&&bytes==sample.size&&rate==sample.frameRate);assert(alGetError()==AL_NO_ERROR);
        std::printf("AUDIO %s bytes=%d rate=%d peak=%d rms=%.1f active_native_voice=%d\n",event,bytes,rate,peak,rms,voices);
    }
    std::puts("PASS 18 real sample events + 2 legacy action aliases decoded/registered/playUI-to-OpenAL (null sink; no listening claim)");
    std::_Exit(0);
}
