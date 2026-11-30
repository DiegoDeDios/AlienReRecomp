/* Fixed-size effect pools. Preserve the game's first-free order and priority
 * eviction cursor, but scan the occupancy bitmap a word at a time. Pool data
 * and the original allocator code are loaded from the player's disc. */
#include "effect_pool.h"
#include "pgxp.h"
static void reg(CPU*c,int i,uint32_t v) {
    if(g_pgxp)transform_commit(0,UINT32_MAX,i,v);
    c->r[i]=v;
}
bool effect_pool_allocate(CPU*c,bool small) {
    uint32_t entry=small?0x14fd8:0x14ed8;
    if(mem_r32(entry)!=0x00042400u || mem_r32(entry+4)!=0x00042403u ||
       mem_r32(small?0x150d8:0x14fd0)!=0x03e00008u)return false;
    unsigned count=small?128:256,stride=small?64:140;
    uint32_t flags=small?0xb1c38:0xa9018,base=small?0xb1c48:0xa9038;
    uint32_t priority=(uint32_t)(int32_t)(int16_t)c->r[4];
    unsigned index=count;
    for(unsigned word=0;word<count/32;word++) {
        uint32_t free=~mem_r32(flags+4*word);
        if(free) {index=32*word+(unsigned)__builtin_ctz(free);break;}
    }
    reg(c,4,priority);
    if(index<count) {
        uint32_t address=base+stride*index,slot=flags+4*(index/32);
        uint32_t used=mem_r32(slot),mask=1u<<(index%32);
        reg(c,2,address);reg(c,3,used|mask);reg(c,5,index%32);
        reg(c,6,used);reg(c,7,slot);reg(c,8,address);reg(c,9,index+1);
        reg(c,10,1);reg(c,11,flags);if(small)reg(c,12,128);
        mem_w32(slot,used|mask);
        if(small) {
            mem_w16(address+38,0);mem_w16(address+40,priority);
            mem_w16(address+22,128);mem_w16(address+30,1);c->pc=0x8001503c;
        } else {
            mem_w8(address+79,0);mem_w16(address+112,priority);c->pc=0x80014f30;
        }
        return true;
    }
    /* A full pool uses the native rotating priority policy. Do not drop an
     * effect or overwrite a higher-priority entry to make the frame cheaper. */
    uint32_t cursor=c->r[28]+(small?16680:16676),next=0,address=0;
    unsigned attempts=0;bool found=false;
    for(;attempts<count;) {
        next=mem_r32(cursor)+1;index=next&(count-1);address=base+stride*index;
        mem_w32(cursor,index);attempts++;
        if((int32_t)priority>=(int16_t)mem_r16(address+(small?40:112))) {found=true;break;}
    }
    reg(c,8,next);reg(c,9,attempts);
    if(small) {
        reg(c,5,base);reg(c,6,address);reg(c,7,index);
        reg(c,10,1);reg(c,11,128);reg(c,12,flags);
    } else {
        reg(c,5,31);reg(c,6,index);reg(c,7,address);
        reg(c,10,base);reg(c,11,flags);reg(c,12,1);
    }
    if(!found) {
        reg(c,2,0);reg(c,3,1);c->pc=small?0x800150dc:0x80014fd4;return true;
    }
    uint32_t slot=flags+4*(index/32),mask=1u<<(index%32);
    reg(c,2,address);reg(c,3,slot);reg(c,5,mask);
    reg(c,4,mem_r32(slot)|mask);mem_w32(slot,c->r[4]);
    if(small) {
        mem_w16(address+38,0);mem_w16(address+40,priority);
        mem_w16(address+22,128);mem_w16(address+30,1);c->pc=0x800150c8;
    } else {
        mem_w8(address+79,0);mem_w16(address+112,priority);c->pc=0x80014fc0;
    }
    return true;
}
