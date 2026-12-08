#include "fortress.h"
#include <iostream>
#include <vector>
#include <memory>
#include <set>
#include <string>
#include <fstream>
#include <cstdlib>
#include <cstdint>
#define CHECK(x) do{if(!(x)){std::cerr<<__LINE__<<": "<<#x<<'\n';return 1;}}while(0)
using World=std::unique_ptr<DFWorld,decltype(&df_destroy)>;
static std::vector<uint8_t> snap(DFWorld* w){uint32_t n=0;if(df_save_size(w,&n))return {};std::vector<uint8_t> b(n);if(df_save(w,b.data(),n))return {};return b;}
static bool checkpoint(DFWorld* w){auto b=snap(w);World q(df_load(b.data(),uint32_t(b.size())),df_destroy);return q&&snap(q.get())==b;}
static bool modes(DFWorld* n){return !df_enable_populated_structural(n)&&!df_enable_incremental_structural(n)&&!df_enable_localized_structural(n)&&!df_enable_structural_cooldown(n)&&!df_enable_burial(n)&&!df_enable_burial_survival(n)&&!df_enable_rescue(n)&&!df_enable_rescue_pathfinding(n)&&!df_enable_concurrent_rescue(n)&&!df_enable_persistent_rescue(n)&&!df_enable_adaptive_rescue(n)&&!df_enable_structural_evacuation(n)&&!df_enable_structural_hauling(n)&&!df_enable_structural_nutrition(n)&&!df_enable_destructible_stockpiles(n)&&!df_enable_dynamic_construction_staging(n)&&!df_enable_resilient_logistics(n)&&!df_enable_logistics_audit(n)&&!df_enable_surface_navigation(n)&&!df_enable_surface_gravity(n)&&!df_enable_foundation_support(n)&&!df_enable_support_graph(n)&&!df_enable_structural_debris(n)&&!df_enable_surface_debris(n)&&!df_enable_debris_impact(n)&&!df_enable_built_kit_provenance(n)&&!df_enable_staircase_support(n)&&!df_enable_unrestricted_hydrology(n)&&!df_enable_flooded_debris_impact(n)&&!df_enable_hydraulic_debris_burial(n)&&!df_enable_extended_hydraulic_displacement(n)&&!df_enable_emergency_access(n)&&!df_enable_corridor_access(n)&&!df_enable_general_access(n)&&!df_enable_cost_aware_access(n)&&!df_enable_persistent_access(n)&&!df_enable_dynamic_access(n)&&!df_enable_fair_access(n)&&!df_enable_durable_access(n)&&!df_enable_immediate_access(n)&&!df_enable_managed_access(n)&&!df_enable_cooled_access(n)&&!df_enable_adaptive_access(n)&&!df_enable_reactive_access(n)&&!df_enable_precise_access(n)&&!df_enable_vertical_access(n)&&!df_enable_stacked_access(n)&&!df_enable_mixed_level_access(n)&&!df_enable_extended_approach(n)&&!df_enable_complete_prefix_access(n)&&!df_enable_indexed_prefix_access(n)&&!df_enable_stair_reconstruction(n)&&!df_enable_reconstruction_policy(n)&&!df_enable_general_reconstruction(n);}
static bool thermal_modes(DFWorld* n){if(!modes(n)){std::cerr<<"base modes failed\n";return false;}
if(int rc=df_enable_structural_history(n)){std::cerr<<"df_enable_structural_history rc="<<rc<<"\n";return false;}
if(int rc=df_enable_scheduled_demolition(n)){std::cerr<<"df_enable_scheduled_demolition rc="<<rc<<"\n";return false;}
if(int rc=df_enable_resilient_demolition(n)){std::cerr<<"df_enable_resilient_demolition rc="<<rc<<"\n";return false;}
if(int rc=df_enable_demolition_evacuation(n)){std::cerr<<"df_enable_demolition_evacuation rc="<<rc<<"\n";return false;}
if(int rc=df_enable_region_evacuation(n)){std::cerr<<"df_enable_region_evacuation rc="<<rc<<"\n";return false;}
if(int rc=df_enable_operational_demolition(n)){std::cerr<<"df_enable_operational_demolition rc="<<rc<<"\n";return false;}
if(int rc=df_enable_production_demolition(n)){std::cerr<<"df_enable_production_demolition rc="<<rc<<"\n";return false;}
if(int rc=df_enable_egress_demolition(n)){std::cerr<<"df_enable_egress_demolition rc="<<rc<<"\n";return false;}
if(int rc=df_enable_fatal_recovery(n)){std::cerr<<"df_enable_fatal_recovery rc="<<rc<<"\n";return false;}
if(int rc=df_enable_hazard_evacuation(n)){std::cerr<<"df_enable_hazard_evacuation rc="<<rc<<"\n";return false;}
if(int rc=df_enable_impact_recovery(n)){std::cerr<<"df_enable_impact_recovery rc="<<rc<<"\n";return false;}
if(int rc=df_enable_scheduling_closure(n)){std::cerr<<"df_enable_scheduling_closure rc="<<rc<<"\n";return false;}
if(int rc=df_enable_structural_thermal(n)){std::cerr<<"df_enable_structural_thermal rc="<<rc<<"\n";return false;}
if(int rc=df_enable_structural_phases(n)){std::cerr<<"df_enable_structural_phases rc="<<rc<<"\n";return false;}
if(int rc=df_enable_structural_magma(n)){std::cerr<<"df_enable_structural_magma rc="<<rc<<"\n";return false;}
if(int rc=df_enable_structural_strength(n)){std::cerr<<"df_enable_structural_strength rc="<<rc<<"\n";return false;}
if(int rc=df_enable_item_enthalpy(n)){std::cerr<<"df_enable_item_enthalpy rc="<<rc<<"\n";return false;}
return true;}
static bool audit(DFWorld* n){uint64_t e=0,a=0,r=0;return !df_audit_logistics(n)&&!df_get_item_energy_stats(n,&e,&a,&r)&&a>=r&&a-r==e;}
static bool finish(DFWorld* n,const std::vector<uint8_t>& initial){auto cp=snap(n);DFStats st{};std::vector<DFCommand> journal(df_journal_count(n));if(df_get_stats(n,&st)||df_journal_copy(n,journal.data(),int(journal.size()))!=int(journal.size()))return false;World q(df_replay(initial.data(),uint32_t(initial.size()),journal.data(),int(journal.size()),st.tick),df_destroy);if(!q||snap(q.get())!=cp||!checkpoint(n))return false;if(const char* prefix=std::getenv("FE_BRIDGE_FIXTURE")){auto write=[&](const std::string& suffix,const std::vector<uint8_t>& bytes){std::ofstream f(std::string(prefix)+suffix,std::ios::binary);f.write(reinterpret_cast<const char*>(bytes.data()),std::streamsize(bytes.size()));return bool(f);};std::vector<uint8_t> wire;auto put=[&](uint32_t v){for(int k=0;k<4;++k)wire.push_back(uint8_t(v>>(8*k)));};put(st.tick);put(uint32_t(journal.size()));for(auto cmd:journal){put(cmd.tick);put(uint32_t(cmd.kind));put(uint32_t(cmd.a));put(uint32_t(cmd.b));put(uint32_t(cmd.c));}if(!write(".initial",initial)||!write(".journal",wire)||!write(".expected",cp))return false;}std::cout<<"checkpoint and journal PASS tick="<<st.tick<<"\n";return true;}
static int bank_recovery(){
 DFConfig c{8,8,8,2,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();auto initial=snap(n);CHECK(!df_journal_begin(n)&&thermal_modes(n));DFDwarf workers[2];CHECK(df_copy_dwarves(n,workers,2)==2);int z=workers[0].z;
 auto tick=[&](){return !df_step(n,1)&&audit(n);};auto status=[&](int x,int y,int zz,int type){int k=0;int rc=df_get_structural_infrastructure(n,x,y,zz,&k);return k==type?rc:0;};
 for(int y=0;y<8;++y)for(int x=2;x<=5;++x)CHECK(!df_fluid_excavate(n,x,y,z-1));
 CHECK(!df_fluid_excavate(n,1,0,z-1)&&!df_fluid_excavate(n,1,1,z-1)&&!df_set_stairs(n,1,1,z-1)&&!df_set_stairs(n,1,1,z));
 CHECK(!df_designate_structural_infrastructure(n,1,0,z-1,2,4)&&!df_supply_structural_item(n,4,0,0,z));
 for(int t=0;t<350&&status(1,0,z-1,4)!=2;++t)CHECK(tick());CHECK(status(1,0,z-1,4)==2);
 int r=0,bank=0;CHECK(df_get_construction_provenance(n,1,0,z-1,&r,&bank)==2&&r==14&&bank==1);
 CHECK(!df_enable_automatic_bridge_spans(n)&&!df_designate_bridge_span(n,1,0,6,0,z));
 for(int k=0;k<4;++k)CHECK(!df_supply_structural_item(n,4,0,0,z));
 auto count=[&](){int sum=0;for(int x=2;x<=5;++x)sum+=status(x,0,z,3)==2;return sum;};
 for(int t=0;t<800&&count()!=4;++t)CHECK(tick());CHECK(count()==4&&checkpoint(n));
 CHECK(!df_set_bridge_span_intent(n,3,0,z,1));
 CHECK(!df_designate_structural_stockpile(n,0,2,z)&&!df_designate_structural_stockpile(n,0,3,z));
 uint64_t failures=0,lost=0,weak=0;CHECK(!df_get_structural_strength_stats(n,&failures,&lost,&weak));auto prior=failures;
 for(int t=0;t<120&&status(1,0,z-1,4)==2;++t){for(int k=0;k<10;++k)CHECK(!df_add_heat(n,1,0,z-1));CHECK(tick());}
 CHECK(!df_get_structural_strength_stats(n,&failures,&lost,&weak));int uid=0;int prov=df_get_construction_provenance(n,1,0,z-1,&r,&uid);std::cout<<"bank failures="<<failures-prior<<" provenance="<<prov<<" uid="<<uid<<" decks="<<count()<<"\n";
 CHECK(failures>prior&&(prov==3||prov==4)&&uid==bank&&r==14&&count()==4&&checkpoint(n));
 for(int t=0;t<500&&status(1,0,z-1,4)!=2;++t){for(int x=0;x<=2;++x)for(int zz=z-1;zz<=z;++zz){DFThermalTile temp{};CHECK(!df_get_thermal_tile(n,x,0,zz,&temp));for(int k=0;k<30&&temp.temperature>300;++k)CHECK(!df_remove_heat(n,x,0,zz)&&!df_get_thermal_tile(n,x,0,zz,&temp));}CHECK(tick());}
 int restored=0;int result=df_get_construction_provenance(n,1,0,z-1,&r,&restored);std::cout<<"restored bank status="<<result<<" uid="<<restored<<" decks="<<count()<<"\n";df_copy_dwarves(n,workers,2);for(auto d:workers)std::cout<<"worker "<<d.id<<" at "<<d.x<<","<<d.y<<","<<d.z<<" health="<<d.health<<"\n";std::vector<DFItem> debug(df_copy_items(n,nullptr,0));df_copy_items(n,debug.data(),int(debug.size()));for(auto v:debug)std::cout<<"item "<<v.id<<" state="<<v.state<<" at "<<v.x<<","<<v.y<<","<<v.z<<" worker="<<v.worker<<"\n";CHECK(result==2&&restored==bank&&count()==4&&checkpoint(n));
 CHECK(!df_set_bridge_span_intent(n,3,0,z,0));CHECK(finish(n,initial));return 0;
}
static int pier_failure(){
 DFConfig c{8,8,8,2,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();auto initial=snap(n);CHECK(!df_journal_begin(n)&&thermal_modes(n));DFDwarf workers[2];CHECK(df_copy_dwarves(n,workers,2)==2);int z=workers[0].z;
 auto tick=[&](){return !df_step(n,1)&&audit(n);};auto status=[&](int x,int y,int zz,int type){int k=0;int rc=df_get_structural_infrastructure(n,x,y,zz,&k);return k==type?rc:0;};
 for(int y=0;y<8;++y)for(int x=2;x<=5;++x)CHECK(!df_fluid_excavate(n,x,y,z-1));
 CHECK(!df_fluid_excavate(n,1,1,z-1)&&!df_set_stairs(n,1,1,z-1)&&!df_set_stairs(n,1,1,z));
 CHECK(!df_designate_structural_infrastructure(n,3,0,z-1,4,4)&&!df_supply_structural_item(n,4,0,0,z));
 for(int t=0;t<350&&status(3,0,z-1,4)!=2;++t)CHECK(tick());CHECK(status(3,0,z-1,4)==2);
 int r=0,pier=0;CHECK(df_get_construction_provenance(n,3,0,z-1,&r,&pier)==2&&r==14&&pier==1);
 CHECK(!df_enable_automatic_bridge_spans(n)&&!df_designate_bridge_span(n,1,0,6,0,z));
 for(int k=0;k<4;++k)CHECK(!df_supply_structural_item(n,4,0,0,z));
 auto count=[&](){int sum=0;for(int x=2;x<=5;++x)sum+=status(x,0,z,3)==2;return sum;};
 for(int t=0;t<800&&count()!=4;++t)CHECK(tick());CHECK(count()==4&&checkpoint(n));
 std::set<int> deck;for(int x=2;x<=5;++x){int uid=0;CHECK(df_get_construction_provenance(n,x,0,z,&r,&uid)==2&&r==13&&deck.insert(uid).second);}
 CHECK(!df_set_bridge_span_intent(n,3,0,z,1));
 CHECK(!df_fluid_excavate(n,1,0,z-1)&&!df_fluid_excavate(n,6,0,z-1)&&count()==4&&checkpoint(n));
 auto base=snap(n);World control(df_load(base.data(),uint32_t(base.size())),df_destroy);CHECK(control);uint64_t failures=0,lost=0,weak=0;CHECK(!df_get_structural_strength_stats(n,&failures,&lost,&weak));auto prior=failures;
 for(int t=0;t<120&&status(3,0,z-1,4)==2;++t){for(int k=0;k<10;++k)CHECK(!df_add_heat(n,3,0,z-1));CHECK(tick()&&!df_step(control.get(),1));}
 CHECK(!df_get_structural_strength_stats(n,&failures,&lost,&weak));int uid=0;int prov=df_get_construction_provenance(n,3,0,z-1,&r,&uid);std::cout<<"pier failures="<<failures-prior<<" pier provenance="<<prov<<" uid="<<uid<<" remaining decks="<<count()<<"\n";
 CHECK(failures>prior&&(prov==3||prov==4)&&uid==pier&&r==14&&count()==0);int ctrlKind=0;CHECK(df_get_structural_infrastructure(control.get(),3,0,z-1,&ctrlKind)==2&&ctrlKind==4);for(int x=2;x<=5;++x){CHECK(df_get_structural_infrastructure(control.get(),x,0,z,&ctrlKind)==2&&ctrlKind==3);int salvaged=0;CHECK(df_get_construction_provenance(n,x,0,z,&r,&salvaged)==3&&deck.count(salvaged));}
 CHECK(checkpoint(n)&&audit(n)&&finish(n,initial));return 0;
}
static int interrupted_carry(bool installation){
 DFConfig c{8,8,8,2,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();auto initial=snap(n);CHECK(!df_journal_begin(n)&&thermal_modes(n));
 DFDwarf workers[2];CHECK(df_copy_dwarves(n,workers,2)==2);int z=workers[0].z;
 for(int y=0;y<8;++y)for(int x=2;x<=5;++x)CHECK(!df_fluid_excavate(n,x,y,z-1));
 if(!installation){CHECK(!df_fluid_excavate(n,1,4,z-1)&&!df_fluid_excavate(n,0,4,z-1)&&!df_set_stairs(n,1,4,z-1)&&!df_set_stairs(n,1,4,z));}
 CHECK(!df_enable_automatic_bridge_spans(n)&&!df_designate_bridge_span(n,1,0,6,0,z)&&!df_supply_structural_item(n,4,0,5,z));
 auto tick=[&](){return !df_step(n,1)&&audit(n);};DFItem item{};int owner=0,atStage=0;
 for(int t=0;t<150&&!owner;++t){CHECK(tick()&&df_copy_items(n,&item,1)==1&&df_copy_dwarves(n,workers,2)==2);if(item.state!=2){atStage=0;continue;}auto d=workers[item.worker-1];if(installation){if(d.x==1&&d.y==0&&d.z==z){if(++atStage>=5)owner=item.worker;}else atStage=0;}else if(d.x==0&&d.y==5&&d.z==z)owner=item.worker;}
 CHECK(owner>0&&owner<=2);auto d=workers[owner-1];auto other=workers[2-owner];std::cout<<"interruption stage="<<(installation?"installation":"carrying")<<" owner="<<owner<<" at "<<d.x<<","<<d.y<<","<<d.z<<" other="<<other.x<<","<<other.y<<","<<other.z<<"\n";
 int kind=0;CHECK(df_get_structural_infrastructure(n,2,0,z,&kind)==1&&kind==3&&checkpoint(n));
 if(installation){
  for(int t=0;t<15&&item.worker==owner;++t){for(int k=0;k<12;++k)CHECK(!df_add_heat(n,1,0,z));CHECK(tick()&&df_copy_items(n,&item,1)==1);}
  CHECK(item.state!=4&&item.worker!=owner);
  std::cout<<"active installation interrupted state="<<item.state<<" worker="<<item.worker<<"\n";
 }else{
  CHECK(d.x!=other.x||d.y!=other.y||d.z!=other.z);CHECK(!df_fluid_excavate(n,d.x,d.y,d.z-1));CHECK(tick()&&df_copy_items(n,&item,1)==1&&df_copy_dwarves(n,workers,2)==2);
  std::cout<<"after carrying fall item state="<<item.state<<" worker="<<item.worker<<" z="<<item.z<<" fallen worker z="<<workers[owner-1].z<<"\n";
  CHECK(item.state!=4&&item.worker!=owner&&workers[owner-1].z<z&&item.z<z);
 }
 CHECK(df_get_structural_infrastructure(n,2,0,z,&kind)==1&&kind==3&&checkpoint(n));bool replacement=false;int r=0,uid=0;
 for(int t=0;t<450;++t){if(installation){for(int x=0;x<=2;++x){DFThermalTile temp{};CHECK(!df_get_thermal_tile(n,x,0,z,&temp));for(int k=0;k<30&&temp.temperature>300;++k)CHECK(!df_remove_heat(n,x,0,z)&&!df_get_thermal_tile(n,x,0,z,&temp));}}CHECK(tick());if(df_get_construction_provenance(n,2,0,z,&r,&uid)==2)break;CHECK(df_copy_items(n,&item,1)==1);replacement|=(item.state==1||item.state==2)&&item.worker==3-owner;}
 std::cout<<"resumed construction replacement="<<replacement<<" uid="<<uid<<" recipe="<<r<<"\n";
 CHECK(df_get_construction_provenance(n,2,0,z,&r,&uid)==2&&uid==1&&r==13&&finish(n,initial));return 0;
}
int main(int argc,char** argv){
 if(argc>1&&std::string(argv[1])=="carry")return interrupted_carry(false);
 if(argc>1&&std::string(argv[1])=="install")return interrupted_carry(true);
 if(argc>1&&std::string(argv[1])=="bank")return bank_recovery();
 if(argc>1&&std::string(argv[1])=="pier")return pier_failure();
 DFConfig c{8,8,8,2,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();auto initial=snap(n);CHECK(!df_journal_begin(n)&&thermal_modes(n));
 DFDwarf workers[2];CHECK(df_copy_dwarves(n,workers,2)==2);int z=workers[0].z;
 for(int y=0;y<8;++y)for(int x=2;x<=5;++x)CHECK(!df_fluid_excavate(n,x,y,z-1));
 CHECK(!df_enable_automatic_bridge_spans(n)&&!df_designate_bridge_span(n,1,0,6,0,z));
 auto tick=[&](){return !df_step(n,1)&&audit(n);};
 DFItem item{};CHECK(!df_supply_structural_item(n,4,0,5,z));int owner=0;
 for(int t=0;t<60&&!owner;++t){CHECK(tick()&&df_copy_items(n,&item,1)==1);if(item.state==1)owner=item.worker;}
 CHECK(owner>0&&owner<=2);CHECK(df_copy_dwarves(n,workers,2)==2);for(int t=0;t<6&&workers[0].x==workers[1].x&&workers[0].y==workers[1].y&&workers[0].z==workers[1].z;++t){CHECK(tick()&&df_copy_items(n,&item,1)==1&&item.worker==owner&&df_copy_dwarves(n,workers,2)==2);}auto d=workers[owner-1];auto other=workers[2-owner];std::cout<<"owner="<<owner<<" pos="<<d.x<<","<<d.y<<","<<d.z<<" other="<<other.x<<","<<other.y<<","<<other.z<<" item="<<item.x<<","<<item.y<<","<<item.z<<"\n";
 CHECK(d.x!=item.x||d.y!=item.y||d.z!=item.z);CHECK(d.x!=other.x||d.y!=other.y||d.z!=other.z);
 CHECK(!df_fluid_excavate(n,d.x,d.y,d.z-1));
 CHECK(tick()&&df_copy_items(n,&item,1)==1&&df_copy_dwarves(n,workers,2)==2);std::cout<<"after interruption item state="<<item.state<<" worker="<<item.worker<<"\n";CHECK(item.worker!=owner&&workers[owner-1].z<z);
 bool replacement=false;int r=0,uid=0;
 for(int t=0;t<200;++t){CHECK(tick());int count=df_copy_items(n,&item,1);if(count==1){replacement|=(item.state==1||item.state==2)&&item.worker==3-owner;}if(df_get_construction_provenance(n,2,0,z,&r,&uid)==2)break;}
 std::cout<<"replacement="<<replacement<<" built uid="<<uid<<" recipe="<<r<<"\n";CHECK(replacement&&df_get_construction_provenance(n,2,0,z,&r,&uid)==2&&uid==1&&r==13&&finish(n,initial));return 0;
}
