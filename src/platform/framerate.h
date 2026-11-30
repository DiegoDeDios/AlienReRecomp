#pragma once
#include <stdbool.h>
#include <stdint.h>

typedef struct FrameRateMeter {
    uint64_t start_ns,flips;
    double fps;
    bool started;
} FrameRateMeter;

/* Measure actual presented game frames against host time. The emulated
 * vblank clock can keep running at 60 Hz even when the host misses frames. */
static inline bool framerate_sample(FrameRateMeter *m,uint64_t now,uint64_t flips) {
    if(!m->started || now<m->start_ns || flips<m->flips) {
        *m=(FrameRateMeter){.start_ns=now,.flips=flips,.started=true};return false;
    }
    uint64_t elapsed=now-m->start_ns;
    if(elapsed<500000000)return false;
    m->fps=(double)(flips-m->flips)*1e9/(double)elapsed;
    m->start_ns=now;m->flips=flips;return true;
}
