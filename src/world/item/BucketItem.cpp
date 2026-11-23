#include "BucketItem.h"
#include "ItemInstance.h"
#include "../entity/player/Player.h"
#include "../level/Level.h"
#include "../level/LevelConstants.h"
#include "../level/storage/LevelData.h"
#include "../level/dimension/Dimension.h"
#include "../level/tile/Tile.h"
#include "../level/material/Material.h"
#include "../phys/HitResult.h"
#include "../phys/Vec3.h"

BucketItem::BucketItem(int id, int content) : Item(id), content(content) {
    setMaxStackSize(1);
    setMaxDamage(0);
}

bool BucketItem::collect(ItemInstance* stack, Player* player, Level* level, int x, int y, int z) {
    if (!stack || !player || level->isClientSide || level->isJavaServerLevel() || content != 0)
        return false;
    const Material* material = level->getMaterial(x,y,z);
    if (level->getData(x,y,z) != 0) return false;
    Item* filled = material == Material::water ? Item::bucket_water :
                   material == Material::lava ? Item::bucket_lava : nullptr;
    if (!filled || !level->setTile(x,y,z,0)) return false;
    if (!player->abilities.instabuild) *stack = ItemInstance(filled);
    return true;
}

bool BucketItem::emptyBucket(Level* level, int x, int y, int z) {
    if (!level || level->isClientSide || level->isJavaServerLevel() || content <= 0 ||
        y < 0 || y >= Level::DEPTH) return false;
    if (level->getLevelData()->getGeneratorVersion() != LGV_INFINITE &&
        (x < 0 || x >= CHUNK_CACHE_WIDTH*16 || z < 0 || z >= CHUNK_CACHE_WIDTH*16)) return false;
    const Material* target = level->getMaterial(x,y,z);
    if (!level->isEmptyTile(x,y,z) && target->isSolid()) return false;
    if (level->dimension->ultraWarm && content == Tile::water->id) {
        level->playSound(x+.5f,y+.5f,z+.5f,"random.fizz",.5f,2.6f);
        for (int i=0;i<8;++i)
            level->addParticle("largesmoke",x+level->random.nextFloat(),y+level->random.nextFloat(),
                z+level->random.nextFloat(),0,0,0);
        return true;
    }
    if (!level->isEmptyTile(x,y,z) && !target->isLiquid()) {
        Tile* old = Tile::tiles[level->getTile(x,y,z)];
        if (old) old->spawnResources(level,x,y,z,level->getData(x,y,z));
    }
    return level->setTileAndData(x,y,z,content,0);
}

bool BucketItem::useOn(ItemInstance* stack, Player* player, Level* level,
    int x,int y,int z,int face,float,float,float) {
    if (!stack || !player || !level || face<0 || face>5 || level->isClientSide || level->isJavaServerLevel())
        return false;
    if (!content) return collect(stack,player,level,x,y,z);
    static const int dx[6]={0,0,0,0,-1,1},dy[6]={-1,1,0,0,0,0},dz[6]={0,0,-1,1,0,0};
    x+=dx[face];y+=dy[face];z+=dz[face];
    if (!emptyBucket(level,x,y,z)) return false;
    if (!player->abilities.instabuild) *stack = ItemInstance(Item::bucket_empty);
    return true;
}

ItemInstance* BucketItem::use(ItemInstance* stack, Level* level, Player* player) {
    if (!stack || !level || !player || level->isClientSide || level->isJavaServerLevel()) return stack;
    Vec3 from=player->getPos(1.0f), direction=player->getViewVector(1.0f);
    HitResult hit=level->clip(from,from.add(direction.x*5,direction.y*5,direction.z*5),content==0);
    if (hit.type == TILE)
        useOn(stack,player,level,hit.x,hit.y,hit.z,hit.f,0,0,0);
    return stack;
}
