#pragma once
// Header-only so existing desktop/Android source lists cannot omit the selector.
// cues.tsv is generated ONLY by tools/build_native4j_cues.py from verified XSB/XGS.
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <map>
#include <sstream>
#include <string>
#include <vector>
#include <cstdint>
class Native4jCueBank {
public:
    struct Wave { std::string id; unsigned weight; };
    struct Cue {
        float gain=1, cents=0, pitchMin=0, pitchMax=0;
        int variation=0;
        std::vector<std::pair<float,float>> pitchCurve;
        std::vector<Wave> waves;
    };
    static std::string cueName(std::string event) {
        std::replace(event.begin(),event.end(),'.','_');return event;
    }
    static bool mapped(const std::string& event) {
        static const char* names[]={"fire_fire","fire_ignite","liquid_lava","liquid_lavapop",
            "mob_ghast_affectionate scream","mob_ghast_charge","mob_ghast_death","mob_ghast_fireball","mob_ghast_moan","mob_ghast_scream",
            "mob_zombiepig_zpig","mob_zombiepig_zpigangry","mob_zombiepig_zpigdeath","mob_zombiepig_zpighurt",
            "mob_slime","mob_slimeattack","portal_portal","portal_travel","portal_trigger","random_fizz",
            "mob_blaze_breathe","mob_blaze_death","mob_blaze_hit","mob_magmacube_big","mob_magmacube_jump","mob_magmacube_small"};
        const auto name=cueName(event);for(auto p:names)if(name==p)return true;return false;
    }
    static float range(const std::string& event) {return cueName(event).find("mob_ghast_")==0?30.f:16.f;}
    static float attenuation(float distance,float maximum) {return std::max(0.f,1.f-distance/maximum);}
    static float androidGain(float gain,float distance,float maximum) {
        // SoundPool has a [0,1] gain: attenuate BEFORE its final transport clamp.
        return std::min(1.f,std::max(0.f,gain*attenuation(distance,maximum)));
    }
    static std::vector<std::string> split(const std::string& text,char delimiter) {
        std::vector<std::string> out;std::istringstream in(text);std::string s;
        while(std::getline(in,s,delimiter))out.push_back(s);return out;
    }
    static bool number(const std::string& text,float& result) {
        char* end=nullptr;result=std::strtof(text.c_str(),&end);
        return !text.empty() && end==text.c_str()+text.size() && std::isfinite(result);
    }
    bool load(const std::string& text) {
        cues.clear();std::istringstream input(text);std::string line;
        if(!std::getline(input,line)||line!="native4j-cues-v1")return false;
        std::map<std::string,Cue> parsed;
        while(std::getline(input,line)) {
            auto f=split(line,'\t');if(f.size()!=8||!mapped(f[0])||f[0]!=cueName(f[0])||parsed.count(f[0]))return false;
            Cue c;
            if(!number(f[1],c.gain)||!number(f[2],c.cents)||!number(f[3],c.pitchMin)||!number(f[4],c.pitchMax))return false;
            if(f[6]!="0"&&f[6]!="3")return false;
            c.variation=f[6]=="3"?3:0;
            if(c.gain<0||c.pitchMin>c.pitchMax)return false;
            if(f[5]!="-")for(const auto& point:split(f[5],',')) {
                auto xy=split(point,':');if(xy.size()!=2)return false;
                float x,y;if(!number(xy[0],x)||!number(xy[1],y)||(!c.pitchCurve.empty()&&x<=c.pitchCurve.back().first))return false;
                c.pitchCurve.emplace_back(x,y);
            }
            uint64_t total=0;
            for(const auto& wave:split(f[7],',')) {
                auto iw=split(wave,':');const std::string prefix="native4j.sample.resident.";
                if(iw.size()!=2||iw[0].find(prefix)!=0||iw[0].size()==prefix.size()||iw[0].find_first_not_of("0123456789",prefix.size())!=std::string::npos||iw[1].empty()||iw[1].find_first_not_of("0123456789")!=std::string::npos)return false;
                const auto stream=std::strtoul(iw[0].c_str()+prefix.size(),nullptr,10);
                const auto rawWeight=std::strtoul(iw[1].c_str(),nullptr,10);
                if(!stream||stream>65536||!rawWeight||rawWeight>255)return false;
                unsigned weight=unsigned(rawWeight);
                c.waves.push_back({iw[0],weight});total+=weight;
            }
            if(c.waves.empty()||c.waves.size()>1024||!total)return false;
            parsed.emplace(f[0],c);
        }
        if(parsed.size()!=26)return false;
        cues.swap(parsed);return true;
    }
    const Cue* find(const std::string& event)const {
        auto it=cues.find(cueName(event));return it==cues.end()?nullptr:&it->second;
    }
    static size_t weighted(const Cue& c,double unit,int excluded=-1) {
        uint64_t total=0;for(size_t i=0;i<c.waves.size();++i)if(int(i)!=excluded)total+=c.waves[i].weight;
        if(!total)return 0;
        double ticket=std::max(0.,std::min(unit, std::nextafter(1.,0.)))*double(total);
        for(size_t i=0;i<c.waves.size();++i)if(int(i)!=excluded){if(ticket<c.waves[i].weight)return i;ticket-=c.waves[i].weight;}
        return c.waves.size()-1;
    }
    // FACT_internal.c 730..778: a NEW cue seeds an index, then GetNextWave
    // excludes that seed. No last-index state survives separate plays (loop=0).
    static size_t select(const Cue& c,double initial,double next) {
        const size_t seed=weighted(c,initial);
        return c.variation==3&&c.waves.size()>1?weighted(c,next,int(seed)):seed;
    }
    static float pitch(const Cue& c,float incoming) {
        float cents=c.cents;
        if(!c.pitchCurve.empty()) {
            float x=12.f*std::log2(std::max(incoming,.000001f));
            x=std::max(c.pitchMin,std::min(c.pitchMax,x));
            float y=c.pitchCurve.front().second;
            if(x>=c.pitchCurve.back().first)y=c.pitchCurve.back().second;
            else for(size_t i=1;i<c.pitchCurve.size();++i)if(x<c.pitchCurve[i].first) {
                auto a=c.pitchCurve[i-1],b=c.pitchCurve[i];
                y=a.second+(b.second-a.second)*(std::max(x,a.first)-a.first)/(b.first-a.first);break;
            }
            cents+=y;
        }
        return std::pow(2.f,cents/1200.f);
    }
private:
    std::map<std::string,Cue> cues;
};
inline Native4jCueBank& native4jCues(){static Native4jCueBank bank;return bank;}
