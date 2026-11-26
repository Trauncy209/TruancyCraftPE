// Actual GLES3, texture loader, ModelPart/Cube and TileRenderer draw-path fixture.
#include "client/renderer/GLES3Compat.h"
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#include "AppPlatform_glfw.h"
#include "client/renderer/Textures.h"
#include "client/renderer/TextureData.h"
#include "client/renderer/TileRenderer.h"
#include <map>
#include "client/renderer/RenderChunk.h"
#include "client/renderer/VertecDecl.h"
// Read generated vertices before draw, without changing production tessellation.
#define private public
#include "client/renderer/Tesselator.h"
#undef private
#include "client/model/GhastModel.h"
#include "world/level/material/Material.h"
#include "world/level/tile/Tile.h"
#include "world/entity/MobCategory.h"
#include "world/item/Item.h"
#include <cassert>
#include <algorithm>
#include <cstdio>
#include <vector>
#include <string>
#include <png.h>
static const int W=256,H=256;
static std::string output;
static void setup(){
 glViewport(0,0,W,H);glClearColor(0,0,0,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
 glMatrixMode(GL_PROJECTION);glLoadIdentity();glOrthof(-1.5f,1.5f,-1.5f,1.5f,-10,10);
 glMatrixMode(GL_MODELVIEW);glLoadIdentity();glEnable2(GL_DEPTH_TEST);glDepthMask(GL_TRUE);
 glEnable2(GL_TEXTURE_2D);glDisable2(GL_LIGHTING);glDisable2(GL_FOG);glDisable2(GL_BLEND);
 glEnable2(GL_ALPHA_TEST);glAlphaFunc(GL_GREATER,.1f);glDisable2(GL_CULL_FACE);glColor4f2(1,1,1,1);
}
static std::vector<unsigned char> capture(const std::string& name){
 glFinish();assert(glGetError()==GL_NO_ERROR);std::vector<unsigned char> p(W*H*4),flip(p.size());glReadPixels(0,0,W,H,GL_RGBA,GL_UNSIGNED_BYTE,p.data());
 size_t visible=0;for(size_t i=0;i<p.size();i+=4)visible+=p[i]>10||p[i+1]>10||p[i+2]>10;assert(visible>50);
 for(int y=0;y<H;++y)std::copy(p.begin()+y*W*4,p.begin()+(y+1)*W*4,flip.begin()+(H-1-y)*W*4);
 png_image image{};image.version=PNG_IMAGE_VERSION;image.width=W;image.height=H;image.format=PNG_FORMAT_RGBA;
 assert(png_image_write_to_file(&image,(output+"/"+name+".png").c_str(),0,flip.data(),0,nullptr));
 printf("FRAME %s visible=%zu\n",name.c_str(),visible);return p;
}
int main(int argc,char**argv){
 assert(argc==2);output=argv[1];assert(glfwInit());glfwWindowHint(GLFW_VISIBLE,GLFW_FALSE);
 glfwWindowHint(GLFW_CONTEXT_CREATION_API,GLFW_EGL_CONTEXT_API);glfwWindowHint(GLFW_CLIENT_API,GLFW_OPENGL_ES_API);glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR,3);glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR,0);
 auto*w=glfwCreateWindow(W,H,"reference Nether presentation",nullptr,nullptr);assert(w);glfwMakeContextCurrent(w);assert(TCPEGL3::initialize());
 Mth::initMth();Material::initMaterials();MobCategory::initMobCategories();Tile::initTiles();Item::initItems();Tesselator::instance.init();
 AppPlatform_glfw platform;Options options;options.anaglyph3d=false;Textures textures(&options,&platform);
 for(const char*path:{"mob/nether_4j/blaze.png","mob/nether_4j/ghast.png","mob/nether_4j/ghast_shooting.png","mob/nether_4j/lava_slime.png","mob/nether_4j/pigzombie.png"}){
  auto id=textures.loadTexture(path);auto*data=textures.getTemporaryTextureData(id);assert(data&&data->w==64&&data->h==32);
 }
 GhastModel ghast;
 std::vector<unsigned char> idle,charged;
 for(int variant=0;variant<2;++variant)for(int face=0;face<6;++face){
  setup();if(face<4)glRotatef2(face*90.f,0,1,0);else glRotatef2(face==4?90.f:-90.f,1,0,0);
  glTranslatef2(0,-.5f,0);textures.loadAndBindTexture(variant?"mob/nether_4j/ghast_shooting.png":"mob/nether_4j/ghast.png");
  // Draw body by itself so all six faces, including top/bottom, remain inspectable.
  ghast.body.render(1.f/16);auto p=capture("ghast-"+std::to_string(variant)+"-face-"+std::to_string(face));
  if(face==0){if(!variant)idle=p;else charged=p;}
 }
 assert(idle!=charged);
 setup();textures.loadAndBindTexture("mob/nether_4j/ghast.png");glTranslatef2(0,-1,0);ghast.render(nullptr,0,0,12,0,0,1.f/16);capture("ghast-tentacles");
 TileRenderer tiles;auto*wart=Tile::tiles[115];assert(wart&&wart->getRenderShape()==Tile::SHAPE_ROWS);
 auto&t=Tesselator::instance;
 std::vector<std::vector<unsigned char>> stages;
 for(int age=0;age<4;++age){
  setup();glRotatef2(25,1,0,0);glRotatef2(35,0,1,0);textures.loadAndBindTexture("terrain.png");t.begin();
  tiles.tesselateRowTexture(wart,age,-.5f,-.5f,-.5f);
  assert(t.vertices==48); // four planes, double-sided, six triangle vertices per side
  for(int i=0;i<48;++i){const auto&v=t._varray[i];
   if(i<24)assert(v.x==(i<12?-.25f:.25f));
   else assert(v.z==(i<36?-.25f:.25f));
   assert(v.y==-.5f||v.y==.5f);
  }
  t.draw();stages.push_back(capture("wart-row-age-"+std::to_string(age)));
  setup();textures.loadAndBindTexture("terrain.png");glRotatef2(35,0,1,0);tiles.renderTile(wart,age);
  assert(!t.tesselating);capture("wart-item-age-"+std::to_string(age)); // catches missing row draw/flush
 }
 assert(stages[0]!=stages[1]&&stages[1]==stages[2]&&stages[2]!=stages[3]);
 puts("PASS GLES3 authentic 64x32 asset loading, Ghast six faces/charged variant/tentacles and wart four double-sided rows/all stages/item flush");
 std::_Exit(0);
}
