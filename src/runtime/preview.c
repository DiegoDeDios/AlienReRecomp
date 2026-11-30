#include "preview.h"
#include "pgxp.h"
#include "projection.h"
#include "hud.h"
#include "widescreen.h"
#include "../hw/gpu.h"
#include "../render/render.h"
#include <limits.h>

bool g_preview_rendering;
static bool valid;
enum { PREVIEW_OFF,PREVIEW_REQUESTED,PREVIEW_CAPTURED,PREVIEW_READY };
static int state;
static PgxpSnapshot *scene_pgxp,*saved_pgxp;
static uint32_t scene_random,scene_address;
static uint64_t request_frame;
static CPU scene_cpu;
static uint8_t scene_ram[sizeof g_ram],scene_scratch[sizeof g_scratch];
static uint8_t saved_ram[sizeof g_ram],saved_scratch[sizeof g_scratch];

void preview_capture(CPU *c,uint32_t address) {
    if(g_preview_rendering || state!=PREVIEW_REQUESTED) return;
    /* This entry builds only the current scene's draw stream. Capture before
     * it runs: gameplay, animation, collision and audio have already updated. */
    scene_address=address;
    scene_cpu=*c;
    scene_random=bios_random_state();
    memcpy(scene_ram,g_ram,sizeof g_ram);
    memcpy(scene_scratch,g_scratch,sizeof g_scratch);
    valid=pgxp_snapshot_take(&scene_pgxp);
    state=PREVIEW_CAPTURED;
}
void preview_finish(uint32_t address) { if(state==PREVIEW_CAPTURED && scene_address==address) state=PREVIEW_READY; }
void preview_request(void) { if(state==PREVIEW_OFF) { state=PREVIEW_REQUESTED;valid=false;request_frame=g_gpu_frame_counter; } }
bool preview_ready(void) {
    const Module *m=module_current();
    return state==PREVIEW_READY || !m || strcmp(m->name,"ALIEN.BIN") ||
        g_gpu_frame_counter-request_frame>=4;
}

bool preview_refresh(void) {
    const Module *m=module_current();
    if(!valid || !m || strcmp(m->name,"ALIEN.BIN")) return false;
    CPU saved=*g_cpu;
    bool saved_weapon=g_projection_weapon;
    g_projection_weapon=false;
    uint32_t saved_random=bios_random_state();
    if(!pgxp_snapshot_take(&saved_pgxp)) { g_projection_weapon=saved_weapon;return false; }
    memcpy(saved_ram,g_ram,sizeof g_ram);
    memcpy(saved_scratch,g_scratch,sizeof g_scratch);
    if(!gpu_preview_begin()){g_projection_weapon=saved_weapon;return false;}
    uint64_t saved_steps=interp_step_state();
    hud_preview_begin();
    ws_preview_begin();
    g_preview_rendering=true;
    *g_cpu=scene_cpu;
    bios_restore_random_state(scene_random);
    g_cpu->next_event=INT64_MAX;
    memcpy(g_ram,scene_ram,sizeof g_ram);
    memcpy(g_scratch,scene_scratch,sizeof g_scratch);
    pgxp_snapshot_restore(scene_pgxp);
    /* No gameplay input is acted on while reconstructing native overlays. */
    mem_w32(0x800BDC18u,0); mem_w32(0x800BDC1Cu,0);
    interp_call(g_cpu,scene_address);
    if(scene_address==0x8001F4D0u) guest_call(g_cpu,0x8001F95Cu);
    uint32_t frame=mem_r32(0x800A8734u);
    /* The native DRAWENV already contains its serialized GP0 command packet.
     * Replay that packet directly, without scheduling DMA or guest IRQs. */
    uint32_t environment_words=mem_r32(frame+28u)>>24;
    if(environment_words>0 && environment_words<=15)
        gpu_dma_write(frame+32u,environment_words);
    GpuState draw=gpu_drawing_state();
    /* The ordinary frame clear precedes the captured scene entry. Reissue
     * it here so transparent texels cannot retain a previous preview. */
    gpu_write_gp0(0x02000000u);
    gpu_write_gp0((uint32_t)draw.area_x1|((uint32_t)draw.area_y1<<16));
    gpu_write_gp0((uint32_t)(draw.area_x2-draw.area_x1+1)|
                  ((uint32_t)(draw.area_y2-draw.area_y1+1)<<16));
    uint32_t ot=mem_r32(frame+0x7Cu);
    g_ws_wide_display=g_ws_enabled;
    gpu_dma_linked_list(ot+0x3FFCu);
    render_preview_display(draw.off_x,draw.off_y,true);
    gpu_preview_end();
    memcpy(g_ram,saved_ram,sizeof g_ram);
    memcpy(g_scratch,saved_scratch,sizeof g_scratch);
    *g_cpu=saved;
    interp_restore_steps(saved_steps);
    bios_restore_random_state(saved_random);
    g_preview_rendering=false;
    g_projection_weapon=saved_weapon;
    pgxp_snapshot_restore(saved_pgxp);
    hud_preview_end();
    ws_preview_end();
    return true;
}

void preview_end(void) {
    render_preview_display(0,0,false);
    state=PREVIEW_OFF;valid=false;
    pgxp_snapshot_free(&scene_pgxp);pgxp_snapshot_free(&saved_pgxp);
}
