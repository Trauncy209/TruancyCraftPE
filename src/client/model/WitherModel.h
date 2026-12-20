#ifndef TCPE_WITHER_MODEL_H
#define TCPE_WITHER_MODEL_H
#include "Model.h"
#include "../../util/Mth.h"

// Wither boss geometry ported from Mojang bedrock-samples geometry.witherBoss
// (resource_pack/models/entity/wither_boss.geo.json). Vanilla is Y-up with the
// model top at y=28; TCPE model space hangs from the origin downward (+y down,
// cf. GhastModel body y[0,16]), so y_tcpe = 28 - vanilla_top. Parts stay at
// the origin with absolute cube coords (no part.y double-offset).
// 3 heads (center 8^3, sides 6^3); body = bar + spine + 3 ribs + neck. 64x64.
class WitherModel: public Model {
public:
    ModelPart body, head1, head2, head3;

    WitherModel(): body(ModelPart(this)), head1(ModelPart(this)),
                   head2(ModelPart(this)), head3(ModelPart(this)) {
        texWidth = 64;
        texHeight = 64;

        // --- body: horizontal bar + spine + 3 ribs + neck (single part) ---
        body.texOffs(0, 16);
        body.addBox(-10.0f, 7.9f, -0.5f, 20, 3, 3);    // bar, vanilla y[17.1,20.1]
        body.texOffs(0, 22);
        body.addBox(-2.0f, 10.9f, -0.5f, 3, 10, 3);    // spine, vanilla y[7.1,17.1]
        body.texOffs(24, 22);
        body.addBox(-6.0f, 12.4f, 0.0f, 11, 2, 2);     // rib top, vanilla y[13.6,15.6]
        body.addBox(-6.0f, 14.9f, 0.0f, 11, 2, 2);     // rib mid, vanilla y[11.1,13.1]
        body.addBox(-6.0f, 17.4f, 0.0f, 11, 2, 2);     // rib bottom, vanilla y[8.6,10.6]
        body.texOffs(12, 22);
        body.addBox(0.0f, 4.0f, 0.0f, 3, 6, 3);        // neck, vanilla y[18,24]

        // --- heads: center 8^3, sides 6^3 (vanilla sizes, not 8^3) ---
        head1.texOffs(0, 0);
        head1.addBox(-4.0f, 0.0f, -4.0f, 8, 8, 8);     // center, vanilla y[20,28]
        head2.texOffs(32, 0);
        head2.addBox(-12.0f, 4.0f, -4.0f, 6, 6, 6);    // left 6^3, vanilla y[18,24]
        head3.texOffs(32, 0);
        head3.addBox(6.0f, 4.0f, -4.0f, 6, 6, 6);      // right 6^3, vanilla y[18,24]
    }

    void setupAnim(float, float, float, float, float, float) override {
        // Static pose. Cubes carry absolute model coords and parts sit at the
        // origin, so re-setting part.y here would double-offset them (old bug).
    }

    void render(Entity*, float, float, float, float, float, float s) override {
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