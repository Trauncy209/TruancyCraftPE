#include "NativeOperators.h"
#include <sstream>
#include <cmath>
#include "../world/item/ArmorItem.h"

#include "ServerSideNetworkHandler.h"
#include "NativeInventoryTransactions.h"
#include "../world/level/Level.h"
#include "../world/level/storage/LevelStorage.h"
#include "../world/entity/player/Player.h"
#include "../world/entity/player/Inventory.h"
#include "../world/Container.h"
#include "../world/inventory/BaseContainerMenu.h"
#include "packet/PacketInclude.h"

#include "RakNetInstance.h"
#include "../client/Minecraft.h"
#include "../client/player/LocalPlayer.h"
#include "../client/gamemode/GameMode.h"
#include "../raknet/RakPeerInterface.h"
#include "../raknet/PacketPriority.h"
#ifndef STANDALONE_SERVER
#include "../client/sound/SoundEngine.h"
#endif
#include "../server/ServerPlayer.h"
#include "../world/entity/item/FallingTile.h"

#include "packet/NativeDimensionPacket.h"
#include "../world/level/portal/PortalForcer.h"

class NativeLevelTransport : public IRakNetInstance {
    ServerSideNetworkHandler& handler;
    Level* world;
public:
    NativeLevelTransport(ServerSideNetworkHandler& handler, Level* world) : handler(handler), world(world) {}
    RakNet::RakPeerInterface* getPeer() { return handler.connection->getPeer(); }
    bool isMyLocalGuid(const RakNet::RakNetGUID& id) { return handler.connection->isMyLocalGuid(id); }
    void announceServer(const std::string& name) { handler.connection->announceServer(name); }
    void send(Packet& p) { handler.broadcastScoped(world, p, RakNet::UNASSIGNED_RAKNET_GUID); }
    void send(const RakNet::RakNetGUID& id, Packet& p) { handler.sendScoped(world, id, p); }
    void send(Packet* p) { if (p) { send(*p); delete p; } }
    void send(const RakNet::RakNetGUID& id, Packet* p) { if (p) { send(id, *p); delete p; } }
};

// LevelListener does not carry a source-world parameter. Bind that provenance
// once here, rather than letting the currently rendered world select recipients.
class NativeLevelListener : public LevelListener {
    ServerSideNetworkHandler& handler;
    Level* world;
public:
    NativeLevelListener(ServerSideNetworkHandler& handler, Level* world) : handler(handler), world(world) {}
    void tileChanged(int x, int y, int z) { handler.selectLevel(world); handler.tileChanged(x,y,z); }
    void tileBrightnessChanged(int,int,int) {}
    void entityAdded(Entity* e) { handler.selectLevel(world); handler.entityAdded(e); }
    void entityRemoved(Entity* e) { handler.selectLevel(world); handler.entityRemoved(e); }
    void levelEvent(Player* p,int t,int x,int y,int z,int data) { handler.selectLevel(world); handler.levelEvent(p,t,x,y,z,data); }
    void tileEvent(int x,int y,int z,int a,int b) { handler.selectLevel(world); handler.tileEvent(x,y,z,a,b); }
};

void ServerSideNetworkHandler::registerLevel(Level* world) {
    if (!world || world->isClientSide || world->isJavaServerLevel()) return;
    if (!levelTransports.count(world)) {
        levelTransports[world].reset(new NativeLevelTransport(*this, world));
        levelListeners[world].reset(new NativeLevelListener(*this, world));
        world->addListener(levelListeners[world].get());
    }
    world->raknetInstance = levelTransports[world].get();
}
void ServerSideNetworkHandler::selectLevel(Level* world) {
    registerLevel(world);
    level = world;
    raknetInstance = world ? world->raknetInstance : connection;
}
void ServerSideNetworkHandler::sendScoped(Level* world, const RakNet::RakNetGUID& id, Packet& packet) {
    AddEntityPacket* spawn = dynamic_cast<AddEntityPacket*>(&packet);
    auto it = dimensionSessions.find(id.g);
    const bool nativePotions=it!=dimensionSessions.end()&&it->second.epoch&&NativeEntityReplication::enabled(id);
    if(auto* mob=dynamic_cast<AddMobPacket*>(&packet))mob->nativePotions=nativePotions;
    if(auto* data=dynamic_cast<SetEntityDataPacket*>(&packet))data->nativePotions=nativePotions;
    // Both the v1 capability and a dimension-framed session are required.
    // Never reuse the previous recipient's setting in a mixed-version broadcast.
    if (spawn) {
        spawn->nativeState = it != dimensionSessions.end() && it->second.epoch &&
            NativeEntityReplication::enabled(id);
        if (spawn->correction && !spawn->nativeState) return;
    }
    if (it == dimensionSessions.end()) {
        for (Player* player : world->players) if (player->owner == id && player != minecraft->player) {
            connection->send(id, packet); break;
        }
        return;
    }
    if (!it->second.player || it->second.player->level != world) return;
    DimensionSession& session = it->second;
    if (session.awaiting) return;
    if (session.epoch) {
        NativeDimensionFrame frame(packet, world->dimension->id, session.epoch);
        connection->send(id, frame);
    } else connection->send(id, packet);
}
void ServerSideNetworkHandler::broadcastScoped(Level* world, Packet& packet, const RakNet::RakNetGUID& exclude) {
    for (Player* p : world->players)
        if (p->owner != exclude && p != minecraft->player) sendScoped(world, p->owner, packet);
}
NetEventCallback* ServerSideNetworkHandler::routePacket(const RakNet::RakNetGUID& source, bool framed, int dimension, unsigned epoch, int type) {
    auto it = dimensionSessions.find(source.g);
    if (it == dimensionSessions.end()) {
        if (framed || type != PACKET_LOGIN) return NULL;
        selectLevel(minecraft->overworldLevel ? minecraft->overworldLevel : minecraft->level);
        return this;
    }
    DimensionSession& session = it->second;
    if (!session.player || session.player->removed) return NULL;
    if (session.epoch ? (!framed || epoch != session.epoch || dimension != session.player->dimension) : framed) return NULL;
    if (session.awaiting && type != PACKET_NATIVE_DIMENSION) return NULL;
    selectLevel(session.player->level);
    return this;
}

#define TIMES(x) for(int itc ## __LINE__ = 0; itc ## __LINE__ < x; ++ itc ## __LINE__)

ServerSideNetworkHandler::ServerSideNetworkHandler(Minecraft* minecraft, IRakNetInstance* raknetInstance)
:	minecraft(minecraft),
    connection(raknetInstance),
	raknetInstance(raknetInstance),
	level(NULL)
{
	allowIncomingConnections(false);
	rakPeer = raknetInstance->getPeer();
}

ServerSideNetworkHandler::~ServerSideNetworkHandler()
{
    for(auto& entry:dimensionSessions){RakNet::RakNetGUID guid;guid.g=entry.first;NativeEntityReplication::negotiate(guid,false);}
    for (auto& entry : levelListeners) {
        entry.first->removeListener(entry.second.get());
        entry.first->raknetInstance = connection;
    }

	for (unsigned int i = 0; i < _pendingPlayers.size(); ++i)
		delete _pendingPlayers[i];
}

void ServerSideNetworkHandler::tileChanged(int x, int y, int z)
{
	//LOGI("tileChanged(%d, %d, %d)\n", x, y, z);

	// broadcast change event
	UpdateBlockPacket packet(x, y, z, level->getTile(x, y, z), level->getData(x, y, z));
    broadcastScoped(level, packet, RakNet::UNASSIGNED_RAKNET_GUID);
}

Packet* ServerSideNetworkHandler::getAddPacketFromEntity( Entity* entity ) {
	if (entity->isMob() && !entity->isPlayer()) { //@fix: This code is duplicated. See if it can be unified.
#ifdef STANDALONE_SERVER
        return new AddMobPacket((Mob*)entity);
#else
		if (minecraft->player) {
			// I guess this should always be true, but it crashed somewhere in this
			// function once and I only see this one as a potential problem
			return new AddMobPacket((Mob*)entity);
		}
#endif
	}
	else if (entity->isPlayer()) {

	} else if (entity->isItemEntity()) {
		AddItemEntityPacket* packet = new AddItemEntityPacket((ItemEntity*)entity);
		entity->xd = packet->xa();
		entity->yd = packet->ya();
		entity->zd = packet->za();
		//LOGI("item-entity @ server: %f, %f, %f\n", e->xd, e->yd, e->zd);
		return packet;
	} else if(entity->isHangingEntity()) {
		return new AddPaintingPacket((Painting*) entity);
	} else {
        int type = entity->getEntityTypeId();
        int data = entity->getAuxData();

        if (EntityTypes::IdFallingTile == type) {
            FallingTile* ft = (FallingTile*) entity;
            data = -(ft->tile | (ft->data << 16));
        }

		//LOGI("Server: adding entity with %f, %f, %f\n", e->xd, e->yd, e->zd);
		AddEntityPacket* packet = new AddEntityPacket(entity, data);
		/*
		entity->xd = packet->xd;
		entity->yd = packet->yd;
		entity->zd = packet->zd;
		*/
		return packet;
	}
	return NULL;
}
void ServerSideNetworkHandler::entityAdded(Entity* e) {
    if (e->isPlayer()) {
        Player* player = static_cast<Player*>(e);
        AddPlayerPacket add(player); broadcastScoped(level, add, player->owner);
        PlayerArmorEquipmentPacket armor(player); broadcastScoped(level, armor, player->owner);
        return;
    }
	Packet* packet = getAddPacketFromEntity(e);
	if(packet != NULL) {
		if (e->isMob() && !e->isPlayer()) {
			redistributePacket(packet, rakPeer->GetMyGUID());
			delete packet;
		} else {
			raknetInstance->send(packet);
			// raknetInstance->send always deletes package
		}
		
	}
}

void ServerSideNetworkHandler::entityRemoved(Entity* e)
{
	if (!e->isPlayer()) { //@fix: This code MIGHT be duplicated. See if it can be unified.
		RemoveEntityPacket packet(e->entityId);
		redistributePacket(&packet, rakPeer->GetMyGUID());
	} else { // Is a player
		RemovePlayerPacket packet((Player*) e);
		redistributePacket(&packet, rakPeer->GetMyGUID());
	}
}

void ServerSideNetworkHandler::redistributePacket(Packet* packet, const RakNet::RakNetGUID& fromPlayer)
{
    broadcastScoped(level, *packet, fromPlayer);
}

void ServerSideNetworkHandler::displayGameMessage(const std::string& message)
{
#ifndef STANDALONE_SERVER
	minecraft->gui.addMessage(message);
#else
	LOGI("%s\n", message.c_str());
#endif
	MessagePacket packet(message.c_str());
    // Chat/system messages remain network-wide; gameplay stays world-scoped.
    for (auto& entry : levelTransports)
        broadcastScoped(entry.first, packet, RakNet::UNASSIGNED_RAKNET_GUID);
}

void ServerSideNetworkHandler::handle(const RakNet::RakNetGUID& source, ChatPacket* packet)
{
#ifdef STANDALONE_SERVER
    Player* sender=getPlayer(source);if(!sender)return;
    std::string text=packet->message;const std::string prefix="<"+sender->name+"> ";if(text.compare(0,prefix.size(),prefix)==0)text.erase(0,prefix.size());
    if(!text.empty()&&text[0]=='/'){
        auto reply=[&](const std::string& message){MessagePacket response(message.c_str());raknetInstance->send(source,response);};
        std::istringstream input(text);std::string command;input>>command;
        if(command=="/op"||command=="/deop"){reply("Operator grants are console-only.");return;}
        if(!NativeOperators::allowed(sender->name)){reply("You do not have permission to change world settings.");return;}
        if(command=="/weather") {
            std::string kind,duration,extra;input>>kind;int seconds=300;
            if(input>>duration){try{size_t used=0;long parsed=std::stol(duration,&used);if(used!=duration.size()||parsed<1||parsed>50000)throw 0;seconds=int(parsed);}catch(...){reply("Usage: /weather clear|rain|thunder [seconds: 1-50000]");return;}}
            if((input>>extra)||!level->getLevelData()->weather.command(kind.c_str(),seconds*20)){reply("Usage: /weather clear|rain|thunder [seconds: 1-50000]");return;}
            WeatherPacket update(level->getLevelData()->weather);raknetInstance->send(update);level->saveLevelData();reply("World weather updated.");return;
        }
        if(command=="/time"){std::string action,value,extra;input>>action>>value;long time=-1;try{size_t used=0;time=std::stol(value,&used);if(used!=value.size())time=-1;}catch(...){if(value=="day")time=0;else if(value=="night")time=9600;}
            if(action!="set"||time<0||time>2147483647L||(input>>extra)){reply("Usage: /time set day|night|NUMBER");return;}level->setTime(time);SetTimePacket update(time);raknetInstance->send(update);reply("World time updated.");return;}
        if(command=="/gamerule"){std::string rule,value,extra;input>>rule>>value;if((value!="true"&&value!="false")||(input>>extra)){reply("Usage: /gamerule keepInventory|doDaylightCycle true|false");return;}bool enabled=value=="true";
            if(rule=="keepInventory")level->getLevelData()->setKeepInventory(enabled);else if(rule=="doDaylightCycle"){level->adventureSettings.doTickTime=enabled;AdventureSettingsPacket update(level->adventureSettings);raknetInstance->send(update);}else{reply("Unsupported game rule.");return;}level->saveLevelData();reply("World rule updated.");return;}
        reply("Unsupported command. Available: /time, /gamerule, /weather. Creative controls are not enabled.");return;
    }
    displayGameMessage("<"+sender->name+"> "+text);
#else
    displayGameMessage(packet->message);
#endif
}

void ServerSideNetworkHandler::onNewClient(const RakNet::RakNetGUID& clientGuid)
{
	LOGI("onNewClient, client guid: %s\n", clientGuid.ToString());
}

void ServerSideNetworkHandler::onDisconnect(const RakNet::RakNetGUID& guid)
{
    NativeEntityReplication::negotiate(guid,false);
    auto session = dimensionSessions.find(guid.g);
    if (session != dimensionSessions.end() && session->second.player) selectLevel(session->second.player->level);
    // A transport can disappear after Login but before READY_CLIENTGENERATION.
    // Those players never entered the level and must not be saved as a fresh
    // incomplete bootstrap over the existing player record. Release the name
    // reservation too, so the next connection can log in immediately.
    for (auto it = _pendingPlayers.begin(); it != _pendingPlayers.end();) {
        Player* pending = *it;
        if (pending->owner == guid) {
            it = _pendingPlayers.erase(it);
            delete pending;
        } else ++it;
    }
	if (!level) return;
    dimensionSessions.erase(guid.g);
	LOGI("onDisconnect\n");

	const PlayerList& players = level->players;
	for (unsigned int i = 0; i < players.size(); i++)
	{
		Player* player = players[i];

		if (player->owner == guid)
		{
			std::string message = player->name;
			message += " disconnected from the game";
			displayGameMessage(message);

			if (!level->saveNetworkPlayer(player))
                LOGE("Failed saving native player %s\n", player->name.c_str());
			//RemoveEntityPacket packet(player->entityId);
			//raknetInstance->send(packet);
			player->reallyRemoveIfPlayer = true;
			level->removeEntity(player);
			//level->removePlayer(player);
			
			LOGI("&e@disc: %p", player);

			break;
		}
	}
}

void ServerSideNetworkHandler::handle(const RakNet::RakNetGUID& source, LoginPacket* packet)
{
	if (!level) return;
	if (!_allowIncoming) return;

	LOGI("LoginPacket\n");

	int loginStatus = LoginStatus::Success;
	//
	// Bad/incompatible client version
	//
	bool oldClient = packet->clientNetworkVersion < SharedConstants::NetworkProtocolLowestSupportedVersion;
	bool oldServer = packet->clientNetworkLowestSupportedVersion > SharedConstants::NetworkProtocolVersion;
	if (oldClient || oldServer)
		loginStatus = oldClient? LoginStatus::Failed_ClientOld : LoginStatus::Failed_ServerOld;

	RakNet::BitStream bitStream;
	LoginStatusPacket(loginStatus).write(&bitStream);
	rakPeer->Send(&bitStream, HIGH_PRIORITY, RELIABLE_ORDERED, 0, source, false);

	if (LoginStatus::Success != loginStatus)
		return;

	//
	// Valid client version
	//
    std::string loginName = packet->clientName.C_String();
    std::string loginKey = loginName;
    for (size_t i = 0; i < loginKey.size(); ++i) if (loginKey[i] >= 'A' && loginKey[i] <= 'Z') loginKey[i] += 'a' - 'A';
    std::vector<Player*> sessions;
    for (auto& entry : dimensionSessions) if (entry.second.player) sessions.push_back(entry.second.player);
    if (minecraft->player) sessions.push_back(minecraft->player);
    sessions.insert(sessions.end(), _pendingPlayers.begin(), _pendingPlayers.end());
    for (size_t i = 0; i < sessions.size(); ++i) {
        std::string key = sessions[i]->name;
        for (size_t j = 0; j < key.size(); ++j) if (key[j] >= 'A' && key[j] <= 'Z') key[j] += 'a' - 'A';
        if (key == loginKey) {
            if (sessions[i]->owner != source) rakPeer->CloseConnection(source, true);
            return; // Never let two sessions overwrite the same player record.
        }
    }
	Player* newPlayer = new ServerPlayer(minecraft, level);

	minecraft->gameMode->initAbilities(newPlayer->abilities);
	newPlayer->owner = source;
	newPlayer->name = packet->clientName.C_String();
	int restored = level->loadNetworkPlayer(newPlayer);
    if (restored < 0) {
        LOGE("Refusing to overwrite unreadable player save for %s\n", newPlayer->name.c_str());
        delete newPlayer;
        rakPeer->CloseConnection(source, true);
        return;
    }
    _pendingPlayers.push_back(newPlayer);
    DimensionSession session;
    session.player = newPlayer;
    session.epoch = packet->nativeDimensions ? 1 : 0;
    if (newPlayer->dimension == -1) {
        if (!session.epoch) { _pendingPlayers.pop_back(); delete newPlayer; rakPeer->CloseConnection(source, true); return; }
        Level* destination = minecraft->getNativeDimension(-1);
        if (!destination) { _pendingPlayers.pop_back(); delete newPlayer; rakPeer->CloseConnection(source, true); return; }
        newPlayer->level = destination;
    } else if (newPlayer->dimension != 0) {
        _pendingPlayers.pop_back(); delete newPlayer; rakPeer->CloseConnection(source, true); return;
    }
    dimensionSessions[source.g] = session;
    NativeEntityReplication::negotiate(source,session.epoch && packet->nativeEntityReplication);
    selectLevel(newPlayer->level);

	// Reset the player so he doesn't spawn inside blocks
	while (newPlayer->y > 0) {
		newPlayer->setPos(newPlayer->x, newPlayer->y, newPlayer->z);
		if (level->getCubes(newPlayer, newPlayer->bb).size() == 0) break;
		newPlayer->y += 1;
	}
	newPlayer->moveTo(newPlayer->x, newPlayer->y - newPlayer->heightOffset, newPlayer->z, newPlayer->yRot, newPlayer->xRot);

	// send world seed
	{
        RakNet::BitStream bitStream;

        // @todo: Read from LevelData?
		int gameType = minecraft->isCreativeMode()
			? GameType::Creative
			: GameType::Survival;

        StartGamePacket start(
            level->getSeed(),
            level->getLevelData()->getGeneratorVersion(),
            gameType,
            newPlayer->entityId,
            newPlayer->x, newPlayer->y - newPlayer->heightOffset, newPlayer->z
        );
        start.nativeEpoch = session.epoch;
        start.nativeDimension = newPlayer->dimension;
        start.nativeEntityReplication=NativeEntityReplication::enabled(source);
        start.write(&bitStream);

        rakPeer->Send(&bitStream, HIGH_PRIORITY, RELIABLE_ORDERED, 0, source, false);
	}
}

void ServerSideNetworkHandler::handle(const RakNet::RakNetGUID& source, ReadyPacket* packet)
{
	if (!level) return;

	if (packet->type == ReadyPacket::READY_CLIENTGENERATION)
		onReady_ClientGeneration(source);

	if (packet->type == ReadyPacket::READY_REQUESTEDCHUNKS)
		onReady_RequestedChunks(source);
}

void ServerSideNetworkHandler::onReady_ClientGeneration(const RakNet::RakNetGUID& source)
{
	Player* newPlayer = popPendingPlayer(source);
	if (!newPlayer) {
		for (int i = 0; i < 3; ++i)
			LOGE("We don't have a user associated with this player!\n");
		return;
	}
    selectLevel(newPlayer->level);
	// Create a bitstream that can be used by everyone (after ::reset() )
	RakNet::BitStream bitStream;

	// send level info
    WeatherPacket weather(level->getLevelData()->weather);
    raknetInstance->send(source,weather);
    SetTimePacket time(level->getTime()); raknetInstance->send(source, time);

	// send adventure settings (includes showNameTags, etc.)
	bitStream.Reset();
    AdventureSettingsPacket settings(level->adventureSettings); raknetInstance->send(source, settings);

	// send all pre-existing players to the new player
	const PlayerList& players = level->players;
	for (unsigned int i = 0; i < players.size(); i++) {
		Player* player = players[i];

        bitStream.Reset();
        AddPlayerPacket add(player); raknetInstance->send(source, add);

        if (player->getArmorTypeHash()) {
            bitStream.Reset();
            PlayerArmorEquipmentPacket armor(player); raknetInstance->send(source, armor);
        }
	}

	level->addEntity(newPlayer);
#ifndef STANDALONE_SERVER
	minecraft->gui.addMessage(newPlayer->name + " joined the game");
#else
	LOGW("%s joined the game\n", newPlayer->name.c_str());
#endif

	// Send all Entities to the new player
	for (unsigned int i = 0; i < level->entities.size(); ++i) {
		Entity* e = level->entities[i];
		Packet* packet = getAddPacketFromEntity(e);
		if(packet != NULL) {
			bitStream.Reset();
			raknetInstance->send(source, *packet);
			delete packet;
		}
	}

	// Additional packets
	// * set spawn
	/*
	bitStream.Reset();
	SetSpawnPositionPacket spawnPacket(level->getSharedSpawnPos());
	raknetInstance->send(source, spawnPacket);
	rakPeer->Send(&bitStream, HIGH_PRIORITY, RELIABLE_ORDERED, 0, source, false);
	*/

	// Restore the server-owned inventory after client initialization has cleared it.
    static_cast<ServerPlayer*>(newPlayer)->sendInventory();
    SetHealthPacket restoredHealth(newPlayer->health);
    raknetInstance->send(source, restoredHealth);

    // broadcast the new player to all other players
	bitStream.Reset();

}

//
// Messages to be sent after client has finished applying changes
//
void ServerSideNetworkHandler::onReady_RequestedChunks(const RakNet::RakNetGUID& source)
{
	RakNet::BitStream bitStream;
	// Send all TileEntities to the new player
	for (unsigned int i = 0; i < level->tileEntities.size(); ++i) {
		TileEntity* e = level->tileEntities[i];
		Packet* packet = e->getUpdatePacket();
		if (packet != NULL) {
			bitStream.Reset();
			raknetInstance->send(source, *packet);
			delete packet;
		}
	}
}

void ServerSideNetworkHandler::queueDimension(Player* player, int destination) {
    if (!player || player == minecraft->player || player->removed || player->health <= 0 ||
        player->level->isClientSide || player->level->isJavaServerLevel() ||
        (destination != 0 && destination != -1) || destination == player->dimension ||
        player->level->getEntity(player->entityId) != player) return;
    auto it = dimensionSessions.find(player->owner.g);
    if (it == dimensionSessions.end() || it->second.player != player || !it->second.epoch || it->second.awaiting) return;
    for (auto pending : queuedTransfers) if (pending.first == player->entityId) return;
    queuedTransfers.emplace_back(player->entityId, destination);
}
void ServerSideNetworkHandler::processDimensionTransfers() {
    auto pending = queuedTransfers;
    queuedTransfers.clear();
    for (auto request : pending) {
        Player* player = NULL;
        DimensionSession* session = NULL;
        for (auto& entry : dimensionSessions) if (entry.second.player && entry.second.player->entityId == request.first) {
            session = &entry.second; player = session->player; break;
        }
        const bool respawn = request.second == -3;
        if (!player || !session->epoch || session->epoch == UINT32_MAX || session->awaiting ||
            player->removed || (!respawn && player->health <= 0) || (respawn && player->health > 0)) continue;
        Level* source = player->level;
        const int dimension = respawn ? 0 : request.second;
        Level* destination = minecraft->getNativeDimension(dimension);
        if (!destination || source == destination || source->getEntity(player->entityId) != player) continue;
        Vec3 arrival;
        if (respawn) {
            destination->validateSpawn();
            Pos spawn = player->hasRespawnPosition() ? player->getRespawnPosition() : destination->getSharedSpawnPos();
            arrival = Vec3(spawn.x+.5f, spawn.y+1.f, spawn.z+.5f);
        } else {
            Vec3 from;
            bool sourcePortal = PortalForcer::find(source, player->x, player->y-player->heightOffset, player->z, from, 4);
            bool linked = false;
            auto& links = minecraft->overworldLevel->getLevelData()->nativePortalLinks;
            for (const auto& link : links) {
                Vec3 a = dimension == -1 ? link.overworld : link.nether;
                Vec3 b = dimension == -1 ? link.nether : link.overworld;
                if (sourcePortal && (a.x-from.x)*(a.x-from.x)+(a.y-from.y)*(a.y-from.y)+(a.z-from.z)*(a.z-from.z) < 9 &&
                    PortalForcer::find(destination,b.x,b.y,b.z,arrival,3)) { linked = true; break; }
            }
            const float hellScale=minecraft->overworldLevel->getLevelData()->getHellScale();
            const float scale = dimension == -1 ? 1.f/hellScale : hellScale;
            if (!linked && !PortalForcer::prepare(destination, player->x*scale, player->y-player->heightOffset, player->z*scale, arrival)) continue;
            if (sourcePortal && !linked && links.size() < 4096) {
                LevelData::NativePortalLink link;
                link.overworld = dimension == -1 ? from : arrival;
                link.nether = dimension == -1 ? arrival : from;
                links.push_back(link);
            }
        }
        destination->getChunkAt(Mth::floor(arrival.x), Mth::floor(arrival.z));
        if (player->containerMenu) static_cast<ServerPlayer*>(player)->closeContainer();
        player->stopUsingItem();
        source->detachEntityForTransfer(player);
        session->awaiting = true;
        ++session->epoch;
        // Rejecting old-epoch actions must not strand an inventory sequence gap.
        auto* remote = static_cast<ServerPlayer*>(player);
        if (++remote->inventoryNonce == 0) ++remote->inventoryNonce;
        remote->inventoryAcknowledged = 0;
        remote->inventoryRevision = 0;
        remote->inventoryStatus = NativeInventoryAction::Accepted;
        player->level = destination;
        player->dimension = dimension;
        if (respawn) player->reset();
        player->removed = false;
        player->moveTo(arrival.x, arrival.y, arrival.z, player->yRot, player->xRot);
        if (respawn) player->resetPos(true);
        player->xo = player->xOld = player->x; player->yo = player->yOld = player->y; player->zo = player->zOld = player->z;
        player->xd = player->yd = player->zd = 0;
        player->fallDistance = 0;
        player->isInsidePortal = false; player->portalTime = 0; player->changingDimensionDelay = 10;
        destination->addEntity(player);
        if (!destination->saveNetworkPlayer(player)) LOGE("Dimension player save failed: %s\n", player->name.c_str());
        NativeDimensionPacket change;
        change.epoch = session->epoch; change.dimension = dimension;
        change.seed = destination->getSeed(); change.generator = destination->getLevelData()->getGeneratorVersion();
        change.x = player->x; change.y = player->y-player->heightOffset; change.z = player->z;
        change.yaw = player->yRot; change.pitch = player->xRot;
        connection->send(player->owner, change);
        minecraft->saveNativeWorlds();
    }
}
void ServerSideNetworkHandler::sendSnapshot(Player* player) {
    selectLevel(player->level);
    WeatherPacket weather(level->getLevelData()->weather); raknetInstance->send(player->owner, weather);
    SetTimePacket time(level->getTime()); raknetInstance->send(player->owner, time);
    AdventureSettingsPacket settings(level->adventureSettings); raknetInstance->send(player->owner, settings);
    SetHealthPacket health(player->health); raknetInstance->send(player->owner, health);
    for (Player* other : level->players) if (other != player) {
        AddPlayerPacket add(other); raknetInstance->send(player->owner, add);
        PlayerArmorEquipmentPacket armor(other); raknetInstance->send(player->owner, armor);
    }
    for (Entity* entity : level->entities) if (!entity->isPlayer()) {
        std::unique_ptr<Packet> add(getAddPacketFromEntity(entity));
        if (add) raknetInstance->send(player->owner, *add);
    }
    static_cast<ServerPlayer*>(player)->sendInventory();
}
void ServerSideNetworkHandler::handle(const RakNet::RakNetGUID& source, NativeDimensionPacket* packet) {
    auto it = dimensionSessions.find(source.g);
    if (!packet->valid || !packet->acknowledgement || it == dimensionSessions.end()) return;
    DimensionSession& session = it->second;
    if (!session.awaiting || packet->epoch != session.epoch || !session.player || packet->dimension != session.player->dimension) return;
    session.awaiting = false;
    sendSnapshot(session.player);

}

void ServerSideNetworkHandler::handle(const RakNet::RakNetGUID& source, MovePlayerPacket* packet)
{
	if (!level) return;
	Player* player = getPlayer(source);
	if (!player || player->entityId != packet->entityId ||
		!std::isfinite(packet->x) || !std::isfinite(packet->y) || !std::isfinite(packet->z) ||
		!std::isfinite(packet->xRot) || !std::isfinite(packet->yRot) ||
        std::abs(packet->x) >= Level::MAX_LEVEL_SIZE || std::abs(packet->z) >= Level::MAX_LEVEL_SIZE ||
        std::abs(packet->y) >= Level::MAX_LEVEL_SIZE) return;
	// Server collision/pickup queries need the current accepted position. Lerp
	// is for remote rendering: its tick can stop when the old chunk unloads,
	// leaving the server player permanently behind the client's moving window.
	player->xd = player->yd = player->zd = 0;
	player->moveTo(packet->x, packet->y, packet->z, packet->yRot, packet->xRot);
	level->getChunk(Mth::floor(player->x / 16.f), Mth::floor(player->z / 16.f));
	level->tick(player, false); // Update spatial membership without simulating another tick.
	redistributePacket(packet, source);
}

void ServerSideNetworkHandler::handle(const RakNet::RakNetGUID& source, RemoveBlockPacket* packet){
	if (!level) return;
    if(auto* player=dynamic_cast<ServerPlayer*>(getPlayer(source)))if(player->inventoryV1)return;

	Player* player = getPlayer(source);
	if (!player) return;

	player->swing();

	int x = packet->x, y = packet->y, z = packet->z;

	// code copied from GameMode.cpp
    // Legacy compatibility does not authorize remote edits or protected blocks.
    if (!player->isAlive() || level->adventureSettings.immutableWorld ||
        !level->inRange(x,y,z) || player->distanceToSqr(x+.5f,y+.5f,z+.5f)>64.f) return;
	int oldId = level->getTile(x, y, z);
	int data = level->getData(x, y, z);
	Tile* oldTile = Tile::tiles[oldId];
    if (!oldTile || oldTile == Tile::unbreakable || oldTile == Tile::invisible_bedrock) return;
	bool changed = level->setTile(x, y, z, 0);
	if (oldTile != NULL && changed) {
		level->playSound(x + 0.5f, y + 0.5f, z + 0.5f, oldTile->soundType->getBreakSound(), (oldTile->soundType->getVolume() + 1) / 2, oldTile->soundType->getPitch() * 0.8f);

		if (minecraft->gameMode->isSurvivalType() && player->canDestroy(oldTile))
			//oldTile->spawnResources(level, x, y, z, data, 1); //@todo
			oldTile->playerDestroy(level, player, x, y, z, data);

		oldTile->destroy(level, x, y, z, data);
	}
}

void ServerSideNetworkHandler::handle(const RakNet::RakNetGUID& source, RequestChunkPacket* packet)
{
	if (!level)
        return;

    LevelChunk* chunk = level->getChunk(packet->x, packet->z);

	if (!chunk || chunk->isEmpty())
        return;

    // Population writes cross chunk borders without individual block broadcasts.
    // Finish this chunk and its west/north population owners before snapshotting;
    // their southeast dependencies are satisfied by this loaded 3x3 halo.
    for (int dx = -1; dx <= 1; ++dx)
        for (int dz = -1; dz <= 1; ++dz)
            level->getChunk(packet->x + dx, packet->z + dz);
    chunk = level->getChunk(packet->x, packet->z);

	ChunkDataPacket cpacket(chunk->x, chunk->z, chunk,true);

	RakNet::BitStream bitStream;
    if (packet->compressedSnapshots) {
        CompressedChunkDataPacket compressed(chunk->x, chunk->z, chunk);
        raknetInstance->send(source, compressed);
    } else raknetInstance->send(source, cpacket);
    //LOGI("RequestChunkPacket @ (%d, %d). %d bytes\n", packet->x, packet->z, cpacket.chunkData.GetNumberOfBytesUsed());
	//LOGI("size: %d\n", bitStream.GetNumberOfBytesUsed());

    const LevelChunk::TEMap& teMap = chunk->getTileEntityMap();
    for (LevelChunk::TEMapCIterator cit = teMap.begin(); cit != teMap.end(); ++cit) {
        TileEntity* te = cit->second;
        if (Packet* p = te->getUpdatePacket()) {
            bitStream.Reset();
            p->write(&bitStream);
            raknetInstance->send(source, p);
        }
    }
}

void ServerSideNetworkHandler::levelGenerated( Level* level )
{
    selectLevel(level);
	
	if (minecraft->player) {
		minecraft->player->owner = rakPeer->GetMyGUID();
	}
	
    registerLevel(level);
#ifndef STANDALONE_SERVER
	allowIncomingConnections(minecraft->options.serverVisible);
#else
	allowIncomingConnections(true);
#endif
}

void ServerSideNetworkHandler::handle(const RakNet::RakNetGUID& source, PlayerEquipmentPacket* packet)
{
	if (!level) return;
    if(auto* player=dynamic_cast<ServerPlayer*>(getPlayer(source)))if(player->inventoryV1)return;

	Player* player = getPlayer(source);
	if (!player) return;
	if (rakPeer->GetMyGUID() == player->owner) return;

    // Equipment packets identify the held item, never its stack count.
    // Do not replace real survival stacks with the legacy fabricated 128 items.
    int slot = packet->itemId ? player->inventory->getSlot(packet->itemId, packet->itemAuxValue) : -1;
    if (!packet->itemId) for (int i = Inventory::MAX_SELECTION_SIZE; i < player->inventory->getContainerSize(); ++i) {
        ItemInstance* item = player->inventory->getItem(i);
        if (!item || item->isNull()) { slot = i; break; }
    }
    if (slot >= Inventory::MAX_SELECTION_SIZE) player->inventory->moveToSelectedSlot(slot, false);
    redistributePacket(packet, source);
}

void ServerSideNetworkHandler::handle(const RakNet::RakNetGUID& source, PlayerArmorEquipmentPacket* packet) {
    if (!level) return;
    if(auto* player=dynamic_cast<ServerPlayer*>(getPlayer(source)))if(player->inventoryV1)return;

    Player* player = getPlayer(source);
    if (!player) return;
    if (rakPeer->GetMyGUID() == player->owner) return;

    packet->fillIn(player);
    redistributePacket(packet, source);
}

void ServerSideNetworkHandler::handle(const RakNet::RakNetGUID& source, InteractPacket* packet) {
	if (!level) return;

	Entity* src = level->getEntity(packet->sourceId);
	Entity* entity = level->getEntity(packet->targetId);
	if (src && entity && src->isPlayer())
	{
		Player* player = (Player*) src;
		if (player->owner != source || !player->isAlive() || entity == player || !entity->isAlive()) return;
        if (!std::isfinite(player->x) || !std::isfinite(player->y) || !std::isfinite(player->z) ||
            player->distanceToSqr(entity)>64.f) return;
		if (InteractPacket::Attack == packet->action) {
			player->swing();
			minecraft->gameMode->attack(player, entity);
			if (ServerPlayer* remote = dynamic_cast<ServerPlayer*>(player)) remote->sendInventory();
		}
		if (InteractPacket::Interact == packet->action) {
			player->swing();
			minecraft->gameMode->interact(player, entity);
		}

		redistributePacket(packet, source);
	}
}

void ServerSideNetworkHandler::handle(const RakNet::RakNetGUID& source, AnimatePacket* packet)
{
	if (!level)
        return;

    // Own player -> invalid
    if (minecraft->player && minecraft->player->entityId == packet->entityId) {
        return;
    }

	Entity* entity = level->getEntity(packet->entityId);
	if (!entity || !entity->isPlayer())
        return;

    Player* player = (Player*) entity;

	switch (packet->action) {
	case AnimatePacket::Swing:
		player->swing();
		break;
	default:
		LOGW("Unknown Animate action: %d\n", packet->action);
		break;
	}
	redistributePacket(packet, source);
}

void ServerSideNetworkHandler::handle(const RakNet::RakNetGUID& source, UseItemPacket* packet)
{
	if (!level) return;
    if(auto* player=dynamic_cast<ServerPlayer*>(getPlayer(source)))if(player->inventoryV1)return;

	LOGI("UseItemPacket\n");
	Entity* entity = level->getEntity(packet->entityId);
	if (entity && entity->isPlayer()) {
		Player* player = (Player*) entity;
        if(player->owner!=source)return;
		int x = packet->x, y = packet->y, z = packet->z;
		Tile* t = Tile::tiles[level->getTile(x, y, z)];

		if (t == Tile::invisible_bedrock) return;
		if (t && t->use(level, x, y, z, player)) return;
		if (packet->item.isNull()) return;

		ItemInstance* item = &packet->item;

		if(packet->face == 255) {
            // Special case: x,y,z means direction-of-action
            player->aimDirection.set(packet->x / 32768.0f, packet->y / 32768.0f, packet->z / 32768.0f);
			minecraft->gameMode->useItem(player, level, item);
		}
		else {
			minecraft->gameMode->useItemOn(player, level, item, packet->x, packet->y, packet->z, packet->face,
				Vec3(packet->clickX + packet->x, packet->clickY + packet->y, packet->clickZ + packet->z));
		}
		
		//LOGW("Use Item not working! Out of synch?\n");

		// Don't have to redistribute (ugg.. this will mess up), cause tileUpdated is sent
		//redistributePacket(packet, source);
	}
}

void ServerSideNetworkHandler::handle(const RakNet::RakNetGUID& source, EntityEventPacket* packet) {
    if(!level)return;
    Player* player=getPlayer(source);
    if(!player||player->entityId!=packet->entityId)return;
    // V1 food completion is driven by the server's use duration.
    if(auto* remote=dynamic_cast<ServerPlayer*>(player))if(remote->inventoryV1)return;
    player->handleEntityEvent(packet->eventId);
}

void ServerSideNetworkHandler::handle(const RakNet::RakNetGUID& source, PlayerActionPacket* packet)
{
	if (!level) return;
	LOGI("PlayerActionPacket\n");
	Entity* entity = level->getEntity(packet->entityId);
	if (entity && entity->isPlayer()) {
		Player* player = (Player*) entity;
        if(player->owner!=source)return;
		if(packet->action == PlayerActionPacket::RELEASE_USE_ITEM) {
            if(auto* remote=dynamic_cast<ServerPlayer*>(player))if(remote->inventoryV1){remote->releaseNativeUsingItem();return;}
			minecraft->gameMode->releaseUsingItem(player);
			return;
		}
		else if(packet->action == PlayerActionPacket::STOP_SLEEPING) {
			player->stopSleepInBed(true, true, true);
		}
	}
}

void ServerSideNetworkHandler::handle( const RakNet::RakNetGUID& source, RespawnPacket* packet )
{
	if (!level) return;

    Player* player=getPlayer(source);
    if(!player||player->entityId!=packet->entityId||!std::isfinite(packet->x)||!std::isfinite(packet->y)||!std::isfinite(packet->z))return;
    if (player->dimension == -1 && player->health <= 0) {
        auto it = dimensionSessions.find(source.g);
        if (it != dimensionSessions.end() && it->second.epoch && !it->second.awaiting)
            queuedTransfers.emplace_back(player->entityId, -3);
        return;
    }
    if(auto* remote=dynamic_cast<ServerPlayer*>(player))if(remote->inventoryV1&&remote->isAlive())return;
	NetEventCallback::handle(level, source, packet );
    if(auto* remote=dynamic_cast<ServerPlayer*>(player))if(remote->inventoryV1)remote->sendInventory();
	redistributePacket(packet, source);
}

namespace {
bool validNativeStack(const ItemInstance& item) {
    if (item.id == 0) return item.count == 0 && item.getAuxValue() == 0;
    if (!item.getItem() || item.count < 0 || item.count > item.getMaxStackSize()) return false;
    // Zero-count backing slots can occur while a carried item is exhausted.
    return item.getAuxValue() >= 0;
}
bool validNativeHotbar(const NativeHotbarState& hotbar, const Inventory* inventory) {
    if (!hotbar.present) return true;
    if (hotbar.selected >= Inventory::MAX_SELECTION_SIZE) return false;
    for (int i = 0; i < Inventory::MAX_SELECTION_SIZE; ++i)
        if (hotbar.slots[i] != -1 && (hotbar.slots[i] < Inventory::MAX_SELECTION_SIZE ||
            hotbar.slots[i] >= inventory->getContainerSize())) return false;
    return true;
}
}

void ServerSideNetworkHandler::handle( const RakNet::RakNetGUID& source, SendInventoryPacket* packet )
{
	if (!level) return;

	Entity* entity = level->getEntity(packet->entityId);
	if (entity && entity->isPlayer() && ((Player*)entity)->owner == source) {
		Player* p = (Player*)entity;
        if(ServerPlayer* remote=dynamic_cast<ServerPlayer*>(p)) {
            if(packet->action.present) {
                const NativeInventoryAction& action=packet->action;
                if(!packet->valid||!remote->inventoryTransactionsSupported)return;
                if(action.nonce!=remote->inventoryNonce){int previous=remote->inventoryStatus;remote->inventoryStatus=NativeInventoryAction::WrongSession;remote->sendInventory();remote->inventoryStatus=previous;return;}
                if(action.sequence<=remote->inventoryAcknowledged){remote->sendInventory();return;}
                if(action.sequence!=remote->inventoryAcknowledged+1){int previous=remote->inventoryStatus;remote->inventoryStatus=NativeInventoryAction::SequenceGap;remote->sendInventory();remote->inventoryStatus=previous;return;}
                remote->inventoryV1=true;
                remote->inventoryStatus=NativeInventoryTransactions::apply(minecraft,remote,action,packet->hotbar,&packet->items);
                remote->inventoryAcknowledged=action.sequence;
                remote->sendInventory();return;
            }
            if(remote->inventoryV1){remote->sendInventory();return;}
        }
        const int expected = p->inventory->getContainerSize() - Inventory::MAX_SELECTION_SIZE;
        if (!packet->valid || packet->numItems != expected ||
            packet->items.size() != (size_t)(expected + SendInventoryPacket::NumArmorItems) ||
            (packet->extra & ~SendInventoryPacket::ExtraDrop) != 0 ||
            !validNativeHotbar(packet->hotbar, p->inventory)) return;
        for (const ItemInstance& item : packet->items) if (!validNativeStack(item)) return;
        for (int i = 0; i < SendInventoryPacket::NumArmorItems; ++i) {
            const ItemInstance& item = packet->items[expected + i];
            if (item.count > 0 && (!item.getItem()->isArmor() ||
                static_cast<ArmorItem*>(item.getItem())->slot != i)) return;
        }
        NativeHotbarState previousHotbar;
        previousHotbar.capture(p->inventory);
		p->inventory->replace(packet->items, packet->numItems);
        if (packet->hotbar.present) packet->hotbar.apply(p->inventory);
        else {
            previousHotbar.apply(p->inventory);
            for (int slot = Inventory::MAX_SELECTION_SIZE; slot < p->inventory->getContainerSize(); ++slot) {
                ItemInstance* item = p->inventory->getItem(slot);
                if (item && item->count > 0) p->inventory->linkEmptySlot(slot);
            }
        }
        for (int i=0;i<SendInventoryPacket::NumArmorItems;++i)
            if ((int)packet->items.size()>packet->numItems+i) p->setArmor(i,&packet->items[packet->numItems+i]);
		bool keepInventory = level->getLevelData() && level->getLevelData()->getKeepInventory();
		if (!keepInventory && (packet->extra & SendInventoryPacket::ExtraDrop) != 0) {
			p->inventory->dropAll(false);
            //@todo @armor : Drop armor
		}
	}
}

void ServerSideNetworkHandler::handle( const RakNet::RakNetGUID& source, DropItemPacket* packet )
{
	if (!level) return;
    if(auto* player=dynamic_cast<ServerPlayer*>(getPlayer(source)))if(player->inventoryV1)return;

	Entity* entity = level->getEntity(packet->entityId);
	if (entity && entity->isPlayer() && ((Player*)entity)->owner == source) {
        Player* p = (Player*)entity;
        int available = 0;
        for (int i = Inventory::MAX_SELECTION_SIZE; i < p->inventory->getContainerSize(); ++i) {
            ItemInstance* item = p->inventory->getItem(i);
            if (item && item->id == packet->item.id && item->getAuxValue() == packet->item.getAuxValue()) available += item->count;
        }
        int remaining = packet->item.count;
        if (remaining <= 0 || remaining > available) return;
        for (int i = Inventory::MAX_SELECTION_SIZE; remaining && i < p->inventory->getContainerSize(); ++i) {
            ItemInstance* item = p->inventory->getItem(i);
            if (!item || item->id != packet->item.id || item->getAuxValue() != packet->item.getAuxValue()) continue;
            int taken = item->count < remaining ? item->count : remaining;
            item->count -= taken; remaining -= taken;
            if (!item->count) p->inventory->clearSlot(i);
        }
        p->drop(new ItemInstance(packet->item), packet->dropType != 0);
    }
}

void ServerSideNetworkHandler::handle(const RakNet::RakNetGUID& source, ContainerClosePacket* packet) {
	if (!level) return;

	Player* p = findPlayer(level, &source);
	if (!p) return;

	if (p != minecraft->player)
		static_cast<ServerPlayer*>(p)->doCloseContainer();
}

void ServerSideNetworkHandler::handle(const RakNet::RakNetGUID& source, ContainerSetSlotPacket* packet) {
	if (!level) return;
    if(auto* player=dynamic_cast<ServerPlayer*>(getPlayer(source)))if(player->inventoryV1)return;

	Player* p = findPlayer(level, &source);
	if (!p) return;

	if (p->containerMenu == NULL) {
		LOGW("User has no container!\n");
		return;
	}
	if (p->containerMenu->containerId != packet->containerId)
	{
		LOGW("Wrong container id: %d vs %d\n", p->containerMenu->containerId, packet->containerId);
		return;
	}
	
    if (!packet->valid || !validNativeStack(packet->item) || packet->slot < 0) return;
    // FurnaceTileEntity::setItem indexes its fixed array directly.
    const size_t slotCount = p->containerMenu->getItems().size();
    if ((size_t)packet->slot >= slotCount) return;

	if (ContainerType::FURNACE == p->containerMenu->containerType) {
		//LOGI("Server:Setting slot %d: %s\n", packet->slot, packet->item.toString().c_str());
		p->containerMenu->setSlot(packet->slot, &packet->item);
		//p->containerMenu->setSlot(packet->slot, packet->item.isNull()? NULL : &packet->item);
	}
	if (ContainerType::CONTAINER == p->containerMenu->containerType) {
		//LOGI("Server:Setting slot %d: %s\n", packet->slot, packet->item.toString().c_str());
		p->containerMenu->setSlot(packet->slot, &packet->item);
		//p->containerMenu->setSlot(packet->slot, packet->item.isNull()? NULL : &packet->item);
	}
}

void ServerSideNetworkHandler::handle( const RakNet::RakNetGUID& source, SetHealthPacket* packet )
{
    if (!level) return;
    // V1 food, potions and health are owned by the server; no legacy heal upload.
    if (auto* remote=dynamic_cast<ServerPlayer*>(getPlayer(source)))
        if (remote->inventoryV1) return;
	for (unsigned int i = 0; i < level->players.size(); ++i) {
		Player* p = level->players[i];
		if (p->owner == source) {
			if (packet->health <= -32) {
				int diff = packet->health - SetHealthPacket::HEALTH_MODIFY_OFFSET;
				if (diff > 0) p->hurt(NULL, diff);
				else if (diff < 0) p->heal(-diff);
			}
			break;
		}
	}
}

void ServerSideNetworkHandler::handle( const RakNet::RakNetGUID& source, SignUpdatePacket* packet ) {
	redistributePacket(packet, source);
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

void ServerSideNetworkHandler::allowIncomingConnections( bool doAllow )
{
	if (doAllow) {
		raknetInstance->announceServer(minecraft->options.username);
	} else {
		raknetInstance->announceServer("");
	}
	_allowIncoming = doAllow;
}

Player* ServerSideNetworkHandler::popPendingPlayer( const RakNet::RakNetGUID& source )
{
	if (!level) {
		LOGE("Could not add player since Level is NULL!\n");
		return NULL;
	}

	for (unsigned int i = 0; i < _pendingPlayers.size(); ++i) {
		Player* p = _pendingPlayers[i];
		if (p->owner == source) {
			_pendingPlayers.erase(_pendingPlayers.begin() + i);
			return p;
		}
	}
	return NULL;
}

void ServerSideNetworkHandler::levelEvent( Player* source, int type, int x, int y, int z, int data )
{
	LevelEventPacket packet(type, x, y, z, data);
	redistributePacket(&packet, source? source->owner : rakPeer->GetMyGUID());
}

void ServerSideNetworkHandler::tileEvent( int x, int y, int z, int b0, int b1 )
{
	TileEventPacket packet(x, y, z, b0, b1);
	raknetInstance->send(packet);
}

Player* ServerSideNetworkHandler::getPlayer( const RakNet::RakNetGUID& source ) {
    for (unsigned int i = 0; i < level->players.size(); ++i)
        if (source == level->players[i]->owner) return level->players[i];
    return NULL;
}
