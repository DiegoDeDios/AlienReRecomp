#pragma once
#include "psx.h"
uint32_t guest_geometry_instruction(CPU*c,uint32_t pc,uint32_t instruction);
int guest_model_begin(CPU*c);
void guest_model_end(int previous);
