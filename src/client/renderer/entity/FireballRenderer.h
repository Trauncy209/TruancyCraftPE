#ifndef TCPE_FIREBALL_RENDERER_H
#define TCPE_FIREBALL_RENDERER_H
#include "EntityRenderer.h"
#include "EntityRenderDispatcher.h"
#include "../Tesselator.h"
#include "../../../world/entity/projectile/Fireball.h"
class FireballRenderer: public EntityRenderer {
public:
    void render(Entity* e,float x,float y,float z,float,float) override {
        const float size=static_cast<Fireball*>(e)->small?.3125f:1.f;
        glPushMatrix2(); glTranslatef2(x,y,z);glScalef2(size,size,size);
        bindTexture("mob/fireball.png");glColor4f2(1,1,1,1);
        glRotatef2(180-entityRenderDispatcher->playerRotY,0,1,0);
        glRotatef2(-entityRenderDispatcher->playerRotX,1,0,0);
        Tesselator& t=Tesselator::instance;t.begin();
        t.vertexUV(-.5f,-.5f,0,0,1);t.vertexUV(.5f,-.5f,0,1,1);
        t.vertexUV(.5f,.5f,0,1,0);t.vertexUV(-.5f,.5f,0,0,0);
        t.draw();glPopMatrix2();
    }
};
#endif
