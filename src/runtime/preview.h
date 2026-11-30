#pragma once
#include "psx.h"
extern bool g_preview_rendering;
void preview_capture(CPU*c,uint32_t address);
void preview_finish(uint32_t address);
void preview_request(void);
bool preview_ready(void);
bool preview_refresh(void);
void preview_end(void);
