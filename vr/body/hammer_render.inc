namespace mkwvk::vr {
static std::mutex codex_hammer_mu;
static float codex_hammer_world[12];
static std::chrono::steady_clock::time_point codex_hammer_seen{};
static bool codex_hammer_visible=false;
static int codex_hammer_primary=-1,codex_hammer_two=0;
struct CodexHammerFrame{uint32_t seq;bool have;float pose[12];int primary,two;};
static CodexHammerFrame codex_hammer_frames[8]{};
static unsigned codex_hammer_frame_next;
static bool codex_hammer_snapshot(uint32_t seq,float out[12],int*primary,int*two){
 std::lock_guard lk(codex_hammer_mu);
 if(!codex_hammer_visible||std::chrono::steady_clock::now()-codex_hammer_seen>std::chrono::milliseconds(200))return false;
 CodexHammerFrame*f=nullptr;
 for(auto&candidate:codex_hammer_frames)if(candidate.have&&candidate.seq==seq){f=&candidate;break;}
 if(!f){f=&codex_hammer_frames[codex_hammer_frame_next++%8];f->seq=seq;f->have=true;f->primary=codex_hammer_primary;f->two=codex_hammer_two;std::memcpy(f->pose,codex_hammer_world,48);}
 std::memcpy(out,f->pose,48);*primary=f->primary;*two=f->two;return true;
}
bool codex_hammer_grip(int hand,uint32_t seq,float out[12],int*two){
 int primary,support;if(!codex_hammer_snapshot(seq,out,&primary,&support)||(hand!=primary&&!support))return false;
 *two=hand!=primary?support:0;return true; // support handle distance, millimetres
}
bool codex_hammer_model(uint64_t vb0,uint64_t bytes){return vb0==283152&&bytes==48;}
std::shared_ptr<const std::vector<float>> codex_hammer_skin(const std::vector<float>&raw,V3 origin,uint32_t seq){
 float pose[12];int primary,two;
 if(!codex_hammer_snapshot(seq,pose,&primary,&two))return std::make_shared<std::vector<float>>(raw);
 /* One rigid Skl_Root bone, authored at model z=.555m. */
 Aff target=mul(aff(pose),Aff{identity(),{0,0,.555f}});
 auto out=std::make_shared<std::vector<float>>(raw);store(out->data(),shifted(target,mul(origin,-1.f)));return out;
}
}
extern "C" HOOKSHOT_VR_EXPORT void hookshot_vr_hammer_pose(const float*pose,int active){
 std::lock_guard lk(mkwvk::vr::codex_hammer_mu);
 if(pose){for(int k=0;k<12;k++)if(!std::isfinite(pose[k]))return;std::memcpy(mkwvk::vr::codex_hammer_world,pose,48);}
 mkwvk::vr::codex_hammer_visible=active&&pose;
 mkwvk::vr::codex_hammer_primary=((active>>1)&3)-1;
 mkwvk::vr::codex_hammer_two=(active&8)?(((active>>8)&1023)?((active>>8)&1023):250):0;
 mkwvk::vr::codex_hammer_seen=std::chrono::steady_clock::now();
}
