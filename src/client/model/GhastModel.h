#ifndef TCPE_GHAST_MODEL_H
#define TCPE_GHAST_MODEL_H
#include "Model.h"
#include "../../util/Mth.h"
#include "NetherModelGeometry.h"
class GhastModel: public Model {
public:
    ModelPart body, tentacles[9];
    GhastModel(): body(0,0) {
        texHeight=32; body.setModel(this); body.addBox(-8,-8,-8,16,16,16); body.y=8;
        NetherModelGeometry::Random random(1660);
        for(int i=0;i<9;++i) {
            tentacles[i].setModel(this); tentacles[i].texOffs(0,0);
            tentacles[i].addBox(-1,0,-1,2,random.nextInt(7)+8,2);
            tentacles[i].setPos(((i%3-(i/3%2)*.5f+.25f)-1)*5,15,((i/3)-1)*5.f);
        }
    }
    void setupAnim(float,float,float bob,float,float,float) override {
        for(int i=0;i<9;++i)tentacles[i].xRot=.2f*Mth::sin(bob*.3f+i)+.4f;
    }
    void render(Entity*,float t,float r,float bob,float yaw,float pitch,float s) override {
        setupAnim(t,r,bob,yaw,pitch,s);
        glPushMatrix(); glTranslatef(0,.6f,0);
        body.render(s); for(int i=0;i<9;++i)tentacles[i].render(s);
        glPopMatrix();
    }
};
#endif
