// Coordinator-only real GLES3 fixture. Args: existing output directory.
// Requires authenticated atlases installed, not placeholders. No save operations.
#include "client/renderer/GLES3Compat.h"
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#include "AppPlatform_glfw.h"
#include "client/renderer/NativeItemVisuals.h"
#include "client/renderer/NativeBrewingStandVisual.h"
#include "client/renderer/TileRenderer.h"
#include "client/renderer/ItemInHandRenderer.h"
#include "client/renderer/entity/ItemRenderer.h"
#include "client/renderer/entity/EntityRenderDispatcher.h"
#include "client/renderer/entity/ItemSpriteRenderer.h"
#include "client/renderer/TextureData.h"
#include "client/Minecraft.h"
#include "world/level/storage/MemoryLevelStorage.h"
#include "world/level/Level.h"
#include "world/level/LevelSettings.h"
#include "world/level/material/Material.h"
#include "world/level/tile/Tile.h"
#include "world/level/biome/Biome.h"
#include "world/level/tile/entity/TileEntity.h"
#include "world/entity/MobCategory.h"
#include "world/item/alchemy/ThrownPotion.h"
#include "world/entity/item/ItemEntity.h"
#include "network/java/JavaLevel.h"
#include <png.h>
#include <cassert>
#include <algorithm>
#include <cstdio>
#include <string>
#include <vector>
struct VisualMinecraft: Minecraft {VisualMinecraft():Minecraft(){}};
static const int W=256,H=256;
static std::string output;
static void setup(bool gui=false) {
    glViewport(0,0,W,H);glClearColor(0,0,0,0);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
    glMatrixMode(GL_PROJECTION);glLoadIdentity();
    if(gui)glOrthof(0,256,256,0,-10,10);else glOrthof(-1.5,1.5,-1.5,1.5,-10,10);
    glMatrixMode(GL_MODELVIEW);glLoadIdentity();glDisable2(GL_DEPTH_TEST);
    glDisable2(GL_LIGHTING);glDisable2(GL_FOG);glDisable2(GL_BLEND);
    glEnable2(GL_TEXTURE_2D);glEnable2(GL_ALPHA_TEST);glAlphaFunc(GL_GREATER,.1f);
    glDisable2(GL_CULL_FACE);glColor4f2(1,1,1,1);
}
static std::vector<unsigned char> frame(const std::string& name) {
    glFinish();assert(glGetError()==GL_NO_ERROR);
    std::vector<unsigned char> p(W*H*4),flip(p.size());
    glReadPixels(0,0,W,H,GL_RGBA,GL_UNSIGNED_BYTE,p.data());
    size_t visible=0;for(size_t i=0;i<p.size();i+=4)visible+=p[i+3]>0;assert(visible>10);
    for(int y=0;y<H;++y)std::copy(p.begin()+y*W*4,p.begin()+(y+1)*W*4,flip.begin()+(H-1-y)*W*4);
    png_image image{};image.version=PNG_IMAGE_VERSION;image.width=W;image.height=H;image.format=PNG_FORMAT_RGBA;
    assert(png_image_write_to_file(&image,(output+"/"+name+".png").c_str(),0,flip.data(),0,nullptr));
    return flip;
}
static void guiPixelCheck(const std::vector<unsigned char>& pixels,const TextureData& atlas,int value) {
    assert(atlas.format==TEXF_UNCOMPRESSED_8888 && atlas.w==256 && atlas.h==256);
    const unsigned tint=NativeItemVisuals::layerColor(373,value,0);
    size_t tested=0;
    for(int y=0;y<16;++y)for(int x=0;x<16;++x){
        const int glass=NativeItemVisuals::layerIcon(373,value,0,1);
        const unsigned char* shell=atlas.data+((glass/16*16+y)*256+glass%16*16+x)*4;
        const unsigned char* liquid=atlas.data+((8*16+y)*256+13*16+x)*4;
        // Opaque pixels have unambiguous GPU results independent of blending.
        const unsigned char* source=shell[3]==255?shell:(shell[3]==0&&liquid[3]==255?liquid:nullptr);
        if(!source)continue;
        for(int c=0;c<3;++c){
            const int channel=(tint>>(16-c*8))&255;
            int expected=source[c];if(source==liquid)expected=expected*channel/255;
            int actual=pixels[((64+y)*256+64+x)*4+c];
            assert(std::abs(actual-expected)<=2);
        }
        ++tested;
    }
    assert(tested>10);
}
int main(int argc,char**argv) {
    assert(argc==2);output=argv[1];assert(glfwInit());glfwWindowHint(GLFW_VISIBLE,GLFW_FALSE);
    glfwWindowHint(GLFW_CONTEXT_CREATION_API,GLFW_EGL_CONTEXT_API);glfwWindowHint(GLFW_CLIENT_API,GLFW_OPENGL_ES_API);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR,3);glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR,0);
    auto* window=glfwCreateWindow(W,H,"native potion visuals",nullptr,nullptr);assert(window);
    glfwMakeContextCurrent(window);assert(TCPEGL3::initialize());
    Mth::initMth();Material::initMaterials();MobCategory::initMobCategories();Tile::initTiles();Item::initItems();Biome::initBiomes();TileEntity::initTileEntities();
    Tesselator::instance.init();AppPlatform_glfw platform;Options options;options.anaglyph3d=false;
    Textures textures(&options,&platform);
    auto* mc=new VisualMinecraft();Minecraft::instance=mc;mc->textures=&textures;
    auto* level=new Level(new MemoryLevelStorage(),"visual-fixture",LevelSettings(1234,GameType::Survival,LGV_INFINITE),LGV_INFINITE);
    level->setUpdateLights(false);mc->level=level;
    auto atlasId=textures.loadTexture("gui/native-brewing-items.png");assert(atlasId!=Textures::InvalidId);
    const TextureData* atlas=textures.getTemporaryTextureData(atlasId);assert(atlas&&atlas->data);
    for(int value:{0,8194,8226,8198,8206,16384|8194}) {
        ItemInstance potion(373,1,value);setup(true);
        textures.loadAndBindTexture("gui/items.png");GLint before;glGetIntegerv(GL_TEXTURE_BINDING_2D,&before);
        auto& t=Tesselator::instance;t.beginOverride();
        ItemRenderer::renderGuiItem(nullptr,&textures,&potion,64,64,16,16,false);
        assert(t.isOverridden());t.endOverrideAndDraw();
        GLint after;glGetIntegerv(GL_TEXTURE_BINDING_2D,&after);assert(before==after);
        auto pixels=frame("gui-"+std::to_string(value));guiPixelCheck(pixels,*atlas,value);
        if(value==8194) {
            setup(true);TCPEGL3::nightVision(0);NativeItemVisuals::draw(&textures,potion,64,64,16,16,true,false,1);
            auto full=frame("illumination-full");
            setup(true);NativeItemVisuals::draw(&textures,potion,64,64,16,16,true,false,.25f);
            auto dim=frame("illumination-dim");assert(dim!=full);
            setup(true);TCPEGL3::nightVision(1);NativeItemVisuals::draw(&textures,potion,64,64,16,16,true,false,.25f);
            assert(TCPEGL3::nightVision()==1);assert(frame("night-vision-preserves-tint")==full);TCPEGL3::nightVision(0);
        }
        setup();NativeItemVisuals::draw(&textures,potion,-.5,-.5,1,1,false,true);
        frame("extruded-"+std::to_string(value));
    }
    auto* dispatcher=EntityRenderDispatcher::getInstance();dispatcher->textures=&textures;
    dispatcher->setMinecraft(mc);dispatcher->setLevel(level);dispatcher->playerRotX=0;dispatcher->playerRotY=180;
    ItemInHandRenderer held(mc);ItemRenderer dropped;dropped.init(dispatcher);
    for(int value:{8194,8198,8206,16384|8194}) {
        ItemInstance potion(373,1,value);
        setup();held.renderItem(nullptr,&potion,false);frame("held-"+std::to_string(value));
        ItemEntity entity(level,0,0,0,potion);
        setup();dropped.render(&entity,0,0,0,0,0);frame("dropped-"+std::to_string(value));
    }
    auto* javaLevel=new JavaLevel(new MemoryLevelStorage(),JavaChunkStore());
    assert(!NativeItemVisuals::handles(javaLevel,373));
    mc->level=javaLevel;
    TileRenderer javaTiles(javaLevel);Tesselator::instance.begin();
    // Native-only stand shape cannot inject art into the Java world batch.
    assert(!javaTiles.tesselateBrewingStandInWorld(Tile::tiles[117],0,64,0));
    Tesselator::instance.draw();mc->level=level;
    ThrownPotion thrown(level);thrown.potion=8194|16384;
    auto* renderer=dispatcher->getRenderer(&thrown);assert(dynamic_cast<ItemSpriteRenderer*>(renderer));
    setup();renderer->render(&thrown,0,0,0,0,0);auto splash=frame("entity87-splash");
    // Exactly compare the real entity87 renderer with its splash layers under
    // the same transform. An egg fallback or missing type override cannot pass.
    setup();glScalef2(.5,.5,.5);ItemInstance expected(373,1,thrown.potion);
    NativeItemVisuals::draw(&textures,expected,-.5,-.25,1,1,false,false,thrown.getBrightness(0));
    assert(splash==frame("entity87-expected-splash"));
    Tile* stand=nullptr;for(int id=1;id<Tile::NUM_BLOCK_TYPES;++id)
        if(Tile::tiles[id]&&Tile::tiles[id]->getRenderShape()==Tile::SHAPE_BREWING_STAND)stand=Tile::tiles[id];
    assert(stand);TileRenderer tiles(level);std::vector<std::vector<unsigned char>> states;
    const float bounds[]={stand->xx0,stand->yy0,stand->zz0,stand->xx1,stand->yy1,stand->zz1};
    for(int data=0;data<8;++data){
        level->setTileAndDataNoUpdate(0,64,0,stand->id,data);setup();
        glRotatef2(20,1,0,0);glRotatef2(35,0,1,0);glTranslatef2(-.5,-.5,-.5);
        assert(textures.loadAndBindTexture(NativeBrewingStandVisual::terrainAtlas(true))!=Textures::InvalidId);
        auto& t=Tesselator::instance;t.begin();t.addOffset(0,-64,0);
        assert(tiles.tesselateInWorld(stand,0,64,0));t.draw();t.addOffset(0,64,0);
        states.push_back(frame("stand-"+std::to_string(data)));
        float now[]={stand->xx0,stand->yy0,stand->zz0,stand->xx1,stand->yy1,stand->zz1};
        for(int i=0;i<6;++i)assert(now[i]==bounds[i]);
    }
    for(int i=0;i<8;++i)for(int j=0;j<i;++j)assert(states[i]!=states[j]);
    printf("real GLES3 GUI pixels, entity87 splash comparison, eight stand states passed\n");
    // Deliberately leave fixture-only Minecraft/Level objects to process exit;
    // their production destructors may initiate persistence or shutdown work.
    glfwDestroyWindow(window);glfwTerminate();
}
