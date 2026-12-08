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
int main(int argc,char** argv){
 bool axisY=argc>1&&std::string(argv[1])=="reverse_y";
 bool pier=argc>1&&std::string(argv[1])=="pier";
 DFConfig c{8,8,8,1,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();auto initial=snap(n);CHECK(df_enable_automatic_bridge_spans(n)==-2&&snap(n)==initial);CHECK(!df_journal_begin(n)&&modes(n));
 DFDwarf d{};CHECK(df_copy_dwarves(n,&d,1)==1);int z=d.z;
 auto pt=[&](int u,int v){return DFPoint{axisY?v:u,axisY?u:v,z};};
 auto status=[&](int u){auto p=pt(u,0);int k=0;int rc=df_get_structural_infrastructure(n,p.x,p.y,p.z,&k);return k==3?rc:0;};
 auto kit=[&](int u){auto p=pt(u,1);return !df_supply_structural_item(n,4,p.x,p.y,p.z);};
 auto audit=[&](){return !df_audit_logistics(n);};
 if(axisY){ // Relocate the worker to the far bank using actual cargo delivery before excavation.
  auto q=pt(7,0);CHECK(!df_designate_structural_stockpile(n,q.x,q.y,z)&&!df_supply_structural_item(n,7,d.x,d.y,z));DFItem item{};
  for(int t=0;t<150;++t){CHECK(!df_step(n,1)&&audit());CHECK(df_copy_items(n,&item,1)==1);if(item.state==3)break;}
  CHECK(item.state==3&&item.x==q.x&&item.y==q.y);CHECK(!df_remove_structural_stockpile(n,q.x,q.y,z));
 }
 for(int v=0;v<8;++v)for(int u=2;u<=5;++u){auto p=pt(u,v);CHECK(!df_fluid_excavate(n,p.x,p.y,z-1));}
 auto a=pt(1,0),b=pt(6,0);
 if(pier){
  // Build a real lower-level column from the excavated trench using paired stairs.
  CHECK(!df_fluid_excavate(n,1,1,z-1)&&!df_set_stairs(n,1,1,z-1)&&!df_set_stairs(n,1,1,z));
  CHECK(!df_designate_structural_infrastructure(n,3,0,z-1,4,4)&&!df_supply_structural_item(n,4,0,0,z));
  int kind=0;for(int t=0;t<350&&df_get_structural_infrastructure(n,3,0,z-1,&kind)!=2;++t)CHECK(!df_step(n,1)&&audit());
  CHECK(df_get_structural_infrastructure(n,3,0,z-1,&kind)==2&&kind==4&&checkpoint(n));
  int recipe=0,uid=0;CHECK(df_get_construction_provenance(n,3,0,z-1,&recipe,&uid)==2&&recipe==14&&uid==1);
  CHECK(!df_enable_automatic_bridge_spans(n)&&checkpoint(n));
  CHECK(!df_designate_bridge_span(n,a.x,a.y,b.x,b.y,z));
  // Move back up using an actual haul, without a private worker teleport.
  CHECK(!df_designate_structural_stockpile(n,0,0,z)&&!df_supply_structural_item(n,7,3,1,z-1));
  DFItem cargo{};for(int t=0;t<200;++t){CHECK(!df_step(n,1)&&audit());CHECK(df_copy_items(n,&cargo,1)==1);if(cargo.state==3)break;}
  CHECK(cargo.state==3&&cargo.x==0&&cargo.y==0&&cargo.z==z);CHECK(!df_remove_structural_stockpile(n,0,0,z));
 }else{
  CHECK(!df_designate_bridge_span(n,a.x,a.y,b.x,b.y,z));auto legacy=snap(n);CHECK(legacy[4]==124);CHECK(!df_step(n,1));for(int u=2;u<=5;++u)CHECK(status(u)==0);
 }
 CHECK(!df_enable_automatic_bridge_spans(n));auto active=snap(n);CHECK(active[4]==125&&checkpoint(n));auto j=df_journal_count(n);CHECK(!df_enable_automatic_bridge_spans(n)&&df_journal_count(n)==j&&snap(n)==active);
 CHECK(df_copy_dwarves(n,&d,1)==1);CHECK(axisY?d.y>=6:d.x<=1);
 // Material starvation first: no substitute kits may be manufactured by the planner.
 for(int t=0;t<12;++t)CHECK(!df_step(n,1)&&audit());int first=axisY?5:2;CHECK(status(first)==1);for(int u=2;u<=5;++u)if(u!=first)CHECK(status(u)==0);CHECK(checkpoint(n));
 for(int u=0;u<4;++u)CHECK(kit(axisY?7:0));
 std::set<int> kits;std::vector<DFItem> initialItems(df_copy_items(n,nullptr,0));CHECK(df_copy_items(n,initialItems.data(),int(initialItems.size()))==int(initialItems.size()));for(auto v:initialItems)if(v.type==4)kits.insert(v.id);CHECK(kits.size()==4);
 int completed=0;for(int t=0;t<600&&completed<4;++t){CHECK(!df_step(n,1)&&audit());int now=0,pending=0;for(int u=2;u<=5;++u){now+=status(u)==2;pending+=status(u)==1;}CHECK(pending<=1&&now>=completed);if(now!=completed){completed=now;std::cout<<"completed="<<now<<"\n";CHECK(checkpoint(n));}}
 CHECK(completed==4);std::set<int> used;for(int u=2;u<=5;++u){auto p=pt(u,0);int recipe=0,uid=0;int rc=df_get_construction_provenance(n,p.x,p.y,z,&recipe,&uid);std::cout<<"provenance "<<u<<" rc="<<rc<<" recipe="<<recipe<<" uid="<<uid<<"\n";CHECK(rc==2&&recipe==13&&kits.count(uid)&&used.insert(uid).second);}
 DFPoint path[32];DFRouteStats rs{};CHECK(df_plan_route(n,a,b,4096,path,32,&rs)==6);CHECK(checkpoint(n)&&audit());
 if(pier){
  int recipe=0,uid=0;CHECK(df_get_construction_provenance(n,3,0,z,&recipe,&uid)==2&&kits.count(uid));
  CHECK(df_copy_dwarves(n,&d,1)==1);CHECK(d.x!=3||d.y!=0||d.z!=z);
  CHECK(!df_designate_structural_stockpile(n,0,2,z)&&!df_designate_structural_stockpile(n,0,3,z));CHECK(!df_deconstruct_structural_construction(n,3,0,z)&&status(3)==0&&audit());
  bool found=false;std::vector<DFItem> salvage(df_copy_items(n,nullptr,0));CHECK(df_copy_items(n,salvage.data(),int(salvage.size()))==int(salvage.size()));for(auto v:salvage)if(v.id==uid&&v.type==4)found=true;CHECK(found);
  for(int t=0;t<350&&status(3)!=2;++t)CHECK(!df_step(n,1)&&audit());
  int rebuilt=0;int debugrc=df_get_construction_provenance(n,3,0,z,&recipe,&rebuilt);df_copy_dwarves(n,&d,1);std::cout<<"rebuild status="<<status(3)<<" rc="<<debugrc<<" uid="<<rebuilt<<" wanted="<<uid<<" worker="<<d.x<<","<<d.y<<","<<d.z<<"\n";std::vector<DFItem> debugItems(df_copy_items(n,nullptr,0));df_copy_items(n,debugItems.data(),int(debugItems.size()));for(auto v:debugItems)std::cout<<"item "<<v.id<<" state="<<v.state<<" at="<<v.x<<","<<v.y<<","<<v.z<<"\n";CHECK(status(3)==2&&df_get_construction_provenance(n,3,0,z,&recipe,&rebuilt)==2&&rebuilt==uid&&checkpoint(n));
  CHECK(!df_fluid_excavate(n,1,0,z-1)&&!df_fluid_excavate(n,6,0,z-1));for(int u=2;u<=5;++u)CHECK(status(u)==2);CHECK(checkpoint(n)&&audit());
  std::cout<<"physical column anchoring, original-kit reconstruction and loss of both banks PASS uid="<<uid<<"\n";
 }
 auto cp=snap(n);std::vector<DFCommand> journal(df_journal_count(n));CHECK(df_journal_copy(n,journal.data(),int(journal.size()))==int(journal.size()));int manual=0;for(auto cmd:journal)manual+=cmd.kind==85;CHECK(manual==(pier?1:0));DFStats st{};CHECK(!df_get_stats(n,&st));World r(df_replay(initial.data(),uint32_t(initial.size()),journal.data(),int(journal.size()),st.tick),df_destroy);CHECK(r&&snap(r.get())==cp);
 if(const char* prefix=std::getenv("FE_BRIDGE_FIXTURE")){auto write=[&](const std::string& suffix,const std::vector<uint8_t>& bytes){std::ofstream f(std::string(prefix)+suffix,std::ios::binary);f.write(reinterpret_cast<const char*>(bytes.data()),std::streamsize(bytes.size()));return bool(f);};std::vector<uint8_t> wire;auto put=[&](uint32_t v){for(int k=0;k<4;++k)wire.push_back(uint8_t(v>>(8*k)));};put(st.tick);put(uint32_t(journal.size()));for(auto cmd:journal){put(cmd.tick);put(uint32_t(cmd.kind));put(uint32_t(cmd.a));put(uint32_t(cmd.b));put(uint32_t(cmd.c));}CHECK(write(".initial",initial)&&write(".journal",wire)&&write(".expected",cp));}
 std::cout<<"maximum four-segment "<<(pier?"X-axis pier and reconstruction":axisY?"Y-axis far-bank":"X-axis near-bank")<<" autonomous construction, four original kit UIDs, checkpoint and replay PASS tick="<<st.tick<<'\n';return 0;
}
