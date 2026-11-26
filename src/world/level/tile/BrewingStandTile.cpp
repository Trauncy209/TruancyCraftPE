#include "BrewingStandTile.h"
#include "entity/BrewingStandTileEntity.h"
#include "../Level.h"
#include "../material/Material.h"
#include "../../entity/player/Player.h"
#include "../../entity/item/ItemEntity.h"
BrewingStandTile::BrewingStandTile(int id):EntityTile(id,Material::metal) {
    tex=157;setShape(0,0,0,1,2.f/16,1);
}
TileEntity* BrewingStandTile::newTileEntity() {return new BrewingStandTileEntity();}
bool BrewingStandTile::use(Level* l,int x,int y,int z,Player* p) {
    if(l->isJavaServerLevel())return false;
    if(l->isClientSide)return true;
    BrewingStandTileEntity* stand=dynamic_cast<BrewingStandTileEntity*>(l->getTileEntity(x,y,z));
    if(stand&&stand->stillValid(p))p->openBrewingStand(stand);
    return true;
}
void BrewingStandTile::addAABBs(Level* l,int x,int y,int z,const AABB* box,std::vector<AABB>& boxes) {
    setShape(7.f/16,0,7.f/16,9.f/16,14.f/16,9.f/16);
    EntityTile::addAABBs(l,x,y,z,box,boxes);
    setShape(0,0,0,1,2.f/16,1);EntityTile::addAABBs(l,x,y,z,box,boxes);
}
void BrewingStandTile::animateTick(Level* l,int x,int y,int z,Random* r) {
    l->addParticle(PARTICLETYPE(smoke),x+.4f+r->nextFloat()*.2f,y+.7f+r->nextFloat()*.3f,z+.4f+r->nextFloat()*.2f,0,0,0);
}
void BrewingStandTile::onRemove(Level* l,int x,int y,int z) {
    if(!l->isClientSide) {
        BrewingStandTileEntity* stand=dynamic_cast<BrewingStandTileEntity*>(l->getTileEntity(x,y,z));
        if(stand)for(int s=0;s<4;++s) {
            ItemInstance item=stand->removeItem(s,64);
            if(!item.isNull()&&item.count>0)l->addEntity(new ItemEntity(l,x+.5f,y+.25f,z+.5f,item));
        }
    }
    EntityTile::onRemove(l,x,y,z);
}
