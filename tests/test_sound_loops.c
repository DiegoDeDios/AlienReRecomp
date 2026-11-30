#include "sound_loops.h"
#include "psx.h"
#include <stdio.h>
#include <stdlib.h>
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>

static const uint32_t manager=0x4000,base=0x5000,asset=0x8000;
static void init(void) {
    memset(g_ram,0,sizeof g_ram);
    mem_w32(manager+8,0x28e6c);mem_w32(manager+64,base);mem_w32(manager+68,6);
    mem_w32(asset,0x100);mem_w16(asset+10,420);mem_w32(asset+16,0x40000);
    for(unsigned i=0;i<6;i++) {
        uint32_t p=base+124*i;mem_w32(p+20,0x80000);mem_w32(p+24,asset);
        mem_w32(p+40,2);mem_w32(p+52,12000);mem_w32(p+56,30000);
        mem_w32(p+60,24000);mem_w32(p+64,384);mem_w32(p+68,768);
        mem_w32(p+72,321);mem_w32(p+76,128+i);mem_w32(p+80,100+i);
        mem_w16(p+92,127);mem_w16(p+94,1018);
    }
}
int main(void) {
    uint8_t stale[96];init();
    static uint8_t before[sizeof g_ram];memcpy(before,g_ram,sizeof before);
    assert(sound_loop_duplicates(manager,stale)==5);
    for(unsigned i=0;i<5;i++)assert(stale[i]==i);
    assert(!memcmp(before,g_ram,sizeof before));
    /* Distinct positions, actor ownership, pitch, volume, cue flags and
     * sample identity must not suppress another voice. */
    const unsigned offsets[]={52,56,60,64,68,72,92,94,24};
    for(unsigned k=0;k<sizeof offsets/sizeof offsets[0];k++) {
        init();unsigned off=offsets[k];uint32_t p=base+5*124;
        if(off==24) {
            memcpy(g_ram+asset+32,g_ram+asset,20);mem_w32(p+off,asset+32);
        } else if(off==94 || off==92)mem_w16(p+off,mem_r16(p+off)+1);
        else mem_w32(p+off,mem_r32(p+off)+1);
        assert(sound_loop_duplicates(manager,stale)==4);
        for(unsigned i=0;i<4;i++)assert(stale[i]==i);
    }
    init();mem_w16(asset+10,0);assert(!sound_loop_duplicates(manager,stale));
    /* A newer actor-owned activation retires its orphaned position copies,
     * while every owned source remains untouched, even at equal positions. */
    init();mem_w32(base+5*124+48,0x9000);
    assert(sound_loop_duplicates(manager,stale)==5);
    for(unsigned i=0;i<6;i++)mem_w32(base+124*i+48,0x9000+i*128);
    assert(!sound_loop_duplicates(manager,stale));
    init();mem_w32(base+5*124+40,3);
    assert(sound_loop_duplicates(manager,stale)==4);
    init();for(unsigned i=0;i<6;i++)mem_w32(base+124*i+80,100);
    assert(!sound_loop_duplicates(manager,stale));
    init();for(unsigned i=0;i<6;i++)mem_w32(base+124*i+80,UINT32_MAX-2+i);
    assert(sound_loop_duplicates(manager,stale)==5);assert(stale[4]==4);
    init();mem_w32(manager+68,97);assert(!sound_loop_duplicates(manager,stale));
    init();mem_w32(manager+64,0x1ffff0);assert(!sound_loop_duplicates(manager,stale));
    init();mem_w32(manager+8,0x2a09c);assert(!sound_loop_duplicates(manager,stale));
    init();mem_w32(asset+16,0x7fff0);assert(!sound_loop_duplicates(manager,stale));
    puts("Spatial loops: stale activations only; independent emitters, one-shots, simultaneous layers, wrap and bounds passed.");
    return 0;
}
