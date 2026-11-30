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
    for(int mode=0;mode<2;mode++) {
        CPU c;g_pgxp=mode!=0;quad_fixture(&c,8192);CPU original=c;near_calls=0;
        CHECK(world_quad_render(&c,near_stub));CHECK(!near_calls);CHECK(mem_r32(0x1f800044)==0x4034);
        CHECK(mem_r32(0x4000)==0x0c876543);CHECK(mem_r32(0x7000)==0x4000);
        CHECK(mem_r32(0x400c)==0x12340102 && mem_r32(0x4018)==0x56780304);
        CHECK(mem_r32(0x4024)==0x07080506 && mem_r32(0x4030)==0x0708);
        for(int i=0;i<4;i++) {
            CHECK(mem_r32(0x4008+12*i)==xy(256+(i&1?8:0),120+(i&2?8:0)));
            if(g_pgxp){PgxpVtx v;CHECK(pgxp_lookup(0x4008+12*i,mem_r32(0x4008+12*i),&v));CHECK(v.w==8192);}
        }
        for(int i=16;i<32;i++)CHECK(c.r[i]==original.r[i]);CHECK(c.cycles==original.cycles);
        quad_fixture(&c,1024);near_calls=0;CHECK(world_quad_render(&c,near_stub));CHECK(near_calls==1);
        quad_fixture(&c,8192);c.r[5]=0x801ffff0;original=c;
        CHECK(!world_quad_render(&c,near_stub));CHECK(!memcmp(&c,&original,sizeof c));
        quad_fixture(&c,8192);mem_w32(0xa5f84,0);original=c;
        CHECK(!world_quad_render(&c,near_stub));CHECK(!memcmp(&c,&original,sizeof c));
    }
puts("Native world quads: packets, registers, near callback and fallback guards passed.");return 0;}
