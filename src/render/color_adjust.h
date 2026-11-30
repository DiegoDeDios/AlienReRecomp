/* Display-only colour controls. Never applied to VRAM or scene feedback. */
#pragma once
#include <math.h>

#define COLOR_BRIGHTNESS_MIN (-100.0f)
#define COLOR_BRIGHTNESS_MAX 100.0f
#define COLOR_GAMMA_MIN 0.5f
#define COLOR_GAMMA_MAX 3.0f
#define COLOR_FACTOR_MIN 0.0f
#define COLOR_FACTOR_MAX 200.0f

typedef struct ColorAdjust {
    float brightness;              /* additive percent; neutral 0 */
    float gamma;                   /* display exponent; neutral 1 */
    float contrast, saturation;    /* percent; neutral 100 */
} ColorAdjust;

static inline ColorAdjust color_adjust_default(void) {
    return (ColorAdjust){0,1,100,100};
}
static inline float color_adjust_limit(float x,float lo,float hi,float fallback) {
    return !isfinite(x)?fallback:x<lo?lo:x>hi?hi:x;
}
static inline ColorAdjust color_adjust_clamp(ColorAdjust c) {
    c.brightness=color_adjust_limit(c.brightness,COLOR_BRIGHTNESS_MIN,COLOR_BRIGHTNESS_MAX,0);
    c.gamma=color_adjust_limit(c.gamma,COLOR_GAMMA_MIN,COLOR_GAMMA_MAX,1);
    c.contrast=color_adjust_limit(c.contrast,COLOR_FACTOR_MIN,COLOR_FACTOR_MAX,100);
    c.saturation=color_adjust_limit(c.saturation,COLOR_FACTOR_MIN,COLOR_FACTOR_MAX,100);
    return c;
}
