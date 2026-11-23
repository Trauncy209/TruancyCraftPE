#ifndef TCPE_BLAZE_MODEL_H
#define TCPE_BLAZE_MODEL_H
#include "Model.h"
#include "../../util/Mth.h"
// Twelve independently orbiting rods in three rings, following the local 4J reference.
class BlazeModel: public Model {
public:
    ModelPart head, rods[12];
    BlazeModel(): head(0,0) {
        head.setModel(this); head.addBox(-4,-4,-4,8,8,8);
        for(int i=0;i<12;++i) { rods[i].setModel(this); rods[i].texOffs(0,16); rods[i].addBox(0,0,0,2,8,2); }
    }
    void setupAnim(float,float,float bob,float yaw,float pitch,float) override {
        for(int ring=0;ring<3;++ring) {
            float angle=ring==0 ? bob*Mth::PI*-.1f : ring==1 ? .25f*Mth::PI+bob*Mth::PI*.03f : .15f*Mth::PI-bob*Mth::PI*.05f;
            const float radius=9.f-ring*2.f;
            for(int k=0;k<4;++k) {
                int i=ring*4+k;
                rods[i].x=Mth::cos(angle)*radius; rods[i].z=Mth::sin(angle)*radius;
                rods[i].y=ring==0 ? -2+Mth::cos((i*2+bob)*.25f) : ring==1 ? 2+Mth::cos((i*2+bob)*.25f) : 11+Mth::cos((i*1.5f+bob)*.5f);
                angle+=Mth::PI*.5f;
            }
        }
        head.yRot=yaw*Mth::PI/180; head.xRot=pitch*Mth::PI/180;
    }
    void render(Entity*,float t,float r,float bob,float yaw,float pitch,float s) override {
        setupAnim(t,r,bob,yaw,pitch,s); head.render(s); for(int i=0;i<12;++i)rods[i].render(s);
    }
};
#endif
