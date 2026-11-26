#pragma once
// Authenticated decoded WAV samples only. Gameplay cue membership/weights live
// separately in Native4jCueBank and its verified-XSB-derived data, not filenames.
// Raw IDs retain ONE-based decoder stream numbers; XSB indices are ZERO-based.
#include "JavaSoundBank.h"
#include "SoundRepository.h"
#include "../../AppPlatform.h"
#include <sstream>
class Native4jSampleBank {
    struct Sample { std::vector<unsigned char> bytes; SoundDesc desc; std::string androidPath; };
    std::map<std::string,std::unique_ptr<Sample>> samples;
    static std::vector<unsigned char> asset(AppPlatform* p,const std::string& path) {
        auto data=p->readAssetFile(path); std::vector<unsigned char> result;
        if(data.data && data.size>0 && data.size<=64*1024*1024)
            result.assign(data.data,data.data+data.size);
        delete[] data.data; return result;
    }
    void loadIndex(AppPlatform* platform,SoundRepository& repository,const std::string& manifest) {
        if(!platform)return;
        auto index=asset(platform,manifest);
        std::istringstream input(std::string(index.begin(),index.end()));
        std::string id,path,androidPath; unsigned count=0;
        while(count++<1024 && input>>id>>path>>androidPath) {
            const std::string idPrefix="native4j.sample.resident.",pathPrefix="sounds/native4j/";
            if(id.compare(0,idPrefix.size(),idPrefix)!=0 || path.compare(0,pathPrefix.size(),pathPrefix)!=0 || path.find("..")!=std::string::npos) continue;
            if(samples.count(id))continue; // keep existing PCM pointers/buffer ownership stable
            auto sample=std::unique_ptr<Sample>(new Sample);
            sample->bytes=asset(platform,path); size_t offset=0,bytes=0; int rate=0,channels=0;
            if(!JavaSoundBank::wav(sample->bytes,offset,bytes,rate,channels)) continue;
            sample->desc=SoundDesc(reinterpret_cast<char*>(sample->bytes.data()+offset),int(bytes),channels,2,rate);
            // Existing Android transport accepts content-addressed cache keys only;
            // this does not register/replace any modern Java event definitions.
            if(androidPath.find("sounds/java/")!=0 || androidPath.find("..")!=std::string::npos) continue;
            sample->androidPath=androidPath;
            sample->desc.name=id;
            repository.add(id,sample->desc); samples.emplace(id,std::move(sample));
        }
    }
public:
    void load(AppPlatform* platform,SoundRepository& repository) {
        if(!platform)return;
        if(samples.empty())loadIndex(platform,repository,"sounds/native4j/resident-samples.tsv");
        else for(const auto& item:samples)repository.add(item.first,item.second->desc);
    }
    void loadCueSamples(AppPlatform* platform,SoundRepository& repository) {
        loadIndex(platform,repository,"sounds/native4j/cue-samples.tsv");
    }
    std::string androidCommand(const std::string& id) const {
        auto found=samples.find(id);
        return found==samples.end()?std::string():"play|-1|"+id+"|"+found->second->androidPath;
    }
    const std::map<std::string,std::unique_ptr<Sample>>& entries() const {return samples;}
};
inline Native4jSampleBank& native4jSamples() {static Native4jSampleBank bank;return bank;}
