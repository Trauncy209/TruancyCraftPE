#include "../src/client/sound/Native4jCueBank.h"
#include <cassert>
#include <fstream>
#include <iostream>
#include <iterator>
#include <random>
int main(int argc,char** argv) {
    assert(argc==2);std::ifstream f(argv[1]);assert(f);
    std::string text((std::istreambuf_iterator<char>(f)),{});
    Native4jCueBank bank;assert(bank.load(text));
    assert(Native4jCueBank::mapped("mob.ghast.affectionate scream"));
    assert(!Native4jCueBank::mapped("mob.ghast.fake"));
    assert(!Native4jCueBank::mapped("minecraft:entity.ghast.ambient"));
    assert(!Native4jCueBank::mapped("mob.blaze")); // no invented alias
    for(const auto& line:Native4jCueBank::split(text,'\n')) {
        if(line=="native4j-cues-v1")continue;
        auto fields=Native4jCueBank::split(line,'\t');assert(fields.size()==8);
        const auto* cue=bank.find(fields[0]);assert(cue);
        const auto total=cue->waves.size();
        assert(total>0);
        // Exhaustive stratified first/second draws: membership, seed exclusion,
        // edge endpoints. No assumption of equal weights or filename grouping.
        for(unsigned a=0;a<128;++a)for(unsigned b=0;b<128;++b) {
            double u=(a+.5)/128.,v=(b+.5)/128.;
            auto seed=Native4jCueBank::weighted(*cue,u);
            auto selected=Native4jCueBank::select(*cue,u,v);
            assert(selected<total);
            if(cue->variation==3&&total>1)assert(selected!=seed);
            // Independent fresh plays deliberately may choose the same wave.
            assert(selected==Native4jCueBank::select(*cue,u,v));
        }
        assert(Native4jCueBank::select(*cue,0,0)<total);
        assert(Native4jCueBank::select(*cue,1,1)<total);
        assert(std::isfinite(Native4jCueBank::pitch(*cue,.8f)));
        assert(std::isfinite(Native4jCueBank::pitch(*cue,1.2f)));
    }
    // Explicit selector-only test fixture, NOT decoded/provenance data.
    Native4jCueBank::Cue uneven;uneven.variation=3;
    uneven.waves={{"test-only-a",1},{"test-only-b",3},{"test-only-c",6}};
    assert(Native4jCueBank::weighted(uneven,.099)==0);
    assert(Native4jCueBank::weighted(uneven,.101)==1);
    assert(Native4jCueBank::weighted(uneven,.401)==2);
    assert(Native4jCueBank::select(uneven,.01,0)==1);
    assert(Native4jCueBank::select(uneven,.01,.34)==2);
    std::mt19937 rng(4781);std::uniform_real_distribution<double> unit(0,1);
    unsigned counts[3]={};unsigned repeats=0;size_t last=99;
    for(unsigned i=0;i<200000;++i){auto a=unit(rng),b=unit(rng);size_t n=Native4jCueBank::select(uneven,a,b);++counts[n];repeats+=n==last;last=n;}
    // Probability = sum over seed!=i of P(seed)*P(i|excluded seed).
    const double w[3]={1,3,6};
    for(int i=0;i<3;++i){double expected=0;for(int j=0;j<3;++j)if(i!=j)expected+=(w[j]/10)*(w[i]/(10-w[j]));assert(std::abs(counts[i]/200000.-expected)<.008);}
    assert(repeats>0); // would fail a global no-repeat implementation
    Native4jCueBank::Cue noRpc;noRpc.cents=1200;
    assert(std::abs(Native4jCueBank::pitch(noRpc,.8f)-2.f)<.00001f);
    assert(std::abs(Native4jCueBank::pitch(noRpc,1.2f)-2.f)<.00001f);
    noRpc.cents=0;noRpc.pitchMin=-12;noRpc.pitchMax=12;
    noRpc.pitchCurve={{-12,-1200},{12,1200}};
    assert(std::abs(Native4jCueBank::pitch(noRpc,.8f)-.8f)<.00001f);
    assert(std::abs(Native4jCueBank::pitch(noRpc,1.2f)-1.2f)<.00001f);
    assert(std::abs(Native4jCueBank::pitch(noRpc,4.f)-2.f)<.00001f);
    assert(Native4jCueBank::range("mob.ghast.charge")==30);
    assert(Native4jCueBank::range("fire.fire")==16);
    assert(Native4jCueBank::attenuation(15,30)==.5f);
    assert(Native4jCueBank::attenuation(30,30)==0);
    assert(Native4jCueBank::attenuation(80,30)==0);
    assert(Native4jCueBank::androidGain(10,15,30)==1); // not .5: no preclamp
    assert(Native4jCueBank::androidGain(2,15,30)==1);
    assert(std::abs(Native4jCueBank::androidGain(10,29,30)-1.f/3)<.00001f);
    // Manifest corruption rejects the entire map (no partial authentic claim).
    auto reject=[&](std::string broken){Native4jCueBank b;assert(!b.load(broken));assert(!b.find("fire.fire"));};
    std::string broken=text;auto firstTab=broken.find('\t');auto secondTab=broken.find('\t',firstTab+1);
    assert(firstTab!=std::string::npos&&secondTab!=std::string::npos);
    broken.replace(firstTab+1,secondTab-firstTab-1,"NaN");reject(broken);
    broken=text;broken.replace(firstTab+1,secondTab-firstTab-1,"1junk");reject(broken);
    auto firstLineEnd=text.find('\n',text.find('\n')+1);assert(firstLineEnd!=std::string::npos);
    reject(text+text.substr(text.find('\n')+1,firstLineEnd-text.find('\n'))); // duplicate
    broken=text;auto sampleAt=broken.find("native4j.sample.resident.");assert(sampleAt!=std::string::npos);
    broken.replace(sampleAt,std::string("native4j.sample.resident.").size(),"native4j.sample.streamed.");reject(broken);
    assert(!bank.load("native4j-cues-v1\n"));assert(!bank.find("mob.ghast.moan"));
    assert(!bank.load("unverified\n"));
    std::cout<<"PASS native cue membership, weighted per-new-cue type3, no-RPC pitch, Android attenuation order\n";
}
