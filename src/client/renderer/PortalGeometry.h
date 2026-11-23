#ifndef TCPE_PORTAL_GEOMETRY_H
#define TCPE_PORTAL_GEOMETRY_H
// Opposite windings make the plane visible with ordinary chunk backface culling.
// Normal is Z for an X-spanning frame, X for a Z-spanning frame.
struct PortalVertex { float x, y, z, u, v; };
inline void portalVertices(bool alongX, float x, float y, float z, PortalVertex (&out)[8]) {
    const float u0 = 224.f/256.f, u1 = 239.99f/256.f;
    const float v0 = 0, v1 = 15.99f/256.f;
    PortalVertex front[4] = {
        {x, y, z+.5f, u0, v1}, {x+1, y, z+.5f, u1, v1},
        {x+1, y+1, z+.5f, u1, v0}, {x, y+1, z+.5f, u0, v0}
    };
    for (int i=0;i<4;++i) {
        if (!alongX) { float span=front[i].x-x; front[i].x=x+.5f; front[i].z=z+span; }
        out[i]=front[i]; out[7-i]=front[i];
    }
}
#endif
