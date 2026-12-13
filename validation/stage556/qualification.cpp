#define FE_STAGE552_NO_MAIN
#include "../stage552/qualification.cpp"

// Isolate the production mutation primitive using organically admitted
// concurrent records. This deliberately bypasses tick/progress scheduling
// on independent clones only, not on the authoritative replay trajectory.
static bool same_project(const DFWorld::TerrainAccessDig& a,const DFWorld::TerrainAccessDig& b){
 return std::tie(a.wall,a.face,a.far,a.kit1,a.kit2,a.worker,a.progress,a.route,a.upward,a.faces)==
        std::tie(b.wall,b.face,b.far,b.kit1,b.kit2,b.worker,b.progress,b.route,b.upward,b.faces);
}
static int carve_boundary(DFWorld* source,bool second){
 auto cp=snap(source);CHECK(!cp.empty());
 const auto target=second?source->secondaryTerrainDig:source->terrainAccessDig;
 const auto peer=second?source->terrainAccessDig:source->secondaryTerrainDig;
 CHECK(target.wall>=0&&peer.wall>=0&&target.kit1!=peer.kit1&&target.worker!=peer.worker&&source->terrain_footprints_disjoint(target,peer));
 // Exactly the same swap lifetime as terrain_access_step: on exceptions
 // rollback happens in the active slot ordering, then scope restores order.
 auto carve=[&](DFWorld* n){
  struct Scope {DFWorld& w;bool second;Scope(DFWorld& v,bool b):w(v),second(b){if(second)w.swap_terrain_slots();}
   ~Scope(){if(second)w.swap_terrain_slots();}} scope(*n,second);
  return n->commit_terrain_carve(size_t(target.worker-1),target);
 };
 // Preflight the actual candidate independently; no claim or geometry edits.
 World preflight(df_load(cp.data(),uint32_t(cp.size())),df_destroy);CHECK(preflight);
 if(second)preflight->swap_terrain_slots();
 const auto& d=preflight->dwarves[target.worker-1];int origin=preflight->index(d.x,d.y,d.z),remaining=4096;
 preflight->budget=4096;std::vector<int> path;
 CHECK(preflight->terrain_goal_allowed(target.kit1)&&preflight->terrain_access_live(target,origin,remaining,path));
 CHECK(preflight->downward_project(target)&&preflight->global_stair_capacity_valid()&&preflight->terrain_peer_carve_safe(target,true,remaining));
 if(second)preflight->swap_terrain_slots();
 CHECK(snap(preflight.get())==cp);
 World control(df_load(cp.data(),uint32_t(cp.size())),df_destroy);CHECK(control&&!df_journal_begin(control.get()));
 auto peak0=peak_rss();auto started=std::chrono::steady_clock::now();
 size_t begin=scalar_allocations;CHECK(carve(control.get()));size_t allocations=scalar_allocations-begin;
 double elapsed=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-started).count();auto peak1=peak_rss();
 CHECK(allocations>8&&!control->solid(target.wall)&&control->naturalStairs.count(target.wall)&&
  same_project(second?control->terrainAccessDig:control->secondaryTerrainDig,peer)&&
  (second?control->secondaryTerrainDig:control->terrainAccessDig).wall==-1&&
  claim_at(control.get(),3,3,control->dwarves[0].z,1)&&claim_at(control.get(),8,3,control->dwarves[0].z,2)&&
  !df_audit_logistics(control.get())&&df_journal_count(control.get())==0);
 auto expected=snap(control.get());CHECK(!expected.empty()&&checkpoint(control.get()));
 // Direct carve is an internal operation, not a public journal command.
 // Replay begins at the resulting canonical checkpoint, never claims that
 // a journal with zero commands reproduces this out-of-tick mutation.
 CHECK(!df_step(control.get(),1)&&!df_audit_logistics(control.get()));
 auto next=snap(control.get());CHECK(!next.empty()&&replay_equal(control.get(),expected));
 size_t rejected=0,completed=0;
 for(size_t k=0;k<allocations;++k){
  World w(df_load(cp.data(),uint32_t(cp.size())),df_destroy);CHECK(w&&!df_journal_begin(w.get()));
  bool failed=false;bool committed=false;
  arm_lifecycle_fault(second?"secondary_carve":"primary_carve",long(k));
  try{committed=carve(w.get());}catch(const std::bad_alloc&){failed=true;}catch(...){disarm_lifecycle_fault();throw;}
  disarm_lifecycle_fault();
  if(failed){
   CHECK(snap(w.get())==cp&&df_journal_count(w.get())==0&&!df_audit_logistics(w.get()));
   CHECK(same_project(w->terrainAccessDig,source->terrainAccessDig)&&same_project(w->secondaryTerrainDig,source->secondaryTerrainDig));
   ++rejected;CHECK(carve(w.get()));
  }else{CHECK(committed);++completed;}
  CHECK(snap(w.get())==expected&&df_journal_count(w.get())==0&&!df_audit_logistics(w.get()));
  CHECK(!df_step(w.get(),1)&&!df_audit_logistics(w.get())&&snap(w.get())==next);
 }
 CHECK(rejected>=8&&rejected+completed==allocations&&snap(source)==cp);
 std::cout<<"CONCURRENT_CARVE_FAULTS slot="<<(second?"secondary":"primary")<<" cells="<<source->tiles.size()
  <<" allocations="<<allocations<<" exhaustive="<<allocations<<" rejected="<<rejected<<" completed="<<completed
  <<" elapsed_ms="<<elapsed<<" process_peak_before="<<peak0<<" process_peak_after="<<peak1
  <<" rollback=PASS peer=PASS retry=PASS next_tick=PASS replay_from_commit=PASS\n";return 0;
}
static int concurrent_carves(){
 DFConfig cfg{12,12,8,3,42};World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();auto fresh=snap(n);
 CHECK(!fresh.empty()&&!df_journal_begin(n)&&modes(n)&&!df_enable_structural_history(n)&&!df_enable_strict_repair_claims(n));
 int z=n->dwarves[0].z;
 CHECK(!df_fluid_excavate(n,3,3,z-1)&&!df_fluid_excavate(n,8,3,z-1));
 CHECK(!df_designate_structural_infrastructure(n,3,3,z,4,3)&&!df_supply_structural_item(n,4,0,0,z)&&wait_built(n,3,3,z,13,1));
 CHECK(!df_enable_automatic_bridge_spans(n)&&!df_designate_bridge_span(n,7,3,9,3,z));
 CHECK(!df_supply_structural_item(n,4,0,0,z)&&wait_built(n,8,3,z,13,2));
 CHECK(reserve_recovery_storage(n,z,16)&&overload_one(n,3,3,z,1)&&overload_one(n,8,3,z,2)&&full_access(n));
 bool dual=false;
 for(int t=0;t<1000;++t){
  CHECK(!df_step(n,1)&&!df_audit_logistics(n));
  if(n->terrainAccessDig.wall>=0&&n->secondaryTerrainDig.wall>=0){dual=true;break;}
 }
 CHECK(dual&&checkpoint(n)&&replay_equal(n,fresh));
 CHECK(!carve_boundary(n,false)&&!carve_boundary(n,true));
 // The real trajectory remains unmodified and must converge via normal
 // scheduling, with no direct carve calls or extra public commands.
 auto commands=journal_of(n);int a=-1,b=-1;
 for(int t=0;t<1000;++t){
  CHECK(!df_step(n,1)&&!df_audit_logistics(n)&&command_equal(commands,journal_of(n)));
  if(a<0&&state(n,3,3,z,2,13,1))a=n->s.tick;
  if(b<0&&state(n,8,3,z,2,13,2))b=n->s.tick;
  if(a>=0&&b>=0)break;
 }
 CHECK(a>=0&&b>=0&&checkpoint(n)&&replay_equal(n,fresh));
 std::cout<<"STRICT_CONCURRENT_CARVES both_slots=PASS authoritative_installs="<<a<<","<<b<<" actual_replay=PASS\n";return 0;
}
int main(){lifecycle_diagnostics();std::cout<<std::unitbuf;std::cerr<<std::unitbuf;int rc=concurrent_carves();if(!rc)std::cout<<"PASS Stage556 concurrent_carves\n";return rc;}
