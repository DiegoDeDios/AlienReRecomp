#include "settings.h"
#include <stdio.h>
#include <string.h>
const char *platform_data_dir(void) {return ".";}
#define CHECK(x) do {if(!(x)){fprintf(stderr,"line %d: %s\n",__LINE__,#x);return 1;}} while(0)
int main(void) {
    Settings a,b;settings_defaults(&a);char name[64];
    CHECK(!strcmp(bind_key_name(BIND_WHEEL_UP,name,sizeof name),"Mouse Wheel Up"));
    CHECK(!strcmp(bind_key_name(BIND_WHEEL_DOWN,name,sizeof name),"Mouse Wheel Down"));
    a.key[ACT_START][0]=SDL_SCANCODE_APPLICATION;
    a.key[ACT_CROSS][0]=BIND_WHEEL_UP;a.key[ACT_CIRCLE][0]=BIND_WHEEL_DOWN;
    CHECK(settings_save(&a,"wheel-test.ini"));settings_defaults(&b);CHECK(settings_load(&b,"wheel-test.ini"));
    CHECK(b.key[ACT_CROSS][0]==BIND_WHEEL_UP&&b.key[ACT_CIRCLE][0]==BIND_WHEEL_DOWN);
    CHECK(b.key[ACT_START][0]==SDL_SCANCODE_APPLICATION);
    FILE *legacy=fopen("legacy-menu-test.ini","wb");CHECK(legacy);
    fputs("[keyboard]\nstart = Menu\n",legacy);fclose(legacy);
    Settings old;settings_defaults(&old);CHECK(settings_load(&old,"legacy-menu-test.ini"));
#ifdef _WIN32
    CHECK(old.key[ACT_START][0]==SDL_SCANCODE_APPLICATION);
#endif
    SDL_Init(SDL_INIT_VIDEO);
    Settings after;settings_defaults(&after);CHECK(settings_load(&after,"wheel-test.ini"));
    CHECK(after.key[ACT_START][0]==SDL_SCANCODE_APPLICATION);
    CHECK(settings_load(&old,"legacy-menu-test.ini"));
#ifdef _WIN32
    CHECK(old.key[ACT_START][0]==SDL_SCANCODE_APPLICATION);
#endif
    a.key[ACT_START][0]=0;b.key[ACT_START][0]=0;
    InputState in;
    input_read(&b,NULL,INPUT_WHEEL_UP,&in);CHECK((in.buttons&0x4000)!=0&&(in.buttons&0x2000)==0);
    input_read(&b,NULL,INPUT_WHEEL_DOWN,&in);CHECK((in.buttons&0x2000)!=0&&(in.buttons&0x4000)==0);
    input_read(&b,NULL,0,&in);CHECK(in.buttons==0);
    SDL_Quit();remove("wheel-test.ini");remove("legacy-menu-test.ini");
    puts("Wheel: both labels, profile round-trip, independent press and release passed.");return 0;
}
