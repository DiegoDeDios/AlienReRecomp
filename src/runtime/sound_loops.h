#pragma once
#include <stdint.h>

/* Indices of older anonymous spatial loops with the same emitter key. */
unsigned sound_loop_duplicates(uint32_t manager, uint8_t indices[96]);
