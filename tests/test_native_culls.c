#include "guest_geometry.h"
#include "pgxp.h"
#include <assert.h>
#include <stdio.h>
int main(void){CPU c={0};g_cpu=&c;g_pgxp=true;
    _Static_assert(sizeof(CPU)==552 && offsetof(CPU,gte)==292,"legacy CPU layout");
    const uint32_t raw[3]={0};pgxp_reset();
    pgxp_gte_push(0,0,100,0,true);pgxp_gte_push(20,0,100,0,true);pgxp_gte_push(0,20,100,0,true);
    assert(pgxp_nclip(0,raw)==1);
    gte_command(&c,6);assert(c.gte.data[24]==1);
    g_pgxp=false;gte_command(&c,6);assert(c.gte.data[24]==0);g_pgxp=true;
    c.r[3]=0x2000;c.r[14]=0;
    for(int i=0;i<4;i++){mem_w32(0x2008+12*i,32+i);pgxp_gte_push(640,1280,32,32+i,true);pgxp_swc2(0x2008+12*i,14);}
    assert(guest_geometry_instruction(&c,0xa616c,0x14200042)==0 && c.r[14]==64);
    assert(guest_geometry_instruction(&c,0xa616c,0x14200043)==0);
    mem_w32(0x202c,0);assert(guest_geometry_instruction(&c,0xa616c,0x14200042)==0x14200042);
    g_pgxp=false;assert(guest_geometry_instruction(&c,0xa616c,0x14200042)==0x14200042);
    puts("Native culls: subpixel winding, guarded packet recovery, stale fallback and legacy CPU layout passed.");return 0;}
