#ifndef TCPE_NETHER_RENDERERS_H
#define TCPE_NETHER_RENDERERS_H
#include "MobRenderer.h"
#include "HumanoidMobRenderer.h"
#include "../../model/BlazeModel.h"
#include "../../model/GhastModel.h"
#include "../../model/MagmaCubeModel.h"
#include "../../model/SlimeModel.h"
#include "../../model/HumanoidModel.h"
#include "../../../world/entity/monster/Blaze.h"
#include "../../../world/entity/monster/Ghast.h"
#include "../../../world/entity/monster/Slime.h"
#include "../../../world/level/tile/Tile.h"
#include "EntityRenderDispatcher.h"
#include "../Tesselator.h"
class BlazeRenderer: public MobRenderer {
public:
    BlazeRenderer(): MobRenderer(new BlazeModel(),.5f) {}
    std::string getTexture(Mob*) override {return "mob/nether_4j/blaze.png";}
    void render(Entity* e,float x,float y,float z,float r,float a) override {
        // Blaze is emissive, including its charging state; state is provided by gameplay.
        glColor4f2(1,1,1,1); MobRenderer::render(e,x,y,z,r,a);
        if (!static_cast<Blaze*>(e)->isCharged()) return;
        // Reference Blaze::isOnFire is the charge cue. The generic legacy postRender
        // flame path is disabled, so draw the native fire atlas as camera-facing layers.
        glPushMatrix2();glTranslatef2(x,y,z);glRotatef2(180-entityRenderDispatcher->playerRotY,0,1,0);
        bindTexture("terrain.png");glDisable2(GL_CULL_FACE);glEnable2(GL_BLEND);glBlendFunc2(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
        glDepthMask(GL_FALSE);
        int tex=((Tile*)Tile::fire)->tex;
        float u0=(tex%16)/16.f,u1=u0+15.99f/256, v0=(tex/16)/16.f,v1=v0+15.99f/256;
        Tesselator& t=Tesselator::instance;t.begin();t.color(1.f,1.f,1.f,.8f);
        for(int i=0;i<3;++i){float h=.1f+i*.42f,w=.6f-i*.1f,d=i*.025f;
            t.vertexUV(-w,h,d,u1,v1);t.vertexUV(w,h,d,u0,v1);t.vertexUV(w,h+1,d,u0,v0);t.vertexUV(-w,h+1,d,u1,v0);
        }
        t.draw();glDepthMask(GL_TRUE);glDisable2(GL_BLEND);glEnable2(GL_CULL_FACE);glColor4f2(1,1,1,1);glPopMatrix2();
    }
};
class GhastRenderer: public MobRenderer {
public:
    GhastRenderer(): MobRenderer(new GhastModel(),.5f) {}
    std::string getTexture(Mob* m) override { return static_cast<Ghast*>(m)->isCharging()?"mob/nether_4j/ghast_shooting.png":"mob/nether_4j/ghast.png"; }
    void scale(Mob* m,float partial) override {
        float charge=static_cast<Ghast*>(m)->getCharge(partial)/20.f;
        if(charge<0) charge=0;
        charge=1.f/(charge*charge*charge*charge*charge*2.f+1.f);
        float vertical=(8.f+charge)*.5f, horizontal=(8.f+1.f/charge)*.5f;
        glScalef2(horizontal,vertical,horizontal);
        glColor4f2(1,1,1,1);
    }
};
class MagmaCubeRenderer: public MobRenderer {
public:
    MagmaCubeRenderer(): MobRenderer(new MagmaCubeModel(),.25f) {}
    std::string getTexture(Mob*) override {return "mob/nether_4j/lava_slime.png";}
    void scale(Mob* m,float a) override {
        Slime* s=static_cast<Slime*>(m);float size=float(s->getSlimeSize());
        float q=s->getSquish(a)/(size*.5f+1); float inv=1/(q+1);
        glScalef2(inv*size,size/inv,inv*size);glColor4f2(1,1,1,1);
    }
};
class SlimeRenderer: public MobRenderer {
    SlimeModel* outer;
public:
    SlimeRenderer(): MobRenderer(new SlimeModel(),.25f),outer(new SlimeModel(true)) {setArmor(outer);}
    ~SlimeRenderer(){delete outer;}
    std::string getTexture(Mob*) override {return "mob/slime.png";}
    int prepareArmor(Mob*,int layer,float) override {
        if(layer!=0)return -1;
        glEnable2(GL_BLEND);glBlendFunc2(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);glColor4f2(1,1,1,.5f);return 1;
    }
    void scale(Mob* m,float a) override {
        Slime* s=static_cast<Slime*>(m);float size=float(s->getSlimeSize());
        float inv=1/(s->getSquish(a)/(size*.5f+1)+1);
        glScalef2(inv*size,size/inv,inv*size);
    }
};
class PigZombieRenderer: public HumanoidMobRenderer {
public:
    PigZombieRenderer(): HumanoidMobRenderer(new HumanoidModel(),.5f) {}
    std::string getTexture(Mob*) override {return "mob/nether_4j/pigzombie.png";}
};
#endif
