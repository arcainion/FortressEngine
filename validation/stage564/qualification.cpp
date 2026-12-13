#define FE_STAGE552_NO_MAIN
#include "../stage552/qualification.cpp"

// Independent physical footing degradation: no direct damage counter,
// worker location, health, material placement or project record writes.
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
  auto j=journal_of(n);
  CHECK(!df_step(n,1)&&!df_audit_logistics(n)&&command_equal(j,journal_of(n))&&n->global_stair_capacity_valid()&&n->natural_stairs_valid());
  if(!n->solid(foot)){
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
int main(){lifecycle_diagnostics();std::cout<<std::unitbuf;std::cerr<<std::unitbuf;int rc=stage564_geological_exposure();
 if(!rc)std::cout<<"PASS Stage564 exposure\n";return rc;}
