#include <fstream>
#define FE_THERMAL_EGRESS_NO_MAIN
#include "structural_thermal_egress.cpp"
#undef FE_THERMAL_EGRESS_NO_MAIN
// A real carried resource and directional stairs; stage only the steam exposure,
// then execute the full engine tick, not the private dwarf update routine.
static int vertical_recovery386(){
 DFConfig c{16,16,8,1,42};World w(df_create(&c),df_destroy);CHECK(w&&modes384(w.get()));auto n=w.get();CHECK(!df_enable_fair_thermal_egress(n));
 int x=6,y=6,z=3,a=n->index(x,y,z),up=n->index(x,y,z+1),dest=n->index(12,6,z+1);
 CHECK(stairs(n,x,y,z)&&stairs(n,x,y,z+1));
 for(int k=0;k<4;++k){int b=n->neighbors(a)[k];if(!n->solid(b)){auto p=n->pos(b);CHECK(!df_place_wall(n,p[0],p[1],p[2]));}}
 stage(n,0,x,y,z);n->structural_index();
 CHECK(!df_designate_structural_stockpile(n,12,6,z+1)&&!df_supply_structural_item(n,1,x,y,z));
 for(int t=0;t<80&&n->items[0].state!=2;++t)CHECK(itick(n));
 std::cout<<"carry stage tick="<<n->s.tick<<" state="<<n->items[0].state<<" worker="<<n->items[0].worker<<" tile="<<n->items[0].tile<<" origin="<<a<<" connected="<<n->connected(a,dest)<<std::endl;
 CHECK(n->items[0].state==2&&n->items[0].worker==1&&n->items[0].tile==a);
 CHECK(seed_vapor(n,a,7)&&cool(n,a));while(n->temperature(a)>275&&n->heat[a]>=n->latent(a)+800)CHECK(!df_remove_heat(n,x,y,z));
 CHECK(n->steam[a]&&!n->unsafe_heat(a)&&item_audit(n));
 // Vapor rises out of the shaft before the worker phase. Stage additional
 // sensible heat so the lower origin remains hazardous after vapor transport.
 // Account for the external energy in the authoritative ledger.
 n->heat[a]+=4800;n->thermalEnergy+=4800;n->energyAdded+=4800;n->thermal_touch(a);
 CHECK(n->unsafe_heat(a)&&item_audit(n));auto initial=snap(n);CHECK(checkpoint(n));w.reset(df_load(initial.data(),initial.size()));CHECK(w);n=w.get();CHECK(!df_journal_begin(n));auto energy=total_heat(n);auto uid=n->items[0].uid;auto steps=n->env.evacuation_steps;auto hp=n->dwarves[0].health;
 CHECK(itick(n));auto& d=n->dwarves[0];std::cout<<"after tick worker="<<d.x<<","<<d.y<<","<<d.z<<" steam="<<int(n->steam[a])<<" upper steam="<<int(n->steam[up])<<" state="<<n->items[0].state<<" escape steps="<<n->env.evacuation_steps-steps<<std::endl;
 CHECK(n->index(d.x,d.y,d.z)==up&&n->env.evacuation_steps>steps&&d.health>0&&d.health<hp&&n->items[0].state==0&&n->items[0].uid==uid&&n->hauling[0]<0&&total_heat(n)==energy&&checkpoint(n));
 for(int t=0;t<500&&n->items[0].state!=3;++t)CHECK(itick(n)&&total_heat(n)==energy);
 CHECK(n->items.size()==1&&n->items[0].uid==uid&&n->items[0].state==3&&n->items[0].tile==dest&&checkpoint(n)&&replay(n,initial)&&write_extended_fixture(n,initial,"closure_vertical_thermal_recovery"));
 std::cout<<"vertical thermal interruption and original UID "<<uid<<" stored tick="<<n->s.tick<<std::endl;return 0;
}
// Verify activation fails closed, requires provenance, and changes no wire
// payload other than the envelope discriminator. Old journal remains valid.
static int activation386(){DFConfig c{16,16,8,2,42};World w(df_create(&c),df_destroy);CHECK(w&&df_enable_fair_thermal_egress(nullptr)==-1&&df_enable_fair_thermal_egress(w.get())==-2&&modes384(w.get()));auto n=w.get();auto initial=snap(n);CHECK(!df_journal_begin(n));fail_after=0;int rc=df_enable_fair_thermal_egress(n);fail_after=-1;CHECK(rc==-3&&!n->fairThermalEgress&&snap(n)==initial&&!df_journal_count(n));CHECK(!df_enable_fair_thermal_egress(n)&&!df_enable_fair_thermal_egress(n)&&df_journal_count(n)==1&&checkpoint(n)&&replay(n,initial));auto cp=snap(n);CHECK(cp.size()==initial.size()&&cp[4]==121);DFCommand bad{n->s.tick,153,1,0,0};CHECK(!df_replay(initial.data(),initial.size(),&bad,1,n->s.tick));CHECK(write_extended_fixture(n,initial,"closure_fair_activation"));std::cout<<"envelope 121 / command 153 activation, fault rejection, idempotence and replay PASS\n";return 0;}
// Narrow allocation-failure regression. Fault injection at the occupied
// collapse impact boundary must leave
// the authoritative checkpoint unchanged before the landing solid commits.
static int collapse_atomicity386(){DFConfig c{16,16,8,1,42};World w(df_create(&c),df_destroy);CHECK(w&&modes384(w.get())&&!df_enable_fair_thermal_egress(w.get()));auto n=w.get();int a=n->index(6,6,4);stage(n,0,6,6,4);n->structural_index();CHECK(n->burial&&!n->burial->buried(1)&&!n->solid(a)&&n->structuralOccupancy.at(a).count(0));auto before=snap(n);auto hp=n->dwarves[0].health;bool rejected=false;fail_after=0;try{n->structural_impact(a);}catch(const std::bad_alloc&){rejected=true;}fail_after=-1;CHECK(rejected);auto after=snap(n);std::cout<<"occupied impact allocation rejected; health before="<<hp<<" after="<<n->dwarves[0].health<<" checkpoint identical="<<(before==after)<<" burial committed="<<n->burial->buried(1)<<std::endl;CHECK(before==after&&n->dwarves[0].health==hp&&!n->burial->buried(1));return 0;}
// Sweep all throwing allocation boundaries, not a library-specific node count.
// These are narrow boundaries, not a guarantee for cancellation of an actively
// held task. The cap fails closed if no successful execution is reached.
static int evacuation_atomicity387(){
 constexpr int sweep_limit=64;
 // A populated route reset must not allocate, even on libraries with sentinels.
 DFWorld::Route route;route.start=1;route.goal=2;route.pops=3;route.hierarchical=true;
 route.open.push({1,2,3});route.seen.emplace(1,std::make_pair(0,-1));route.path.push_back(2);
 fail_after=0;route.reset();bool untouched=fail_after==0;fail_after=-1;
 CHECK(untouched&&route.start==-1&&route.goal==-1&&route.pops==0&&!route.hierarchical&&route.open.empty()&&route.seen.empty()&&route.path.empty());
 std::cout<<"populated route reset allocation-free PASS"<<std::endl;
 DFConfig c{16,16,8,1,42};int rejected=0;bool done=false;
 std::vector<uint8_t> expected_evacuation;
 for(int f=0;f<sweep_limit;++f){
  World w(df_create(&c),df_destroy);CHECK(w&&modes384(w.get()));auto n=w.get();
  int a=n->index(6,6,4);stage(n,0,6,6,4);n->structural_index();
  auto cp=snap(n);auto occupancy=n->structuralOccupancy;auto escapes=n->structuralEscapes;
  bool failed=false;fail_after=f;
  try{n->structural_evacuate(a);}catch(const std::bad_alloc&){failed=true;}
  const bool injected=fail_after<0;fail_after=-1;CHECK(failed==injected);
  if(failed){
   ++rejected;std::cout<<"evacuation allocation rejected at "<<f<<std::endl;
   const bool same_cp=snap(n)==cp, same_occupancy=n->structuralOccupancy==occupancy, same_counter=n->structuralEscapes==escapes;
   const auto& rejected_worker=n->dwarves[0];const bool same_position=n->index(rejected_worker.x,rejected_worker.y,rejected_worker.z)==a;
   std::cout<<"checkpoint="<<same_cp<<" occupancy="<<same_occupancy<<" counter="<<same_counter<<" position="<<same_position<<std::endl;
   CHECK(same_cp&&same_occupancy&&same_counter&&same_position);
   CHECK(checkpoint(n));
   n->structural_evacuate(a); // retry on the very same rejected world
  }
  const auto& d=n->dwarves[0];int b=n->index(d.x,d.y,d.z);
  CHECK(b!=a&&n->structuralOccupancy.at(b).count(0)&&!n->structuralOccupancy.at(a).count(0)&&n->structuralEscapes==escapes+1&&checkpoint(n));
  auto committed=snap(n);CHECK(!committed.empty());
  if(expected_evacuation.empty())expected_evacuation=committed;
  CHECK(committed==expected_evacuation);
  if(!failed){CHECK(rejected==f);done=true;break;}
 }
 std::cout<<"evacuation allocation rejections="<<rejected<<" reached_success="<<done<<std::endl;
 // At least map/set node rejection coverage; sentinel allocations may differ.
 CHECK(done&&rejected>=2);int rebuild=0;done=false;
 std::vector<uint8_t> expected_rebuild;
 for(int f=0;f<sweep_limit;++f){
  World w(df_create(&c),df_destroy);CHECK(w&&modes384(w.get()));auto n=w.get();
  stage(n,0,6,6,4);n->structural_index();auto old=n->structuralOccupancy;
  stage(n,0,7,6,4);auto cp=snap(n);auto escapes=n->structuralEscapes;
  bool failed=false;fail_after=f;
  try{n->structural_index();}catch(const std::bad_alloc&){failed=true;}
  const bool injected=fail_after<0;fail_after=-1;CHECK(failed==injected);
  if(failed){
   ++rebuild;std::cout<<"occupancy rebuild allocation rejected at "<<f<<std::endl;
   CHECK(n->structuralOccupancy==old&&snap(n)==cp&&n->structuralEscapes==escapes);
   n->structural_index(); // retry; the deliberately stale index was never published
  }
  CHECK(n->structuralOccupancy.size()==1&&n->structuralOccupancy.at(n->index(7,6,4)).count(0)&&n->structuralEscapes==escapes&&checkpoint(n));
  auto committed=snap(n);CHECK(!committed.empty());
  if(expected_rebuild.empty())expected_rebuild=committed;
  CHECK(committed==expected_rebuild);
  if(!failed){CHECK(rebuild==f);done=true;break;}
 }
 std::cout<<"occupancy rebuild rejections="<<rebuild<<" reached_success="<<done<<std::endl;
 CHECK(done&&rebuild>=2);
 std::cout<<"evacuation and index rebuild exhaustive allocation sweep and successful retry PASS\n";return 0;
}
// Measure actual safe arrival (not movement) in the retained saturated scenario.
// Test-only exhaustive frozen-geometry oracle. This is not a production
// navigation budget, and reachability can change on the next fluid tick.
static std::vector<int> exact_egress_distances(DFWorld* n){
 std::vector<int> dist(n->tiles.size(),-1),q;
 auto transit=[&](int a){return a>=0&&n->walkable(a)&&n->gravity_landing(a)==a&&n->tiles[a].water<5;};
 for(int a=0;a<int(n->tiles.size());++a)if(transit(a)&&!n->unsafe_heat(a)&&!n->steam[a]&&!n->magma[a]){dist[a]=0;q.push_back(a);}
 for(size_t h=0;h<q.size();++h){int b=q[h];auto ns=n->neighbors(b);for(int k=0;k<6;++k){int a=ns[k];if(!transit(a)||dist[a]>=0||(k>=4&&!n->vertical_edge(a,b,k^1)))continue;dist[a]=dist[b]+1;q.push_back(a);}}
 return dist;
}
static int exact_origin_distance(DFWorld* n,const std::vector<int>& dist,int at){
 if(dist[at]>=0)return dist[at];if(n->solid(at)||n->gravity_landing(at)!=at)return -1;
 int best=INT_MAX;auto ns=n->neighbors(at);for(int k=0;k<6;++k){int b=ns[k];if(b>=0&&dist[b]>=0&&(k<4||n->vertical_edge(at,b,k)))best=std::min(best,dist[b]+1);}return best==INT_MAX?-1:best;
}
static int safe_arrival387(const char* path,bool shared){
 std::ifstream f(path,std::ios::binary);std::vector<uint8_t> initial{std::istreambuf_iterator<char>(f),{}};World w(df_load(initial.data(),initial.size()),df_destroy);CHECK(w&&w->dwarves.size()==1000);auto n=w.get();CHECK(!df_journal_begin(n)&&!df_enable_fair_thermal_egress(n));if(shared)CHECK(!df_enable_shared_thermal_egress(n));std::set<size_t> exposed,arrived;auto safe=[&](size_t i){auto& d=n->dwarves[i];int a=n->index(d.x,d.y,d.z);return d.health&&!n->burial->buried(uint32_t(i+1))&&n->walkable(a)&&!n->unsafe_heat(a)&&!n->steam[a]&&!n->magma[a]&&n->tiles[a].water<5;};for(size_t i=0;i<n->dwarves.size();++i)if(!safe(i))exposed.insert(i);CHECK(!exposed.empty());
 auto report=[&](int t){auto dist=exact_egress_distances(n);size_t feasible=0,infeasible=0,currentlySafe=0;int longest=0;for(auto i:exposed)if(!arrived.count(i)){auto& d=n->dwarves[i];int at=n->index(d.x,d.y,d.z);int dd=exact_origin_distance(n,dist,at);if(dd>=0){++feasible;longest=std::max(longest,dd);currentlySafe+=dd==0;}else ++infeasible;}std::cout<<"exact frozen geometry tick="<<t<<" not-yet-arrived feasible="<<feasible<<" infeasible="<<infeasible<<" safe-distance-zero="<<currentlySafe<<" longest feasible distance="<<longest<<std::endl;};report(0);
 size_t alive=0;int finish=-1;for(int t=1;t<=128;++t){CHECK(itick(n)&&n->escapeBudget<=4096&&n->thermalEgressField.empty());alive=0;for(size_t i=0;i<n->dwarves.size();++i)alive+=n->dwarves[i].health>0;for(auto i:exposed)if(safe(i))arrived.insert(i);if(t==20||t==64||t==128||arrived==exposed)std::cout<<"tick="<<t<<" initial exposed="<<exposed.size()<<" ever safe="<<arrived.size()<<" alive="<<alive<<std::endl;if(t==20||t==64||t==128)report(t);if(arrived==exposed){finish=t;break;}}
 CHECK(checkpoint(n)&&replay(n,initial));if(shared&&finish>0)CHECK(write_extended_fixture(n,initial,"closure_shared_egress_population"));size_t reachable=0,unreachable=0;for(auto i:exposed)if(!arrived.count(i)){auto& d=n->dwarves[i];int a=n->index(d.x,d.y,d.z);n->escapeBudget=4096;if(n->thermal_escape(a)>=0)++reachable;else ++unreachable;}std::cout<<"safe arrival finish="<<finish<<" remaining="<<exposed.size()-arrived.size()<<" remaining with route in fresh 256-node search="<<reachable<<" without route="<<unreachable<<std::endl;return finish>0&&alive==1000?0:1;
}
// Static contention test: a fixed exposed population, no rescue precedence,
// and the production scheduler and escape search. Counts complete search
// service, not successful safe arrival or a guarantee under changing hazards.
static int static_service387(const char* path){
 std::ifstream f(path,std::ios::binary);std::vector<uint8_t> initial{std::istreambuf_iterator<char>(f),{}};World w(df_load(initial.data(),initial.size()),df_destroy);CHECK(w&&w->dwarves.size()==1000&&!df_enable_fair_thermal_egress(w.get()));auto n=w.get();std::set<size_t> served;
 for(int t=1;t<=63;++t){++n->s.tick;n->escapeBudget=4096;size_t first=n->worker_start();for(size_t k=0;k<n->dwarves.size()&&n->escapeBudget>=256;++k){size_t i=(first+k)%n->dwarves.size();auto& d=n->dwarves[i];int a=n->index(d.x,d.y,d.z);CHECK(d.health&&!n->burial->buried(uint32_t(i+1))&&(n->unsafe_heat(a)||n->steam[a]));uint32_t budget=n->escapeBudget;n->thermal_escape(a);CHECK(budget-n->escapeBudget<=256);served.insert(i);}if(t==20||t==40||t==63)std::cout<<"static tick="<<t<<" full search service="<<served.size()<<std::endl;}
 CHECK(served.size()==1000);return 0;
}
// Diagnostic of the entire structural phase immediately preceding actual
// geological burial. The byte comparison is deliberately stricter than a
// local phase swap; scheduler cursor and topology changes are included.
static int collapse_sweep387(){
 DFConfig c{16,16,8,2,42};World w(df_create(&c),df_destroy);CHECK(w&&modes384(w.get())&&!df_enable_fair_thermal_egress(w.get()));auto n=w.get();int x=10,y=10,z=4,b=n->index(x,y,z),a=n->index(x,y,z+1);stage(n,0,x,y,z);stage(n,1,x+2,y,z);CHECK(!df_place_wall(n,x,y,z+1)&&basin(n,x,y,z));for(int k=0;k<12;++k)CHECK(!df_add_heat(n,x,y,z+1));for(int k=0;k<2;++k)CHECK(!df_add_water(n,x,y,z));for(int k=0;k<3;++k)CHECK(!df_add_magma(n,x,y,z));std::vector<uint8_t> cp;
 for(int t=0;t<50&&!n->burial->buried(1);++t){cp=snap(n);CHECK(itick(n));}CHECK(n->burial->buried(1)&&n->solid(b));World control(df_load(cp.data(),cp.size()),df_destroy);CHECK(control);control->structural_step();CHECK(control->burial->buried(1)&&control->solid(b)&&!control->solid(a));auto expected=snap(control.get());CHECK(!expected.empty());
 int rejected=0,changed=0,invalid=0,burialMismatch=0,phaseMismatch=0,ownership=0;bool completed=false;
 for(int fail=0;fail<256;++fail){World q(df_load(cp.data(),cp.size()),df_destroy);CHECK(q);bool threw=false;fail_after=fail;try{q->structural_step();}catch(const std::bad_alloc&){threw=true;}bool injected=fail_after<0;fail_after=-1;if(!injected){CHECK(!threw&&snap(q.get())==expected);completed=true;break;}if(!threw)continue;++rejected;auto after=snap(q.get());bool different=after!=cp;changed+=different;bool mismatch=q->burial->buried(1)!=q->solid(b);bool phase=q->solid(b)&&(q->tiles[b].water||q->magma[b]||q->steam[b]);burialMismatch+=mismatch;phaseMismatch+=phase;bool badOwnership=df_audit_logistics(q.get())!=0;ownership+=badOwnership;World r(after.empty()?nullptr:df_load(after.data(),after.size()),df_destroy);bool invalidCheckpoint=!r;invalid+=invalidCheckpoint;
  // Rejection must also preserve a usable world, not merely canonical bytes.
  CHECK(!different&&!invalidCheckpoint&&!mismatch&&!phase&&!badOwnership);
  CHECK(snap(r.get())==cp);q->structural_step();CHECK(snap(q.get())==expected&&checkpoint(q.get()));r->structural_step();CHECK(snap(r.get())==expected&&checkpoint(r.get()));if(mismatch||phase||badOwnership||invalidCheckpoint)std::cout<<"fault="<<fail<<" checkpoint_changed="<<different<<" burial_geometry_mismatch="<<mismatch<<" phase_in_solid="<<phase<<" ownership="<<badOwnership<<" invalid_checkpoint="<<invalidCheckpoint<<std::endl;
 }
 std::cout<<"collapse fault sweep rejected="<<rejected<<" changed="<<changed<<" invalid_checkpoint="<<invalid<<" burial_mismatch="<<burialMismatch<<" phase_mismatch="<<phaseMismatch<<" ownership="<<ownership<<" reached_success="<<completed<<std::endl;CHECK(rejected>0&&completed);return changed||invalid||burialMismatch||phaseMismatch||ownership?1:0;
}
// Activation, canonical envelope and directed / physically sealed route checks.
static int shared_activation388(){
 DFConfig c{16,16,8,2,42};World w(df_create(&c),df_destroy);CHECK(w&&modes384(w.get()));auto n=w.get();CHECK(df_enable_shared_thermal_egress(nullptr)==-1&&df_enable_shared_thermal_egress(n)==-2&&!df_enable_fair_thermal_egress(n));auto initial=snap(n);CHECK(!df_journal_begin(n));fail_after=0;int rc=df_enable_shared_thermal_egress(n);fail_after=-1;CHECK(rc==-3&&!n->sharedThermalEgress&&snap(n)==initial&&!df_journal_count(n));CHECK(!df_enable_shared_thermal_egress(n)&&!df_enable_shared_thermal_egress(n)&&df_journal_count(n)==1&&checkpoint(n)&&replay(n,initial));auto cp=snap(n);CHECK(cp[4]==122&&cp.size()==initial.size());DFCommand bad{n->s.tick,154,0,1,0};CHECK(!df_replay(initial.data(),initial.size(),&bad,1,n->s.tick));
 int x=6,y=6,z=3,a=n->index(x,y,z),up=n->index(x,y,z+1);CHECK(stairs(n,x,y,z)&&stairs(n,x,y,z+1));for(int k=0;k<4;++k){int b=n->neighbors(a)[k];if(!n->solid(b)){auto p=n->pos(b);CHECK(!df_place_wall(n,p[0],p[1],p[2]));}}CHECK(!df_place_wall(n,x,y,z+2));CHECK(seed_vapor(n,a,7)&&cool(n,a));for(int k=0;k<7;++k)CHECK(!df_add_water(n,x,y,z));CHECK(n->tiles[a].water==7&&n->gravity_landing(a)==a);
 n->escapeBudget=4096;CHECK(n->thermal_escape(a)==up&&n->escapeBudget<=4096);auto dist=exact_egress_distances(n);CHECK(exact_origin_distance(n,dist,a)==1);
 n->thermalEgressField.clear();auto original=n->tiles[up].stairs;n->tiles[up].stairs=2;n->escapeBudget=4096;CHECK(n->thermal_escape(a)==-1);dist=exact_egress_distances(n);CHECK(exact_origin_distance(n,dist,a)==-1);n->tiles[up].stairs=original;n->thermalEgressField.clear();n->escapeBudget=0;CHECK(n->thermal_escape(a)==-1);
 std::cout<<"shared activation / allocation rejection / envelope 122 / journal 154 / directed escape / sealed exact infeasibility / zero budget PASS\n";return 0;
}
#ifndef FE_CLOSURE_NO_MAIN
int main(int argc,char**argv){if(argc==3&&std::string(argv[1])=="safe_arrival")return safe_arrival387(argv[2],true);if(argc==3&&std::string(argv[1])=="safe_arrival_legacy")return safe_arrival387(argv[2],false);if(argc==3&&std::string(argv[1])=="static_service")return static_service387(argv[2]);if(argc!=2)return 1;std::string mode=argv[1];return mode=="shared_activation"?shared_activation388():mode=="activation"?activation386():mode=="vertical"?vertical_recovery386():mode=="collapse_atomicity"?collapse_atomicity386():mode=="evac_atomicity"?evacuation_atomicity387():mode=="collapse_sweep"?collapse_sweep387():1;}

#endif
