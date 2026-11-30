#include "projection.h"
#include <math.h>

bool g_projection_weapon;

static float world_degrees = PROJECTION_ORIGINAL_FOV;
static float weapon_degrees = PROJECTION_ORIGINAL_FOV;
static int view_width = 384, view_height = 240;
static ProjectionScale world_scale = {1.0, 1.0, 65536, 65536};
static ProjectionScale weapon_scale = {1.0, 1.0, 65536, 65536};

float projection_clamp_fov(float f) {
    if (!isfinite(f)) return PROJECTION_ORIGINAL_FOV;
    return f < PROJECTION_FOV_MIN ? PROJECTION_FOV_MIN :
           f > PROJECTION_FOV_MAX ? PROJECTION_FOV_MAX : f;
}



static ProjectionScale lens(float degrees) {
    /* Native USA gameplay: width 384, H=384 -> tan(HFOV/2)=1/2.
     * Use an exact neutral branch for upstream pixel-for-pixel rollback. */
    double scale = fabs((double)degrees - PROJECTION_ORIGINAL_FOV) < 0.00001 ?
                   1.0 : 0.5 / tan((double)degrees * (3.14159265358979323846 / 360.0));
    double sx = scale, sy = scale;
    return (ProjectionScale){sx, sy, (int32_t)llround(sx * 65536.0),
                                    (int32_t)llround(sy * 65536.0)};
}

static void refresh(void) {
    world_scale = lens(world_degrees);
    weapon_scale = lens(weapon_degrees);
}

void projection_configure(float world, float weapon) {
    world_degrees = projection_clamp_fov(world);
    weapon_degrees = projection_clamp_fov(weapon);
    refresh();
}

void projection_viewport(int width, int height) {
    if (width <= 0 || height <= 0 || (width == view_width && height == view_height)) return;
    view_width = width;
    view_height = height;
    refresh();
}

ProjectionScale projection_scale(void) {
    return g_projection_weapon ? weapon_scale : world_scale;
}
