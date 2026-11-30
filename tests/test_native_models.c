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
int main(void) {

    for(int mode=0;mode<2;mode++)for(int warped=0;warped<2;warped++) {
        CPU c;g_pgxp=mode!=0;fixture(&c,4096,0);
        CHECK(model_render(&c,warped));CHECK(mem_r32(0x1f800044)==0x4028);
        CHECK(c.r[4]==0x2014 && c.r[6]==0 && c.cycles==123);
        for(int i=16;i<=20;i++)CHECK(c.r[i]==0x12340000u+i);CHECK(c.r[27]==0x76543210);
        const uint32_t expected[10]={0x09876543,0x34000000,0,0x12340112,0x34000000,0,0x56780314,0x34000000,0,0x00000516};
        for(int i=0;i<10;i++)if(i!=2 && i!=5 && i!=8)CHECK(mem_r32(0x4000+4*i)==expected[i]);
        CHECK(mem_r32(0x4008)==xy(256+2*warped,120));CHECK(mem_r32(0x4014)==xy(272+2*warped,120));CHECK(mem_r32(0x4020)==xy(256+2*warped,136));
        CHECK(mem_r32(0x6000+508)==0x4000);
        if(g_pgxp)for(int i=0;i<3;i++) {
            PgxpVtx v;uint32_t a=0x4008+12*i;CHECK(pgxp_lookup(a,mem_r32(a),&v));
            CHECK(fabs(v.x/v.w-(256+(i==1?16:0)+2*warped))<1e-8);
        }
        /* A full buffer does not consume a face or write another packet. */
        fixture(&c,4096,0);mem_w32(0xa872c,0x4000);CHECK(model_render(&c,warped));
        CHECK(c.r[4]==0x2000 && c.r[6]==1 && mem_r32(0x1f800044)==0x4000);
        /* Keep the existing near-plane recovery for fully tracked faces. */
        fixture(&c,2,0);CHECK(model_render(&c,warped));
        CHECK(mem_r32(0x1f800044)==(g_pgxp?0x4028:0x4000));
        if(g_pgxp)CHECK(mem_r32(0x6000+64)==0x4000);
        /* Backface rejection remains, unless the asset has an open edge. */
        fixture(&c,4096,0x80000000);CHECK(model_render(&c,warped));CHECK(mem_r32(0x1f800044)==0x4000);
        if(g_pgxp) {
            fixture(&c,4096,0x80000000);int previous=guest_model_begin(&c);CHECK(model_render(&c,warped));guest_model_end(previous);
            CHECK(mem_r32(0x1f800044)==0x4028);
        }
        /* Fragment meshes are compact stack allocations near RAM's end. */
        fixture(&c,4096,0);memcpy(g_ram+0x1fffd0,g_ram+0x3000,36);c.r[5]=0x801fffd0;
        CHECK(model_render(&c,warped));CHECK(mem_r32(0x1f800044)==0x4028);
        fixture(&c,4096,0);c.r[5]=0x801ffff0;CPU boundary=c;
        CHECK(!model_render(&c,warped));CHECK(!memcmp(&c,&boundary,sizeof c));
        fixture(&c,4096,0);mem_w32(warped?0xa5cf0:0xa5ae0,0);CPU initial=c;
        CHECK(!model_render(&c,warped));CHECK(!memcmp(&c,&initial,sizeof c));CHECK(mem_r32(0x1f800044)==0x4000);
    }
puts("Native models: normal/warped packets, precision, full buffer, near recovery, reverse-side scope and boundary fallbacks passed.");return 0;}
