#ifndef NET_MINECRAFT_CLIENT_MODEL__SlimeModel_H__
#define NET_MINECRAFT_CLIENT_MODEL__SlimeModel_H__

//package net.minecraft.client.model;
// Slime + Magma cube (LavaSlime) share this model. Box maps to the
// head-region UV (0,0) of the 64x32 / 64x64 slime texture.

#include "Model.h"
#include "geom/ModelPart.h"
#include "../../world/entity/Entity.h"

class SlimeModel: public Model
{
    typedef Model super;
public:
    ModelPart cube;

    SlimeModel(float g = 0)
    :   cube(0, 0)
    {
        cube.setModel(this);
        // Single 8x8x8 block centred on origin, textured from (0,0).
        cube.addBox(-4, -8, -4, 8, 8, 8, g);
        cube.setPos(0, 8, 0);
    }

    /*@Override*/
    void render(Entity* entity, float time, float r, float bob, float yRot, float xRot, float scale) {
        setupAnim(time, r, bob, yRot, xRot, scale);
        cube.render(scale);
    }

    void setupAnim(float time, float r, float bob, float yRot, float xRot, float scale) {
        cube.yRot = yRot / (float)(180 / Mth::PI);
        cube.xRot = xRot / (float)(180 / Mth::PI);
        // gentle idle bob
        cube.y = 8 + Mth::sin(time * 0.4f) * 0.5f * r;
    }
};

#endif /*NET_MINECRAFT_CLIENT_MODEL__SlimeModel_H__*/
