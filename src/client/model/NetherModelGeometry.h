#pragma once
#include <cstdint>
// Model geometry must use the pinned 4j Random stream, not TCPE's world RNG.
// Unsigned arithmetic preserves Java's 48-bit wrap without signed overflow.
namespace NetherModelGeometry {
class Random {
    std::uint64_t seed;
public:
    explicit Random(std::uint64_t value): seed((value ^ 0x5deece66dULL) & ((1ULL<<48)-1)) {}
    int nextInt(int bound) {
        auto next31 = [&]() {
            seed=(seed*0x5deece66dULL+11)&((1ULL<<48)-1);
            return static_cast<std::uint32_t>(seed>>17);
        };
        if ((bound & -bound)==bound) return (std::uint64_t(next31())*bound)>>31;
        std::uint32_t bits, value;
        do { bits=next31(); value=bits%bound; }
        while (bits-value+std::uint32_t(bound-1) >= (1U<<31));
        return value;
    }
};
}
