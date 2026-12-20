#include "PotionBrewing.h"
#include <cmath>
const char* PotionBrewing::formula(int id) {
    switch(id) {
    case 372:return "+4&!13";
    case 353:return "-0+1-2-3&4-4+13";
    case 370:return "+0-1-2-3&4-4+13";
    case 375:return "-0-1+2-3&4-4+13";
    case 376:return "-0+3-4+13";
    case 382:return "+0-1+2-3&4-4+13";
    case 377:return "+0-1-2+3&4-4+13";
    case 396:return "-0+1+2-3+13&4-4";
    case 378:return "+0+1-2-3&4-4+13";
    case 331:return "-5+6-7";
    case 348:return "+5-6-7";
    case 289:return "+14";
    default:return "";
    }
}
int PotionBrewing::applyBrew(int brew,const std::string& f) {
    // Reference applyBrewBit: failed requirements reset the intermediate brew,
    // then evaluation CONTINUES (not an early return).
    bool neg=false,inv=false,required=false,has=false;
    int bit=0;
    for(size_t i=0;i<=f.size();++i) {
        char c=i<f.size()?f[i]:'+';
        if(c>='0'&&c<='9') {bit=bit*10+c-'0';has=true;continue;}
        if(has) {
            if(bit<0||bit>14)return brew&32767;
            if(required) {if(((brew&(1<<bit))!=0)==inv)brew=0;}
            else if(neg)brew&=~(1<<bit);
            else if(inv)brew^=1<<bit;
            else brew|=1<<bit;
            bit=0;has=neg=inv=required=false;
        }
        if(c=='-')neg=true;
        if(c=='!')inv=true;
        if(c=='&')required=true;
    }
    return brew&32767;
}
int PotionBrewing::mix(int brew,int ingredient) {return applyBrew(brew,formula(ingredient))&0x60ff;}
std::vector<NativePotionEffect> PotionBrewing::effects(int brew) {
    std::vector<NativePotionEffect> out;
    // Reduced exactly from PotionBrewing::staticCtor's simplified formulas.
    const int kind=brew&15;
    int id=0;bool amplify=false;double modifier=1;
    switch(kind) {
    case 1:id=10;amplify=true;modifier=.25;break;
    case 2:id=1;amplify=true;break;
    case 3:id=12;break;
    case 4:id=19;amplify=true;modifier=.25;break;
    case 5:id=6;amplify=true;break;
    case 6:id=16;break;
    case 7:id=9;modifier=.25;break; // confusion/nausea, 4jcraft durationModifier .25
    case 8:id=18;modifier=.5;break;
    case 9:id=5;amplify=true;break;
    case 10:id=2;modifier=.5;break;
    case 12:id=7;amplify=true;break;
    case 14:id=14;break;
    default:return out;
    }
    const int amp=amplify&&((brew&32)!=0)?1:0;
    int duration=1;
    if(id!=6&&id!=7) {
        duration=(brew&64)?9600:3600;
        duration=(int)std::floor((duration>>amp)*modifier+.5);
        if(isThrowable(brew))duration=(int)std::floor(duration*.75+1.0);
    }
    out.push_back(NativePotionEffect(id,duration,amp));return out;
}
bool PotionBrewing::changes(int brew,int ingredient) {
    if(!*formula(ingredient))return false;
    const int result=mix(brew,ingredient);
    if(!isThrowable(brew)&&isThrowable(result))return true;
    const std::vector<NativePotionEffect> old=effects(brew),next=effects(result);
    if(brew>0&&old.empty()&&next.empty())return false;
    // Pinned PotionItem caches a distinct pointer-list per damage value;
    // BrewingStandTileEntity compares those pointers, NOT effect values.
    // Different aux values with equivalent effects can therefore still brew.
    if(!old.empty()&&next.empty())return false;
    return brew!=result;
}
