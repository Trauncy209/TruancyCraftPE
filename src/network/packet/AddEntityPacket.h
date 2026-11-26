#ifndef NET_MINECRAFT_NETWORK_PACKET__AddEntityPacket_H__
#define NET_MINECRAFT_NETWORK_PACKET__AddEntityPacket_H__

#include "../Packet.h"
#include "../../world/entity/Entity.h"
#include "../../world/entity/projectile/Fireball.h"
#include "../../world/item/alchemy/ThrownPotion.h"
#include <cmath>

class AddEntityPacket : public Packet
{
public:
	AddEntityPacket() {}

	AddEntityPacket(const Entity* e, int data = 0)
	:	entityId(e->entityId),
		type(e->getEntityTypeId()),
		x(e->x),
		y(e->y),
		z(e->z),
		_data(data)
	{
		{
			xd = e->xd;
			yd = e->yd;
			zd = e->zd;
		}
        if (const Fireball* ball = dynamic_cast<const Fireball*>(e)) {
            projectile = true; ownerId = ball->ownerId; small = ball->small;
            xPower = ball->xPower; yPower = ball->yPower; zPower = ball->zPower;
        }
        if(const ThrownPotion* potion=dynamic_cast<const ThrownPotion*>(e)) {
            projectile=true;ownerId=potion->getNativeOwnerId();
        }
	}

	void write(RakNet::BitStream* bitStream)
	{
		bitStream->Write((RakNet::MessageID)(ID_USER_PACKET_ENUM + PACKET_ADDENTITY));
		bitStream->Write(entityId);
		unsigned char bType = (unsigned char)type;
		bitStream->Write(bType);
		bitStream->Write(x);
		bitStream->Write(y);
		bitStream->Write(z);
		bitStream->Write(_data);

		if (hasMovementData()) {
			const float M = 3.9f;
			short xa = (short)(8000.0f * Mth::clamp(xd, -M, M));
			short ya = (short)(8000.0f * Mth::clamp(yd, -M, M));
			short za = (short)(8000.0f * Mth::clamp(zd, -M, M));

			bitStream->Write(xa);
			bitStream->Write(ya);
			bitStream->Write(za);
		}
        if (projectile && nativeState) {
            bitStream->Write((unsigned char)1); // append-only state version
            bitStream->Write(ownerId); bitStream->Write(small);
            bitStream->Write(xd); bitStream->Write(yd); bitStream->Write(zd);
            bitStream->Write(xPower); bitStream->Write(yPower); bitStream->Write(zPower);
        }
	}

	void read(RakNet::BitStream* bitStream)
	{
		unsigned char bType = 0;
        valid = bitStream->Read(entityId) && bitStream->Read(bType) &&
            bitStream->Read(x) && bitStream->Read(y) && bitStream->Read(z) && bitStream->Read(_data);
		type = bType;
        if (!valid) return;

		if (hasMovementData()) {
			short xa = 0, ya = 0, za = 0;
            valid = bitStream->Read(xa) && bitStream->Read(ya) && bitStream->Read(za);
            if (!valid) return;
			xd = xa / 8000.0f;
			yd = ya / 8000.0f;
			zd = za / 8000.0f;
		}
        if ((type == 85 || type == 86 || type==87) && bitStream->GetNumberOfUnreadBits()) {
            unsigned char version = 0;
            valid = bitStream->Read(version) && version == 1 &&
                bitStream->Read(ownerId) && bitStream->Read(small) &&
                bitStream->Read(xd) && bitStream->Read(yd) && bitStream->Read(zd) &&
                bitStream->Read(xPower) && bitStream->Read(yPower) && bitStream->Read(zPower) &&
                ((type==87&&!small&&xPower==0&&yPower==0&&zPower==0&&_data>=0&&(_data&~0x60ff)==0)||
                 ((type==85||type==86)&&small==(type==86))) && ownerId>=0 && ownerId!=entityId &&
                std::isfinite(x) && std::isfinite(y) && std::isfinite(z) &&
                std::isfinite(xd) && std::isfinite(yd) && std::isfinite(zd) &&
                std::isfinite(xPower) && std::isfinite(yPower) && std::isfinite(zPower) &&
                std::fabs(xd) <= 16 && std::fabs(yd) <= 16 && std::fabs(zd) <= 16 &&
                std::fabs(xPower) <= 1 && std::fabs(yPower) <= 1 && std::fabs(zPower) <= 1;
            projectile = nativeState = valid;
        }
	}

	void handle(const RakNet::RakNetGUID& source, NetEventCallback* callback)
	{
		callback->handle(source, (AddEntityPacket*)this);
	}

	bool hasMovementData() {
		return _data > 0;
	}
	int data() {
		return _data;
	}

public:
    bool projectile = false, nativeState = false, correction = false, valid = true;
    int ownerId = 0;
    bool small = false;
    float xPower = 0, yPower = 0, zPower = 0;
    bool applyProjectile(Entity* entity) const {
        if(valid&&nativeState&&type==87) {
            auto* potion=dynamic_cast<ThrownPotion*>(entity);
            if(!potion||potion->potion!=_data)return false;
            potion->setNativeOwnerId(ownerId);potion->setPos(x,y,z);
            potion->xd=xd;potion->yd=yd;potion->zd=zd;return true;
        }
        Fireball* ball = dynamic_cast<Fireball*>(entity);
        if (!valid || !nativeState || !ball || ball->small != small) return false;
        ball->ownerId = ownerId;
        ball->setPos(x,y,z);
        ball->xd=xd; ball->yd=yd; ball->zd=zd;
        ball->xPower=xPower; ball->yPower=yPower; ball->zPower=zPower;
        return true;
    }
	int entityId = 0;
	float x = 0, y = 0, z = 0;
	float xd = 0, yd = 0, zd = 0;
	int type = 0;
private:
	int _data = 0;
};

#endif /*NET_MINECRAFT_NETWORK_PACKET__AddEntityPacket_H__*/
