#ifndef TCPE_NATIVE_PORTAL_FORCER_H
#define TCPE_NATIVE_PORTAL_FORCER_H

#include "../Level.h"
#include "../LevelConstants.h"
#include "../storage/LevelData.h"
#include "../tile/Tile.h"
#include "../material/Material.h"
#include "../../entity/player/Player.h"
#include <algorithm>
#include <cmath>
#include <limits>

// Bounded-world version of the reference PortalForcer. Terrain, not a transient
// link table, is authoritative, so links also work after a process restart.
class PortalForcer {
    static bool passable(Level* l, int x, int y, int z) {
        const int id = l->getTile(x,y,z);
        return id == 0 || id == Tile::portalTile->id;
    }
    static bool safe(Level* l, int x, int y, int z) {
        return y > 1 && y < Level::DEPTH-3 &&
            l->isSolidBlockingTile(x,y-1,z) &&
            passable(l,x,y,z) && passable(l,x,y+1,z) && passable(l,x,y+2,z);
    }
    static bool valid(Level* l, int x, int y, int z, int dx, int dz) {
        for (int u=-1;u<=2;++u) for (int v=-1;v<=3;++v) {
            if ((u==-1||u==2)&&(v==-1||v==3)) continue; // optional frame corners
            const int expected=(u==-1||u==2||v==-1||v==3)?Tile::obsidian->id:Tile::portalTile->id;
            if(l->getTile(x+u*dx,y+v,z+u*dz)!=expected)return false;
        }
        return true;
    }
public:
    static float clamp(Level* l, float coordinate) {
        const bool infinite=l->getLevelData()->getGeneratorVersion()==LGV_INFINITE;
        const float low=infinite?-Level::MAX_LEVEL_SIZE+5.f:5.f;
        const float high=infinite?Level::MAX_LEVEL_SIZE-6.f:LEVEL_WIDTH-6.f;
        return std::max(low,std::min(high,coordinate));
    }
    // Finds the closest intact portal with a safe standing position. A broken
    // plane or a portal with lava/solid blocks at its exit is not an arrival.
    static bool find(Level* l, float px,float py,float pz, Vec3& result, int searchRadius = -1) {
        const bool infinite=l->getLevelData()->getGeneratorVersion()==LGV_INFINITE;
        const int low=infinite?-Level::MAX_LEVEL_SIZE:0;
        const int high=infinite?Level::MAX_LEVEL_SIZE:LEVEL_WIDTH;
        const int radius=searchRadius>=0?searchRadius:(l->dimension->id==-1?48:128);
        double best=std::numeric_limits<double>::max();
        for(int x=std::max(low+1,int(std::floor(px))-radius);x<std::min(high-2,int(std::floor(px))+radius+1);++x)
        for(int z=std::max(low+1,int(std::floor(pz))-radius);z<std::min(high-2,int(std::floor(pz))+radius+1);++z)
        for(int y=2;y<Level::DEPTH-4;++y) {
            if(l->getTile(x,y,z)!=Tile::portalTile->id)continue;
            for(int axis=0;axis<2;++axis) {
                int dx=axis==0, dz=axis==1;
                if(!valid(l,x,y,z,dx,dz))continue;
                for(int side=-1;side<=1;side+=2) {
                    int sx=x+dz*side,sz=z+dx*side;
                    if(!safe(l,sx,y,sz))continue;
                    double d=(sx+.5-px)*(sx+.5-px)+(y-py)*(y-py)+(sz+.5-pz)*(sz+.5-pz);
                    if(d<best){best=d;result=Vec3(sx+.5f,float(y),sz+.5f);}
                }
            }
        }
        return best!=std::numeric_limits<double>::max();
    }
    static bool prepare(Level* l,float px,float py,float pz,Vec3& result) {
        px=clamp(l,px);pz=clamp(l,pz);
        if(find(l,px,py,pz,result))return true;
        const int x=int(std::floor(px)),z=int(std::floor(pz));
        int chosen=-1;float best=std::numeric_limits<float>::max();
        // Prefer a cavern with natural support. If absent, carve a protected
        // arrival chamber, never replacing the bedrock floor or ceiling.
        for(int y=8;y<Level::DEPTH-8;++y) {
            bool bedrock=false;
            for(int a=-2;a<=3&&!bedrock;++a)for(int b=-2;b<=2&&!bedrock;++b)
            for(int h=-1;h<=4;++h)if(l->getTile(x+a,y+h,z+b)==Tile::unbreakable->id){bedrock=true;break;}
            if(bedrock)continue;
            float score=std::abs(y-std::max(32.f,std::min(110.f,py)))+(safe(l,x,y,z)?0.f:128.f);
            if(score<best){best=score;chosen=y;}
        }
        if(chosen<0)return false;
        int y=chosen;
        // Complete floor/headroom, roof and lava-facing retaining walls.
        // Leave cavern-facing sides open; do not imprison the player inside an
        // obsidian box. Solid rock outside remains normally mineable terrain.
        for(int a=-2;a<=3;++a)for(int b=-2;b<=2;++b)for(int h=-1;h<=4;++h) {
            bool shell=h==-1||h==4;
            if(a==-2) shell=shell||l->getMaterial(x+a-1,y+h,z+b)->isLiquid();
            if(a==3) shell=shell||l->getMaterial(x+a+1,y+h,z+b)->isLiquid();
            if(b==-2) shell=shell||l->getMaterial(x+a,y+h,z+b-1)->isLiquid();
            if(b==2) shell=shell||l->getMaterial(x+a,y+h,z+b+1)->isLiquid();
            l->setTileNoUpdate(x+a,y+h,z+b,shell?Tile::obsidian->id:0);
        }
        for(int u=-1;u<=2;++u)for(int v=-1;v<=3;++v)
            l->setTileNoUpdate(x+u,y+v,z,(u==-1||u==2||v==-1||v==3)?Tile::obsidian->id:Tile::portalTile->id);
        for(int a=-2;a<=3;++a)for(int b=-2;b<=2;++b)for(int h=-1;h<=4;++h)
            l->sendTileUpdated(x+a,y+h,z+b);
        result=Vec3(x+.5f,float(y),z+1.5f);
        return safe(l,x,y,z+1)&&valid(l,x,y,z,1,0);
    }
};
#endif
