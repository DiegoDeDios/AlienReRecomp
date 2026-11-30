#include "atlas_uv.h"
#include <assert.h>
#include <stdio.h>
int main(void){
 for(int x=0;x<256;x++)for(int y=0;y<256;y++) {
  uint8_t u[3]={(uint8_t)x,(uint8_t)x,(uint8_t)x},v[3]={(uint8_t)y,(uint8_t)y,(uint8_t)y};uint32_t coords;
  assert(atlas_constant_axes(u,v,&coords)==(3u<<20));assert((coords>>16 &255)==x && (coords>>24)==y);
  u[2]^=1;assert(atlas_constant_axes(u,v,&coords)==(1u<<21));v[1]^=1;assert(!atlas_constant_axes(u,v,&coords));
 }
 puts("Constant atlas UV: all 65536 exact coordinate pairs, single-axis and varying-axis metadata passed.");return 0;
}
