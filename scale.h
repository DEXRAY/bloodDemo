#ifndef GENESIS_SCALE_H
#define GENESIS_SCALE_H
#include <stdint.h>

// Round the retained brightness down. Subtracting floor(c/8) left 1..7 forever.
static inline uint32_t fade_rgb(uint32_t c) {
    return (((c & 0xff00ffu)*7u >> 3) & 0xff00ffu)
         | (((c & 0x00ff00u)*7u >> 3) & 0x00ff00u);
}

// Map pixel centres, clamping taps at the two edges. Keep this table between frames.
typedef struct { int lo, hi; uint32_t weight; } Tap;
static void make_axis(Tap *out, int dest, int source) {
    for (int i=0; i<dest; ++i) {
        int pos=(int)(((int64_t)i*2+1)*source*128/dest)-128;
        if (pos<0) pos=0;
        int lo=pos>>8;
        out[i]=(Tap){lo,lo+1<source?lo+1:lo,(uint32_t)(pos&255)};
    }
}

// Interpolate red and blue in parallel without carrying between channels.
static inline uint32_t blend(uint32_t a, uint32_t b, uint32_t t) {
    const uint32_t rb=0xff00ff, g=0xff00;
    uint32_t v=((a&rb)*(256-t)+(b&rb)*t+0x800080)>>8;
    uint32_t w=((a&g)*(256-t)+(b&g)*t+0x8000)>>8;
    return (v&rb)|(w&g);
}
static void scale_row(uint32_t *dst, const uint32_t *top, const uint32_t *bottom,
                      const Tap *axis, int width, uint32_t ty) {
    for(int x=0;x<width;x++) {
        Tap t=axis[x];
        uint32_t u=blend(top[t.lo],top[t.hi],t.weight);
        uint32_t v=blend(bottom[t.lo],bottom[t.hi],t.weight);
        dst[x]=blend(u,v,ty);
    }
}
#endif
