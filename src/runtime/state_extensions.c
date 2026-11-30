/* Length-delimited optional metadata after the unchanged v1 machine payload.
 * Unknown future records are skipped; known malformed/duplicate records fail. */
#include "state_extensions.h"
#include "pgxp.h"
#include "transform.h"
#include "cpu_budget.h"
#include <stdlib.h>
typedef struct {char tag[4];void(*io)(StateIO*);void(*reset)(void);} Extension;
static const Extension extensions[]={
    {{'P','G','X','P'},pgxp_state,pgxp_reset},
    {{'X','F','R','M'},transform_state,transform_reset},
    {{'B','U','D','G'},cpu_budget_state,cpu_budget_reset},
};
void state_extensions_reset(void){for(unsigned i=0;i<sizeof extensions/sizeof*extensions;i++)extensions[i].reset();}
void state_extensions(StateIO*s){
    state_section(s,"EXTS");uint32_t count=sizeof extensions/sizeof*extensions;STATE(s,count);
    if(s->error || count>64){s->error=true;return;}
    if(s->loading) {
        state_extensions_reset();uint64_t seen=0;
        for(uint32_t i=0;i<count && !s->error;i++) {
            char tag[4];uint32_t bytes;state_io(s,tag,4);STATE(s,bytes);
            if(s->error || bytes>(128u<<20) || s->pos>s->size || bytes>s->size-s->pos){s->error=true;return;}
            for(unsigned j=0;j<sizeof extensions/sizeof*extensions;j++)if(!memcmp(tag,extensions[j].tag,4)) {
                if(seen&(1ull<<j)){s->error=true;return;}seen|=1ull<<j;
                StateIO child={.buf=s->buf+s->pos,.size=bytes,.cap=bytes,.loading=true,.rollback=s->rollback};
                extensions[j].io(&child);
                if(child.error || child.pos!=child.size){s->error=true;return;}
                break;
            }
            s->pos+=bytes;
        }
    } else for(unsigned i=0;i<count && !s->error;i++) {
        StateIO child={0};extensions[i].io(&child);
        if(child.error || child.size>(128u<<20)){free(child.buf);s->error=true;return;}
        uint32_t bytes=(uint32_t)child.size;char tag[4];memcpy(tag,extensions[i].tag,4);
        state_io(s,tag,4);STATE(s,bytes);state_io(s,child.buf,bytes);free(child.buf);
    }
}
