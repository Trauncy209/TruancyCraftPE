#ifndef TCPE_NATIVE_DIMENSION_PROTOCOL_H
#define TCPE_NATIVE_DIMENSION_PROTOCOL_H
#include "../Packet.h"
#include <cstdint>
#include <cmath>
#include <set>

// Handshake-owned capability registry. Default-off even for older peers that
// negotiated dimension framing. Login integration enables this only after the
// peer advertises native entity replication v1; disconnect must erase it.
class NativeEntityReplication {
    static std::set<uint64_t>& peers() { static std::set<uint64_t> value; return value; }
public:
    static void negotiate(const RakNet::RakNetGUID& peer, bool enabled) {
        if (enabled) peers().insert(peer.g); else peers().erase(peer.g);
    }
    static bool enabled(const RakNet::RakNetGUID& peer) { return peers().count(peer.g) != 0; }
};

// Append-only, explicitly negotiated native protocol. Never used by Java peers.
class NativeDimensionPacket : public Packet {
public:
    bool valid = false;
    bool acknowledgement = false;
    uint32_t epoch = 0;
    int dimension = 0, seed = 0, generator = 0;
    float x = 0, y = 0, z = 0, yaw = 0, pitch = 0;
    NativeDimensionPacket() { reliability = RELIABLE_ORDERED; }
    void write(RakNet::BitStream* s) {
        s->Write((RakNet::MessageID)(ID_USER_PACKET_ENUM + PACKET_NATIVE_DIMENSION));
        s->Write(acknowledgement); s->Write(epoch); s->Write(dimension);
        s->Write(seed); s->Write(generator);
        s->Write(x); s->Write(y); s->Write(z); s->Write(yaw); s->Write(pitch);
    }
    void read(RakNet::BitStream* s) {
        valid = s->Read(acknowledgement) && s->Read(epoch) && s->Read(dimension) &&
            s->Read(seed) && s->Read(generator) && s->Read(x) && s->Read(y) &&
            s->Read(z) && s->Read(yaw) && s->Read(pitch) && epoch &&
            (dimension == 0 || dimension == -1) && std::isfinite(x) &&
            std::isfinite(y) && std::isfinite(z) && std::isfinite(yaw) && std::isfinite(pitch) &&
            std::abs(x) < 32000000 && std::abs(y) < 32000000 && std::abs(z) < 32000000;
    }
    void handle(const RakNet::RakNetGUID& source, NetEventCallback* callback) { callback->handle(source, this); }
};

class NativeDimensionFrame : public Packet {
    Packet& inner;
    int dimension;
    uint32_t epoch;
public:
    NativeDimensionFrame(Packet& inner, int dimension, uint32_t epoch)
        : inner(inner), dimension(dimension), epoch(epoch) {
        priority = inner.priority;
        // All scoped traffic shares ordering with the transition barrier.
        reliability = RELIABLE_ORDERED;
    }
    void write(RakNet::BitStream* s) {
        s->Write((RakNet::MessageID)(ID_USER_PACKET_ENUM + PACKET_NATIVE_DIMENSION_FRAME));
        s->Write(dimension); s->Write(epoch); inner.write(s);
    }
    void read(RakNet::BitStream*) {}
    void handle(const RakNet::RakNetGUID&, NetEventCallback*) {}
};
#endif
