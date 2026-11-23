#ifndef NET_MINECRAFT_CLIENT_MODEL__BlazeModel_H__
#define NET_MINECRAFT_CLIENT_MODEL__BlazeModel_H__

//package net.minecraft.client.model;
// Blaze: torso (8x12x8) + head (8x8x8). Both mapped to the head-region
// UV (0,0) of the 64x32 blaze texture (the blaze art is a single column).

#include "Model.h"
#include "geom/ModelPart.h"
#include "../../world/entity/Entity.h"

class BlazeModel: public Model
{
    typedef Model super;
public:
    ModelPart body, head;

    BlazeModel(float g = 0)
    :   body(0, 16),
        head(0, 0)
    {
        float yo = 4;
        body.setModel(this);
        head.setModel(this);

        body.addBox(-4, 0, -4, 8, 12, 8, g);   // torso
        body.setPos(0, yo, 0);

        head.addBox(-4, -8, -4, 8, 8, 8, g);    // head
        head.setPos(0, yo, 0);
    }

    /*@Override*/
    void render(Entity* entity, float time, float r, float bob, float yRot, float xRot, float scale) {
        setupAnim(time, r, bob, yRot, xRot, scale);
        body.render(scale);
        head.render(scale);
    }

    void setupAnim(float time, float r, float bob, float yRot, float xRot, float scale) {
        head.yRot = yRot / (float)(180 / Mth::PI);
        head.xRot = xRot / (float)(180 / Mth::PI);
        // slow spin of the whole body (blaze hovers/rotates)
        body.yRot = (time * 2.0f) / (float)(180 / Mth::PI);
    }
};

#endif /*NET_MINECRAFT_CLIENT_MODEL__BlazeModel_H__*/
