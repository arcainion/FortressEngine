#define FE_STAGE552_NO_MAIN
#include "../stage552/qualification.cpp"

// Actual construction, overload, admission and natural stairs precede the
// controlled checkpoint. No terrain, claim or project records are forged.
// Prepare worker position and accumulated geological exposure only, then
// use journaled heat and ordinary ticks to cause the endogenous failure.
static int stage557_geological_secondary(){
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
  if(t%50==0)std::cout<<"GEO_WARMUP tick="<<n->s.tick<<" stairs="<<n->naturalStairs.size()<<" projects="<<n->terrainAccessDig.kit1<<","<<n->secondaryTerrainDig.kit1<<" item_tile="<<n->items[warmup].tile<<"\n";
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
 // The worker is already assigned to the actual secondary slot. Position
 // on an installed pair and one dose short of failure are fixture controls;
 // this does not claim naturally occurring occupancy or exposure history.
 auto p=n->pos(top);auto& d=n->dwarves[worker-1];d.x=p[0];d.y=p[1];d.z=p[2];
 n->routes[worker-1].reset();
 n->geologicalDamage[stair]=DFWorld::geologicalDamageLimit-1;
 auto origin=snap(n);World prepared(df_load(origin.data(),uint32_t(origin.size())),df_destroy);
 CHECK(prepared&&snap(prepared.get())==origin&&!df_audit_logistics(prepared.get()));
 w=std::move(prepared);n=w.get();CHECK(!df_journal_begin(n));
 auto f=n->pos(foot);
 // Heat is a supported public input, not an excavation or a direct tile edit.
 int heatCommands=0;
 while(n->temperature(foot)<1600&&heatCommands<64){CHECK(!df_add_heat(n,f[0],f[1],f[2]));++heatCommands;}
 CHECK(heatCommands>0&&n->solid(foot)&&n->naturalStairs.count(stair));
 auto journal=journal_of(n);CHECK(int(journal.size())==heatCommands);
 for(auto cmd:journal)CHECK(cmd.kind==42);
 CHECK(checkpoint(n)&&replay_equal(n,origin));
 int oldZ=n->dwarves[worker-1].z,oldHealth=n->dwarves[worker-1].health;
 CHECK(!df_step(n,1)&&!df_audit_logistics(n)&&command_equal(journal,journal_of(n)));
 const auto& fallen=n->dwarves[worker-1];
 std::cout<<"GEO_BOUNDARY tick="<<n->s.tick<<" footing="<<foot<<" solid="<<n->solid(foot)
  <<" pair="<<n->naturalStairs.count(stair)<<" worker="<<worker<<" z="<<oldZ<<","<<fallen.z
  <<" health="<<oldHealth<<","<<fallen.health<<" heat_commands="<<heatCommands<<"\n";
 CHECK(!n->solid(foot)&&!n->naturalStairs.count(stair)&&!n->geologicalDamage.count(stair)&&!n->tiles[stair].stairs&&!n->tiles[top].stairs);
 CHECK(fallen.z<oldZ&&fallen.health<oldHealth);
 for(auto p:{n->terrainAccessDig,n->secondaryTerrainDig})CHECK(!(p.wall>=0&&p.worker==worker&&p.kit1==kit));
 auto preserved=[&](const DFWorld::TerrainAccessDig& p){return p.wall==primary.wall&&p.worker==primary.worker&&p.kit1==primary.kit1&&p.progress>=primary.progress;};
 CHECK(!n->solid(primary.wall)||preserved(n->terrainAccessDig)||preserved(n->secondaryTerrainDig));
 CHECK(checkpoint(n)&&replay_equal(n,origin));
 int interrupted=n->s.tick,replacement=-1,repTick=-1;
 std::array<int,4> installs{{-1,-1,-1,-1}};
 installs[warmup]=warmupTick;
 for(int t=0;t<1500;++t){
  CHECK(!df_step(n,1)&&!df_audit_logistics(n)&&command_equal(journal,journal_of(n)));
  for(auto p:{n->terrainAccessDig,n->secondaryTerrainDig})if(p.wall>=0){
   CHECK(p.kit2==-1&&n->strict_terrain_claim_valid(p));
   if(p.kit1==kit&&p.worker!=worker&&replacement<0){replacement=p.worker;repTick=n->s.tick;CHECK(checkpoint(n));}
  }
  for(size_t j=0;j<targets.size();++j){
   auto xy=targets[j];int uid=int(j+1);
   if(installs[j]<0&&state(n,xy[0],xy[1],z,2,13,uid))installs[j]=n->s.tick;
   CHECK(installs[j]>=0||claim_at(n,xy[0],xy[1],z,uid));
   if(installs[j]>=0)CHECK(state(n,xy[0],xy[1],z,2,13,uid));
  }
  if(t%25==0)CHECK(checkpoint(n));
  if(std::all_of(installs.begin(),installs.end(),[](int v){return v>=0;}))break;
 }
 std::cout<<"GEO_RECOVERY interrupted="<<interrupted<<" replacement="<<replacement<<" replacement_tick="<<repTick
  <<" installed="<<installs[0]<<","<<installs[1]<<","<<installs[2]<<","<<installs[3]<<"\n";
 CHECK(replacement>0&&replacement!=worker&&repTick>interrupted);
 CHECK(std::all_of(installs.begin(),installs.end(),[](int v){return v>=0;}));
 for(size_t j=0;j<targets.size();++j)CHECK(state(n,targets[j][0],targets[j][1],z,2,13,int(j+1)));
 CHECK(checkpoint(n)&&replay_equal(n,origin)&&!n->strict_nonbridge_recovery_pending()&&!n->bridge_disaster_pending());
 std::cout<<"STRICT_GEOLOGICAL_SECONDARY prepared_position=YES prepared_dose=YES public_heat=PASS endogenous_failure=PASS primary_preserved=PASS replacement=PASS original_uids=PASS replay=PASS\n";return 0;
}
int main(){lifecycle_diagnostics();std::cout<<std::unitbuf;std::cerr<<std::unitbuf;int rc=stage557_geological_secondary();if(!rc)std::cout<<"PASS Stage557 geological_secondary\n";return rc;}
