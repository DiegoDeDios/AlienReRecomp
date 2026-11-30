#include "guest_geometry.h"
#include "pgxp.h"
#include <stdio.h>
#define CHECK(x) do{if(!(x))return __LINE__;}while(0)
int main(void){CPU cpu={0};g_cpu=&cpu;g_pgxp=true;
    /* FT4 effect packets use a3 and an 8-byte SXY stride, distinct from
     * the world's v1/12-byte GT4 layout. Test the actual cutoff transition,
     * eye-plane intersections and the fallbacks that must remain raw. */
    pgxp_reset();cpu.r[7]=0x80006000u;cpu.r[8]=0;g_pgxp_weapon=false;
    for(int i=0;i<4;i++) {
        uint32_t raw=0x00400020u+(uint32_t)i,a=0x6008+8u*i;
        double z=i&1?40:-20;mem_w32(a,raw);
        pgxp_gte_push((20+i*10)*z,40*z,z,raw,true);pgxp_swc2(a,14);
    }
    CHECK(guest_geometry_instruction(&cpu,0xA56B4,0x14200010)==0 && cpu.r[8]==64);
    cpu.r[8]=255;CHECK(guest_geometry_instruction(&cpu,0xA56B4,0x14200010)==0 && cpu.r[8]==255);
    cpu.r[8]=256;CHECK(guest_geometry_instruction(&cpu,0xA56B4,0x14200010)==0x14200010 && cpu.r[8]==256);
    cpu.r[8]=0;CHECK(guest_geometry_instruction(&cpu,0xA56B4,0x14200011)==0x14200011 && !cpu.r[8]);
    g_pgxp=false;CHECK(guest_geometry_instruction(&cpu,0xA56B4,0x14200010)==0x14200010 && !cpu.r[8]);g_pgxp=true;
    mem_w32(0x6020,0);CHECK(guest_geometry_instruction(&cpu,0xA56B4,0x14200010)==0x14200010 && !cpu.r[8]);
    for(int pass=0;pass<3;pass++) {
        pgxp_reset();g_pgxp_weapon=pass==1;
        for(int i=0;i<4;i++) {
            uint32_t a=0x6008+8u*i,raw=0x00400020u+(uint32_t)i;
            mem_w32(a,raw);double z=pass==0?-2:40;
            pgxp_gte_push(20*z,40*z,z,raw,!(pass==2 && i==3));pgxp_swc2(a,14);
        }
        CHECK(guest_geometry_instruction(&cpu,0xA56B4,0x14200010)==0x14200010 && !cpu.r[8]);
    }
    g_pgxp_weapon=false;cpu.r[7]=0x801ffff0;
    CHECK(guest_geometry_instruction(&cpu,0xA56B4,0x14200010)==0x14200010);
puts("Effect near recovery: cutoff boundary, eye intersections, stale/mixed/behind fallback and HUD reservation passed.");return 0;}
