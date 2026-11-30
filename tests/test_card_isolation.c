#include "memcard.h"
#include "savestate.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
const char*platform_data_dir(void);
static int disk_byte(const char*name){char path[1200];snprintf(path,sizeof path,"%s/%s",platform_data_dir(),name);FILE*f=fopen(path,"rb");assert(f);assert(!fseek(f,64*128,SEEK_SET));int n=fgetc(f);fclose(f);return n;}
int main(void){assert(getenv("TEST_CARD_DIR"));memcard_init_all();uint8_t data[128]={11};memcard_sector_io(0,64,data,true);memcard_flush(0);assert(disk_byte("memcard0.mcr")==11);
StateIO saved={0};memcard_state(&saved);assert(!saved.error);
data[0]=22;memcard_sector_io(0,64,data,true);memcard_flush(0);assert(disk_byte("memcard0.mcr")==22);
StateIO load={.buf=saved.buf,.size=saved.size,.loading=true};memcard_state(&load);assert(!load.error);
memcard_sector_io(0,64,data,false);assert(data[0]==11);data[0]=33;memcard_sector_io(0,64,data,true);memcard_flush(0);
assert(disk_byte("memcard0.mcr")==22 && disk_byte("quicksave-card0.mcr")==33);
load.pos=0;load.rollback=true;memcard_state(&load);assert(!load.error);data[0]=44;memcard_sector_io(0,64,data,true);memcard_flush(0);assert(disk_byte("memcard0.mcr")==44);
free(saved.buf);puts("Virtual cards: embedded image, original-file protection, forked flush and rollback routing passed.");}
