// Real native GLES3 presentation probe. Uses production TileRenderer/dispatcher/models,
// not a replacement Nether viewer. Fixtures are disposable MemoryLevelStorage worlds.
#include "client/renderer/GLES3Compat.h"
#ifndef GLFW_INCLUDE_NONE
#define GLFW_INCLUDE_NONE
#endif
#include <GLFW/glfw3.h>
#include "AppPlatform_glfw.h"
#include "client/Minecraft.h"
#include "client/renderer/Textures.h"
#include "client/renderer/ptexture/DynamicTexture.h"
#include "client/renderer/TextureData.h"
#include "client/renderer/TileRenderer.h"
#include "client/renderer/PortalGeometry.h"
#include "client/renderer/Tesselator.h"
#include "client/renderer/ItemInHandRenderer.h"
#include "client/renderer/LevelRenderer.h"
#include "client/renderer/GameRenderer.h"
#include "client/player/LocalPlayer.h"
#include "client/User.h"
#include "client/renderer/entity/EntityRenderDispatcher.h"
#include "client/renderer/entity/NetherRenderers.h"
#include "client/renderer/entity/FireballRenderer.h"
#include "client/particle/PortalParticle.h"
#include "client/particle/ParticleEngine.h"
#include "client/sound/SoundEngine.h"
#include <AL/al.h>
#include "world/level/Level.h"
#include "world/level/LevelSettings.h"
#include "world/level/dimension/Dimension.h"
#include "world/level/storage/MemoryLevelStorage.h"
#include "world/level/material/Material.h"
#include "world/level/biome/Biome.h"
#include "world/level/tile/PortalTile.h"
#include "world/entity/monster/LavaSlime.h"
#include "world/entity/monster/PigZombie.h"
#include "world/entity/MobCategory.h"
#include "world/entity/projectile/Fireball.h"
#include "world/item/Item.h"
#include "world/item/ItemInstance.h"
#include <cassert>
#include <cstdio>
#include <vector>
#include <string>
#include <algorithm>
#include <png.h>
static const int W=400,H=400;
static std::string output;
static std::vector<unsigned char> capture(const std::string& name) {
    glFinish(); unsigned error=glGetError();if(error)std::fprintf(stderr,"%s GL error %x\n",name.c_str(),error);assert(error==GL_NO_ERROR);
    std::vector<unsigned char> p(W*H*4),flipped(p.size());glReadPixels(0,0,W,H,GL_RGBA,GL_UNSIGNED_BYTE,p.data());
    for(int y=0;y<H;++y)std::copy(p.begin()+y*W*4,p.begin()+(y+1)*W*4,flipped.begin()+(H-1-y)*W*4);
    png_image image{};image.version=PNG_IMAGE_VERSION;image.width=W;image.height=H;image.format=PNG_FORMAT_RGBA;
    assert(png_image_write_to_file(&image,(output+"/"+name+".png").c_str(),0,flipped.data(),0,nullptr));
    size_t changed=0;for(size_t i=0;i<p.size();i+=4)if(p[i]>30||p[i+1]>30||p[i+2]>30)++changed;
    std::printf("FRAME %s visible_pixels=%zu\n",name.c_str(),changed);assert(changed>100);return p;
}
static void setup(float left,float right,float bottom,float top) {
    glViewport(0,0,W,H);glClearColor(.03f,.03f,.03f,1);glClearDepthf(1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
    glMatrixMode(GL_PROJECTION);glLoadIdentity();glOrthof(left,right,bottom,top,-30,30);
    glMatrixMode(GL_MODELVIEW);glLoadIdentity();
    glEnable2(GL_DEPTH_TEST);glDepthFunc(GL_LEQUAL);glDepthMask(GL_TRUE);
    glEnable2(GL_TEXTURE_2D);glEnable2(GL_ALPHA_TEST);glAlphaFunc(GL_GREATER,.1f);
    glDisable2(GL_BLEND);glDisable2(GL_LIGHTING);glDisable2(GL_FOG);glColor4f2(1,1,1,1);
}
class ProbeMinecraft: public Minecraft {public: ProbeMinecraft():Minecraft(){} };
class GhastFixture: public Ghast {public:explicit GhastFixture(Level* l):Ghast(l){} void chargeTo(int n){charge=n;}};
class MagmaFixture: public LavaSlime {public:explicit MagmaFixture(Level*l):LavaSlime(l){} void squishTo(float n){oldSquish=currentSquish=n;}};
int main(int argc,char**argv) {
    assert(argc==2);output=argv[1];setbuf(stdout,nullptr);
    assert(glfwInit());glfwWindowHint(GLFW_VISIBLE,GLFW_FALSE);glfwWindowHint(GLFW_CONTEXT_CREATION_API,GLFW_EGL_CONTEXT_API);
    glfwWindowHint(GLFW_CLIENT_API,GLFW_OPENGL_ES_API);glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR,3);glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR,0);
    auto* window=glfwCreateWindow(W,H,"Native Nether presentation probe",nullptr,nullptr);assert(window);glfwMakeContextCurrent(window);assert(TCPEGL3::initialize());
    std::printf("GL %s %s\n",glGetString(GL_VERSION),glGetString(GL_RENDERER));
    Mth::initMth();Material::initMaterials();MobCategory::initMobCategories();Tile::initTiles();Item::initItems();Biome::initBiomes();Tesselator::instance.init();
    AppPlatform_glfw platform;Options options;
    // Options' fixture/default constructor deliberately does not initialize fields.
    options.sound=1;options.music=1;options.anaglyph3d=false;
    Textures textures(&options,&platform);
    // Match Minecraft::init's native fire animation registration for Blaze charge.
    for(int layer=0;layer<2;++layer) {
        std::string path=std::string("environment/fire_")+char('0'+layer)+".png";
        auto id=textures.loadTexture(path);
        const TextureData* image=textures.getTemporaryTextureData(id);
        assert(image&&image->format==TEXF_UNCOMPRESSED_8888);
        auto* fire=new FireTexture(layer,image->data,image->w,image->h);
        assert(fire->valid());textures.addDynamicTexture(fire);
    }
    auto* level=new Level(new MemoryLevelStorage(),"render-probe",LevelSettings(12345L,GameType::Survival),int(LGV_ORIGINAL),Dimension::getNew(-1));
    assert(level->dimension->hasCeiling);assert(level->dimension->brightnessRamp[0]>0);
    Minecraft* mc=new ProbeMinecraft();mc->textures=&textures;mc->level=level;
    EntityRenderDispatcher dispatcher;dispatcher.textures=&textures;dispatcher.setLevel(level);dispatcher.setMinecraft(mc);
    ItemInHandRenderer held(mc);dispatcher.itemInHandRenderer=&held;
    TileRenderer tiles(level);PortalTile* portal=static_cast<PortalTile*>(Tile::portalTile);
    assert(portal->getRenderShape()==Tile::SHAPE_PORTAL&&portal->getRenderLayer()==1&&portal->getTexture(0)==Tile::TEXTURE_PORTAL);
    assert(portal->getAABB(level,8,64,8)==nullptr);
    auto frame=[&](bool alongX,int x,int y,int z) {
        level->noNeighborUpdate=true;
        for(int xx=-1;xx<=2;++xx)for(int yy=-1;yy<=3;++yy){bool edge=xx==-1||xx==2||yy==-1||yy==3;
            level->setTile(x+(alongX?xx:0),y+yy,z+(alongX?0:xx),edge?Tile::obsidian->id:0);
        }
        assert(PortalTile::trySpawnPortal(level,x,y,z,true));level->noNeighborUpdate=false;
        for(int xx=0;xx<2;++xx)for(int yy=0;yy<3;++yy)assert(level->getTile(x+(alongX?xx:0),y+yy,z+(alongX?0:xx))==portal->id);
    };
    frame(true,8,64,8);frame(false,24,64,24);
    textures.tick(true,true); // uploads dedicated portal texture through actual native registration
    auto portalFrame=[&](bool alongX,bool reverse,const std::string& name) {
        setup(-.5f,2.5f,-.5f,3.5f);glEnable2(GL_CULL_FACE);glCullFace(GL_BACK);
        glEnable2(GL_BLEND);glBlendFunc2(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
        float yaw=(alongX?0:90)+(reverse?180:0);
        glTranslatef2(1,1.5f,0);glRotatef2(yaw,0,1,0);glTranslatef2(alongX?-1.f:-.5f,-1.5f,alongX?-.5f:-1.f);
        int x=alongX?8:24,z=alongX?8:24;glTranslatef2(-x,-64,-z);textures.loadAndBindTexture("terrain.png");
        Tesselator& t=Tesselator::instance;t.begin();
        for(int xx=0;xx<2;++xx)for(int yy=0;yy<3;++yy)assert(tiles.tesselateInWorld(portal,x+(alongX?xx:0),64+yy,z+(alongX?0:xx)));
        t.draw();auto p=capture(name);size_t purple=0;
        for(size_t i=0;i<p.size();i+=4)if(p[i]>35&&p[i+2]>p[i]*1.2f&&p[i]>p[i+1]*1.4f)++purple;
        assert(purple>1000);return p;
    };
    auto xp=portalFrame(true,false,"portal-x-front");portalFrame(true,true,"portal-x-back");portalFrame(false,false,"portal-z-front");portalFrame(false,true,"portal-z-back");
    for(int i=0;i<12;++i)textures.tick(true,true);
    auto animated=portalFrame(true,false,"portal-x-animated");assert(xp!=animated);
    for(int i=0;i<12;++i)textures.tick(true,false);
    assert(animated==portalFrame(true,false,"portal-native-isolation"));
    PortalVertex vertices[8];for(bool axis:{false,true}){portalVertices(axis,-8,64,-16,vertices);for(int i=0;i<4;++i){assert(vertices[i].x==vertices[7-i].x&&vertices[i].y==vertices[7-i].y&&vertices[i].z==vertices[7-i].z);assert(axis?vertices[i].z==-15.5f:vertices[i].x==-7.5f);}}
    auto renderMob=[&](Entity* e,float extent,const std::string& name) {
        // Ghast's reference model hangs its tentacles below entity origin;
        // include the full model rather than clipping all animated parts.
        setup(-extent,extent,-extent,extent*2);glRotatef2(-20,0,1,0);glDisable2(GL_CULL_FACE);
        dispatcher.render(e,0,0,0,0,.5f);return capture(name);
    };
    Blaze blaze(level);blaze.setPos(8,64,8);assert(dynamic_cast<BlazeRenderer*>(dispatcher.getRenderer(&blaze)));
    auto idleBlaze=renderMob(&blaze,1.5f,"blaze-idle");blaze.tickCount=8;
    auto orbitBlaze=renderMob(&blaze,1.5f,"blaze-orbit");
    assert(idleBlaze!=orbitBlaze);blaze.setCharged(true);
    assert(orbitBlaze!=renderMob(&blaze,1.5f,"blaze-charged"));
    GhastFixture ghast(level);ghast.setPos(8,64,8);assert(dynamic_cast<GhastRenderer*>(dispatcher.getRenderer(&ghast)));
    auto idleGhast=renderMob(&ghast,4.f,"ghast-idle");ghast.tickCount=12;assert(idleGhast!=renderMob(&ghast,4.f,"ghast-tentacles"));ghast.chargeTo(15);
    assert(idleGhast!=renderMob(&ghast,4.f,"ghast-charging"));
    MagmaFixture magma(level);magma.setSlimeSize(2);magma.setPos(8,64,8);assert(dynamic_cast<MagmaCubeRenderer*>(dispatcher.getRenderer(&magma)));
    magma.squishTo(0);auto closed=renderMob(&magma,1.3f,"magma-closed");magma.squishTo(1);
    assert(closed!=renderMob(&magma,1.3f,"magma-segments"));
    Slime slime(level);slime.setSlimeSize(2);slime.setPos(8,64,8);assert(dynamic_cast<SlimeRenderer*>(dispatcher.getRenderer(&slime)));renderMob(&slime,1.3f,"slime");
    PigZombie pig(level);pig.setPos(8,64,8);assert(dynamic_cast<PigZombieRenderer*>(dispatcher.getRenderer(&pig)));renderMob(&pig,1.5f,"pigzombie");
    Fireball large(level,false),small(level,true);assert(dynamic_cast<FireballRenderer*>(dispatcher.getRenderer(&large)));assert(dynamic_cast<FireballRenderer*>(dispatcher.getRenderer(&small)));
    auto largePixels=renderMob(&large,1.5f,"fireball-large");assert(largePixels!=renderMob(&small,1.5f,"fireball-small"));
    PortalParticle particle(level,0,0,0,.2f,.1f,.1f);float oldX=particle.x;particle.tick();assert(particle.x!=oldX&&particle.getBrightness(0)==1);
    dispatcher.onGraphicsReset();renderMob(&blaze,1.5f,"blaze-context-reset");
    User user("RenderProbe","");LocalPlayer local(mc,level,&user,-1,false);local.setPos(8.5f,64.5f,8.5f);
    mc->player=&local;mc->cameraTargetPlayer=&local;mc->options.viewDistance=0;
    GameRenderer game(mc);for(int i=0;i<80;++i)game.tick(0,0);game.setupClearColor(.5f);
    Vec3 fog=level->getFogColor(.5f);assert(game.fr>game.fg*3&&game.fr>0);
    assert(std::abs(game.fr/fog.x-game.fg/fog.y)<.001f);
    float red=game.fr,green=game.fg,blue=game.fb;
    for(int distance=0;distance<4;++distance){mc->options.viewDistance=distance;game.setupClearColor(.5f);assert(game.fr==red&&game.fg==green&&game.fb==blue);}
    glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);auto fogPixels=capture("hell-fog");
    LevelRenderer sky(mc);sky.renderSky(.5f);sky.renderClouds(.5f);
    std::vector<unsigned char> noSky(fogPixels.size());glReadPixels(0,0,W,H,GL_RGBA,GL_UNSIGNED_BYTE,noSky.data());
    assert(noSky==fogPixels&&glGetError()==GL_NO_ERROR);
    std::printf("HELL fog=(%.4f,%.4f,%.4f) minimum_light=%.4f sky/cloud/sun/moon GPU output unchanged PASS\n",red,green,blue,level->dimension->brightnessRamp[0]);
    sky.setLevel(level);
    ParticleEngine particles(level,&textures);mc->particleEngine=&particles;
    Random portalRandom(241);
    for(int i=0;i<16;++i)portal->animateTick(level,8,64,8,&portalRandom);
    assert(particles.countParticles()=="64");for(int i=0;i<20;++i)particles.tick();
    setup(-2,2,-2,2);glDisable2(GL_CULL_FACE);particles.render(&local,1.f);capture("portal-particles-event");
    SoundEngine audio(16);mc->soundEngine=&audio;audio.init(mc,&options);audio.update(&local,1.f);
    // This fixture is past spawn protection, testing an eligible portal entry.
    assert(local.changingDimensionDelay==20);local.changingDimensionDelay=0;
    portal->entityInside(level,8,64,8,&local);assert(local.isInsidePortal);
    int voices=0;for(ALuint source=1;source<1024;++source)if(alIsSource(source)){ALint state=0;alGetSourcei(source,AL_SOURCE_STATE,&state);voices+=state==AL_PLAYING;}
    ALenum triggerError=alGetError();
    std::printf("TRIGGER voices=%d AL=%x delay=%d portalTime=%.4f inside=%d playerLevelMatches=%d sound=%f\n",voices,triggerError,local.changingDimensionDelay,local.portalTime,int(local.isInsidePortal),int(local.level==level),double(options.sound));
    assert(voices==1&&triggerError==AL_NO_ERROR);
    for(ALuint source=1;source<1024;++source)if(alIsSource(source))alSourceStop(source);
    voices=0;int ambientTicks=0;
    while(!voices && ambientTicks++<1000){
        portal->animateTick(level,8,64,8,&portalRandom);
        for(ALuint source=1;source<1024;++source)if(alIsSource(source)){ALint state=0;alGetSourcei(source,AL_SOURCE_STATE,&state);voices+=state==AL_PLAYING;}
    }
    assert(voices==1&&alGetError()==AL_NO_ERROR);
    std::printf("PORTAL actual animateTick ambient after %d calls and entityInside trigger reached native audio PASS\n",ambientTicks);
    for(ALuint source=1;source<1024;++source)if(alIsSource(source))alSourceStop(source);
    level->noNeighborUpdate=true;
    for(int xx=0;xx<2;++xx)for(int yy=0;yy<3;++yy)level->setTile(8+xx,64+yy,8,0);
    level->noNeighborUpdate=false;
    ItemInstance lighter(Item::flintAndSteel,1,0);
    assert(Item::flintAndSteel->useOn(&lighter,&local,level,8,63,8,1,.5f,1.f,.5f));
    for(int xx=0;xx<2;++xx)for(int yy=0;yy<3;++yy)assert(level->getTile(8+xx,64+yy,8)==portal->id);
    voices=0;for(ALuint source=1;source<1024;++source)if(alIsSource(source)){ALint state=0;alGetSourcei(source,AL_SOURCE_STATE,&state);voices+=state==AL_PLAYING;}
    assert(voices==1&&alGetError()==AL_NO_ERROR);
    std::puts("PORTAL actual FlintAndSteelItem::useOn ignition -> stable portal and native audio PASS");
    std::puts("PASS Level::addParticle -> LevelRenderer portal factory -> ParticleEngine GPU and Level::playSound -> LevelRenderer -> SoundEngine -> OpenAL");
    std::puts("PASS native portal both axes/both sides, animated registered texture, dedicated native models/types/charge/squish/projectile scale; GPU captures and GL error checks");
    std::_Exit(0); // fixture process intentionally owns disposable worlds until exit
}
