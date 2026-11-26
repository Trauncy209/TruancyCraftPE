#pragma once
#include "Tesselator.h"
#include "Textures.h"
#include "entity/NativePotionPresentation.h"
#include "../../world/item/ItemInstance.h"

// Separate atlas: never substitute a native image for a Java binding.
namespace NativeItemVisuals {
// World renderers use this BEFORE pushing their matrices so queued vertices
// are drawn in the caller's transform, not in a held/billboard transform.
class BatchPause {
    bool paused;int color;
public:
    explicit BatchPause(bool enabled=true):paused(enabled&&Tesselator::instance.isOverridden()),color(Tesselator::instance.getColor()) {
        if(paused)Tesselator::instance.endOverrideAndDraw();
    }
    ~BatchPause() {
        if(paused){Tesselator::instance.beginOverride();Tesselator::instance.colorABGR(color);}
    }
};
inline bool handlesWorld(bool native, int id) {
    if (!native) return false;
    switch(id) { case 335: case 372: case 373: case 374: case 375: case 376:
    case 377: case 378: case 379: case 382: case 391: case 396: case 370: return true;
    default: return false; }
}
inline bool handles(const Level* level,int id) {
    return handlesWorld(level && !level->isJavaServerLevel(),id);
}
inline int layerIcon(int id, int aux, int registeredIcon, int layer) {
    if (id != 373) return registeredIcon;
    return layer == 0 ? 13 + 8*16 : ((aux & 16384) ? 10 + 9*16 : 12 + 8*16);
}
inline unsigned layerColor(int id, int aux, int layer) {
    return id == 373 && layer == 0 ? nativePotionColor(aux) : 0xffffff;
}
inline void quad(Tesselator& t, int icon, unsigned color, float x, float y,
                 float w, float h, float z, bool reverse, float alpha) {
    float u0=(icon%16)/16.f, u1=u0+15.99f/256.f;
    float v0=(icon/16)/16.f, v1=v0+15.99f/256.f;
    t.begin(); t.color(int(color), int(alpha*255));
    if (!reverse) {
        t.vertexUV(x,y+h,z,u0,v1); t.vertexUV(x+w,y+h,z,u1,v1);
        t.vertexUV(x+w,y,z,u1,v0); t.vertexUV(x,y,z,u0,v0);
    } else {
        t.vertexUV(x,y,z,u0,v0); t.vertexUV(x+w,y,z,u1,v0);
        t.vertexUV(x+w,y+h,z,u1,v1); t.vertexUV(x,y+h,z,u0,v1);
    }
    t.draw();
}
inline void edges(Tesselator& t,int icon,unsigned color,float x,float y,float w,float h,float z,float alpha) {
    const float u0=(icon%16)/16.f,u1=u0+15.99f/256.f;
    const float v0=(icon/16)/16.f,v1=v0+15.99f/256.f;
    const float back=z-1.f/16.f;
    t.begin();t.color(int(color),int(alpha*255));
    // Extrude every texel boundary, as the legacy held-item renderer does.
    // Transparent texels are discarded by the existing alpha-test shader.
    for(int i=0;i<16;++i) {
        float p=i/16.f,q=(i+1)/16.f;
        float u=u0+(u1-u0)*(i+.5f)/16.f;
        float v=v1+(v0-v1)*(i+.5f)/16.f;
        float xp=x+w*p,xq=x+w*q,yp=y+h*p,yq=y+h*q;
        t.vertexUV(xp,y+h,z,u,v0);t.vertexUV(xp,y+h,back,u,v0);
        t.vertexUV(xp,y,back,u,v1);t.vertexUV(xp,y,z,u,v1);
        t.vertexUV(xq,y,z,u,v1);t.vertexUV(xq,y,back,u,v1);
        t.vertexUV(xq,y+h,back,u,v0);t.vertexUV(xq,y+h,z,u,v0);
        t.vertexUV(x,yq,z,u0,v);t.vertexUV(x+w,yq,z,u1,v);
        t.vertexUV(x+w,yq,back,u1,v);t.vertexUV(x,yq,back,u0,v);
        t.vertexUV(x,yp,back,u0,v);t.vertexUV(x+w,yp,back,u1,v);
        t.vertexUV(x+w,yp,z,u1,v);t.vertexUV(x,yp,z,u0,v);
    }
    t.draw();
}
// yDown is the inventory convention. World/held sprites have y pointing up.
// Flush an inventory override before touching its atlas and resume only after
// restoring the previous binding. Vertex colors avoid leaking GL current color.
inline void draw(Textures* textures, const ItemInstance& item, float x, float y,
                 float w, float h, bool yDown, bool solid=false,float brightness=1.f) {
    Tesselator& t=Tesselator::instance;
    const int previousColor=t.getColor();
    bool batch=t.isOverridden();
    if(batch)t.endOverrideAndDraw();
    // Legacy vertex colors combine illumination and tint. Keep night vision
    // from normalizing the potion's dye itself: brighten illumination first,
    // then apply the exact palette, and restore the caller's shader scope.
    struct ItemLightScope {
        float value;
#ifdef TCPE_GLES3
        float vision;
        explicit ItemLightScope(float b):value(std::max(0.f,std::min(1.f,b))),vision(TCPEGL3::nightVision()) {value+=(1.f-value)*vision;TCPEGL3::nightVision(0);}
        ~ItemLightScope(){TCPEGL3::nightVision(vision);}
#else
        explicit ItemLightScope(float b):value(std::max(0.f,std::min(1.f,b))){}
#endif
    } light(brightness);
    GLint previous=0; glGetIntegerv(GL_TEXTURE_BINDING_2D,&previous);
    TextureId atlas=textures->loadTexture("gui/native-brewing-items.png");
    if(atlas==Textures::InvalidId) {
        textures->bind(previous);
        if(batch)t.beginOverride();
        t.colorABGR(previousColor);
        return; // Missing assets must never silently become an egg/old atlas cell.
    }
    textures->bind(atlas);
    const int n=item.id==373?2:1;
    for(int layer=0;layer<n;++layer) {
        const int icon=layerIcon(item.id,item.getAuxValue(),item.getIcon(),layer);
        unsigned color=layerColor(item.id,item.getAuxValue(),layer);
        color=(unsigned(((color>>16)&255)*light.value)<<16)|
              (unsigned(((color>>8)&255)*light.value)<<8)|unsigned((color&255)*light.value);
        const float alpha=item.count>0?1.f:96.f/255.f;
        // Mirror the quad's y axis for world sprites without changing culling.
        if(yDown)quad(t,icon,color,x,y,w,h,0,false,alpha);
        else {
            quad(t,icon,color,x,y+h,w,-h,layer*.0005f,false,alpha);
            if(solid) {
                quad(t,icon,color,x,y+h,w,-h,-1.f/16.f-layer*.0005f,true,alpha);
                edges(t,icon,color,x,y,w,h,layer*.0005f,alpha);
            }
        }
    }
    textures->bind(previous);
    if(batch)t.beginOverride();
    t.colorABGR(previousColor);
}
}
