#include "pgxp.h"
#include "psx.h"
#include "transform.h"
#include "state_extensions.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
uint32_t g_cycle_scale=10;
int main(void){g_pgxp=true;CPU c={0};g_cpu=&c;
mem_w32(0x100,123);pgxp_gte_push(12.25,33.5,4,123);pgxp_swc2(0x100,14);
mem_w32(0x200,10);transform_memory_set32(0x200,10.25);
StateIO saved={0};state_extensions(&saved);assert(!saved.error);
state_extensions_reset();PgxpVtx v;assert(!pgxp_lookup(0x100,123,&v));assert(transform_memory32(0x200)==10);
StateIO load={.buf=saved.buf,.size=saved.size,.cap=saved.size,.loading=true};state_extensions(&load);assert(!load.error && load.pos==load.size);
assert(pgxp_lookup(0x100,123,&v) && v.x==12.25f && v.y==33.5f);assert(transform_memory32(0x200)==10.25);
StateIO truncated={.buf=saved.buf,.size=saved.size-1,.loading=true};state_extensions(&truncated);assert(truncated.error);
/* A future unknown optional record is bounded and skipped. */
unsigned char unknown[]={ 'E','X','T','S',1,0,0,0,'U','N','K','N',1,0,0,0,42};
StateIO future={.buf=unknown,.size=sizeof unknown,.loading=true};state_extensions(&future);assert(!future.error && future.pos==future.size);
unknown[12]=255;future.pos=0;state_extensions(&future);assert(future.error);
free(saved.buf);puts("Precision state: metadata round-trip, raw validity, legacy reset, truncation and unknown-record bounds passed.");}
