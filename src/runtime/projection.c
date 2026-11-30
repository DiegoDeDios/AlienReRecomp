#include "projection.h"
#include <math.h>

bool g_projection_weapon;
static bool new_formula, weapon_hybrid;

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



float projection_effective_weapon(float world,float weapon,bool stretched) {
    return projection_clamp_fov(projection_clamp_fov(weapon)+
        (stretched?projection_clamp_fov(world)-90.0f:0.0f));
}

static ProjectionScale lens(float degrees) {
    /* Native USA gameplay: width 384, H=384 -> tan(HFOV/2)=1/2.
     * Use an exact neutral branch for upstream pixel-for-pixel rollback. */
    double scale = fabs((double)degrees - PROJECTION_ORIGINAL_FOV) < 0.00001 ?
                   1.0 : 0.5 / tan((double)degrees * (3.14159265358979323846 / 360.0));
    double sx = scale, sy = scale;
    if (new_formula) {
        /* Native camera matrices include Y*=4/5. Displaying 384x240 at
         * 4:3 then leaves the vertical lens 4% shorter than square-pixel
         * perspective. Normalize that without touching geometry or the
         * view origin. ws_configure independently supplies Hor+ in X.
         * H itself is untouched, preserving the game's lens animations. */
        sx *= (double)view_width / 384.0;
        sy = sx * ((double)view_height * (4.0 / 3.0) / ((double)view_width * 0.8));
    }
    return (ProjectionScale){sx, sy, (int32_t)llround(sx * 65536.0),
                                    (int32_t)llround(sy * 65536.0)};
}

static void refresh(void) {
    world_scale = lens(world_degrees);
    weapon_scale = lens(projection_effective_weapon(world_degrees,weapon_degrees,weapon_hybrid));
}

void projection_configure(bool modern, float world, float weapon, bool stretched) {
    new_formula = modern;
    weapon_hybrid = stretched;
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
