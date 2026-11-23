#ifndef TCPE_PORTAL_PARTICLE_H
#define TCPE_PORTAL_PARTICLE_H
#include "Particle.h"
#include "../renderer/Tesselator.h"
class PortalParticle: public Particle {
    float startX,startY,startZ,originalSize;
public:
    PortalParticle(Level* level,float x,float y,float z,float vx,float vy,float vz):Particle(level,x,y,z,vx,vy,vz),startX(x),startY(y),startZ(z) {
        xd=vx;yd=vy;zd=vz;
        float brightness=sharedRandom.nextFloat()*.6f+.4f;
        rCol=brightness*.9f;gCol=brightness*.3f;bCol=brightness;
        originalSize=size=sharedRandom.nextFloat()*.2f+.5f;
        lifetime=40+sharedRandom.nextInt(10);noPhysics=true;tex=sharedRandom.nextInt(8);
    }
    void tick() override {
        xo=x;yo=y;zo=z;
        if(age++>=lifetime){remove();return;}
        float t=float(age)/lifetime, inv=1-t;
        x=startX+xd*inv;y=startY+yd*inv+(1-t*t*t*t);z=startZ+zd*inv;
    }
    void render(Tesselator& t,float a,float xa,float ya,float za,float xa2,float za2) override {
        float grow=1-(age+a)/lifetime;grow=1-grow*grow;size=originalSize*grow;
        Particle::render(t,a,xa,ya,za,xa2,za2);
    }
    float getBrightness(float) override {return 1.f;}
};
#endif
