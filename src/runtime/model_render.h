#pragma once
#include "psx.h"
bool model_render(CPU*c,bool warped);
bool world_quad_render(CPU*c,void(*near)(CPU*,uint32_t,uint32_t));
bool world_quad_budget(CPU*c);
