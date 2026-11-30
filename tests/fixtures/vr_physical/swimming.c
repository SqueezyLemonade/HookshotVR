
#include <stdint.h>
#include <math.h>
#include <string.h>
#include <assert.h>
#include <stdio.h>
typedef struct {int valid;float grip_p[3],trigger;} HookshotVrHand;
typedef struct {uint32_t seq;HookshotVrHand hand[2];} HookshotVrHands;
#include "swim_input.inc"
static int64_t now=1000000000LL;
static float head[4]={0,0,0,1},out[3];
static void step(CodexSwimInput*s,HookshotVrHands*h,int enabled){h->seq++;now+=20000000;codex_swim_step(s,h,head,enabled,now,out);}
int main(void){
 CodexSwimInput s={0};HookshotVrHands h={0};h.hand[0].valid=h.hand[1].valid=1;
 step(&s,&h,0);step(&s,&h,1);
 h.hand[0].trigger=1;step(&s,&h,1);
 for(int i=0;i<5;i++){h.hand[0].grip_p[2]+=.02f;step(&s,&h,1);}
 assert(out[1]>.1f&&fabsf(out[0])<.001f);float one=out[1];
 float old=out[1];codex_swim_step(&s,&h,head,1,now,out);assert(out[1]==old); // repeated poll adds no thrust
 codex_swim_step(&s,&h,head,1,now+200000000,out);assert(out[1]==0); // frozen tracking snapshot stops movement
 for(int i=0;i<100;i++)step(&s,&h,1);assert(hypotf(out[0],out[1])<.01f); // drag stops travel
 s=(CodexSwimInput){0};h=(HookshotVrHands){0};h.hand[0].valid=h.hand[1].valid=1;
 step(&s,&h,1);h.hand[0].trigger=h.hand[1].trigger=1;step(&s,&h,1);
 for(int i=0;i<5;i++){h.hand[0].grip_p[2]+=.02f;h.hand[1].grip_p[2]+=.02f;step(&s,&h,1);}
 assert(out[1]>one&&out[1]<=.951f); // two hand stroke stronger, native speed capped
 step(&s,&h,0);assert(out[0]==0&&out[1]==0);
 for(int i=0;i<5;i++){h.hand[0].grip_p[2]+=.02f;step(&s,&h,1);}assert(out[1]==0); // entering water held trigger needs fresh squeeze
 h.hand[0].trigger=0;step(&s,&h,1);h.hand[0].trigger=1;step(&s,&h,1);
 h.hand[0].grip_p[0]-=.04f;step(&s,&h,1);assert(out[0]>0); // paddle left -> move right
 now+=300000000;step(&s,&h,1);assert(out[0]==0&&out[1]==0); // stale pose gap
 h.hand[0].grip_p[2]+=10;step(&s,&h,1);assert(out[1]==0); // teleport spike ignored
 h.hand[0].valid=h.hand[1].valid=0;step(&s,&h,1);assert(out[0]==0&&out[1]==0);
 // Pull downward to rise; pull upward to descend. Released recovery gives no reverse stroke.
 s=(CodexSwimInput){0};h=(HookshotVrHands){0};h.hand[0].valid=1;
 step(&s,&h,1);h.hand[0].trigger=1;step(&s,&h,1);
 for(int i=0;i<5;i++){h.hand[0].grip_p[1]-=.025f;step(&s,&h,1);}assert(out[2]>.1f&&out[2]<=.85f);
 h.hand[0].trigger=0;for(int i=0;i<100;i++)step(&s,&h,1);
 h.hand[0].trigger=1;step(&s,&h,1);
 for(int i=0;i<5;i++){h.hand[0].grip_p[1]+=.025f;step(&s,&h,1);}assert(out[2]<-.1f&&out[2]>=-.85f);
 puts("PASS actual swimming math: paddle direction, two-hand boost, cap, drag, repeat polls, water-entry fresh trigger, stale tracking and teleport exclusion");
}
