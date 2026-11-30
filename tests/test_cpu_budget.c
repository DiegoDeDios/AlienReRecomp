#include "cpu_budget.h"
#include "psx.h"
#include "savestate.h"
#include <stdio.h>
#include <stdlib.h>
uint32_t g_cycle_scale;
int g_log_level;
void log_msg(int l,const char *s,const char *f,...){(void)l;(void)s;(void)f;}
#define CHECK(x) do{if(!(x)){fprintf(stderr,"line %d: %s (scale %u)\n",__LINE__,#x,g_cycle_scale);exit(1);}}while(0)
static void frame(CPU *c,int64_t cycles){cpu_budget_wait_end(c);c->cycles+=cycles;cpu_budget_wait_begin(c);}
int main(void) {
 CPU c={0};c.r[31]=0x8001fc6c;
 cpu_budget_configure(10,false);frame(&c,1000000);CHECK(g_cycle_scale==10);
 cpu_budget_configure(32,true);frame(&c,1000000);CHECK(g_cycle_scale==32);
 cpu_budget_configure(10,true);frame(&c,100000);CHECK(g_cycle_scale==10);
 frame(&c,900000);CHECK(g_cycle_scale<10 && g_cycle_scale>=4);
 StateIO saved={0};cpu_budget_state(&saved);CHECK(!saved.error);
 unsigned original_boost=g_cycle_scale;
 cpu_budget_configure(10,true);CHECK(g_cycle_scale==10);
 StateIO load=saved;load.loading=true;load.pos=0;cpu_budget_state(&load);CHECK(!load.error && g_cycle_scale==original_boost);
 cpu_budget_configure(10,false);load=saved;load.loading=true;load.pos=0;cpu_budget_state(&load);CHECK(!load.error && g_cycle_scale==10);
 cpu_budget_configure(10,true);load=saved;load.loading=true;load.pos=0;cpu_budget_state(&load);free(saved.buf);
 unsigned boosted=g_cycle_scale;
 for(int i=0;i<29;i++)cpu_budget_host_time(16000000);CHECK(g_cycle_scale==boosted);
 cpu_budget_host_time(16000000);CHECK(g_cycle_scale==boosted+1);
 for(int i=0;i<10000;i++){frame(&c,1000);cpu_budget_host_time(1000000);CHECK(g_cycle_scale>=4 && g_cycle_scale<=10);}
 CHECK(g_cycle_scale==10);
 cpu_budget_configure(10,true);c.r[31]=0x1234;frame(&c,900000);CHECK(g_cycle_scale==10);
 c.r[31]=0x1fc6c;cpu_budget_reset();frame(&c,900000);CHECK(g_cycle_scale<10);
 cpu_budget_configure(4,true);frame(&c,3000000);CHECK(g_cycle_scale==4);
 puts("Adaptive budget: original/off, pressure headroom, scoped frame fence, host overload, recovery and ceiling passed.");
 return 0;
}
