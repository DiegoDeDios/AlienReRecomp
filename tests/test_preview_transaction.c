#include "preview.h"
#include "pgxp.h"
#include "transform.h"
#include "projection.h"
#include "widescreen.h"
#include "../hw/gpu.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

uint64_t g_gpu_frame_counter,g_gpu_flip_counter;
static uint32_t random_value;
static uint64_t steps;
static bool allow_gpu=true,display_enabled;
static int begins,ends,replays;
static const Module module={.name="ALIEN.BIN"};
const Module*module_current(void){return &module;}
uint32_t bios_random_state(void){return random_value;}
void bios_restore_random_state(uint32_t value){random_value=value;}
uint64_t interp_step_state(void){return steps;}
void interp_restore_steps(uint64_t value){steps=value;}
bool gpu_preview_begin(void){if(allow_gpu)begins++;return allow_gpu;}
void gpu_preview_end(void){ends++;}
GpuState gpu_drawing_state(void){return (GpuState){.area_x2=367,.area_y2=239};}
void gpu_dma_write(uint32_t address,uint32_t words){assert(address==0x1020 && words==1);}
void gpu_write_gp0(uint32_t word){(void)word;}
uint32_t gpu_dma_linked_list(uint32_t address){assert(address==0x5ffc);return 0;}
void render_preview_display(int x,int y,bool enabled){(void)x;(void)y;display_enabled=enabled;}
void interp_call(CPU*c,uint32_t address){
    assert(address==0x8001a7d8 && c->r[2]==11 && c->next_event==INT64_MAX);
    assert(random_value==33 && mem_r32(0x800bdc18)==0 && mem_r32(0x800bdc1c)==0);
    c->r[2]=99;c->cycles+=1234;mem_w32(0x300,987);g_scratch[0]=255;
    random_value=456;steps+=100;transform_memory_set32(0x300,987.5);replays++;
}
void guest_call(CPU*c,uint32_t address){(void)c;(void)address;abort();}
int main(void){
    CPU c={0};g_cpu=&c;g_pgxp=true;c.r[2]=11;random_value=33;
    mem_w32(0xa8734,0x1000);mem_w32(0x101c,1u<<24);mem_w32(0x107c,0x2000);
    preview_request();preview_capture(&c,0x8001a7d8);preview_finish(0x8001a7d8);assert(preview_ready());
    c.r[2]=22;c.cycles=999;random_value=44;steps=1000;g_projection_weapon=true;
    mem_w32(0x300,123);transform_memory_set32(0x300,123.25);g_scratch[0]=7;
    CPU before=c;static uint8_t ram[sizeof g_ram],scratch[sizeof g_scratch];
    memcpy(ram,g_ram,sizeof ram);memcpy(scratch,g_scratch,sizeof scratch);
    assert(preview_refresh() && replays==1 && begins==1 && ends==1 && display_enabled);
    assert(!memcmp(&c,&before,sizeof c) && !memcmp(ram,g_ram,sizeof ram) && !memcmp(scratch,g_scratch,sizeof scratch));
    assert(random_value==44 && steps==1000 && g_projection_weapon && transform_memory32(0x300)==123.25);
    allow_gpu=false;assert(!preview_refresh() && replays==1 && g_projection_weapon);
    preview_end();assert(!display_enabled && !preview_refresh());
    puts("Paused preview: captured draw context, CPU/RAM/scratch/RNG/steps/precision identity, GPU refusal and cleanup passed.");
}
