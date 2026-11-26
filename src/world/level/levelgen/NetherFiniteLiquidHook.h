#pragma once
class Level;
class Random;
namespace ReferenceNether {
// Hook has no effect unless a profile1 population spring scope installs it.
// Used at the TOP of LiquidTileDynamic::tick, before any legacy random call.
struct FiniteLiquidHook {
    ::Level* level;
    void* context;
    void (*tick)(void*,int,int,int,::Random*);
    void (*fizz)(::Level*,int,int,int);
};
inline FiniteLiquidHook*& finiteLiquidHook() {
    static thread_local FiniteLiquidHook* hook=0;
    return hook;
}
inline bool dispatchFiniteLiquid(::Level* level,int tile,int x,int y,int z,::Random* r) {
    FiniteLiquidHook* hook=finiteLiquidHook();
    if(!hook || hook->level!=level || tile!=10) return false;
    hook->tick(hook->context,x,y,z,r);
    return true;
}
}
