#pragma once
#include <stdint.h>
#include <cassert>
namespace ReferenceNether {
// Java signed results with explicitly modulo arithmetic (no C++ signed overflow).
class Random {
    uint64_t seed;
public:
    explicit Random(int64_t s=0) { setSeed(s); }
    void setSeed(int64_t s) { seed=(uint64_t(s)^UINT64_C(0x5deece66d))&((UINT64_C(1)<<48)-1); }
    int32_t next(int bits) { seed=(seed*UINT64_C(0x5deece66d)+11)&((UINT64_C(1)<<48)-1); return int32_t(uint32_t(seed>>(48-bits))); }
    int32_t nextInt() { return next(32); }
    int nextInt(int n) {
        assert(n>0);
        if((n&-n)==n) return int((int64_t(next(31))*n)>>31);
        int bits,val;
        do { bits=next(31); val=bits%n; } while(uint32_t(bits-val)+uint32_t(n-1)>=UINT32_C(0x80000000));
        return val;
    }
    double nextDouble() { int64_t hi=next(26); int lo=next(27); return ((hi<<27)+lo)/double(UINT64_C(1)<<53); }
    float nextFloat() { return next(24)/float(1<<24); }
    int64_t nextLong() { int32_t hi=next(32),lo=next(32); return int64_t((uint64_t(uint32_t(hi))<<32)+uint64_t(int64_t(lo))); }
    bool nextBoolean() { return next(1)!=0; }
};
}
