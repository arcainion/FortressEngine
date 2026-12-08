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
static int replacement_probe(bool installation){
 const int itemy=installation?3:6;
 DFConfig c{8,8,8,2,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();auto initial=snap(n);CHECK(!df_journal_begin(n)&&thermal_modes(n));
 DFDwarf workers[2];CHECK(df_copy_dwarves(n,workers,2)==2);int z=workers[0].z;
 for(int y=0;y<8;++y)for(int x=2;x<=5;++x)CHECK(!df_fluid_excavate(n,x,y,z-1));
 CHECK(!df_fluid_excavate(n,1,4,z-1)&&!df_fluid_excavate(n,0,4,z-1)&&!df_set_stairs(n,1,4,z-1)&&!df_set_stairs(n,1,4,z));
 CHECK(!df_enable_automatic_bridge_spans(n)&&!df_designate_bridge_span(n,1,0,6,0,z)&&!df_supply_structural_item(n,4,0,itemy,z));
 auto tick=[&](){return !df_step(n,1)&&audit(n);};DFItem item{};int owner=0,atStage=0;
 for(int t=0;t<150&&!owner;++t){CHECK(tick()&&df_copy_items(n,&item,1)==1&&df_copy_dwarves(n,workers,2)==2);if(item.state!=2){atStage=0;continue;}auto d=workers[item.worker-1];if(installation){if(d.x==1&&d.y==0&&d.z==z){if(++atStage>=5)owner=item.worker;}else atStage=0;}else if(d.x==0&&d.y==itemy&&d.z==z)owner=item.worker;}
 CHECK(owner>0&&owner<=2&&item.id==1&&item.state==2);auto d=workers[owner-1];auto other=workers[2-owner];std::cout<<"interruption stage="<<(installation?"installation":"carrying")<<" owner="<<owner<<" at "<<d.x<<","<<d.y<<","<<d.z<<" other="<<other.x<<","<<other.y<<","<<other.z<<"\n";
 int kind=0;CHECK(df_get_structural_infrastructure(n,2,0,z,&kind)==1&&kind==3&&checkpoint(n));
 for(int t=0;t<15&&item.worker==owner;++t){for(int k=0;k<12;++k)CHECK(!df_add_heat(n,d.x,d.y,z));CHECK(tick()&&df_copy_items(n,&item,1)==1);}
 CHECK(item.id==1&&item.state!=4&&item.worker!=owner&&checkpoint(n));std::cout<<"thermal interruption state="<<item.state<<" worker="<<item.worker<<"\n";
 CHECK(df_get_structural_infrastructure(n,2,0,z,&kind)==1&&kind==3&&checkpoint(n));bool replacement=false;int r=0,uid=0;
 for(int t=0;t<450;++t){{for(int x=0;x<=2;++x){DFThermalTile temp{};CHECK(!df_get_thermal_tile(n,x,d.y,z,&temp));for(int k=0;k<30&&temp.temperature>300;++k)CHECK(!df_remove_heat(n,x,d.y,z)&&!df_get_thermal_tile(n,x,d.y,z,&temp));}}CHECK(tick());if(df_get_construction_provenance(n,2,0,z,&r,&uid)==2)break;CHECK(df_copy_items(n,&item,1)==1);if((item.state==1||item.state==2)&&item.worker==3-owner){CHECK(item.id==1);if(!replacement)std::cout<<"replacement worker="<<item.worker<<" acquired original UID "<<item.id<<"\n";replacement=true;}}
 std::cout<<"resumed construction replacement="<<replacement<<" uid="<<uid<<" recipe="<<r<<"\n";
 CHECK(df_get_construction_provenance(n,2,0,z,&r,&uid)==2&&uid==1&&r==13&&replacement&&finish(n,initial));return 0;
}
static int dual_bank(){
 DFConfig c{8,8,8,2,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();auto initial=snap(n);CHECK(!df_journal_begin(n)&&thermal_modes(n));DFDwarf workers[2];CHECK(df_copy_dwarves(n,workers,2)==2);int z=workers[0].z;
 auto tick=[&](){return !df_step(n,1)&&audit(n);};auto status=[&](int x,int y,int zz,int type){int k=0;int rc=df_get_structural_infrastructure(n,x,y,zz,&k);return k==type?rc:0;};
 for(int y=0;y<8;++y)for(int x=2;x<=5;++x)CHECK(!df_fluid_excavate(n,x,y,z-1));
 CHECK(!df_fluid_excavate(n,1,0,z-1)&&!df_fluid_excavate(n,1,1,z-1)&&!df_set_stairs(n,1,1,z-1)&&!df_set_stairs(n,1,1,z));
 CHECK(!df_designate_structural_infrastructure(n,1,0,z-1,2,4)&&!df_supply_structural_item(n,4,0,0,z));
 for(int t=0;t<350&&status(1,0,z-1,4)!=2;++t)CHECK(tick());CHECK(status(1,0,z-1,4)==2);
 int r=0,bank=0;CHECK(df_get_construction_provenance(n,1,0,z-1,&r,&bank)==2&&r==14&&bank==1);
 CHECK(!df_fluid_excavate(n,6,0,z-1));CHECK(!df_designate_structural_infrastructure(n,6,0,z-1,0,4)&&!df_supply_structural_item(n,4,0,0,z));
 for(int t=0;t<350&&status(6,0,z-1,4)!=2;++t)CHECK(tick());CHECK(status(6,0,z-1,4)==2);
 int far=0;CHECK(df_get_construction_provenance(n,6,0,z-1,&r,&far)==2&&r==14&&far!=bank);
 CHECK(!df_enable_automatic_bridge_spans(n)&&!df_designate_bridge_span(n,1,0,6,0,z));
 for(int k=0;k<4;++k)CHECK(!df_supply_structural_item(n,4,0,0,z));
 auto count=[&](){int sum=0;for(int x=2;x<=5;++x)sum+=status(x,0,z,3)==2;return sum;};
 for(int t=0;t<800&&count()!=4;++t)CHECK(tick());CHECK(count()==4&&checkpoint(n));
 std::vector<int> ids;for(int x=2;x<=5;++x){int uid=0;CHECK(df_get_construction_provenance(n,x,0,z,&r,&uid)==2&&r==13);ids.push_back(uid);}
 // active plan throughout
 for(int y=2;y<=7;++y)CHECK(!df_designate_structural_stockpile(n,0,y,z));
 bool lostNear=false,lostFar=false;for(int t=0;t<150&&(!lostNear||!lostFar);++t){for(int x:{1,6})for(int k=0;k<10;++k)CHECK(!df_add_heat(n,x,0,z-1));CHECK(tick());lostNear|=status(1,0,z-1,4)!=2;lostFar|=status(6,0,z-1,4)!=2;}
 std::cout<<"lostNear="<<lostNear<<" lostFar="<<lostFar<<" decks="<<count()<<"\n";CHECK(lostNear&&lostFar&&count()==0&&checkpoint(n));
 // Every original material must be physically live after the two bank failures.
 std::set<int> expected(ids.begin(),ids.end());expected.insert(bank);expected.insert(far);CHECK(expected.size()==6);
 std::vector<DFItem> fallen(df_copy_items(n,nullptr,0));CHECK(df_copy_items(n,fallen.data(),int(fallen.size()))==int(fallen.size()));std::set<int> recovered;
 for(auto item:fallen)if(item.type==4&&item.state!=4&&expected.count(item.id))recovered.insert(item.id);CHECK(recovered==expected);

 for(int t=0;t<900&&(status(1,0,z-1,4)!=2||status(6,0,z-1,4)!=2);++t){for(int x=0;x<8;++x)for(int zz=z-1;zz<=z;++zz){DFThermalTile temp{};CHECK(!df_get_thermal_tile(n,x,0,zz,&temp));for(int k=0;k<30&&temp.temperature>300;++k)CHECK(!df_remove_heat(n,x,0,zz)&&!df_get_thermal_tile(n,x,0,zz,&temp));}CHECK(tick());}
 int nb=0,fb=0;int ns=df_get_construction_provenance(n,1,0,z-1,&r,&nb),fs=df_get_construction_provenance(n,6,0,z-1,&r,&fb);std::cout<<"bank states="<<ns<<","<<fs<<" uids="<<nb<<","<<fb<<" wanted="<<bank<<","<<far<<"\n";CHECK(ns==2&&fs==2&&nb==bank&&fb==far);
 for(int t=0;t<1000&&count()!=4;++t)CHECK(tick());std::cout<<"reconstructed decks="<<count()<<"\n";CHECK(count()==4);for(int x=2;x<=5;++x){int uid=0;int rc=df_get_construction_provenance(n,x,0,z,&r,&uid);std::cout<<"deck "<<x<<" uid="<<uid<<" want="<<ids[x-2]<<"\n";CHECK(rc==2&&r==13&&uid==ids[x-2]);}DFPoint route[32];DFRouteStats rs{};CHECK(df_plan_route(n,DFPoint{1,0,z},DFPoint{6,0,z},4096,route,32,&rs)==6);CHECK(finish(n,initial));return 0;
}
int main(int argc,char** argv){if(argc!=2)return 2;std::string mode=argv[1];if(mode=="carry")return replacement_probe(false);if(mode=="install")return replacement_probe(true);if(mode=="dual_bank")return dual_bank();return 2;}
