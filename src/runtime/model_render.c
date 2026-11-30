/* Native lit-model packet construction. The mesh, palette, distortion table
 * and GTE program still come from the disc at runtime. This is presentation
 * work: AI, collision, damage, scheduler and the emulated CPU setting stay on
 * their existing paths. All geometry/lighting and precision hooks are shared
 * with the interpreter. */
#include "model_render.h"
#include "pgxp.h"
#include "guest_geometry.h"


static void write_reg(CPU *c,int reg,uint32_t value) {
    if(g_pgxp)transform_commit(0,UINT32_MAX,reg,value);
    c->r[reg]=value;
}
static void load_reg(CPU *c,int reg,int base,int offset,bool half) {
    uint32_t w=((half?0x21u:0x23u)<<26)|(base<<21)|(reg<<16)|(uint16_t)offset;
    if(g_pgxp)transform_instruction(0,w);
    uint32_t address=c->r[base]+offset;
    c->r[reg]=half?(uint32_t)(int32_t)(int16_t)mem_r16(address):mem_r32(address);
    if(g_pgxp && !half)pgxp_lw(reg,address);
}
static void store_reg(CPU *c,int reg,int base,int offset) {
    if(g_pgxp)transform_instruction(0,(0x2bu<<26)|(base<<21)|(reg<<16)|(uint16_t)offset);
    uint32_t address=c->r[base]+offset;mem_w32(address,c->r[reg]);
    if(g_pgxp)pgxp_sw(address,reg);
}
static void load_gte(CPU *c,int reg,int base,int offset) {
    if(g_pgxp)transform_instruction(0,(0x32u<<26)|(base<<21)|(reg<<16)|(uint16_t)offset);
    gte_write_data(c,reg,mem_r32(c->r[base]+offset));
    if(g_pgxp && reg>=12 && reg<=15)pgxp_lwc2(reg,c->r[base]+offset);
}
static void from_gte(CPU *c,int reg,int data) {
    if(g_pgxp)transform_instruction(0,(0x12u<<26)|(reg<<16)|(data<<11));
    c->r[reg]=gte_read_data(c,data);
    if(g_pgxp && data>=12 && data<=15)pgxp_mfc2(reg,data);
}
static void to_gte(CPU *c,int data,int reg) {
    if(g_pgxp)transform_instruction(0,(0x12u<<26)|(4u<<21)|(reg<<16)|(data<<11));
    gte_write_data(c,data,c->r[reg]);
    if(g_pgxp && data>=12 && data<=15)pgxp_mtc2(data,reg);
}
static void store_gte(CPU *c,int data,int base,int offset) {
    if(g_pgxp)transform_instruction(0,(0x3au<<26)|(base<<21)|(data<<16)|(uint16_t)offset);
    uint32_t address=c->r[base]+offset;mem_w32(address,gte_read_data(c,data));
    if(g_pgxp && data>=12 && data<=15)pgxp_swc2(address,data);
}
static void command(CPU *c,uint32_t pc,uint32_t op) {c->pc=pc;gte_command(c,op);}

bool model_render(CPU *c,bool warped) {
    uint32_t start=warped?0xa5cf0:0xa5ae0;
    /* Keep unrecognized overlays on the interpreter. Also bounds-check the
     * complete mesh and vertex-relative address range before any mutation. */
    uint32_t faces=c->r[4]&0x1fffffff,vertices=c->r[5]&0x1fffffff,n=c->r[6];
    if(mem_r32(start)!=0x3c0f1f80 || mem_r32(start+4)!=0x8dee0044 ||
       mem_r32(warped?0xa5d84:0xa5b6c)!=0x4a280030 ||
       mem_r32(warped?0xa5e28:0xa5c10)!=0x4af80416 ||
       mem_r32(warped?0xa5f80:0xa5cec)!=0xadee0044 ||
       !n || n>2048 || faces<4 || faces+20*n>sizeof g_ram ||
       vertices<4 || vertices>sizeof g_ram-12)return false;
    /* Debris builds a small mesh on the guest stack. Validate its actual
     * offsets, rather than requiring an unused 64 KiB after every vertex base. */
    if(vertices>sizeof g_ram-65548)for(uint32_t i=0;i<n;i++) {
        uint32_t a=faces+20*i,w0=mem_r32(a),w1=mem_r32(a+4);
        uint32_t offsets[3]={w0&65535,w0>>16,w1&65535};
        for(int j=0;j<3;j++)if(offsets[j]>sizeof g_ram-vertices-12)return false;
    }
    #define REG c->r
    write_reg(c,15,0x1f800000);load_reg(c,14,15,68,false);
    for(int i=0;i<(warped?5:4);i++)store_reg(c,16+i,15,76+4*i);
    store_reg(c,27,15,warped?96:92);
    if(warped)load_reg(c,20,15,72,false);
    write_reg(c,3,0xa872c);write_reg(c,2,REG[15]);load_reg(c,27,3,0,false);write_reg(c,3,0x1f800068);
    do {
        write_reg(c,1,REG[14]<REG[27]);load_reg(c,8,4,0,false);
        if(!REG[1])break;
        load_reg(c,11,4,4,false);write_reg(c,13,REG[11]>>16);
        write_reg(c,9,(REG[8]&65535)+REG[5]);write_reg(c,10,(REG[8]>>16)+REG[5]);write_reg(c,12,(REG[11]&65535)+REG[5]);
        const int bases[3]={9,10,12};
        for(int i=0;i<3;i++) {
            load_reg(c,19,bases[i],8,true);load_gte(c,2*i,bases[i],0);to_gte(c,2*i+1,19);
        }
        load_reg(c,19,4,16,false);command(c,warped?0x800a5d84:0x800a5b6c,0x280030);
        bool palette=REG[2]!=REG[13];write_reg(c,2,REG[13]);
        if(palette) {
            write_reg(c,13,REG[13]+REG[3]);load_reg(c,16,13,0,false);load_reg(c,18,13,4,false);
            write_reg(c,1,0xffff0000);write_reg(c,17,REG[16]&REG[1]);write_reg(c,18,REG[18]&REG[1]);write_reg(c,16,REG[16]&65535);
        }
        load_reg(c,8,4,0,false);load_reg(c,11,4,4,false);
        write_reg(c,9,REG[8]&65535);write_reg(c,10,REG[8]>>16);
        command(c,warped?0x800a5dc0:0x800a5ba8,0x1400006);
        write_reg(c,9,REG[9]+REG[5]);write_reg(c,10,REG[10]+REG[5]);write_reg(c,12,(REG[11]&65535)+REG[5]);
        write_reg(c,1,0x80000000);write_reg(c,13,REG[19]&REG[1]);bool cull=REG[13]!=0;from_gte(c,13,24);
        bool back=cull && (int32_t)REG[13]>0 && guest_geometry_instruction(c,warped?0x800a5de8:0x800a5bd0,0x1da00000u)!=0;
        load_reg(c,11,9,10,true); /* the backface branch's load delay slot */
        if(back)goto next;
        for(int i=0;i<3;i++) {
            if(i)load_reg(c,11,bases[i],10,true);
            load_gte(c,2*i,bases[i],4);to_gte(c,2*i+1,11);
        }
        load_reg(c,10,4,12,false);write_reg(c,8,REG[7]);write_reg(c,1,0x02000000);write_reg(c,9,REG[19]&REG[1]);write_reg(c,8,REG[8]|REG[9]);to_gte(c,6,8);
        command(c,warped?0x800a5e28:0x800a5c10,0x0f80416);
        load_reg(c,9,4,8,false);write_reg(c,1,0x00600000);write_reg(c,8,REG[19]&REG[1]);write_reg(c,10,REG[10]|REG[8]);
        write_reg(c,1,0x02000000);write_reg(c,13,(REG[7]&REG[1])>>4);write_reg(c,10,REG[10]|REG[13]);
        write_reg(c,9,(REG[9]|REG[17])+REG[16]);write_reg(c,10,(REG[10]|REG[18])+REG[16]);write_reg(c,11,REG[19]+REG[16]);
        store_reg(c,9,14,12);store_reg(c,10,14,24);store_reg(c,11,14,36);
        load_reg(c,13,15,64,false);write_reg(c,12,REG[14]&0xffffff);write_reg(c,1,0xffffff);write_reg(c,11,0x09000000);
        if(warped) {
            for(int i=0;i<3;i++) {
                from_gte(c,10,12+i);write_reg(c,1,0x01ff0000);write_reg(c,8,((REG[10]&REG[1])>>16)*4+REG[20]);load_reg(c,8,8,0,false);
                if(g_pgxp)pgxp_add_xy(10,10,8);
                write_reg(c,10,REG[10]+REG[8]);store_reg(c,10,14,8+12*i);
            }
        } else for(int i=0;i<3;i++)store_gte(c,12+i,14,8+12*i);
        for(int i=0;i<3;i++)store_gte(c,20+i,14,4+12*i);
        command(c,warped?0x800a5f14:0x800a5c84,0x158002d);from_gte(c,8,7);
        write_reg(c,8,(uint32_t)((int32_t)REG[8]>>1));write_reg(c,10,(int32_t)REG[8]<4);write_reg(c,1,12288);
        write_reg(c,9,(int32_t)REG[1]<(int32_t)REG[8]);write_reg(c,10,REG[10]|REG[9]);
        uint32_t branch=guest_geometry_instruction(c,warped?0x800a5f34:0x800a5ca4,0x15400008);
        bool reject=branch!=0 && REG[10]!=0;write_reg(c,8,REG[8]&0x3ffc);
        if(!reject) {
            write_reg(c,8,REG[8]+REG[13]);load_reg(c,9,8,0,false);write_reg(c,9,REG[9]|REG[11]);store_reg(c,9,14,0);store_reg(c,12,8,0);write_reg(c,14,REG[14]+40);
        }
        next: write_reg(c,6,REG[6]-1);write_reg(c,4,REG[4]+20);
    } while(REG[6]);
    for(int i=0;i<(warped?5:4);i++)load_reg(c,16+i,15,76+4*i,false);
    load_reg(c,27,15,warped?96:92,false);store_reg(c,14,15,68);c->pc=warped?0x800a5f80:0x800a5cec;
    #undef REG
    return true;
}

bool world_quad_render(CPU*c,void(*near)(CPU*,uint32_t,uint32_t)) {
    uint32_t faces=c->r[4]&0x1fffffff,vertices=c->r[5]&0x1fffffff,n=c->r[6];
    if(mem_r32(0xa5f84)!=0x3c0f1f80 || mem_r32(0xa6040)!=0x4a280030 ||
       mem_r32(0xa621c)!=0x14200029 || mem_r32(0xa62c0)!=0xade30044 ||
       !near || !n || n>8192 || faces<4 || faces+12*n>sizeof g_ram ||
       vertices<4 || vertices+262152>sizeof g_ram)return false;
    #undef R
    #define R c->r
    write_reg(c,15,0x1f800000);
    for(int i=0;i<8;i++)store_reg(c,16+i,15,100+4*i);
    store_reg(c,24,15,132);store_reg(c,27,15,136);store_reg(c,28,15,140);store_reg(c,31,15,144);write_reg(c,28,R[15]);
    load_reg(c,16,28,72,false);load_reg(c,17,28,76,false);write_reg(c,17,R[17]-R[16]);
    write_reg(c,23,0xa872c);load_reg(c,3,28,68,false);load_reg(c,2,28,64,false);load_reg(c,27,23,0,false);write_reg(c,23,R[2]);
    do {
        write_reg(c,1,R[3]<R[27]);load_reg(c,8,4,0,false);if(!R[1])break;
        load_reg(c,13,4,4,false);load_reg(c,15,4,8,false);
        write_reg(c,9,((R[8]&65535)<<2)+R[5]);write_reg(c,10,((R[8]>>16)<<2)+R[5]);
        write_reg(c,11,((R[13]&65535)<<2)+R[5]);
        const int bases[3]={9,10,11};for(int i=0;i<3;i++)for(int j=0;j<2;j++)load_gte(c,i*2+j,bases[i],j*4);
        write_reg(c,12,((R[13]>>16)<<2)+R[5]);command(c,0x800a6040,0x280030);
        write_reg(c,13,R[15]&65535);bool palette=R[13]!=R[23];write_reg(c,23,R[13]);
        if(palette) {write_reg(c,13,R[13]+R[7]);load_reg(c,20,13,0,false);load_reg(c,21,13,4,false);load_reg(c,22,13,8,false);}
        store_reg(c,20,3,12);store_reg(c,21,3,24);store_reg(c,22,3,36);write_reg(c,8,R[22]>>16);store_reg(c,8,3,48);
        command(c,0x800a6074,0x1400006);write_reg(c,19,0x40004000);write_reg(c,18,R[19]<<1);write_reg(c,1,0xc0000000);
        write_reg(c,13,R[15]&R[1]);write_reg(c,14,R[13]<<1);from_gte(c,8,24);write_reg(c,8,(R[8]^R[14])&R[13]);
        bool reject=(int32_t)R[8]<0;from_gte(c,24,8);if(reject)goto next_quad;
        load_gte(c,0,12,0);load_gte(c,1,12,4);from_gte(c,13,12);from_gte(c,14,13);store_reg(c,13,3,8);
        command(c,0x800a60bc,0x180001);store_reg(c,14,3,20);
        for(int i=0;i<4;i++) {
            int reg=i&1?14:13;
            if(i==2)from_gte(c,13,13);
            if(i==3)from_gte(c,14,14);
            if(i>=2)store_reg(c,reg,3,8+12*i);
            write_reg(c,reg,R[reg]-R[16]);write_reg(c,18,R[18]&R[reg]);
            write_reg(c,reg,R[17]-R[reg]);write_reg(c,19,R[19]&R[reg]);
        }
        write_reg(c,18,R[19]|R[18]);
        uint32_t screen=guest_geometry_instruction(c,0x800a6118,0x16400057);
        reject=screen && (screen>>26==4 || R[18]);from_gte(c,18,16);if(reject)goto next_quad;
        from_gte(c,19,17);write_reg(c,13,R[19]-R[18]);write_reg(c,14,(int32_t)R[13]<0?R[18]:R[19]);
        from_gte(c,18,18);from_gte(c,19,19);write_reg(c,13,R[18]-R[14]);
        bool less=(int32_t)R[13]<0;write_reg(c,13,R[19]-R[14]);
        if(!less) {write_reg(c,14,R[18]);write_reg(c,13,R[19]-R[14]);}
        if((int32_t)R[13]>=0)write_reg(c,14,R[19]);
        write_reg(c,14,(uint32_t)((int32_t)R[14]>>1));write_reg(c,8,256);write_reg(c,1,(int32_t)R[14]<(int32_t)R[8]);
        uint32_t close=guest_geometry_instruction(c,0x800a616c,0x14200042);
        reject=close && R[1];write_reg(c,13,12288);if(reject)goto next_quad;
        write_reg(c,1,R[13]<R[14]);reject=R[1]!=0;write_reg(c,14,R[14]&0x3ffc);if(reject)goto next_quad;
        const int colors[4]={12,9,10,11};const uint32_t pcs[4]={0x800a6198,0x800a61c4,0x800a61e8,0x800a620c};
        for(int i=0;i<4;i++) {
            if(i)to_gte(c,8,24);
            for(int j=0;j<3;j++)load_gte(c,9+j,28,80+j*4);
            load_gte(c,6,colors[i],8);command(c,pcs[i],0x680029);
            if(!i)store_gte(c,22,3,40);
        }
        write_reg(c,12,2816);write_reg(c,1,R[14]<R[12]);write_reg(c,12,R[3]);
        if(R[1]) {near(c,0x800a62c4,0x800a6278);goto next_quad;}
        write_reg(c,11,0x0c000000);write_reg(c,14,R[14]+R[2]);load_reg(c,9,14,0,false);write_reg(c,9,R[9]|R[11]);store_reg(c,9,3,0);store_reg(c,12,14,0);
        write_reg(c,1,0x02000000);write_reg(c,15,R[15]&R[1]);from_gte(c,8,20);
        write_reg(c,1,0xffffff);write_reg(c,8,R[8]&R[1]);write_reg(c,1,0x3c000000);write_reg(c,8,R[8]|R[1]|R[15]);store_reg(c,8,3,4);
        store_gte(c,21,3,16);store_gte(c,22,3,28);write_reg(c,3,R[3]+52);
        next_quad:write_reg(c,6,R[6]-1);write_reg(c,4,R[4]+12);
    }while(R[6]);
    write_reg(c,15,R[28]);for(int i=0;i<8;i++)load_reg(c,16+i,15,100+i*4,false);
    load_reg(c,24,15,132,false);load_reg(c,27,15,136,false);load_reg(c,28,15,140,false);load_reg(c,31,15,144,false);store_reg(c,3,15,68);c->pc=0x800a62c0;
    #undef R
    return true;
}

bool world_quad_budget(CPU *c) {
    uint32_t room=c->r[16]&0x1fffffff,gp=c->r[28]&0x1fffffff;
    uint32_t dispatch=c->r[21]&0x1fffffff;
    if(gp<4 || gp>sizeof g_ram-488 || dispatch<4 || dispatch>sizeof g_ram-4)return false;
    uint32_t level=mem_r32(gp+484)&0x1fffffff;
    uint32_t start=mem_r32(0x1f800044)&0x1fffffff,limit=c->r[5]&0x1fffffff;
    if(!g_pgxp || c->r[3] || room<4 || room+40>sizeof g_ram ||
       level<4 || level+52>sizeof g_ram || start<4 || limit>sizeof g_ram ||
       start>=limit || (mem_r32(c->r[21])&0x1fffffffu)!=0xa5f84u ||
       mem_r32(0xa5f84)!=0x3c0f1f80 || mem_r32(0xa6040)!=0x4a280030 ||
       mem_r32(0xa621c)!=0x14200029 ||
       mem_r32(0xa62c0)!=0xade30044)return false;
    uint32_t n=mem_r16(room+10),vertices=mem_r32(level)&0x1fffffff;
    uint32_t base=mem_r32(level+8)&0x1fffffff,index=mem_r16(room+8);
    if(!n || n>8192 || n!=c->r[6] || vertices<4 || vertices>sizeof g_ram-8 || base<4 ||
       base+12u*(index+n)>sizeof g_ram)return false;
    double x0=(int16_t)mem_r16(0x1f800048)-1.0,y0=(int16_t)mem_r16(0x1f80004a)-1.0;
    double x1=(int16_t)mem_r16(0x1f80004c)+1.0,y1=(int16_t)mem_r16(0x1f80004e)+1.0;
    if(x1<=x0+2 || y1<=y0+2)return false;
    PgxpRegisters precision;pgxp_registers_save(&precision);
    CPU saved=*c;bool fits=true;uint32_t bytes=52;
    for(uint32_t i=0;i<n && fits;i++) {
        uint32_t a=base+12u*(index+i),w0=mem_r32(a),w1=mem_r32(a+4);
        uint32_t offsets[4]={w0&65535,w0>>16,w1&65535,w1>>16};
        for(int j=0;j<4;j++)if(offsets[j]*4u>sizeof g_ram-vertices-8){fits=false;break;}
        if(!fits)break;
        for(int j=0;j<3;j++) {
            c->r[26]=vertices+offsets[j]*4u;
            load_gte(c,j*2,26,0);load_gte(c,j*2+1,26,4);
        }
        command(c,0x80035ecc,0x280030);
        PgxpVtx v[4],last[3];
        if(!pgxp_gte_triangle(c->gte.data+12,v)){fits=false;break;}
        c->r[26]=vertices+offsets[3]*4u;load_gte(c,0,26,0);load_gte(c,1,26,4);
        command(c,0x80035ecc,0x180001);
        if(!pgxp_gte_triangle(c->gte.data+12,last)){fits=false;break;}
        /* All four corners must stay tracked: the near helper then emits
         * one precise quad, without the PS1's screen-space subdivision. */
        v[3]=last[2];unsigned outside=15;bool front=false;
        for(int j=0;j<4;j++) {
            front|=v[j].w>=1;
            outside&=(v[j].x<x0*v[j].w?1u:0u)|(v[j].x>x1*v[j].w?2u:0u)|
                     (v[j].y<y0*v[j].w?4u:0u)|(v[j].y>y1*v[j].w?8u:0u);
        }
        if(front && !outside)bytes+=52;
        if(bytes>=limit-start)fits=false;
    }
    *c=saved;pgxp_registers_restore(&precision);
    return fits;
}
