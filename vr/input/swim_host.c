static volatile uint32_t codex_swim_vertical_bits;
static volatile int64_t codex_swim_vertical_at,codex_swim_dive_until;
void hos_vr_swim_vertical(float y,int64_t now) {
    static int down;static int64_t cooldown;
    if(!isfinite(y))y=0;
    uint32_t bits;memcpy(&bits,&y,4);
    __atomic_store_n(&codex_swim_vertical_bits,bits,__ATOMIC_RELAXED);
    __atomic_store_n(&codex_swim_vertical_at,now,__ATOMIC_RELEASE);
    if(y<-.3f&&!down&&now>=cooldown&&hos_vr_swim_active()){
        __atomic_store_n(&codex_swim_dive_until,now+150000000LL,__ATOMIC_RELEASE);cooldown=now+800000000LL;
    }
    down=y<-.3f;
}
uint64_t hos_vr_swim_dive_buttons(uint64_t buttons) {
    int rx_vr_menu(int),hos_vr_menu_now(void),hos_vr_event_playing(void),hos_vr_radial_open(void);
    if(hos_vr_swim_active()&&hos_oot_vr_first_person()&&!rx_option(1,0)&&!rx_vr_menu(0)&&!hos_vr_menu_now()&&!hos_vr_event_playing()&&!hos_vr_radial_open()&&hos_now_ns()<__atomic_load_n(&codex_swim_dive_until,__ATOMIC_ACQUIRE))
        buttons|=1ULL<<2; /* native swimming jump/dive input, never emitted on land */
    return buttons;
}

/* Scope the physical Y displacement to the native movement call. Restore the
   original vector afterward, so disabled controls never alter native swimming. */
static _Thread_local struct {Ctx*ctx;uint64_t vector;uint32_t previous;int active;} swim_scope;
void hos_vr_swim_step(Ctx*c,uint64_t vector){
 int64_t now=hos_now_ns(),at=__atomic_load_n(&codex_swim_vertical_at,__ATOMIC_ACQUIRE);
 uint32_t word=__atomic_load_n(&codex_swim_vertical_bits,__ATOMIC_RELAXED);float y;memcpy(&y,&word,4);
 if(swim_scope.active||!hos_vr_swim_active()||!at||now<at||now-at>120000000LL||!isfinite(y)||fabsf(y)<.01f||!hos_guest_range(vector,12))return;
 swim_scope.ctx=c;swim_scope.vector=vector;swim_scope.previous=recomp_load32(c,vector+4);swim_scope.active=1;
 vr_bomb_put_f(c,vector+4,fmaxf(-.85f,fminf(.85f,y))*.025f);
}
void hos_vr_swim_step_end(Ctx*c){
 if(swim_scope.active&&swim_scope.ctx==c){recomp_store32(c,swim_scope.vector+4,swim_scope.previous);swim_scope.active=0;}
}
