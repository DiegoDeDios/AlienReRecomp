#include "sound_loops.h"
#include "psx.h"

static bool range(uint32_t p, unsigned n) {
    return p >= 4 && !(p&3) && p < sizeof g_ram && n <= sizeof g_ram-p;
}

static bool spatial_loop(uint32_t p) {
    uint32_t asset=mem_r32(p+24)&0x1fffffff;
    if(mem_r32(p+20)!=0x80000 || mem_r32(p+40)>=3 ||
       !range(asset,20))return false;
    unsigned bytes=mem_r32(asset),loop_samples=mem_r16(asset+10);
    uint32_t address=mem_r32(asset+16);
    /* The native worker uses a nonzero loop span to distinguish continuous
     * samples from one-shots. Validate the retail sample descriptor as well. */
    return bytes>=16 && !(bytes&15) && bytes<=0x80000 &&
        address<=0x80000-bytes && loop_samples &&
        loop_samples<=(bytes/16)*28;
}

unsigned sound_loop_duplicates(uint32_t manager,uint8_t indices[96]) {
    manager&=0x1fffffff;
    if(!range(manager,96) ||
       (mem_r32(manager+8)&0x1fffffff)!=0x28e6c)return 0;
    uint32_t base=mem_r32(manager+64)&0x1fffffff;
    unsigned count=mem_r32(manager+68),used=0;
    if(!count || count>96 || !range(base,count*124))return 0;
    for(unsigned i=0;i<count;i++) {
        uint32_t a=base+i*124;
        /* Only orphaned position copies can be retired. Keep actor-owned
         * sources independent, including two actors at the same position. */
        if(mem_r32(a+48) || !spatial_loop(a))continue;
        for(unsigned j=0;j<count;j++) {
            if(i==j)continue;
            uint32_t b=base+j*124;
            if(!spatial_loop(b) || mem_r32(a+24)!=mem_r32(b+24) ||
               memcmp(g_ram+a+52,g_ram+b+52,24) ||
               mem_r32(a+92)!=mem_r32(b+92))continue;
            /* +76 is a cached listener distance, not emitter identity.
             * +92/+94 are the native gain and pitch. The newer activation
             * can be the current live emitter, without retiring that owner. */
            /* Retain the newest activation. Equal-time layers are authored
             * simultaneous events, not an older activation left resident. */
            if((int32_t)(mem_r32(b+80)-mem_r32(a+80))>0) {
                indices[used++]=(uint8_t)i;break;
            }
        }
    }
    return used;
}
