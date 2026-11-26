#include "EntityFactory.h"
#include "MobFactory.h"
#include "../../nbt/CompoundTag.h"

#include "item/PrimedTnt.h"
#include "projectile/Arrow.h"
#include "projectile/ThrownEgg.h"
#include "projectile/Snowball.h"
#include "projectile/Fireball.h"
#include "../item/alchemy/ThrownPotion.h"
#include "Painting.h"
#include "item/FallingTile.h"

Entity* EntityFactory::CreateEntity( int typeId, Level* level )
{
	switch (typeId) {
		case EntityTypes::IdItemEntity: return new ItemEntity(level);
        case EntityTypes::IdFallingTile:return new FallingTile(level);
		case EntityTypes::IdPrimedTnt:  return new PrimedTnt(level);
		case EntityTypes::IdArrow:      return new Arrow(level);
        case EntityTypes::IdThrownEgg:  return new ThrownEgg(level);
        case EntityTypes::IdSnowball:   return new Snowball(level);
        case 85: return new Fireball(level, false);
        case 86: return new Fireball(level, true);
        case EntityTypes::IdThrownPotion: return new ThrownPotion(level);
		case EntityTypes::IdPainting:   return new Painting(level);
	}
	return NULL;
}

Entity* EntityFactory::loadEntity( CompoundTag* tag, Level* level )
{
	if (!tag) return NULL;
	if (!tag->contains("id")) return NULL;
	int id = tag->getInt("id");

	Entity* e = NULL;
    if (id == EntityTypes::IdItemEntity && !tag->contains("Item", Tag::TAG_Compound)) return NULL;

	if (id < 0) {
		LOGE("Negative ItemId: %d at MobFactory::loadEntity\n", id);
	} else if (id < 64) {
		e = MobFactory::CreateMob(id, level);
	} else {
		e = CreateEntity(id, level);
	}

	if (e) {
        if (!e->load(tag)) { delete e; return NULL; }

		// Add "fixes" here :p
		if (e->isItemEntity()) {
			const ItemInstance& item = ((ItemEntity*)e)->item;
			// Remove items out of range, and now invalid
			if(!item.isValidSavedStack()) {
				delete e;
				e = NULL;
			}
		}
	}

	return e;
}
