#include "settings.h"
#include <stdio.h>
#include <string.h>
const char *platform_data_dir(void) { return "."; }
#define CHECK(x) do {if(!(x)){fprintf(stderr,"line %d: %s\n",__LINE__,#x);return 1;}}while(0)
int main(void) {
    Settings a,b;settings_defaults(&a);
    ColorAdjust neutral=color_adjust_default();
    CHECK(!memcmp(&a.color,&neutral,sizeof neutral));
    const char *file="color-test-config.ini";
    FILE *f=fopen(file,"w");CHECK(f);fputs("[video]\ninternal_scale=5\n",f);fclose(f);
    CHECK(settings_load(&a,file));CHECK(a.internal_scale==5);
    CHECK(!memcmp(&a.color,&neutral,sizeof neutral)); /* old profiles */
    a.color=(ColorAdjust){-17,1.35f,125,65};
    CHECK(settings_save(&a,file));settings_defaults(&b);CHECK(settings_load(&b,file));
    CHECK(!memcmp(&a.color,&b.color,sizeof a.color));
    CHECK(b.internal_scale==5 && b.pgxp==a.pgxp);
    const char *invalid[]={
        "brightness=nan\ngamma=inf\ncontrast=-inf\nsaturation=nan\n",
        "brightness=-500\ngamma=-1\ncontrast=-10\nsaturation=-2\n",
        "brightness=500\ngamma=500\ncontrast=500\nsaturation=500\n"};
    ColorAdjust expected[]={{0,1,100,100},{-100,.5f,0,0},{100,3,200,200}};
    for(int i=0;i<3;i++) {
        f=fopen(file,"w");CHECK(f);fputs("[video]\n",f);fputs(invalid[i],f);fclose(f);
        settings_defaults(&b);CHECK(settings_load(&b,file));
        CHECK(!memcmp(&b.color,expected+i,sizeof b.color));
    }
    /* Programmatic non-finite values are sanitized before saving too. */
    a.color=(ColorAdjust){NAN,INFINITY,-INFINITY,NAN};CHECK(settings_save(&a,file));
    settings_defaults(&b);CHECK(settings_load(&b,file));CHECK(!memcmp(&b.color,&neutral,sizeof neutral));
    remove(file);puts("Colour settings: neutral migration, persistence, bounds and finite values OK");return 0;
}
