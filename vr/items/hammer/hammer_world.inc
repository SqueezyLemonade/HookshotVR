/* Synchronous native static-world ray query, reproduced from the game's
   QueryPhysicsRayCastDistanceToGroundFromPosition (82adf030). No floor-height
   guess: walls, slopes and raised platforms are queried in the physics world. */
static int codex_hammer_ray(Ctx*c,uint64_t player,const float from[3],const float to[3],float point[3],float normal[3]){
 static const int path[]={0x270,0x50,0x20,0x190};
 uint64_t world=vr_bomb_chain(c,player,path,4);
 uint64_t filter=recomp_load64(c,0x84cd7580ULL);
 A64Fn phase=a64_lookup(0x803f2dd0ULL),setworld=a64_lookup(0x80e86ac0ULL),mask=a64_lookup(0x803f3bf0ULL),cast=a64_lookup(0x80e86730ULL);
 if(!world||!filter||!phase||!setworld||!mask||!cast)return 0;
 const Ctx saved=*c;uint64_t q=(saved.x[31]-0x600)&~15ULL,tmp=q+0x200;
 if(!hos_guest_range(q-0x100,0x400))return 0;
 for(int k=0;k<0x210;k++)recomp_store8(c,q+k,0);
 recomp_store64(c,q,0x8499fba0ULL);
 for(int k=0;k<3;k++){vr_bomb_put_f(c,q+8+4*k,from[k]);vr_bomb_put_f(c,q+0x14+4*k,to[k]);}
 vr_bomb_put_f(c,q+0x3c,-1.f);
 recomp_store32(c,q+0x90,1);recomp_store32(c,q+0x114,1);
 recomp_store64(c,q+0x60,q+0x128);recomp_store64(c,q+0x128,filter+0x10);
 recomp_store64(c,q+0x138,0x3fffffULL);recomp_store64(c,q+0x140,0x07ffffffeeffffffULL);
 recomp_store64(c,q+0x148,0x3fffffULL);recomp_store64(c,q+0x150,0x07ffffffeeffffffULL);recomp_store64(c,q+0x158,1);
 c->x[31]=q-0x100;c->x[0]=world;c->x[8]=tmp;phase(c);
 c->x[0]=q;c->x[1]=tmp;setworld(c);
 c->x[0]=q+0x128;c->x[1]=0x30;mask(c); /* native static-world mask */
 c->x[0]=q;c->x[1]=0;cast(c);int hit=(c->x[0]&1)!=0;
 if(hit)for(int k=0;k<3;k++){point[k]=vr_bomb_f(c,q+0x24+4*k);normal[k]=vr_bomb_f(c,q+0x30+4*k);}
 *c=saved;
 if(hit&&(!isfinite(point[0]+point[1]+point[2])||!codex_hammer_unit(normal)))return 0;
 return hit;
}
/* SearchAndEmit's native key lookup + emission. Missing keys simply fail. */
static int codex_hammer_emit(Ctx*c,uint64_t actor,int sound,const char*name){
 uint64_t x=vr_bomb_xlink(c,actor);
 if(!x||!hos_guest_range(x,0x80))return 0;
 uint64_t user=recomp_load64(c,x+(sound?0x78:0x70));
 if(!user||!hos_guest_range(user,0x60))return 0;
 uint64_t access=recomp_load64(c,user+0x58);
 if(!access||!hos_guest_range(access,0x20))return 0;
 uint64_t resource=recomp_load64(c,access+0x18);
 A64Fn lookup=a64_lookup(0x8045db00ULL),emit=a64_lookup(0x80460630ULL);
 if(!resource||!lookup||!emit)return 0;
 const Ctx saved=*c;uint64_t temp=(saved.x[31]-0x300)&~15ULL;
 if(!hos_guest_range(temp,0x100))return 0;
 recomp_store64(c,temp,0);
 recomp_store64(c,temp+8,0);
 for(int i=0;i<96;i++){recomp_store8(c,temp+0x20+i,name[i]);if(!name[i])break;}
 c->x[31]=temp-0x100;c->x[0]=resource;c->x[1]=temp;c->x[2]=temp+0x20;lookup(c);
 int found=(c->x[0]&1)!=0;
 if(found){c->x[0]=user;c->x[1]=temp;c->x[2]=temp+8;c->x[3]=0;emit(c);}
 *c=saved;return found;
}
static void codex_hammer_world_contact(Ctx*c,uint64_t actor,int hand,float o[3],float r[9],int64_t now,int reset){
 static float last[3];static int64_t at,last_slam,committed_at;static int ready=1;
 static int contact_was;
 static float surface_normal[3];
 if(reset){at=0;ready=1;committed_at=0;contact_was=0;}
 float head[3],from[3],to[3],d[3],hit[3],n[3];float distance=0;
 for(int k=0;k<3;k++){head[k]=o[k]-.2f*r[3*k]+1.05f*r[3*k+2];
  from[k]=at&&now-at<150000000LL?last[k]:o[k]+r[3*k+2]*.15f;d[k]=head[k]-from[k];distance+=d[k]*d[k];}
 distance=sqrtf(distance);
 float sample_dt=at?(now-at)*1e-9f:0;
 float down_speed=sample_dt>0&&sample_dt<.15f?d[1]/sample_dt:0;
 if(codex_hammer_raw_down_speed(hand)<-.6f||down_speed<-.45f)committed_at=now;
 if(at&&head[1]>last[1]+.15f&&now-last_slam>250000000LL)ready=1;
 if(distance>.0001f&&distance<3.f){
  for(int k=0;k<3;k++){d[k]/=distance;to[k]=head[k]+d[k]*.32f;}
  uint64_t player=__atomic_load_n(&oot_vr_player_actor,__ATOMIC_RELAXED);
  int collision=codex_hammer_ray(c,player,from,to,hit,n);
  /* A near-tangential sweep may not cross the plane. Probe the real surface
     beneath the head while sliding; do not keep an imaginary floor at ledges. */
  if(!collision&&contact_was){
   float a[3],b[3];for(int k=0;k<3;k++){a[k]=head[k]+surface_normal[k]*.4f;b[k]=head[k]-surface_normal[k]*.4f;}
   collision=codex_hammer_ray(c,player,a,b,hit,n);
  }
  if(collision){
   float along[3];for(int k=0;k<3;k++)along[k]=hit[k]-from[k];
   float offset[3];for(int k=0;k<3;k++)offset[k]=head[k]-hit[k];
   float penetration=.325f-codex_hammer_dot(offset,n);
   if(penetration>0){
    int response=codex_hammer_contact_pose(o,r,hit,n);
    if(response<0){contact_was=0;return;} // impossible contact must not drop a held grip
    for(int k=0;k<3;k++)head[k]=o[k]-.2f*r[3*k]+1.05f*r[3*k+2];
    float dt=at?(now-at)*1e-9f:0;
    contact_was=1;memcpy(surface_normal,n,sizeof surface_normal);
    if(ready&&at&&dt>0&&dt<.15f&&committed_at&&now-committed_at<500000000LL&&n[1]>.45f&&now-last_slam>250000000LL){
     vr_bomb_place(c,actor,o,r);
     int sfx=codex_hammer_emit(c,player,1,"Hammer_GroundHit");
     if(!sfx)sfx=codex_hammer_emit(c,actor,1,"Hammer_GroundHit");
     if(!sfx)sfx=codex_hammer_emit(c,actor,1,"Hit_Hammer");
     int fx=codex_hammer_emit(c,actor,0,"HitHammerAttack");
     if(!fx)fx=codex_hammer_emit(c,player,0,"Hammer_Attack_Vertical_AfterLand");
     rx_vr_rumble(hand,.8f,.07f);last_slam=now;ready=0;
     hos_log("codex VR: physical hammer floor impact: sound %d effect %d",sfx,fx);

    }
   }
   else contact_was=0;
  }else {contact_was=0;if(d[1]>.2f&&now-last_slam>250000000LL)ready=1;}
 }
 memcpy(last,head,sizeof last);at=now;
}
