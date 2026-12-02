#define main original_reference_scene_main
#include "native_nether_gameplay_scene.cpp"
#undef main
#include "world/level/LightLayer.h"
static void still(SceneApp* app,GLFWwindow* window,const char* path){
 for(int i=0;i<80;++i){app->level->updateLights();app->gameRenderer->tick(0,0);app->gameRenderer->render(0);glfwSwapBuffers(window);glfwPollEvents();}
 std::vector<unsigned char> pixels(640*480*4),flipped(pixels.size());glFinish();glReadPixels(0,0,640,480,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());
 for(int y=0;y<480;++y)std::copy(pixels.begin()+y*640*4,pixels.begin()+(y+1)*640*4,flipped.begin()+(479-y)*640*4);
 png_image image{};image.version=PNG_IMAGE_VERSION;image.width=640;image.height=480;image.format=PNG_FORMAT_RGBA;assert(png_image_write_to_file(&image,path,0,flipped.data(),0,NULL));
 assert(glGetError()==GL_NO_ERROR);printf("PASS real natural frame %s camera=(%.2f,%.2f,%.2f)\n",path,app->player->x,app->player->y,app->player->z);
}
int main(int argc,char** argv){
 assert(argc==2);int policy=atoi(argv[1]);setbuf(stdout,NULL);assert(glfwInit());glfwWindowHint(GLFW_VISIBLE,GLFW_FALSE);
 glfwWindowHint(GLFW_CONTEXT_CREATION_API,GLFW_EGL_CONTEXT_API);glfwWindowHint(GLFW_CLIENT_API,GLFW_OPENGL_ES_API);glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR,3);glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR,0);
 auto* window=glfwCreateWindow(640,480,"Natural Nether visibility",NULL,NULL);assert(window);glfwMakeContextCurrent(window);assert(TCPEGL3::initialize());glPatchDesktopCompat();
 AppPlatform_glfw platform;AppContext context{};context.platform=&platform;context.doRender=true;auto* app=new SceneApp();app->externalStoragePath=".";app->externalCacheStoragePath=".";static_cast<App*>(app)->init(context);app->setSize(640,480);app->options.difficulty=0;app->options.sound=0;app->user->name="NaturalLightProbe";
 LevelSettings settings(12345L,GameType::Survival);settings.setNativeNetherGenerationVersion(policy);app->selectLevel("natural-lighting","Natural lighting",settings);
 auto deadline=std::chrono::steady_clock::now()+std::chrono::seconds(90);while(!app->ready()){app->update();glfwSwapBuffers(window);glfwPollEvents();std::this_thread::sleep_for(std::chrono::milliseconds(10));assert(std::chrono::steady_clock::now()<deadline);}
 assert(app->level->getLevelData()->getNativeNetherGenerationVersion()==policy);app->setScreen(NULL);app->pause=false;Vec3 entrance;assert(PortalForcer::prepare(app->level,128.5f,70,128.5f,entrance));auto* p=app->player;p->moveTo(entrance.x,entrance.y,entrance.z,0,0);p->changingDimensionDelay=0;occupyPortal(app);
 for(int i=0;i<140&&app->level->dimension->id==0;++i){app->tick(0,0);if(i%10==0)app->update();}
 assert(app->level->dimension->id==-1);assertMembership(app);assertArrival(app);
 int passes=0;while(app->level->updateLights())assert(++passes<20000);still(app,window,"natural-portal.png");
 // Move only the observation camera to a naturally generated open lava area;
 // never place a torch, write light arrays, add effects, or alter this terrain.
 bool found=false;for(int x=64;x<96&&!found;++x)for(int z=64;z<96&&!found;++z)for(int y=4;y<115&&!found;++y){
  int id=app->level->getTile(x,y,z);if(id!=Tile::lava->id&&id!=Tile::calmLava->id)continue;
  bool open=true;for(int dy=1;dy<=8;++dy)if(app->level->getTile(x,y+dy,z)!=0)open=false;if(!open)continue;
  assert(app->level->getBrightness(LightLayer::Block,x,y+1,z)>=14);p->moveTo(x+.5f,y+4,z+.5f,40,35);p->xo=p->xOld=p->x;p->yo=p->yOld=p->y;p->zo=p->zOld=p->z;p->yRotO=p->yRot;p->xRotO=p->xRot;p->xd=p->yd=p->zd=0;found=true;
 }
 assert(found&&"fixture needs a real open lava observation point");while(app->level->updateLights())assert(++passes<20000);still(app,window,"natural-lava.png");
 delete app;glfwDestroyWindow(window);glfwTerminate();puts("PASS real natural Nether renderer, lava propagation and ordinary ambient light; no placed lights, night vision, modified terrain or injected brightness");
}
