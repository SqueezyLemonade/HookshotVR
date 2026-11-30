#include <stdint.h>
#include <string.h>
#include <math.h>
#include <assert.h>
#include <stdio.h>
typedef struct {uint64_t x[32];} Ctx;
static unsigned char memory[4096];
#define A64_PTR(a) (memory+(a))
static int64_t now=1000000000LL;
static int climb=1,swim=1,first=1,menu;
static int64_t hos_now_ns(void){return now;}
static int hos_vr_climb_active(void){return climb;}
static int hos_vr_swim_active(void){return swim;}
int hos_oot_vr_first_person(void){return first;}
static int rx_option(int k,int d){return d;}
int rx_vr_menu(int unused){return menu;}
int hos_vr_menu_now(void){return menu;}
int hos_vr_event_playing(void){return 0;}
int hos_vr_radial_open(void){return 0;}
static void*hos_guest_range(uint64_t a,uint64_t n){return a<=sizeof memory&&n<=sizeof memory-a?memory+a:0;}
static uint32_t recomp_load32(Ctx*c,uint64_t a){uint32_t v;memcpy(&v,memory+a,4);return v;}
static void recomp_store32(Ctx*c,uint64_t a,uint32_t v){memcpy(memory+a,&v,4);}
static float vr_bomb_f(Ctx*c,uint64_t a){float v;memcpy(&v,memory+a,4);return v;}
static void vr_bomb_put_f(Ctx*c,uint64_t a,float v){memcpy(memory+a,&v,4);}
#include "climb_boost_host.c"
#include "swim_host.c"
int main(void){
 Ctx c={0};c.x[1]=0x100;c.x[31]=0x900;
 vr_bomb_put_f(&c,0x108,1.f/60.f);vr_bomb_put_f(&c,0x10c,1.f/60.f);
 unsigned char original[32];memcpy(original,memory+0x100,32);
 hos_vr_climb_boost(now+700000000LL,now);hos_vr_climb_boost_begin(&c);
 assert(c.x[1]!=0x100&&c.x[31]==c.x[1]);
 assert(fabsf(vr_bomb_f(&c,c.x[1]+8)-.05f)<1e-6f);
 assert(!memcmp(original,memory+0x100,32));
 hos_vr_climb_boost_end(&c);assert(c.x[1]==0x100&&c.x[31]==0x900);
 climb=0;hos_vr_climb_boost_begin(&c);assert(c.x[31]==0x900);climb=1;
 now+=200000000LL;hos_vr_climb_boost_begin(&c);assert(c.x[31]==0x900);
 hos_vr_swim_vertical(.8f,now);vr_bomb_put_f(&c,0x204,.003f);
 hos_vr_swim_step(&c,0x200);assert(fabsf(vr_bomb_f(&c,0x204)-.02f)<1e-6f);
 hos_vr_swim_step_end(&c);assert(fabsf(vr_bomb_f(&c,0x204)-.003f)<1e-6f);
 swim=0;hos_vr_swim_step(&c,0x200);assert(fabsf(vr_bomb_f(&c,0x204)-.003f)<1e-6f);swim=1;
 now+=20000000LL;hos_vr_swim_vertical(-.8f,now);assert(hos_vr_swim_dive_buttons(0)==4);
 menu=1;assert(!hos_vr_swim_dive_buttons(0));menu=0;
 now+=200000000LL;assert(!hos_vr_swim_dive_buttons(0));
 hos_vr_swim_step(&c,0x200);assert(fabsf(vr_bomb_f(&c,0x204)-.003f)<1e-6f);
 puts("PASS source movement hooks: private climb time/stack restoration; scoped swimming vector; disabled, stale and menu gates");
}
