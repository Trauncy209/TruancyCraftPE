#ifndef TCPE_WITHER_MODEL_H
#define TCPE_WITHER_MODEL_H
#include "Model.h"
#include "../../util/Mth.h"

// Wither boss: vanilla Bedrock geometry from bedrock-samples/resource_pack/models/entity/wither_boss.geo.json
// Converted to TCPE model space (Y negated: vanilla Y-up -> TCPE Y-down)
// 3 heads (center 8^3, sides 6^3), body = horizontal bar + spine + 3 ribs + neck
// Texture: 64x64
class WitherModel: public Model {
public:
    ModelPart head1, head2, head3, body;
    
    WitherModel(): body(ModelPart(this)), head1(ModelPart(this)), head2(ModelPart(this)), head3(ModelPart(this)) {
        texWidth = 64;
        texHeight = 64;
        
        // Body: horizontal bar 20x3x3 at [-10, -17.1, -0.5] uv [0, 16] (Y negated from vanilla 17.1)
        body.texOffs(0, 16);
        body.addBox(-10.0f, -17.1f, -0.5f, 20, 3, 3);
        
        // Spine: 3x10x3 at [-2, -7.1, -0.5] uv [0, 22] (Y negated from vanilla 7.1)
        body.addBox(-2.0f, -7.1f, -0.5f, 3, 10, 3);
        
        // 3 ribs: 11x2x2 at [-6, -13.6/-11.1/-8.6, 0] uv [24, 22] (Y negated)
        body.texOffs(24, 22);
        body.addBox(-6.0f, -13.6f, 0.0f, 11, 2, 2);
        body.addBox(-6.0f, -11.1f, 0.0f, 11, 2, 2);
        body.addBox(-6.0f, -8.6f, 0.0f, 11, 2, 2);
        
        // Neck: 3x6x3 at [0, -18, 0] uv [12, 22] (Y negated from vanilla 18)
        body.texOffs(12, 22);
        body.addBox(0.0f, -18.0f, 0.0f, 3, 6, 3);
        
        // Center head: 8^3 at [-4, -20, -4] uv [0, 0] (Y negated from vanilla 20)
        head1.texOffs(0, 0);
        head1.addBox(-4.0f, -20.0f, -4.0f, 8, 8, 8);
        
        // Left head: 6^3 at [-12, -18, -4] uv [32, 0] (Y negated from vanilla 18)
        head2.texOffs(32, 0);
        head2.addBox(-12.0f, -18.0f, -4.0f, 6, 6, 6);
        
        // Right head: 6^3 at [6, -18, -4] uv [32, 0] (Y negated from vanilla 18)
        head3.texOffs(32, 0);
        head3.addBox(6.0f, -18.0f, -4.0f, 6, 6, 6);
    }
    
    void setupAnim(float, float, float bob, float, float, float) override {
        // Heads bob slightly
        float bobScale = Mth::sin(bob * .1f) * .3f;
        head1.y = -20.0f + bobScale;
        head2.y = -18.0f + Mth::sin(bob * .1f + 2.09f) * .3f;
        head3.y = -18.0f + Mth::sin(bob * .1f + 4.18f) * .3f;
    }
    
    void render(Entity*, float t, float r, float bob, float yaw, float pitch, float s) override {
        setupAnim(t, r, bob, yaw, pitch, s);
        glPushMatrix();
        glTranslatef(0, .6f, 0);
        
        body.render(s);
        head1.render(s);
        head2.render(s);
        head3.render(s);
        
        glPopMatrix();
    }
};

#endif
