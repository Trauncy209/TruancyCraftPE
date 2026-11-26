#pragma once
#include "NetherJavaRandom.h"
#include "../../../util/Random.h"
// Bridge-local dispatch: no util/Random or Overworld behavior is changed.
class NetherBridgeRandomScope {
    ReferenceNether::Random* previous;
public:
    static thread_local ReferenceNether::Random* active;
    explicit NetherBridgeRandomScope(ReferenceNether::Random* rng):previous(active) { active=rng; }
    ~NetherBridgeRandomScope() { active=previous; }
    NetherBridgeRandomScope(const NetherBridgeRandomScope&)=delete;
    NetherBridgeRandomScope& operator=(const NetherBridgeRandomScope&)=delete;
};
inline int netherBridgeNextInt(Random* legacy,int bound) { return NetherBridgeRandomScope::active ? NetherBridgeRandomScope::active->nextInt(bound) : legacy->nextInt(bound); }
inline int netherBridgeNextInt(Random* legacy) { return NetherBridgeRandomScope::active ? NetherBridgeRandomScope::active->nextInt() : legacy->nextInt(); }

inline float netherBridgeNextFloat(Random* legacy) {return NetherBridgeRandomScope::active ? NetherBridgeRandomScope::active->nextFloat() : legacy->nextFloat();}
