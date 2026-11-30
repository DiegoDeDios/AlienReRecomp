#pragma once
#include <stdint.h>
/* Flat per-triangle metadata; retain exact constant atlas coordinates. */
static inline uint32_t atlas_constant_axes(const uint8_t u[3],const uint8_t v[3],uint32_t *coordinates) {
    *coordinates=((uint32_t)u[0]<<16)|((uint32_t)v[0]<<24);
    return (u[0]==u[1] && u[1]==u[2] ? 1u<<20:0) |
           (v[0]==v[1] && v[1]==v[2] ? 1u<<21:0);
}
