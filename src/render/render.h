/*
 * Presentation and hardware rendering (SDL3 GPU API: Metal on macOS,
 * Vulkan / D3D12 elsewhere).
 */
#pragma once
#include <SDL3/SDL.h>
#include <stdbool.h>
#include "color_adjust.h"
#include <stdint.h>

#include "shader_blob.h"

#ifdef __cplusplus
extern "C" {
#endif

/* GPU device and shaders for the platform's graphics API (gpu_device.c);
 * g_render_driver: "auto", "vulkan" or "direct3d12" (ignored on macOS) */
extern const char *g_render_driver;
SDL_GPUDevice *render_create_device(void);
/* the game renderer's shaders: Direct3D 12 is only chosen if they compile */
void render_require_shaders(const ShaderBlob *const *blobs, const SDL_GPUShaderStage *stages, int n);
SDL_GPUShader *render_create_shader(SDL_GPUDevice *dev, const ShaderBlob *b,
                                    SDL_GPUShaderStage stage, int samplers, int uniforms);
/* HLSL -> DXBC for Direct3D 12 (Windows: d3dcompiler_47.dll); result is
 * freed with SDL_free */
bool render_hlsl_available(void);
void *render_compile_hlsl(const char *src, const char *profile, size_t *size);

typedef struct RenderConfig {
    int scale;          /* internal resolution multiplier (1 = native) */
    bool software;      /* use the software rasterizer, GPU only presents */
    bool headless;      /* no window: render offscreen (screenshots) */
    bool smooth;        /* linear filtering when scaling to the window */
    bool vsync;         /* present with vsync (no tearing) */
    bool vsync_paced;   /* one frame in flight: vsync paces emulation */
} RenderConfig;

bool render_init(SDL_Window *win, const RenderConfig *cfg);
void render_shutdown(void);
/* Draw the current display area to the window (or offscreen target). */
void render_present(void);
/* Read back the last presented display image as RGB24 (caller frees). */
bool render_capture(uint8_t **rgb, int *w, int *h);
const char *render_device_name(void);

/* In-game overlay: drawn on top of the game image in every window
 * presentation (cmd has no pass open; target holds the game image). */
typedef void (*RenderOverlayFn)(SDL_GPUCommandBuffer *cmd, SDL_GPUTexture *target,
                                int w, int h);
void render_set_overlay(RenderOverlayFn fn);
/* A replacement image for the hardware renderer, RGBA with alpha premultiplied:
 * returns its number for image_quad, or -1 */
int render_add_image(const void *rgba, int w, int h, int pitch);
/* load replacements.ini and its images from a folder, if it has one (texpack.c) */
void render_load_texture_pack(const char *dir);
SDL_GPUDevice *render_gpu_device(void);
SDL_GPUTextureFormat render_window_format(void);
/* Read back the window contents (game image + overlay) at the window's
 * pixel size as RGB24 (caller frees). */
bool render_capture_window(uint8_t **rgb, int *w, int *h);
/* Settings that can change while the game runs. */
void render_set_smooth(bool smooth);
void render_set_color(ColorAdjust color);
/* Keep showing the current frame at its current aspect ratio (paused game
 * under the overlay) even if the widescreen settings change meanwhile. */
void render_hold_display_aspect(bool hold);

#ifdef __cplusplus
}
#endif
