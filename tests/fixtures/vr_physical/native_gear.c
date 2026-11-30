
#include <stdint.h>
#include <string.h>
#include <math.h>
#include <assert.h>
#include <stdio.h>
typedef struct {uint64_t x[32];} Ctx;
typedef void (*A64Fn)(Ctx*);
#define HOS_HEAP_BASE 0x85000000ULL
static volatile int codex_gear_request,codex_gear_phase;
static volatile int64_t codex_gear_seen,oot_vr_player_seen;
static volatile uint32_t oot_vr_player_xyz[3];
static int64_t clock_ns=1000000000LL;
static int selected=7,age=0,owned=1,allowed=1,changes;
static int lens_active,magic_available=1,boots_on,heavy_selected;
static int hands_empty=1;
static int codex_lens_hands_empty(void){return hands_empty;}
int hos_oot_gamedata_int(uint32_t key,int64_t*out){assert(key==0x76b18200u);*out=magic_available;return 1;}
static uint64_t holder=0x90000000ULL;
static int codex_gear_allowed(void){return allowed;}
static int hos_vr_swim_active(void){return 0;}
static void codex_gear_trace(const char *message){(void)message;}
static int64_t hos_now_ns(void){return clock_ns;}
static uint64_t recomp_load64(Ctx*c,uint64_t a){return a==0x84e9cfa8ULL?holder:a==0x84c9e0d0ULL?0x84e98000ULL:0x90001000ULL;}
static uint8_t recomp_load8(Ctx*c,uint64_t a){return 0;}
static void *hos_guest_range(uint64_t a,uint64_t n){return (void*)1;}
static int oot_gamedata_bool(Ctx*c,uint32_t key,int*out){*out=age;return 1;}
static int oot_item_count(Ctx*c,const char*name){return owned;}
static void change(Ctx*c){assert(c->x[2]<=0x35);selected=(int)c->x[2];changes++;}
static void index_of(Ctx*c){c->x[0]=selected;}
static void lens_get(Ctx*c){assert(c->x[1]==9||c->x[1]==10);c->x[0]=c->x[1]==9?lens_active:boots_on;}
static void lens_toggle(Ctx*c){lens_active=!lens_active;}
static void boots_test(Ctx*c){assert(c->x[1]==0x84a3f340ULL);c->x[0]=heavy_selected;}
static void boots_equip(Ctx*c){assert(c->x[1]==0x84a3f340ULL&&c->x[2]==3);heavy_selected=1;}
static void boots_active(Ctx*c){assert(c->x[1]==10);boots_on=c->x[2];}
static A64Fn a64_lookup(uint64_t a){return a==0x80a91080ULL?boots_test:a==0x80a9acd0ULL?boots_equip:a==0x833c7760ULL?boots_active:a==0x802f04a0ULL?lens_get:a==0x804d8420ULL?lens_toggle:a==0x81231c00ULL?change:index_of;}
static int rx_option(int k,int d){return 1;}
#define hos_log(...) ((void)0)
static void codex_lens_toggle(Ctx *c) {
    if(!codex_lens_hands_empty()){codex_gear_trace("Lens gesture ignored: hands occupied");return;}
    if(oot_item_count(c,"Item_GlassTruth")<=0){codex_gear_trace("Direct Lens: not owned");return;}
    const uint64_t slot=recomp_load64(c,0x84c9e0d0ULL);
    const uint64_t pouch=slot>=0x80000000ULL&&!(slot&7)&&hos_guest_range(slot,8)?recomp_load64(c,slot):0;
    A64Fn get=a64_lookup(0x802f04a0ULL),toggle=a64_lookup(0x804d8420ULL);
    if(pouch<HOS_HEAP_BASE||!get||!toggle){codex_gear_trace("Direct Lens: native routine unavailable");return;}
    const Ctx saved=*c;
    c->x[0]=pouch;c->x[1]=9;get(c);const int before=(int)c->x[0];*c=saved;
    int64_t magic=0;
    int hos_oot_gamedata_int(uint32_t,int64_t*);
    if(!before&&(!hos_oot_gamedata_int(0x76b18200u,&magic)||magic<=0)){
        codex_gear_trace("Direct Lens: no magic available");return;
    }
    c->x[0]=0;toggle(c);*c=saved;
    c->x[0]=pouch;c->x[1]=9;get(c);const int after=(int)c->x[0];*c=saved;
    char msg[128];snprintf(msg,sizeof msg,"Direct native Lens toggle: active %d -> %d",before,after);codex_gear_trace(msg);
}
static void codex_boots_toggle(Ctx *c) {
    int child=1;
    if(!oot_gamedata_bool(c,0xcea220d3u,&child)||child||oot_item_count(c,"Armor_Adult_HeavyBoot")<=0){
        codex_gear_trace("Boots blocked: adult owned Iron Boots required");return;
    }
    uint64_t slot=recomp_load64(c,0x84c9e0d0ULL);
    uint64_t pouch=slot>=0x80000000ULL&&hos_guest_range(slot,8)?recomp_load64(c,slot):0;
    A64Fn get=a64_lookup(0x802f04a0ULL),is_heavy=a64_lookup(0x80a91080ULL),equip=a64_lookup(0x80a9acd0ULL),active=a64_lookup(0x833c7760ULL);
    if(pouch<HOS_HEAP_BASE||!get||!is_heavy||!equip||!active)return;
    const Ctx saved=*c;
    c->x[0]=pouch;c->x[1]=10;get(c);int on=(int)c->x[0];*c=saved;
    c->x[0]=pouch;c->x[1]=0x84a3f340ULL;is_heavy(c);int heavy=(int)c->x[0];*c=saved;
    if(!(on&&heavy)&&!heavy){c->x[0]=pouch;c->x[1]=0x84a3f340ULL;c->x[2]=3;c->x[3]=0;equip(c);*c=saved;}
    c->x[0]=pouch;c->x[1]=10;c->x[2]=!(on&&heavy);active(c);*c=saved;
    c->x[0]=pouch;c->x[1]=10;get(c);int after=(int)c->x[0];*c=saved;
    char msg[128];snprintf(msg,sizeof msg,"Direct native Iron Boots: heavy=%d active %d -> %d",heavy,on,after);codex_gear_trace(msg);
}
static void codex_gear_frame(Ctx*c){
 int request=__atomic_exchange_n(&codex_gear_request,0,__ATOMIC_ACQUIRE);
 if(!request||!codex_gear_allowed())return;
 if(request==8&&rx_option(1015,0))codex_lens_toggle(c);
 if(request==28&&rx_option(1018,0))codex_boots_toggle(c);
}

static void step(Ctx*c){clock_ns+=40000000;oot_vr_player_seen=clock_ns;codex_gear_frame(c);}
static void settle(Ctx*c){for(int i=0;i<8;i++)step(c);}
static void cycle(Ctx*c,int item){
 settle(c);int old=selected;Ctx before=*c;codex_gear_request=item;step(c);
 assert(codex_gear_phase==1&&selected==item&&!memcmp(c,&before,sizeof before));
 int pressed=0,released=0;
 for(int i=0;i<20;i++){step(c);pressed|=codex_gear_phase==2;released|=codex_gear_phase==3;}
 assert(pressed&&released&&!codex_gear_phase&&selected==old);
}
int main(void){
 Ctx c={0};c.x[31]=0x91000000;settle(&c);
 Ctx saved=c;
 hands_empty=0;codex_gear_request=8;step(&c);assert(!lens_active&&selected==7);hands_empty=1;
 codex_gear_request=8;step(&c);assert(lens_active&&!codex_gear_phase&&selected==7&&!memcmp(&c,&saved,sizeof c));
 age=1;codex_gear_request=8;step(&c);assert(!lens_active&&selected==7); // both ages, no selected item changed
 magic_available=0;codex_gear_request=8;step(&c);assert(!lens_active);
 magic_available=1;owned=0;codex_gear_request=8;step(&c);assert(!lens_active);owned=1;
 lens_active=1;magic_available=0;codex_gear_request=8;step(&c);assert(!lens_active);magic_available=1;
 int count=changes;codex_gear_request=28;step(&c);assert(!codex_gear_phase&&changes==count); // no child boots
 age=0;codex_gear_request=28;step(&c);assert(heavy_selected&&boots_on&&!codex_gear_phase&&selected==7);
 codex_gear_request=28;step(&c);assert(!boots_on&&selected==7&&!memcmp(&c,&saved,sizeof c));
 owned=0;codex_gear_request=28;step(&c);assert(!boots_on);owned=1;
 allowed=0;codex_gear_request=28;step(&c);assert(!boots_on);allowed=1;
 // Changing from active Hover Boots equips Iron Boots, rather than turning both off.
 heavy_selected=0;boots_on=1;codex_gear_request=28;step(&c);assert(heavy_selected&&boots_on);

 puts("PASS actual native gear adapters: both-age Lens and magic/empty-hands guards; adult Iron Boots equip/unequip, Hover-to-Iron switch, ownership/menu gates, context and selected item preserved");
}
