#include "model_render.h"
#include "pgxp.h"
#include "guest_geometry.h"

#include <math.h>
#include <stdio.h>
#define CHECK(x) do {if(!(x)){fprintf(stderr,"line %d: %s\n",__LINE__,#x);return 1;}}while(0)
static uint32_t xy(int x,int y){return (uint16_t)x|((uint32_t)(uint16_t)y<<16);}
static void fixture(CPU*c,int z,uint32_t flags) {
    memset(c,0,sizeof *c);memset(g_scratch,0,sizeof g_scratch);g_cpu=c;pgxp_reset();
    c->r[4]=0x2000;c->r[5]=0x3000;c->r[6]=1;c->r[7]=0x34010203;c->cycles=123;
    for(int i=16;i<=20;i++)c->r[i]=0x12340000+i;c->r[27]=0x76543210;
    c->gte.ctrl[0]=c->gte.ctrl[2]=c->gte.ctrl[4]=4096;
    c->gte.ctrl[24]=256<<16;c->gte.ctrl[25]=120<<16;c->gte.ctrl[26]=256;c->gte.ctrl[29]=341;
    mem_w32(0xa5ae0,0x3c0f1f80);mem_w32(0xa5ae4,0x8dee0044);
    mem_w32(0xa5cf0,0x3c0f1f80);mem_w32(0xa5cf4,0x8dee0044);
    mem_w32(0xa5b6c,0x4a280030);mem_w32(0xa5d84,0x4a280030);
    mem_w32(0xa5c10,0x4af80416);mem_w32(0xa5e28,0x4af80416);
    mem_w32(0xa5cec,0xadee0044);mem_w32(0xa5f80,0xadee0044);
    mem_w32(0xa872c,0x5000);mem_w32(0x1f800044,0x4000);mem_w32(0x1f800040,0x6000);mem_w32(0x1f800048,0x8000);
    mem_w32(0x1f800068,0x12340010);mem_w32(0x1f80006c,0x56780000);
    for(int i=0;i<512;i++)mem_w32(0x8000+4*i,2);
    for(int i=0;i<3;i++) {
        uint32_t v=0x3000+12*i;mem_w32(v,xy(i==1?256:0,i==2?256:0));
        mem_w32(v+4,0);mem_w16(v+8,z);mem_w16(v+10,0);
    }
    mem_w32(0x2000,12<<16);mem_w32(0x2004,24);mem_w32(0x2008,0x0102);mem_w32(0x200c,0x0304);mem_w32(0x2010,0x0506|flags);
    mem_w32(0x6000+508,0x00876543);mem_w32(0x6000+64,0x00123456);
}
static unsigned near_calls;
static void near_stub(CPU*c,uint32_t start,uint32_t stop) {
    if(start==0x800a62c4 && stop==0x800a6278 && c->r[12]==c->r[3])near_calls++;
}
static void quad_fixture(CPU*c,int z) {
    fixture(c,z,0);c->r[7]=0xa000;c->r[28]=0x800a0000;c->r[31]=0x80012344;
    mem_w32(0xa5f84,0x3c0f1f80);mem_w32(0xa6040,0x4a280030);
    mem_w32(0xa621c,0x14200029);mem_w32(0xa62c0,0xade30044);
    mem_w32(0x1f800048,0);mem_w32(0x1f80004c,xy(512,240));
    for(int i=0;i<3;i++)mem_w32(0x1f800050+4*i,0);
    for(int i=0;i<4;i++) {
        uint32_t v=0x3000+12*i;mem_w32(v,xy(i&1?256:0,i&2?256:0));mem_w32(v+4,z);mem_w32(v+8,0x00030201);
    }
    mem_w32(0x2000,3<<16);mem_w32(0x2004,(9<<16)|6);mem_w32(0x2008,0);
    mem_w32(0xa000,0x12340102);mem_w32(0xa004,0x56780304);mem_w32(0xa008,0x07080506);
    mem_w32(0x7000,0x00876543);
}
int main(void){
    {
        CPU c;g_pgxp=true;quad_fixture(&c,8192);
        for(int i=4;i<8;i++) {
            uint32_t v=0x3000+12*i;
            mem_w32(v,xy(20000+(i&1?256:0),i&2?256:0));
            mem_w32(v+4,8192);mem_w32(v+8,0x00030201);
        }
        for(int i=0;i<100;i++) {
            unsigned k=i<2?0:12;
            mem_w32(0x2000+12*i,k|((k+3)<<16));
            mem_w32(0x2004+12*i,(k+6)|((k+9)<<16));mem_w32(0x2008+12*i,0);
        }
        c.r[28]=0xa0000;c.r[16]=0xb000;c.r[21]=0xb200;c.r[3]=0;c.r[6]=100;
        mem_w32(0xa0000+484,0xb100);mem_w32(0xb100,0x3000);mem_w32(0xb108,0x2000);
        mem_w16(0xb008,0);mem_w16(0xb00a,100);mem_w32(0xb200,0xa5f84);
        /* Two accepted packets plus one rejected packet's staging space. */
        c.r[5]=0x4000+3*52+1;
        static uint8_t ram_before[sizeof g_ram],scratch_before[sizeof g_scratch];
        memcpy(ram_before,g_ram,sizeof g_ram);memcpy(scratch_before,g_scratch,sizeof g_scratch);
        CPU before=c;PgxpRegisters a={0},b={0};pgxp_registers_save(&a);
        CHECK(world_quad_budget(&c));pgxp_registers_save(&b);
        CHECK(!memcmp(&c,&before,sizeof c));CHECK(!memcmp(&a,&b,sizeof a));
        CHECK(!memcmp(g_ram,ram_before,sizeof g_ram));CHECK(!memcmp(g_scratch,scratch_before,sizeof g_scratch));
        CHECK(guest_geometry_instruction(&c,0x80035ecc,0x1060000f)==0);
        CHECK(guest_geometry_instruction(&c,0x80035ecc,0x10600010)==0x10600010);
        c.r[5]--;CHECK(!world_quad_budget(&c));c.r[5]++;
        c.r[3]=1;CHECK(!world_quad_budget(&c));c.r[3]=0;
        g_pgxp=false;CHECK(!world_quad_budget(&c));g_pgxp=true;
        mem_w32(0xb200,0xa66c4);CHECK(!world_quad_budget(&c));mem_w32(0xb200,0xa5f84);
        c.r[6]=99;CHECK(!world_quad_budget(&c));c.r[6]=100;
        mem_w32(0xb100,0x1ffffc);CHECK(!world_quad_budget(&c));mem_w32(0xb100,0x3000);
        unsigned limit=c.r[5];memset(g_ram+limit,0xa7,64);
        c.r[5]=0x3000;CHECK(world_quad_render(&c,near_stub));
        CHECK(mem_r32(0x1f800044)==0x4000+2*52);
        for(int i=0;i<64;i++)CHECK(g_ram[limit+i]==0xa7);
    }
puts("Visible reserve: conservative capacity, CPU/precision identity and fallback guards passed.");return 0;}
