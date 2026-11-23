#ifndef NET_MINECRAFT_CLIENT_MODEL__GhastModel_H__
#define NET_MINECRAFT_CLIENT_MODEL__GhastModel_H__

//package net.minecraft.client.model;
// Ghast: a single large cube. The 64x32 ghast texture is one big square
// in the head region (0,0); the whole body maps to it.

#include "Model.h"
#include "geom/ModelPart.h"
#include "../../world/entity/Entity.h"

class GhastModel: public Model
{
    typedef Model super;
public:
    ModelPart cube;

    GhastModel(float g = 0)
    :   cube(0, 0)
    {
        cube.setModel(this);
        // Big cube centred on origin, textured from (0,0).
        cube.addBox(-5, -10, -5, 10, 10, 10, g);
        cube.setPos(0, 10, 0);
    }

    /*@Override*/
    void render(Entity* entity, float time, float r, float bob, float yRot, float xRot, float scale) {
        setupAnim(time, r, bob, yRot, xRot, scale);
        cube.render(scale);
    }

    void setupAnim(float time, float r, float bob, float yRot, float xRot, float scale) {
        cube.yRot = yRot / (float)(180 / Mth::PI);
        cube.xRot = xRot / (float)(180 / Mth::PI);
        // slow drifting bob (ghast floats)
        cube.y = 10 + Mth::sin(time * 0.3f) * 1.0f;
    }
};

#endif /*NET_MINECRAFT_CLIENT_MODEL__GhastModel_H__*/
