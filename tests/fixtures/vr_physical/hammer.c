
#include <stdint.h>
#include <math.h>
#include <string.h>
#include <stdio.h>
#include <assert.h>
#include "hammer_pose.h"
typedef struct {int valid;float squeeze,trigger;} HookshotVrHand;
enum {HOS_PAD_LSHOULDER=9,HOS_PAD_RSHOULDER=10,HOS_PAD_LTRIGGER=15,HOS_PAD_RTRIGGER=16};
static int selected=1;
int hos_vr_hammer_selected(void){return selected;}
static int shoulder_mask,other_mask;
static int codex_hammer_other_grab(int k){return (other_mask>>k)&1;}
static int codex_hammer_menu_grab(const HookshotVrHand*h,int k){return (shoulder_mask>>k)&1;}
static int rx_option(int k,int d){return k==1014?1:d;}
#include "hammer_input.inc"
static float determinant(float*r){return r[0]*(r[4]*r[8]-r[5]*r[7])-r[1]*(r[3]*r[8]-r[5]*r[6])+r[2]*(r[3]*r[7]-r[4]*r[6]);}
int main(void){
 float main[3]={0,0,0},off[3]={0,0,.4f},r0[9]={1,0,0,0,1,0,0,0,1},o[3],r[9];int64_t now=1000000000;
 CodexHammerPose s={0};
 assert(codex_hammer_pose(&s,main,r0,off,1,0,now,o,r)&&!s.two);
 assert(fabsf(o[2]+.05f)<1e-5f&&fabsf(determinant(r)-1)<1e-5f);
 assert(fabsf(r[0]-.258819f)<1e-5f&&fabsf(r[3]+.965926f)<1e-5f); // clockwise 75-degree head roll
 assert(codex_hammer_pose(&s,main,r0,off,1,1,now+16000000,o,r)&&s.two);
 assert(fabsf(s.support_along-.45f)<.00001f); // model origin is 5cm below primary grip
 off[0]=.3f;off[2]=.3f;
 codex_hammer_pose(&s,main,r0,off,1,1,now+32000000,o,r);assert(s.two&&r[2]>0&&r[2]<.71f);
 assert(fabsf(determinant(r)-1)<1e-5f);
 codex_hammer_pose(&s,main,r0,off,1,0,now+48000000,o,r);assert(!s.two);
 off[0]=2;codex_hammer_pose(&s,main,r0,off,1,1,now+64000000,o,r);assert(!s.two);
 // Once latched, spacing/weight mismatch cannot detach the support grip.
 off[0]=0;off[2]=.4f;codex_hammer_pose(&s,main,r0,off,1,1,now+80000000,o,r);assert(s.two);
 off[0]=2;codex_hammer_pose(&s,main,r0,off,1,1,now+96000000,o,r);assert(s.two);
 off[0]=off[2]=0;codex_hammer_pose(&s,main,r0,off,1,1,now+112000000,o,r);assert(s.two);
 codex_hammer_pose(&s,main,r0,off,1,0,now+128000000,o,r);assert(!s.two);
 // Grab the displayed shaft even when inertia/contact has rotated it away from the controller's axis.
 CodexHammerPose visible={0};float shown_o[3]={0,0,0},shown_r[9]={0,0,1,0,1,0,-1,0,0},near_handle[3]={.4f,0,0};
 assert(codex_hammer_latch_visible(&visible,shown_o,shown_r,near_handle)&&visible.two&&fabsf(visible.support_along-.4f)<.0001f);
 // Gaps reset inertia rather than interpolate stale tracking poses.
 float turned[9]={0,0,1,0,1,0,-1,0,0};
 codex_hammer_pose(&s,main,turned,off,0,0,now+1000000000,o,r);assert(fabsf(r[2]-1)<1e-5f);
 // FPS-independent exponential inertia at 30/60/90 updates per second.
 float end[3];int rates[3]={30,60,90};
 for(int i=0;i<3;i++){memset(&s,0,sizeof s);codex_hammer_pose(&s,main,r0,off,0,0,now,o,r);
 for(int j=1;j<=rates[i];j++)codex_hammer_pose(&s,main,turned,off,0,0,now+(int64_t)(j*1000000000LL/rates[i]),o,r);
 end[i]=r[2];assert(end[i]>.99f);}
 // Two hands are substantially faster than one, and wrist yaw through the
 // old projection singularity cannot flip the hammer head sideways.
 CodexHammerPose single={0},dual={0};float solo[9],pair[9];off[0]=0;off[2]=.4f;
 codex_hammer_pose(&single,main,r0,off,1,0,now,o,solo);
 codex_hammer_pose(&dual,main,r0,off,1,1,now,o,pair);
 codex_hammer_pose(&single,main,turned,off,1,0,now+16000000,o,solo);
 off[0]=.35f;off[2]=.15f;codex_hammer_pose(&dual,main,turned,off,1,1,now+16000000,o,pair);
 assert(pair[2]>solo[2]*4);
 memset(&dual,0,sizeof dual);off[0]=0;off[2]=.4f;
 codex_hammer_pose(&dual,main,r0,off,1,1,now,o,r);
 for(int j=1;j<=180;j++){
  float angle=j*3.14159265f/180,yr[9]={cosf(angle),0,sinf(angle),0,1,0,-sinf(angle),0,cosf(angle)},previous[3];
  memcpy(previous,dual.x,sizeof previous);
  codex_hammer_pose(&dual,main,yr,off,1,1,now+j*11111111LL,o,r);
  assert(codex_hammer_dot(previous,dual.x)>.998f&&fabsf(determinant(r)-1)<.0001f);
 }
 // Primary hand grip draws once, offhand release never drops main grip.
 HookshotVrHand h[2]={{1,0,0},{1,.9f,0}};uint64_t raw=~0ULL;
 assert(codex_hammer_input(h,1,now,&raw)==1&&!(raw&(1ULL<<16)));
 h[0].squeeze=.9f;raw=~0ULL;assert(codex_hammer_input(h,1,now+200000000,&raw)==1);
 assert(!(raw&((1ULL<<15)|(1ULL<<16)|(1ULL<<9)|(1ULL<<10))));
 h[0].squeeze=0;assert(codex_hammer_input(h,1,now+220000000,&raw)==1);
 h[1].squeeze=0;assert(codex_hammer_input(h,1,now+240000000,&raw)==-1);
 h[0].squeeze=.9f;assert(codex_hammer_input(h,1,now+260000000,&raw)==0);
 selected=0;assert(codex_hammer_input(h,1,now+280000000,&raw)==-1);
 selected=1;assert(codex_hammer_input(h,1,now+300000000,&raw)==-1);
 // Releasing left primary while right support is held must consume the old grip.
 selected=1;shoulder_mask=0;h[0].squeeze=h[1].squeeze=0;codex_hammer_input(h,1,now+400000000,&raw);
 h[0].squeeze=.9f;codex_hammer_input(h,1,now+420000000,&raw);
 h[1].squeeze=.9f;codex_hammer_input(h,1,now+440000000,&raw);
 h[0].squeeze=0;raw=~0ULL;assert(codex_hammer_input(h,1,now+460000000,&raw)==-1&&hos_vr_hammer_grips_busy());
 assert(!(raw&((1ULL<<9)|(1ULL<<10)|(1ULL<<15)|(1ULL<<16))));
 h[1].squeeze=0;codex_hammer_input(h,1,now+480000000,&raw);assert(!hos_vr_hammer_grips_busy());
 // A deliberate shoulder grab starts the menu gesture, not a new hammer hold.
 shoulder_mask=2;h[1].squeeze=.9f;assert(codex_hammer_input(h,1,now+500000000,&raw)==-1);
 // Belt ocarina owns a fresh grab even with the hammer selected.
 shoulder_mask=0;h[0].squeeze=h[1].squeeze=0;codex_hammer_input(h,1,now+520000000,&raw);
 other_mask=2;h[1].squeeze=.9f;assert(codex_hammer_input(h,1,now+540000000,&raw)==-1);
 other_mask=0;assert(codex_hammer_input(h,1,now+560000000,&raw)==-1);
 puts("PASS hammer: handle-only second grip, two-hand aim, release, distant hand rejection, orthonormal pose, bounded inertia/tracking reset, 30/60/90Hz, primary grip/draw/input isolation");
}
