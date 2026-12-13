#define FE_STAGE552_NO_MAIN
#include "../stage552/qualification.cpp"

static bool same_mixed_depth_project(const DFWorld::TerrainAccessDig& a,const DFWorld::TerrainAccessDig& b){
 return std::tie(a.wall,a.face,a.far,a.kit1,a.kit2,a.worker,a.progress,a.route,a.upward,a.faces)==
        std::tie(b.wall,b.face,b.far,b.kit1,b.kit2,b.worker,b.progress,b.route,b.upward,b.faces);
}
// Measure only the actual backup+mutation primitive on canonical independent
// clones. No timing assertions, no claim of isolated RSS or whole-tick cost.
// Both real projects must first pass live validation in their own slot order.
static int mixed_depth_transaction(DFWorld* source,bool second,const char* boundary){
 auto bytes=snap(source);CHECK(!bytes.empty());
 const auto target=second?source->secondaryTerrainDig:source->terrainAccessDig;
 const auto peer=second?source->terrainAccessDig:source->secondaryTerrainDig;
 CHECK(target.wall>=0&&(peer.wall<0||source->terrain_footprints_disjoint(target,peer)));
 World probe(df_load(bytes.data(),uint32_t(bytes.size())),df_destroy);CHECK(probe);
 if(second)probe->swap_terrain_slots();
 int at=probe->index(probe->dwarves[target.worker-1].x,probe->dwarves[target.worker-1].y,probe->dwarves[target.worker-1].z);
 int left=4096;probe->budget=4096;std::vector<int> path;
 CHECK(probe->terrain_goal_allowed(target.kit1)&&probe->terrain_access_live(target,at,left,path));
 CHECK((probe->staged_descent(target)||probe->downward_project(target))&&probe->global_stair_capacity_valid()&&probe->terrain_peer_carve_safe(target,true,left));
 if(second)probe->swap_terrain_slots();
 CHECK(snap(probe.get())==bytes);
 // Match the scheduler's slot swap lifetime even when the internal
 // transaction throws. All snapshots are in the authoritative slot order.
 auto carve=[&](DFWorld* n){
  struct Scope{DFWorld& w;bool second;Scope(DFWorld& v,bool b):w(v),second(b){if(second)w.swap_terrain_slots();}
   ~Scope(){if(second)w.swap_terrain_slots();}} scope(*n,second);
  return n->commit_terrain_carve(size_t(target.worker-1),target);
 };
 std::vector<double> samples;std::vector<uint8_t> expected,nextExpected;
 size_t minAlloc=SIZE_MAX,maxAlloc=0;auto peakBefore=peak_rss();
 for(int repeat=0;repeat<5;++repeat){
  World control(df_load(bytes.data(),uint32_t(bytes.size())),df_destroy);CHECK(control&&!df_journal_begin(control.get()));
  auto before=scalar_allocations;auto start=std::chrono::steady_clock::now();
  CHECK(carve(control.get()));
  auto elapsed=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
  size_t alloc=scalar_allocations-before;
  const auto tail=second?control->secondaryTerrainDig:control->terrainAccessDig;
  CHECK(!control->solid(target.wall)&&control->naturalStairs.count(target.wall)&&
   same_mixed_depth_project(second?control->terrainAccessDig:control->secondaryTerrainDig,peer)&&
   control->terrain_stair_required(tail)+1==control->terrain_stair_required(target)&&
   control->global_stair_capacity_valid()&&control->natural_stairs_valid()&&!df_audit_logistics(control.get())&&df_journal_count(control.get())==0);
  auto after=snap(control.get());CHECK(!after.empty()&&checkpoint(control.get()));
  if(repeat==0)expected=after;else CHECK(after==expected);
  CHECK(!df_step(control.get(),1)&&!df_audit_logistics(control.get())&&replay_equal(control.get(),after));
  auto next=snap(control.get());CHECK(!next.empty());
  if(repeat==0)nextExpected=next;else CHECK(next==nextExpected);
  samples.push_back(elapsed);minAlloc=std::min(minAlloc,alloc);maxAlloc=std::max(maxAlloc,alloc);
 }
 std::sort(samples.begin(),samples.end());
 CHECK(snap(source)==bytes);
 std::cout<<"MIXED_DEPTH_TRANSACTION cells="<<source->tiles.size()<<" boundary="<<boundary<<" slot="<<second<<" uid="<<target.kit1+1
  <<" tail="<<source->terrain_stair_required(target)<<" preflight_ops="<<4096-left
  <<" samples="<<samples.size()<<" min_ms="<<samples.front()<<" median_ms="<<samples[2]<<" max_ms="<<samples.back()
  <<" alloc_min="<<minAlloc<<" alloc_max="<<maxAlloc<<" process_peak_before="<<peakBefore
  <<" process_peak_after="<<peak_rss()<<" canonical=PASS peer=PASS replay_from_commit=PASS\n";
 // Exhaustively inject at every scalar allocation observed by the
 // deterministic five-control transaction. A failed allocation must leave
 // the complete pre-carve record and all installed stairs unchanged.
 CHECK(minAlloc==maxAlloc&&maxAlloc>=8&&maxAlloc<8192);
 size_t rejected=0,completed=0;
 for(size_t k=0;k<maxAlloc;++k){
  World trial(df_load(bytes.data(),uint32_t(bytes.size())),df_destroy);CHECK(trial&&!df_journal_begin(trial.get()));
  bool failed=false,committed=false;
  arm_lifecycle_fault(boundary,long(k));
  try{committed=carve(trial.get());}catch(const std::bad_alloc&){failed=true;}catch(...){disarm_lifecycle_fault();throw;}
  disarm_lifecycle_fault();
  if(failed){
   CHECK(snap(trial.get())==bytes&&!df_audit_logistics(trial.get())&&df_journal_count(trial.get())==0&&
    trial->naturalStairs==source->naturalStairs&&same_mixed_depth_project(trial->terrainAccessDig,source->terrainAccessDig)&&
    same_mixed_depth_project(trial->secondaryTerrainDig,source->secondaryTerrainDig));
   ++rejected;CHECK(carve(trial.get()));
  }else{CHECK(committed);++completed;}
  CHECK(snap(trial.get())==expected&&!df_audit_logistics(trial.get())&&df_journal_count(trial.get())==0);
  CHECK(!df_step(trial.get(),1)&&!df_audit_logistics(trial.get())&&snap(trial.get())==nextExpected);
 }
 CHECK(rejected>=8&&rejected+completed==maxAlloc&&snap(source)==bytes);
 std::cout<<"MIXED_DEPTH_FAULTS cells="<<source->tiles.size()<<" boundary="<<boundary<<" slot="<<second
  <<" uid="<<target.kit1+1<<" remaining="<<source->terrain_stair_required(target)
  <<" installed_before="<<source->naturalStairs.size()<<" peer_active="<<(peer.wall>=0)
  <<" exhaustive="<<maxAlloc<<" rejected="<<rejected<<" completed="<<completed
  <<" rollback=PASS peer=PASS retry=PASS next_tick=PASS\n";
 return 0;
}

static int stage561_mixed_depth(bool expanded){
 constexpr unsigned depth=4;
 DFConfig cfg{16,12,12,3,42};if(expanded){cfg.width=24;cfg.height=16;}
 World w(nullptr,df_destroy);int start=-1,row=-1,z=6;
 for(uint32_t seed=42;seed<170&&!w;++seed){
  cfg.seed=seed;World candidate(df_create(&cfg),df_destroy);CHECK(candidate);
  for(int y=3;y<=6&&start<0;++y)for(int x=3;x+int(depth)<=12&&start<0;++x){
   bool legal=true;
   for(unsigned j=0;j<depth;++j){
    int a=candidate->index(x+int(j),y,z-1-int(j));const auto& t=candidate->tiles[a];
    if(t.ore||!candidate->natural_stair_footing(a)||
      (j==0?(t.material!=2||t.hardness!=2):(t.material!=1||t.hardness!=5)))legal=false;
   }
   if(legal){start=x;row=y;}
  }
  if(start>=0)w=std::move(candidate);
 }
 CHECK(w&&start>=0);
 auto n=w.get();auto fresh=snap(n);
 CHECK(!fresh.empty()&&n->dwarves[0].z==z&&!df_journal_begin(n)&&modes(n)&&!df_enable_structural_history(n)&&!df_enable_strict_repair_claims(n));
 int x=start+int(depth),y=row,sx=3,sy=int(cfg.height)-3;
 int pit=n->index(x,y,z-int(depth)),shallow=n->index(sx,sy,z-1);
 auto open=[&](int xx,int yy,int low){
  for(int level=low;level<z;++level)if(n->solid(n->index(xx,yy,level))&&df_fluid_excavate(n,xx,yy,level))return false;
  return true;
 };
 for(unsigned j=1;j<depth;++j){
  int xx=start+int(j),faceZ=z-int(j);CHECK(open(xx,y,faceZ)&&open(xx,y+1,faceZ));
 }
 CHECK(open(x,y,z-int(depth))&&open(sx,sy,z-1));
 CHECK(n->walkable(pit)&&n->walkable(shallow)&&!n->connected(pit,shallow));
 CHECK(!df_designate_structural_infrastructure(n,x,y,z,4,3)&&!df_supply_structural_item(n,4,0,0,z)&&wait_built(n,x,y,z,13,1));
 CHECK(!df_designate_structural_infrastructure(n,sx,sy,z,4,3)&&!df_supply_structural_item(n,4,0,0,z)&&wait_built(n,sx,sy,z,13,2));
 CHECK(reserve_recovery_storage(n,z,24)&&overload_one(n,x,y,z,1)&&overload_one(n,sx,sy,z,2));
 CHECK(n->items[0].tile==pit&&n->items[1].tile==shallow&&claim_at(n,x,y,z,1)&&claim_at(n,sx,sy,z,2));
 // Public policy stages the first admission so the short repair cannot
 // finish before the deep search. The shallow claim and UID remain real.
 CHECK(!df_set_reconstruction_enabled(n,sx,sy,z,0)&&full_access(n)&&checkpoint(n)&&replay_equal(n,fresh));
 CHECK(!n->terrain_goal_pending(1));
 std::cout<<"MIXED_DEPTH_FIXTURE cells="<<n->tiles.size()<<" seed="<<cfg.seed<<" deep="<<pit<<" shallow="<<shallow<<" tick="<<n->s.tick<<"\n";
 bool deepAdmitted=false;int deepTick=-1;
 auto setup=journal_of(n);
 for(int t=0;t<500&&!deepAdmitted;++t){
  CHECK(!df_step(n,1)&&!df_audit_logistics(n)&&command_equal(setup,journal_of(n)));
  CHECK(claim_at(n,sx,sy,z,2)&&!n->terrain_goal_pending(1));
  for(auto p:{n->terrainAccessDig,n->secondaryTerrainDig})if(p.wall>=0){
   CHECK(p.kit1==0&&p.kit2==-1);
   if(n->staged_descent(p)&&n->terrain_stair_required(p)==depth){deepAdmitted=true;deepTick=n->s.tick;}
  }
 }
 CHECK(deepAdmitted&&n->naturalStairs.empty()&&checkpoint(n)&&replay_equal(n,fresh));
 CHECK(!df_set_reconstruction_enabled(n,sx,sy,z,1)&&claim_at(n,sx,sy,z,2)&&checkpoint(n)&&replay_equal(n,fresh));
 auto journal=journal_of(n);
 int overlap=-1,overlapTicks=0,deepInstalled=-1,shallowInstalled=-1,maxReserved=0;
 std::array<std::set<int>,2> carved;
 bool measured=false,intermediateMeasured=false,fullDepthOverlap=false;
 for(int t=0;t<2000;++t){
  auto first=n->terrainAccessDig,second=n->secondaryTerrainDig;
  CHECK(!df_step(n,1)&&!df_audit_logistics(n)&&command_equal(journal,journal_of(n))&&n->natural_stairs_valid()&&n->global_stair_capacity_valid());
  for(auto p:{first,second})if(p.wall>=0&&!n->solid(p.wall)&&n->naturalStairs.count(p.wall)){
   CHECK(p.kit1==0||p.kit1==1);carved[p.kit1].insert(p.wall);
   CHECK(checkpoint(n)&&replay_equal(n,fresh));
   std::cout<<"MIXED_DEPTH_CARVE cells="<<n->tiles.size()<<" tick="<<n->s.tick<<" uid="<<p.kit1+1<<" wall="<<p.wall<<"\n";
  }
  first=n->terrainAccessDig;second=n->secondaryTerrainDig;
  int reserved=int(n->terrain_stair_required(first)+n->terrain_stair_required(second));
  maxReserved=std::max(maxReserved,reserved);
  CHECK(n->naturalStairs.size()+size_t(reserved)<=DFWorld::naturalStairLimit);
  for(auto p:{first,second})if(p.wall>=0)CHECK(p.kit2==-1&&n->strict_terrain_claim_valid(p));
  if(first.wall>=0&&second.wall>=0){
   CHECK(first.kit1!=second.kit1&&first.worker!=second.worker&&n->terrain_footprints_disjoint(first,second));
   CHECK((first.kit1==0&&second.kit1==1)||(first.kit1==1&&second.kit1==0));
   auto deep=first.kit1==0?first:second;auto shallowProject=first.kit1==1?first:second;
   CHECK(n->staged_descent(deep)&&n->terrain_stair_required(shallowProject)==1);
   ++overlapTicks;fullDepthOverlap|=n->terrain_stair_required(deep)==depth;
   if(overlap<0){overlap=n->s.tick;CHECK(checkpoint(n)&&replay_equal(n,fresh));}
   if(!measured){
    std::cout<<"MIXED_DEPTH_DUAL cells="<<n->tiles.size()<<" tick="<<n->s.tick<<" deep_tail="<<n->terrain_stair_required(deep)
     <<" shallow_tail="<<n->terrain_stair_required(shallowProject)<<" workers="<<deep.worker<<","<<shallowProject.worker<<" reserved="<<reserved<<"\n";
    CHECK(!mixed_depth_transaction(n,false,"dual_primary")&&!mixed_depth_transaction(n,true,"dual_secondary"));measured=true;
   }
  }
  // Sample an organically reached, ready-to-carve intermediate tail.
  // The completed first pair is protected by the rollback comparison.
  if(!intermediateMeasured&&measured&&carved[0].size()==1){
   bool slot=second.kit1==0&&second.wall>=0;
   auto p=slot?second:first;
   if(p.wall>=0&&p.kit1==0&&p.progress==9&&n->staged_descent(p)&&n->terrain_stair_required(p)==depth-1){
    const auto& d=n->dwarves[p.worker-1];
    if(n->index(d.x,d.y,d.z)==p.face){
     CHECK(!mixed_depth_transaction(n,slot,"deep_intermediate"));intermediateMeasured=true;
    }
   }
  }
  if(deepInstalled<0&&state(n,x,y,z,2,13,1))deepInstalled=n->s.tick;
  if(shallowInstalled<0&&state(n,sx,sy,z,2,13,2))shallowInstalled=n->s.tick;
  CHECK(deepInstalled>=0?state(n,x,y,z,2,13,1):claim_at(n,x,y,z,1));
  CHECK(shallowInstalled>=0?state(n,sx,sy,z,2,13,2):claim_at(n,sx,sy,z,2));
  if(t%50==0){CHECK(checkpoint(n));std::cout<<"MIXED_DEPTH_PROGRESS cells="<<n->tiles.size()<<" tick="<<n->s.tick
   <<" slots="<<first.kit1<<","<<second.kit1<<" pins="<<n->pinnedTerrainKit<<","<<n->secondaryPinnedKit
   <<" stairs="<<n->naturalStairs.size()<<" reserved="<<reserved<<" installed="<<deepInstalled<<","<<shallowInstalled<<"\n";}
  if(deepInstalled>=0&&shallowInstalled>=0)break;
 }
 std::cout<<"MIXED_DEPTH_RESULT cells="<<n->tiles.size()<<" deep_admission="<<deepTick<<" overlap="<<overlap
  <<" overlap_ticks="<<overlapTicks<<" full_depth_overlap="<<fullDepthOverlap<<" intermediate_faults="<<intermediateMeasured<<" max_reserved="<<maxReserved
  <<" carves="<<carved[0].size()<<","<<carved[1].size()<<" installed="<<deepInstalled<<","<<shallowInstalled<<"\n";
 CHECK(overlap>=0&&overlapTicks>0&&measured&&intermediateMeasured&&deepInstalled>=0&&shallowInstalled>=0);
 CHECK(carved[0].size()==depth&&carved[1].size()==1&&n->naturalStairs.size()==depth+1);
 CHECK(claim_at(n,x,y,z,0)&&claim_at(n,sx,sy,z,0)&&checkpoint(n)&&replay_equal(n,fresh)&&!n->strict_nonbridge_recovery_pending());
 std::cout<<"STRICT_MIXED_DEPTH cells="<<n->tiles.size()<<" physical_falls=PASS dual_slots=PASS original_uids=PASS capacity=PASS replay=PASS\n";return 0;
}
int main(int argc,char** argv){lifecycle_diagnostics();std::cout<<std::unitbuf;std::cerr<<std::unitbuf;
 std::string mode=argc>1?argv[1]:"base";int rc=(mode=="base"||mode=="expanded")?stage561_mixed_depth(mode=="expanded"):1;
 if(!rc)std::cout<<"PASS Stage561 "<<mode<<"\n";return rc;}
