#include "hud.h"
#include "psx.h"
#include <math.h>
#include <assert.h>
#include <stdio.h>
uint64_t g_gpu_flip_counter;
int main(void){hud_configure(NAN,INFINITY,100);assert(g_hud_scale==100 && g_hud_position==0);
hud_configure(150,0,100);HudTag t={HUD_LEFT,13,15};float x=23,y=25;hud_transform(&t,192,184,1,&x,&y);assert(x==28 && y==30);
mem_w32(0x1000,3u<<24);mem_w32(0x1004,0x40ffffff);mem_w32(0x1008,0x00100020);mem_w32(0x100c,0x00100030);
hud_tag_range(0x1000,0x1010,false,0,0);uint32_t words[3]={0x40ffffff,0x00100020,0x00100030};HudTag tag;
assert(hud_owned(0x1004,words,3,&tag) && tag.kind==HUD_LEFT);words[0]^=1;assert(!hud_owned(0x1004,words,3,&tag));words[0]^=1;
g_gpu_flip_counter=4;assert(!hud_owned(0x1004,words,3,&tag));hud_reset();assert(!hud_owned(0x1004,words,3,&tag));
puts("HUD layout: finite defaults, widget scale, scoped fingerprints, aging and reset passed.");}
