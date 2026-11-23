#ifndef NET_MINECRAFT_WORLD_ITEM_BUCKETITEM_H
#define NET_MINECRAFT_WORLD_ITEM_BUCKETITEM_H
#include "Item.h"

// Native finite-world bucket semantics. The server remains authoritative for Java worlds.
class BucketItem : public Item {
public:
    BucketItem(int id, int content);
    ItemInstance* use(ItemInstance*, Level*, Player*) override;
    bool useOn(ItemInstance*, Player*, Level*, int, int, int, int, float, float, float) override;
    bool emptyBucket(Level*, int x, int y, int z);
private:
    bool collect(ItemInstance*, Player*, Level*, int, int, int);
    int content;
};
#endif
