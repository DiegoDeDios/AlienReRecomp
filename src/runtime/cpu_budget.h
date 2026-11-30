#pragma once
#include "recomp.h"
#include <stdbool.h>
void cpu_budget_configure(uint32_t scale,bool enabled);
void cpu_budget_host_time(uint64_t ns);
void cpu_budget_wait_begin(CPU *c);
void cpu_budget_wait_end(CPU *c);
void cpu_budget_reset(void);
struct StateIO;
void cpu_budget_state(struct StateIO *s);
