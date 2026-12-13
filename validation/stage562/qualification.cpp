#define FE_STAGE552_NO_MAIN
#include "../stage552/qualification.cpp"

static int stage562_resilience(bool capacity){
 constexpr unsigned depth=4;
 DFConfig cfg{16,12,12,3,42};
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
 // Reuse the public Stage561 base fixture, with no artificial projects,
 // staircase pairs, material positions or worker positions.
 CHECK(!df_set_reconstruction_enabled(n,sx,sy,z,0)&&full_access(n));
 if(capacity){
  // Twelve external reservation units, not twelve physical stairs.
  for(int owner=1;owner<=3;++owner)CHECK(!df_set_natural_stair_reservation(n,owner,4));
  CHECK(df_get_natural_stair_available(n)==4&&n->natural_stairs_valid());
 }
 CHECK(checkpoint(n)&&replay_equal(n,fresh));
 auto journal=journal_of(n);
 int deepTick=-1;
 for(int t=0;t<500&&deepTick<0;++t){
  CHECK(!df_step(n,1)&&!df_audit_logistics(n)&&command_equal(journal,journal_of(n))&&n->global_stair_capacity_valid());
  for(auto p:{n->terrainAccessDig,n->secondaryTerrainDig})if(p.wall>=0){
   CHECK(p.kit1==0&&p.kit2==-1);
   if(n->staged_descent(p)&&n->terrain_stair_required(p)==depth)deepTick=n->s.tick;
  }
 }
 CHECK(deepTick>=0&&n->naturalStairs.empty()&&checkpoint(n)&&replay_equal(n,fresh));
 CHECK(!df_set_reconstruction_enabled(n,sx,sy,z,1)&&claim_at(n,sx,sy,z,2));
 int releaseTick=-1,blockedTicks=0,deathTick=-1,oldWorker=-1,replacement=-1,replacementTick=-1;
 std::set<int> preserved;auto origin=fresh;
 if(capacity){
  CHECK(df_get_natural_stair_available(n)==0);
  auto cp=snap(n);auto j=journal_of(n);
  CHECK(df_set_natural_stair_reservation(n,4,1)==-2&&snap(n)==cp&&command_equal(j,journal_of(n)));
  // Give the competing shallow claim an actual scheduled search interval.
  for(int t=0;t<20;++t){
   CHECK(!df_step(n,1)&&!df_audit_logistics(n)&&command_equal(j,journal_of(n)));
   CHECK(n->global_stair_capacity_valid()&&df_get_natural_stair_available(n)==0&&claim_at(n,sx,sy,z,2));
   CHECK(n->items[1].tile==shallow&&n->items[1].state==0);
   for(auto p:{n->terrainAccessDig,n->secondaryTerrainDig})if(p.wall>=0)CHECK(p.kit1==0&&p.kit2==-1);
   ++blockedTicks;
  }
  CHECK(checkpoint(n)&&replay_equal(n,fresh));
  preserved=n->naturalStairs;
  CHECK(!df_set_natural_stair_reservation(n,3,3)&&df_get_natural_stair_available(n)==1);
  releaseTick=n->s.tick;
  std::cout<<"CAPACITY_RELEASE tick="<<releaseTick<<" blocked_ticks="<<blockedTicks
   <<" installed="<<preserved.size()<<" external="<<n->natural_stair_claimed()<<" available="<<df_get_natural_stair_available(n)<<"\n";
 }else{
  // Observe the actual deep worker immediately after the first completed
  // carve, before its movement onto the next pending face. Prepare only
  // health/needs; no position, geology, ownership or route record edit.
  journal=journal_of(n);int cell=-1;
  for(int t=0;t<500&&cell<0;++t){
   auto a=n->terrainAccessDig,b=n->secondaryTerrainDig;
   CHECK(!df_step(n,1)&&!df_audit_logistics(n)&&command_equal(journal,journal_of(n)));
   for(auto before:{a,b})if(before.wall>=0&&before.kit1==0&&!n->solid(before.wall)&&n->naturalStairs.count(before.wall)){
    auto p=n->terrainAccessDig.kit1==0?n->terrainAccessDig:n->secondaryTerrainDig;
    CHECK(p.wall>=0&&p.worker==before.worker&&n->terrain_stair_required(p)==3);
    oldWorker=p.worker;const auto& d=n->dwarves[oldWorker-1];cell=n->index(d.x,d.y,d.z);
    CHECK(cell==n->neighbors(before.wall)[5]&&n->natural_pair_valid(before.wall)&&!n->unsafe_heat(cell));
   }
  }
  CHECK(cell>=0&&oldWorker>0&&claim_at(n,x,y,z,1)&&checkpoint(n)&&replay_equal(n,fresh));
  preserved=n->naturalStairs;CHECK(!preserved.empty());
  auto& d=n->dwarves[oldWorker-1];d.health=1;d.food=d.drink=10000;
  origin=snap(n);CHECK(!origin.empty());
  World prepared(df_load(origin.data(),uint32_t(origin.size())),df_destroy);
  CHECK(prepared&&snap(prepared.get())==origin&&!df_audit_logistics(prepared.get()));
  w=std::move(prepared);n=w.get();CHECK(!df_journal_begin(n));
  auto at=n->pos(cell);int heatCommands=0;
  while(n->temperature(cell)<1000&&heatCommands<32){CHECK(!df_add_heat(n,at[0],at[1],at[2]));++heatCommands;}
  CHECK(heatCommands>0&&n->thermal_damage(cell)>6&&checkpoint(n)&&replay_equal(n,origin));
  CHECK(!df_step(n,1)&&!df_audit_logistics(n)&&!n->dwarves[oldWorker-1].health);
  deathTick=n->s.tick;
  // Remove residual exposure by public cooling. The completed physical
  // stairs must remain valid, not be replaced by prepared geometry.
  int cool=0;
  while(n->temperature(cell)>330&&cool<32&&n->heat[cell]>=800u+n->latent(cell)){
   CHECK(!df_remove_heat(n,at[0],at[1],at[2]));++cool;
  }
  CHECK(std::includes(n->naturalStairs.begin(),n->naturalStairs.end(),preserved.begin(),preserved.end())&&
   n->natural_stairs_valid()&&claim_at(n,x,y,z,1)&&checkpoint(n)&&replay_equal(n,origin));
  std::cout<<"INTERMEDIATE_THERMAL_DEATH tick="<<deathTick<<" worker="<<oldWorker<<" actual_cell="<<cell
   <<" heat_commands="<<heatCommands<<" cool_commands="<<cool<<" completed_pairs="<<preserved.size()<<"\n";
 }
 journal=journal_of(n);
 int dual=-1,shallowAdmission=-1,deepInstalled=-1,shallowInstalled=-1;
 std::set<int> carves;
 for(int t=0;t<2000;++t){
  auto before=n->naturalStairs;
  CHECK(!df_step(n,1)&&!df_audit_logistics(n)&&command_equal(journal,journal_of(n))&&
   n->global_stair_capacity_valid()&&n->natural_stairs_valid());
  CHECK(std::includes(n->naturalStairs.begin(),n->naturalStairs.end(),preserved.begin(),preserved.end()));
  if(!capacity)CHECK(!n->dwarves[oldWorker-1].health);
  for(int a:n->naturalStairs)if(!before.count(a)){carves.insert(a);CHECK(checkpoint(n)&&replay_equal(n,origin));}
  auto a=n->terrainAccessDig,b=n->secondaryTerrainDig;
  if(a.wall>=0&&b.wall>=0){
   CHECK(a.kit1!=b.kit1&&a.worker!=b.worker&&n->terrain_footprints_disjoint(a,b));
   if(dual<0){dual=n->s.tick;CHECK(checkpoint(n));}
  }
  for(auto p:{a,b})if(p.wall>=0){
   CHECK((p.kit1==0||p.kit1==1)&&p.kit2==-1&&n->strict_terrain_claim_valid(p));
   if(p.kit1==1&&shallowAdmission<0)shallowAdmission=n->s.tick;
   if(!capacity&&p.kit1==0){
    CHECK(p.worker!=oldWorker);
    if(replacement<0){replacement=p.worker;replacementTick=n->s.tick;CHECK(checkpoint(n));}
   }
  }
  if(deepInstalled<0&&state(n,x,y,z,2,13,1))deepInstalled=n->s.tick;
  if(shallowInstalled<0&&state(n,sx,sy,z,2,13,2))shallowInstalled=n->s.tick;
  CHECK(deepInstalled>=0?state(n,x,y,z,2,13,1):claim_at(n,x,y,z,1));
  CHECK(shallowInstalled>=0?state(n,sx,sy,z,2,13,2):claim_at(n,sx,sy,z,2));
  if(t%50==0){CHECK(checkpoint(n));std::cout<<"RESILIENCE_PROGRESS mode="<<(capacity?"capacity":"interruption")
   <<" tick="<<n->s.tick<<" slots="<<a.kit1<<","<<b.kit1<<" pins="<<n->pinnedTerrainKit<<","<<n->secondaryPinnedKit
   <<" stairs="<<n->naturalStairs.size()<<" available="<<df_get_natural_stair_available(n)<<" installed="<<deepInstalled<<","<<shallowInstalled<<"\n";}
  if(deepInstalled>=0&&shallowInstalled>=0)break;
 }
 std::cout<<"RESILIENCE_RESULT mode="<<(capacity?"capacity":"interruption")<<" deep_admission="<<deepTick<<" release="<<releaseTick
  <<" blocked="<<blockedTicks<<" dual="<<dual<<" shallow_admission="<<shallowAdmission<<" death="<<deathTick
  <<" replacement="<<replacement<<" replacement_tick="<<replacementTick<<" installed="<<deepInstalled<<","<<shallowInstalled
  <<" stairs="<<n->naturalStairs.size()<<" preserved="<<preserved.size()<<" available="<<df_get_natural_stair_available(n)<<"\n";
 CHECK(deepInstalled>=0&&shallowInstalled>=0&&claim_at(n,x,y,z,0)&&claim_at(n,sx,sy,z,0)&&checkpoint(n)&&replay_equal(n,origin));
 if(capacity){
  CHECK(blockedTicks==20&&releaseTick>=0&&shallowAdmission>releaseTick&&dual>=0&&n->naturalStairs.size()==5&&
   n->natural_stair_claimed()==11&&df_get_natural_stair_available(n)==0);
  CHECK(!df_set_natural_stair_reservation(n,3,0)&&df_get_natural_stair_available(n)==3&&checkpoint(n)&&replay_equal(n,fresh));
 }else CHECK(deathTick>=0&&replacement>0&&replacement!=oldWorker&&replacementTick>deathTick);
 CHECK(!n->strict_nonbridge_recovery_pending());
 std::cout<<"STRICT_RESILIENCE mode="<<(capacity?"capacity":"interruption")<<" original_uids=PASS preserved_stairs=PASS replay=PASS\n";return 0;
}
int main(int argc,char** argv){lifecycle_diagnostics();std::cout<<std::unitbuf;std::cerr<<std::unitbuf;
 std::string mode=argc>1?argv[1]:"capacity";int rc=(mode=="capacity"||mode=="interruption")?stage562_resilience(mode=="capacity"):1;
 if(!rc)std::cout<<"PASS Stage562 "<<mode<<"\n";return rc;}
