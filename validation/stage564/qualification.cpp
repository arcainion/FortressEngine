#define FE_STAGE552_NO_MAIN
#include "../stage552/qualification.cpp"

// Independent physical footing degradation: no direct damage counter,
// worker location, health, material placement or project record writes.
// Actual geological failure boundary, with no manually prepared dose.
// The authoritative run still uses the original public heat commands.
static int geological_public_faults(const std::vector<uint8_t>& before,const std::vector<uint8_t>& after,int foot,int pair){
 auto load=[&](){return World(df_load(before.data(),uint32_t(before.size())),df_destroy);};
 World control=load();CHECK(control&&snap(control.get())==before&&!df_journal_begin(control.get())&&control->strict_late_structural_impact_pending());
 CHECK(control->solid(foot)&&control->naturalStairs.count(pair));
 auto tick=control->s.tick;bool otherGuard=control->burial->size()||control->strict_falling_impact_pending()||control->strict_structural_impact_pending();
 size_t start=scalar_allocations;int rc=df_step(control.get(),1);size_t count=scalar_allocations-start;
 CHECK(!rc&&count>8&&snap(control.get())==after&&!control->solid(foot)&&!control->naturalStairs.count(pair)&&!df_audit_logistics(control.get()));
 CHECK(!df_step(control.get(),1)&&!df_audit_logistics(control.get()));auto next=snap(control.get());control.reset();
 CHECK(!next.empty());
 std::set<size_t> points;for(size_t k=0;k<std::min<size_t>(16,count);++k)points.insert(k);
 for(size_t k=1;k<=std::min<size_t>(16,count);++k)points.insert(count-k);
 for(size_t k=1;k<32;++k)points.insert(count*k/32);
 unsigned rejected=0,completed=0;
 for(size_t k:points){
  World clone=load();CHECK(clone&&!df_journal_begin(clone.get()));
  arm_lifecycle_fault("geological_public_tick",long(k));int rc=df_step(clone.get(),1);disarm_lifecycle_fault();
  if(rc){CHECK(rc==-3&&clone->s.tick==tick&&snap(clone.get())==before&&clone->solid(foot)&&clone->naturalStairs.count(pair)&&!df_audit_logistics(clone.get())&&df_journal_count(clone.get())==0);++rejected;CHECK(!df_step(clone.get(),1));}else ++completed;
  CHECK(snap(clone.get())==after&&!df_audit_logistics(clone.get())&&df_journal_count(clone.get())==0);
  CHECK(!df_step(clone.get(),1)&&snap(clone.get())==next&&!df_audit_logistics(clone.get()));
 }
 CHECK(rejected>=8&&rejected+completed==points.size());
 std::cout<<"GEOLOGICAL_PUBLIC_TICK tick="<<tick+1<<" allocations="<<count<<" sampled="<<points.size()<<" rejected="<<rejected<<" completed="<<completed
  <<" other_entry_guard="<<otherGuard<<" rollback=PASS retry=PASS next_tick=PASS\n";return 0;
}

static int stage564_geological_exposure(){
 DFConfig cfg{12,12,8,3,42};World w(nullptr,df_destroy);
 // A shallow descent may select any of the four adjacent walls.
 // Prequalify all four immediate footing cells against ore-bearing rock.
 for(uint32_t seed=42;seed<170&&!w;++seed){
  cfg.seed=seed;World probe(df_create(&cfg),df_destroy);CHECK(probe);
  int landing=probe->index(3,3,3);bool eligible=true;
  auto ns=probe->neighbors(landing);
  for(int k=0;k<4;++k){int foot=probe->neighbors(ns[k])[4];if(foot<0||!probe->solid(foot)||probe->tiles[foot].ore)eligible=false;}
  if(eligible)w=std::move(probe);
 }
 CHECK(w);auto n=w.get();auto fresh=snap(n);
 std::cout<<"ENDOGENOUS_GEO_SEED seed="<<cfg.seed<<" all_adjacent_footings_ore_free=1\n";
 CHECK(!fresh.empty()&&!df_journal_begin(n)&&modes(n)&&!df_enable_structural_history(n)&&!df_enable_strict_repair_claims(n));
 int z=n->dwarves[0].z,x=3,y=3;
 CHECK(!df_fluid_excavate(n,x,y,z-1)&&!df_designate_structural_infrastructure(n,x,y,z,4,3)&&
  !df_supply_structural_item(n,4,0,0,z)&&wait_built(n,x,y,z,13,1)&&reserve_recovery_storage(n,z,16));
 // The original must fall without an occupied landing. This is a
 // capacity/geometry fixture, not an engineered worker casualty.
 int target=n->index(x,y,z),landing=n->neighbors(target)[4];
 auto clear=[&](){for(const auto& d:n->dwarves)if(d.health){
  int a=n->index(d.x,d.y,d.z);if(a==target||a==landing)return false;
 }return true;};
 for(int t=0;t<100&&!clear();++t)CHECK(!df_step(n,1)&&!df_audit_logistics(n));
 CHECK(clear()&&overload_one(n,x,y,z,1)&&n->items[0].tile==landing&&n->walkable(landing)&&full_access(n));
 auto journal=journal_of(n);
 for(int t=0;t<500&&!state(n,x,y,z,2,13,1);++t)CHECK(!df_step(n,1)&&!df_audit_logistics(n)&&command_equal(journal,journal_of(n)));
 CHECK(state(n,x,y,z,2,13,1)&&n->naturalStairs.size()==1&&n->geologicalDamage.empty()&&checkpoint(n)&&replay_equal(n,fresh));
 int pair=*n->naturalStairs.begin(),foot=n->neighbors(pair)[4],top=n->neighbors(pair)[5];
 std::cout<<"ENDOGENOUS_GEO_ELIGIBILITY pair="<<pair<<" foot="<<foot<<" ore="<<n->tiles[foot].ore
  <<" material="<<n->tiles[foot].material<<" eligible="<<n->geological_footing_eligible(foot)<<"\n";
 CHECK(n->geological_footing_eligible(foot)&&n->natural_pair_valid(pair)&&n->solid(foot));
 auto p=n->pos(foot);int initial=n->s.tick,failure=-1,samples=0,commands=0;uint32_t previous=0;
 std::cout<<"ENDOGENOUS_GEO_START tick="<<initial<<" pair="<<pair<<" footing="<<foot<<" temperature="<<n->temperature(foot)<<" dose=0\n";
 for(int t=0;t<100;++t){
  int added=0;
  // A sustained public heat source drives ordinary diffusion and dose
  // integration. Avoid direct setting of damage, temperature or terrain.
  while(n->temperature(foot)<1400&&added<32){CHECK(!df_add_heat(n,p[0],p[1],p[2]));++added;++commands;}
  auto j=journal_of(n);auto before=snap(n);CHECK(!before.empty());
  CHECK(!df_step(n,1)&&!df_audit_logistics(n)&&command_equal(j,journal_of(n))&&n->global_stair_capacity_valid()&&n->natural_stairs_valid());
  if(!n->solid(foot)){
   auto after=snap(n);CHECK(!after.empty()&&!geological_public_faults(before,after,foot,pair)&&snap(n)==after&&command_equal(j,journal_of(n)));
   failure=n->s.tick;
   CHECK(!n->naturalStairs.count(pair)&&!n->geologicalDamage.count(pair)&&!n->tiles[pair].stairs&&!n->tiles[top].stairs);
   break;
  }
  auto it=n->geologicalDamage.find(pair);uint32_t dose=it==n->geologicalDamage.end()?0:it->second;
  CHECK(dose>=previous&&dose<DFWorld::geologicalDamageLimit&&n->natural_pair_valid(pair));
  if(dose>previous){++samples;CHECK(checkpoint(n));}
  previous=dose;
  std::cout<<"ENDOGENOUS_GEO_DOSE tick="<<n->s.tick<<" temperature="<<n->temperature(foot)<<" dose="<<dose<<" heat_commands="<<commands<<"\n";
 }
 std::cout<<"ENDOGENOUS_GEO_RESULT initial="<<initial<<" failure="<<failure<<" dose_samples="<<samples<<" last_dose="<<previous
  <<" commands="<<commands<<" original_state="<<n->items[0].state<<" pairs="<<n->naturalStairs.size()<<"\n";
 CHECK(failure>initial&&samples>=2&&commands>0&&n->items.size()>=1&&n->public_id(0)==1);
 CHECK(checkpoint(n)&&replay_equal(n,fresh));
 std::cout<<"STRICT_ENDOGENOUS_GEO prepared_damage=NO prepared_worker=NO public_heat=PASS accumulated_dose=PASS pair_pruned=PASS fresh_replay=PASS\n";return 0;
}
static int stage564_concurrent_exposure(){
 DFConfig cfg{12,12,8,3,42};World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();auto fresh=snap(n);
 CHECK(!fresh.empty()&&!df_journal_begin(n)&&modes(n)&&!df_enable_structural_history(n)&&!df_enable_strict_repair_claims(n));
 int z=n->dwarves[0].z;
 const std::array<std::array<int,2>,4> targets{{{{3,3}},{{8,3}},{{3,6}},{{8,6}}}};
 for(size_t j=0;j<targets.size();++j){
  int x=targets[j][0],y=targets[j][1];
  CHECK(!df_fluid_excavate(n,x,y,z-1));
  if(j==1){
   CHECK(!df_enable_automatic_bridge_spans(n)&&!df_designate_bridge_span(n,x-1,y,x+1,y,z));
  }else CHECK(!df_designate_structural_infrastructure(n,x,y,z,4,3));
  CHECK(!df_supply_structural_item(n,4,0,0,z)&&wait_built(n,x,y,z,13,int(j+1)));
 }
 CHECK(reserve_recovery_storage(n,z,24));
 for(size_t j=0;j<targets.size();++j)CHECK(overload_one(n,targets[j][0],targets[j][1],z,int(j+1)));
 // v2h.20 observed dual admission at ticks209..220 before either
 // staircase existed; waiting for incidental later overlap failed.
 // Establish one real installed pair first, without consuming or replacing
 // the other three original claims. This is public reconstruction policy,
 // not injection of an already-completed stair or active project.
 constexpr size_t warmup=2;
 for(size_t j=0;j<targets.size();++j)if(j!=warmup){
  auto xy=targets[j];CHECK(!df_set_reconstruction_enabled(n,xy[0],xy[1],z,0)&&claim_at(n,xy[0],xy[1],z,int(j+1)));
 }
 CHECK(full_access(n)&&checkpoint(n)&&replay_equal(n,fresh));
 const auto first=targets[warmup];int warmupTick=-1;auto warmupJournal=journal_of(n);
 for(int t=0;t<1000;++t){
  CHECK(!df_step(n,1)&&!df_audit_logistics(n)&&command_equal(warmupJournal,journal_of(n)));
  for(size_t j=0;j<targets.size();++j)if(j!=warmup){
   auto xy=targets[j];CHECK(claim_at(n,xy[0],xy[1],z,int(j+1))&&!n->terrain_goal_pending(int(j)));
  }
  for(auto p:{n->terrainAccessDig,n->secondaryTerrainDig})if(p.wall>=0)CHECK(p.kit1==int(warmup)&&p.kit2==-1);
  if(state(n,first[0],first[1],z,2,13,int(warmup+1))){warmupTick=n->s.tick;break;}
  if(t%50==0)std::cout<<"CONCURRENT_GEO_WARMUP tick="<<n->s.tick<<" stairs="<<n->naturalStairs.size()<<" projects="<<n->terrainAccessDig.kit1<<","<<n->secondaryTerrainDig.kit1<<" item_tile="<<n->items[warmup].tile<<"\n";
 }
 CHECK(warmupTick>=0&&!n->naturalStairs.empty()&&checkpoint(n)&&replay_equal(n,fresh));
 std::set<int> warmupPairs=n->naturalStairs;
 std::cout<<"GEO_WARMUP_COMPLETE tick="<<warmupTick<<" uid="<<warmup+1<<" stairs="<<warmupPairs.size()<<"\n";
 for(size_t j=0;j<targets.size();++j)if(j!=warmup){
  auto xy=targets[j];CHECK(!df_set_reconstruction_enabled(n,xy[0],xy[1],z,1)&&claim_at(n,xy[0],xy[1],z,int(j+1)));
 }
 CHECK(checkpoint(n)&&replay_equal(n,fresh));
 auto activeJournal=journal_of(n);
 int stair=-1,foot=-1,top=-1,worker=-1,kit=-1;
 DFWorld::TerrainAccessDig primary,secondary;
 for(int t=0;t<1500&&stair<0;++t){
  CHECK(!df_step(n,1)&&!df_audit_logistics(n)&&command_equal(activeJournal,journal_of(n)));
  if(t%50==0)std::cout<<"GEO_WAIT tick="<<n->s.tick<<" stairs="<<n->naturalStairs.size()
   <<" slots="<<n->terrainAccessDig.kit1<<","<<n->secondaryTerrainDig.kit1
   <<" pins="<<n->pinnedTerrainKit<<","<<n->secondaryPinnedKit<<"\n";
  if(n->terrainAccessDig.wall<0||n->secondaryTerrainDig.wall<0)continue;
  primary=n->terrainAccessDig;secondary=n->secondaryTerrainDig;
  CHECK(primary.worker!=secondary.worker&&primary.kit1!=secondary.kit1&&n->terrain_footprints_disjoint(primary,secondary));
  worker=secondary.worker;kit=secondary.kit1;
  std::cout<<"GEO_DUAL tick="<<n->s.tick<<" stairs="<<n->naturalStairs.size()<<" primary="<<primary.kit1<<","<<primary.worker
   <<" secondary="<<kit<<","<<worker<<"\n";
  for(int a:n->naturalStairs){
   if(!warmupPairs.count(a))continue;
   int b=n->neighbors(a)[4],c=n->neighbors(a)[5];
   bool eligible=n->geological_footing_eligible(b),reachable=c>=0&&n->connected(c,secondary.face);
   std::cout<<"GEO_PAIR_CANDIDATE lower="<<a<<" footing="<<b<<" top="<<c
    <<" eligible="<<eligible<<" reachable="<<reachable<<" hauling="<<n->hauling[worker-1]
    <<" items="<<n->itemsByTile.count(c)<<","<<n->itemsByTile.count(a)<<"\n";
   if(!eligible||!reachable||n->hauling[worker-1]>=0||
      n->itemsByTile.count(c)||n->itemsByTile.count(a))continue;
   bool conflict=false;
   for(auto p:{primary,secondary})n->visit_terrain_footprint(p,[&](int v){if(v==a||v==b||v==c)conflict=true;});
   for(auto d:n->dwarves)if(d.id!=worker){
    int at=n->index(d.x,d.y,d.z);if(at==a||at==b||at==c)conflict=true;
   }
   std::cout<<"GEO_PAIR_CONFLICT lower="<<a<<" conflict="<<conflict<<"\n";
   if(conflict)continue;
   stair=a;foot=b;top=c;break;
  }
 }
 CHECK(stair>=0&&foot>=0&&top>=0&&worker>0&&kit>=0&&kit<4);
 CHECK(checkpoint(n)&&replay_equal(n,fresh)&&n->natural_pair_valid(stair)&&n->solid(foot));
 // No prepared position or dose. Starting from the actual dual-slot
 // checkpoint, accumulate ordinary geological exposure and observe
 // concurrent work; do not force an occupant onto the failing pair.
 CHECK(n->geologicalDamage.empty());
 auto f=n->pos(foot);int initial=n->s.tick,failure=-1,samples=0,dualDose=0,activeAtFailure=-1,heatCommands=0;
 uint32_t previous=0;
 std::array<int,4> installs{{-1,-1,-1,-1}};installs[warmup]=warmupTick;
 auto observe=[&](){
  if(!n->global_stair_capacity_valid()||!n->natural_stairs_valid())return false;
  auto a=n->terrainAccessDig,b=n->secondaryTerrainDig;
  if(a.wall>=0&&b.wall>=0&&(a.worker==b.worker||a.kit1==b.kit1||!n->terrain_footprints_disjoint(a,b)))return false;
  for(auto p:{a,b})if(p.wall>=0&&(p.kit2!=-1||!n->strict_terrain_claim_valid(p)))return false;
  for(size_t j=0;j<targets.size();++j){
   auto xy=targets[j];int uid=int(j+1);
   if(installs[j]<0&&state(n,xy[0],xy[1],z,2,13,uid))installs[j]=n->s.tick;
   if(installs[j]>=0?!state(n,xy[0],xy[1],z,2,13,uid):!claim_at(n,xy[0],xy[1],z,uid))return false;
  }
  return true;
 };
 for(int t=0;t<100;++t){
  int added=0;
  while(n->temperature(foot)<1400&&added<32){CHECK(!df_add_heat(n,f[0],f[1],f[2]));++added;++heatCommands;}
  auto journal=journal_of(n);
  int active=int(n->terrainAccessDig.wall>=0)+int(n->secondaryTerrainDig.wall>=0);
  CHECK(!df_step(n,1)&&!df_audit_logistics(n)&&command_equal(journal,journal_of(n))&&observe());
  if(!n->solid(foot)){
   failure=n->s.tick;activeAtFailure=active;
   CHECK(!n->naturalStairs.count(stair)&&!n->geologicalDamage.count(stair)&&!n->tiles[stair].stairs&&!n->tiles[top].stairs);
   break;
  }
  auto it=n->geologicalDamage.find(stair);uint32_t dose=it==n->geologicalDamage.end()?0:it->second;
  CHECK(dose>=previous&&dose<DFWorld::geologicalDamageLimit&&n->natural_pair_valid(stair));
  if(dose>previous){++samples;if(active==2)++dualDose;CHECK(checkpoint(n));}
  previous=dose;
  std::cout<<"CONCURRENT_GEO_DOSE tick="<<n->s.tick<<" dose="<<dose<<" active_before="<<active<<" temperature="<<n->temperature(foot)<<"\n";
 }
 std::cout<<"CONCURRENT_GEO_FAILURE start="<<initial<<" failure="<<failure<<" samples="<<samples
  <<" dual_dose_samples="<<dualDose<<" active_before_failure="<<activeAtFailure<<" heat_commands="<<heatCommands<<"\n";
 CHECK(failure>initial&&samples>=2&&dualDose==samples&&activeAtFailure==2&&checkpoint(n)&&replay_equal(n,fresh));
 int cool=0;
 while(n->temperature(foot)>330&&cool<32&&n->heat[foot]>=800u+n->latent(foot)){
  CHECK(!df_remove_heat(n,f[0],f[1],f[2]));++cool;
 }
 auto journal=journal_of(n);
 for(int t=0;t<1500&&!std::all_of(installs.begin(),installs.end(),[](int v){return v>=0;});++t){
  CHECK(!df_step(n,1)&&!df_audit_logistics(n)&&command_equal(journal,journal_of(n))&&observe());
  if(t%50==0)CHECK(checkpoint(n));
 }
 std::cout<<"CONCURRENT_GEO_RECOVERY failure="<<failure<<" active_at_failure="<<activeAtFailure<<" installs="
  <<installs[0]<<","<<installs[1]<<","<<installs[2]<<","<<installs[3]<<" cool_commands="<<cool<<"\n";
 CHECK(std::all_of(installs.begin(),installs.end(),[](int v){return v>=0;})&&observe()&&
  checkpoint(n)&&replay_equal(n,fresh)&&!n->strict_nonbridge_recovery_pending()&&!n->bridge_disaster_pending());
 std::cout<<"STRICT_CONCURRENT_GEO prepared_position=NO prepared_dose=NO dual_exposure=PASS original_uids=PASS fresh_replay=PASS\n";return 0;
}
int main(int argc,char** argv){lifecycle_diagnostics();std::cout<<std::unitbuf;std::cerr<<std::unitbuf;
 std::string mode=argc>1?argv[1]:"exposure";
 int rc=mode=="exposure"?stage564_geological_exposure():mode=="concurrent"?stage564_concurrent_exposure():1;
 if(!rc)std::cout<<"PASS Stage564 "<<mode<<"\n";return rc;}
