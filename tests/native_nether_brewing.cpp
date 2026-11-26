// Link against FRESH production objects after brewing-INTEGRATION.md hooks.
// Disposable survival world; never reads/writes owner saves.
#include "world/level/Level.h"
#include "world/level/LevelSettings.h"
#include "world/level/dimension/Dimension.h"
#include "world/level/storage/MemoryLevelStorage.h"
#include "world/level/material/Material.h"
#include "world/level/biome/Biome.h"
#include "world/level/tile/Tile.h"
#include "world/level/tile/entity/BrewingStandTileEntity.h"
#include "world/entity/player/Player.h"
#include "client/Minecraft.h"
#include "client/gamemode/SurvivalMode.h"
#include "server/ServerPlayer.h"
#include "network/RakNetInstance.h"
#include "world/entity/player/Inventory.h"
#include "world/entity/item/ItemEntity.h"
#include "world/entity/MobCategory.h"
#include "world/entity/EntityFactory.h"
#include "world/item/alchemy/ThrownPotion.h"
#include "world/item/Item.h"
#include "world/item/alchemy/PotionItem.h"
#include "world/item/alchemy/PotionBrewing.h"
#include "world/item/alchemy/NativePotionEffects.h"
#include "world/item/crafting/Recipes.h"
#include "world/inventory/CraftingContainer.h"
#include "world/inventory/BrewingStandMenu.h"
#include "nbt/CompoundTag.h"
#include <cstdio>
#include <cmath>
#include <memory>
static int failures=0,checks=0;
static void check(bool ok,const char* message) {++checks;if(!ok)++failures;printf("%s %s\n",ok?"PASS":"FAIL",message);}
static bool recipe(const ItemInstance& result,std::initializer_list<std::pair<int,ItemInstance>> ingredients) {
    CraftingContainer slots(3,3);for(const auto& i:ingredients)slots.setItem(i.first,i.second);
    Recipe* r=Recipes::getInstance()->getRecipeFor(result);return r&&r->matches(&slots)&&r->assemble(&slots)==result;
}
// Deliberately invokes the virtual Player menu hook from REAL Tile::use,
// without needing a client graphics context. LAN must also test ServerPlayer.
struct BrewingTestGame: Minecraft {};
class SurvivalBrewer:public ServerPlayer {
public:
    std::unique_ptr<BrewingStandMenu> opened;
    static Minecraft* testGame(Level* l) {
        auto* game=new BrewingTestGame();game->gameMode=new SurvivalMode(game);game->level=game->overworldLevel=l;
        l->raknetInstance=game->raknetInstance;return game;
    }
    SurvivalBrewer(Level* l):ServerPlayer(testGame(l),l) {abilities.instabuild=false;inventoryV1=true;}
    using Entity::burn;
    using Entity::lavaHurt;
    void openBrewingStand(BrewingStandTileEntity* s) override {opened.reset(new BrewingStandMenu(s));}
};
static void brew(BrewingStandTileEntity* s,int ingredient) {
    ItemInstance i(ingredient,1,0);s->setItem(3,&i);s->tick();
    for(int t=0;t<400;++t)s->tick();
}
static int dropCount(Level* l,int id) {
    int n=0;for(Entity* e:l->entities)if(auto* i=dynamic_cast<ItemEntity*>(e))if(!i->removed&&i->item.id==id)n+=i->item.count;return n;
}
int main() {
    setbuf(stdout,NULL);
    Material::initMaterials();MobCategory::initMobCategories();Tile::initTiles();Biome::initBiomes();Item::initItems();TileEntity::initTileEntities();Mth::initMth();
    check(Tile::tiles[117]==Tile::brewingStand&&Item::items[373]==Item::potion&&Item::items[379]==Item::brewingStand,"native tile/item registries contain stand, potion and stand item");
    check(ItemInstance(373,1,0).getMaxStackSize()==1&&!Item::potion->canBeDepleted(),"potions are non-damageable one-per-slot stacks");
    check(recipe(ItemInstance(Item::brewingStand),{{1,ItemInstance(Item::blazeRod)},{3,ItemInstance(Tile::stoneBrick)},{4,ItemInstance(Tile::stoneBrick)},{5,ItemInstance(Tile::stoneBrick)}}),"reference stand shaped recipe uses one rod + three cobblestone");
    check(recipe(ItemInstance(Item::glassBottle,3),{{0,ItemInstance(Tile::glass)},{2,ItemInstance(Tile::glass)},{4,ItemInstance(Tile::glass)}}),"reference glass V crafts three bottles");
    check(recipe(ItemInstance(Item::speckledMelon),{{2,ItemInstance(Item::melon)},{7,ItemInstance(Item::goldNugget)}}),"reference melon uses one nugget shapelessly, not modern eight");
    check(recipe(ItemInstance(Item::fermentedSpiderEye),{{0,ItemInstance(Item::spiderEye)},{4,ItemInstance(Tile::mushroom1)},{8,ItemInstance(Item::sugar)}}),"reference fermented eye recipe");
    std::unique_ptr<Level> l(new Level(new MemoryLevelStorage(),"brewing-test",LevelSettings(42L,GameType::Survival),LGV_ORIGINAL,Dimension::getNew(0)));
    l->getChunk(0,0);
    for(int x=3;x<14;++x)for(int z=3;z<14;++z) {
        for(int y=85;y<101;++y)l->setTileNoUpdate(x,y,z,0);
        l->setTileNoUpdate(x,90,z,Tile::stoneBrick->id);
    }
    SurvivalBrewer p(l.get());p.moveTo(10.5f,91,10.5f,0,0);p.abilities.instabuild=false;
    l->setTile(7,90,7,Tile::stoneBrick->id);
    ItemInstance placement(Item::brewingStand);
    check(placement.getItem()->useOn(&placement,&p,l.get(),7,90,7,1,0,0,0)&&placement.count==0&&l->getTile(7,91,7)==117,"survival stand item places native block and consumes exactly once");
    auto* stand=dynamic_cast<BrewingStandTileEntity*>(l->getTileEntity(7,91,7));
    check(stand!=NULL,"placed stand creates registered ticking native tile entity");
    if(!stand)return 1;
    check(Tile::brewingStand->use(l.get(),7,91,7,&p)&&p.opened&&p.opened->containerType==5,"normal native tile use reaches Player virtual menu path");
    l->setTileAndData(6,91,6,Tile::calmWater->id,0);
    ItemInstance bottle(Item::glassBottle);
    check(bottle.getItem()->useOn(&bottle,&p,l.get(),6,91,6,1,0,0,0)&&bottle.id==373&&bottle.getAuxValue()==0&&l->getMaterial(6,91,6)==Material::water,"bottle fills water without consuming water source");
    for(int s=0;s<3;++s) {
        ItemInstance water(373,1,0);p.inventory->setItem(Inventory::MAX_SELECTION_SIZE+s,&water);
        check(p.opened->transfer(&p,false,Inventory::MAX_SELECTION_SIZE+s,s,1),"survival inventory transfer loads bottle into stand");
    }
    ItemInstance wart(Item::netherStalkSeeds,2);stand->setItem(3,&wart);
    stand->tick();check(stand->brewTime==400&&stand->getPotionBits()==7,"reference brew starts at 400 ticks with three bottle bits and no blaze fuel");
    for(int t=0;t<399;++t)stand->tick();
    check(stand->brewTime==1&&stand->items[0].getAuxValue()==0&&stand->items[3].count==2,"no early conversion or ingredient consumption");
    stand->tick();check(stand->brewTime==0&&stand->items[0].getAuxValue()==16&&stand->items[1].getAuxValue()==16&&stand->items[2].getAuxValue()==16&&stand->items[3].count==1,"one wart transforms three water bottles into awkward potions");
    brew(stand,378);check(stand->items[0].getAuxValue()==8195&&PotionBrewing::effects(8195)[0].id==12,"reference magma cream makes fire resistance");
    brew(stand,331);check(stand->items[0].getAuxValue()==8259&&PotionBrewing::effects(8259)[0].duration==9600,"reference redstone extends fire resistance to eight minutes");
    brew(stand,289);check(stand->items[0].getAuxValue()==24643&&PotionBrewing::effects(24643)[0].duration==7201,"reference gunpowder splash duration includes source rounding");
    check(!stand->isBrewable(),"empty ingredient slot cannot brew");
    ItemInstance reset(373,1,0);for(int s=0;s<3;++s)stand->setItem(s,&reset);
    stand->setItem(3,&wart);stand->tick();for(int t=0;t<399;++t)stand->tick();
    ItemInstance sugar(Item::sugar,1);stand->setItem(3,&sugar);stand->tick();
    check(stand->brewTime==0&&stand->items[0].getAuxValue()==0&&stand->items[3].count==1,"last-tick ingredient replacement cancels without brewing or consumption");
    stand->setItem(3,&wart);stand->tick();for(int t=0;t<137;++t)stand->tick();
    CompoundTag saved;check(stand->save(&saved),"stand saves registered Cauldron tile entity");
    std::unique_ptr<TileEntity> restored(TileEntity::loadStatic(&saved));
    auto* loaded=dynamic_cast<BrewingStandTileEntity*>(restored.get());
    check(loaded&&loaded->brewTime==263&&loaded->ingredientId==372&&loaded->items[3].count==2&&loaded->getPotionBits()==7,"all four slots and in-progress identity/countdown survive actual NBT factory roundtrip");
    if(loaded) {
        loaded->setLevelAndPos(l.get(),7,91,7);
        for(int t=0;t<263;++t)loaded->tick();
        check(loaded->items[0].getAuxValue()==16&&loaded->items[3].count==1,"reloaded stand completes remaining countdown exactly once");
    }
    std::vector<ItemInstance> illegal(4);illegal[0]=ItemInstance(373,2,0);
    check(!BrewingStandMenu::validSlots(illegal),"transaction result rejects stacked potion slot before commit");
    illegal[0]=ItemInstance();illegal[3]=ItemInstance(Item::emerald);
    check(!BrewingStandMenu::validSlots(illegal),"transaction result rejects non-brewing ingredient before commit");
    check(stand->getItem(-1)==NULL&&stand->getItem(4)==NULL&&stand->removeItem(-1,64).isNull(),"hostile slot indices cannot access stand storage");
    const int before=stand->items[0].count;p.moveTo(100,91,100,0,0);
    check(!p.opened->transfer(&p,true,0,-1,1)&&stand->items[0].count==before,"distant menu transfers denied without inventory changes");
    p.moveTo(8,91,8,0,0);p.opened.reset();
    // Invoke real item-use countdown, not just recipe lookup or direct effect add.
    ItemInstance fire(373,1,8195);p.inventory->setItem(Inventory::MAX_SELECTION_SIZE,&fire);
    p.inventory->moveToSelectedSlot(Inventory::MAX_SELECTION_SIZE,false);
    ItemInstance* held=p.inventory->getSelected();
    check(held&&held->id==373,"potion is in actual selected survival slot");
    if(held)held->getItem()->use(held,l.get(),&p);
    check(p.isUsingItem()&&p.getUseItemDuration()==32,"drinking begins real 32 tick player item-use state");
    for(int t=0;t<32;++t)p.tick();
    held=p.inventory->getSelected();
    check(!p.isUsingItem()&&held&&held->id==374&&p.potionEffects.has(12),"player countdown consumes potion, leaves empty bottle, and applies fire-resistance state");
    p.invulnerableTime=0;int fireHealth=p.health;p.burn(1);
    check(p.health==fireHealth,"brewed fire resistance blocks actual native fire damage");
    p.invulnerableTime=0;p.lavaHurt();
    check(p.health==fireHealth,"brewed fire resistance blocks actual native lava damage");
    p.invulnerableTime=0;p.hurt(NULL,1);
    check(p.health==fireHealth-1,"fire resistance does not grant unrelated-damage invulnerability");
    std::unique_ptr<Entity> projectile(EntityFactory::CreateEntity(87,l.get()));
    check(dynamic_cast<ThrownPotion*>(projectile.get())!=NULL,"native entity factory reconstructs actual splash potion subtype");
    if(auto* splash=dynamic_cast<ThrownPotion*>(projectile.get())) {
        splash->potion=24643;CompoundTag projectileTag;splash->addAdditonalSaveData(&projectileTag);
        ThrownPotion roundtrip(l.get());roundtrip.readAdditionalSaveData(&projectileTag);
        check(roundtrip.potion==24643,"flying splash potion retains damage encoding in native persistence");
    }
    // Tick module directly for duration assertions independent of tick ordering.
    p.potionEffects.clear();p.potionEffects.add(&p,NativePotionEffect(1,2,1));
    check(std::fabs(p.potionEffects.movementMultiplier()-1.4f)<.0001f,"speed II native multiplier follows reference");
    p.potionEffects.tick(&p);check(p.potionEffects.has(1),"timed effect survives first tick");
    p.potionEffects.tick(&p);check(!p.potionEffects.has(1),"timed effect expires exactly on duration boundary");
    p.potionEffects.add(&p,NativePotionEffect(5,100,1));
    check(p.potionEffects.modifyAttackDamage(4)==10,"reference strength II adds six attack damage");
    CompoundTag effects;p.potionEffects.save(&effects);NativePotionEffects effectCopy;effectCopy.load(&effects);
    check(effectCopy.has(5)&&effectCopy.amplifier(5)==1,"native timed effects persist amplifier and duration");
    int potionsBefore=dropCount(l.get(),373),ingredientsBefore=dropCount(l.get(),372);
    int expectedIngredient=stand->items[3].count;
    l->setTile(7,91,7,0);
    check(dropCount(l.get(),373)-potionsBefore==3&&dropCount(l.get(),372)-ingredientsBefore==expectedIngredient,"breaking stand drops all stored potions and ingredients without loss/duplication");
    printf("RESULT %d/%d passed\n",checks-failures,checks);return failures?1:0;
}
