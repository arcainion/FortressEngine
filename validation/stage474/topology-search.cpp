// Stage474: bounded discovery, not a proof that a mutual deadlock exists.
// Diagnostic clones only; never override production peer guard or edit live trajectory.
#define main earlier_probe_main
#include "../../tests/mutual_topology_probe.cpp"
#undef main
#define CHECK(x) do{if(!(x)){std::cerr<<"line "<<__LINE__<<": "<<#x<<std::endl;return 1;}}while(0)
static std::vector<uint8_t> checkpoint_bytes(DFWorld* w){uint32_t n=0;if(df_save_size(w,&n))return {};std::vector<uint8_t> b(n);if(df_save(w,b.data(),n))return {};return b;}
static World restore_bytes(const std::vector<uint8_t>& b){return World(df_load(b.data(),uint32_t(b.size())),df_destroy);}
static bool guard(DFWorld& w,const Project& p,int budget_limit,int& left){
 w.budget=budget_limit;left=budget_limit;
 bool vertical=w.stage_down(p,0)||w.downward_project(p)||(w.stagedTerrainRecovery&&p.route[0]>=0?bool(p.upward&1u):p.far==w.neighbors(p.wall)[5]);
 return w.terrain_peer_carve_safe(p,vertical,left);
}
static bool same_project(const Project& a,const Project& b){return a.wall==b.wall&&a.face==b.face&&a.far==b.far&&a.kit1==b.kit1&&a.worker==b.worker&&a.progress==b.progress&&a.route==b.route&&a.upward==b.upward&&a.faces==b.faces;}
struct Counts {unsigned dual=0,both=0,blockedA=0,blockedB=0,mutual=0,snapshots=0,pairs=0,valid=0,syntheticMutual=0,budgetMutual=0,truncated=0;};
static bool inspect_pair(DFWorld& w,const Project& p,const Project& q,Counts& c,const char* output,bool synthetic){
 if(p.worker==q.worker||p.kit1==q.kit1||!w.terrain_footprints_disjoint(p,q))return true;
 w.terrainAccessDig=p;w.secondaryTerrainDig=q;
 if(!w.terrain_access_record_valid()||df_audit_logistics(&w))return true;
 bool va=live(w,p);w.swap_terrain_slots();bool vb=live(w,q);w.swap_terrain_slots();if(!va||!vb)return true;
 if(synthetic)++c.valid;
 int leftA=0,leftB=0;bool sa=guard(w,p,4096,leftA);w.swap_terrain_slots();bool sb=guard(w,q,4096,leftB);w.swap_terrain_slots();
 if(!synthetic){++c.both;c.blockedA+=!sa;c.blockedB+=!sb;}
 if(sa||sb)return true;
 // Separate finite-budget exhaustion from persistent deferral on this geometry.
 int la=0,lb=0;bool wideA=guard(w,p,20000,la);w.swap_terrain_slots();bool wideB=guard(w,q,20000,lb);w.swap_terrain_slots();
 if(wideA||wideB){++c.budgetMutual;return true;}
 if(synthetic)++c.syntheticMutual;else ++c.mutual;
 auto bytes=checkpoint_bytes(&w);auto canonical=restore_bytes(bytes);
 if(bytes.empty()||!canonical||checkpoint_bytes(canonical.get())!=bytes||!canonical->terrain_access_record_valid()||df_audit_logistics(canonical.get()))return false;
 if(!same_project(canonical->terrainAccessDig,p)||!same_project(canonical->secondaryTerrainDig,q))return false;
 int aa=0,bb=0;bool ca=guard(*canonical,p,4096,aa);canonical->swap_terrain_slots();bool cb=guard(*canonical,q,4096,bb);canonical->swap_terrain_slots();if(ca||cb)return false;
 std::ofstream f(output,std::ios::binary);f.write(reinterpret_cast<const char*>(bytes.data()),bytes.size());if(!f)return false;
 std::cout<<"MUTUAL_CANDIDATE synthetic="<<synthetic<<" tick="<<w.s.tick<<" walls="<<p.wall<<","<<q.wall<<" remaining="<<la<<","<<lb<<std::endl;
 // On the restored candidate, observe only complete ticks; no forced arbitration.
 if(df_journal_begin(canonical.get()))return false;
 const int uidA=canonical->items[p.kit1].uid,uidB=canonical->items[q.kit1].uid;
 auto state=[&](int uid){for(auto& item:canonical->items)if(item.uid==uid)return item.state;return -1;};
 for(int t=0;t<400&&!(state(uidA)==4&&state(uidB)==4);++t)if(df_step(canonical.get(),1)||df_audit_logistics(canonical.get())||!canonical->terrain_access_record_valid())return false;
 auto end=checkpoint_bytes(canonical.get());std::vector<DFCommand> cmds(df_journal_count(canonical.get()));if(df_journal_copy(canonical.get(),cmds.data(),cmds.size())!=int(cmds.size()))return false;
 World replayed(df_replay(bytes.data(),bytes.size(),cmds.data(),cmds.size(),canonical->s.tick),df_destroy);
 if(!replayed||checkpoint_bytes(replayed.get())!=end)return false;
 std::cout<<"CANDIDATE_CONTINUATION end="<<canonical->s.tick<<" installed="<<state(uidA)<<","<<state(uidB)<<" replay=PASS"<<std::endl;
 return true;
}
int main(int argc,char** argv){
 CHECK(argc==3);std::ifstream f(argv[1],std::ios::binary);std::vector<uint8_t> initial{std::istreambuf_iterator<char>(f),{}};
 auto w=restore_bytes(initial);CHECK(w&&w->concurrentTopologyRecovery&&w->terrainAccessDig.wall>=0&&w->secondaryTerrainDig.wall>=0&&!df_audit_logistics(w.get()));
 auto initialA=w->terrainAccessDig,initialB=w->secondaryTerrainDig;const int uidA=w->items[initialA.kit1].uid,uidB=w->items[initialB.kit1].uid;
 auto state=[&](int uid){for(auto& item:w->items)if(item.uid==uid)return item.state;return -1;};
 Counts c;CHECK(!df_journal_begin(w.get()));unsigned tick=0;
 for(;tick<1000;++tick){
  auto p=w->terrainAccessDig,q=w->secondaryTerrainDig;
  if(p.wall>=0&&q.wall>=0){++c.dual;
   if(p.progress==9&&q.progress==9&&at(*w,p.worker)==p.face&&at(*w,q.worker)==q.face){
    World clone(new DFWorld(*w),df_destroy);CHECK(inspect_pair(*clone,p,q,c,argv[2],false));
   }
   // Explore actual active geometry at multiple distinct times. Keep the
   // original live multi-stage candidates and add bounded one-stage alternatives.
   if(c.snapshots<16&&(c.dual==1||c.dual%3==0)){
    ++c.snapshots;World clone(new DFWorld(*w),df_destroy);
    clone->terrainAccessDig={};clone->secondaryTerrainDig={};
    auto ca=candidates(*clone,p.worker,p.kit1);clone->swap_terrain_slots();auto cb=candidates(*clone,q.worker,q.kit1);clone->swap_terrain_slots();
    // Candidate generation from current origin may miss routes that only
    // become viable after repositioning; these are diagnostic alternatives.
    p.progress=q.progress=9;ca.insert(ca.begin(),p);cb.insert(cb.begin(),q);
    unsigned local=0;
    for(auto a:ca){for(auto b:cb){if(local>=4096)break;++local;++c.pairs;
      if(!clone->terrain_footprints_disjoint(a,b))continue;
      clone->terrainAccessDig=a;clone->secondaryTerrainDig=b;place(*clone,a.worker,a.face);place(*clone,b.worker,b.face);
      CHECK(inspect_pair(*clone,a,b,c,argv[2],true));
    }if(local>=4096)break;}
    if(uint64_t(ca.size())*cb.size()>4096)++c.truncated;
    std::cout<<"search tick="<<w->s.tick<<" candidatesA="<<ca.size()<<" candidatesB="<<cb.size()<<" inspected="<<local<<std::endl;
   }
  }
  if(state(uidA)==4&&state(uidB)==4)break;
  CHECK(!df_step(w.get(),1)&&!df_audit_logistics(w.get())&&w->terrain_access_record_valid());
 }
 CHECK(tick<1000&&c.dual>0&&c.snapshots>0&&state(uidA)==4&&state(uidB)==4);
 auto expected=checkpoint_bytes(w.get());auto restored=restore_bytes(expected);CHECK(restored&&checkpoint_bytes(restored.get())==expected);
 std::vector<DFCommand> cmds(df_journal_count(w.get()));CHECK(df_journal_copy(w.get(),cmds.data(),cmds.size())==int(cmds.size()));
 World replayed(df_replay(initial.data(),initial.size(),cmds.data(),cmds.size(),w->s.tick),df_destroy);CHECK(replayed&&checkpoint_bytes(replayed.get())==expected);
 std::cout<<"TOPOLOGY_RESULT snapshots="<<c.snapshots<<" pairs="<<c.pairs<<" valid="<<c.valid<<" truncated="<<c.truncated<<" dual="<<c.dual<<" both_ready="<<c.both<<" primary_blocked="<<c.blockedA<<" secondary_blocked="<<c.blockedB<<" actual_mutual="<<c.mutual<<" synthetic_mutual="<<c.syntheticMutual<<" budget_mutual="<<c.budgetMutual<<" end="<<w->s.tick<<" installed=2 replay=PASS"<<std::endl;
 return 0;
}
