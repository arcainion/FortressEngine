#define FE_STAGE552_NO_MAIN
#include "../stage552/qualification.cpp"

// Public-only 4+1 recovery with both original claims eligible from the
// first scheduler tick. Keep the active area fixed while scaling world
// volume: this measures volume scaling, not a longer-distance workload.
// Observe the exact failing seed and intended four-stage geometry.
// All planner probes run on independently restored worlds, never on the
// authoritative trajectory. A large budget is diagnostic only.
static bool population_descent_probe(DFWorld* n,int start,int row,int z,int pit){
 auto cp=snap(n);if(cp.empty())return false;
 int stage=n->frontier_repair_stage(0),root=n->index(start,row,z);
 if(stage<0)return false;
 const auto& item=n->items[0];
 std::vector<std::pair<int,size_t>> nearby;
 unsigned alive=0,idle=0,connectedStage=0,scheduled=0;
 for(size_t i=0;i<n->dwarves.size();++i){
  const auto& d=n->dwarves[i];if(!d.health||(n->burial&&n->burial->buried(d.id)))continue;
  ++alive;
  if(n->hauling[i]>=0||n->building[i]>=0||n->tasks[i].target>=0||n->nutrition[i]>=0)continue;
  ++idle;int at=n->index(d.x,d.y,d.z);
  if(!n->connected(at,stage))continue;
  ++connectedStage;if((n->s.tick+i)%10==0)++scheduled;
  auto q=n->pos(at);nearby.emplace_back(std::abs(q[0]-start)+std::abs(q[1]-row)+std::abs(q[2]-z),i);
 }
 std::sort(nearby.begin(),nearby.end());
 std::cout<<"POPULATION_GATE tick="<<n->s.tick<<" stage="<<stage<<" source="<<item.tile<<" item_state="<<item.state
  <<" source_available="<<n->materialAvailable[4].count(0)<<" source_unsafe="<<n->unsafe_item_source(0)
  <<" source_material="<<n->tiles[item.tile].material<<" source_hardness="<<n->tiles[item.tile].hardness<<" impact_endpoint="<<n->strict_deep_impact_endpoint(0)
  <<" stage_free="<<n->freeStockpiles.count(stage)<<" stage_clear="<<n->construction_terrain_clear(stage)
  <<" pending="<<n->terrain_goal_pending(0)<<" allowed_primary="<<n->terrain_goal_allowed(0)
  <<" alive="<<alive<<" idle="<<idle<<" stage_connected="<<connectedStage<<" scheduled="<<scheduled
  <<" pins="<<n->pinnedTerrainKit<<","<<n->secondaryPinnedKit<<" deferred="<<n->deferredTerrainKit<<","<<n->secondaryDeferredKit
  <<" burial="<<(n->burial?n->burial->size():0)<<" root="<<root<<" root_items="<<n->itemsByTile.count(root)<<"\n";
 for(unsigned j=0;j<4;++j){
  int wall=n->index(start+int(j),row,z-1-int(j)),face=n->neighbors(wall)[5];unsigned live=0,dead=0;
  for(const auto& d:n->dwarves)if(n->index(d.x,d.y,d.z)==face){if(d.health)++live;else ++dead;}
  std::cout<<"POPULATION_GEOMETRY tick="<<n->s.tick<<" stage="<<j<<" wall="<<wall<<" face="<<face
   <<" terrain="<<n->access_barrier_terrain(wall,nullptr,true)<<" footing="<<n->natural_stair_footing(wall)
   <<" candidate_no_owner="<<n->natural_stair_candidate(wall)<<" face_live="<<live<<" face_dead="<<dead
   <<" face_items="<<n->itemsByTile.count(face)<<" face_stockpile="<<n->structuralStockpiles.count(face)
   <<" face_workshop="<<n->structuralWorkshops.count(face)<<" face_owned="<<n->construction_owned(face)<<"\n";
 }
 for(size_t k=0;k<std::min<size_t>(12,nearby.size());++k){
  auto i=nearby[k].second;World clone(df_load(cp.data(),uint32_t(cp.size())),df_destroy);if(!clone)return false;
  auto q=clone.get();auto d=q->dwarves[i];int at=q->index(d.x,d.y,d.z);
  DFWorld::TerrainAccessDig intended{q->index(start,row,z-1),root,pit,0,-1,int(i+1),0};
  intended.upward=16;
  for(unsigned j=0;j<4;++j){int wall=q->index(start+int(j),row,z-1-int(j));intended.route[j]=wall;intended.faces[j]=q->neighbors(wall)[5];}
  int left=4096;q->budget=4096;std::vector<int> path;
  bool exact=q->terrain_access_live(intended,at,left,path);int exactOps=4096-left;
  bool turning=q->terrain_turning_safe(intended),footprint=q->terrain_footprint_clear(intended);
  left=4096;q->budget=4096;auto normal=q->find_strict_nonbridge_access(i,at,left);int normalOps=4096-left;
  left=20000;q->budget=20000;const std::vector<int> goals{0};
  auto deep=q->find_multistage_descent(i,at,left,2,&goals);
  std::cout<<"POPULATION_PROBE tick="<<n->s.tick<<" worker="<<i+1<<" distance="<<nearby[k].first
   <<" origin="<<at<<" food="<<d.food<<" drink="<<d.drink<<" health="<<d.health
   <<" exact="<<exact<<" exact_ops="<<exactOps<<" turning="<<turning<<" footprint="<<footprint
   <<" normal_wall="<<normal.wall<<" normal_uid="<<normal.kit1<<" normal_ops="<<normalOps
   <<" deep_wall="<<deep.wall<<" deep_ops="<<20000-left<<"\n";
  if(snap(q)!=cp)return false;
 }
 return snap(n)==cp;
}

static int impact_tick_faults(const std::vector<uint8_t>& before,const std::vector<uint8_t>& after,int slot,int cell,int victim,bool exhaustive,bool deep=false);

static int stage563_scaled(int scale,bool population=false,bool deepFaults=false){
 constexpr unsigned depth=4;
 DFConfig cfg{32,32,16,3,42};
 if(scale==1){cfg.width=64;cfg.height=64;}
 if(scale==2){cfg.width=128;cfg.height=128;}
 if(scale==3){cfg.width=256;cfg.height=256;cfg.levels=64;}
 if(population)cfg.dwarves=1000;
 const bool extended=scale>=2;
 World w(nullptr,df_destroy);int start=-1,row=-1,z=int(cfg.levels)/2;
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
 int x=start+int(depth),y=row,sx=3,sy=11;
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
 CHECK((extended?local_storage(n,z,24):reserve_recovery_storage(n,z,24))&&overload_one(n,x,y,z,1)&&overload_one(n,sx,sy,z,2));
 CHECK(n->items[0].tile==pit&&n->items[1].tile==shallow&&claim_at(n,x,y,z,1)&&claim_at(n,sx,sy,z,2));
 CHECK(full_access(n));
 if(!extended)CHECK(checkpoint(n)&&replay_equal(n,fresh));
 CHECK(n->terrain_goal_pending(0)&&n->terrain_goal_pending(1)&&n->suppressedReconstruction.empty());
 const auto ready=n->s.tick;auto journal=journal_of(n);auto beforePeak=peak_rss();
 std::array<int,2> admission{{-1,-1}},installed{{-1,-1}};
 std::array<std::set<int>,2> carved;
 std::vector<double> latencies;uint64_t totalOps=0,maxOps=0,totalAlloc=0,maxAlloc=0;
 int dualTicks=0,firstDual=-1,maxReserved=0;std::vector<uint8_t> dualCheckpoint;uint32_t dualTick=0;
 std::cout<<"SCALED_READY cells="<<n->tiles.size()<<" workers="<<n->dwarves.size()<<" seed="<<cfg.seed<<" ready="<<ready
  <<" deep="<<pit<<" shallow="<<shallow<<" save_bytes="<<snap(n).size()<<" peak_before="<<beforePeak<<"\n";
 const bool buriedOriginal=n->solid(pit)&&!n->materialAvailable[4].count(0);
 int impactCleared=-1;unsigned buriedVictims=0;int impactVictim=-1;bool deepFaultQualified=false;
 if(buriedOriginal){for(const auto& d:n->dwarves)if(n->burial->buried(d.id)&&n->index(d.x,d.y,d.z)==pit){++buriedVictims;impactVictim=int(d.id);std::cout<<"POPULATION_IMPACT uid=1 victim="<<d.id<<" health="<<d.health<<" tile="<<pit<<" tick="<<n->s.tick<<"\n";}CHECK(buriedVictims>0);}
 if(deepFaults)CHECK(population&&scale==2&&cfg.seed==54&&buriedOriginal&&buriedVictims==1&&impactVictim>0);
 for(int t=0;t<2000;++t){
  std::vector<uint8_t> preImpact;
  if(deepFaults&&impactCleared<0&&!n->dwarves[impactVictim-1].health){preImpact=snap(n);CHECK(!preImpact.empty());}
  if(population&&scale==2&&admission[0]<0&&(t==0||t==20||t==80||t==200||t==600||t==1999))
   CHECK(population_descent_probe(n,start,row,z,pit));
  auto a=n->terrainAccessDig,b=n->secondaryTerrainDig;
  auto begin=scalar_allocations;auto startTime=std::chrono::steady_clock::now();
  int rc=df_step(n,1);
  auto elapsed=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-startTime).count();
  uint64_t allocations=uint64_t(scalar_allocations-begin),ops=uint64_t(n->work.expansions);
  latencies.push_back(elapsed);totalOps+=ops;maxOps=std::max(maxOps,ops);
  totalAlloc+=allocations;maxAlloc=std::max(maxAlloc,allocations);
  CHECK(!rc&&!df_audit_logistics(n)&&command_equal(journal,journal_of(n))&&n->global_stair_capacity_valid()&&n->natural_stairs_valid());
  if(buriedOriginal&&impactCleared<0&&!n->solid(pit)){
   impactCleared=n->s.tick;
   for(const auto& d:n->dwarves)if(n->index(d.x,d.y,d.z)==pit)CHECK(!n->burial->buried(d.id));
   CHECK(n->public_id(0)==1);
   if(deepFaults){
    auto postImpact=snap(n);CHECK(!preImpact.empty()&&!postImpact.empty());
    CHECK(!impact_tick_faults(preImpact,postImpact,0,pit,impactVictim,false,true)&&snap(n)==postImpact);
    deepFaultQualified=true;
   }
   std::cout<<"POPULATION_IMPACT_CLEARED tick="<<impactCleared<<" uid=1 available="<<n->materialAvailable[4].count(0)<<"\n";
  }
  for(auto p:{a,b})if(p.wall>=0&&!n->solid(p.wall)&&n->naturalStairs.count(p.wall)){
   CHECK(p.kit1==0||p.kit1==1);carved[p.kit1].insert(p.wall);
   if(!extended)CHECK(checkpoint(n));
   std::cout<<"SCALED_CARVE cells="<<n->tiles.size()<<" tick="<<n->s.tick<<" uid="<<p.kit1+1
    <<" wall="<<p.wall<<" ops="<<ops<<" tick_ms="<<elapsed<<" scalar_allocations="<<allocations<<"\n";
  }
  a=n->terrainAccessDig;b=n->secondaryTerrainDig;
  maxReserved=std::max(maxReserved,int(n->terrain_stair_required(a)+n->terrain_stair_required(b)));
  for(auto p:{a,b})if(p.wall>=0){
   CHECK((p.kit1==0||p.kit1==1)&&p.kit2==-1&&n->strict_terrain_claim_valid(p));
   if(admission[p.kit1]<0){admission[p.kit1]=n->s.tick;if(!extended)CHECK(checkpoint(n));}
  }
  if(a.wall>=0&&b.wall>=0){
   CHECK(a.kit1!=b.kit1&&a.worker!=b.worker&&n->terrain_footprints_disjoint(a,b));
   ++dualTicks;if(firstDual<0){firstDual=n->s.tick;if(extended){dualCheckpoint=snap(n);dualTick=n->s.tick;CHECK(!dualCheckpoint.empty());}else CHECK(checkpoint(n));}
  }
  if(installed[0]<0&&state(n,x,y,z,2,13,1))installed[0]=n->s.tick;
  if(installed[1]<0&&state(n,sx,sy,z,2,13,2))installed[1]=n->s.tick;
  CHECK(installed[0]>=0?state(n,x,y,z,2,13,1):claim_at(n,x,y,z,1));
  CHECK(installed[1]>=0?state(n,sx,sy,z,2,13,2):claim_at(n,sx,sy,z,2));
  if(t%100==0){if(!extended)CHECK(checkpoint(n));std::cout<<"SCALED_PROGRESS cells="<<n->tiles.size()<<" tick="<<n->s.tick
   <<" slots="<<a.kit1<<","<<b.kit1<<" pins="<<n->pinnedTerrainKit<<","<<n->secondaryPinnedKit
   <<" stairs="<<n->naturalStairs.size()<<" installed="<<installed[0]<<","<<installed[1]<<"\n";}
  if(installed[0]>=0&&installed[1]>=0)break;
 }
 std::sort(latencies.begin(),latencies.end());CHECK(!latencies.empty());
 auto percentile=[&](unsigned p){return latencies[(latencies.size()-1)*p/100];};
 std::cout<<"SCALED_RESOURCE cells="<<n->tiles.size()<<" ticks="<<latencies.size()
  <<" median_ms="<<percentile(50)<<" p95_ms="<<percentile(95)<<" max_ms="<<latencies.back()
  <<" total_expansions="<<totalOps<<" max_tick_expansions="<<maxOps<<" scalar_allocations="<<totalAlloc
  <<" max_tick_allocations="<<maxAlloc<<" process_peak_before="<<beforePeak<<" process_peak_after="<<peak_rss()<<"\n";
 std::cout<<"SCALED_RESULT cells="<<n->tiles.size()<<" ready="<<ready<<" admission="<<admission[0]<<","<<admission[1]
  <<" first_dual="<<firstDual<<" dual_ticks="<<dualTicks<<" max_reserved="<<maxReserved
  <<" carves="<<carved[0].size()<<","<<carved[1].size()<<" installed="<<installed[0]<<","<<installed[1]<<"\n";
 CHECK(!buriedOriginal||impactCleared>=int(ready));CHECK(!deepFaults||deepFaultQualified);
 CHECK(admission[0]>=int(ready)&&admission[1]>=int(ready)&&installed[0]>=admission[0]&&installed[1]>=admission[1]);
 CHECK(carved[0].size()>=depth&&carved[1].size()>=1&&claim_at(n,x,y,z,0)&&claim_at(n,sx,sy,z,0));
 CHECK(!n->strict_nonbridge_recovery_pending()&&n->suppressedReconstruction.empty());
 const auto cells=n->tiles.size();
 if(extended){
  CHECK(dualTicks>0&&dualTick>0&&!dualCheckpoint.empty()&&command_equal(journal,journal_of(n)));
  const auto end=n->s.tick;auto final=snap(n);CHECK(!final.empty()&&end>=dualTick);
  // Release the live world before loading or replaying the next one.
  w.reset();
  World restored(df_load(dualCheckpoint.data(),uint32_t(dualCheckpoint.size())),df_destroy);
  CHECK(restored&&snap(restored.get())==dualCheckpoint&&!df_audit_logistics(restored.get()));
  CHECK(restored->terrainAccessDig.wall>=0&&restored->secondaryTerrainDig.wall>=0);
  std::vector<uint8_t>().swap(dualCheckpoint);
  for(uint32_t t=dualTick;t<end;++t)CHECK(!df_step(restored.get(),1)&&!df_audit_logistics(restored.get())&&restored->global_stair_capacity_valid()&&restored->natural_stairs_valid());
  CHECK(snap(restored.get())==final);restored.reset();
  World replay(df_replay(fresh.data(),uint32_t(fresh.size()),journal.data(),int(journal.size()),end),df_destroy);
  CHECK(replay&&snap(replay.get())==final&&!df_audit_logistics(replay.get())&&state(replay.get(),x,y,z,2,13,1)&&state(replay.get(),sx,sy,z,2,13,2));
  replay.reset();
  std::cout<<"EXTENDED_SCALED cells="<<cells<<" workers="<<cfg.dwarves<<" dual_tick="<<dualTick<<" end="<<end<<" checkpoint_bytes="<<final.size()
   <<" process_peak_final="<<peak_rss()<<" dual_suffix=PASS fresh_replay=PASS\n";
 }else CHECK(checkpoint(n)&&replay_equal(n,fresh));
 std::cout<<"STRICT_SCALED cells="<<cells<<" unrestricted=PASS original_uids=PASS capacity=PASS replay=PASS\n";return 0;
}

// Seventeen isolated physical shallow claims, no synthetic natural stairs.
// The last claim is suppressed through public policy until sixteen actual
// pairs are installed; external reservation count must remain zero.
// Probe the real clearance routine on an isolated checkpoint, never
// inject allocation failures into the authoritative full-tick trajectory.
// A one-tick clock adjustment is permitted ONLY on the independent clone
// to reproduce the scheduler's phase gate. No worker or material is moved.
static int impact_clearance_faults(const std::vector<uint8_t>& before,int slot,int cell,int victim,bool exhaustive){
 std::vector<uint8_t> boundary;int worker=-1,phase=-1;
 for(int delta=0;delta<=1&&worker<0;++delta){
  World source(df_load(before.data(),uint32_t(before.size())),df_destroy);CHECK(source);
  source->s.tick+=delta;
  CHECK(source->solid(cell)&&source->burial->buried(uint32_t(victim))&&!source->dwarves[victim-1].health);
  if(source->terrainAccessDig.wall>=0||source->secondaryTerrainDig.wall>=0)continue;
  auto cp=snap(source.get());CHECK(!cp.empty());
  for(size_t i=0;i<source->dwarves.size();++i){
   if(!source->dwarves[i].health||(source->s.tick+i)%10||source->hauling[i]>=0||source->building[i]>=0)continue;
   World probe(df_load(cp.data(),uint32_t(cp.size())),df_destroy);CHECK(probe);
   auto d=probe->dwarves[i];probe->budget=4096;
   if(probe->strict_dead_impact_clearance(i,probe->index(d.x,d.y,d.z))&&!probe->solid(cell)){
    worker=int(i);phase=delta;boundary=cp;break;
   }
  }
 }
 std::cout<<"IMPACT_FAULT_BOUNDARY worker="<<worker+1<<" clock_delta="<<phase<<" bytes="<<boundary.size()<<"\n";
 CHECK(worker>=0&&!boundary.empty());
 auto invoke=[&](DFWorld* n){
  const auto d=n->dwarves[worker];n->budget=4096;
  return n->strict_dead_impact_clearance(size_t(worker),n->index(d.x,d.y,d.z));
 };
 auto load=[&](){return World(df_load(boundary.data(),uint32_t(boundary.size())),df_destroy);};
 World control=load();CHECK(control&&!df_journal_begin(control.get())&&snap(control.get())==boundary);
 size_t begin=scalar_allocations;CHECK(invoke(control.get()));size_t allocations=scalar_allocations-begin;
 CHECK(allocations>8&&!control->solid(cell)&&!control->burial->buried(uint32_t(victim))&&
  !control->dwarves[victim-1].health&&control->items[slot].tile==cell&&control->materialAvailable[4].count(slot)&&
  !df_audit_logistics(control.get())&&df_journal_count(control.get())==0);
 auto expected=snap(control.get());CHECK(!expected.empty()&&checkpoint(control.get()));
 CHECK(!df_step(control.get(),1)&&!df_audit_logistics(control.get())&&replay_equal(control.get(),expected));
 auto next=snap(control.get());CHECK(!next.empty());
 std::set<size_t> points;
 if(exhaustive){for(size_t i=0;i<allocations;++i)points.insert(i);}
 else{
  for(size_t i=0;i<std::min<size_t>(16,allocations);++i)points.insert(i);
  for(size_t i=1;i<=std::min<size_t>(32,allocations);++i)points.insert(allocations-i);
  for(size_t i=1;i<32;++i)points.insert(allocations*i/32);
 }
 unsigned rejected=0,completed=0;
 for(size_t k:points){
  World clone=load();CHECK(clone&&!df_journal_begin(clone.get()));
  bool failed=false,committed=false;
  arm_lifecycle_fault("strict_dead_impact_clearance",long(k));
  try{committed=invoke(clone.get());}catch(const std::bad_alloc&){failed=true;}catch(...){disarm_lifecycle_fault();throw;}
  disarm_lifecycle_fault();
  if(failed){
   CHECK(snap(clone.get())==boundary&&df_journal_count(clone.get())==0&&!df_audit_logistics(clone.get())&&
    clone->solid(cell)&&clone->burial->buried(uint32_t(victim))&&!clone->materialAvailable[4].count(slot));
   ++rejected;CHECK(invoke(clone.get()));
  }else{CHECK(committed);++completed;}
  CHECK(snap(clone.get())==expected&&!df_audit_logistics(clone.get())&&df_journal_count(clone.get())==0);
  CHECK(!df_step(clone.get(),1)&&!df_audit_logistics(clone.get())&&snap(clone.get())==next);
 }
 CHECK(rejected>=8&&rejected+completed==points.size()&&(!exhaustive||points.size()==allocations));
 std::cout<<"IMPACT_FAULTS exhaustive="<<exhaustive<<" allocations="<<allocations<<" sampled="<<points.size()<<" rejected="<<rejected
  <<" completed="<<completed<<" rollback=PASS original=PASS retry=PASS next_tick=PASS replay_from_commit=PASS\n";return 0;
}

// Exercise the complete public one-tick transaction, starting from the
// real authoritative pre-step checkpoint AFTER any public provisioning.
// No clock, worker, material or damage adjustment is allowed here.
static int impact_tick_faults(const std::vector<uint8_t>& before,const std::vector<uint8_t>& after,int slot,int cell,int victim,bool exhaustive,bool deep){
 auto load=[&](){return World(df_load(before.data(),uint32_t(before.size())),df_destroy);};
 World control=load();CHECK(control&&snap(control.get())==before&&!df_journal_begin(control.get()));
 CHECK(control->solid(cell)&&control->burial->buried(uint32_t(victim))&&!control->dwarves[victim-1].health);
 auto tick=control->s.tick;
 size_t begin=scalar_allocations;int rc=df_step(control.get(),1);size_t allocations=scalar_allocations-begin;
 CHECK(!rc&&allocations>8&&control->s.tick==tick+1&&snap(control.get())==after&&
  !control->solid(cell)&&!control->burial->buried(uint32_t(victim))&&control->items[slot].tile==cell&&
  control->materialAvailable[4].count(slot)&&!df_audit_logistics(control.get())&&df_journal_count(control.get())==0);
 CHECK(replay_equal(control.get(),before));
 CHECK(!df_step(control.get(),1)&&!df_audit_logistics(control.get()));
 auto next=snap(control.get());CHECK(!next.empty());
 std::set<size_t> points;
 if(exhaustive){for(size_t i=0;i<allocations;++i)points.insert(i);}
 else if(deep){
  for(size_t i=0;i<std::min<size_t>(8,allocations);++i)points.insert(i);
  for(size_t i=1;i<=std::min<size_t>(8,allocations);++i)points.insert(allocations-i);
  for(size_t i=1;i<16;++i)points.insert(allocations*i/16);
 }else{
  for(size_t i=0;i<std::min<size_t>(32,allocations);++i)points.insert(i);
  for(size_t i=1;i<=std::min<size_t>(64,allocations);++i)points.insert(allocations-i);
  for(size_t i=1;i<128;++i)points.insert(allocations*i/128);
 }
 unsigned rejected=0,completed=0;
 for(size_t k:points){
  World clone=load();CHECK(clone&&!df_journal_begin(clone.get()));
  arm_lifecycle_fault(deep?"strict_deep_impact_public_tick":"strict_impact_public_tick",long(k));
  int rc=df_step(clone.get(),1);disarm_lifecycle_fault();
  if(rc){
   CHECK(rc==-3&&clone->s.tick==tick&&snap(clone.get())==before&&df_journal_count(clone.get())==0&&
    !df_audit_logistics(clone.get())&&clone->solid(cell)&&clone->burial->buried(uint32_t(victim))&&
    !clone->materialAvailable[4].count(slot));
   ++rejected;CHECK(!df_step(clone.get(),1));
  }else ++completed;
  CHECK(snap(clone.get())==after&&df_journal_count(clone.get())==0&&!df_audit_logistics(clone.get()));
  CHECK(!df_step(clone.get(),1)&&!df_audit_logistics(clone.get())&&snap(clone.get())==next);
 }
 CHECK(rejected>=8&&rejected+completed==points.size()&&(!exhaustive||points.size()==allocations));
 std::cout<<(deep?"DEEP_IMPACT_PUBLIC_TICK":"IMPACT_PUBLIC_TICK")<<" exhaustive="<<exhaustive<<" tick="<<tick+1<<" allocations="<<allocations<<" sampled="<<points.size()
  <<" rejected="<<rejected<<" completed="<<completed<<" rollback=PASS retry=PASS next_tick=PASS replay=PASS clock_prepared=NO\n";return 0;
}

static int stage563_physical_capacity(bool compound=false,bool faults=false,bool exhaustive=false,bool tickFaults=false){
 DFConfig cfg{24,24,12,8,42};World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();auto fresh=snap(n);
 CHECK(!fresh.empty()&&!df_journal_begin(n)&&modes(n)&&!df_enable_structural_history(n)&&!df_enable_strict_repair_claims(n));
 int z=n->dwarves[0].z;
 // Long physical saturation requires a sustained colony workload. Use
 // real consumables via public commands, not prepared worker needs.
 CHECK(!df_enable_structural_nutrition_reservations(n));
 // modes() intentionally preserves the legacy workshop scan. With 17
 // completed/pending records and tick+worker smaller than every stage
 // key, that scan repeatedly sees the first16 and never visits the last.
 // Opt in at tick zero to the existing rotating full ordinal scan.
 CHECK(!df_enable_fair_construction_scheduling(n)&&n->fairConstructionScheduling&&!n->scalableWorkshopScheduling);
 std::cout<<"PHYSICAL_SCHEDULING fair="<<n->fairConstructionScheduling<<" scalable="<<n->scalableWorkshopScheduling
  <<" tick="<<n->s.tick<<" legacy_probe_limit=16\n";
 unsigned drinks=0,meals=0;
 auto provision=[&](){
  for(size_t i=0;i<n->dwarves.size();++i){
   const auto& d=n->dwarves[i];if(!d.health||n->nutrition[i]>=0)continue;
   int at=n->index(d.x,d.y,d.z);
   for(int type:{11,10}){
    if((type==11?d.drink:d.food)>=3000)continue;
    bool existing=false;
    int source=-1;
    auto legal=[&](int b){return b>=0&&n->walkable(b)&&!n->construction_owned(b)&&!n->structuralStockpiles.count(b)&&
      !n->terrain_footprint_reserved(b)&&!n->tiles[b].stairs&&!n->unsafe_heat(b)&&n->connected(at,b);};
    if(legal(at))source=at;else for(int b:n->neighbors(at))if(legal(b)){source=b;break;}
    if(source<0)continue;
    for(int id:n->materialAvailable[type])if(n->items[id].tile==source){existing=true;break;}
    if(existing)continue;
    auto xy=n->pos(source);if(df_supply_structural_item(n,type,xy[0],xy[1],xy[2]))return false;
    if(type==11)++drinks;else ++meals;
   }
  }
  return true;
 };
 auto health_log=[&](const char* phase,int uid){
  int alive=0,minDrink=10000,minFood=10000,minHealth=10000;
  for(const auto& d:n->dwarves)if(d.health){++alive;minDrink=std::min(minDrink,d.drink);minFood=std::min(minFood,d.food);minHealth=std::min(minHealth,d.health);}
  std::cout<<"PHYSICAL_NEEDS phase="<<phase<<" tick="<<n->s.tick<<" uid="<<uid<<" alive="<<alive
   <<" min_drink="<<minDrink<<" min_food="<<minFood<<" min_health="<<minHealth<<" drinks="<<drinks<<" meals="<<meals<<"\n";
 };
 auto step_provisioned=[&](){
  if(!provision())return false;
  auto commands=journal_of(n);
  return !df_step(n,1)&&!df_audit_logistics(n)&&command_equal(commands,journal_of(n));
 };
 std::array<int,17> uids{},slots{};
 std::vector<std::pair<int,int>> targets;
 for(int y:{3,7,11,15})for(int x:{3,7,11,15,19})if(targets.size()<17)targets.emplace_back(x,y);
 CHECK(targets.size()==17);
 for(size_t j=0;j<targets.size();++j){
  auto xy=targets[j];int x=xy.first,y=xy.second;
  CHECK(!df_fluid_excavate(n,x,y,z-1)&&!df_designate_structural_infrastructure(n,x,y,z,4,3));
  // Consumable UIDs interleave with kit UIDs. Record actual immutable
  // identity and slot at supply, never assume sequential kit numbering.
  int uid=int(n->nextUid),slot=-1;
  CHECK(!df_supply_structural_item(n,4,x-1,y,z));
  for(size_t k=0;k<n->items.size();++k)if(n->public_id(int(k))==uid){slot=int(k);break;}
  CHECK(slot>=0&&n->items[slot].type==4);
  uids[j]=uid;slots[j]=slot;
  int target=n->index(x,y,z),stage=-1;
  for(auto e:n->constructionTargets)if(e.second==target)stage=e.first;
  CHECK(stage>=0&&n->structuralWorkshops.count(stage));
  // Quantify the original legacy scan exclusion without invoking it or
  // modifying the authoritative trajectory. At ordinal17 the pending
  // stage must be outside the first16 in at least one worker's old scan.
  if(j==16){
   int excluded=0;
   for(const auto& d:n->dwarves){
    auto it=n->structuralWorkshops.lower_bound(int((uint64_t(n->s.tick)+d.id)%n->tiles.size()));
    if(it==n->structuralWorkshops.end())it=n->structuralWorkshops.begin();
    bool seen=false;
    for(size_t k=0;k<std::min<size_t>(16,n->structuralWorkshops.size());++k){
     if(it->first==stage)seen=true;
     if(++it==n->structuralWorkshops.end())it=n->structuralWorkshops.begin();
    }
    if(!seen)++excluded;
   }
   std::cout<<"PHYSICAL_LEGACY_WINDOW tick="<<n->s.tick<<" stage="<<stage
    <<" workshop_count="<<n->structuralWorkshops.size()<<" workers_excluded="<<excluded<<"\n";
   CHECK(excluded>0&&n->structuralWorkshops.size()==17);
  }
  for(int t=0;t<600&&!state(n,x,y,z,2,13,uid);++t){
   CHECK(step_provisioned());
   if(t%50==0&&j==16){
    auto& v=n->items[slot];auto& job=n->structuralWorkshops.at(stage);
    std::cout<<"PHYSICAL_CONSTRUCTION_PROBE tick="<<n->s.tick<<" uid="<<uid<<" stage="<<stage
     <<" orders="<<job.orders<<" progress="<<job.progress<<" item_state="<<v.state<<" item_tile="<<v.tile
     <<" worker="<<v.worker<<" destination="<<v.destination<<" stage_free="<<n->freeStockpiles.count(stage)
     <<" terrain_clear="<<n->construction_terrain_clear(stage)<<" items_clear="<<n->construction_items_clear(stage)
     <<" available="<<n->materialAvailable[4].count(slot)<<"\n";
   }
  }
  health_log("build",uid);
  CHECK(state(n,x,y,z,2,13,uid));
  std::cout<<"PHYSICAL_BUILD uid="<<uid<<" ordinal="<<j+1<<" tick="<<n->s.tick<<" target="<<n->index(x,y,z)<<"\n";
 }
 CHECK(reserve_recovery_storage(n,z,136));
 // Observe the exact previous overload sequence independently before
 // changing the fixture. Masonry impact can seal a landing containing a
 // worker; a dead buried worker is not a live rescue objective.
 auto beforeOverload=snap(n);CHECK(!beforeOverload.empty());
 {
  World probe(df_load(beforeOverload.data(),uint32_t(beforeOverload.size())),df_destroy);CHECK(probe);
  for(size_t j=0;j<targets.size();++j){
   auto xy=targets[j];CHECK(overload_one(probe.get(),xy.first,xy.second,z,uids[j]));
   int landing=probe->index(xy.first,xy.second,z-1),id=slots[j];
   std::cout<<"PHYSICAL_ORIGINAL_IMPACT uid="<<uids[j]<<" landing="<<landing<<" item_tile="<<probe->items[id].tile
    <<" solid="<<probe->solid(landing)<<" hardness="<<probe->tiles[landing].hardness
    <<" material_available="<<probe->materialAvailable[4].count(id)<<"\n";
  }
  for(const auto& d:probe->dwarves){
   int at=probe->index(d.x,d.y,d.z);
   std::cout<<"PHYSICAL_ORIGINAL_WORKER worker="<<d.id<<" pos="<<at<<" health="<<d.health
    <<" buried="<<(probe->burial&&probe->burial->buried(d.id))<<"\n";
  }
  CHECK(!df_audit_logistics(probe.get())&&snap(n)==beforeOverload);
 }
 // Capacity-only qualification must not conflate a physical connector
 // limit with a separate worker-burial disaster. Wait by ordinary ticks
 // until all target and landing cells are unoccupied, then apply the same
 // public overloads without intervening scheduler ticks.
 auto clear_occupancy=[&](){
  for(auto xy:targets){
   int top=n->index(xy.first,xy.second,z),bottom=n->neighbors(top)[4];
   for(const auto& d:n->dwarves)if(d.health){
    int at=n->index(d.x,d.y,d.z);if(at==top||at==bottom)return false;
   }
  }return true;
 };
 int waited=0;
 if(!compound){
  for(;waited<300&&!clear_occupancy();++waited)CHECK(step_provisioned());
  CHECK(clear_occupancy());
 }
 std::cout<<"PHYSICAL_OVERLOAD_CLEAR tick="<<n->s.tick<<" waited="<<waited<<" compound="<<compound<<"\n";
 int buriedSlot=-1,buriedCell=-1,buriedWorker=-1,death=-1,clearance=-1;
 for(size_t j=0;j<targets.size();++j){
  auto xy=targets[j];CHECK(overload_one(n,xy.first,xy.second,z,uids[j]));
  int landing=n->index(xy.first,xy.second,z-1);
  CHECK(n->items[slots[j]].tile==landing);
  if(compound&&n->solid(landing)){
   CHECK(buriedSlot<0&&n->tiles[landing].hardness==1&&!n->materialAvailable[4].count(slots[j]));
   buriedSlot=slots[j];buriedCell=landing;
   for(const auto& d:n->dwarves)if(n->index(d.x,d.y,d.z)==landing&&n->burial->buried(d.id)){CHECK(buriedWorker<0);buriedWorker=int(d.id);}
   CHECK(buriedWorker>0);
  }else CHECK(n->walkable(landing)&&n->materialAvailable[4].count(slots[j]));
 }
 if(compound){CHECK(buriedSlot>=0&&buriedWorker>0&&n->dwarves[buriedWorker-1].health);
  std::cout<<"COMPOUND_IMPACT uid="<<n->public_id(buriedSlot)<<" tile="<<buriedCell<<" worker="<<buriedWorker<<" tick="<<n->s.tick<<"\n";
 }else CHECK(std::all_of(n->dwarves.begin(),n->dwarves.end(),[](const DFDwarf& d){return d.health>0;})&&(!n->burial||!n->burial->size()));
 auto last=targets.back();
 CHECK(!df_set_reconstruction_enabled(n,last.first,last.second,z,0)&&full_access(n)&&checkpoint(n)&&replay_equal(n,fresh));
 CHECK(n->naturalStairs.empty()&&n->natural_stair_claimed()==0&&df_get_natural_stair_available(n)==16);
 std::array<int,17> installed;installed.fill(-1);
 int saturation=-1;std::vector<uint8_t> preClear;
 for(int t=0;t<3000;++t){
  if(faults&&death>=0&&clearance<0){preClear=snap(n);CHECK(!preClear.empty());}
  if(tickFaults&&death>=0&&clearance<0){
   CHECK(provision());preClear=snap(n);CHECK(!preClear.empty());
   auto commands=journal_of(n);CHECK(!df_step(n,1)&&!df_audit_logistics(n)&&command_equal(commands,journal_of(n)));
  }else CHECK(step_provisioned());
  CHECK(n->natural_stairs_valid()&&n->global_stair_capacity_valid()&&n->natural_stair_claimed()==0);
  if(compound){
   if(death<0&&!n->dwarves[buriedWorker-1].health){death=n->s.tick;CHECK(checkpoint(n));std::cout<<"COMPOUND_DEATH tick="<<death<<"\n";}
   if(clearance<0&&!n->solid(buriedCell)){
    clearance=n->s.tick;CHECK(death>=0&&!n->burial->buried(uint32_t(buriedWorker))&&
     n->items[buriedSlot].tile==buriedCell&&n->materialAvailable[4].count(buriedSlot)&&checkpoint(n)&&replay_equal(n,fresh));
    std::cout<<"COMPOUND_CLEARANCE tick="<<clearance<<" uid="<<n->public_id(buriedSlot)<<"\n";
    if(faults){auto unchanged=snap(n);CHECK(!preClear.empty()&&!impact_clearance_faults(preClear,buriedSlot,buriedCell,buriedWorker,exhaustive)&&snap(n)==unchanged);}
    if(tickFaults){auto unchanged=snap(n);CHECK(!preClear.empty()&&!impact_tick_faults(preClear,unchanged,buriedSlot,buriedCell,buriedWorker,exhaustive)&&snap(n)==unchanged);}
   }
   if(death>=0)CHECK(!n->dwarves[buriedWorker-1].health);
  }
  CHECK(claim_at(n,last.first,last.second,z,uids[16])&&!n->terrain_goal_pending(slots[16]));
  for(size_t j=0;j<16;++j){
   auto xy=targets[j];int uid=uids[j];
   if(installed[j]<0&&state(n,xy.first,xy.second,z,2,13,uid)){
    installed[j]=n->s.tick;std::cout<<"PHYSICAL_INSTALL uid="<<uid<<" tick="<<n->s.tick<<" pairs="<<n->naturalStairs.size()<<"\n";
   }
   CHECK(installed[j]>=0?state(n,xy.first,xy.second,z,2,13,uid):claim_at(n,xy.first,xy.second,z,uid));
  }
  if(t%100==0){CHECK(checkpoint(n));health_log("recovery",0);std::cout<<"PHYSICAL_PROGRESS tick="<<n->s.tick<<" pairs="<<n->naturalStairs.size()
   <<" slots="<<n->terrainAccessDig.kit1<<","<<n->secondaryTerrainDig.kit1<<" installed="
   <<std::count_if(installed.begin(),installed.end(),[](int v){return v>=0;})<<"\n";}
  if(std::all_of(installed.begin(),installed.begin()+16,[](int v){return v>=0;})){saturation=n->s.tick;break;}
 }
 if(saturation<0){
  for(size_t j=0;j<16;++j)if(installed[j]<0){
   int id=slots[j],stage=n->frontier_repair_stage(id);const auto& v=n->items[id];
   std::cout<<"PHYSICAL_STALLED uid="<<uids[j]<<" tile="<<v.tile<<" state="<<v.state<<" solid="<<n->solid(v.tile)
    <<" available="<<n->materialAvailable[4].count(id)<<" stage="<<stage
    <<" stage_free="<<n->freeStockpiles.count(stage)<<" stage_clear="<<(stage>=0&&n->construction_terrain_clear(stage))
    <<" pins="<<n->pinnedTerrainKit<<","<<n->secondaryPinnedKit<<" deferred="<<n->deferredTerrainKit<<","<<n->secondaryDeferredKit<<"\n";
   auto cp=snap(n);
   for(size_t i=0;i<n->dwarves.size();++i){
    World probe(df_load(cp.data(),uint32_t(cp.size())),df_destroy);CHECK(probe);
    const auto& d=probe->dwarves[i];int at=probe->index(d.x,d.y,d.z);
    if(!d.health)continue;
    int remaining=4096;probe->budget=4096;
    auto local=probe->find_claim_local_descent(i,at,remaining,true);
    int used=4096-remaining;remaining=4096;probe->budget=4096;
    auto standard=probe->find_terrain_access(i,at,remaining);
    std::cout<<"PHYSICAL_STALLED_PROBE uid="<<uids[j]<<" worker="<<i+1<<" pos="<<at
     <<" stage_connected="<<(stage>=0&&probe->connected(at,stage))<<" source_connected="<<probe->connected(at,v.tile)
     <<" local_wall="<<local.wall<<" local_ops="<<used<<" standard_wall="<<standard.wall<<" standard_ops="<<4096-remaining<<"\n";
   }
   CHECK(snap(n)==cp);
  }
 }
 CHECK(saturation>=0&&n->naturalStairs.size()==16&&df_get_natural_stair_available(n)==0&&checkpoint(n)&&replay_equal(n,fresh));
 CHECK(!df_set_reconstruction_enabled(n,last.first,last.second,z,1)&&n->terrain_goal_pending(slots[16]));
 auto physical=n->naturalStairs;
 for(int t=0;t<20;++t){
  CHECK(step_provisioned()&&n->naturalStairs==physical&&
   df_get_natural_stair_available(n)==0&&claim_at(n,last.first,last.second,z,uids[16])&&n->items[slots[16]].state==0);
  CHECK(n->terrainAccessDig.wall<0&&n->secondaryTerrainDig.wall<0);
 }
 int removed=-1;
 for(int a:physical){
  int top=n->neighbors(a)[5];bool occupied=n->itemsByTile.count(a)||n->itemsByTile.count(top);
  for(auto d:n->dwarves){int at=n->index(d.x,d.y,d.z);if(at==a||at==top)occupied=true;}
  if(!occupied){removed=a;break;}
 }
 CHECK(removed>=0);
 auto p=n->pos(removed);
 CHECK(!df_remove_stairs(n,p[0],p[1],p[2])&&checkpoint(n)&&replay_equal(n,fresh));
 int release=n->s.tick;physical.erase(removed);
 int admission=-1;
 for(int t=0;t<1000;++t){
  CHECK(step_provisioned()&&n->natural_stairs_valid()&&n->global_stair_capacity_valid()&&n->natural_stair_claimed()==0);
  CHECK(std::includes(n->naturalStairs.begin(),n->naturalStairs.end(),physical.begin(),physical.end()));
  for(auto q:{n->terrainAccessDig,n->secondaryTerrainDig})if(q.wall>=0){
   CHECK(q.kit1==slots[16]&&q.kit2==-1&&n->strict_terrain_claim_valid(q));
   if(admission<0){admission=n->s.tick;CHECK(checkpoint(n));}
  }
  if(state(n,last.first,last.second,z,2,13,uids[16])){installed[16]=n->s.tick;break;}
  CHECK(claim_at(n,last.first,last.second,z,uids[16]));
 }
 health_log("final",uids[16]);
 std::cout<<"PHYSICAL_RESULT saturated="<<saturation<<" release="<<release<<" admission="<<admission
  <<" final_install="<<installed[16]<<" pairs="<<n->naturalStairs.size()<<" external="<<n->natural_stair_claimed()
  <<" available="<<df_get_natural_stair_available(n)<<"\n";
 CHECK(admission>release&&installed[16]>=admission&&n->naturalStairs.size()==16&&df_get_natural_stair_available(n)==0);
 for(size_t j=0;j<targets.size();++j){auto xy=targets[j];CHECK(state(n,xy.first,xy.second,z,2,13,uids[j])&&claim_at(n,xy.first,xy.second,z,0));}
 CHECK(checkpoint(n)&&replay_equal(n,fresh)&&!n->strict_nonbridge_recovery_pending());
 if(compound){CHECK(death>=0&&clearance>=death);std::cout<<"STRICT_COMPOUND death="<<death<<" clearance="<<clearance<<" original_uid="<<n->public_id(buriedSlot)<<" all_originals=PASS replay=PASS\n";}
 std::cout<<"STRICT_PHYSICAL_CAPACITY physical_pairs=16 external=0 original_uids=17 release=PASS replay=PASS\n";return 0;
}
// Maximum-volume burial guard resource measurement using real public
// falling masonry impact, not a prepared ledger. Direct tick comparison
// is isolated to a restored checkpoint with automatic overload disabled.
static int maximum_burial_profile(){
 DFConfig cfg{256,256,64,5,42};World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();
 auto fresh=snap(n);CHECK(!fresh.empty()&&!df_journal_begin(n)&&modes(n)&&!df_enable_structural_history(n)&&!df_enable_strict_repair_claims(n));
 int z=n->dwarves[0].z;
 CHECK(!df_designate_structural_wall(n,5,5,z,4)&&!df_supply_structural_item(n,4,0,0,z)&&wait_built(n,5,5,z,7,1));
 CHECK(!df_designate_structural_wall(n,1,1,z,4)&&!df_supply_structural_item(n,4,0,0,z)&&wait_built(n,1,1,z,7,2));
 CHECK(full_access(n)&&!n->automaticOverload);
 int cell=-1;uint32_t victim=0;
 for(int t=0;t<100&&cell<0;++t){
  std::map<int,std::vector<uint32_t>> occupied;
  for(const auto& d:n->dwarves)if(d.health)occupied[n->index(d.x,d.y,d.z)].push_back(uint32_t(d.id));
  for(auto& e:occupied){
   int p=e.first,above=n->neighbors(p)[5],below=n->neighbors(p)[4];
   if(e.second.size()!=1||!n->pass(p)||n->tiles[p].stairs||n->tiles[p].water||n->tiles[p].designation||
     n->construction_owned(p)||n->structuralStockpiles.count(p)||above<0||!n->pass(above)||
     n->tiles[above].stairs||n->gravity_landing(above)!=p||below<0||!n->solid(below)||!n->graph_grounded(below))continue;
   cell=p;victim=e.second.front();break;
  }
  if(cell<0)CHECK(!df_step(n,1)&&!df_audit_logistics(n));
 }
 CHECK(cell>=0&&victim>0);auto at=n->pos(cell);
 CHECK(!df_supply_structural_item(n,4,at[0],at[1],at[2]+1));
 for(int t=0;t<30&&!n->burial->buried(victim);++t)CHECK(!df_step(n,1)&&!df_audit_logistics(n));
 CHECK(n->burial->buried(victim)&&n->solid(cell)&&!n->automaticOverload);
 auto before=snap(n);auto commands=journal_of(n);CHECK(!before.empty());
 auto tick=n->s.tick;auto peakBefore=peak_rss();size_t alloc=scalar_allocations;
 auto start=std::chrono::steady_clock::now();int rc=df_step(n,1);
 double guarded=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
 size_t guardedAlloc=scalar_allocations-alloc;auto peakGuarded=peak_rss();
 CHECK(!rc&&n->s.tick==tick+1&&!df_audit_logistics(n)&&command_equal(commands,journal_of(n)));
 auto after=snap(n);CHECK(!after.empty());w.reset();
 World direct(df_load(before.data(),uint32_t(before.size())),df_destroy);CHECK(direct&&snap(direct.get())==before);
 alloc=scalar_allocations;start=std::chrono::steady_clock::now();direct->tick();
 double unguarded=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
 size_t directAlloc=scalar_allocations-alloc;
 CHECK(snap(direct.get())==after&&!df_audit_logistics(direct.get()));direct.reset();
 World replay(df_replay(fresh.data(),uint32_t(fresh.size()),commands.data(),int(commands.size()),tick+1),df_destroy);
 CHECK(replay&&snap(replay.get())==after&&!df_audit_logistics(replay.get()));
 std::cout<<"MAX_BURIAL_PROFILE cells="<<replay->tiles.size()<<" workers="<<cfg.dwarves<<" tick="<<tick+1
  <<" guarded_ms="<<guarded<<" guarded_alloc="<<guardedAlloc<<" direct_ms="<<unguarded<<" direct_alloc="<<directAlloc
  <<" peak_before="<<peakBefore<<" peak_after_guard="<<peakGuarded<<" process_peak_final="<<peak_rss()
  <<" canonical_equal=PASS fresh_replay=PASS\n";return 0;
}

// Public excavation isolates one native soil voxel above an empty cell.
// The actual displacement is scheduled by the structural scanner, not a
// direct invocation of a private fall routine. This fixture requires a
// structural move, not a worker casualty; report any burial observed.
static int natural_collapse_tick_faults(bool populated=false){
 DFConfig cfg{24,24,12,5,42};World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();
 auto fresh=snap(n);CHECK(!fresh.empty()&&!df_journal_begin(n)&&modes(n)&&!df_enable_structural_history(n)&&!df_enable_strict_repair_claims(n));
 int z=n->dwarves[0].z;
 CHECK(!df_designate_structural_wall(n,5,5,z,4)&&!df_supply_structural_item(n,4,0,0,z)&&wait_built(n,5,5,z,7,1));
 CHECK(!df_designate_structural_wall(n,1,1,z,4)&&!df_supply_structural_item(n,4,0,0,z)&&wait_built(n,1,1,z,7,2));
 CHECK(full_access(n)&&n->incrementalStructural&&n->populatedStructural&&n->burial&&!n->burial->size()&&!n->automaticOverload);
 int x=10,y=10,shaft=-1,roof=-1,landing=-1;uint32_t victim=0;
 if(populated){
  // Observe a naturally occupied surface tile. Excavate an adjoining
  // underground room and a shaft beneath the observed worker. The worker
  // falls into the shaft and enters the room using ordinary idle movement.
  for(int attempt=0;attempt<80&&shaft<0;++attempt){
  for(const auto& d:n->dwarves){
   if(!d.health||d.z!=z||d.x<1||d.y<1||d.x>=cfg.width-2||d.y>=cfg.height-2)continue;
   int at=n->index(d.x,d.y,z);
   if(!n->walkable(at)||n->tiles[at].stairs||n->tiles[at].water||n->construction_owned(at)||n->structuralStockpiles.count(at)||n->itemsByTile.count(at))continue;
   int low=n->index(d.x,d.y,z-2),upper=n->neighbors(low)[5],foot=n->neighbors(low)[4];
   if(!n->solid(low)||!n->solid(upper)||!n->solid(foot))continue;
   auto ns=n->neighbors(low);
   for(int k=0;k<4;++k){
    int b=ns[k];if(b<0||!n->solid(b)||!n->solid(n->neighbors(b)[5])||!n->solid(n->neighbors(b)[4]))continue;
    auto q=n->pos(b);if(q[0]<1||q[1]<1||q[0]>=cfg.width-2||q[1]>=cfg.height-2)continue;
    int surface=n->index(q[0],q[1],z);if(!n->pass(surface)||n->construction_owned(surface)||n->structuralStockpiles.count(surface))continue;
    bool clear=true;auto r=n->neighbors(n->neighbors(b)[5]);for(int j=0;j<4;++j)if(r[j]<0||!n->solid(r[j])||n->construction_owned(r[j]))clear=false;
    if(!clear)continue;
    x=q[0];y=q[1];shaft=low;victim=uint32_t(d.id);break;
   }
   if(shaft>=0)break;
  }
  if(shaft<0)CHECK(!df_step(n,1)&&!df_audit_logistics(n)&&!n->burial->size());
  }
  // At this fixture's early tick, workers can still be on map edges.
  // Do not synthesize a position; the caller must see a failed setup
  // if there is no safe observed starting position.
  CHECK(shaft>=0&&victim>0);
  auto q=n->pos(shaft);
  CHECK(!df_fluid_excavate(n,x,y,z-2)&&!df_fluid_excavate(n,q[0],q[1],z-2)&&!df_fluid_excavate(n,q[0],q[1],z-1));
  landing=n->index(x,y,z-2);roof=n->neighbors(landing)[5];
  auto occupied=[&](){const auto& d=n->dwarves[victim-1];return d.health&&n->index(d.x,d.y,d.z)==landing;};
  for(int t=0;t<200&&!occupied();++t)CHECK(!df_step(n,1)&&!df_audit_logistics(n)&&!n->burial->size()&&n->solid(roof));
  CHECK(occupied()&&n->walkable(landing)&&n->walkable(shaft));
  // Lower the adjoining shaft floor to remove the horizontal escape
  // route. The isolated chamber still has its own grounded footing.
  CHECK(!df_fluid_excavate(n,q[0],q[1],z-3)&&!n->walkable(shaft)&&n->walkable(landing));
  std::cout<<"POPULATED_COLLAPSE_SETUP victim="<<victim<<" landing="<<landing<<" shaft="<<shaft<<" tick="<<n->s.tick<<" observed=1\n";
 }else{
  roof=n->index(x,y,z-1);landing=n->index(x,y,z-2);
  CHECK(n->solid(roof)&&n->solid(landing)&&n->solid(n->neighbors(landing)[4]));
  CHECK(!df_fluid_excavate(n,x,y,z-2));
 }
 for(int k=0;k<4;++k){int b=n->neighbors(roof)[k];if(n->solid(b)){auto p=n->pos(b);CHECK(!df_fluid_excavate(n,p[0],p[1],p[2]));}}
 if(populated){for(int k=0;k<4;++k)CHECK(!n->edge(landing,n->neighbors(landing)[k],k));}
 CHECK(n->solid(roof)&&!n->solid(landing)&&!n->graph_grounded(roof)&&!n->strict_falling_impact_pending());
 auto commands=journal_of(n);std::vector<uint8_t> before;uint32_t boundary=0;uint64_t moves=0;
 unsigned stage=0,buriedAfter=0;bool moved=false;
 for(int t=0;t<200;++t){
  CHECK(!n->burial->size()&&!n->strict_falling_impact_pending());
  bool guard=n->strict_structural_impact_pending();boundary=n->s.tick;stage=n->structuralStage;moves=n->structuralMoves;
  if(guard){before=snap(n);CHECK(!before.empty());}else before.clear();
  CHECK(!df_step(n,1)&&!df_audit_logistics(n)&&command_equal(commands,journal_of(n)));
  if(!n->solid(roof)&&n->solid(landing)){
   CHECK(guard&&!before.empty()&&n->structuralMoves>moves);
   buriedAfter=unsigned(n->burial->size());
   if(populated)CHECK(buriedAfter>0&&n->burial->buried(victim)&&n->index(n->dwarves[victim-1].x,n->dwarves[victim-1].y,n->dwarves[victim-1].z)==landing);
   moved=true;break;
  }
 }
 CHECK(moved&&n->s.tick==boundary+1);auto after=snap(n);CHECK(!after.empty());
 CHECK(!df_step(n,1)&&!df_audit_logistics(n)&&command_equal(commands,journal_of(n)));
 auto next=snap(n);CHECK(!next.empty());w.reset();
 auto load=[&](){return World(df_load(before.data(),uint32_t(before.size())),df_destroy);};
 World control=load();CHECK(control&&snap(control.get())==before&&!df_journal_begin(control.get()));
 CHECK(control->strict_structural_impact_pending()&&!control->strict_falling_impact_pending()&&!control->burial->size());
 auto start=std::chrono::steady_clock::now();size_t begin=scalar_allocations;int rc=df_step(control.get(),1);size_t count=scalar_allocations-begin;
 double guardedMs=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
 CHECK(!rc&&count>8&&snap(control.get())==after&&!df_audit_logistics(control.get())&&df_journal_count(control.get())==0);
 CHECK(!df_step(control.get(),1)&&snap(control.get())==next);control.reset();
 // Compare equivalent freshly restored cache conditions, one trial each.
 World direct=load();CHECK(direct&&snap(direct.get())==before&&!df_journal_begin(direct.get()));
 start=std::chrono::steady_clock::now();begin=scalar_allocations;direct->tick();size_t directCount=scalar_allocations-begin;
 double directMs=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
 CHECK(snap(direct.get())==after&&!df_audit_logistics(direct.get()));direct.reset();
 std::set<size_t> points;
 if(populated){for(size_t k=0;k<count;++k)points.insert(k);}
 else{
 for(size_t k=0;k<std::min<size_t>(16,count);++k)points.insert(k);
 for(size_t k=1;k<=std::min<size_t>(16,count);++k)points.insert(count-k);
 for(size_t k=1;k<32;++k)points.insert(count*k/32);
 }
 unsigned rejected=0,completed=0;
 for(size_t k:points){
  World clone=load();CHECK(clone&&!df_journal_begin(clone.get()));
  arm_lifecycle_fault(populated?"populated_collapse_public_tick":"natural_collapse_public_tick",long(k));
  int rc=df_step(clone.get(),1);disarm_lifecycle_fault();
  if(rc){
   CHECK(rc==-3&&clone->s.tick==boundary&&snap(clone.get())==before&&clone->structuralMoves==moves&&
    clone->solid(roof)&&!clone->solid(landing)&&!clone->burial->size()&&df_journal_count(clone.get())==0&&!df_audit_logistics(clone.get()));
   ++rejected;CHECK(!df_step(clone.get(),1));
  }else ++completed;
  CHECK(snap(clone.get())==after&&!df_audit_logistics(clone.get())&&df_journal_count(clone.get())==0);
  CHECK(!df_step(clone.get(),1)&&snap(clone.get())==next&&!df_audit_logistics(clone.get()));
 }
 CHECK(rejected>=8&&rejected+completed==points.size());
 World replay(df_replay(fresh.data(),uint32_t(fresh.size()),commands.data(),int(commands.size()),boundary+2),df_destroy);
 CHECK(replay&&snap(replay.get())==next&&!df_audit_logistics(replay.get()));
 std::cout<<(populated?"POPULATED_COLLAPSE_PUBLIC_TICK":"NATURAL_COLLAPSE_PUBLIC_TICK")<<" cells="<<replay->tiles.size()<<" tick="<<boundary+1<<" structural_stage="<<stage
  <<" victim="<<victim<<" first_burial_count="<<buriedAfter<<" exhaustive="<<populated<<" allocations="<<count<<" sampled="<<points.size()<<" rejected="<<rejected<<" completed="<<completed
  <<" guarded_ms="<<guardedMs<<" direct_ms="<<directMs<<" direct_allocations="<<directCount<<" peak_bytes="<<peak_rss()
  <<" rollback=PASS retry=PASS next_tick=PASS replay=PASS\n";return 0;
}

int main(int argc,char** argv){lifecycle_diagnostics();std::cout<<std::unitbuf;std::cerr<<std::unitbuf;
 std::string mode=argc>1?argv[1]:"scale16k";
 int rc=mode=="deepfaults"?stage563_scaled(2,true,true):mode=="naturalBurial"?natural_collapse_tick_faults(true):mode=="naturalCollapse"?natural_collapse_tick_faults():mode=="tickexhaustive"?stage563_physical_capacity(true,false,true,true):mode=="burialMaximum"?maximum_burial_profile():mode=="tickfaults"?stage563_physical_capacity(true,false,false,true):
  mode=="population256k"?stage563_scaled(2,true):mode=="populationMaximum"?stage563_scaled(3,true):
  (mode=="physical"||mode=="compound"||mode=="faults"||mode=="exhaustive")?stage563_physical_capacity(mode!="physical",mode=="faults"||mode=="exhaustive",mode=="exhaustive"):
  mode=="scale16k"?stage563_scaled(0):mode=="scale64k"?stage563_scaled(1):mode=="scale256k"?stage563_scaled(2):mode=="maximum"?stage563_scaled(3):1;
 if(!rc)std::cout<<"PASS Stage563 "<<mode<<"\n";return rc;}
