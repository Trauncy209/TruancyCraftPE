#ifndef TCPE_NETHER_TARGET_H
#define TCPE_NETHER_TARGET_H
#include "../player/Player.h"
#include "../../level/Level.h"
inline Player* nearestNetherTarget(Mob* source,float radius) {
    Player* best=nullptr;float distance=radius*radius;
    for(Player* p:source->level->players) {
        if(!p || p->removed || !p->isAlive() || p->abilities.invulnerable || p->abilities.instabuild) continue;
        float d=source->distanceToSqr(p);if(d<distance){distance=d;best=p;}
    }
    return best;
}
#endif
