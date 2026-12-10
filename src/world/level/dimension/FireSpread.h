#ifndef TCPE_WORLD_FIRE_SPREAD_H
#define TCPE_WORLD_FIRE_SPREAD_H
// Global fire-spread toggle — 4jcraft eGameHostOption_FireSpreads parity.
// Set by the client Options screen (Game category); read by FireTile in the
// world layer so single-player native fire obeys the toggle. Default ON
// (vanilla behavior). When OFF, fire still ages, burns out and is rained out,
// but never ignites new cells: the neighborhood spread loop is skipped and
// checkBurnOut consumes burning blocks instead of setting them alight.
namespace FireSpread {
inline bool& value(){ static bool v = true; return v; }
inline void set(bool b){ value() = b; }
inline bool enabled(){ return value(); }
}
#endif