#ifndef TCPE_WITHER_MODEL_H
#define TCPE_WITHER_MODEL_H
#include "Model.h"
#include "../../util/Mth.h"
// Wither boss: 3 heads + ribcage body, following vanilla geometry.
class WitherModel: public Model {
public:
    ModelPart head[3], body;
    WitherModel(): body(0,0) {
        texHeight=32;
        // Body: vertical ribcage (8x12x4 at center)
        body.setModel(this); body.texOffs(16,16);
        body.addBox(-4,-6,-2,8,12,4); body.y=12;
        // Three heads: left, center, right (8x8x8 each)
        for(int i=0;i<3;++i) {
            head[i].setModel(this); head[i].texOffs(0,0);
            head[i].addBox(-4,-4,-4,8,8,8);
            head[i].y=24;
            head[i].x=(i-1)*6; // -6, 0, +6
        }
    }
    void setupAnim(float,float,float bob,float,float,float) override {
        // Heads bob slightly
        for(int i=0;i<3;++i) head[i].y=24+Mth::sin(bob*.1f+i*2.09f)*.3f;
    }
    void render(Entity*,float t,float r,float bob,float yaw,float pitch,float s) override {
        setupAnim(t,r,bob,yaw,pitch,s);
        glPushMatrix(); glTranslatef(0,.6f,0);
        body.render(s);
        for(int i=0;i<3;++i) head[i].render(s);
        glPopMatrix();
    }
};
#endif