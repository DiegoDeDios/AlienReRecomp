#include "framerate.h"
#include <stdio.h>
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
int main(void) {
    FrameRateMeter m={0};
    assert(!framerate_sample(&m,1000000000,500));
    assert(!framerate_sample(&m,1499999999,529));
    assert(framerate_sample(&m,1500000000,530));assert(m.fps==60);
    /* Same native 30-frame increment over a slow host second is 30 FPS. */
    assert(framerate_sample(&m,2500000000,560));assert(m.fps==30);
    assert(!framerate_sample(&m,2600000000,100)); /* quickload rewinds flips */
    assert(framerate_sample(&m,3100000000,125));assert(m.fps==50);
    m=(FrameRateMeter){0}; /* overlay pause/resume starts a fresh interval */
    assert(!framerate_sample(&m,20000000000,125));
    assert(framerate_sample(&m,20500000000,155));assert(m.fps==60);
    puts("Framerate: host pacing, counter rewind and pause/reset passed.");return 0;
}
