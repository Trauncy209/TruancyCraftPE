// Exercise the actual initialized app, queued portal transfer and game renderer.
#include "client/renderer/GLES3Compat.h"
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#include "AppPlatform_glfw.h"
#include "native_nether_lifecycle_fixture.h"
#include "client/renderer/GameRenderer.h"
#include "client/renderer/LevelRenderer.h"
#include "client/sound/SoundEngine.h"
#include "client/User.h"
#include <AL/al.h>
#include <png.h>
#include <chrono>
#include <thread>
#include <vector>
#include <string>
class SceneApp:public NinecraftApp {public: bool ready(){return !isGeneratingLevel&&_hasSignaledGeneratingLevelFinished;}};
static void frame(SceneApp* app,GLFWwindow* window,const std::string& path){
 for(int i=0;i<20;++i){app->update();glfwSwapBuffers(window);glfwPollEvents();}
 std::vector<unsigned char> pixels(640*480*4),flipped(pixels.size());
 glFinish();glReadPixels(0,0,640,480,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());
 size_t distinct=0;for(size_t i=4;i<pixels.size();i+=4)if(pixels[i]!=pixels[0]||pixels[i+1]!=pixels[1]||pixels[i+2]!=pixels[2])++distinct;
 assert(distinct>1000);
 for(int y=0;y<480;++y)std::copy(pixels.begin()+y*640*4,pixels.begin()+(y+1)*640*4,flipped.begin()+(479-y)*640*4);
 png_image image{};image.version=PNG_IMAGE_VERSION;image.width=640;image.height=480;image.format=PNG_FORMAT_RGBA;
 assert(png_image_write_to_file(&image,path.c_str(),0,flipped.data(),0,NULL));
 printf("PASS initialized-app frame %s distinct_pixels=%zu dimension=%d\n",path.c_str(),distinct,app->level->dimension->id);
}
static void occupyPortal(SceneApp* app){
 auto* p=app->player;int x=int(p->x),z=int(p->z),y=int(p->y-p->heightOffset);
 for(int dx=-4;dx<=4;++dx)for(int dz=-4;dz<=4;++dz)for(int dy=-3;dy<=3;++dy)
  if(app->level->getTile(x+dx,y+dy,z+dz)==Tile::portalTile->id&&app->level->getTile(x+dx,y+dy-1,z+dz)==Tile::obsidian->id){
   p->moveTo(x+dx+.5f,y+dy,z+dz+.5f,0,0);p->changingDimensionDelay=0;return;
  }
 assert(false&&"actual portal interior not found");
}
int main(int argc,char** argv){
 setbuf(stdout,NULL);assert(glfwInit());glfwWindowHint(GLFW_VISIBLE,GLFW_FALSE);
 glfwWindowHint(GLFW_CONTEXT_CREATION_API,GLFW_EGL_CONTEXT_API);glfwWindowHint(GLFW_CLIENT_API,GLFW_OPENGL_ES_API);
 glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR,3);glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR,0);
 GLFWwindow* window=glfwCreateWindow(640,480,"Native Nether full-app acceptance",NULL,NULL);assert(window);glfwMakeContextCurrent(window);assert(TCPEGL3::initialize());glPatchDesktopCompat();
 AppPlatform_glfw platform;AppContext context{};context.platform=&platform;context.doRender=true;
 auto* app=new SceneApp();app->externalStoragePath=".";app->externalCacheStoragePath=".";
 static_cast<App*>(app)->init(context);app->setSize(640,480);app->options.difficulty=0;app->options.sound=1;
 assert(app->user);app->user->name="NetherSceneTest";
 app->selectLevel("nether-scene-acceptance","Nether scene acceptance",LevelSettings(12345L,GameType::Survival));
 auto deadline=std::chrono::steady_clock::now()+std::chrono::seconds(90);
 while(!app->ready()){app->update();glfwSwapBuffers(window);glfwPollEvents();std::this_thread::sleep_for(std::chrono::milliseconds(10));assert(std::chrono::steady_clock::now()<deadline);}
 app->setScreen(NULL);app->pause=false;assert(app->player&&app->levelRenderer&&app->gameRenderer&&app->soundEngine);
 Vec3 entrance;assert(PortalForcer::prepare(app->level,128.5f,70,128.5f,entrance));
 auto* p=app->player;p->moveTo(entrance.x,entrance.y,entrance.z,0,0);p->changingDimensionDelay=0;
 frame(app,window,"overworld-before.png");occupyPortal(app);
 if(argc==2&&std::string(argv[1])=="prepare-android"){
  // A disposable walking pad lets device input leave spawn protection and
  // re-enter the real portal without falling off a high generated platform.
  int fy=Mth::floor(p->bb.y0)-1,px=Mth::floor(p->x),pz=Mth::floor(p->z);
  for(int dx=-5;dx<=5;++dx)for(int dz=-5;dz<=5;++dz)
   app->level->setTile(px+dx,fy,pz+dz,Tile::obsidian->id);
  app->saveNativeWorlds();delete app;glfwDestroyWindow(window);glfwTerminate();
  puts("PASS disposable Android fixture: survival player in a production-created lit Overworld portal");return 0;
 }
 for(int i=0;i<140&&app->level->dimension->id==0;++i){app->tick(0,0);if(i%10==0)app->update();}
 assert(app->level->dimension->id==-1);assertMembership(app);assertArrival(app);
 bool travelVoice=false;
 for(ALuint source=1;source<1024;++source)if(alIsSource(source)){
  ALint state=0,buffer=0,bytes=0;alGetSourcei(source,AL_SOURCE_STATE,&state);alGetSourcei(source,AL_BUFFER,&buffer);
  if(buffer)alGetBufferi(buffer,AL_SIZE,&bytes);
  if(state==AL_PLAYING&&bytes==418950)travelVoice=true;
 }
 assert(travelVoice);puts("PASS real portal transfer emitted a playing native travel sound");
 frame(app,window,"nether-after.png");
 assert(app->overworldLevel&&app->netherLevel);
 Vec3 exit;assert(PortalForcer::find(app->level,p->x,p->y-p->heightOffset,p->z,exit,5));
 p->moveTo(exit.x,exit.y,exit.z,0,0);occupyPortal(app);
 for(int i=0;i<140&&app->level->dimension->id==-1;++i){app->tick(0,0);if(i%10==0)app->update();}
 assert(app->level->dimension->id==0);assertMembership(app);
 frame(app,window,"overworld-return.png");app->saveNativeWorlds();
 delete app;glfwDestroyWindow(window);glfwTerminate();
 puts("PASS full initialized native app: real portal occupancy -> queued survival transfer -> renderer/audio/particles attached -> rendered Nether -> return -> save/shutdown");
}
