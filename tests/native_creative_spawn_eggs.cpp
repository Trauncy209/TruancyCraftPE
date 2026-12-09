#include "world/level/Level.h"
#include "world/level/LevelSettings.h"
#include "world/level/dimension/Dimension.h"
#include "world/level/dimension/HellDimension.h"
#include "world/level/storage/MemoryLevelStorage.h"
#include "world/level/material/Material.h"
#include "world/level/tile/Tile.h"
#include "world/level/biome/Biome.h"
#include "world/entity/MobFactory.h"
#include "world/entity/MobCategory.h"
#include "world/entity/player/Player.h"
#include "world/entity/player/Inventory.h"
#include "world/item/Item.h"
#include "world/item/SpawnEggItem.h"
#include "network/RakNetInstance.h"
#include <cassert>
#include <cstdio>

// 0.5.26.1: creative menu expansion + spawn eggs + Nether magma-weight fix.
static Level* arena(bool creative) {
    auto* l = new Level(new MemoryLevelStorage(), "eggs", LevelSettings(12345L, creative ? GameType::Creative : GameType::Survival), LGV_ORIGINAL, Dimension::getNew(0));
    static RakNetInstance wire;
    l->raknetInstance = &wire;
    l->setUpdateLights(false);
    l->difficulty = 2;
    for (int cx = 0; cx < 8; ++cx) for (int cz = 0; cz < 8; ++cz) l->getChunk(cx, cz);
    for (int x = 0; x < 64; ++x) for (int z = 0; z < 64; ++z) {
        for (int y = 64; y < 96; ++y) l->setTileNoUpdate(x, y, z, 0);
        l->setTileNoUpdate(x, 63, z, 1);
    }
    return l;
}
static Player* player(Level* l, bool creative) {
    auto* p = new Player(l, creative);
    p->health = 20;
    p->moveTo(24, 64, 24, 0, 0);
    assert(l->addEntity(p));
    return p;
}
static int countInCreative(Player* p, int loId, int hiId) {
    int n = 0;
    for (int i = Inventory::MAX_SELECTION_SIZE; i < p->inventory->getContainerSize(); ++i) {
        auto* item = p->inventory->getItem(i);
        if (item && item->id >= loId && item->id <= hiId) ++n;
    }
    return n;
}

int main() {
    setbuf(stdout, nullptr);
    Mth::initMth(); Material::initMaterials(); MobCategory::initMobCategories();
    Tile::initTiles(); Item::initItems(); Biome::initBiomes();

    // 1. Spawn eggs registered with correct ids and mob types.
    {
        assert(Item::spawnEgg_chicken && Item::spawnEgg_chicken->id == 256 + 151);
        assert(Item::spawnEgg_witherSkeleton && Item::spawnEgg_witherSkeleton->id == 256 + 163);
        auto* egg = dynamic_cast<SpawnEggItem*>(Item::spawnEgg_blaze);
        assert(egg && egg->getMobType() == MobTypes::Blaze);
        puts("PASS spawn eggs registered with correct ids/mob types");
    }
    // 2. use() spawns the mob server-side; instabuild does not consume.
    {
        auto* l = arena(false);
        auto* p = player(l, false);
        p->abilities.instabuild = true;
        ItemInstance egg(Item::spawnEgg_creeper, 1);
        int creepers = 0;
        for (auto* e : l->entities) if (e && e->getEntityTypeId() == MobTypes::Creeper) ++creepers;
        egg.use(l, p);
        int after = 0;
        for (auto* e : l->entities) if (e && e->getEntityTypeId() == MobTypes::Creeper) ++after;
        assert(after == creepers + 1);
        puts("PASS spawn egg use() spawns a creeper");
    }
    // 3. Creative menu contains all 14 spawn eggs and the expanded grid fits.
    {
        auto* l = arena(true);
        auto* p = player(l, true);
        assert(p->inventory->getContainerSize() == Inventory::CREATIVE_SLOT_COUNT + Inventory::MAX_SELECTION_SIZE);
        assert(countInCreative(p, 256 + 151, 256 + 164) == 14);
        puts("PASS creative menu contains all 14 spawn eggs; grid size consistent");
    }
    // 4. Previously-missing registered items are now in the creative menu.
    {
        auto* l = arena(true);
        auto* p = player(l, true);
        bool rod = false, potion = false, wart = false;
        for (int i = Inventory::MAX_SELECTION_SIZE; i < p->inventory->getContainerSize(); ++i) {
            auto* item = p->inventory->getItem(i);
            if (!item) continue;
            if (item->id == Item::blazeRod->id) rod = true;
            if (item->id == Item::potion->id) potion = true;
            if (item->id == Item::netherStalkSeeds->id) wart = true;
        }
        assert(rod && potion && wart);
        puts("PASS creative menu contains blazeRod, potion, netherStalkSeeds");
    }
    // 5. Real HellDimension::init() path keeps the encounterable magma weight.
    //    Level ctor calls dimension->init(this) -> HellDimension::init(), the
    //    per-level overwrite that previously reverted LavaSlime to weight 1.
    {
        auto* hell = new HellDimension();
        auto* l = new Level(new MemoryLevelStorage(), "nether", LevelSettings(12345L, GameType::Survival), LGV_ORIGINAL, hell);
        int weight = 0;
        for (auto& m : Biome::hell->getMobs(MobCategory::monster))
            if (m.mobClassId == MobTypes::LavaSlime) weight = m.randomWeight;
        assert(weight == 20);
        printf("HellDimension::init LavaSlime weight=%d\n", weight);
        puts("PASS HellDimension::init keeps magma cube weight 20");
    }
    // 6. Every registered item appears in the creative menu (owner: "all items").
    {
        auto* l = arena(true);
        auto* p = player(l, true);
        int present = 0, missing = 0;
        for (int i = 256; i < Item::MAX_ITEMS; ++i) {
            Item* it = Item::items[i];
            if (!it) continue;
            bool found = false;
            for (int s = Inventory::MAX_SELECTION_SIZE; s < p->inventory->getContainerSize(); ++s) {
                auto* item = p->inventory->getItem(s);
                if (item && item->id == i) { found = true; break; }
            }
            if (found) ++present;
            else { ++missing; printf("MISSING item id=%d desc=%s\n", i, it->getDescriptionId().c_str()); }
        }
        printf("creative menu: %d registered items present, %d missing\n", present, missing);
        assert(missing == 0);
        puts("PASS every registered item present in creative menu");
    }
    puts("ALL CREATIVE/SPAWN-EGG CHECKS PASSED");
}
