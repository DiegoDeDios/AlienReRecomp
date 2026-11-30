#include "camera.h"
#include "psx.h"

bool g_cam_mouse_full_pitch;

static int clamp_pitch(int v, int limit) {
    return v < -limit ? -limit : v > limit ? limit : v;
}

bool camera_pitch_adjust(CPU *c, uint32_t player) {
    /* USA player-update call at 800609F0: s1 holds the pitch before look,
     * s0/a1 hold the result after the original +/-600 clamp. Changing both
     * before the builder keeps the camera, aim and saved pitch in sync.
     * Scope + return site also distinguish other callers of this builder. */
    if (!g_cam_mouse_full_pitch || !player || c->r[19] != player ||
        (c->r[31] & 0x1FFFFFFFu) != 0x000609F8u || player != mem_r32(0x800A49E8u) ||
        mem_r32(0x800A48C4u)) return false;
    uint32_t sp = c->r[29];
    if (!mem_r32(sp + 0x94) || /* ordinary free-look enabled for this stance */
        (mem_r32(0x800BDC18u) & 0x01000000u) || /* centre-look action */
        !(mem_r32(0x800BDBF8u) || mem_r32(sp + 0x88))) return false;

    int speed = (int)mem_r8(0x80096BCEu); /* OPTIONS + LOOK SPEED */
    int32_t fs = (int32_t)mem_r32(0x800A86A4u);
    uint32_t rate = (uint32_t)(((speed * 11) >> 2) + 16) * (uint32_t)fs;
    int32_t command = (int32_t)mem_r32(0x800BDBE4u);
    /* Match MIPS mult/mflo/sra including signed floor and 32-bit wrap. */
    int32_t product = (int32_t)((uint32_t)command * rate);
    int delta = product >= 0 ? product / 4096 :
                (int)(-((-(int64_t)product + 4095) / 4096));
    int raw = (int16_t)c->r[17] + delta;
    int original = clamp_pitch(raw, 600);
    if ((int16_t)c->r[5] != original || (int16_t)c->r[16] != original)
        return false; /* an unrelated camera path must retain its own rules */

    int pitch = clamp_pitch(raw, 1024); /* 4096 units = 360 degrees */
    int body = (int16_t)mem_r16(player + 0x3C);
    body = ((body + 2048) & 4095) - 2048;
    /* Body tilt on slopes must not push the actual view past the pole. */
    pitch = clamp_pitch(pitch + body, 1024) - body;
    c->r[5] = c->r[16] = (uint32_t)pitch;
    return true;
}
