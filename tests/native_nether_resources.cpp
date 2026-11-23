#include "world/level/Level.h"
#include "world/level/LevelSettings.h"
#include "world/level/dimension/Dimension.h"
#include "world/level/storage/MemoryLevelStorage.h"
#include "world/level/material/Material.h"
#include "world/level/tile/Tile.h"
#include "world/level/tile/NetherStalkTile.h"
#include "world/level/tile/entity/TileEntity.h"
#include "world/level/tile/entity/FurnaceTileEntity.h"
#include "world/level/biome/Biome.h"
#include "world/entity/item/ItemEntity.h"
#include "world/entity/player/Player.h"
#include "world/item/Item.h"
#include "world/item/ItemInstance.h"
#include "world/item/crafting/Recipes.h"
#include "world/inventory/CraftingContainer.h"
#include "nbt/CompoundTag.h"
#include <cstdio>
#include <cmath>
#include <algorithm>

static int failures=0,checks=0;
static void check(bool ok,const char* message) {
    ++checks; if(!ok) ++failures;
    printf("%s %s\n",ok?"PASS":"FAIL",message);
}
static int drops(Level* l,int id) {
    int n=0; for(Entity* e:l->entities) if(auto* i=dynamic_cast<ItemEntity*>(e))
        if(!i->removed && i->item.id==id) n+=i->item.count;
    return n;
}
static bool recipe(const ItemInstance& result,const std::initializer_list<std::pair<int,ItemInstance>>& ingredients) {
    CraftingContainer slots(3,3);
    for(const auto& i:ingredients) slots.setItem(i.first,i.second);
    Recipe* r=Recipes::getInstance()->getRecipeFor(result);
    return r && r->matches(&slots) && r->assemble(&slots)==result;
}
int main() {
    setbuf(stdout,nullptr);
    Material::initMaterials();Tile::initTiles();Biome::initBiomes();Item::initItems();TileEntity::initTileEntities();Mth::initMth();
    Level* l=new Level(new MemoryLevelStorage(),"resources",LevelSettings(42L,GameType::Survival),LGV_ORIGINAL,Dimension::getNew(-1));
    l->getChunk(0,0);
    for(int x=3;x<15;++x)for(int z=3;z<15;++z)for(int y=85;y<115;++y)l->setTileNoUpdate(x,y,z,0);
    Player* p=new Player(l,false);p->moveTo(13,110,13,0,0);
    for(Item* i:{Item::blazeRod,Item::ghastTear,Item::goldNugget,Item::blazePowder,Item::magmaCream,Item::netherStalkSeeds,Item::netherQuartz,Item::netherbrick})
        check(i && Item::items[i->id]==i && !i->canBeDepleted(),"Nether ingredient registered and non-repairable");
    check(Tile::netherQuartz->getResource(0,&l->random)==Item::netherQuartz->id,"quartz ore drops native quartz item");
    check(recipe(ItemInstance(Item::blazePowder,2),{{0,ItemInstance(Item::blazeRod)}}),"blaze rod crafts two blaze powder");
    check(recipe(ItemInstance(Item::magmaCream),{{0,ItemInstance(Item::blazePowder)},{4,ItemInstance(Item::slimeBall)}}),"powder + slime ball crafts magma cream shapelessly");
    check(!recipe(ItemInstance(Item::magmaCream),{{0,ItemInstance(Item::blazePowder)},{4,ItemInstance(Item::blazePowder)}}),"duplicate ingredient cannot replace missing slime ball");
    check(recipe(ItemInstance(Tile::netherBrick),{{0,ItemInstance(Item::netherbrick)},{1,ItemInstance(Item::netherbrick)},{3,ItemInstance(Item::netherbrick)},{4,ItemInstance(Item::netherbrick)}}),"four smelted Nether bricks craft structural brick block");
    check(recipe(ItemInstance(Tile::quartzBlock),{{0,ItemInstance(Item::netherQuartz)},{1,ItemInstance(Item::netherQuartz)},{3,ItemInstance(Item::netherQuartz)},{4,ItemInstance(Item::netherQuartz)}}),"four quartz craft a quartz block");
    check(recipe(ItemInstance(Item::bucket_empty),{{0,ItemInstance(Item::ironIngot)},{2,ItemInstance(Item::ironIngot)},{4,ItemInstance(Item::ironIngot)}}),"survival bucket recipe matches actual shaped crafting grid");
    l->setTile(6,90,6,Tile::hellSand->id);
    ItemInstance seeds(Item::netherStalkSeeds,2);
    check(seeds.getItem()->useOn(&seeds,p,l,6,90,6,1,0,0,0)&&seeds.count==1&&l->getTile(6,91,6)==Tile::netherStalk->id,"survival wart plants on soul sand and consumes one seed");
    ItemInstance invalid(Item::netherStalkSeeds,2);
    check(!invalid.getItem()->useOn(&invalid,p,l,5,90,5,1,0,0,0)&&invalid.count==2,"wart refuses air substrate without losing items");
    Random random(1234L);
    for(int i=0;i<2000;++i)Tile::netherStalk->tick(l,6,91,6,&random);
    check(l->getData(6,91,6)==3,"wart grows to maturity through real scheduled tick implementation");
    check(Tile::netherStalk->getTexture(0,0)!=Tile::netherStalk->getTexture(0,3),"mature wart uses a distinct growth-stage sprite");
    int before=drops(l,Item::netherStalkSeeds->id);
    Tile::netherStalk->playerDestroy(l,p,6,91,6,3);
    int amount=drops(l,Item::netherStalkSeeds->id)-before;
    check(amount>=2&&amount<=4&&drops(l,Tile::netherStalk->id)==0,"normal virtual player harvest yields two to four wart items, not an inert crop block");
    l->setTile(7,90,6,Tile::hellSand->id);p->abilities.instabuild=true;
    ItemInstance creative(Item::netherStalkSeeds,1);
    check(creative.getItem()->useOn(&creative,p,l,7,90,6,1,0,0,0)&&creative.count==1,"creative wart planting preserves held item");p->abilities.instabuild=false;
    AABB box=*Tile::hellSand->getAABB(l,6,90,6);
    p->xd=1;p->zd=1;Tile::hellSand->entityInside(l,6,90,6,p);
    check(std::fabs(box.y1-90.875f)<.001f&&std::fabs(p->xd-.4f)<.001f&&std::fabs(p->zd-.4f)<.001f,"soul sand has lowered collision and actual movement slowdown");
    l->setTileAndData(8,90,8,Tile::calmLava->id,0);
    ItemInstance bucket(Item::bucket_empty);
    check(bucket.getItem()->useOn(&bucket,p,l,8,90,8,1,0,0,0)&&bucket.id==Item::bucket_lava->id&&l->getTile(8,90,8)==0,"bucket collects a source lava block into real inventory item");
    l->setTile(8,89,8,Tile::netherrack->id);
    check(bucket.getItem()->useOn(&bucket,p,l,8,89,8,1,0,0,0)&&bucket.id==Item::bucket_empty->id&&l->getMaterial(8,90,8)==Material::lava,"lava bucket places lava and returns empty bucket");
    l->setTile(8,90,8,0);
    ItemInstance water(Item::bucket_water);
    check(water.getItem()->useOn(&water,p,l,8,89,8,1,0,0,0)&&water.id==Item::bucket_empty->id&&l->getTile(8,90,8)==0,"water evaporates in Nether and returns empty bucket");
    l->setTile(9,90,9,Tile::furnace->id);
    auto* f=dynamic_cast<FurnaceTileEntity*>(l->getTileEntity(9,90,9));
    check(f!=nullptr,"real furnace block creates registered native furnace entity");
    if(f){
        ItemInstance input(Tile::netherrack,2),fuel(Item::bucket_lava);
        f->setItem(0,&input);f->setItem(1,&fuel);
        for(int i=0;i<200;++i){
            f->tick();
            if(i==0||i==199) printf("FURNACE tick=%d owner=%p resident=%p cook=%d burn=%d slots=%d:%d,%d:%d,%d:%d\n",i,(void*)f,(void*)l->getTileEntity(9,90,9),f->tickCount,f->litTime,f->items[0].id,f->items[0].count,f->items[1].id,f->items[1].count,f->items[2].id,f->items[2].count);
        }
        check(f->getItem(2)->id==Item::netherbrick->id&&f->getItem(2)->count==1,"furnace actually smelts netherrack into Nether brick");
        check(f->getItem(1)->id==Item::bucket_empty->id,"burning lava preserves its empty metal bucket");
        check(FurnaceTileEntity::getBurnDuration(ItemInstance(Item::blazeRod))==2400,"blaze rods are actual furnace fuel");
        CompoundTag saved;bool ok=f->save(&saved);FurnaceTileEntity restored;restored.load(&saved);
        check(ok&&restored.isLit()&&restored.getItem(1)->id==Item::bucket_empty->id&&restored.getItem(2)->id==Item::netherbrick->id,"burning furnace and bucket/result survive NBT round-trip");
        f->litTime=1;f->tick();
        check(l->getTile(9,90,9)==Tile::furnace->id&&l->getTileEntity(9,90,9)==f&&f->items[2].id==Item::netherbrick->id&&f->items[1].id==Item::bucket_empty->id,"extinguishing preserves the same furnace and full storage");
        check(std::count(l->tileEntities.begin(),l->tileEntities.end(),f)==1,"lit transitions do not duplicate the registered furnace tick owner");
        f->setItem(2,NULL);check(f->items[2].isNull(),"furnace null-slot clear is safe");
    }
    // Normal bed use must remove both halves in every orientation without dropping the bed.
    for(int direction=0;direction<4;++direction){
        static const int dx[4]={0,-1,0,1},dz[4]={1,0,-1,0};
        int x=8,z=8,y=106,hx=x+dx[direction],hz=z+dz[direction];
        l->noNeighborUpdate=true;l->setTileAndData(x,y,z,Tile::bed->id,direction);
        l->setTileAndData(hx,y,hz,Tile::bed->id,direction|8);l->noNeighborUpdate=false;
        int oldBedDrops=drops(l,Item::bed->id);
        Tile::bed->use(l,x,y,z,p);
        check(l->getTile(x,y,z)!=Tile::bed->id&&l->getTile(hx,y,hz)!=Tile::bed->id&&drops(l,Item::bed->id)==oldBedDrops,"Nether bed explodes/removes both halves correctly with no duplicated bed drop");
    }
    l->setTile(10,90,10,Tile::netherrack->id);l->setTile(10,91,10,Tile::ice->id);
    Tile::ice->playerDestroy(l,p,10,91,10,0);
    check(l->getTile(10,91,10)==0,"breaking ice cannot create water in ultra-warm Nether");
    printf("RESULT checks=%d failures=%d\n",checks,failures);
    return failures?1:0;
}
