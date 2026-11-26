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
        const bool infinite=l->dimension->id!=-1 && l->getLevelData()->getGeneratorVersion()==LGV_INFINITE;
        const float low=infinite?-Level::MAX_LEVEL_SIZE+5.f:5.f;
        const float high=infinite?Level::MAX_LEVEL_SIZE-6.f:LEVEL_WIDTH-6.f;
        return std::max(low,std::min(high,coordinate));
    }
    // Finds the closest intact portal with a safe standing position. A broken
    // plane or a portal with lava/solid blocks at its exit is not an arrival.
    static bool find(Level* l, float px,float py,float pz, Vec3& result, int searchRadius = -1) {
        const bool infinite=l->dimension->id!=-1 && l->getLevelData()->getGeneratorVersion()==LGV_INFINITE;
        const int low=infinite?-Level::MAX_LEVEL_SIZE:0;
        const int high=infinite?Level::MAX_LEVEL_SIZE:LEVEL_WIDTH;
        const int radius=searchRadius>=0?searchRadius:128;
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
    // Only generated Nether terrain is eligible for the explicit fallback.
    // Valuable blocks/containers and existing portals are never clearance.
    static bool expendable(Level* l,int x,int y,int z) {
        if(l->getTileEntity(x,y,z))return false;
        int id=l->getTile(x,y,z);
        return id==0 || id==Tile::netherrack->id || id==Tile::hellSand->id ||
            id==Tile::gravel->id || id==Tile::lava->id || id==Tile::calmLava->id;
    }
    static bool prepare(Level* l,float px,float py,float pz,Vec3& result) {
        px=clamp(l,px);pz=clamp(l,pz);
        if(find(l,px,py,pz,result))return true;
        const int xc=int(std::floor(px)),zc=int(std::floor(pz));
        const bool infinite=l->dimension->id!=-1 && l->getLevelData()->getGeneratorVersion()==LGV_INFINITE;
        const int low=infinite?-Level::MAX_LEVEL_SIZE+4:4;
        const int high=infinite?Level::MAX_LEVEL_SIZE-5:LEVEL_WIDTH-5;
        int bx=0,by=0,bz=0,bd=0;bool fallback=false,found=false;
        // Reference's 16-block site search with a full 3-D clearance check.
        // Commit nothing until every written block and the landing are valid.
        for(int phase=0;phase<2&&!found;++phase) {
            double best=std::numeric_limits<double>::max();
            for(int x=std::max(low,xc-16);x<=std::min(high,xc+16);++x)
            for(int z=std::max(low,zc-16);z<=std::min(high,zc+16);++z)
            for(int y=2;y<Level::DEPTH-5;++y) {
                if(phase && (y<70 || y>Level::DEPTH-10))continue;
                double d=(x+.5-px)*(x+.5-px)+(y-py)*(y-py)+(z+.5-pz)*(z+.5-pz);
                if(d>=best)continue;
                for(int axis=0;axis<2;++axis) {
                    int dx=axis==0,dz=axis==1,nx=-dz,nz=dx;bool ok=true;
                    for(int u=-1;u<=2&&ok;++u)for(int b=-1;b<=1&&ok;++b)
                    for(int h=-1;h<=3;++h) {
                        int tx=x+u*dx+b*nx,ty=y+h,tz=z+u*dz+b*nz;
                        if(l->getTileEntity(tx,ty,tz)){ok=false;break;}
                        if(phase) {if(!expendable(l,tx,ty,tz)){ok=false;break;}}
                        else if(h<0) {
                            // Floor may support the landing, but frame writes
                            // cannot replace a valuable floor block either.
                            if(!l->isSolidBlockingTile(tx,ty,tz) ||
                                (b==0 && !expendable(l,tx,ty,tz) &&
                                 l->getTile(tx,ty,tz)!=1 && l->getTile(tx,ty,tz)!=2 &&
                                 l->getTile(tx,ty,tz)!=3 && l->getTile(tx,ty,tz)!=12 &&
                                 l->getTile(tx,ty,tz)!=24 && l->getTile(tx,ty,tz)!=80)) {ok=false;break;}
                        } else if(!l->isEmptyTile(tx,ty,tz)){ok=false;break;}
                    }
                    if(!ok)continue;
                    // No arrival directly exposed to a neighboring lava sheet.
                    for(int u=-2;u<=3&&ok;++u)for(int b=-2;b<=2&&ok;++b)
                    if(u==-2||u==3||b==-2||b==2)for(int h=0;h<3;++h)
                        if(l->getMaterial(x+u*dx+b*nx,y+h,z+u*dz+b*nz)->isLiquid()){ok=false;break;}
                    if(ok){best=d;bx=x;by=y;bz=z;bd=axis;fallback=phase!=0;found=true;}
                }
            }
        }
        if(!found)return false;
        const int dx=bd==0,dz=bd==1,nx=-dz,nz=dx;
        const bool old=l->noNeighborUpdate;l->noNeighborUpdate=true;
        if(fallback)for(int u=-1;u<=2;++u)for(int b=-1;b<=1;++b)for(int h=-1;h<=3;++h)
            l->setTileNoUpdate(bx+u*dx+b*nx,by+h,bz+u*dz+b*nz,h<0?Tile::obsidian->id:0);
        for(int u=-1;u<=2;++u)for(int h=-1;h<=3;++h)
            l->setTileNoUpdate(bx+u*dx,by+h,bz+u*dz,(u==-1||u==2||h==-1||h==3)?Tile::obsidian->id:Tile::portalTile->id);
        l->noNeighborUpdate=old;
        for(int u=-1;u<=2;++u)for(int b=-1;b<=1;++b)for(int h=-1;h<=3;++h)
            l->sendTileUpdated(bx+u*dx+b*nx,by+h,bz+u*dz+b*nz);
        result=Vec3(bx+nx+.5f,float(by),bz+nz+.5f);
        return safe(l,bx+nx,by,bz+nz)&&valid(l,bx,by,bz,dx,dz);
    }
};
#endif
