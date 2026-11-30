/* Native main-action and held-object snapshots for the physical controls. */
static volatile uint32_t codex_climb_verb;
int hos_vr_climb_active(void){return rx_option(1017,0)&&(__atomic_load_n(&codex_climb_verb,__ATOMIC_ACQUIRE)==0x46||__atomic_load_n(&codex_climb_verb,__ATOMIC_ACQUIRE)==0x47);}
static void codex_climb_note(uint32_t verb){__atomic_store_n(&codex_climb_verb,verb,__ATOMIC_RELEASE);}
int hos_vr_swim_active(void){uint32_t v=__atomic_load_n(&codex_climb_verb,__ATOMIC_ACQUIRE);return rx_option(1016,0)&&(v==0x54||v==0x5d||v==0x5e);}
static volatile int physical_carry;static volatile int64_t physical_carry_at;
int hos_vr_native_carry_active(void){int64_t at=__atomic_load_n(&physical_carry_at,__ATOMIC_ACQUIRE);return at&&hos_now_ns()-at<200000000LL&&__atomic_load_n(&physical_carry,__ATOMIC_RELAXED);}
void hos_vr_physical_carry_note(Ctx*c,uint64_t actor){
 static const int path[]={624,712};uint64_t lifter=vr_bomb_chain(c,actor,path,2);
 uint64_t player=__atomic_load_n(&oot_vr_player_object,__ATOMIC_RELAXED);
 uint32_t action=player&&hos_guest_range(player+0x1f60,4)?recomp_load32(c,player+0x1f60):0;
 uint32_t state=lifter&&hos_guest_range(lifter+0x2b0,4)?recomp_load32(c,lifter+0x2b0):0;
 __atomic_store_n(&physical_carry,(action&0x06000000u)==0x06000000u&&(state==2||state==3),__ATOMIC_RELAXED);
 __atomic_store_n(&physical_carry_at,hos_now_ns(),__ATOMIC_RELEASE);
}
