#include "client/renderer/GLES3Compat.h"
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#include "AppPlatform_glfw.h"
#include "NinecraftApp.h"
#include "client/User.h"
#include "client/player/LocalPlayer.h"
#include "network/ClientSideNetworkHandler.h"
#include "network/RakNetInstance.h"
#include "world/level/Level.h"
#include "world/level/LightLayer.h"
#include "world/level/storage/LevelStorage.h"
#include "client/renderer/GameRenderer.h"
#include <cassert>
#include <chrono>
#include <thread>
#include <fstream>
#include <vector>
#include <png.h>
#include <sys/prctl.h>
#include <sys/wait.h>
#include <fcntl.h>
#include <unistd.h>
#include <signal.h>

struct HostProcess {
    pid_t pid;
    explicit HostProcess(const char* path) {
        pid=fork();assert(pid>=0);
        if(!pid) {assert(prctl(PR_SET_PDEATHSIG,SIGTERM)==0);int fd=open("lan-scene-host.log",O_WRONLY|O_CREAT|O_TRUNC,0600);dup2(fd,1);dup2(fd,2);close(fd);execl(path,path,"29174","serve",NULL);_exit(127);}
    }
    ~HostProcess(){if(pid>0){kill(pid,SIGTERM);waitpid(pid,NULL,0);}}
    void finish(){std::ofstream("host-stop")<<"stop\n";int status=0;assert(waitpid(pid,&status,0)==pid);pid=-1;assert(WIFEXITED(status)&&WEXITSTATUS(status)==0);}
};
class SceneApp : public NinecraftApp {};
static void capture(SceneApp* app,const char* path) {
    assert(app->level&&app->isLevelGenerated());
    glFinish();std::vector<unsigned char> pixels(640*480*4),flipped(pixels.size());
    glReadPixels(0,0,640,480,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());
    size_t distinct=0;for(size_t i=4;i<pixels.size();i+=4)if(pixels[i]!=pixels[0]||pixels[i+1]!=pixels[1]||pixels[i+2]!=pixels[2])++distinct;
    assert(distinct>1000);
    for(int y=0;y<480;++y)std::copy(pixels.begin()+y*640*4,pixels.begin()+(y+1)*640*4,flipped.begin()+(479-y)*640*4);
    png_image image{};image.version=PNG_IMAGE_VERSION;image.width=640;image.height=480;image.format=PNG_FORMAT_RGBA;
    assert(png_image_write_to_file(&image,path,0,flipped.data(),0,NULL));
    printf("PASS real network graphical frame %s dimension=%d varied_pixels=%zu\n",path,app->level->dimension->id,distinct);
}
int main(int argc,char** argv) {
    setbuf(stdout,NULL);assert(argc==2);HostProcess host(argv[1]);
    auto deadline=std::chrono::steady_clock::now()+std::chrono::seconds(15);
    while(access("host-ready",F_OK)!=0){std::this_thread::sleep_for(std::chrono::milliseconds(10));assert(std::chrono::steady_clock::now()<deadline);}
    assert(glfwInit());glfwWindowHint(GLFW_VISIBLE,GLFW_FALSE);
    glfwWindowHint(GLFW_CONTEXT_CREATION_API,GLFW_EGL_CONTEXT_API);glfwWindowHint(GLFW_CLIENT_API,GLFW_OPENGL_ES_API);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR,3);glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR,0);
    GLFWwindow* window=glfwCreateWindow(640,480,"Native LAN Nether acceptance",NULL,NULL);assert(window);glfwMakeContextCurrent(window);
    assert(TCPEGL3::initialize());glPatchDesktopCompat();
    AppPlatform_glfw platform;AppContext context{};context.platform=&platform;context.doRender=true;
    auto* app=new SceneApp();app->externalStoragePath=".";app->externalCacheStoragePath=".";
    static_cast<App*>(app)->init(context);app->setSize(640,480);app->user->name="LANSceneTest";app->options.difficulty=0;app->options.sound=1;
    app->locateMultiplayer();PingedCompatibleServer target;target.address=RakNet::SystemAddress("127.0.0.1",29174);target.name="Nether LAN fixture";target.isSpecial=false;
    assert(app->joinMultiplayer(target));
    auto frame=[&]{app->pause=false;app->update();glfwSwapBuffers(window);glfwPollEvents();std::this_thread::sleep_for(std::chrono::milliseconds(5));};
    auto waitDimension=[&](int dimension){
        auto end=std::chrono::steady_clock::now()+std::chrono::seconds(90);
        for(;;) {
            frame();
            if(app->level&&app->isLevelGenerated()&&app->level->dimension->id==dimension&&app->player&&app->player->nativeInventoryReady) {
                auto* handler=dynamic_cast<ClientSideNetworkHandler*>(app->netCallback);assert(handler);
                const int x=int(std::floor(app->player->x/16)),z=int(std::floor(app->player->z/16));
                bool ready=true;for(int dx=-1;dx<=1;++dx)for(int dz=-1;dz<=1;++dz)ready=ready&&handler->isChunkLoaded(x+dx,z+dz);
                if(ready)break;
            }
            assert(std::chrono::steady_clock::now()<end);
        }
        app->setScreen(NULL);for(int i=0;i<20;++i)frame();
        assert(app->level->isClientSide&&!app->level->isJavaServerLevel());
        assert(app->player->dimension==dimension&&app->player->level==app->level&&!app->player->removed);
        assert(app->level->getEntity(app->player->entityId)==app->player);
    };
    waitDimension(0);capture(app,"lan-overworld.png");
    LocalPlayer* player=app->player;const int entityId=player->entityId;
    std::ofstream("request-nether")<<"transfer\n";
    waitDimension(-1);assert(app->player==player&&player->entityId==entityId);capture(app,"lan-nether.png");
    std::ofstream("request-lighting")<<"actual snapshot proof\n";
    auto lightingEnd=std::chrono::steady_clock::now()+std::chrono::seconds(30);
    for(;;){frame();bool halo=true;auto* handler=dynamic_cast<ClientSideNetworkHandler*>(app->netCallback);assert(handler);
        for(int cx=2;cx<=5;++cx)for(int cz=2;cz<=5;++cz)halo=halo&&handler->isChunkLoaded(cx,cz);
        if(halo&&app->level->getTile(63,110,64)==89&&app->level->getTile(65,110,64)==1&&app->level->getData(65,110,64)==5)break;
        assert(std::chrono::steady_clock::now()<lightingEnd);}
    while(app->level->updateLights()){}
    assert(app->level->getBrightness(LightLayer::Block,63,110,64)==15);
    assert(app->level->getBrightness(LightLayer::Block,64,110,64)==14);
    puts("PASS real framed native chunk snapshots initialize emitter and cross-chunk client light arrays; no local terrain generation");
    assert(!app->overworldLevel&&!app->netherLevel);
    std::ofstream("request-overworld")<<"transfer\n";
    waitDimension(0);assert(app->player==player&&player->entityId==entityId);capture(app,"lan-overworld-return.png");
    app->leaveGame();host.finish();delete app;glfwDestroyWindow(window);glfwTerminate();
    puts("PASS real server process -> stock native login/client handler -> same LocalPlayer across both dimension replacements -> received terrain/rendering -> return -> disconnect/teardown");
}
