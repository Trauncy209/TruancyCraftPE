#ifndef TCPE_SLIME_MODEL_H
#define TCPE_SLIME_MODEL_H
#include "Model.h"
class SlimeModel: public Model {
public:
    ModelPart cube,leftEye,rightEye,mouth;
    bool shell;
    explicit SlimeModel(bool shell=false):cube(0,shell?0:16),leftEye(32,0),rightEye(32,4),mouth(32,8),shell(shell) {
        cube.setModel(this);
        if(shell)cube.addBox(-4,16,-4,8,8,8);
        else {
            cube.addBox(-3,17,-3,6,6,6);
            leftEye.setModel(this); rightEye.setModel(this); mouth.setModel(this);
            leftEye.addBox(-3.25f,18,-3.5f,2,2,2);rightEye.addBox(1.25f,18,-3.5f,2,2,2);mouth.addBox(0,21,-3.5f,1,1,1);
        }
    }
    void render(Entity*,float,float,float,float,float,float s) override {
        cube.render(s);if(!shell){leftEye.render(s);rightEye.render(s);mouth.render(s);}
    }
};
#endif
