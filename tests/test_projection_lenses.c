#include "projection.h"
#include <assert.h>
#include <math.h>
int main(void) {
    projection_configure(false,PROJECTION_ORIGINAL_FOV,PROJECTION_ORIGINAL_FOV,false);
    ProjectionScale a=projection_scale();assert(a.x==1 && a.y==1 && a.x_fp==65536);
    projection_configure(false,90,PROJECTION_ORIGINAL_FOV,false);a=projection_scale();assert(fabs(a.x-.5)<1e-6);
    g_projection_weapon=true;a=projection_scale();assert(a.x==1 && a.y==1);
    for(int f=30;f<=130;f++) {
        projection_configure(false,f,f,false);a=projection_scale();assert(isfinite(a.x) && a.x>0);
        assert(fabs(a.x-(double)a.x_fp/65536)<0.500001/65536);
    }
    assert(projection_clamp_fov(NAN)==PROJECTION_ORIGINAL_FOV);
    assert(projection_clamp_fov(0)==30 && projection_clamp_fov(200)==130);
    projection_viewport(384,240);projection_configure(true,90,90,false);a=projection_scale();
    assert(fabs(a.x-.5)<1e-8 && fabs(a.y-(.5*240*4/3/(384*.8)))<1e-8);
    for(int w=256;w<=640;w+=64) {
        projection_viewport(w,240);a=projection_scale();assert(isfinite(a.x) && isfinite(a.y));
    }
    assert(projection_effective_weapon(90,70,true)==70);
    assert(projection_effective_weapon(110,70,true)==90);
    assert(projection_effective_weapon(30,30,true)==30);
    assert(projection_effective_weapon(130,130,true)==130);
    assert(projection_effective_weapon(110,70,false)==70);
    return 0;
}
