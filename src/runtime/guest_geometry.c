#include "guest_geometry.h"
#include "pgxp.h"

uint32_t guest_geometry_instruction(CPU*c,uint32_t pc,uint32_t w) {
    if(!g_pgxp)return w;
    pc|=0x80000000u;
    /* The two world-triangle paths reject the entire face on FLAG<0.
     * Late depth-cue MAC0 overflow does not invalidate its precise vertex
     * positions. Recover that case here, without changing GTE flag reads. */
    if((pc==0x800A64DCu || pc==0x800A6CB0u) && (w&0xFFFF0000u)==0x05000000u &&
       (c->r[8]&0x80000000u) && !(c->r[8]&0x7F866000u)) {
        PgxpVtx v[3];
        if(pgxp_gte_triangle(c->gte.data+12,v)) {
            bool front=false;unsigned common=15;
            double x0=(int16_t)c->r[16]-1.0,y0=(int16_t)(c->r[16]>>16)-1.0;
            double x1=x0+(int16_t)c->r[17]+2.0,y1=y0+(int16_t)(c->r[17]>>16)+2.0;
            for(int i=0;i<3;i++) {
                front|=v[i].w>=1;
                common&=(v[i].x<x0*v[i].w?1u:0u)|(v[i].x>x1*v[i].w?2u:0u)|
                    (v[i].y<y0*v[i].w?4u:0u)|(v[i].y>y1*v[i].w?8u:0u);
            }
            if(front && (x1<=x0+2 || y1<=y0+2 || !common))return 0;
        }
    }
    /* Lit model triangles use a separate near rejection based on the
     * average saturated SZ. A triangle can still cross the visible volume
     * when that average is tiny. Recover only fully tracked, in-range data. */
    if((pc==0x800A5CA4u || pc==0x800A5F34u) && w==0x15400008u && c->r[8]<=12288u) {
        uint32_t packet=c->r[14]&0x1FFFFFFFu;
        if(packet<4 || packet+40>0x200000u || (packet&3))return w;
        bool front=false;
        for(int i=0;i<3;i++) {
            uint32_t a=packet+8u+12u*(uint32_t)i;PgxpVtx v;
            if(!pgxp_lookup(a,mem_r32(a),&v)) {return w;}
            front|=v.w>=1.0;
        }
        if(!front)return w;
        if(c->r[8]<64)c->r[8]=64; /* keep recovered models behind HUD */
        return 0;
    }
    /* Dynamic effect quads (blood/acid decals) use a separate flat FT4
     * builder. Its average saturated SZ cutoff discards the whole quad as
     * pitch moves the average across 256, even with visible corners. The
     * packet already holds all four precise corners at an 8-byte stride.
     * Keep their near-plane intersection for geometric clipping on the GPU.
     * Retain the far cutoff, blending, texture and original relative order. */
    if(pc==0x800A56B4u && w==0x14200010u && c->r[8]<256u) {
        uint32_t packet=c->r[7]&0x1fffffffu;
        if(packet<4 || packet>sizeof g_ram-40 || (packet&3))return w;
        bool front=false;
        for(int i=0;i<4;i++) {
            uint32_t a=packet+8u+8u*(uint32_t)i;PgxpVtx v;
            if(!pgxp_lookup(a,mem_r32(a),&v) || v.space!=1)return w;
            front|=v.w>=1.0;
        }
        if(!front)return w;
        if(c->r[8]<64u)c->r[8]=64u; /* preserve HUD's reserved OT slots */
        return 0;
    }
    static const struct {uint32_t screen,near; int count;} sites[]={
        {0x800A6118u,0x800A616Cu,4}, {0x800A655Cu,0x800A65A0u,3},
        {0x800A68DCu,0x800A6930u,4}, {0x800A6D90u,0x800A6DD4u,3},
        {0x800A709Cu,0x800A70F0u,4}, {0x800A75A0u,0x800A75F4u,4}
    };
    for(unsigned j=0;j<sizeof sites/sizeof sites[0];j++) {
        bool screen=pc==sites[j].screen, near=pc==sites[j].near;
        if(!screen&&!near) continue;
        /* Match the actual instruction as well as its USA overlay address. */
        if((screen && (w&0xFFFF0000u)!=0x16400000u) ||
           (near && (w&0xFFFF0000u)!=0x14200000u)) return w;
        uint32_t packet=c->r[3]&0x1FFFFFFFu;
        if(packet<4 || packet+52>0x200000u || (packet&3)) return w;
        bool in_front=false;
        unsigned common=15;
        double x0=(int16_t)c->r[16]-1.0,y0=(int16_t)(c->r[16]>>16)-1.0;
        double x1=x0+(int16_t)c->r[17]+2.0,y1=y0+(int16_t)(c->r[17]>>16)+2.0;
        bool bounds=x1>x0+2 && y1>y0+2;
        for(int i=0;i<sites[j].count;i++) {
            uint32_t a=packet+8u+12u*(uint32_t)i;
            PgxpVtx v;
            if(!pgxp_lookup(a,mem_r32(a),&v)) {return w;}
            in_front|=v.w>=1.0;
            common&=(v.x<x0*v.w?1u:0u)|(v.x>x1*v.w?2u:0u)|
                    (v.y<y0*v.w?4u:0u)|(v.y>y1*v.w?8u:0u);
        }
        if(!in_front) return w;
        /* Keep the renderer's portal rectangle. Replace its packed integer
         * bit test with conservative homogeneous outcodes, not a global bypass. */
        if(screen && bounds && common) return 0x10000000u|(w&0xffffu);
        if(near && c->r[14]<64u) c->r[14]=64u; /* OT >=16: HUD remains in front */
        return 0; /* clipping of the full polygon is now done homogeneously */
    }
    return w;
}
