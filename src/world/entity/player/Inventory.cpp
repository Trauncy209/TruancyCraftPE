#include "Inventory.h"
#include "../../level/material/Material.h"
#include "../../level/tile/QuartzBlockTile.h"
#include "../../level/tile/TreeTile.h"
#include "../../level/tile/StoneSlabTile.h"
#include "../../item/DyePowderItem.h"
#include "../../item/crafting/Recipe.h"
#include "../../item/CoalItem.h"
#include "../../level/tile/SandStoneTile.h"

Inventory::Inventory( Player* player, bool creativeMode )
:   super(	(creativeMode ? Inventory::CREATIVE_SLOT_COUNT : 36) + Inventory::MAX_SELECTION_SIZE,
			MAX_SELECTION_SIZE,
			ContainerType::INVENTORY,
			creativeMode),
	player(player),
	selected(0)
{
	setupDefault();
	compressLinkedSlotList(0);
}

Inventory::~Inventory() {
}

ItemInstance* Inventory::getSelected() {
	return getLinked(selected);
}

void Inventory::selectSlot( int slot ) {
	if (slot < MAX_SELECTION_SIZE && slot >= 0)
		selected = slot;
}

bool Inventory::moveToSelectedSlot( int inventorySlot, bool propagate ) {
	return linkSlot(selected, inventorySlot, propagate);
}

int Inventory::getSelectionSize() {
	return MAX_SELECTION_SIZE;
}

void Inventory::setupDefault() {
	clearInventory();
	int Sel[MAX_SELECTION_SIZE] = {0};

#ifdef DEMO_MODE
	if (_isCreative) {
		Sel[0] = addItem(new ItemInstance(Item::shovel_stone));
		addItem(new ItemInstance(Item::pickAxe_stone));
		addItem(new ItemInstance(Item::hatchet_stone));
		addItem(new ItemInstance((Item*)Item::shears));
		addItem(new ItemInstance(Tile::ladder));
		Sel[3] = addItem(new ItemInstance(Tile::torch));
		addItem(new ItemInstance(Item::door_wood));

		Sel[4] = addItem(new ItemInstance(Tile::stoneBrick));
		Sel[5] = addItem(new ItemInstance(Tile::wood));
		Sel[2] = addItem(new ItemInstance(Tile::redBrick));
		Sel[1] = addItem(new ItemInstance(Tile::dirt));
		addItem(new ItemInstance(Tile::sandStone));
		addItem(new ItemInstance(Tile::gravel));
		addItem(new ItemInstance(Tile::rock));
		addItem(new ItemInstance(Tile::sand));
		//addItem(new ItemInstance(Tile::clay));

		addItem(new ItemInstance(Tile::cloth, 1, 15));
		addItem(new ItemInstance(Tile::cloth, 1, 14));
		addItem(new ItemInstance(Tile::cloth, 1, 13));
		Sel[7] = addItem(new ItemInstance(Tile::cloth, 1, 12));
		addItem(new ItemInstance(Tile::cloth, 1, 11));
		addItem(new ItemInstance(Tile::cloth, 1, 10));
		Sel[8] = addItem(new ItemInstance(Tile::cloth, 1, 9));
		addItem(new ItemInstance(Tile::cloth, 1, 8));
		Sel[6] = addItem(new ItemInstance(Tile::glass));
		addItem(new ItemInstance(Tile::thinGlass));
		addItem(new ItemInstance(Tile::stairs_stone));
        addItem(new ItemInstance(Tile::bookshelf));
        addItem(new ItemInstance(Tile::workBench));
		addItem(new ItemInstance(Tile::chest));
		addItem(new ItemInstance(Tile::furnace));

		addItem(new ItemInstance(((Tile*)Tile::flower)));
		addItem(new ItemInstance(Tile::cactus));

		//
		// Those below are inactive due to demo
		//
		addItem(new ItemInstance(Item::sword_stone));
		addItem(new ItemInstance(Tile::treeTrunk, 1, 0));
		addItem(new ItemInstance(Tile::treeTrunk, 1, 1));
		addItem(new ItemInstance(Tile::treeTrunk, 1, 2));
		addItem(new ItemInstance(Tile::fence));
		addItem(new ItemInstance(Tile::fenceGate));
		addItem(new ItemInstance(Item::reeds));
		addItem(new ItemInstance(((Tile*)Tile::rose)));
		addItem(new ItemInstance(((Tile*)Tile::mushroom2)));
		addItem(new ItemInstance(((Tile*)Tile::mushroom1)));
		addItem(new ItemInstance(Tile::cloth, 1, 7));
		addItem(new ItemInstance(Tile::cloth, 1, 6));
		addItem(new ItemInstance(Tile::cloth, 1, 5));
		addItem(new ItemInstance(Tile::cloth, 1, 4));
		addItem(new ItemInstance(Tile::cloth, 1, 3));
		addItem(new ItemInstance(Tile::stairs_wood));
		addItem(new ItemInstance(Tile::goldBlock));
		addItem(new ItemInstance(Tile::ironBlock));
		addItem(new ItemInstance(Tile::emeraldBlock));
		addItem(new ItemInstance(Tile::lapisBlock));
		addItem(new ItemInstance(Tile::obsidian));
		addItem(new ItemInstance((Tile*)Tile::leaves, 1, 0));
		addItem(new ItemInstance((Tile*)Tile::leaves, 1, 1));
		addItem(new ItemInstance((Tile*)Tile::leaves, 1, 2));
		addItem(new ItemInstance(Tile::stoneSlabHalf));
	} else {
#if defined(WIN32)
		// Survival
		addItem(new ItemInstance((Item*)Item::shears));
		addItem(new ItemInstance(Tile::redBrick));
		addItem(new ItemInstance(Tile::glass));
#endif
	}
#else
	if (_isCreative) {
		// Blocks
		Sel[1] = addItem(new ItemInstance(Tile::stoneBrick));
		addItem(new ItemInstance(Tile::stoneBrickSmooth, 1, 0));
		addItem(new ItemInstance(Tile::stoneBrickSmooth, 1, 1));
		addItem(new ItemInstance(Tile::stoneBrickSmooth, 1, 2));
		addItem(new ItemInstance(Tile::mossStone));
		Sel[5] =  addItem(new ItemInstance(Tile::wood));
		Sel[2] = addItem(new ItemInstance(Tile::redBrick));

#ifdef RPI
		Sel[3] = addItem(new ItemInstance(Tile::rock));
#else
		Sel[0] = addItem(new ItemInstance(Tile::rock));
#endif
		Sel[4] = addItem(new ItemInstance(Tile::dirt));
		addItem(new ItemInstance(Tile::grass));
		addItem(new ItemInstance(Tile::clay));
		addItem(new ItemInstance(Tile::sandStone, 1, 0));
		addItem(new ItemInstance(Tile::sandStone, 1, 1));
		addItem(new ItemInstance(Tile::sandStone, 1, 2));
		addItem(new ItemInstance(Tile::sand));
		addItem(new ItemInstance(Tile::gravel));
		
		Sel[7] = addItem(new ItemInstance(Tile::treeTrunk, 1, 0));
		addItem(new ItemInstance(Tile::treeTrunk, 1, 1));
		addItem(new ItemInstance(Tile::treeTrunk, 1, 2));
		addItem(new ItemInstance(Tile::netherBrick));
		addItem(new ItemInstance(Tile::netherrack));
		// 0.5.26.1: the rest of the ported Nether blocks
		addItem(new ItemInstance(Tile::hellSand));
		addItem(new ItemInstance(Tile::netherFence));
		addItem(new ItemInstance(Tile::netherStalk));
		addItem(new ItemInstance(Tile::glowingObsidian));
		addItem(new ItemInstance(Tile::stairs_stone));
		addItem(new ItemInstance(Tile::stairs_wood));
		Sel[6] = addItem(new ItemInstance(Tile::stairs_brick));
		addItem(new ItemInstance(Tile::stairs_sandStone));
		addItem(new ItemInstance(Tile::stairs_stoneBrickSmooth));
		addItem(new ItemInstance(Tile::stairs_netherBricks));
		addItem(new ItemInstance(Tile::stairs_quartz));
		addItem(new ItemInstance(Tile::stoneSlabHalf, 1, StoneSlabTile::STONE_SLAB));
		addItem(new ItemInstance(Tile::stoneSlabHalf, 1, StoneSlabTile::COBBLESTONE_SLAB));
		addItem(new ItemInstance(Tile::stoneSlabHalf, 1, StoneSlabTile::WOOD_SLAB));
		addItem(new ItemInstance(Tile::stoneSlabHalf, 1, StoneSlabTile::BRICK_SLAB));
		addItem(new ItemInstance(Tile::stoneSlabHalf, 1, StoneSlabTile::SAND_SLAB));
		addItem(new ItemInstance(Tile::stoneSlabHalf, 1, StoneSlabTile::SMOOTHBRICK_SLAB));

		addItem(new ItemInstance(Tile::quartzBlock, 1, QuartzBlockTile::TYPE_DEFAULT));
		addItem(new ItemInstance(Tile::quartzBlock, 1, QuartzBlockTile::TYPE_LINES));
		addItem(new ItemInstance(Tile::quartzBlock, 1, QuartzBlockTile::TYPE_CHISELED));

		
		
		// Ores
		addItem(new ItemInstance(Tile::coalOre));
		addItem(new ItemInstance(Tile::ironOre));
		addItem(new ItemInstance(Tile::goldOre));
		addItem(new ItemInstance(Tile::emeraldOre));
		addItem(new ItemInstance(Tile::lapisOre));
		addItem(new ItemInstance(Tile::redStoneOre));

		addItem(new ItemInstance(Tile::goldBlock));
		addItem(new ItemInstance(Tile::ironBlock));
		addItem(new ItemInstance(Tile::emeraldBlock));
		addItem(new ItemInstance(Tile::lapisBlock));
		addItem(new ItemInstance(Tile::obsidian));
		addItem(new ItemInstance(Tile::snow));
		addItem(new ItemInstance(Tile::glass));
        addItem(new ItemInstance(Tile::lightGem));

		addItem(new ItemInstance(Tile::netherReactor));
		
		addItem(new ItemInstance(Tile::cloth, 1, 0));
		addItem(new ItemInstance(Tile::cloth, 1, 7));
		addItem(new ItemInstance(Tile::cloth, 1, 6));
		addItem(new ItemInstance(Tile::cloth, 1, 5));
		addItem(new ItemInstance(Tile::cloth, 1, 4));
		addItem(new ItemInstance(Tile::cloth, 1, 3));
		addItem(new ItemInstance(Tile::cloth, 1, 2));
		addItem(new ItemInstance(Tile::cloth, 1, 1));

		addItem(new ItemInstance(Tile::cloth, 1, 15));
		addItem(new ItemInstance(Tile::cloth, 1, 14));
		addItem(new ItemInstance(Tile::cloth, 1, 13));
		addItem(new ItemInstance(Tile::cloth, 1, 12));
		addItem(new ItemInstance(Tile::cloth, 1, 11));
		addItem(new ItemInstance(Tile::cloth, 1, 10));
		addItem(new ItemInstance(Tile::cloth, 1, 9));
		addItem(new ItemInstance(Tile::cloth, 1, 8));
		addItem(new ItemInstance(Tile::ladder));
#ifdef RPI
		addItem(new ItemInstance(Tile::torch));
#else
		Sel[3] = addItem(new ItemInstance(Tile::torch));
#endif
		addItem(new ItemInstance(Tile::thinGlass));

		addItem(new ItemInstance(Item::door_wood));
		addItem(new ItemInstance(Tile::trapdoor));
		addItem(new ItemInstance(Tile::fence));
		addItem(new ItemInstance(Tile::fenceGate));

		addItem(new ItemInstance(Item::bed));
		addItem(new ItemInstance(Tile::bookshelf));
		addItem(new ItemInstance(Item::painting));
		addItem(new ItemInstance(Tile::workBench));
		addItem(new ItemInstance(Tile::stonecutterBench));
		addItem(new ItemInstance(Tile::chest));
		addItem(new ItemInstance(Tile::furnace));
		addItem(new ItemInstance(Tile::tnt));

		addItem(new ItemInstance(((Tile*)Tile::flower)));
		addItem(new ItemInstance(((Tile*)Tile::rose)));
		addItem(new ItemInstance(((Tile*)Tile::mushroom1)));
		addItem(new ItemInstance(((Tile*)Tile::mushroom2)));
		addItem(new ItemInstance(Tile::cactus));
		addItem(new ItemInstance(Tile::melon));
		addItem(new ItemInstance(Item::reeds));
		Sel[8] = addItem(new ItemInstance(Tile::sapling, 1, 0));
		addItem(new ItemInstance(Tile::sapling, 1, 1));
		addItem(new ItemInstance(Tile::sapling, 1, 2));
		addItem(new ItemInstance((Tile*)Tile::leaves, 1, 0));
		addItem(new ItemInstance((Tile*)Tile::leaves, 1, 1));
		addItem(new ItemInstance((Tile*)Tile::leaves, 1, 2));

		addItem(new ItemInstance(Item::seeds_wheat));
		addItem(new ItemInstance(Item::seeds_melon));
		addItem(new ItemInstance(Item::dye_powder, 1, DyePowderItem::WHITE));
		addItem(new ItemInstance(Item::hoe_iron));
		if (player && player->level && player->level->getLevelData() && player->level->getLevelData()->getExperimentalGameplayFeatures()) {
			// Experimental creative extras, restricted to entries that render cleanly
			// through gui_blocks.png. Avoid the earlier red fallback icons/crash-prone
			// item-only rows until their atlas mappings are verified one-by-one.
			if (getSlot(Item::flintAndSteel->id) < 0) addItem(new ItemInstance(Item::flintAndSteel));
			if (getSlot(Tile::ice->id) < 0) addItem(new ItemInstance(Tile::ice));
			if (getSlot(Tile::topSnow->id) < 0) addItem(new ItemInstance(Tile::topSnow));
		}
#ifdef RPI
		Sel[0] = addItem(new ItemInstance(Item::sword_iron));
#else
		addItem(new ItemInstance(Item::sword_iron));
#endif
		addItem(new ItemInstance(Item::bow));
		addItem(new ItemInstance(Item::sign));

		// 0.5.26.1: all remaining registered items + spawn eggs
		addItem(new ItemInstance(Item::arrow));
		addItem(new ItemInstance(Item::emerald));
		addItem(new ItemInstance(Item::goldIngot));
		addItem(new ItemInstance(Item::bowl));
		addItem(new ItemInstance(Item::string));
		addItem(new ItemInstance(Item::feather));
		addItem(new ItemInstance(Item::sulphur));
		addItem(new ItemInstance(Item::wheat));
		addItem(new ItemInstance(Item::flint));
		addItem(new ItemInstance(Item::snowBall));
		addItem(new ItemInstance(Item::leather));
		addItem(new ItemInstance(Item::milk));
		addItem(new ItemInstance(Item::brick));
		addItem(new ItemInstance(Item::paper));
		addItem(new ItemInstance(Item::book));
		addItem(new ItemInstance(Item::slimeBall));
		addItem(new ItemInstance(Item::egg));
		addItem(new ItemInstance(Item::compass));
		addItem(new ItemInstance(Item::clock));
		addItem(new ItemInstance(Item::yellowDust));
		addItem(new ItemInstance(Item::bone));
		addItem(new ItemInstance(Item::sugar));
		addItem(new ItemInstance(Item::blazeRod));
		addItem(new ItemInstance(Item::ghastTear));
		addItem(new ItemInstance(Item::goldNugget));
		addItem(new ItemInstance(Item::netherStalkSeeds));
		addItem(new ItemInstance(Item::potion));
		addItem(new ItemInstance(Item::glassBottle));
		addItem(new ItemInstance(Item::spiderEye));
		addItem(new ItemInstance(Item::fermentedSpiderEye));
		addItem(new ItemInstance(Item::blazePowder));
		addItem(new ItemInstance(Item::magmaCream));
		addItem(new ItemInstance(Item::brewingStand));
		addItem(new ItemInstance(Item::speckledMelon));
		addItem(new ItemInstance(Item::goldenCarrot));
		addItem(new ItemInstance(Item::netherbrick));
		addItem(new ItemInstance(Item::netherQuartz));
		addItem(new ItemInstance(Item::camera));
		addItem(new ItemInstance(Item::spawnEgg_chicken));
		addItem(new ItemInstance(Item::spawnEgg_cow));
		addItem(new ItemInstance(Item::spawnEgg_pig));
		addItem(new ItemInstance(Item::spawnEgg_sheep));
		addItem(new ItemInstance(Item::spawnEgg_zombie));
		addItem(new ItemInstance(Item::spawnEgg_creeper));
		addItem(new ItemInstance(Item::spawnEgg_skeleton));
		addItem(new ItemInstance(Item::spawnEgg_spider));
		addItem(new ItemInstance(Item::spawnEgg_pigZombie));
		addItem(new ItemInstance(Item::spawnEgg_blaze));
		addItem(new ItemInstance(Item::spawnEgg_lavaSlime));
		addItem(new ItemInstance(Item::spawnEgg_ghast));
		addItem(new ItemInstance(Item::spawnEgg_witherSkeleton));
		addItem(new ItemInstance(Item::spawnEgg_slime));
		addItem(new ItemInstance(Item::spawnEgg_wither));
		addItem(new ItemInstance(Item::witherSkeletonSkull));
		addItem(new ItemInstance(Item::netherStar));

		// 0.5.26.1: remaining registered items (tool/armor tiers, food, buckets, etc.)
		addItem(new ItemInstance(Item::shovel_iron));
		addItem(new ItemInstance(Item::pickAxe_iron));
		addItem(new ItemInstance(Item::hatchet_iron));
		addItem(new ItemInstance(Item::apple));
		addItem(new ItemInstance(Item::sword_wood));
		addItem(new ItemInstance(Item::shovel_wood));
		addItem(new ItemInstance(Item::pickAxe_wood));
		addItem(new ItemInstance(Item::hatchet_wood));
		addItem(new ItemInstance(Item::sword_stone));
		addItem(new ItemInstance(Item::shovel_stone));
		addItem(new ItemInstance(Item::pickAxe_stone));
		addItem(new ItemInstance(Item::hatchet_stone));
		addItem(new ItemInstance(Item::sword_emerald));
		addItem(new ItemInstance(Item::shovel_emerald));
		addItem(new ItemInstance(Item::pickAxe_emerald));
		addItem(new ItemInstance(Item::hatchet_emerald));
		addItem(new ItemInstance(Item::mushroomStew));
		addItem(new ItemInstance(Item::sword_gold));
		addItem(new ItemInstance(Item::shovel_gold));
		addItem(new ItemInstance(Item::pickAxe_gold));
		addItem(new ItemInstance(Item::hatchet_gold));
		addItem(new ItemInstance(Item::hoe_wood));
		addItem(new ItemInstance(Item::hoe_stone));
		addItem(new ItemInstance(Item::hoe_emerald));
		addItem(new ItemInstance(Item::hoe_gold));
		addItem(new ItemInstance(Item::bread));
		addItem(new ItemInstance(Item::helmet_cloth));
		addItem(new ItemInstance(Item::chestplate_cloth));
		addItem(new ItemInstance(Item::leggings_cloth));
		addItem(new ItemInstance(Item::boots_cloth));
		addItem(new ItemInstance(Item::helmet_chain));
		addItem(new ItemInstance(Item::chestplate_chain));
		addItem(new ItemInstance(Item::leggings_chain));
		addItem(new ItemInstance(Item::boots_chain));
		addItem(new ItemInstance(Item::helmet_iron));
		addItem(new ItemInstance(Item::chestplate_iron));
		addItem(new ItemInstance(Item::leggings_iron));
		addItem(new ItemInstance(Item::boots_iron));
		addItem(new ItemInstance(Item::helmet_diamond));
		addItem(new ItemInstance(Item::chestplate_diamond));
		addItem(new ItemInstance(Item::leggings_diamond));
		addItem(new ItemInstance(Item::boots_diamond));
		addItem(new ItemInstance(Item::helmet_gold));
		addItem(new ItemInstance(Item::chestplate_gold));
		addItem(new ItemInstance(Item::leggings_gold));
		addItem(new ItemInstance(Item::boots_gold));
		addItem(new ItemInstance(Item::porkChop_raw));
		addItem(new ItemInstance(Item::porkChop_cooked));
		addItem(new ItemInstance(Item::bucket_empty));
		addItem(new ItemInstance(Item::bucket_water));
		addItem(new ItemInstance(Item::bucket_lava));
		addItem(new ItemInstance(Item::door_iron));
		addItem(new ItemInstance((Item*)Item::shears));
		addItem(new ItemInstance(Item::beef_raw));
		addItem(new ItemInstance(Item::beef_cooked));
		addItem(new ItemInstance(Item::chicken_raw));
		addItem(new ItemInstance(Item::chicken_cooked));
		addItem(new ItemInstance(Item::rottenFlesh));
		addItem(new ItemInstance(Item::carrots));
		addItem(new ItemInstance(Item::clay));
		addItem(new ItemInstance(Item::melon));
		// 0.5.26.1: items that were survival-only or experimental-gated, now
		// unconditional so the creative menu truly holds every registered item.
		addItem(new ItemInstance(Item::coal));
		addItem(new ItemInstance(Item::ironIngot));
		addItem(new ItemInstance(Item::stick));
		addItem(new ItemInstance(Item::flintAndSteel));
	} else {
#if defined(WIN32)
		// Survival
		addItem(new ItemInstance(Item::ironIngot, 64));
		addItem(new ItemInstance(Item::ironIngot, 34));
		addItem(new ItemInstance(Tile::stonecutterBench));
		addItem(new ItemInstance(Tile::workBench));
		addItem(new ItemInstance(Tile::furnace));
		addItem(new ItemInstance(Tile::wood, 54));
		addItem(new ItemInstance(Item::stick, 14));
		addItem(new ItemInstance(Item::coal, 31));
		addItem(new ItemInstance(Tile::sand, 6));
		addItem(new ItemInstance(Item::dye_powder, 23, DyePowderItem::PURPLE));
#endif
	}
#endif

	for (unsigned int i = 0; i < items.size(); ++i) {
		ItemInstance* item = items[i];

		if (i < MAX_SELECTION_SIZE) {
			if (item)
				LOGE("Error: Should not have items on slot %i\n", i);

			items[i] = NULL;
			continue;
		}

		if (item && _isCreative)
			item->count = 64;
	}

	for (int i = 0; i < MAX_SELECTION_SIZE; ++i) {
		linkedSlots[i] = LinkedSlot(Sel[i]);
	}

	//LOGI("Inventory has %d items\n", (int)items.size());
}

void Inventory::clearInventoryWithDefault()
{
	clearInventory();
	setupDefault();
}

void Inventory::clearInventoryEmpty()
{
	clearInventory();
	for (int i = 0; i < MAX_SELECTION_SIZE; ++i) {
		linkedSlots[i] = LinkedSlot(-1);
	}
}

void Inventory::setCreativeMode(bool creative)
{
	setCreativeContainer(creative);
}

int Inventory::getAttackDamage( Entity* entity )
{
	ItemInstance* item = getSelected();
	if (item != NULL) return item->getAttackDamage(entity);
	return 1;
}

bool Inventory::canDestroy( Tile* tile )
{
	if (tile->material->isAlwaysDestroyable()) return true;

	ItemInstance* item = getSelected();
	if (item != NULL) return item->canDestroySpecial(tile);
	return false;
}

float Inventory::getDestroySpeed( Tile* tile )
{
	ItemInstance* item = getSelected();
	if (item && item->id >= 256) {
		return Item::items[item->id]->getDestroySpeed(NULL, tile);
	}
	return 1.0f;
}

bool Inventory::moveToSelectionSlot( int selectionSlot, int inventorySlot, bool propagate ) {
	return linkSlot(selectionSlot, inventorySlot, propagate);
}

bool Inventory::moveToEmptySelectionSlot( int inventorySlot ) {
	return linkEmptySlot(inventorySlot);
}

void Inventory::doDrop( ItemInstance* item, bool randomly )
{
	player->drop(item, randomly);
}

bool Inventory::stillValid(Player* player) {
	if (this->player->removed) return false;
	if (player->distanceToSqr(this->player) > 8 * 8) return false;
	return true;
}

bool Inventory::add( ItemInstance* item ){
	if (_isCreative || player->hasFakeInventory)
		return true;

	return super::add(item);
}

bool Inventory::removeItem( const ItemInstance* samePtr ) {
	for (int i = MAX_SELECTION_SIZE; i < (int)items.size(); ++i) {
		if (items[i] == samePtr) {
			clearSlot(i);
			return true;
		}
	}
	return false;
}
