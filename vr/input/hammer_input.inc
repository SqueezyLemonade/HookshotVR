int hos_vr_hammer_selected(void);
static volatile int codex_hammer_hand=-1;
static int codex_hammer_grip_was[2];
static int64_t codex_hammer_draw_until;
static volatile int codex_hammer_grip_quarantine;
int hos_vr_hammer_holder(void){return __atomic_load_n(&codex_hammer_hand,__ATOMIC_RELAXED);}
int hos_vr_hammer_grips_busy(void){return hos_vr_hammer_holder()>=0||__atomic_load_n(&codex_hammer_grip_quarantine,__ATOMIC_RELAXED)!=0;}
void hos_vr_hammer_contact_release(void){
 __atomic_store_n(&codex_hammer_hand,-1,__ATOMIC_RELAXED);
 __atomic_store_n(&codex_hammer_grip_quarantine,3,__ATOMIC_RELAXED);
}
static int codex_hammer_input(const HookshotVrHand h[2],int allowed,int64_t now,uint64_t*raw){
 int hand=hos_vr_hammer_holder();
 int before=hand;
 const int selected=rx_option(1014,0)&&hos_vr_hammer_selected();
 for(int k=0;k<2;k++){
  int grip=h[k].valid&&h[k].squeeze>(codex_hammer_grip_was[k]?.35f:.55f);
  if(hand==k&&(!grip||!selected||!allowed))hand=-1;
  else if(hand<0&&allowed&&selected&&grip&&!codex_hammer_grip_was[k]&&!codex_hammer_menu_grab(&h[k],k)&&!codex_hammer_other_grab(k)){hand=k;codex_hammer_draw_until=now+120000000LL;}
  codex_hammer_grip_was[k]=grip;
 }
 __atomic_store_n(&codex_hammer_hand,hand,__ATOMIC_RELAXED);
 int quarantine=__atomic_load_n(&codex_hammer_grip_quarantine,__ATOMIC_RELAXED);
 if(hand>=0||before>=0)quarantine=3;
 for(int k=0;k<2;k++)if(!h[k].valid||h[k].squeeze<.35f)quarantine&=~(1<<k);
 __atomic_store_n(&codex_hammer_grip_quarantine,quarantine,__ATOMIC_RELAXED);
 if(hand>=0||quarantine){
  *raw&=~((1ULL<<HOS_PAD_LSHOULDER)|(1ULL<<HOS_PAD_RSHOULDER)|(1ULL<<HOS_PAD_LTRIGGER)|(1ULL<<HOS_PAD_RTRIGGER));
 }
 return hand;
}
