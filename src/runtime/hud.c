#include "hud.h"
#include "psx.h"
#include <math.h>

float g_hud_scale=100.0f, g_hud_position, g_crosshair_scale=100.0f;

typedef struct PacketTag {
    uint32_t address, fingerprint;
    uint64_t frame;
    HudTag tag;
    int words;
} PacketTag;
#define TAG_COUNT 8192u
static PacketTag tags[TAG_COUNT];
static PacketTag saved_tags[TAG_COUNT];
/* Derived lookup only: keep the archived table/layout unchanged. A long game
 * eventually leaves every hash slot occupied, even though almost all tags have
 * expired. Probing that full table for every world polygon is quadratic work.
 * Packet RAM is word-addressed, so a 1 MiB direct index makes misses constant
 * time. Rebuild after tagging/restore; expiration still uses the original tag. */
static uint16_t packet_index[0x200000u/4];
static bool index_valid;
void hud_preview_begin(void) { memcpy(saved_tags,tags,sizeof tags); }
void hud_preview_end(void) { memcpy(tags,saved_tags,sizeof tags);index_valid=false; }

float hud_clamp(float value, float lo, float hi, float fallback) {
    if (!isfinite(value)) return fallback;
    return value < lo ? lo : value > hi ? hi : value;
}
void hud_configure(float scale, float position, float crosshair) {
    g_hud_scale=hud_clamp(scale,HUD_SCALE_MIN,HUD_SCALE_MAX,100);
    g_hud_position=hud_clamp(position,-100,100,0);
    g_crosshair_scale=hud_clamp(crosshair,CROSSHAIR_SCALE_MIN,CROSSHAIR_SCALE_MAX,100);
}
void hud_reset(void) { memset(tags,0,sizeof(tags));index_valid=false; }
static uint32_t slot(uint32_t a) { return ((a>>2)*2654435761u)&(TAG_COUNT-1); }
static void rebuild_index(void) {
    /* Preserve the first match and empty-slot termination of legacy probing,
     * including duplicate addresses left by expired-slot reuse. The prefix
     * counts detect holes in wrapped probe chains without probing each entry. */
    uint16_t empty[TAG_COUNT*2+1];empty[0]=0;
    for(unsigned i=0;i<TAG_COUNT*2;i++)
        empty[i+1]=(uint16_t)(empty[i]+(tags[i&(TAG_COUNT-1)].address==0));
    memset(packet_index,0,sizeof packet_index);
    for(unsigned i=0;i<TAG_COUNT;i++) {
        uint32_t a=tags[i].address;
        if(!a || a>=0x200000u || (a&3u))continue;
        unsigned h=slot(a),end=i<h?i+TAG_COUNT:i;
        if(empty[end]!=empty[h])continue;
        uint16_t previous=packet_index[a>>2];
        if(!previous || ((i-h)&(TAG_COUNT-1))<
                        (((unsigned)previous-1-h)&(TAG_COUNT-1)))
            packet_index[a>>2]=(uint16_t)(i+1);
    }
    index_valid=true;
}
static uint32_t fingerprint(const uint32_t *w,int n) {
    uint32_t hash=2166136261u;
    for(int i=0;i<n;i++) hash=(hash^w[i])*16777619u;
    return hash;
}
static bool active(HudKind kind) {
    return kind==HUD_CROSSHAIR ? g_crosshair_scale!=100.0f :
           g_hud_scale!=100.0f || g_hud_position!=0.0f;
}
static bool tagging_radar;
void hud_tag_radar(uint32_t start,uint32_t end) {
    tagging_radar=true;hud_tag_range(start,end,false,0,0);tagging_radar=false;
}
void hud_tag_range(uint32_t start,uint32_t end,bool crosshair,float x,float y) {
    uint32_t a=start&0x1FFFFFFFu,b=end&0x1FFFFFFFu;
    if((a|b)&3u || a>=b || b>0x200000u || b-a>0x40000u) return;
    for(;a<b;) {
        int n=(int)(mem_r32(a)>>24);
        if(n<1 || n>15 || a+4u*(uint32_t)(n+1)>b) return;
        uint32_t w[16];for(int i=0;i<n;i++) w[i]=mem_r32(a+4u+(uint32_t)i*4u);
        unsigned cmd=w[0]>>24;
        /* Only drawing packets; no state commands, uploads or DMA links. */
        if(n>=3 && cmd>=0x20 && cmd<0x80) {
            HudTag tag={HUD_CROSSHAIR,x,y};
            if(!crosshair) {
                /* Native HUD widgets are laid out from their left or right
                 * top corner. Text and every piece of a widget share it. */
                int first=1;
                int px=(int16_t)w[first];
                tag.kind=px<192?HUD_LEFT:HUD_RIGHT;
                tag.x=tag.kind==HUD_LEFT?13.0f:355.0f;tag.y=15.0f;
            }
            if(tagging_radar)tag=(HudTag){HUD_RADAR,67.0f,192.0f};
            uint32_t address=a+4u,h=slot(address);
            for(unsigned probe=0;probe<TAG_COUNT;probe++,h=(h+1)&(TAG_COUNT-1)) {
                PacketTag *t=&tags[h];
                if(!t->address || t->address==address || g_gpu_flip_counter-t->frame>3) {
                    *t=(PacketTag){address,fingerprint(w,n),g_gpu_flip_counter,tag,n};index_valid=false;break;
                }
            }
        }
        a+=4u*(uint32_t)(n+1);
    }
}
static bool lookup(uint32_t address,const uint32_t *w,int n,HudTag *tag,bool active_only) {
    address&=0x1FFFFFFFu;
    if(!address || address>=0x200000u || n<1 || n>15 ||
       (active_only && g_hud_scale==100 && g_hud_position==0 && g_crosshair_scale==100)) return false;
    if(!index_valid)rebuild_index();
    uint16_t found=packet_index[address>>2];
    if(!found)return false;
    const PacketTag *t=&tags[found-1];
    if(t->address!=address || t->words!=n || g_gpu_flip_counter-t->frame>3 ||
       (active_only && !active(t->tag.kind)) || t->fingerprint!=fingerprint(w,n))return false;
    *tag=t->tag;return true;
}
bool hud_lookup(uint32_t a,const uint32_t *w,int n,HudTag *tag) { return lookup(a,w,n,tag,true); }
bool hud_owned(uint32_t a,const uint32_t *w,int n,HudTag *tag) { return lookup(a,w,n,tag,false); }
void hud_transform(const HudTag *tag,float centre,float half_width,float k,float *x,float *y) {
    float scale=(tag->kind==HUD_CROSSHAIR?g_crosshair_scale:g_hud_scale)*0.01f;
    float px=centre+(tag->x-centre)*k;
    *x=px+(*x-px)*scale;
    *y=tag->y+(*y-tag->y)*scale;
    if(tag->kind==HUD_LEFT || tag->kind==HUD_RIGHT || tag->kind==HUD_RADAR) {
        float position=g_hud_position*0.01f;
        float travel=position>=0?half_width*(1.0f-k):half_width*k*0.5f;
        *x+=(tag->kind==HUD_RIGHT?1.0f:-1.0f)*travel*position;
    }
}
