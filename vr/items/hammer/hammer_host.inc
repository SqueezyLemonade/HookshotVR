#include "hammer_pose.h"
int hos_vr_hammer_holder(void);
int hos_vr_hammer_selected(void){return __atomic_load_n(&oot_vr_selected_index,__ATOMIC_RELAXED)==7;}
static uint64_t codex_hammer_actor;
static int codex_hammer_out;
static int codex_hammer_slot=-1;
static void codex_hammer_stow_other_gear(Ctx*c,uint64_t actor){
 const uint64_t parts=recomp_load64(c,actor+0x270);
 const uint64_t user=oot_vr_equipment_ptr(parts,0x208)?recomp_load64(c,parts+0x200):0;
 if(!oot_vr_equipment_ptr(user,0x13c4))return;
 /* Exact helpers called by native AllEquipmentSheathed. Only sword slot 0
    and shield slot 4: NEVER stow the hammer's held-item slot here. */
 const int slots[2]={0,4};
 for(int k=0;k<2;k++)if(codex_hammer_slot!=slots[k]&&vr_blade_call(c,0x804c8a60ULL,user,slots[k],0,NULL,0))
  vr_blade_call(c,0x80e54c70ULL,user,slots[k],0,NULL,0);
}
static CodexHammerPose codex_hammer_physics;
static float codex_hammer_grab_o[3],codex_hammer_grab_r[9];static int64_t codex_hammer_grab_at;
int codex_hammer_room_point(int hand,float along,float p[3],float axis[3]){
 float world[42];VrBladeHands raw;
 if(hand<0||hand>1||!codex_hammer_physics.have||!rx_vr_hands_world(world)||!rx_vr_hands(&raw)||!raw.hand[hand].valid)return 0;
 const float *base=world+21*hand,*q=raw.hand[hand].grip_q;
 float local[3];for(int j=0;j<3;j++)local[j]=codex_hammer_dot(codex_hammer_physics.z,base+9+3*j);
 float c[3]={q[1]*local[2]-q[2]*local[1],q[2]*local[0]-q[0]*local[2],q[0]*local[1]-q[1]*local[0]};
 float cc[3]={q[1]*c[2]-q[2]*c[1],q[2]*c[0]-q[0]*c[2],q[0]*c[1]-q[1]*c[0]};
 for(int k=0;k<3;k++)axis[k]=local[k]+2*(q[3]*c[k]+cc[k]);
 if(!codex_hammer_unit(axis))return 0;
 for(int k=0;k<3;k++)p[k]=raw.hand[hand].grip_p[k]+axis[k]*along;
 return 1;
}
static void codex_hammer_publish(const float*o,const float*r,int active){
 if(active){memcpy(codex_hammer_grab_o,o,sizeof codex_hammer_grab_o);memcpy(codex_hammer_grab_r,r,sizeof codex_hammer_grab_r);codex_hammer_grab_at=hos_now_ns();}
 else codex_hammer_grab_at=0;
 void rx_vr_hammer_pose(const float*,int);
 float pose[12]={0};if(active)for(int k=0;k<3;k++){for(int j=0;j<3;j++)pose[4*k+j]=r[3*k+j];pose[4*k+3]=o[k];}
 int state=active?(1|((hos_vr_hammer_holder()+1)<<1)|(codex_hammer_physics.two?8:0)):0;
 if(active&&codex_hammer_physics.two)state|=((int)(fminf(.70f,fmaxf(.17f,codex_hammer_physics.support_along))*1000))<<8;
 rx_vr_hammer_pose(pose,state);
}
/* The owned EquipmentUser slots, same validated resolver used for the stick. */
static uint64_t codex_hammer_find(Ctx *c, int *out, int list) {
    *out = 0;
    const uint64_t player = __atomic_load_n(&oot_vr_player_actor, __ATOMIC_RELAXED);
    if (!oot_vr_equipment_ptr(player, 0x278)) return 0;
    const uint64_t components = recomp_load64(c, player + 0x270);
    const uint64_t user = oot_vr_equipment_ptr(components, 0x208) ? recomp_load64(c, components + 0x200) : 0;
    if (!oot_vr_equipment_ptr(user, 0x13c4)) return 0;
    for (int slot = 0; slot < 8; slot++) {
        const uint64_t handle = user + 0x20 + 0x18 * (uint64_t)slot;
        const uint32_t generation = recomp_load32(c, handle + 0x10);
        const uint64_t entry = recomp_load64(c, handle + 8);
        if (generation == UINT32_MAX || !oot_vr_equipment_ptr(entry, 0x50) || recomp_load32(c, entry + 0x48) != generation) continue;
        const uint64_t actor = recomp_load64(c, entry + 0x40);
        if (!oot_vr_equipment_ptr(actor, 0x278)) continue;
        const uint32_t life = recomp_load32(c, actor + 0x2c);
        if (life >= 7 && life < 12) continue;   /* (being destroyed: as the equipment reader) */
        char name[64];
        oot_vr_equipment_name(c, actor, 0x260, name);
        if (!name[0]) oot_vr_equipment_name(c, actor, 0x20, name);
        if (list) hos_log("codex VR: hammer: not found; Link's equipment slot %d holds %s", slot, name[0] ? name : "(no name)");
        if (strcmp(name, "Weapon_Hammer") && strcmp(name, "Item_Hammer")) continue;
        codex_hammer_slot=slot;
        const uint64_t parts = recomp_load64(c, actor + 0x270);
        const uint64_t equipment = oot_vr_equipment_ptr(parts, 0x1e0) ? recomp_load64(c, parts + 0x1d8) : 0;
        if (oot_vr_equipment_ptr(equipment, 0xa0))
            *out = (recomp_load8(c, equipment + 0x98) & 1) &&
                   (recomp_load32(c, equipment + 0x9c) == 1 || (recomp_load8(c, user + 0x13bc + slot) & 2));
        return actor;
    }
    return 0;
}


static float codex_hammer_raw_down_speed(int hand){
 VrBladeHands hands;
 return hand>=0&&hand<2&&rx_vr_hands(&hands)&&hands.hand[hand].valid?hands.hand[hand].lin_vel[1]:0.f;
}
void hos_vr_hammer_contact_release(void);
#include "hammer_contact_pose.h"
#include "hammer_world.inc"
void codex_hammer_actor_update(Ctx*c,uint64_t actor){
 const int64_t now=hos_now_ns();int hand=hos_vr_hammer_holder();
 if(actor==__atomic_load_n(&oot_vr_player_actor,__ATOMIC_RELAXED)){
  static int previous_hand=-1;
  if(hand!=previous_hand){
   /* Transition once, not every frame: clear sword/shield on take, and put
      the hammer away on release using the native equipment helper. */
   if(hand<0)vr_blade_call(c,0x804c8690ULL,actor,0,0,NULL,0);
   else codex_hammer_stow_other_gear(c,actor);
   const uint64_t player_component=vr_player_comp(c,actor);
   if(player_component)vr_bomb_put_f(c,player_component+0x1528,0.f);
   previous_hand=hand;codex_hammer_out=0;
   codex_hammer_physics.have=codex_hammer_physics.two=0;
   codex_hammer_publish(0,0,0);
   return;
  }
  codex_hammer_actor=codex_hammer_find(c,&codex_hammer_out,0);
  if(hand>=0)codex_hammer_stow_other_gear(c,actor);
  /* Draw the owned equipment slot, not ZR (ZR performs a canned hammer hit).
     Throttle retries while the native state machine is busy. */
  static int64_t draw_at;
  if(hand>=0&&hos_vr_hammer_selected()&&codex_hammer_actor&&!codex_hammer_out&&now-draw_at>300000000LL){
   const uint64_t parts=recomp_load64(c,actor+0x270);
   const uint64_t user=oot_vr_equipment_ptr(parts,0x208)?recomp_load64(c,parts+0x200):0;
   if(codex_hammer_slot>=0&&codex_hammer_slot<8&&oot_vr_equipment_ptr(user,0x13c4)){
    draw_at=now;vr_blade_call(c,kVrDrawSlot,user,codex_hammer_slot,0,NULL,0);
   }
  }
  if(hand<0||!hos_vr_hammer_selected()||!codex_hammer_out){codex_hammer_physics.have=codex_hammer_physics.two=0;codex_hammer_publish(0,0,0);}
  if(hand>=0&&codex_hammer_actor&&codex_hammer_out){hos_vr_held_keep(c,codex_hammer_actor);}
  return;
 }
 if(!actor||actor!=codex_hammer_actor||!codex_hammer_out||hand<0||!hos_oot_vr_first_person())return;
 float raw_o[3],raw_r[9],world[42],o[3],r[9];VrBladeHands h;
 if(!vr_held_blade_pose(hand,raw_o,raw_r)||!rx_vr_hands_world(world)||!rx_vr_hands(&h)||!h.hand[hand].valid){codex_hammer_physics.have=codex_hammer_physics.two=0;codex_hammer_publish(0,0,0);return;}
 int off=1-hand;float *other=world+21*off;
 int new_pose=!codex_hammer_physics.have||now-codex_hammer_physics.at>150000000LL;
 if(!codex_hammer_physics.two&&other[0]>.5f&&h.hand[off].valid&&h.hand[off].squeeze>.55f&&!hos_vr_ocarina_claims(off)&&!hos_vr_ocarina_held()&&codex_hammer_grab_at&&now-codex_hammer_grab_at<150000000LL)
  codex_hammer_latch_visible(&codex_hammer_physics,codex_hammer_grab_o,codex_hammer_grab_r,other+1);
 if(!codex_hammer_pose(&codex_hammer_physics,raw_o,raw_r,other+1,other[0]>.5f&&h.hand[off].valid&&(!hos_vr_ocarina_claims(off)||codex_hammer_physics.two)&&!hos_vr_ocarina_held(),h.hand[off].squeeze>(codex_hammer_physics.two?.20f:.55f),now,o,r))return;
 codex_hammer_world_contact(c,actor,hand,o,r,now,new_pose);
 if(hos_vr_hammer_holder()<0){codex_hammer_publish(0,0,0);return;}
 /* Native hammer head: capsule x=-.2, z=1.0..1.1, radius .32.
    The hit solver uses the capsule axis as its origin; actor/model stay at grip. */
 float hit_o[3];for(int k=0;k<3;k++)hit_o[k]=o[k]-.2f*r[3*k];
 vr_blade_weapon_update(c,actor,hand,hit_o,r);
 for(int k=0;k<3;k++)o[k]=hit_o[k]+.2f*r[3*k];
 vr_bomb_place(c,actor,o,r);codex_hammer_publish(o,r,1);
}
