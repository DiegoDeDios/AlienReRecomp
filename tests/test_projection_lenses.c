#include "projection.h"
#include <assert.h>
#include <math.h>
int main(void) {
    projection_configure(PROJECTION_ORIGINAL_FOV,PROJECTION_ORIGINAL_FOV);
    ProjectionScale a=projection_scale();assert(a.x==1 && a.y==1 && a.x_fp==65536);
    projection_configure(90,PROJECTION_ORIGINAL_FOV);a=projection_scale();assert(fabs(a.x-.5)<1e-6);
    g_projection_weapon=true;a=projection_scale();assert(a.x==1 && a.y==1);
    for(int f=30;f<=130;f++) {
        projection_configure(f,f);a=projection_scale();assert(isfinite(a.x) && a.x>0);
        assert(fabs(a.x-(double)a.x_fp/65536)<0.500001/65536);
    }
    assert(projection_clamp_fov(NAN)==PROJECTION_ORIGINAL_FOV);
    assert(projection_clamp_fov(0)==30 && projection_clamp_fov(200)==130);
    return 0;
}
