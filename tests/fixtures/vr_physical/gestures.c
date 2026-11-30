
#include <stdint.h>
#include <math.h>
#include <assert.h>
#include <stdio.h>
#include "gear_gesture_policy.h"
int main(void){
 int64_t t=1000000000LL;CodexForehead s={0};
 // Trigger may be pressed after the hand is already at the forehead.
 assert(!codex_forehead_step(&s,t-100000000,0,1,0,.13f,.18f));
 assert(!codex_forehead_step(&s,t,1,1,0,.13f,.18f));
 assert(codex_forehead_step(&s,t+200000000,1,1,0,-.10f,.18f));
 for(int i=1;i<30;i++)assert(!codex_forehead_step(&s,t+200000000+i*100000000LL,1,1,0,-.1f,.18f));
 // Leave the face, then repeat: both activation and deactivation need a swipe.
 assert(!codex_forehead_step(&s,t+4000000000LL,1,1,.5f,0,.2f));
 assert(!codex_forehead_step(&s,t+4100000000LL,1,1,0,.1f,.2f));
 assert(codex_forehead_step(&s,t+4300000000LL,1,1,0,-.1f,.2f));
 s=(CodexForehead){0};
 assert(!codex_forehead_step(&s,t,1,1,0,.1f,.2f));
 assert(!codex_forehead_step(&s,t+200000000,0,1,0,-.1f,.2f)); // menu
 assert(!codex_forehead_step(&s,t+300000000,1,1,0,-.1f,.2f));
 s=(CodexForehead){0};assert(!codex_forehead_step(&s,t,1,1,0,.1f,.2f));
 assert(!codex_forehead_step(&s,t+200000000,1,0,0,-.1f,.2f)); // tracking loss
 s=(CodexForehead){0};assert(!codex_forehead_step(&s,t,1,1,.4f,.1f,.2f));
 assert(!codex_forehead_step(&s,t+200000000,1,1,.4f,-.1f,.2f)); // outside forehead
 CodexTripleA a={0};
 for(int i=0;i<3;i++){
  assert(codex_triple_a(&a,t+i*200000000LL,1,1,1)==(i==2));
  assert(!codex_triple_a(&a,t+i*200000000LL+50000000,1,1,1)); // holding != extra tap
  assert(!codex_triple_a(&a,t+i*200000000LL+100000000,1,1,0));
 }
 a=(CodexTripleA){0};
 for(int i=0;i<3;i++){
  assert(!codex_triple_a(&a,t+i*500000000LL,1,1,1));
  codex_triple_a(&a,t+i*500000000LL+100000000,1,1,0);
 }
 a=(CodexTripleA){0};
 for(int i=0;i<3;i++){
  assert(!codex_triple_a(&a,t+i*200000000LL,1,i!=1,1));
  codex_triple_a(&a,t+i*200000000LL+100000000,1,1,0);
 }
 puts("PASS forehead swipe, repeat prevention, menu/tracking guards, triple tap timing, held button and moving-stick exclusion");
}
