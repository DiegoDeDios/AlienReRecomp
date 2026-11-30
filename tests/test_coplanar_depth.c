#include "geometry_clip.h"
#include <stdio.h>
#include <math.h>
#include <string.h>
#define CHECK(x) do { if(!(x)){fprintf(stderr,"line %d: %s\n",__LINE__,#x);return 1;} }while(0)
static int analytic_depth(void) {
    /* Different points on the same plane must yield the same float
     * coefficients, despite the eventual float vertex/w representation. */
    const double xy[6][2]={{20,30},{300,25},{15,220},{80,70},{240,60},{70,190}};
    GeometryVertex p[6]={0};const double a=0.0000024,b=-0.0000019,c=0.0007;
    for(int i=0;i<6;i++) {
        double x=xy[i][0],y=xy[i][1],z=1/(a*x+b*y+c);
        p[i]=(GeometryVertex){.hx=x*z,.hy=y*z,.z=z};
    }
    float first[3],second[3];CHECK(geometry_depth_plane(p,first));
    CHECK(geometry_depth_plane(p+3,second));CHECK(!memcmp(first,second,sizeof first));
    for(int i=0;i<6;i++) {
        double depth=first[0]*xy[i][0]+first[1]*xy[i][1]+first[2];
        CHECK(fabs(depth-0.5/p[i].z)<1e-10);
    }
    GeometryVertex edge[3]={{0,0,1},{1,1,1},{2,2,1}};
    CHECK(!geometry_depth_plane(edge,first));CHECK(first[0]==0&&first[1]==0&&first[2]==0);
    edge[0].hx=NAN;CHECK(!geometry_depth_plane(edge,first));
    return 0;
}
int main(void){int status=analytic_depth();if(!status)puts("Coplanar depth: tessellation-invariant coefficients, fragment values, degenerate and non-finite fallbacks passed.");return status;}
