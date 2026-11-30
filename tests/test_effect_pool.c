#include "effect_pool.h"
#include "pgxp.h"
#include <stdio.h>
#define CHECK(x) do{if(!(x)){fprintf(stderr,"line %d case %d pool %d: %s\n",__LINE__,test,small,#x);return 1;}}while(0)
static uint8_t expected_ram[0x200000];
static void put(uint32_t a,uint32_t v,int n){memcpy(expected_ram+(a&0x1fffff),&v,n);}
int main(void) {
    int test=0,small=0;g_pgxp=true;
    for(small=0;small<2;small++)for(test=0;test<80;test++) {
        CPU c={0};g_cpu=&c;pgxp_reset();memset(g_ram,0x5a,sizeof g_ram);
        for(int i=1;i<32;i++)c.r[i]=0x12345600+i;
        c.r[28]=0x80030000;c.cycles=123456;c.next_event=987654;
        uint32_t entry=small?0x14fd8:0x14ed8;
        mem_w32(entry,0x00042400);mem_w32(entry+4,0x00042403);
        mem_w32(small?0x150d8:0x14fd0,0x03e00008);
        unsigned count=small?128:256,stride=small?64:140;
        uint32_t flags=small?0xb1c38:0xa9018,base=small?0xb1c48:0xa9038;
        uint32_t cursor=c.r[28]+(small?16680:16676);
        int priority=test%5-2;c.r[4]=0x98760000u|(uint16_t)priority;
        for(unsigned i=0;i<count/32;i++)mem_w32(flags+4*i,~0u);
        unsigned hole=(test*31u)%(count+1);
        if(test<40 && hole<count)mem_w32(flags+4*(hole/32),~(1u<<(hole%32)));
        for(unsigned i=0;i<count;i++)mem_w16(base+i*stride+(small?40:112),test<60?3:((i*17+test)%7-3));
        unsigned previous=test==79?~0u:(test*97u);mem_w32(cursor,previous);
        unsigned index=count,steps=0,at=previous;
        /* Independent linear policy oracle, including word boundaries and a
         * full pool whose priorities prevent every replacement. */
        for(unsigned i=0;i<count;i++)if(!(mem_r32(flags+4*(i/32))&(1u<<(i%32)))) {index=i;break;}
        bool full=index==count;
        if(full)for(;steps<count;) {
            at=(at+1)&(count-1);steps++;
            if(priority>=(int16_t)mem_r16(base+stride*at+(small?40:112))) {index=at;break;}
        }
        memcpy(expected_ram,g_ram,sizeof g_ram);CPU before=c;
        if(full)put(cursor,at,4);
        if(index<count) {
            uint32_t address=base+stride*index,slot=flags+4*(index/32);
            put(slot,mem_r32(slot)|(1u<<(index%32)),4);
            if(small) {put(address+38,0,2);put(address+40,(uint16_t)priority,2);put(address+22,128,2);put(address+30,1,2);}
            else {put(address+79,0,1);put(address+112,(uint16_t)priority,2);}
        }
        CHECK(effect_pool_allocate(&c,small));
        CHECK(c.r[2]==(index<count?base+stride*index:0));
        CHECK(c.r[9]==(full?steps:index+1));
        CHECK(!memcmp(expected_ram,g_ram,sizeof g_ram));
        for(int i=13;i<32;i++)CHECK(c.r[i]==before.r[i]);
        CHECK(c.cycles==before.cycles && c.next_event==before.next_event);
        CHECK(!memcmp(&c.gte,&before.gte,sizeof c.gte));
        if(!full && !small)CHECK(c.r[12]==before.r[12]);
        /* Unknown code is rejected without consuming a slot or changing CPU. */
        mem_w32(entry,0);before=c;CHECK(!effect_pool_allocate(&c,small));CHECK(!memcmp(&c,&before,sizeof c));
    }
    puts("Effect pools: first-free order, priority replacement/refusal, cursor wrap, bounded writes and unknown-code fallback passed.");return 0;
}
