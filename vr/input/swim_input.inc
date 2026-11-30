/* Room/head-relative controller strokes; output goes through ordinary native
   movement, so no teleportation, position writes or collision bypass. */
typedef struct {
    uint32_t seq;int have[2],blocked[2];int64_t at;
    float was[2][3],push[3],axis[3];
} CodexSwimInput;
static CodexSwimInput codex_swim_input;
int hos_vr_swim_active(void),hos_vr_swim_hands_empty(void);
static int codex_swim_step(CodexSwimInput *s,const HookshotVrHands *hands,const float head_q[4],int enabled,int64_t now,float out[3]) {
    out[0]=out[1]=out[2]=0;
    if(!enabled){
        memset(s,0,sizeof *s);s->at=now;s->seq=hands->seq;
        for(int h=0;h<2;h++)s->blocked[h]=hands->hand[h].valid&&hands->hand[h].trigger>.35f;
        return 0;
    }
    if(s->seq==hands->seq){
        if(now<s->at||now-s->at>120000000LL){
            s->have[0]=s->have[1]=0;s->push[0]=s->push[1]=s->push[2]=s->axis[0]=s->axis[1]=s->axis[2]=0;
        }
        out[0]=s->axis[0];out[1]=s->axis[1];out[2]=s->axis[2];return sqrtf(out[0]*out[0]+out[1]*out[1]+out[2]*out[2])>.01f;
    }
    const float dt=(now-s->at)*1e-9f;
    const int fresh=s->at&&dt>.001f&&dt<.12f;
    s->at=now;s->seq=hands->seq;
    if(!fresh)s->push[0]=s->push[1]=s->push[2]=0;
    const float decay=fresh?expf(-dt/.22f):0;
    s->push[0]*=decay;s->push[1]*=decay;s->push[2]*=decay;
    int valid=0;
    for(int h=0;h<2;h++){
        const HookshotVrHand *hand=&hands->hand[h];
        if(!hand->valid){s->have[h]=0;continue;}
        valid++;
        if(hand->trigger<.35f)s->blocked[h]=0;
        const int paddle=!s->blocked[h]&&hand->trigger>.55f;
        if(paddle&&s->have[h]&&fresh){
            float dx=hand->grip_p[0]-s->was[h][0],dz=hand->grip_p[2]-s->was[h][2];
            float dy=hand->grip_p[1]-s->was[h][1];
            float dist=sqrtf(dx*dx+dy*dy+dz*dz),speed=dist/dt;
            if(isfinite(dist)&&dist<.18f&&speed>.18f){
                /* Moving the paddle through water pushes Link the other way.
                   Cap controller spikes and the resulting native swim input. */
                const float gain=fminf(speed,2.4f)/fmaxf(speed,.001f)*fminf(1.f,dt/.07f)*.65f;
                s->push[0]-=dx/dt*gain;s->push[1]-=dz/dt*gain;s->push[2]-=dy/dt*gain;
            }
        }
        memcpy(s->was[h],hand->grip_p,sizeof s->was[h]);s->have[h]=paddle;
    }
    if(!valid)s->push[0]=s->push[1]=s->push[2]=0;
    float fx=-2*(head_q[0]*head_q[2]+head_q[3]*head_q[1]);
    float fz=-(1-2*(head_q[0]*head_q[0]+head_q[1]*head_q[1]));
    const float n=hypotf(fx,fz);
    if(n<.001f){s->axis[0]=s->axis[1]=0;s->axis[2]=out[2]=fmaxf(-.85f,fminf(.85f,s->push[2]));return fabsf(out[2])>.01f;}fx/=n;fz/=n;
    float x=-s->push[0]*fz+s->push[1]*fx,y=s->push[0]*fx+s->push[1]*fz;
    const float mag=hypotf(x,y);if(mag>.95f){x*=.95f/mag;y*=.95f/mag;}
    s->axis[0]=out[0]=x;s->axis[1]=out[1]=y;s->axis[2]=out[2]=fmaxf(-.85f,fminf(.85f,s->push[2]));
    return sqrtf(x*x+y*y+out[2]*out[2])>.01f;
}
