
#include <stdint.h>
#include <string.h>
#include <math.h>
#include <stdio.h>
#include <assert.h>
struct HookshotVrHand {
    int valid;                     // tracked this frame
    float grip_q[4], grip_p[3];    // the grip pose: where the hand holds things (x y z w; metres)
    float aim_q[4], aim_p[3];      // the aim pose: a pointing ray along its -z
    float lin_vel[3], ang_vel[3];  // the grip's velocity (m/s) and spin (rad/s), for throws
    float trigger, squeeze;        // 0..1
    float stick[2];                // -1..1, x right, y forward
    uint32_t buttons;              // HOOKSHOT_VR_BTN_*
};
struct HookshotVrHands {
    uint32_t seq;                  // a new number each headset frame
    HookshotVrHand hand[2];        // 0 left, 1 right
};

static int rx_option(int k,int d){return 1;}
static volatile uint32_t codex_climb_verb;
int hos_vr_climb_active(void){return rx_option(1017,0)&&(__atomic_load_n(&codex_climb_verb,__ATOMIC_ACQUIRE)==0x46||__atomic_load_n(&codex_climb_verb,__ATOMIC_ACQUIRE)==0x47);}
static void codex_climb_note(uint32_t verb){__atomic_store_n(&codex_climb_verb,verb,__ATOMIC_RELEASE);}

#include "climb_input.inc"
int main(){
 codex_climb_note(0x47);assert(hos_vr_climb_active());codex_climb_note(0x46);assert(hos_vr_climb_active());
 codex_climb_note(0x0d);assert(!hos_vr_climb_active());codex_climb_note(0x63);assert(!hos_vr_climb_active());
 CodexClimbInput st={};HookshotVrHands h={};h.hand[0].valid=h.hand[1].valid=1;h.seq=1;
 float q[4]={0,0,0,1},out[2]={0,0};int64_t now=1000000000;
 auto step=[&](int enabled){h.seq++;now+=20000000;return codex_climb_pull(&st,&h,q,enabled,now,out);};
 assert(!step(0));h.hand[0].squeeze=.9f;assert(!step(0));assert(!step(1)); /* Must release an old item grip first. */
 h.hand[0].squeeze=0;assert(!step(1));h.hand[0].squeeze=.9f;assert(step(1));assert(out[1]==0);
 h.hand[0].grip_p[1]-=.04f;assert(step(1));assert(out[1]>.5f&&out[1]<=.85f);
 float last=out[1];assert(codex_climb_pull(&st,&h,q,1,now,out));assert(out[1]==last); /* No double integration. */
 for(int i=0;i<30;i++)step(1);assert(fabsf(out[1])<.0001f); /* Still hands stop. */
 h.hand[0].squeeze=0;assert(!step(1));assert(out[1]==0);
 h.hand[1].squeeze=.9f;assert(step(1));h.hand[1].grip_p[1]+=.04f;assert(step(1));assert(out[1]<-.5f);
 h.hand[1].valid=0;assert(!step(1));assert(out[1]==0);
 h.hand[1].valid=1;h.hand[1].squeeze=0;step(1);h.hand[1].squeeze=.9f;step(1);
 now+=1000000000;h.hand[1].grip_p[1]-=3;assert(step(1));assert(out[1]==0); /* Long gap cannot teleport or surge. */
 assert(!step(0));
 // Pull left/right along the wall. Looking elsewhere does not change the latched wall frame.
 st={};h={};h.hand[0].valid=h.hand[1].valid=1;step(0);step(1);
 h.hand[0].squeeze=.9f;step(1);h.hand[0].grip_p[0]-=.04f;step(1);assert(out[0]>.5f);
 q[1]=.70710678f;q[3]=.70710678f;
 h.hand[0].grip_p[0]-=.04f;step(1);assert(out[0]>.5f);
 codex_climb_pull(&st,&h,q,1,now+200000000LL,out);assert(!st.owned&&out[0]==0&&out[1]==0);
 q[1]=0;q[3]=1;
 // Two hands pull down together: sustained upward movement without a detach input.
 st={};h={};h.hand[0].valid=h.hand[1].valid=1;now=5000000000LL;step(0);step(1);
 h.hand[0].squeeze=h.hand[1].squeeze=.9f;step(1);
 for(int i=0;i<150;i++)step(1);assert(!st.jump_latched); /* Hold for 3 seconds before pulling. */
 for(int i=0;i<3;i++){h.hand[0].grip_p[1]-=.04f;h.hand[1].grip_p[1]-=.04f;step(1);}
 assert(st.jump_latched&&st.jump_until>now);assert(out[1]>.8f);
 codex_climb_input=st;assert(codex_climb_jump_buttons(0,now)==0); // boost never presses detach/jump
 assert(codex_climb_jump_buttons(1,st.jump_until)==1);
 int64_t pulse=st.jump_until;
 for(int i=0;i<20;i++){h.hand[0].grip_p[1]-=.02f;h.hand[1].grip_p[1]-=.02f;step(1);}
 assert(st.jump_until==pulse); /* No retrigger while grips stay held. */
 h.hand[0].squeeze=0;step(1);assert(st.jump_latched);
 h.hand[1].squeeze=0;step(1);assert(!st.jump_latched);
 // Single moving hand while the other holds still does not launch.
 h.hand[0].squeeze=h.hand[1].squeeze=.9f;step(1);
 for(int i=0;i<4;i++){h.hand[0].grip_p[1]-=.04f;step(1);}
 assert(!st.jump_latched);
 // Upward motion is no longer the jump gesture.
 h.hand[0].squeeze=h.hand[1].squeeze=0;step(1);
 h.hand[0].squeeze=h.hand[1].squeeze=.9f;step(1);
 for(int i=0;i<4;i++){h.hand[0].grip_p[1]+=.04f;h.hand[1].grip_p[1]+=.04f;step(1);}
 assert(!st.jump_latched);
 step(0);assert(st.jump_until==0);
 puts("PASS: native climbing gates, grip-release arming, both hands, pull direction, limits, stationary stop, duplicate samples, tracking loss and long gaps");
 puts("PASS: wall-relative side pulls, fixed hand frame, stale-pose stop, attached two-hand upward boost without jump, no repeated boost, grip-release reset");
}
