#include "settings.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
double fov_original_deg(double k) {return 2*atan(.5/k)*180/3.141592653589793;}
int main(void) {
    Settings s;settings_defaults(&s);assert(s.world_fov==PROJECTION_ORIGINAL_FOV && s.weapon_fov==s.world_fov);
    FILE *f=fopen("fov-test.ini","w");assert(f);
    fputs("[video]\nwidescreen = true\naspect = 16:9\nfov = 90\n",f);fclose(f);
    assert(settings_load(&s,"fov-test.ini"));assert(fabs(s.world_fov-73.739795)<.0001);
    s.world_fov=110;s.weapon_fov=70;assert(settings_save(&s,"fov-test.ini"));
    settings_defaults(&s);assert(settings_load(&s,"fov-test.ini"));assert(s.world_fov==110 && s.weapon_fov==70);
    f=fopen("fov-test.ini","w");assert(f);fputs("[video]\nworld_fov = nan\nweapon_fov = 200\n",f);fclose(f);
    assert(settings_load(&s,"fov-test.ini"));assert(s.world_fov==PROJECTION_ORIGINAL_FOV && s.weapon_fov==130);
    remove("fov-test.ini");puts("FOV migration, persistence and bounds: ok");return 0;
}
