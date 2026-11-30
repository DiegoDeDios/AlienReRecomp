#include "hud.h"
#include "psx.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
uint64_t g_gpu_flip_counter;
void reference_hud_reset(void);
void reference_hud_tag_range(uint32_t,uint32_t,bool,float,float);
bool reference_hud_owned(uint32_t,const uint32_t*,int,HudTag*);
int main(void){uint32_t words[3]={0x40ffffff,0x006f00bb,0x006f00bd};
for(int phase=0;phase<4;phase++) {
    for(unsigned i=0;i<8192;i++) {
        uint32_t p=0x4000+16*i+(phase&1?4:0);
        mem_w32(p,3u<<24);for(int j=0;j<3;j++)mem_w32(p+4+4*j,words[j]);
        g_gpu_flip_counter=phase*10+(i&1);
        hud_tag_range(p,p+16,false,0,0);reference_hud_tag_range(p,p+16,false,0,0);
    }
    for(unsigned i=0;i<20000;i++) {
        uint32_t p=0x4004+(rand()%200000);HudTag a={0},b={0};
        bool x=hud_owned(p,words,3,&a),y=reference_hud_owned(p,words,3,&b);
        assert(x==y && (!x || (a.kind==b.kind && a.x==b.x && a.y==b.y)));
    }
}
hud_reset();reference_hud_reset();HudTag a;assert(!hud_owned(0x4004,words,3,&a));
puts("HUD index: 80000 differential lookups across saturation, expiry, reuse, unaligned addresses and reset passed.");}
