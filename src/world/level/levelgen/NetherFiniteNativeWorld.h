#pragma once
#include "NetherFiniteLava.h"
#include "NetherFiniteLiquidHook.h"
#include "NetherFinitePopulation.h"
#include "../Level.h"
#include "../tile/Tile.h"
#include "../tile/LiquidTileDynamic.h"
#include "../material/Material.h"
namespace ReferenceNether {
static_assert(LEVEL_WIDTH==256 && LEVEL_DEPTH==256 && ::Level::DEPTH==128,"ReferenceFiniteV1 adapter requires native 16x16x128");
// The native map is 16x16 chunks, coordinates [0,256). The reference function
// coordinates are [-128,128), translated by +128 only at the boundary.
// This adapter never fabricates lighting, metadata, or heightmap values.
struct NativeFinitePopulationWorld {
    ::Level* level;
    typedef FiniteLava<NativeFinitePopulationWorld> Lava;
    Lava lava;
    explicit NativeFinitePopulationWorld(::Level* p):level(p),lava(*this) {}
    bool inHorizontalBounds(int x,int z) const {
        if(level->getLevelData()->getGeneratorVersion()==LGV_INFINITE)
            return x>=-::Level::MAX_LEVEL_SIZE&&z>=-::Level::MAX_LEVEL_SIZE&&x<::Level::MAX_LEVEL_SIZE&&z<::Level::MAX_LEVEL_SIZE;
        return x>=0&&z>=0&&x<256&&z<256;
    }
    bool contains(int x,int y,int z) const {return inHorizontalBounds(x,z)&&y>=0&&y<128;}
    int getTile(int x,int y,int z) {return contains(x,y,z)?level->getTile(x,y,z):0;}
    int getData(int x,int y,int z) {return contains(x,y,z)?level->getData(x,y,z):0;}
    const ::Material* material(int x,int y,int z) {return contains(x,y,z)?level->getMaterial(x,y,z) : ::Material::air;}
    bool isLava(int x,int y,int z) {return material(x,y,z)==::Material::lava;}
    bool isWater(int x,int y,int z) {return material(x,y,z)==::Material::water;}
    bool isPortal(int x,int y,int z) {return material(x,y,z)==::Material::portal;}
    bool blocksMotion(int x,int y,int z) {return material(x,y,z)->blocksMotion();}
    bool ultraWarm() {return level->dimension->ultraWarm;}
    bool isEmptyTile(int x,int y,int z) {return getTile(x,y,z)==0;}
    bool setTile(int x,int y,int z,int id) {return contains(x,y,z)&&level->setTile(x,y,z,id);}
    bool setTileNoUpdate(int x,int y,int z,int id) {return contains(x,y,z)&&level->setTileNoUpdate(x,y,z,id);}
    bool setTileAndData(int x,int y,int z,int id,int d) {return contains(x,y,z)&&level->setTileAndData(x,y,z,id,d);}
    bool setTileAndDataNoUpdate(int x,int y,int z,int id,int d) {return contains(x,y,z)&&level->setTileAndDataNoUpdate(x,y,z,id,d);}
    void setData(int x,int y,int z,int d) {if(contains(x,y,z))level->setData(x,y,z,d);}
    void setTilesDirty(int x,int y,int z,int xx,int yy,int zz) {level->setTilesDirty(x,y,z,xx,yy,zz);}
    void updateNeighborsAt(int x,int y,int z,int id) {level->updateNeighborsAt(x,y,z,id);}
    void scheduleLava(int x,int y,int z) {level->addToTickNextTick(x,y,z,10,30);}
    int getHeightmap(int x,int z) {return inHorizontalBounds(x,z)?level->getHeightmap(x,z):0;}
    bool canMushroomSurvive(int x,int y,int z) {
        // Generation reads the actual propagated light, never a zero-light
        // scratch approximation. The queue belongs to this real native Level.
        while(level->updateLights()){}
        return contains(x,y,z) && ::Tile::mushroom1->canSurvive(level,x,y,z);
    }
    void fizz(int x,int y,int z) {LiquidTileDynamic::finiteReferenceFizz(level,x,y,z);}
    static void nativeTick(void* p,int x,int y,int z,::Random* r) {
        NativeFinitePopulationWorld* w=static_cast<NativeFinitePopulationWorld*>(p);
        w->lava.tick(x,y,z,Lava::Draw::from(r));
    }
    void tickSpring(ReferenceNether::Random* r,int x,int y,int z) {
        struct Scope {
            ::Level* level;bool oldInsta;FiniteLiquidHook* oldHook;FiniteLiquidHook hook;
            Scope(NativeFinitePopulationWorld* w):level(w->level),oldInsta(level->instaTick),oldHook(finiteLiquidHook()),hook{level,w,&nativeTick,0} {
                finiteLiquidHook()=&hook;level->instaTick=true;
            }
            ~Scope() {level->instaTick=oldInsta;finiteLiquidHook()=oldHook;}
        } scope(this);
        lava.tick(x,y,z,Lava::Draw::from(r));
    }
};
}
