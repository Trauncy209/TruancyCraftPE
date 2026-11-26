// Coordinator: link against the current native world/client objects, run with
// stdout redirected to registry.json. No disk world, network, or save operations.
#include "client/renderer/NativeItemVisuals.h"
#include "client/renderer/NativeBrewingStandVisual.h"
#include "world/level/material/Material.h"
#include "world/entity/MobCategory.h"
#include "world/item/Item.h"
#include "world/level/tile/Tile.h"
#include <cassert>
#include <cstdio>
#include <set>
#include <cmath>
#include <cstring>
static void icons(const std::set<int>& values) {
    bool first=true;for(int v:values){printf("%s%d",first?"":",",v);first=false;}
}
int main() {
    Mth::initMth();Material::initMaterials();MobCategory::initMobCategories();
    Tile::initTiles();Item::initItems();
    using namespace NativeItemVisuals;
    assert(!handles(nullptr,373));
    for(int id=0;id<Item::MAX_ITEMS;++id)assert(!handlesWorld(false,id));
    assert(handlesWorld(true,373));assert(!handlesWorld(true,344));
    assert(layerIcon(373,0,141,0)==141);
    assert(layerIcon(373,0,141,1)==140);
    assert(layerIcon(373,16384,141,1)==154);
    assert(Item::potion->getIcon(0)==140 && Item::potion->getIcon(16384)==154);
    assert(layerColor(373,0,0)==0x385dc6);
    assert(layerColor(373,8194,0)==0x7cafc6);
    assert(layerColor(373,8198,0)==0x1f1fa1);
    assert(layerColor(373,8206,0)==0x7f8392);
    for(int aux=0;aux<32768;++aux) {
        assert(layerColor(373,aux,1)==0xffffff);
        assert(layerColor(373,aux,0)==layerColor(373,aux^16384,0));
        assert(layerIcon(373,aux,141,1)!=Item::egg->getIcon(0));
    }
    using namespace NativeBrewingStandVisual;
    assert(std::strcmp(terrainAtlas(false),"terrain.png")==0);
    assert(std::strcmp(terrainAtlas(true),"native-brewing-terrain.png")==0);
    const float expected[4][6]={{7,0,7,9,14,9},{9,0,5,15,2,11},
                               {2,0,1,8,2,7},{2,0,9,8,2,15}};
    for(int p=0;p<4;++p){Box b=box(p);float v[]={b.x0,b.y0,b.z0,b.x1,b.y1,b.z1};
        for(int c=0;c<6;++c)assert(v[c]==expected[p][c]/16.f);}
    for(int data=0;data<8;++data)for(int index=0;index<3;++index){
        Arm a=arm(index,data);assert(a.x0==.5f&&a.z0==.5f);
        float dx=a.x1-a.x0,dz=a.z1-a.z0;
        assert(std::fabs(dx*dx+dz*dz-.25f)<.00001f);
        assert((a.u1<a.u0)==bool(data&(1<<index)));
        assert(a.v0==9/16.f && a.v1>a.v0);
    }
    printf("{\"schema\":1,\"items\":[");bool first=true;
    for(int id=256;id<Item::MAX_ITEMS;++id)if(Item::items[id]) {
        std::set<int> values;
        // All low metadata variants and every potion metadata value. Other
        // native item overrides mask their icon metadata to the low nibble.
        int limit=id==373?32768:16;
        for(int data=0;data<limit;++data)values.insert(Item::items[id]->getIcon(data));
        printf("%s{\"id\":%d,\"icons\":[",first?"":",",id);icons(values);printf("]}");first=false;
    }
    printf("],\"tiles\":[");first=true;
    for(int id=1;id<Tile::NUM_BLOCK_TYPES;++id)if(Tile::tiles[id]) {
        std::set<int> values;for(int data=0;data<16;++data)for(int face=0;face<6;++face)
            values.insert(Tile::tiles[id]->getTexture(face,data));
        printf("%s{\"id\":%d,\"icons\":[",first?"":",",id);icons(values);printf("]}");first=false;
    }
    printf("],\"brewing_stand_ids\":[");first=true;
    for(int id=1;id<Tile::NUM_BLOCK_TYPES;++id)if(Tile::tiles[id]&&Tile::tiles[id]->getRenderShape()==Tile::SHAPE_BREWING_STAND){
        printf("%s%d",first?"":",",id);first=false;
    }
    printf("]}\n");
}
