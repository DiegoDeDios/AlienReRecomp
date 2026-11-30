#pragma once
#include <stdbool.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif

#define HUD_SCALE_MIN 50.0f
#define HUD_SCALE_MAX 200.0f
#define CROSSHAIR_SCALE_MIN 0.0f
#define CROSSHAIR_SCALE_MAX 400.0f

typedef enum HudKind { HUD_NONE, HUD_LEFT, HUD_RIGHT, HUD_CROSSHAIR, HUD_RADAR } HudKind;
typedef struct HudTag { HudKind kind; float x, y; } HudTag;

extern float g_hud_scale, g_hud_position, g_crosshair_scale;
float hud_clamp(float value, float lo, float hi, float fallback);
void hud_configure(float scale, float position, float crosshair);
void hud_reset(void);
void hud_preview_begin(void);
void hud_preview_end(void);
/* Tag only packets emitted by the game's HUD/reticle routines. Packet
 * fingerprints and age guard against arena reuse by geometry or menus. */
void hud_tag_range(uint32_t start, uint32_t end, bool crosshair, float x, float y);
void hud_tag_radar(uint32_t start,uint32_t end);
bool hud_lookup(uint32_t address, const uint32_t *words, int n, HudTag *tag);
bool hud_owned(uint32_t address, const uint32_t *words, int n, HudTag *tag);
/* Input x/y already includes the normal widescreen correction. Pivots
 * are native VRAM pixel centres, drawing offset included. */
void hud_transform(const HudTag *tag, float centre, float half_width, float k,
                   float *x, float *y);
#ifdef __cplusplus
}
#endif
