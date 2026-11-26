#ifndef NET_MINECRAFT_NETWORK_PACKET__StartGamePacket_H__
#define NET_MINECRAFT_NETWORK_PACKET__StartGamePacket_H__

#include "../Packet.h"
#include <cstdint>

class StartGamePacket : public Packet
{
public:
	int32_t levelSeed;
	int levelGeneratorVersion;
	int gameType;

	int entityId;
	float x, y, z;
    unsigned nativeEpoch = 0;
    int nativeDimension = 0;
    bool nativeEntityReplication = false;

	StartGamePacket()
	{
	}

	StartGamePacket(long seed, int levelGeneratorVersion, int gameType, int entityId, float x, float y, float z)
	:	levelSeed((int32_t)seed),
		levelGeneratorVersion(levelGeneratorVersion),
		gameType(gameType),
		entityId(entityId),
		x(x),
		y(y),
		z(z)
	{
	}

	void write(RakNet::BitStream* bitStream)
	{
		bitStream->Write((RakNet::MessageID)(ID_USER_PACKET_ENUM + PACKET_STARTGAME));

		bitStream->Write(levelSeed);
		bitStream->Write(levelGeneratorVersion);
		bitStream->Write(gameType);
		bitStream->Write(entityId);
		bitStream->Write(x);
		bitStream->Write(y);
		bitStream->Write(z);
        if (nativeEpoch) { bitStream->Write(uint32_t(0x4e445631)); bitStream->Write(nativeEpoch); bitStream->Write(nativeDimension); }
        if(nativeEpoch && nativeEntityReplication)bitStream->Write(uint32_t(0x4e455231));
	}

	void read(RakNet::BitStream* bitStream)
	{
		bitStream->Read(levelSeed);
		bitStream->Read(levelGeneratorVersion);
		bitStream->Read(gameType);
		bitStream->Read(entityId);
		bitStream->Read(x);
		bitStream->Read(y);
		bitStream->Read(z);
        uint32_t magic = 0;
        if (bitStream->Read(magic) && magic == 0x4e445631) {
            if (!bitStream->Read(nativeEpoch) || !bitStream->Read(nativeDimension) ||
                (nativeDimension != 0 && nativeDimension != -1)) nativeEpoch = 0;
        }
        magic=0;
        nativeEntityReplication=nativeEpoch && bitStream->Read(magic) && magic==0x4e455231;
	}

	void handle(const RakNet::RakNetGUID& source, NetEventCallback* callback)
	{
		callback->handle(source, (StartGamePacket*)this);
	}
};

#endif /*NET_MINECRAFT_NETWORK_PACKET__StartGamePacket_H__*/
