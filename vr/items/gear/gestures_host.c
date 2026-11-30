#include "gear_gesture_policy.h"
static volatile int codex_gear_request;
static void codex_gear_trace(const char*m){hos_log("vr: physical controls: %s",m);}
static int codex_lens_hands_empty(void) {
    int hos_vr_bottle_holder(void),hos_oot_vr_bow_hand(void);
    VrBombInput bombs;vr_bomb_input_now(&bombs);
    return hos_vr_sword_holder()<0&&hos_vr_hammer_holder()<0&&hos_vr_stick_holder()<0&&
        hos_vr_bottle_holder()<0&&hos_oot_vr_bow_hand()<0&&
        __atomic_load_n(&oot_vr_hook_hand,__ATOMIC_RELAXED)<0&&
        __atomic_load_n(&oot_vr_boom_held_hand,__ATOMIC_RELAXED)<0&&
        !hos_vr_ocarina_held()&&!hos_vr_native_carry_active()&&!bombs.holds[0]&&!bombs.holds[1];
}
int hos_vr_swim_hands_empty(void){return codex_lens_hands_empty();}
static int codex_gear_allowed(void) {
    return hos_oot_vr_first_person()&&!rx_option(1,0)&&!rx_vr_menu(0)&&!hos_vr_menu_now()&&
        !hos_vr_event_playing()&&!hos_vr_radial_open()&&!__atomic_load_n(&oot_vr_quick_open,__ATOMIC_ACQUIRE)&&
        !hos_vr_climb_active()&&!hos_vr_native_carry_active()&&!hos_vr_ocarina_held();
}
uint64_t hos_vr_gear_controls(uint64_t buttons) {
    static CodexForehead swipe[2];static CodexTripleA taps;static int trigger_block[2];
    VrBladeHands hands={0};HookshotVrHead head={0};
    const int64_t now=hos_now_ns();
    const int phase=0;
    const int tracking=rx_vr_head(&head)&&head.active&&rx_vr_hands(&hands);
    const int allowed=tracking&&codex_gear_allowed()&&!phase&&!__atomic_load_n(&codex_gear_request,__ATOMIC_RELAXED);
    const float *q=head.q;
    float fx=-2*(q[0]*q[2]+q[3]*q[1]),fz=-(1-2*(q[0]*q[0]+q[1]*q[1]));
    float n=hypotf(fx,fz);if(n>.001f){fx/=n;fz/=n;}
    int lens=0;
    for(int k=0;k<2;k++){
        const VrBladeHand *h=&hands.hand[k];
        if(!h->valid||h->trigger<.2f)trigger_block[k]=0;
        float dx=h->grip_p[0]-head.p[0],dy=h->grip_p[1]-head.p[1],dz=h->grip_p[2]-head.p[2];
        const int trigger_swipe=allowed&&rx_option(1015,0)&&codex_lens_hands_empty()&&n>.001f&&h->trigger>.55f;
        lens|=codex_forehead_step(&swipe[k],now,trigger_swipe,
                                 h->valid,-dx*fz+dz*fx,dy,dx*fx+dz*fz);
        /* A trigger at the forehead belongs to the gesture, so it cannot
           also guard/use the selected item while the swipe is armed. */
        if(trigger_swipe&&h->valid&&(swipe[k].armed||swipe[k].blocked))trigger_block[k]=1;
    }
    if(trigger_block[0]||trigger_block[1])buttons&=~((1ULL<<3)|(1ULL<<8)|(1ULL<<9));
    const int neutral=tracking&&hands.hand[0].valid&&hypotf(hands.hand[0].stick[0],hands.hand[0].stick[1])<.12f;
    if(!neutral&&__atomic_load_n(&codex_gear_request,__ATOMIC_RELAXED)==28)
        __atomic_store_n(&codex_gear_request,0,__ATOMIC_RELAXED);
    const int boots=codex_triple_a(&taps,now,allowed&&rx_option(1018,0),neutral,tracking&&hands.hand[1].valid&&(hands.hand[1].buttons&2));
    if(boots)buttons&=~(1ULL<<2); /* third B is the boots gesture, not another jump */
    if(lens||boots){int empty=0;__atomic_compare_exchange_n(&codex_gear_request,&empty,boots?28:8,0,__ATOMIC_RELEASE,__ATOMIC_RELAXED);codex_gear_trace(boots?"boots gesture queued":"Lens gesture queued");}
    return buttons;
}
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
static void physical_gear_frame(Ctx*c){
 int request=__atomic_exchange_n(&codex_gear_request,0,__ATOMIC_ACQUIRE);
 if(!request||!codex_gear_allowed())return;
 if(request==8&&rx_option(1015,0))codex_lens_toggle(c);
 if(request==28&&rx_option(1018,0))codex_boots_toggle(c);
}
