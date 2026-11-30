#include "geometry_clip.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
int main(void){GeometryVertex in[2]={{0,0,-1,0,0,0,0,0},{20,20,2,0,0,255,255,255}},out[2];
assert(geometry_clip_line(in,0,0,100,100,out));assert(out[0].z==1 && out[1].z==2);
assert(out[0].r==170 && out[1].r==255);in[1].z=-2;assert(!geometry_clip_line(in,0,0,100,100,out));
in[0]=(GeometryVertex){-10,10,1};in[1]=(GeometryVertex){30,10,1};assert(geometry_clip_line(in,0,0,20,20,out));assert(out[0].hx==0 && out[1].hx==20);
in[0].hx=NAN;assert(!geometry_clip_line(in,0,0,20,20,out));puts("Line clipping: eye/frustum intersections, endpoint depths, color interpolation and nonfinite rejection passed.");}
