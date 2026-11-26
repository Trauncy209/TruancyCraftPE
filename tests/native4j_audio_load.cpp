#include "../src/client/sound/Native4jSampleBank.h"
#include <AL/al.h>
#include <AL/alc.h>
#include <fstream>
#include <iterator>
#include <cassert>
#include <iostream>
class FixturePlatform : public AppPlatform {
public:
    BinaryBlob readAssetFile(const std::string& path) override {
        std::ifstream f("data/"+path,std::ios::binary);
        if(!f) return BinaryBlob();
        std::vector<unsigned char> v((std::istreambuf_iterator<char>(f)),{});
        auto* bytes=new unsigned char[v.size()];std::copy(v.begin(),v.end(),bytes);
        return BinaryBlob(bytes,v.size());
    }
};
int main() {
    FixturePlatform platform;SoundRepository repository; Native4jSampleBank bank;
    bank.load(&platform,repository);assert(bank.entries().size()==55);
    ALCdevice* device=alcOpenDevice(nullptr);assert(device);
    ALCcontext* context=alcCreateContext(device,nullptr);assert(context && alcMakeContextCurrent(context));
    unsigned loaded=0;
    for(const auto& item:bank.entries()) {
        const SoundDesc& d=item.second->desc;
        assert(d.isValid() && d.size==d.numFrames*d.channels*d.byteWidth && d.byteWidth==2);
        assert(d.frameRate>=8000 && d.frameRate<=192000 && d.numFrames>0);
        auto cmd=bank.androidCommand(item.first);
        assert(cmd.find("play|-1|native4j.sample.resident.")==0 && cmd.find("|sounds/java/")!=std::string::npos);
        ALuint buffer=0,source=0;alGenBuffers(1,&buffer);
        alBufferData(buffer,d.channels==1?AL_FORMAT_MONO16:AL_FORMAT_STEREO16,d.frames,d.size,d.frameRate);
        assert(alGetError()==AL_NO_ERROR);
        ALint rate=0,bits=0,channels=0,size=0;alGetBufferi(buffer,AL_FREQUENCY,&rate);alGetBufferi(buffer,AL_BITS,&bits);alGetBufferi(buffer,AL_CHANNELS,&channels);alGetBufferi(buffer,AL_SIZE,&size);
        assert(rate==d.frameRate && bits==16 && channels==d.channels && size==d.size);
        alGenSources(1,&source);alSourcei(source,AL_BUFFER,buffer);alSourcePlay(source);assert(alGetError()==AL_NO_ERROR);
        alSourceStop(source);alDeleteSources(1,&source);alDeleteBuffers(1,&buffer);++loaded;
    }
    alcMakeContextCurrent(nullptr);alcDestroyContext(context);alcCloseDevice(device);
    std::cout<<"PASS "<<loaded<<" WAV samples: platform API load, frame/rate/channel semantics, Android command keys, OpenAL null upload/play; NOT cue/weight parity\n";
}
