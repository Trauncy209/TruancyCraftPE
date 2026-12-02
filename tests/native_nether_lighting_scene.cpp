// Focused full-app renderer test. No night vision or image enhancement.
#define main original_reference_scene_main
#include "native_nether_gameplay_scene.cpp"
#undef main
#include "world/level/LightLayer.h"
int main(){
 setbuf(stdout,NULL);assert(glfwInit());glfwWindowHint(GLFW_VISIBLE,GLFW_FALSE);
 glfwWindowHint(GLFW_CONTEXT_CREATION_API,GLFW_EGL_CONTEXT_API);glfwWindowHint(GLFW_CLIENT_API,GLFW_OPENGL_ES_API);
 glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR,3);glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR,0);
 auto* window=glfwCreateWindow(640,480,"Nether light refresh regression",NULL,NULL);assert(window);glfwMakeContextCurrent(window);assert(TCPEGL3::initialize());glPatchDesktopCompat();
 AppPlatform_glfw platform;AppContext context{};context.platform=&platform;context.doRender=true;
 auto* app=new SceneApp();app->externalStoragePath=".";app->externalCacheStoragePath=".";static_cast<App*>(app)->init(context);app->setSize(640,480);app->options.difficulty=0;app->options.sound=0;
 app->user->name="NetherLightRegression";app->selectLevel("lighting-regression","Lighting regression",LevelSettings(12345L,GameType::Survival));
 auto deadline=std::chrono::steady_clock::now()+std::chrono::seconds(90);
 while(!app->ready()){app->update();glfwSwapBuffers(window);glfwPollEvents();std::this_thread::sleep_for(std::chrono::milliseconds(10));assert(std::chrono::steady_clock::now()<deadline);}
 app->setScreen(NULL);app->pause=false;Vec3 entrance;assert(PortalForcer::prepare(app->level,128.5f,70,128.5f,entrance));auto* p=app->player;p->moveTo(entrance.x,entrance.y,entrance.z,0,0);p->changingDimensionDelay=0;occupyPortal(app);
 for(int i=0;i<140&&app->level->dimension->id==0;++i){app->tick(0,0);if(i%10==0)app->update();}
 assert(app->level->dimension->id==-1);assertMembership(app);assertArrival(app);frame(app,window,"natural-nether.png");
 auto* l=app->level;l->setUpdateLights(false);
 // A staged sealed chamber isolates lighting from geometry, fog and sky.
 for(int x=119;x<=137;++x)for(int z=119;z<=137;++z)for(int y=63;y<=76;++y){
  bool wall=x==119||x==137||z==119||z==137||y==63||y==76;
  l->setTile(x,y,z,wall?Tile::netherrack->id:0);
  l->setBrightness(LightLayer::Block,x,y,z,0);
 }
 p->moveTo(128.5f,64,132.5f,180,0);p->health=20;p->onFire=0;
 frame(app,window,"chamber-dark.png");
 for(int x=119;x<=137;++x)for(int z=119;z<=137;++z)for(int y=63;y<=76;++y)
  l->setBrightness(LightLayer::Block,x,y,z,std::max(0,15-std::abs(x-128)-std::abs(y-66)-std::abs(z-122)));
 frame(app,window,"chamber-light.png");
 for(int x=119;x<=137;++x)for(int z=119;z<=137;++z)for(int y=63;y<=76;++y)l->setBrightness(LightLayer::Block,x,y,z,0);
 frame(app,window,"chamber-dark-again.png");
 assert(glGetError()==GL_NO_ERROR);delete app;glfwDestroyWindow(window);glfwTerminate();puts("PASS full-app Nether transfer, unchanged geometry rendered through light-only brighten/darken, shutdown");
}
