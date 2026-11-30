#include "automap.h"
#include "savestate.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef struct{uint32_t id,seen;} Section;
int main(void){uint32_t version=1;Section data[128]={0};data[2]=(Section){1234,0x00ff0033};data[120]=(Section){5678,0x80000001};
StateIO fixture={0};STATE(&fixture,version);STATE(&fixture,data);StateIO in={.buf=fixture.buf,.size=fixture.size,.loading=true};automap_state(&in);assert(!in.error);
StateIO out={0};automap_state(&out);assert(!out.error && out.size==fixture.size && !memcmp(out.buf,fixture.buf,out.size));
automap_state_reset();StateIO clean={0};automap_state(&clean);memset(data,0,sizeof data);assert(!memcmp(clean.buf+4,data,sizeof data));
in.pos=0;automap_state(&in);StateIO restored={0};automap_state(&restored);assert(!memcmp(restored.buf,fixture.buf,fixture.size));
free(fixture.buf);free(out.buf);free(clean.buf);free(restored.buf);puts("Automap state: multiple-section room bits, legacy reset and exact round-trip passed.");}
