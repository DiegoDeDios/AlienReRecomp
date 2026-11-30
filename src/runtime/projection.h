/* Horizontal lenses at a 4:3 reference, with Hor+ on wider displays. */
#pragma once
#include <stdbool.h>
#include <stdint.h>

#define PROJECTION_ORIGINAL_FOV 53.130102354156f
#define PROJECTION_FOV_MIN 30.0f
#define PROJECTION_FOV_MAX 130.0f

#ifdef __cplusplus
extern "C" {
#endif

typedef struct ProjectionScale {
    double x, y;
    int32_t x_fp, y_fp; /* same lens in 16.16 for the guest GTE */
} ProjectionScale;

extern bool g_projection_weapon; /* scoped by the player renderer wrapper */
float projection_clamp_fov(float degrees);
void projection_configure(bool modern, float world, float weapon, bool stretched);
void projection_viewport(int width, int height);
ProjectionScale projection_scale(void);
float projection_effective_weapon(float world,float weapon,bool stretched);

#ifdef __cplusplus
}
#endif
