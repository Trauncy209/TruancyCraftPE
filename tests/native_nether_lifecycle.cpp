#include "native_nether_lifecycle_fixture.h"
int main() {
    initNativeFixture(); NativeIdleInput input;
    char path[]="/tmp/tcpe-lifecycle-XXXXXX"; assert(mkdtemp(path));
    auto* app=new NinecraftApp(); auto* p=openNativeFixture(app,path,&input,false);
    auto* over=app->level; Vec3 source;
    assert(PortalForcer::prepare(over,64.5f,64.f,64.5f,source));
    app->attachNativeDimension(over,source.x,source.y,source.z);
    assertArrival(app); assertMembership(app);
    // Remote callers, native multiplayer, client snapshots and removed players
    // cannot switch the local singleton or mutate its owning world's lists.
    auto* remote=new Player(over,false);
    app->requestDimension(remote,-1); app->processPendingDimension(); assert(app->level==over);
    remote->moveTo(source.x,source.y,source.z,0,0); over->addEntity(remote);
    app->requestDimension(p,-1); app->processPendingDimension(); app->changeDimension(-1);
    assert(app->level==over&&!app->netherLevel);
    over->detachEntityForTransfer(remote); delete remote;
    over->isClientSide=true; app->changeDimension(-1); assert(app->level==over); over->isClientSide=false;
    p->removed=true; app->requestDimension(p,-1); app->processPendingDimension(); app->changeDimension(-1);
    assert(app->level==over); p->removed=false;
    assertMembership(app);
    app->changeDimension(-1); assert(app->level!=over);
    auto* hell=app->level;
    assert(dynamic_cast<ExternalFileLevelStorage*>(hell->getLevelStorage()));
    assertArrival(app); assertMembership(app);
    const Vec3 netherArrival(p->x,p->y,p->z);
    // Sustained contact cannot use the freshly arrived portal to bounce back.
    // Safe placement can choose either orientation/arrival side. Locate and
    // validate the actual complete frame, not an assumed +Z arrangement.
    auto completeFrame=[&](int x,int y,int z,int dx,int dz){
        for(int u=-1;u<=2;++u)for(int h=-1;h<=3;++h){
            const bool frame=u==-1||u==2||h==-1||h==3;
            if(hell->getTile(x+u*dx,y+h,z+u*dz)!=(frame?49:Tile::portalTile->id))return false;
        }return true;
    };
    int nx=-1,ny=-1,nz=-1;
    for(int x=Mth::floor(p->x)-3;x<=Mth::floor(p->x)+3;++x)
    for(int z=Mth::floor(p->z)-3;z<=Mth::floor(p->z)+3;++z)
    for(int y=Mth::floor(p->bb.y0)-1;y<=Mth::floor(p->bb.y0)+2;++y)
        if(completeFrame(x,y,z,1,0)||completeFrame(x,y,z,0,1)){nx=x;ny=y;nz=z;}
    assert(nx>=0&&hell->getTile(nx,ny,nz)==Tile::portalTile->id);
    p->moveTo(nx+.5f,float(ny),nz+.5f,0,0);
    for(int i=0;i<120;++i) {hell->tickEntities();app->processPendingDimension();assert(app->level==hell);}
    assert(p->changingDimensionDelay>0&&p->portalTime==0);
    // Walk away: occupancy clears and immunity counts down, then ordinary
    // contact queues transfer without modifying the list being iterated.
    p->moveTo(netherArrival.x,netherArrival.y-p->heightOffset,netherArrival.z,0,0);
    for(int i=0;i<81;++i){hell->tickEntities();app->processPendingDimension();}
    assert(!p->isInsidePortal&&p->changingDimensionDelay==0);
    p->moveTo(nx+.5f,float(ny),nz+.5f,0,0);
    for(int i=0;i<81&&app->level==hell;++i){hell->tickEntities();app->processPendingDimension();}
    assert(app->level==over); assertMembership(app); assertArrival(app);
    assert(std::abs(p->x-source.x)<3&&std::abs(p->z-source.z)<3);
    for(int i=0;i<8;++i) {
        app->changeDimension(-1); assert(app->level==hell); assertMembership(app); assertArrival(app);
        assert(std::abs(p->x-netherArrival.x)<3&&std::abs(p->z-netherArrival.z)<3);
        hell->tickEntities(); assertMembership(app);
        app->changeDimension(0); assert(app->level==over); assertMembership(app); assertArrival(app);
        over->tickEntities(); assertMembership(app);
    }
    Pos home(Mth::floor(source.x),Mth::floor(source.y)-1,Mth::floor(source.z));
    p->setRespawnPosition(home);
    app->changeDimension(-1);
    p->setRespawnPosition(Pos(200,100,200));
    assert(p->getRespawnPosition().x==home.x&&p->getRespawnPosition().z==home.z);
    assert(p->startSleepInBed(Mth::floor(p->x),Mth::floor(p->y),Mth::floor(p->z))==BedSleepingResult::NOT_POSSIBLE_HERE);
    p->health=0; p->removed=true;
    app->resetPlayer(p);
    assert(app->level==over&&p->health>0); assertMembership(app);
    app->saveNativeWorlds(); app->closeNativeWorlds();
    assert(!app->level&&!app->netherLevel&&!app->overworldLevel&&!app->player);
    // Reuse this same app for a second save: no cached dimension can bleed over.
    char second[]="/tmp/tcpe-lifecycle-second-XXXXXX";assert(mkdtemp(second));
    p=openNativeFixture(app,second,&input,false);
    assert(!app->netherLevel&&!app->overworldLevel);
    app->changeDimension(-1);assertMembership(app);
    app->closeNativeWorlds();app->closeNativeWorlds();delete app;
    puts("PASS actual LocalPlayer: queued entry, cooldown, 8 round trips, exact world/player/chunk ownership, safe portals, source reuse, Nether death respawn, two-save isolation, idempotent cleanup");
}
