#ifndef _MINECRAFT_NETWORK_CLIENTSIDENETWORKHANDLER_H_
#define _MINECRAFT_NETWORK_CLIENTSIDENETWORKHANDLER_H_


#include "NetEventCallback.h"
#include "NativeJoinState.h"
#include "../raknet/RakNetTypes.h"
#include "../world/level/LevelConstants.h"

#include <vector>
#include <cstdint>
#include <map>
#include <set>
#include <utility>

class Minecraft;
class Level;
class LevelChunk;
class IRakNetInstance;

struct SBufferedBlockUpdate
{
	int x, z;
	unsigned char y;
	unsigned char blockId;
	unsigned char blockData;
	bool setData;
};
typedef std::vector<SBufferedBlockUpdate> BlockUpdateList;

typedef struct IntPair {
    int x, y;
} IntPair;

class ClientSideNetworkHandler : public NetEventCallback
{
public:
    NetEventCallback* routePacket(const RakNet::RakNetGUID&, bool, int, unsigned, int);
    void handle(const RakNet::RakNetGUID&, NativeDimensionPacket*);
	ClientSideNetworkHandler(Minecraft* minecraft, IRakNetInstance* raknetInstance, double (*joinClock)() = NULL);
	virtual ~ClientSideNetworkHandler();

	virtual void levelGenerated(Level* level);

	virtual void onConnect(const RakNet::RakNetGUID& hostGuid);
	virtual void onUnableToConnect();
	virtual void onDisconnect(const RakNet::RakNetGUID& guid);

	virtual void handle(const RakNet::RakNetGUID& source, WeatherPacket* packet);
    virtual void handle(const RakNet::RakNetGUID& source, WeatherLightningPacket* packet);
	virtual void handle(const RakNet::RakNetGUID& source, LoginStatusPacket* packet);
	virtual void handle(const RakNet::RakNetGUID& source, StartGamePacket* packet);
	virtual void handle(const RakNet::RakNetGUID& source, MessagePacket* packet);
	virtual void handle(const RakNet::RakNetGUID& source, SetTimePacket* packet);
	virtual void handle(const RakNet::RakNetGUID& source, AddItemEntityPacket* packet);
	virtual void handle(const RakNet::RakNetGUID& source, AddPaintingPacket* packet);
	virtual void handle(const RakNet::RakNetGUID& source, TakeItemEntityPacket* packet);
	virtual void handle(const RakNet::RakNetGUID& source, AddEntityPacket* packet);
	virtual void handle(const RakNet::RakNetGUID& source, AddMobPacket* packet);
	virtual void handle(const RakNet::RakNetGUID& source, AddPlayerPacket* packet);
	virtual void handle(const RakNet::RakNetGUID& source, RemoveEntityPacket* packet);
	virtual void handle(const RakNet::RakNetGUID& source, RemovePlayerPacket* packet);
	virtual void handle(const RakNet::RakNetGUID& source, MovePlayerPacket* packet);
	virtual void handle(const RakNet::RakNetGUID& source, MoveEntityPacket* packet);
	virtual void handle(const RakNet::RakNetGUID& source, UpdateBlockPacket* packet);
	virtual void handle(const RakNet::RakNetGUID& source, ExplodePacket* packet);
	virtual void handle(const RakNet::RakNetGUID& source, LevelEventPacket* packet);
	virtual void handle(const RakNet::RakNetGUID& source, TileEventPacket* packet);
	virtual void handle(const RakNet::RakNetGUID& source, EntityEventPacket* packet);
	virtual void handle(const RakNet::RakNetGUID& source, ChunkDataPacket* packet);
	virtual void handle(const RakNet::RakNetGUID& source, PlayerEquipmentPacket* packet);
	virtual void handle(const RakNet::RakNetGUID& source, PlayerArmorEquipmentPacket* packet);
	virtual void handle(const RakNet::RakNetGUID& source, InteractPacket* packet);
	virtual void handle(const RakNet::RakNetGUID& source, SetEntityDataPacket* packet);
	virtual void handle(const RakNet::RakNetGUID& source, SetEntityMotionPacket* packet);
	virtual void handle(const RakNet::RakNetGUID& source, SetHealthPacket* packet);
	virtual void handle(const RakNet::RakNetGUID& source, SetSpawnPositionPacket* packet);
	virtual void handle(const RakNet::RakNetGUID& source, AnimatePacket* packet);
	virtual void handle(const RakNet::RakNetGUID& source, UseItemPacket* packet);
	virtual void handle(const RakNet::RakNetGUID& source, HurtArmorPacket* packet);
	virtual void handle(const RakNet::RakNetGUID& source, RespawnPacket* packet);
	virtual void handle(const RakNet::RakNetGUID& source, ContainerOpenPacket* packet);
	virtual void handle(const RakNet::RakNetGUID& source, ContainerClosePacket* packet);
	virtual void handle(const RakNet::RakNetGUID& source, ContainerSetContentPacket* packet);
	virtual void handle(const RakNet::RakNetGUID& source, ContainerSetSlotPacket* packet);
	virtual void handle(const RakNet::RakNetGUID& source, ContainerSetDataPacket* packet);
	virtual void handle(const RakNet::RakNetGUID& source, ChatPacket* packet);
	virtual void handle(const RakNet::RakNetGUID& source, AdventureSettingsPacket* packet);
	virtual void handle(const RakNet::RakNetGUID& source, SignUpdatePacket* packet);
	void beginJoin();
	void cancelJoin();
	bool hasJoinTimedOut() const;
	void pruneChunkReceipts();
	void recenterChunkRequests();
	bool isChunkLoaded(int x, int z);
private:

	void requestNextChunk();
    void arrangeRequestChunkOrder();

	bool areAllChunksLoaded();
	void clearChunksLoaded();
private:

	Minecraft* minecraft;
	Level* level;
	IRakNetInstance* raknetInstance;
	RakNet::RakPeerInterface* rakPeer;

	RakNet::RakNetGUID serverGuid;
	NativeJoinState joinState;
	bool authoritativeInventory = false;
    unsigned nativeEpoch = 0;
    int nativeDimension = 0;
    double (*joinClock)();

	BlockUpdateList	bufferedBlockUpdates;
	int	requestNextChunkPosition;

    static const int NumRequestChunks = CHUNK_CACHE_WIDTH * CHUNK_CACHE_WIDTH;
    
    int requestNextChunkIndex;
    IntPair requestNextChunkIndexList[NumRequestChunks];
	bool chunksLoaded[NumRequestChunks];
	std::map<std::pair<int, int>, uint64_t> receivedChunks;
	// Bound memory/processing bursts while hiding per-chunk network latency.
	static const int MaxPendingChunkRequests = 16;
    int chunkRequestWindow = 4;
	std::set<std::pair<int, int>> pendingChunkRequests;
	bool requestedChunksReadySent = false;
	void finishChunkRequests();
};

#endif
