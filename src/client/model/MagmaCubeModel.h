#ifndef TCPE_MAGMA_CUBE_MODEL_H
#define TCPE_MAGMA_CUBE_MODEL_H
#include "Model.h"
#include "../../world/entity/monster/Slime.h"
class MagmaCubeModel: public Model {
public:
    ModelPart core, slices[8];
    MagmaCubeModel(): core(0,16) {
        core.setModel(this); core.addBox(-2,18,-2,4,4,4);
        for(int i=0;i<8;++i) {
            slices[i].setModel(this); slices[i].texOffs(i==2||i==3?24:0,i==2?10:i==3?19:i);
            slices[i].addBox(-4,16.f+i,-4,8,1,8);
        }
    }
    void prepareMobModel(Mob* mob,float,float,float a) override {
        float q=static_cast<Slime*>(mob)->getSquish(a); if(q<0)q=0;
        for(int i=0;i<8;++i)slices[i].y=-(4-i)*q*1.7f;
    }
    void render(Entity*,float,float,float,float,float,float s) override {
        core.render(s); for(int i=0;i<8;++i)slices[i].render(s);
    }
};
#endif
