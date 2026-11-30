#include "camera.h"
#include "psx.h"
#include <stdlib.h>
#define CHECK(x) do { if (!(x)) { fprintf(stderr,"line %d: %s\n",__LINE__,#x); return 1; } } while(0)
#define PLAYER 0x80010000u
#define STACK 0x801F0000u

static CPU prepare(int previous, int command, int body) {
    CPU c={0};
    mem_w32(0x800A49E8,PLAYER); mem_w32(0x800A48C4,0);
    mem_w32(0x800A86A4,1); mem_w32(0x80096BCC,8u<<16); /* look rate 38 */
    mem_w32(0x800BDBE4,(uint32_t)command); mem_w32(0x800BDBF8,1);
    mem_w32(0x800BDC18,0); mem_w32(STACK+0x94,2); mem_w32(STACK+0x88,0);
    mem_w32(PLAYER+0x3C,(uint16_t)body);
    c.r[19]=PLAYER;c.r[29]=STACK;c.r[31]=0x800609F8;
    c.r[17]=(uint32_t)previous;
    int product=command*38;
    int raw=previous+(product>=0?product/4096:-((-product+4095)/4096));
    c.r[5]=c.r[16]=(uint32_t)(raw<-600?-600:raw>600?600:raw);
    return c;
}

int main(void) {
    CHECK(!g_cam_mouse_full_pitch); /* default */
    CPU c=prepare(590,4096,0),before=c;
    CHECK(!camera_pitch_adjust(&c,PLAYER)&&!memcmp(&c,&before,sizeof(c)));
    g_cam_mouse_full_pitch=true;
    CHECK(camera_pitch_adjust(&c,PLAYER)&&c.r[5]==628&&c.r[16]==628);
    c=prepare(590,4096,0);c.r[31]=0x000609F8;
    CHECK(camera_pitch_adjust(&c,PLAYER)&&c.r[5]==628);
    c=prepare(590,4096,0);c.r[31]=0xA00609F8;
    CHECK(camera_pitch_adjust(&c,PLAYER)&&c.r[5]==628);
    c=prepare(1000,4096,0);CHECK(camera_pitch_adjust(&c,PLAYER)&&(int)c.r[5]==1024);
    c=prepare(-1000,-4096,0);CHECK(camera_pitch_adjust(&c,PLAYER)&&(int)c.r[5]==-1024);
    c=prepare(1024,0,0);CHECK(camera_pitch_adjust(&c,PLAYER)&&(int)c.r[5]==1024);
    c=prepare(-1024,4096,0);CHECK(camera_pitch_adjust(&c,PLAYER)&&(int)c.r[5]==-986);
    c=prepare(0,-1,0);CHECK(camera_pitch_adjust(&c,PLAYER)&&(int)c.r[5]==-1);
    c=prepare(1000,4096,100);CHECK(camera_pitch_adjust(&c,PLAYER)&&(int)c.r[5]==924);
    c=prepare(-1000,-4096,-100);CHECK(camera_pitch_adjust(&c,PLAYER)&&(int)c.r[5]==-924);
    c=prepare(-1000,-4096,4095);CHECK(camera_pitch_adjust(&c,PLAYER)&&(int)c.r[5]==-1023);
    /* Never change another caller, object, demo or scripted camera path. */
    for(int guard=0;guard<8;guard++) {
        c=prepare(1000,4096,0);
        switch(guard) {
        case 0:c.r[31]++;break;
        case 1:c.r[19]++;break;
        case 2:mem_w32(0x800A48C4,1);break;
        case 3:mem_w32(STACK+0x94,0);break;
        case 4:mem_w32(0x800BDC18,0x01000000);break;
        case 5:mem_w32(0x800BDBF8,0);break;
        case 6:c.r[5]++;break;
        case 7:mem_w32(0x800A49E8,0);break;
        }
        before=c;
        CHECK(!camera_pitch_adjust(&c,PLAYER)&&!memcmp(&c,&before,sizeof(c)));
    }
    /* Repeated movement reaches a pole, stays there, then reverses without
     * wrapping or accumulating extra motion at the clamp. */
    int pitch=0;
    for(int i=0;i<100;i++) {c=prepare(pitch,4096,0);CHECK(camera_pitch_adjust(&c,PLAYER));pitch=(int)c.r[5];}
    CHECK(pitch==1024);
    for(int i=0;i<100;i++) {c=prepare(pitch,-4096,0);CHECK(camera_pitch_adjust(&c,PLAYER));pitch=(int)c.r[5];}
    CHECK(pitch==-1024);
    c=prepare(pitch,4096,0);CHECK(camera_pitch_adjust(&c,PLAYER)&&(int)c.r[5]==-986);
    puts("Camera pitch: vanilla preserved, +/-90 poles, reversal, body tilt, and scoped view/aim updates passed.");
    return 0;
}
