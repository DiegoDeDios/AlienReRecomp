#version 450
#extension GL_GOOGLE_include_directive : require
// Display area of VRAM to the window: 15-bit (filtered) or 24-bit (MDEC
// movies, reassembled from raw VRAM bytes).
layout(location = 0) in vec2 v_uv;
layout(location = 0) out vec4 o_col;
layout(set = 2, binding = 0) uniform sampler2D vram;
layout(set = 3, binding = 0) uniform DUni { vec4 rect; float scale; uint rgb24; float pad0; float pad1; vec4 color; } u;
#include "common.glsl"

// Applied once, only at presentation. Alpha, raw VRAM and framebuffer
// feedback stay intact. The identity route is exactly the original image.
vec3 adjust_color(vec3 c) {
    if (all(equal(u.color, vec4(0.0,1.0,1.0,1.0)))) return c;
    float luma = dot(c, vec3(0.2126,0.7152,0.0722));
    c = mix(vec3(luma),c,u.color.w);
    c = (c-0.5)*u.color.z+0.5+u.color.x;
    c = clamp(c,0.0,1.0);
    return pow(c,vec3(u.color.y));
}

void main() {
    if (u.rgb24 != 0u) {
        uint px = uint(v_uv.x * u.rect.z), py = uint(v_uv.y * u.rect.w);
        uint bo = uint(u.rect.x) * 2u + px * 3u;
        uint y = uint(u.rect.y) + py;
        uint w0 = vram16(vram, uvec2(bo / 2u, y), u.scale);
        uint w1 = vram16(vram, uvec2(bo / 2u + 1u, y), u.scale);
        uint v = w0 | (w1 << 16);
        uint sh = (bo & 1u) * 8u;
        o_col = vec4(float((v >> sh) & 255u), float((v >> (sh + 8u)) & 255u),
                     float((v >> (sh + 16u)) & 255u), 255.0) / 255.0;
        o_col.rgb = adjust_color(o_col.rgb);
        return;
    }
    vec2 p = (u.rect.xy + v_uv * u.rect.zw) / vec2(1024.0, 512.0);
    vec4 c = texture(vram, p);
    o_col = vec4(adjust_color(c.rgb), 1.0);
}
