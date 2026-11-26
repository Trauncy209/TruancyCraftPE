#pragma once
#include <deque>
// Population-only 4J LiquidTileDynamic lava specialization. No global Tile or
// Random layout change. World supplies REAL material, metadata, callbacks and
// tick-neighborhood semantics. Instaticks are FIFO, including reentrant calls.
namespace ReferenceNether {
template<class World> class FiniteLava {
public:
    struct Draw {
        void* state;
        int (*bounded)(void*,int);
        int nextInt(int n) { return bounded(state,n); }
        template<class R> static int call(void* p,int n) { return static_cast<R*>(p)->nextInt(n); }
        template<class R> static Draw from(R* r) { Draw d={r,&call<R>}; return d; }
    };
private:
    struct Task { int x,y,z; Draw random; };
    World& w;
    std::deque<Task> pending;
    bool draining;
    int maxCount;
    int depth(int x,int y,int z) { return w.isLava(x,y,z)?w.getData(x,y,z):-1; }
    int highest(int x,int y,int z,int current) {
        int d=depth(x,y,z); if(d<0) return current;
        if(d==0) ++maxCount; if(d>=8) d=0;
        return current<0 || d<current ? d:current;
    }
    bool blocking(int x,int y,int z) {
        int t=w.getTile(x,y,z);
        if(t==64 || t==71 || t==63 || t==65 || t==83) return true;
        if(t==0) return false;
        return w.isPortal(x,y,z) || w.blocksMotion(x,y,z);
    }
    bool canSpread(int x,int y,int z) {
        if(!w.inHorizontalBounds(x,z)) return false;
        if(w.isLava(x,y,z)) return false;
        return !blocking(x,y,z);
    }
    int slope(int x,int y,int z,int pass,int from) {
        int lowest=1000;
        for(int d=0;d<4;++d) {
            if((d==0&&from==1)||(d==1&&from==0)||(d==2&&from==3)||(d==3&&from==2)) continue;
            int xx=x+(d==0?-1:(d==1?1:0)),zz=z+(d==2?-1:(d==3?1:0));
            if(blocking(xx,y,zz)) continue;
            if(w.isLava(xx,y,zz)&&w.getData(xx,y,zz)==0) continue;
            if(blocking(xx,y-1,zz)) { if(pass<4) {int v=slope(xx,y,zz,pass+1,d);if(v<lowest)lowest=v;} }
            else return pass;
        }
        return lowest;
    }
    void spread(int x,int y,int z,int d) {
        if(!canSpread(x,y,z)) return;
        if(w.getTile(x,y,z)>0) w.fizz(x,y,z);
        w.setTileAndData(x,y,z,10,d);
    }
    void makeStatic(int x,int y,int z) {
        int d=w.getData(x,y,z);
        w.setTileAndDataNoUpdate(x,y,z,11,d);
        w.setTilesDirty(x,y,z,x,y,z);
    }
    void mainTick(int x,int y,int z,Draw random) {
        int d=depth(x,y,z),dropOff=w.ultraWarm()?1:2;
        bool becomeStatic=true;
        if(d>0) {
            int h=-100;maxCount=0;
            h=highest(x-1,y,z,h);h=highest(x+1,y,z,h);h=highest(x,y,z-1,h);h=highest(x,y,z+1,h);
            int nd=h+dropOff;if(nd>=8 || h<0) nd=-1;
            if(depth(x,y+1,z)>=0) {int above=depth(x,y+1,z);nd=above>=8?above:above+8;}
            if(d<8 && nd<8 && nd>d && random.nextInt(4)!=0) {nd=d;becomeStatic=false;}
            if(nd==d) {if(becomeStatic)makeStatic(x,y,z);}
            else {
                d=nd;
                if(d<0)w.setTile(x,y,z,0);
                else {w.setData(x,y,z,d);w.scheduleLava(x,y,z);w.updateNeighborsAt(x,y,z,10);}
            }
        } else makeStatic(x,y,z);
        if(canSpread(x,y-1,z)) {
            if(w.isWater(x,y-1,z)) {w.setTile(x,y-1,z,1);w.fizz(x,y-1,z);return;}
            spread(x,y-1,z,d>=8?d:d+8);
        } else if(d>=0 && (d==0 || blocking(x,y-1,z))) {
            int dist[4],low=1000;
            for(int q=0;q<4;++q) {
                dist[q]=1000;
                int xx=x+(q==0?-1:(q==1?1:0)),zz=z+(q==2?-1:(q==3?1:0));
                if(!blocking(xx,y,zz) && !(w.isLava(xx,y,zz)&&w.getData(xx,y,zz)==0))
                    dist[q]=blocking(xx,y-1,zz)?slope(xx,y,zz,1,q):0;
                if(dist[q]<low)low=dist[q];
            }
            int n=d>=8?1:d+dropOff;if(n>=8)return;
            // Keep this local mask across callbacks, as reference getSpread's
            // result is evaluated before trySpreadTo's reentrant tick enqueue.
            if(dist[0]==low)spread(x-1,y,z,n);
            if(dist[1]==low)spread(x+1,y,z,n);
            if(dist[2]==low)spread(x,y,z-1,n);
            if(dist[3]==low)spread(x,y,z+1,n);
        }
    }
public:
    explicit FiniteLava(World& world):w(world),draining(false),maxCount(0) {}
    void tick(int x,int y,int z,Draw random) {
        pending.push_back(Task{x,y,z,random});
        if(draining)return;
        draining=true;
        try {while(!pending.empty()) {Task t=pending.front();pending.pop_front();mainTick(t.x,t.y,t.z,t.random);} }
        catch(...) {pending.clear();draining=false;throw;}
        draining=false;
    }
};
}
