#include "guest_geometry.h"
#include "pgxp.h"
#include <stdio.h>
#define CHECK(x) do{if(!(x))return __LINE__;}while(0)
static void billboard(CPU *c,int fault) {
    pgxp_reset();c->r[5]=0x80007000u;
    const uint32_t raw[3]={0x005700b8u,0x005700bdu,0x005e00b8u};
    for(int i=0;i<3;i++) {
        PgxpVtx v={.x=(i==1?189.375:184.375)*11475,
          .y=(i==2?94.25:87.25)*11475,.w=11475,.raw=raw[i],.valid=true,.space=1};
        if(fault==1 && i==2)v.w+=1;
        if(fault==2 && i==2)v.space=2;
        if(fault==3 && i==2)v.valid=false;
        if(fault==4 && i==1)v.y+=1;
        if(fault==5 && i==2)v.x+=1;
        if(fault==6)v.w=-1;
        uint32_t a=0x7008+8u*i;mem_w32(a,raw[i]);pgxp_gte_set(14,&v);pgxp_swc2(a,14);
    }
    if(fault==7)mem_w32(0x7018,raw[2]^1);
    c->r[8]=189;c->r[9]=94u<<16;
    if(fault==8)c->r[8]=190;
}
static bool corner_stored(CPU *c) {
    c->r[8]|=c->r[9];mem_w32(0x7020,c->r[8]);pgxp_sw(0x7020,8);
    PgxpVtx v;return pgxp_lookup(0x7020,c->r[8],&v) && v.w==11475 &&
      v.x==189.375*11475 && v.y==94.25*11475 && v.space==1;
}
int main(void) {
    CPU cpu={0};g_cpu=&cpu;g_pgxp=true;
    /* Execute the actual mask/join/store boundary with subpixel corners.
     * The old renderer got mask 0111: the second triangle then bypassed Z. */
    for(int fault=0;fault<=8;fault++) {
        billboard(&cpu,fault);
        CHECK(guest_geometry_instruction(&cpu,0xA4B7C,0x01094025)==0x01094025);
        CHECK(corner_stored(&cpu)==(fault==0 || fault==4 || fault==5));
    }
    billboard(&cpu,0);guest_geometry_instruction(&cpu,0xA4B78,0x01094025);CHECK(!corner_stored(&cpu));
    billboard(&cpu,0);guest_geometry_instruction(&cpu,0xA4B7C,0x01094024);CHECK(!corner_stored(&cpu));
    billboard(&cpu,0);g_pgxp=false;guest_geometry_instruction(&cpu,0xA4B7C,0x01094025);g_pgxp=true;CHECK(!corner_stored(&cpu));
    billboard(&cpu,0);cpu.r[5]=0x801ffff0;guest_geometry_instruction(&cpu,0xA4B7C,0x01094025);CHECK(!corner_stored(&cpu));
puts("Billboard corner: precise component join, stale/mixed/nonrectangular/depth and opcode guards passed.");return 0;}
