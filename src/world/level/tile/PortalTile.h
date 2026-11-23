#ifndef NET_MINECRAFT_WORLD_LEVEL_TILE__PortalTile_H__
#define NET_MINECRAFT_WORLD_LEVEL_TILE__PortalTile_H__

#include "Tile.h"
#include "../../entity/MobFactory.h"

class PortalTile : public Tile {
public:
	PortalTile(int id, int tex) : Tile(id, tex, Material::portal) {
		setTicking(true);
	}

	virtual void tick(Level* level, int x, int y, int z, Random* random) {
		// Pig zombie spawn in natural dimension portal (rare)
		if (level->dimension->isNaturalDimension() && random->nextInt(2000) < 1) {
			int y0 = y;
			while (y0 > 0 && !level->isSolidBlockingTile(x, y0, z)) y0--;
			if (y0 > 0 && !level->isSolidBlockingTile(x, y0 + 1, z)) {
				Mob* pig = MobFactory::CreateMob(MobTypes::PigZombie, level);
				if (pig) {
					pig->moveTo(x + 0.5f, y0 + 1.1f, z + 0.5f, 0, 0);
					level->addEntity(pig);
				}
			}
		}
	}

	virtual void entityInside(Level* level, int x, int y, int z, Entity* entity) {
		// This is the key hook: when a player enters a portal block
		// it triggers the dimension switch via Player::isInsidePortal
		if (dynamic_cast<Player*>(entity)) {
			Player* player = static_cast<Player*>(entity);
			player->isInsidePortal = true;
		}
	}

	virtual void neighborChanged(Level* level, int x, int y, int z, int type) {
		// Validate portal is still supported by obsidian frame
		// Find the bottom of this portal column
		int yBottom = y;
		while (level->getTile(x, yBottom - 1, z) == id)
			yBottom--;

		// Must have obsidian below
		if (level->getTile(x, yBottom - 1, z) != Tile::obsidian->id) {
			level->setTile(x, y, z, 0);
			return;
		}

		// Must be exactly 3 tall
		int height = 1;
		while (height < 4 && level->getTile(x, yBottom + height, z) == id)
			height++;
		if (height != 3 || level->getTile(x, yBottom + height, z) != Tile::obsidian->id) {
			level->setTile(x, y, z, 0);
			return;
		}

		// Determine orientation
		bool we = level->getTile(x - 1, y, z) == id || level->getTile(x + 1, y, z) == id;
		bool ns = level->getTile(x, y, z - 1) == id || level->getTile(x, y, z + 1) == id;
		if (we && ns) {
			level->setTile(x, y, z, 0);
			return;
		}

		int xd = 0, zd = 1;
		if (we) { xd = 1; zd = 0; }

		// Check that the frame is intact
		if (!(
			(level->getTile(x + xd, y, z + zd) == Tile::obsidian->id && level->getTile(x - xd, y, z - zd) == id) ||
			(level->getTile(x - xd, y, z - zd) == Tile::obsidian->id && level->getTile(x + xd, y, z + zd) == id)
		)) {
			level->setTile(x, y, z, 0);
		}
	}

	// Core portal creation: checks for valid 2x3 obsidian frame and fills interior with portal
	static bool trySpawnPortal(Level* level, int x, int y, int z, bool actuallySpawn) {
		int xd = 0, zd = 0;
		if (level->getTile(x - 1, y, z) == Tile::obsidian->id || level->getTile(x + 1, y, z) == Tile::obsidian->id) xd = 1;
		if (level->getTile(x, y, z - 1) == Tile::obsidian->id || level->getTile(x, y, z + 1) == Tile::obsidian->id) zd = 1;

		if (xd == zd) return false;

		// Find the bottom-left corner
		if (level->getTile(x - xd, y, z - zd) == 0) {
			x -= xd;
			z -= zd;
		}

		// Validate the full frame (2 wide x 4 tall, corners + edges must be obsidian)
		for (int xx = -1; xx <= 2; xx++) {
			for (int yy = -1; yy <= 3; yy++) {
				bool edge = (xx == -1) || (xx == 2) || (yy == -1) || (yy == 3);
				if ((xx == -1 || xx == 2) && (yy == -1 || yy == 3)) continue; // corners

				int t = level->getTile(x + xd * xx, y + yy, z + zd * yy);

				if (edge) {
					if (t != Tile::obsidian->id) return false;
				} else {
					// Interior must be air or fire
					if (t != 0 && t != ((Tile*)Tile::fire)->id) return false;
				}
			}
		}

		if (!actuallySpawn) return true;

		// Fill the 2x3 interior with portal blocks
		level->noNeighborUpdate = true;
		for (int xx = 0; xx < 2; xx++) {
			for (int yy = 0; yy < 3; yy++) {
				level->setTile(x + xd * xx, y + yy, z + zd * xx, Tile::portalTile->id);
			}
		}
		level->noNeighborUpdate = false;

		// Trigger neighbor updates so the portal tile's tick/entityInside get registered
		for (int xx = 0; xx < 2; xx++) {
			for (int yy = 0; yy < 3; yy++) {
				level->updateNeighborsAt(x + xd * xx, y + yy, z + zd * xx, Tile::portalTile->id);
			}
		}

		return true;
	}

	virtual bool isSolidRender() { return false; }
	virtual bool isCubeShaped() { return false; }
	virtual int getRenderShape() { return SHAPE_FIRE; }
	virtual bool blocksLight() { return false; }
};

#endif
