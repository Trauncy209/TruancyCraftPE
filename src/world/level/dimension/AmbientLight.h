#ifndef TCPE_AMBIENT_LIGHT_H
#define TCPE_AMBIENT_LIGHT_H
#include <algorithm>
// Global client ambient-light display adjustment. Slider range 0..1 with 0.5
// neutral (current behavior). Applied to terrain display brightness in EVERY
// dimension (Overworld and Nether). Never touches raw gameplay light, spawn
// rules, AI or the dedicated server; client rendering only.
namespace AmbientLight {
inline float& value(){ static float v = 0.5f; return v; }
inline void set(float f){ value() = std::max(0.f, std::min(1.f, f)); }
// 0 -> -0.3, 0.5 -> 0 (unchanged), 1 -> +0.3
inline float adjust(){ return (value() - 0.5f) * 0.6f; }
}
#endif
