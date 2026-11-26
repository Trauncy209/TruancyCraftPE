#include "../src/client/sound/Native4jSampleBank.h"
#include "../src/client/sound/Native4jCueBank.h"
#include <AL/al.h>
#include <AL/alc.h>
#include <fstream>
#include <iterator>
#include <cassert>
#include <iostream>
class CueFixturePlatform:public AppPlatform {
    std::string root;
public:
    explicit CueFixturePlatform(const std::string& r):root(r){}
    BinaryBlob readAssetFile(const std::string& path)override {
        std::ifstream f(root+"/"+path,std::ios::binary);if(!f)return BinaryBlob();
        std::vector<unsigned char> bytes((std::istreambuf_iterator<char>(f)),{});
        auto* p=new unsigned char[bytes.size()];std::copy(bytes.begin(),bytes.end(),p);return BinaryBlob(p,int(bytes.size()));
    }
};
int main(int argc,char**argv) {
    assert(argc==2);CueFixturePlatform platform(argv[1]);Native4jSampleBank bank;SoundRepository repo;
    bank.load(&platform,repo);assert(bank.entries().size()==55); // original raw bank contract unchanged
    std::map<std::string,char*> original;
    for(const auto& e:bank.entries())original[e.first]=e.second->desc.frames;
    bank.loadCueSamples(&platform,repo);
    bank.load(&platform,repo);bank.loadCueSamples(&platform,repo);
    for(const auto& e:original){SoundDesc d;assert(repo.get(e.first,d)&&d.frames==e.second);}
    auto manifest=platform.readAssetFile("sounds/native4j/cues.tsv");assert(manifest.data&&manifest.size>0);
    std::string text(manifest.data,manifest.data+manifest.size);delete[] manifest.data;
    Native4jCueBank cues;assert(cues.load(text));
    ALCdevice* device=alcOpenDevice(nullptr);assert(device);ALCcontext* context=alcCreateContext(device,nullptr);assert(context&&alcMakeContextCurrent(context));
    unsigned memberships=0,stereoMemberships=0;
    for(const auto& line:Native4jCueBank::split(text,'\n')) {
        if(line=="native4j-cues-v1")continue;
        const auto cueName=Native4jCueBank::split(line,'\t')[0];
        const auto* cue=cues.find(cueName);assert(cue);
        for(const auto& w:cue->waves) {
            SoundDesc d;assert(repo.get(w.id,d));assert(d.isValid()&&(d.channels==1||d.channels==2)&&d.byteWidth==2&&d.size>0);
            assert(d.size==d.numFrames*d.channels*d.byteWidth);
            if(d.channels==2){assert(cueName=="portal_travel"||cueName=="portal_trigger");++stereoMemberships;}
            assert(bank.androidCommand(w.id).find("play|-1|"+w.id+"|sounds/java/")==0);
            ALuint buffer=0,source=0;alGenBuffers(1,&buffer);alBufferData(buffer,d.channels==1?AL_FORMAT_MONO16:AL_FORMAT_STEREO16,d.frames,d.size,d.frameRate);assert(alGetError()==AL_NO_ERROR);
            ALint size=0,rate=0,channels=0,bits=0;alGetBufferi(buffer,AL_SIZE,&size);alGetBufferi(buffer,AL_FREQUENCY,&rate);alGetBufferi(buffer,AL_CHANNELS,&channels);alGetBufferi(buffer,AL_BITS,&bits);assert(size==d.size&&rate==d.frameRate&&channels==d.channels&&bits==16);
            alGenSources(1,&source);alSourcei(source,AL_BUFFER,buffer);alSourcePlay(source);assert(alGetError()==AL_NO_ERROR);
            alSourceStop(source);alDeleteSources(1,&source);alDeleteBuffers(1,&buffer);++memberships;
        }
    }
    assert(stereoMemberships==2);
    alcMakeContextCurrent(nullptr);alcDestroyContext(context);alcCloseDevice(device);
    std::cout<<"PASS "<<memberships<<" verified cue-wave memberships: actual platform load, stable original PCM, additive/repeated loads, Android keys, real OpenAL upload/play\n";
}
