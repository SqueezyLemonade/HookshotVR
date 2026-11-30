/* Pull-to-climb input, only after the game's climbing action has attached Link.
   Native climbing movement owns collision, ladder constraints and getting off. */
typedef struct {int held[2],blocked[2];float was[2][3],speed[2];int64_t at;uint32_t seq;int owned;float axis[2];
    int pair_active,jump_latched;float pair_y[2];int64_t pair_at,jump_until;
    float side_speed[2],right[2];int wall_frame;} CodexClimbInput;
static CodexClimbInput codex_climb_input;
int hos_vr_climb_active(void);
static int codex_climb_pull(CodexClimbInput *st,const HookshotVrHands *hands,const float head_q[4],int enabled,int64_t now,float out[2]) {
    if(hands->hand[0].valid&&hands->hand[1].valid&&hands->hand[0].squeeze<.35f&&hands->hand[1].squeeze<.35f)st->jump_latched=0;
    if(!enabled){
        for(int k=0;k<2;k++){st->held[k]=0;st->blocked[k]=hands->hand[k].valid&&hands->hand[k].squeeze>.35f;}
        st->at=now;st->seq=hands->seq;st->owned=0;st->pair_active=0;st->jump_until=0;st->wall_frame=0;st->axis[0]=st->axis[1]=0;return 0;
    }
    if(hands->seq==st->seq){
        if(now<st->at||now-st->at>120000000LL){st->owned=0;st->axis[0]=st->axis[1]=0;st->jump_until=0;st->held[0]=st->held[1]=0;}
        out[0]=st->axis[0];out[1]=st->axis[1];return st->owned;
    }
    const float dt=(now-st->at)*1e-9f;
    const int fresh=st->at&&dt>.001f&&dt<.12f;
    st->seq=hands->seq;st->at=now;
    if(!fresh)st->jump_until=0;
    float total=0,side_total=0;int count=0,continuous=fresh;
    if(!st->wall_frame){
        float rx=1-2*(head_q[1]*head_q[1]+head_q[2]*head_q[2]);
        float rz=2*(head_q[0]*head_q[2]-head_q[3]*head_q[1]);
        const float n=hypotf(rx,rz);
        st->right[0]=n>.001f?rx/n:1;st->right[1]=n>.001f?rz/n:0;st->wall_frame=1;
    }
    for(int k=0;k<2;k++){
        const HookshotVrHand *h=&hands->hand[k];
        if(!h->valid||h->squeeze<.35f){st->held[k]=0;st->speed[k]=st->side_speed[k]=0;if(h->valid)st->blocked[k]=0;continue;}
        if(st->blocked[k]||h->squeeze<.55f)continue;
        float speed=0,side=0;
        if(st->held[k]&&fresh){
            const float delta=st->was[k][1]-h->grip_p[1];
            const float dx=st->was[k][0]-h->grip_p[0],dz=st->was[k][2]-h->grip_p[2];
            if(sqrtf(dx*dx+dz*dz+delta*delta)<.20f){speed=delta/dt;side=(dx*st->right[0]+dz*st->right[1])/dt;if(fabsf(speed)<.035f)speed=0;if(fabsf(side)<.035f)side=0;}
            else {continuous=0;st->speed[k]=0;}
        }
        memcpy(st->was[k],h->grip_p,sizeof st->was[k]);
        st->speed[k]+= (speed-st->speed[k])*fminf(1,dt/.035f);
        st->side_speed[k]+=(side-st->side_speed[k])*fminf(1,dt/.035f);
        if(!fresh||!st->held[k])st->speed[k]=st->side_speed[k]=0;
        st->held[k]=1;total+=st->speed[k];side_total+=st->side_speed[k];count++;
    }
    st->owned=count>0;st->axis[0]=count?fmaxf(-.85f,fminf(.85f,side_total/count/.6f)):0;
    if(!count)st->jump_until=0,st->wall_frame=0;
    st->axis[1]=count?fmaxf(-.85f,fminf(.85f,total/count/.6f)):0;
    if(count==2&&continuous&&!st->jump_latched){
        if(!st->pair_active){
            st->pair_active=1;st->pair_at=now;
            for(int k=0;k<2;k++)st->pair_y[k]=hands->hand[k].grip_p[1];
        }else{
            if(st->pair_active==1){
                if(st->speed[0]>.12f||st->speed[1]>.12f){st->pair_active=2;st->pair_at=now;}
                else for(int k=0;k<2;k++)st->pair_y[k]=hands->hand[k].grip_p[1];
            }
            const float drop0=st->pair_y[0]-hands->hand[0].grip_p[1],drop1=st->pair_y[1]-hands->hand[1].grip_p[1];
            if(st->pair_active==2&&now-st->pair_at<=900000000LL&&drop0>=.07f&&drop1>=.07f&&st->speed[0]>.3f&&st->speed[1]>.3f){
                /* A fast heave climbs at full native speed for longer, without
                   issuing Jump (which detaches Link from the wall). */
                st->jump_until=now+700000000LL;st->jump_latched=1;
            }
            if(st->pair_active==2&&(now-st->pair_at>900000000LL||drop0<-.025f||drop1<-.025f)){
                st->pair_active=1;st->pair_at=now;
                for(int k=0;k<2;k++)st->pair_y[k]=hands->hand[k].grip_p[1];
            }
        }
    }else st->pair_active=0;
    if(st->jump_until>now&&count)st->axis[1]=1.f;
    out[0]=st->axis[0];out[1]=st->axis[1];
    return st->owned;
}
static uint64_t codex_climb_jump_buttons(uint64_t buttons,int64_t now) {
    /* Boost is movement along the attached wall, never a generated jump. */
    (void)now;return buttons;
}
