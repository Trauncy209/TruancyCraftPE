#ifndef TCPE_POTION_BREWING_H
#define TCPE_POTION_BREWING_H
#include <vector>
#include <string>
// Native legacy (4jcraft simplified brewing) damage-value encoding, not modern recipes.
struct NativePotionEffect {
    int id, duration, amplifier;
    NativePotionEffect(int i=0,int d=0,int a=0):id(i),duration(d),amplifier(a){}
    bool operator==(const NativePotionEffect& b) const {return id==b.id&&duration==b.duration&&amplifier==b.amplifier;}
};
class PotionBrewing {
public:
    static const int BREW_TICKS=400;
    static const char* formula(int ingredient);
    static int applyBrew(int brew,const std::string& formula);
    static int mix(int brew,int ingredient);
    static std::vector<NativePotionEffect> effects(int brew);
    static bool changes(int brew,int ingredient);
    static bool isThrowable(int brew) {return (brew&16384)!=0;}
};
#endif
