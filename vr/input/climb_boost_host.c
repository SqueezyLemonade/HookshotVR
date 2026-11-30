/* Scoped native climb acceleration, without Jump or global time edits.
   Entry/exit instruction hooks validate against the supported game build. */
static volatile int64_t climb_boost_until,climb_boost_seen;
void hos_vr_climb_boost(int64_t until,int64_t now){
 __atomic_store_n(&climb_boost_until,until,__ATOMIC_RELAXED);
 __atomic_store_n(&climb_boost_seen,now,__ATOMIC_RELEASE);
}
static _Thread_local struct {Ctx*ctx;uint64_t frame,sp,argument;int active;} climb_scope;
void hos_vr_climb_boost_begin(Ctx*c){
 int hos_oot_vr_first_person(void);
 int64_t now=hos_now_ns(),seen=__atomic_load_n(&climb_boost_seen,__ATOMIC_ACQUIRE);
 uint64_t input=c->x[1],sp=c->x[31],frame=(sp-0x60)&~15ULL;
 if(climb_scope.active||!hos_vr_climb_active()||!hos_oot_vr_first_person()||!seen||now<seen||now-seen>120000000LL||now>=__atomic_load_n(&climb_boost_until,__ATOMIC_RELAXED)||!hos_guest_range(input,0x20)||!hos_guest_range(frame,0x20))return;
 float dt=vr_bomb_f(c,input+8);if(!isfinite(dt)||dt<=0||dt>.08f)return;
 memcpy(A64_PTR(frame),A64_PTR(input),0x20);
 for(int k=8;k<=12;k+=4){float d=vr_bomb_f(c,input+k);if(isfinite(d)&&d>0&&d<=.08f)d=fminf(d*3.f,1.f/15.f);vr_bomb_put_f(c,frame+k,d);}
 climb_scope.ctx=c;climb_scope.sp=sp;climb_scope.frame=frame;climb_scope.argument=input;climb_scope.active=1;
 c->x[1]=frame;c->x[31]=frame;
}
void hos_vr_climb_boost_end(Ctx*c){
 if(climb_scope.active&&climb_scope.ctx==c&&c->x[31]==climb_scope.frame){
  c->x[1]=climb_scope.argument;c->x[31]=climb_scope.sp;climb_scope.active=0;
 }
}
