#include "guest_geometry.h"
#include "pgxp.h"
#include "model_render.h"
#include <stdlib.h>

/* Thin authored surfaces (cap brims, grilles) have an open boundary. Render
 * their reverse side, while retaining backface rejection on closed meshes.
 * Weld equal positions across normal/UV seams when counting shared edges. */
#define SURFACE_FACES 2048
#define SURFACE_CACHE 32
typedef struct { int16_t p[6];unsigned face; } SurfaceEdge;
typedef struct { uint32_t base,vertices,count,hash;uint64_t use;uint8_t open[SURFACE_FACES]; } Surface;
static Surface surfaces[SURFACE_CACHE];
static int surface_active=-1;
static uint64_t surface_clock;
static int edge_compare(const void *av,const void *bv) {
    const SurfaceEdge *a=av,*b=bv;
    for(int i=0;i<6;i++)if(a->p[i]!=b->p[i])return a->p[i]<b->p[i]?-1:1;
    return 0;
}
int guest_model_begin(CPU *c) {
    int previous=surface_active;surface_active=-1;
    uint32_t base=c->r[4]&0x1fffffff,vertices=c->r[5]&0x1fffffff,n=c->r[6];
    if(!g_pgxp || g_pgxp_weapon || !n || n>SURFACE_FACES || base<4 || base+20*n>sizeof g_ram)return previous;
    SurfaceEdge edges[SURFACE_FACES*3];uint32_t hash=2166136261u;
    for(unsigned i=0;i<n;i++) {
        uint32_t a=base+i*20,w0=mem_r32(a),w1=mem_r32(a+4);
        uint32_t offsets[3]={w0&65535,w0>>16,w1&65535};int16_t p[3][3];
        hash=(hash^w0)*16777619u;hash=(hash^w1)*16777619u;
        for(int j=0;j<3;j++) {
            uint32_t v=vertices+offsets[j];if(v+12>sizeof g_ram)return previous;
            p[j][0]=(int16_t)mem_r16(v);p[j][1]=(int16_t)mem_r16(v+2);p[j][2]=(int16_t)mem_r16(v+8);
            for(int k=0;k<3;k++)hash=(hash^(uint16_t)p[j][k])*16777619u;
        }
        for(int j=0;j<3;j++) {
            SurfaceEdge *e=&edges[i*3+j];int aidx=j,bidx=(j+1)%3;
            for(int k=0;k<3;k++)if(p[aidx][k]!=p[bidx][k]) {
                if(p[aidx][k]>p[bidx][k]){int t=aidx;aidx=bidx;bidx=t;}break;
            }
            memcpy(e->p,p[aidx],6);memcpy(e->p+3,p[bidx],6);e->face=i;
        }
    }
    unsigned slot=0;
    for(unsigned i=0;i<SURFACE_CACHE;i++) {
        Surface *s=&surfaces[i];
        if(s->base==base && s->vertices==vertices && s->count==n && s->hash==hash) {
            s->use=++surface_clock;surface_active=(int)i;return previous;
        }
        if(s->use<surfaces[slot].use)slot=i;
    }
    Surface *s=&surfaces[slot];*s=(Surface){.base=base,.vertices=vertices,.count=n,.hash=hash,.use=++surface_clock};
    qsort(edges,n*3,sizeof *edges,edge_compare);
    for(unsigned i=0;i<n*3;) {
        unsigned end=i+1;while(end<n*3 && !edge_compare(&edges[i],&edges[end]))end++;
        if(end==i+1)s->open[edges[i].face]=1;
        i=end;
    }
    surface_active=(int)slot;return previous;
}
void guest_model_end(int previous) { surface_active=previous; }
static bool open_model_face(uint32_t face) {
    if(surface_active<0)return false;
    const Surface *s=&surfaces[surface_active];face=(face&0x1fffffff)-s->base;
    return face%20==0 && face/20<s->count && s->open[face/20];
}

uint32_t guest_geometry_instruction(CPU*c,uint32_t pc,uint32_t w) {
    if(!g_pgxp)return w;
    pc|=0x80000000u;
    if(pc==0x80035eccu && w==0x1060000fu && world_quad_budget(c))return 0;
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
    if((pc==0x800A5BD0u || pc==0x800A5DE8u) && (w>>26)==7 && open_model_face(c->r[4]))return 0;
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
