#ifndef TCPE_PORTAL_TEXTURE_H
#define TCPE_PORTAL_TEXTURE_H
#include "DynamicTexture.h"
#include "PortalFrames.h"
#include <cstring>
class PortalTexture: public DynamicTexture {
    unsigned frame;
public:
    PortalTexture(): DynamicTexture(14),frame(0) {}
    bool nativeWorldOnly() const override { return true; }
    void tick() override {
        // The native texture tick is 20Hz; local source animation's frametime is 2.
        std::memcpy(pixels,portalFrames+((frame++/2)%32)*sizeof(pixels),sizeof(pixels));
    }
};
#endif
