#ifndef NET_MINECRAFT_WORLD_ITEM__SpawnEggItem_H__
#define NET_MINECRAFT_WORLD_ITEM__SpawnEggItem_H__

#include "Item.h"
#include "../entity/MobFactory.h"
#include "../entity/player/Player.h"
#include "../level/Level.h"

class SpawnEggItem: public Item
{
    typedef Item super;
public:
    SpawnEggItem(int id, int mobType)
    :   super(id),
        mobType(mobType)
    {
        maxStackSize = 64;
    }

    ItemInstance* use(ItemInstance* instance, Level* level, Player* player) {
        if (!player->abilities.instabuild)
            instance->count--;

        if (!level->isClientSide) {
            Mob* mob = MobFactory::CreateMob(mobType, level);
            if (mob) {
                float x = player->x + (float)(random.nextInt(8) - 4);
                float y = player->y;
                float z = player->z + (float)(random.nextInt(8) - 4);
                mob->setPos(x, y, z);
                level->addEntity(mob);
            }
        }
        return instance;
    }

    // Spawn on the block the player clicked (vanilla behavior)
    bool useOn(ItemInstance* itemInstance, Player* player, Level* level, int x, int y, int z, int face, float clickX, float clickY, float clickZ) override {
        if (!level->isClientSide) {
            Mob* mob = MobFactory::CreateMob(mobType, level);
            if (mob) {
                // Spawn on top of the clicked block
                float spawnX = x + 0.5f;
                float spawnY = y + 1.0f;
                float spawnZ = z + 0.5f;
                mob->setPos(spawnX, spawnY, spawnZ);
                level->addEntity(mob);
            }
        }
        if (!player->abilities.instabuild)
            itemInstance->count--;
        return true;
    }

    int getMobType() const { return mobType; }

private:
    int mobType;
};

#endif /*NET_MINECRAFT_WORLD_ITEM__SpawnEggItem_H__*/
