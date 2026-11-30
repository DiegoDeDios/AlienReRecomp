#include "guest_geometry.h"
#include "pgxp.h"
#include <stdio.h>
#define CHECK(x) do{if(!(x))return __LINE__;}while(0)
int main(void){CPU cpu={0};g_cpu=&cpu;g_pgxp=true;
    /* A tetrahedron stays one-sided; an attached open triangle gets a
     * reverse side. Asset flags and integer geometry are never modified. */
    const int points[7][3]={{0,0,0},{10,0,0},{0,10,0},{0,0,10},{20,0,0},{30,0,0},{20,10,0}};
    const int faces[5][3]={{0,1,2},{0,3,1},{1,3,2},{2,3,0},{4,5,6}};
    for(int i=0;i<7;i++){
        mem_w16(0x4000+i*12,points[i][0]);mem_w16(0x4002+i*12,points[i][1]);mem_w16(0x4008+i*12,points[i][2]);
    }
    for(int i=0;i<5;i++){
        mem_w32(0x3000+i*20,(uint32_t)(faces[i][0]*12)|((uint32_t)(faces[i][1]*12)<<16));
        mem_w32(0x3004+i*20,faces[i][2]*12);mem_w32(0x3010+i*20,0x81000000);
    }
    cpu.r[4]=0x3000;cpu.r[5]=0x4000;cpu.r[6]=5;
    int prior=guest_model_begin(&cpu);
    CHECK(guest_geometry_instruction(&cpu,0xA5BD0,0x1da0003d)==0x1da0003d);
    cpu.r[4]=0x3050;
    CHECK(guest_geometry_instruction(&cpu,0xA5BD0,0x1da0003d)==0);
    CHECK(mem_r32(0x3060)==0x81000000);
    guest_model_end(prior);
    CHECK(guest_geometry_instruction(&cpu,0xA5BD0,0x1da0003d)==0x1da0003d);
puts("Open surfaces: welded closed tetrahedron, open triangle, unchanged asset flags and scoped restoration passed.");return 0;}
