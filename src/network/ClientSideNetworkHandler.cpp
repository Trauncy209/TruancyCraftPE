#include "packet/WeatherLightningPacket.h"
#include "../world/level/WeatherLightningRuntime.h"
#include "packet/WeatherPacket.h"
#include "packet/NativeDimensionPacket.h"
#include "../world/level/storage/LevelStorage.h"
#include "../world/level/storage/MemoryLevelStorage.h"

#include "ClientSideNetworkHandler.h"
#include "../world/entity/monster/Slime.h"
#include <chrono>
#include "packet/PacketInclude.h"
#include "RakNetInstance.h"
#include "../world/level/chunk/ChunkSource.h"
#include "../world/level/Level.h"
#include "../world/level/storage/LevelStorageSource.h"
#include "../world/entity/player/Player.h"
#include "../world/entity/player/Inventory.h"
#include "../client/Minecraft.h"
#include "../client/gamemode/GameMode.h"
#ifndef STANDALONE_SERVER
#include "../client/gui/screens/DisconnectionScreen.h"
#endif
#include "../client/player/LocalPlayer.h"
#include "../client/multiplayer/MultiPlayerLevel.h"
#include "../client/player/input/KeyboardInput.h"
#include "../client/sound/SoundEngine.h"
#include "../world/entity/MobFactory.h"
#include "../raknet/RakPeerInterface.h"
#include "../world/level/Explosion.h"
#include "../world/level/tile/entity/FurnaceTileEntity.h"
#include "../world/level/tile/entity/BrewingStandTileEntity.h"
#include "../world/item/alchemy/ThrownPotion.h"
#include "../world/inventory/BaseContainerMenu.h"
#ifndef STANDALONE_SERVER
#include "../client/particle/TakeAnimationParticle.h"
#endif
#include "../world/entity/EntityFactory.h"
#include "../world/entity/item/PrimedTnt.h"
#include "../world/entity/projectile/Arrow.h"
#include "../world/level/tile/entity/ChestTileEntity.h"
#include "../client/player/RemotePlayer.h"
#include "../world/level/tile/LevelEvent.h"
#include "../world/entity/item/FallingTile.h"

static MultiPlayerLevel* mpcast(Level* l) { return (MultiPlayerLevel*) l; }

namespace {
double nativeJoinTime() {
    return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
}
}

ClientSideNetworkHandler::ClientSideNetworkHandler(Minecraft* minecraft, IRakNetInstance* raknetInstance, double (*joinClock)())
:	minecraft(minecraft),
	raknetInstance(raknetInstance),
    joinClock(joinClock ? joinClock : nativeJoinTime),
	level(NULL),
	requestNextChunkPosition(0),
    requestNextChunkIndex(0)
{
	rakPeer = raknetInstance->getPeer();
}

ClientSideNetworkHandler::~ClientSideNetworkHandler()
{
    NativeEntityReplication::negotiate(serverGuid,false);
}

void ClientSideNetworkHandler::recenterChunkRequests()
{
	if (!level)
		return;

	arrangeRequestChunkOrder();
	requestNextChunk();
}

void ClientSideNetworkHandler::requestNextChunk()
{
	// Keep a small nearest-first window in flight instead of one round trip per
	// chunk. Retain outstanding coordinates across recentering to avoid duplicates.
	while (requestNextChunkIndex < NumRequestChunks &&
	       pendingChunkRequests.size() < (size_t)chunkRequestWindow)
	{
		const int index = requestNextChunkIndex++;
		++requestNextChunkPosition;
		const IntPair& chunk = requestNextChunkIndexList[index];
		const auto key = std::make_pair(chunk.x, chunk.y);
		if (chunksLoaded[index] || pendingChunkRequests.count(key)) continue;
		pendingChunkRequests.insert(key);
		RequestChunkPacket packet(chunk.x, chunk.y);
		raknetInstance->send(packet);
	}
	if (areAllChunksLoaded()) finishChunkRequests();
}

bool ClientSideNetworkHandler::areAllChunksLoaded()
{
	for (int i = 0; i < NumRequestChunks; ++i)
		if (!isChunkLoaded(requestNextChunkIndexList[i].x, requestNextChunkIndexList[i].y)) return false;
	return true;
}

bool ClientSideNetworkHandler::isChunkLoaded(int x, int z)
{
	for (int i = 0; i < NumRequestChunks; ++i) {
		if (requestNextChunkIndexList[i].x == x && requestNextChunkIndexList[i].y == z)
			{
                const auto receipt = receivedChunks.find(std::make_pair(x, z));
                return chunksLoaded[i] && level && level->hasChunkNow(x, z) &&
                    receipt != receivedChunks.end() && level->getChunk(x, z)->residencyIdentity() == receipt->second;
            }
	}
	return false;
	//return areAllChunksLoaded();
}

void ClientSideNetworkHandler::beginJoin() {
    NativeEntityReplication::negotiate(serverGuid,false);
    nativeEpoch = 0; nativeDimension = 0;
    raknetInstance->setNativeFrameState(0, 0);
    joinState.begin(joinClock());
    authoritativeInventory = false;
    serverGuid = RakNet::UNASSIGNED_RAKNET_GUID;
}

void ClientSideNetworkHandler::cancelJoin() {
    NativeEntityReplication::negotiate(serverGuid,false);
    nativeEpoch = 0;
    raknetInstance->setNativeFrameState(0, 0);
    // Invalidate callbacks before closing the transport. A queued StartGame must
    // never install a world behind an error screen or after returning to menus.
    joinState.cancel();
    if (minecraft->player) {
        minecraft->player->nativeInventoryReady = false;
        minecraft->player->nativeTransactions.reset();
    }
    raknetInstance->setIsLoggedIn(false);
    raknetInstance->disconnect();
}

bool ClientSideNetworkHandler::hasJoinTimedOut() const {
    return joinState.expired(joinClock());
}

void ClientSideNetworkHandler::onConnect(const RakNet::RakNetGUID& hostGuid)
{
    if (!joinState.connected(joinClock())) return;
	LOGI("onConnect, server guid: %s, local guid: %s\n", hostGuid.ToString(), rakPeer->GetMyGUID().ToString());
	serverGuid = hostGuid;

	clearChunksLoaded();
	LoginPacket packet(minecraft->user->name.c_str(), SharedConstants::NetworkProtocolVersion);
    packet.nativeEntityReplication=true;
	raknetInstance->send(packet);
}

void ClientSideNetworkHandler::onUnableToConnect()
{
    if (!joinState.active()) return;
	LOGI("onUnableToConnect\n");
    cancelJoin();
#ifndef STANDALONE_SERVER
    minecraft->setScreen(new DisconnectionScreen("Could not connect to TCPE server"));
#endif
}

void ClientSideNetworkHandler::onDisconnect(const RakNet::RakNetGUID& guid)
{
    if (!joinState.active() || guid != serverGuid) return;
    NativeEntityReplication::negotiate(guid,false);
	LOGI("onDisconnect\n");
    joinState.cancel();
	raknetInstance->setIsLoggedIn(false);
	// A disconnected server snapshot must never become a local simulation.
	// Otherwise mobs/drops become ghosts, AI starts on stale remote entities,
	// and the cached world can be saved as though it were authoritative.
	if (level) level->isClientSide = true;
	if (minecraft->player) {
        minecraft->player->nativeInventoryReady = false;
        minecraft->player->nativeTransactions.reset();
    }
#ifndef STANDALONE_SERVER
	minecraft->setScreen(new DisconnectionScreen("Disconnected from TCPE server"));
#endif
}

void ClientSideNetworkHandler::handle(const RakNet::RakNetGUID& source, LoginStatusPacket* packet) {
    if (!joinState.acceptsWorld() || source != serverGuid) return;
	if (packet->status == LoginStatus::Success) {
		raknetInstance->setIsLoggedIn(true);
		return;
	}

	if (packet->status == LoginStatus::Failed_ClientOld) {
		LOGI("Disconnect! Client is outdated!\n");
        cancelJoin();
#ifndef STANDALONE_SERVER
		minecraft->setScreen(new DisconnectionScreen("Could not connect: Outdated client!"));
#endif
	}
	if (packet->status == LoginStatus::Failed_ServerOld) {
		LOGI("Disconnect! Server is outdated!\n");
        cancelJoin();
#ifndef STANDALONE_SERVER
		minecraft->setScreen(new DisconnectionScreen("Could not connect: Outdated server!"));
#endif
	}
}


void ClientSideNetworkHandler::handle(const RakNet::RakNetGUID& source, StartGamePacket* packet)
{
	if (!joinState.acceptsWorld() || source != serverGuid) return;
    NativeEntityReplication::negotiate(source,packet->nativeEpoch && packet->nativeEntityReplication);
    joinState.worldStarted(joinClock());
	LOGI("StartGamePacket\n");

#ifdef RPI
	if (packet->gameType != GameType::Creative) {
		minecraft->setScreen(new DisconnectionScreen("Could not connect: Incompatible server!"));
		return;
	}
#endif

	const std::string& levelId = LevelStorageSource::TempLevelId;
	LevelStorageSource* storageSource = minecraft->getLevelSource();
	storageSource->deleteLevel(levelId);
	//level = new Level(storageSource->selectLevel(levelId, true), "temp", packet->levelSeed, SharedConstants::StorageVersion);
    const int generatorVersion=LevelSettings::validateGeneratorVersion(packet->levelGeneratorVersion);
	MultiPlayerLevel* level = new MultiPlayerLevel(
		storageSource->selectLevel(levelId, true),
		"temp",
		LevelSettings(packet->levelSeed, LevelSettings::validateGameType(packet->gameType), generatorVersion),
        // This argument selects terrain bounds, not the level.dat format.
        // Using StorageVersion silently turned infinite servers into finite
        // client worlds, so negative spawn chunks could never become ready.
        generatorVersion, Dimension::getNew(packet->nativeEpoch ? packet->nativeDimension : 0));
	level->isClientSide = true;
    nativeEpoch = packet->nativeEpoch;
    nativeDimension = nativeEpoch ? packet->nativeDimension : 0;
    raknetInstance->setNativeFrameState(nativeDimension, nativeEpoch);

	bool isCreative = (packet->gameType == GameType::Creative);
	LocalPlayer* player = new LocalPlayer(minecraft, level, minecraft->user, level->dimension->id, isCreative);
	player->owner = rakPeer->GetMyGUID();
	player->entityId = packet->entityId;
	player->moveTo(packet->x, packet->y, packet->z, player->yRot, player->xRot);

	LOGI("new pos: %f, %f [%f - %f]\n", player->x, player->z, player->bb.y0, player->bb.y1);

	minecraft->setLevel(level, "ClientSideNetworkHandler -> setLevel", player);
	minecraft->setIsCreativeMode(isCreative);
}

NetEventCallback* ClientSideNetworkHandler::routePacket(const RakNet::RakNetGUID& source, bool framed, int dimension, unsigned epoch, int type) {
    if (source != serverGuid || !joinState.active()) return NULL;
    if (type == PACKET_NATIVE_DIMENSION) return !framed && nativeEpoch ? this : NULL;
    if (nativeEpoch) return framed && epoch == nativeEpoch && dimension == nativeDimension ? this : NULL;
    return framed ? NULL : this;
}

void ClientSideNetworkHandler::handle(const RakNet::RakNetGUID& source, NativeDimensionPacket* packet) {
    if (source != serverGuid || !joinState.active() || !level || !minecraft->player ||
        !packet->valid || packet->acknowledgement || !nativeEpoch ||
        packet->epoch != nativeEpoch + 1 || level->isJavaServerLevel() ||
        !minecraft->isLevelGenerated()) return;
    const int generator = LevelSettings::validateGeneratorVersion(packet->generator);
    Level* previous = level;
    auto* destination = new MultiPlayerLevel(new MemoryLevelStorage(), "native-remote-dimension",
        LevelSettings(packet->seed, minecraft->isCreativeMode() ? GameType::Creative : GameType::Survival, generator),
        generator, Dimension::getNew(packet->dimension));
    destination->isClientSide = true;
    minecraft->player->nativeInventoryReady = false;
    minecraft->player->nativeTransactions.reset();
    minecraft->player->stopUsingItem();
    bufferedBlockUpdates.clear();
    clearChunksLoaded();
    nativeEpoch = packet->epoch;
    nativeDimension = packet->dimension;
    raknetInstance->setNativeFrameState(nativeDimension, nativeEpoch);
    minecraft->attachNativeDimension(destination, packet->x, packet->y, packet->z, false);
    minecraft->player->yRot = minecraft->player->yRotO = packet->yaw;
    minecraft->player->xRot = minecraft->player->xRotO = packet->pitch;
    level = destination;
    LevelStorage* oldStorage = previous->getLevelStorage();
    delete previous;
    oldStorage->closeAll();
    delete oldStorage;
    NativeDimensionPacket ack = *packet;
    ack.acknowledgement = true;
    raknetInstance->send(ack);
    arrangeRequestChunkOrder();
    requestNextChunk();
#ifndef STANDALONE_SERVER
    minecraft->soundEngine->update(minecraft->player, 1.f);
    level->playSound(minecraft->player, "portal.travel", 1.f, 1.f);
#endif
}

void ClientSideNetworkHandler::handle(const RakNet::RakNetGUID& source, MessagePacket* packet)
{
	LOGI("MessagePacket\n");
#ifndef STANDALONE_SERVER
	minecraft->gui.addMessage(packet->message.C_String());
#endif
}

void ClientSideNetworkHandler::handle(const RakNet::RakNetGUID& source, SetTimePacket* packet)
{
	if (!level)
		return;

	LOGI("SetTimePacket\n");
	level->setTime(packet->time);
}

void ClientSideNetworkHandler::handle(const RakNet::RakNetGUID& source, AddEntityPacket* packet)
{
	if (!level || level->isJavaServerLevel() || !packet->valid)
		return;

    if (packet->nativeState) {
        if(!nativeEpoch || source!=serverGuid || !NativeEntityReplication::enabled(source))return;
        if (Entity* existing = level->getEntity(packet->entityId)) {
            packet->applyProjectile(existing);
            return;
        }
    }

	Entity* e = EntityFactory::CreateEntity(packet->type, level);
	if (!e)
		return;

	e->entityId = packet->entityId;
	e->setPos(packet->x, packet->y, packet->z);

	// Entity Specific stuff here
	switch (packet->type)
	{
		case EntityTypes::IdFallingTile: {
			int data = -packet->data();
            FallingTile* ft = (FallingTile*) e;
            ft->tile = data & 0xff;
            ft->data = data >> 16;
		}
		case EntityTypes::IdArrow: {
			Entity* owner = level->getEntity(packet->data());
			if (owner && owner->isMob())
				((Arrow*)e)->ownerId = owner->entityId;
			break;
		}
		case EntityTypes::IdThrownPotion: {
            // Aux is the potion value, never a Throwable owner entity id.
            ThrownPotion* potion=static_cast<ThrownPotion*>(e);
            potion->potion=packet->data() & 0x60ff;
            potion->xd=packet->xd; potion->yd=packet->yd; potion->zd=packet->zd;
            break;
        }
		default:
			break;
	}

    if (packet->nativeState) packet->applyProjectile(e);
    else if (packet->hasMovementData()) {
		/*
		e->xd = packet->xd;
		e->yd = packet->yd;
		e->zd = packet->zd;
		*/
		e->lerpMotion(packet->xd, packet->yd, packet->zd);
		//LOGI("Client: reading entity with %f, %f, %f\n", e->xd, e->yd, e->zd);
	}

	mpcast(level)->putEntity(packet->entityId, e);
}
void ClientSideNetworkHandler::handle( const RakNet::RakNetGUID& source, AddPaintingPacket* packet ) {
	if (!level)
		return;

	Painting* painting = new Painting(level, packet->xTile, packet->yTile, packet->zTile, packet->dir, packet->motive);
	mpcast(level)->putEntity(packet->entityId, painting);
}
void ClientSideNetworkHandler::handle(const RakNet::RakNetGUID& source, AddMobPacket* packet)
{
	LOGI("AddMobPacket (%p)\n", level);

	if (!level) {
		LOGW("Trying to add a mob with no level!\n");
		//we skip this since we will get this player anyway when we request level
		return;
	}
	if (!packet->type) {
		LOGE("Trying to add a mob without a type id\n");
		return;
	}

	Mob* mob = MobFactory::CreateMob(packet->type, level);
	if (!mob) {
		LOGE("Server tried to add an unknown mob type! :%d\n", packet->type);
		return;
	}

	mob->entityId = packet->entityId;
	mob->moveTo(packet->x, packet->y, packet->z, packet->yRot, packet->xRot);
	mob->getEntityData()->assignValues(&packet->unpack);
    if (Slime* slime = dynamic_cast<Slime*>(mob)) slime->applySynchedSize();
	level->addEntity(mob);
}

void ClientSideNetworkHandler::handle(const RakNet::RakNetGUID& source, AddPlayerPacket* packet)
{
	if (!level) {
		//we skip this since we will get this player anyway when we request level
		return;
	}
	LOGI("AddPlayerPacket\n");

	Player* player = new RemotePlayer(level, minecraft->isCreativeMode());
	minecraft->gameMode->initAbilities(player->abilities);
	player->entityId = packet->entityId;
	level->addEntity(player);

	player->moveTo(packet->x, packet->y, packet->z, packet->yRot, packet->xRot);
	player->name = packet->name.C_String();
	player->owner = packet->owner;
	player->getEntityData()->assignValues(&packet->unpack);
    int slot = Inventory::MAX_SELECTION_SIZE;
    if (packet->carriedItemId == 0) {
        player->inventory->clearSlot(slot);
    } else {
        ItemInstance newItem(packet->carriedItemId, 1, packet->carriedItemAuxValue);
        player->inventory->replaceSlot(slot, &newItem);
    }
    player->inventory->moveToSelectedSlot(slot, true);
	//player->resetPos();

	std::string message = packet->name.C_String();
	message += " joined the game";
#ifndef STANDALONE_SERVER
	minecraft->gui.addMessage(message);
#endif
}

void ClientSideNetworkHandler::handle(const RakNet::RakNetGUID& source, RemovePlayerPacket* packet) {
	if (!level || source == minecraft->player->owner) return;

	if (Player* player = findPlayer(level, packet->entityId, &packet->owner)) {
		player->reallyRemoveIfPlayer = true;
		level->removeEntity(player);
	}

	//for (int i = (int)level->players.size()-1; i >= 0; --i) {
	//	if (level->players[i]->owner == source) {
	//		level->players[i]->reallyRemoveIfPlayer = true;
	//		level->players.erase(level->players.begin() + i);
	//		break;
	//	}
	//}

	//if (!player) return;

	//std::string message = packet->name.C_String();
	//message += " joined the game";
	//minecraft->gui.addMessage(message);
}

void ClientSideNetworkHandler::handle(const RakNet::RakNetGUID& source, RemoveEntityPacket* packet)
{
	if (!level) return;

	Entity* entity = level->getEntity(packet->entityId);
	LOGI("RemoveEntityPacket %p %p, %d\n", entity, minecraft->player, entity?(int)(entity->isPlayer()): -1);
	if (!entity) return;

	level->removeEntity(entity);
}

void ClientSideNetworkHandler::handle(const RakNet::RakNetGUID& source, AddItemEntityPacket* packet)
{
    if (source != serverGuid) return;
	if (!level) return;

	// A server can refresh the remaining count after a partial pickup.
	// Update in place: putEntity's legacy map insertion cannot replace an ID.
	if (Entity* existing = level->getEntity(packet->id)) {
		if (existing->isItemEntity()) {
			static_cast<ItemEntity*>(existing)->item = ItemInstance(packet->itemId, packet->itemCount, packet->auxValue);
		}
		return;
	}

	ItemEntity* entity = new ItemEntity(level, packet->x, packet->y, packet->z, ItemInstance(packet->itemId, packet->itemCount, packet->auxValue));
	entity->xd = packet->xa();
	entity->yd = packet->ya();
	entity->zd = packet->za();
	//LOGI("item-entity @ client: %f, %f, %f\n", entity->xd, entity->yd, entity->zd);

	mpcast(level)->putEntity(packet->id, entity);
}

void ClientSideNetworkHandler::handle(const RakNet::RakNetGUID& source, TakeItemEntityPacket* packet) {
    if (source != serverGuid) return;
	if (!level) return;

	Entity* e = level->getEntity(packet->itemId);
	if (!e)
		return;
	
	ItemInstance item;
	if (e->isItemEntity()) {
		item = ((ItemEntity*) e)->item;
#ifndef STANDALONE_SERVER
		if (Entity* to = level->getEntity(packet->playerId))
			minecraft->particleEngine->add(new TakeAnimationParticle(level, (ItemEntity*)e, to, -0.5f));
#endif
	}
	else if (e->getEntityTypeId() == EntityTypes::IdArrow)
		item = ItemInstance(Item::arrow);

	if (item.isNull())
		return;

	// The server sends the inventory snapshot after accepting a pickup. Do
	// not add or re-drop a predicted copy here: the client can still be showing
	// a stale/full inventory while the authoritative pickup is in flight.
	// Older TCPE hosts do not send inventory snapshots; retain their legacy
	// pickup behavior until a snapshot with native hotbar state identifies one.
	if (!authoritativeInventory && minecraft->player && !minecraft->player->nativeTransactionsEnabled() &&
		minecraft->player->entityId == packet->playerId) {
		minecraft->player->inventory->add(&item);
		if (item.count > 0) {
			DropItemPacket dropPacket(packet->playerId, item);
			minecraft->raknetInstance->send(dropPacket);
		}
	}
	level->playSound(e, "random.pop", 0.2f, 1.0f * 2.f);
}

void ClientSideNetworkHandler::handle(const RakNet::RakNetGUID& source, MovePlayerPacket* packet)
{
	if (!level)
		return;

	//printf("MovePlayerPacket\n");
	Entity* entity = level->getEntity(packet->entityId);
	if (entity)
	{
		entity->lerpTo(packet->x, packet->y, packet->z, packet->yRot, packet->xRot, 3);
	}
}

void ClientSideNetworkHandler::handle(const RakNet::RakNetGUID& source, MoveEntityPacket* packet)
{
	if (!level)
		return;

	//printf("MovePlayerPacket\n");
	Entity* entity = level->getEntity(packet->entityId);
	if (entity && entity != minecraft->player)
	{
		float xRot = packet->hasRot? packet->xRot : entity->xRot;
		float yRot = packet->hasRot? packet->yRot : entity->yRot;
		entity->lerpTo(packet->x, packet->y, packet->z, yRot, xRot, 3);
	}
}

void ClientSideNetworkHandler::handle(const RakNet::RakNetGUID& source, UpdateBlockPacket* packet)
{
	if (!level) return;

	//LOGI("UpdateBlockPacket @ %d, %d, %d\n", packet->x, packet->y, packet->z);

	int x = packet->x, z = packet->z;

	if (isChunkLoaded(x >> 4, z >> 4))
	{
		//LOGI("chunk is loaded - UPDATE @ %d, %d, %d -- %d, %d\n", x, packet->y, z, packet->blockId, packet->blockData);

		int y = packet->y;
		int tileId = Tile::transformToValidBlockId(packet->blockId, x, y, z);
		level->setTileAndData(x, y, z, tileId, packet->blockData);
	} else {
		SBufferedBlockUpdate update;
		update.blockId = packet->blockId;
		update.blockData = packet->blockData;
		update.setData = true;
		update.x = packet->x;
		update.y = packet->y;
		update.z = packet->z;
		bufferedBlockUpdates.push_back(update);
	}
}

void ClientSideNetworkHandler::handle(const RakNet::RakNetGUID& source, ExplodePacket* packet) {
	if (!level) return;
	Explosion explosion(level, NULL, packet->x, packet->y, packet->z, packet->r);
	explosion.toBlow.insert(packet->toBlow.begin(), packet->toBlow.end());
	explosion.finalizeExplosion();
}

void ClientSideNetworkHandler::handle(const RakNet::RakNetGUID& source, LevelEventPacket* packet) {
	if (!level) return;
	if(packet->eventId == LevelEvent::ALL_PLAYERS_SLEEPING) {
		minecraft->player->setAllPlayersSleeping();
	}
	else {
		minecraft->level->levelEvent(NULL, packet->eventId, packet->x, packet->y, packet->z, packet->data);
	}
}

void ClientSideNetworkHandler::handle(const RakNet::RakNetGUID& source, TileEventPacket* packet) {
	if (!level) return;
	minecraft->level->tileEvent(packet->x, packet->y, packet->z, packet->b0, packet->b1);
}

void ClientSideNetworkHandler::handle(const RakNet::RakNetGUID& source, EntityEventPacket* packet) {
	if (!level) return;

	Entity* e = level->getEntity(packet->entityId);
	if (e) e->handleEntityEvent(packet->eventId);
}

void ClientSideNetworkHandler::handle(const RakNet::RakNetGUID& source, ChunkDataPacket* packet)
{
	if (source != serverGuid) return;
	if (!level) {
		LOGI("level @ handle ChunkDataPacket is 0\n");
		return;
	}
	//LOGI("ChunkDataPacket\n");

	LevelChunk* chunk = level->getChunkSource()->create(packet->x, packet->z);
	if (!chunk || chunk->isEmpty())
	{
		LOGI("Failed to find write-able chunk\n");
		return;
	}

    // A full snapshot can replace 32K voxels. Suppress per-voxel light jobs
    // while applying it, then schedule bounded ranges, never million-job bursts.
    struct SnapshotLightBatch {
        Level* world;bool active;
        explicit SnapshotLightBatch(Level* l):world(l),active(l->isClientSide&&!l->isJavaServerLevel()){if(active)world->setUpdateLights(false);}
        void finish(){if(active){world->setUpdateLights(true);active=false;}}
        ~SnapshotLightBatch(){finish();}
    } lightBatch(level);
	//unsigned char* blockIds = chunk->getBlockData();
	DataLayer& blockData = chunk->data;

	const int setSize = LEVEL_HEIGHT / 8;
	const int setShift = 4; // power of LEVEL_HEIGHT / 8

	bool recalcHeight = false;

	int x0 = 16, x1 = 0, z0 = 16, z1 = 0, y0 = LEVEL_HEIGHT, y1 = 0;
	int rx = packet->x << 4;
	int rz = packet->z << 4;

	unsigned char readBlockBuffer[setSize];
	unsigned char readDataBuffer[setSize / 2];

	for (int i = 0; i < CHUNK_COLUMNS; i++)
	{
		unsigned char updateBits = 0;
		packet->chunkData.Read(updateBits);

		if (updateBits > 0)
		{
			recalcHeight = true;

			int colX = (i % CHUNK_WIDTH);
			int colZ = (i / CHUNK_WIDTH);
			int colDataPosition = colX << 11 | colZ << 7;

			for (int set = 0; set < 8; set++)
			{
				if ((updateBits & (1 << set)) != 0) 
				{
					packet->chunkData.Read((char*)readBlockBuffer, setSize);
					packet->chunkData.Read((char*)readDataBuffer, setSize / 2);

					for (int part = 0; part < setSize; part++)
					{
						//if (readBlockBuffer[part] == ((Tile*)Tile::grass)->id)
						//	readBlockBuffer[part] = 255;
						int x = rx + colX;
						int y = (set << setShift) + part;
						int z = rz + colZ;

						int tileId = Tile::transformToValidBlockId(readBlockBuffer[part], x, y, z);
						level->setTileNoUpdate(x, y, z, tileId);
					}
					// ((part & 1) == 0) ? readDataBuffer[part >> 1] & 0xf : (readDataBuffer[part >> 1] & 0xf0) >> 4

					//packet->chunkData.Read((char*)(&blockIds[colDataPosition + (set << setShift)]), setSize);
					// block data is only 4 bits per block
					//packet->chunkData.Read((char*)(&blockData.data[(colDataPosition + (set << setShift)) >> 1]), setSize >> 1);

					memcpy(&blockData.data[(colDataPosition + (set << setShift)) >> 1], readDataBuffer, setSize >> 1);
				}

				if ((set << setShift) < y0)
				{
					y0 = (set << setShift);
				}
				if ((set << setShift) + (LEVEL_HEIGHT / 8) - 1 > y1)
				{
					y1 = (set << setShift) + (LEVEL_HEIGHT / 8) - 1;
				}
			}
			if ((i % CHUNK_WIDTH) < x0)
			{
				x0 = (i % CHUNK_WIDTH);
			}
			if ((i % CHUNK_WIDTH) > x1)
			{
				x1 = (i % CHUNK_WIDTH);
			}
			if ((i / CHUNK_WIDTH) < z0)
			{
				z0 = (i / CHUNK_WIDTH);
			}
			if ((i / CHUNK_WIDTH) > z1)
			{
				z1 = (i / CHUNK_WIDTH);
			}
		}
	}

 	if (recalcHeight)
 	{
		chunk->recalcHeightmapOnly();
// 		//chunk->recalcBlockLights();
 		level->setTilesDirty((packet->x << 4) + x0, y0, (packet->z << 4) + z0, (packet->x << 4) + x1, y1, (packet->z << 4) + z1);
// 		int rx = packet->x << 4;
// 		int rz = packet->z << 4;
// 		level->updateLight(LightLayer::Block, x0 + rx - 1, y0, z0 + rz - 1, x1 + rx + 1, y1, z1 + rz + 1);
// 		//for (int cx = x0; cx < x1; cx++)
// 		//{
// 		//	for (int cz = z0; cz < z1; cz++)
// 		//	{
// 		//		for (int cy = y0; cy < y1; cy++)
// 		//		{
// 					//level->updateLight(LightLayer::Sky, cx + rx, cy, cz + rz, cx + rx, cy, cz + rz);
// 		//			level->updateLight(LightLayer::Block, cx + rx - 1, cy, cz + rz - 1, cx + rx + 1, cy, cz + rz + 1);
// 		//		}
// 		//	}
// 		//}
// 
 	}
    lightBatch.finish();
    // Packets carry voxel IDs/metadata, not light arrays. Recompute only after
    // the complete authoritative snapshot. Missing network chunks stay absent.
    if(level->isClientSide&&!level->isJavaServerLevel()) {
        chunk->lightLava();
        for(int bottom=0;bottom<128;bottom+=64) {
            level->updateLight(LightLayer::Block,rx-1,bottom,rz-1,rx+16,bottom+63,rz+16);
            level->updateLight(LightLayer::Sky,rx-1,bottom,rz-1,rx+16,bottom+63,rz+16);
        }
    }
	chunk->unsaved = false;

	receivedChunks[std::make_pair(packet->x, packet->z)] = chunk->residencyIdentity();
    // Expand only after this server has delivered a verified compressed full
    // snapshot. Legacy servers retain the smaller raw-payload window.
    if (packet->fullSnapshot) chunkRequestWindow = MaxPendingChunkRequests;
	pendingChunkRequests.erase(std::make_pair(packet->x, packet->z));
	for (int i = 0; i < NumRequestChunks; ++i) {
		if (requestNextChunkIndexList[i].x == packet->x && requestNextChunkIndexList[i].y == packet->z) {
			chunksLoaded[i] = true;
			break;
		}
	}

	if (areAllChunksLoaded()) finishChunkRequests();
	else requestNextChunk();
}

void ClientSideNetworkHandler::finishChunkRequests()
{
    joinState.worldReady();
	if (!requestedChunksReadySent) {
		requestedChunksReadySent = true;
		ReadyPacket packet(ReadyPacket::READY_REQUESTEDCHUNKS);
		raknetInstance->send(packet);
	}
	// Recentered windows can finish later; their buffered updates still apply.

	for (unsigned int i = 0; i < bufferedBlockUpdates.size(); i++)
	{
		const SBufferedBlockUpdate& update = bufferedBlockUpdates[i];
		int tileId = Tile::transformToValidBlockId( update.blockId, update.x, update.y, update.z );
		if (update.setData)
			level->setTileAndData(update.x, update.y, update.z, tileId, update.blockData);
		else
			level->setTile(update.x, update.y, update.z, tileId);
	}
	bufferedBlockUpdates.clear();
}

class _ChunkSorter
{
public:
    _ChunkSorter(int x, int z)
    :   x(x),
        y(z)
    {
    }
    
    bool operator() (const IntPair& a, const IntPair& b) {
        const int ax = a.x - x, ay = a.y - y;
        const int bx = b.x - x, by = b.y - y;
        return (ax*ax + ay*ay) < (bx*bx + by*by);
    }
private:
    int x;
    int y;
};


void ClientSideNetworkHandler::pruneChunkReceipts() {
    // A receipt is valid only while that authoritative chunk remains resident.
    for (auto it = receivedChunks.begin(); it != receivedChunks.end();) {
        if (!level || !level->hasChunkNow(it->first.first, it->first.second) ||
            level->getChunk(it->first.first,it->first.second)->residencyIdentity() != it->second)
            it = receivedChunks.erase(it);
        else ++it;
    }
}

void ClientSideNetworkHandler::arrangeRequestChunkOrder() {
    pruneChunkReceipts();
	requestNextChunkIndex = 0;
	requestNextChunkPosition = 0;

    const bool infiniteWorld = level && level->getLevelData()->getGeneratorVersion() == LGV_INFINITE;
    const int chunkRadius = CHUNK_CACHE_WIDTH / 2;

    // Default sort is around center of the world
    int cx = infiniteWorld ? 0 : CHUNK_CACHE_WIDTH / 2;
    int cz = infiniteWorld ? 0 : CHUNK_CACHE_WIDTH / 2;

    // If player exists, let's sort around him
    Player* p = minecraft? minecraft->player : NULL;
    if (p) {
        cx = Mth::floor(p->x / (float)CHUNK_WIDTH);
        cz = Mth::floor(p->z / (float)CHUNK_DEPTH);
    }

    if (infiniteWorld) {
        int idx = 0;
        for (int x = cx - chunkRadius; x < cx + chunkRadius; ++x) {
            for (int z = cz - chunkRadius; z < cz + chunkRadius; ++z) {
                requestNextChunkIndexList[idx].x = x;
                requestNextChunkIndexList[idx].y = z;
                ++idx;
            }
        }
    }
    else {
        for (int i = 0; i < NumRequestChunks; ++i) {
            requestNextChunkIndexList[i].x = i / CHUNK_CACHE_WIDTH;
            requestNextChunkIndexList[i].y = i % CHUNK_CACHE_WIDTH;
        }
    }

    _ChunkSorter sorter(cx, cz);
    std::sort(requestNextChunkIndexList, requestNextChunkIndexList + NumRequestChunks, sorter);

    for (int i = 0; i < NumRequestChunks; ++i) {
        const IntPair& chunk = requestNextChunkIndexList[i];
        // Local terrain generation is not an authoritative server response.
        chunksLoaded[i] = level && level->hasChunkNow(chunk.x, chunk.y) &&
            receivedChunks.count(std::make_pair(chunk.x, chunk.y)) != 0;
        if (!chunksLoaded[i]) receivedChunks.erase(std::make_pair(chunk.x, chunk.y));
    }
}

void ClientSideNetworkHandler::levelGenerated(Level* level)
{
    if (!joinState.active()) return;
	this->level = level;
	ReadyPacket packet(ReadyPacket::READY_CLIENTGENERATION);
	raknetInstance->send(packet);

    arrangeRequestChunkOrder();
	requestNextChunk();
}

void ClientSideNetworkHandler::handle(const RakNet::RakNetGUID& source, PlayerEquipmentPacket* packet)
{
	if (!level)
		return;

	Entity* entity = level->getEntity(packet->entityId);
	if (!entity || !entity->isPlayer())
		return;

	Player* player = (Player*)entity;
	// make sure it's not our local player
	if (player->owner == rakPeer->GetMyGUID())
	{
		printf("Attempted to modify local player's inventory\n");
		return;
	}
	// override the player's inventory
	//int slot = player->inventory->getSlot(packet->itemId, packet->itemAuxValue);
	//if (slot >= 0) {
	//	player->inventory->moveToSelectedSlot(slot, true);
		//item->id = packet->itemId;
		//item->setAuxValue(packet->itemAuxValue);
		//item->count = 63;
	int slot = Inventory::MAX_SELECTION_SIZE;
	if (slot >= 0) {
		if (packet->itemId == 0) {
			player->inventory->clearSlot(slot);
		} else {
			ItemInstance newItem(packet->itemId, 63, packet->itemAuxValue);
			player->inventory->replaceSlot(slot, &newItem);
		}
		player->inventory->moveToSelectedSlot(slot, true);
	} else {
		LOGW("Warning: Remote player doesn't have his thing, Odd!\n");
	}
}

void ClientSideNetworkHandler::handle(const RakNet::RakNetGUID& source, PlayerArmorEquipmentPacket* packet) {
	if (!level)
		return;

	Entity* entity = level->getEntity(packet->entityId);
	if (!entity || !entity->isPlayer())
		return;

	Player* player = (Player*)entity;
	// make sure it's not our local player, since that should be UpdateArmorPacket
	if (player->owner == rakPeer->GetMyGUID()) {
		printf("Attempted to modify local player's armor visually\n");
		return;
	}

	packet->fillIn(player);
}

void ClientSideNetworkHandler::handle(const RakNet::RakNetGUID& source, InteractPacket* packet)
{
	if (!level)
		return;

	Entity* src = level->getEntity(packet->sourceId);
	Entity* entity = level->getEntity(packet->targetId);
	if (src && entity && src->isPlayer())
	{
		Player* player = (Player*) src;
		if (InteractPacket::Attack == packet->action)
			minecraft->gameMode->attack(player, entity);
		if (InteractPacket::Interact == packet->action)
			minecraft->gameMode->interact(player, entity);
	}
}

void ClientSideNetworkHandler::handle(const RakNet::RakNetGUID& source, SetEntityDataPacket* packet)
{
	if (!level)
		return;

	LOGI("SetEntityDataPacket\n");

	Entity* e = level->getEntity(packet->id);
	if (e) {
		SynchedEntityData* data = e->getEntityData();
		if (data) {
			data->assignValues(&packet->getUnpackedData());
            if (Slime* slime = dynamic_cast<Slime*>(e)) slime->applySynchedSize();
        }
	}
}

void ClientSideNetworkHandler::handle( const RakNet::RakNetGUID& source, SetEntityMotionPacket* packet )
{
	if (!level)
		return;

	if (Entity* e = level->getEntity(packet->id)) {
		/*
		e->xd = packet->xd;
		e->yd = packet->yd;
		e->zd = packet->zd;
		*/
		e->lerpMotion(packet->xd, packet->yd, packet->zd);
	}
}

void ClientSideNetworkHandler::handle(const RakNet::RakNetGUID& source, AnimatePacket* packet)
{
	if (!level)
		return;

    // Own player - Then don't play... :
    if (minecraft->player->entityId == packet->entityId) {
        if (packet->action == AnimatePacket::Swing) return;
    }

	Entity* entity = level->getEntity(packet->entityId);
	if (!entity || !entity->isPlayer())
        return;
    
	Player* player = (Player*) entity;

    switch (packet->action) {
	case AnimatePacket::Swing:
		player->swing();
		break;
	case AnimatePacket::WAKE_UP:
		player->stopSleepInBed(false, false, false);
		break;
	default:
		LOGW("Unknown Animate action: %d\n", packet->action);
		break;
	}
}

void ClientSideNetworkHandler::handle(const RakNet::RakNetGUID& source, UseItemPacket* packet)
{
}

void ClientSideNetworkHandler::handle(const RakNet::RakNetGUID& source, SetHealthPacket* packet)
{
	if (!level || !minecraft->player)
		return;

	minecraft->player->hurtTo(packet->health);
}

void ClientSideNetworkHandler::handle(const RakNet::RakNetGUID& source, SetSpawnPositionPacket* packet) {
	if (!level || !minecraft || !minecraft->player) return;
	if (!level->inRange(packet->x, packet->y, packet->z)) return;

	minecraft->player->setRespawnPosition(Pos(packet->x, packet->y, packet->z));
	level->getLevelData()->setSpawn(packet->x, packet->y, packet->z);
}

void ClientSideNetworkHandler::handle(const RakNet::RakNetGUID& source, HurtArmorPacket* packet) {
    if (!level || !minecraft->player) {
        return;
    }

    if (minecraft->player->nativeTransactionsEnabled()) return;
    minecraft->player->hurtArmor(packet->dmg);
}

void ClientSideNetworkHandler::handle(const RakNet::RakNetGUID& source, RespawnPacket* packet)
{
	if (level) {
		//LOGI("RespawnPacket! %d\n", findPlayer(level, packet->entityId, NULL));
		NetEventCallback::handle(level, source, packet );
	}
}

void ClientSideNetworkHandler::handle(const RakNet::RakNetGUID& source, ContainerOpenPacket* packet)
{
	if (!level || !minecraft || !minecraft->player)
		return;

    if (packet->type == ContainerType::BREWING_STAND) {
        if (source != serverGuid || level->isJavaServerLevel() || packet->size != 4 ||
            !minecraft->player->nativeTransactionsEnabled()) return;
#ifndef STANDALONE_SERVER
        BrewingStandTileEntity* te=new BrewingStandTileEntity();
        te->clientSideOnly=true;
        minecraft->player->openBrewingStand(te);
        if (minecraft->player->containerMenu)
            minecraft->player->containerMenu->containerId=packet->containerId;
#endif
        return;
    }
	if (packet->type == ContainerType::FURNACE) {
		FurnaceTileEntity* te = new FurnaceTileEntity();
		te->clientSideOnly = true;
		minecraft->player->openFurnace(te);
		if (minecraft->player->containerMenu)
			minecraft->player->containerMenu->containerId = packet->containerId;
	}
	if (packet->type == ContainerType::CONTAINER) {
		ChestTileEntity* te = new ChestTileEntity();
		te->clientSideOnly = true;
		minecraft->player->openContainer(te);
		if (minecraft->player->containerMenu)
			minecraft->player->containerMenu->containerId = packet->containerId;
	}
}

void ClientSideNetworkHandler::handle(const RakNet::RakNetGUID& source, ContainerClosePacket* packet)
{
	if (minecraft && minecraft->player && minecraft->player->containerMenu)
		minecraft->player->closeContainer();
}

void ClientSideNetworkHandler::handle(const RakNet::RakNetGUID& source, ContainerSetContentPacket* packet)
{
    if (source != serverGuid || !packet->valid) return;
	if (!minecraft || !minecraft->player)
		return;

    if (packet->containerId == 0 && packet->nativeState.present) {
        if (joinState.active() && minecraft->player->nativeApplySnapshot(packet->items,packet->hotbar,packet->nativeState))authoritativeInventory=true;
        return;
    }
    if (minecraft->player->nativeTransactionsEnabled()) return;
    if (packet->containerId == 0) {
        if (packet->items.size() > static_cast<unsigned int>(minecraft->player->inventory->getContainerSize() - Inventory::MAX_SELECTION_SIZE)) return;
        if (packet->hotbar.present) authoritativeInventory = true;
        for (unsigned int i = 0; i < packet->items.size(); ++i) {
            minecraft->player->inventory->setItem(Inventory::MAX_SELECTION_SIZE + i, &packet->items[i]);
        }
        if (packet->hotbar.present) packet->hotbar.apply(minecraft->player->inventory);
        else for (unsigned int i=0;i<packet->items.size();++i)
            if (!packet->items[i].isNull()) minecraft->player->inventory->linkEmptySlot(Inventory::MAX_SELECTION_SIZE+i);
        minecraft->player->nativeInventoryRestored();
    } else if (minecraft->player->containerMenu && minecraft->player->containerMenu->containerId == packet->containerId) {
        if (packet->items.size() > minecraft->player->containerMenu->getItems().size()) return;
        for (unsigned int i = 0; i < packet->items.size(); ++i) {
            minecraft->player->containerMenu->setSlot(i, &packet->items[i]);
        }
    }
}

void ClientSideNetworkHandler::handle(const RakNet::RakNetGUID& source, ContainerSetSlotPacket* packet)
{
    if (source != serverGuid || !packet->valid || !minecraft || !minecraft->player ||
        !minecraft->player->containerMenu ||
        minecraft->player->containerMenu->containerId != packet->containerId ||
        packet->slot < 0 || static_cast<unsigned int>(packet->slot) >= minecraft->player->containerMenu->getItems().size())
        return;

    if (minecraft->player->nativeTransactionsEnabled()) return;
    minecraft->player->containerMenu->setSlot(packet->slot, &packet->item);
}

void ClientSideNetworkHandler::handle(const RakNet::RakNetGUID& source, ContainerSetDataPacket* packet)
{
	//LOGI("ContainerSetData\n");
	if (minecraft->player && minecraft->player->containerMenu && minecraft->player->containerMenu->containerId == packet->containerId) {
		//LOGI("client: SetData2 %d, %d\n", packet->id, packet->value);
		minecraft->player->containerMenu->setData(packet->id, packet->value);
	}
}

void ClientSideNetworkHandler::handle( const RakNet::RakNetGUID& source, ChatPacket* packet )
{
#ifndef STANDALONE_SERVER
	minecraft->gui.displayClientMessage(packet->message);
#endif
}

void ClientSideNetworkHandler::handle(const RakNet::RakNetGUID& source, SignUpdatePacket* packet)
{
	if (!level)
		return;

	TileEntity* te = level->getTileEntity(packet->x, packet->y, packet->z);
	if (TileEntity::isType(te, TileEntityType::Sign)) {
		SignTileEntity* ste = (SignTileEntity*) te;
		if (ste->isEditable()) {
			for (int i = 0; i < SignTileEntity::NUM_LINES; i++) {
				ste->messages[i] = packet->lines[i];
			}
			//ste->setChanged();
		}
	}
}

void ClientSideNetworkHandler::handle(const RakNet::RakNetGUID& source, AdventureSettingsPacket* packet) {
    if (!level)
		return;
	//assert(level != NULL && "level is NULL @ handle(AdventureSettingsPacket*)");

    packet->fillIn(level->adventureSettings);
}

void ClientSideNetworkHandler::clearChunksLoaded()
{
	requestNextChunkIndex = 0;
	requestNextChunkPosition = 0;
	receivedChunks.clear();
	pendingChunkRequests.clear();
    chunkRequestWindow = 4;
	requestedChunksReadySent = false;

	// Init the chunk positions
	for (int i = 0; i < NumRequestChunks; ++i) {
		requestNextChunkIndexList[i].x = i / CHUNK_CACHE_WIDTH;
		requestNextChunkIndexList[i].y = i % CHUNK_CACHE_WIDTH;
		chunksLoaded[i] = false;
	}
}

void ClientSideNetworkHandler::handle(const RakNet::RakNetGUID& source, WeatherPacket* packet){
    if(source!=serverGuid)return;
    if(!level||!packet->valid||!level->isClientSide)return;
    level->getLevelData()->weather=packet->state;
}

void ClientSideNetworkHandler::handle(const RakNet::RakNetGUID& source, WeatherLightningPacket* packet) {
    if(source!=serverGuid || !level || !packet->valid || !level->isClientSide || level->isJavaServerLevel())return;
    WeatherLightningRuntime::receive(*level,packet->bolt,packet->phase);
}
