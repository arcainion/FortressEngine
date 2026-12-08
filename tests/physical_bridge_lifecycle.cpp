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
 bool reserve=argc>1&&std::string(argv[1])=="reserve";
 bool spare=reserve||(argc>1&&std::string(argv[1])=="spare");
 bool damage=argc>1&&std::string(argv[1])=="damage";
 bool concurrent=damage||(argc>1&&std::string(argv[1])=="concurrent");
 DFConfig c{8,8,8,concurrent?2:1,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();auto initial=snap(n);CHECK(!df_journal_begin(n)&&modes(n));
 DFDwarf d{};std::vector<DFDwarf> workers(concurrent?2:1);CHECK(df_copy_dwarves(n,workers.data(),int(workers.size()))==int(workers.size()));int z=workers[0].z;
 auto status=[&](int x,int y){int k=0;int rc=df_get_structural_infrastructure(n,x,y,z,&k);return k==3?rc:0;};
 auto state=[&](int y){int i=-1;return df_get_bridge_span_intent(n,2,y,z,&i)==1?i:-1;};
 auto count=[&](int y,int st){int sum=0;for(int x=2;x<=5;++x)sum+=status(x,y)==st;return sum;};
 auto advance=[&](int t){for(int i=0;i<t;++i)if(df_step(n,1)||df_audit_logistics(n)||count(0,1)>1||count(3,1)>1)return false;return true;};
 for(int y=0;y<8;++y)for(int x=2;x<=5;++x)CHECK(!df_fluid_excavate(n,x,y,z-1));
 CHECK(!df_enable_automatic_bridge_spans(n));CHECK(!df_designate_bridge_span(n,1,0,6,0,z)&&!df_designate_bridge_span(n,1,3,6,3,z));
 CHECK(state(0)==0&&state(3)==0);auto cp=snap(n);CHECK(df_set_bridge_span_intent(n,2,0,z,3)==-1&&df_set_bridge_span_intent(n,0,0,z,1)==-2&&snap(n)==cp);
 CHECK(advance(12)&&count(0,1)==1&&count(3,1)==1&&checkpoint(n));
 if(!concurrent){
  auto pending=snap(n);CHECK(df_set_bridge_span_intent(n,2,0,z,2)==-2&&snap(n)==pending);
  CHECK(!df_set_bridge_span_intent(n,2,0,z,1)&&state(0)==1&&state(3)==0&&snap(n)[4]==126&&checkpoint(n));
  auto paused=snap(n);auto j=df_journal_count(n);CHECK(!df_set_bridge_span_intent(n,5,0,z,1)&&snap(n)==paused&&df_journal_count(n)==j);
 }
 for(int i=0;i<8;++i)CHECK(!df_supply_structural_item(n,4,0,1,z));
 std::set<int> kits;std::vector<DFItem> items(df_copy_items(n,nullptr,0));CHECK(df_copy_items(n,items.data(),int(items.size()))==int(items.size()));for(auto v:items)if(v.type==4)kits.insert(v.id);CHECK(kits.size()==8);
 int tick=0;for(;tick<1500;++tick){CHECK(advance(1));if(count(3,2)==4&&count(0,2)==(concurrent?4:1))break;}
 std::cout<<"first phase ticks="<<tick<<" left="<<count(0,2)<<" right="<<count(3,2)<<"\n";
 CHECK(count(3,2)==4&&count(0,2)==(concurrent?4:1)&&checkpoint(n));
 if(!concurrent){
  CHECK(advance(50)&&count(0,2)==1&&count(0,1)==0&&state(0)==1);
  CHECK(!df_set_bridge_span_intent(n,2,0,z,2)&&state(0)==2&&checkpoint(n));
  // Retired intent blocks explicit and automatic new work, but keeps existing geometry.
  CHECK(df_designate_structural_infrastructure(n,3,0,z,1,3)==-2);
  CHECK(advance(50)&&count(0,2)==1&&state(0)==2);
  CHECK(!df_set_bridge_span_intent(n,5,0,z,0)&&state(0)==0&&snap(n)[4]==125&&checkpoint(n));
  for(int i=0;i<800&&count(0,2)<4;++i)CHECK(advance(1));
  CHECK(count(0,2)==4&&checkpoint(n));
  // Retire a completed span, then remove a deck segment. The physical salvage
  // must not be reconsumed by the retired span until explicitly reactivated.
  CHECK(!df_set_bridge_span_intent(n,2,3,z,2)&&state(3)==2&&checkpoint(n));
  CHECK(df_copy_dwarves(n,&d,1)==1);int x=3;if(d.x==x&&d.y==3&&d.z==z)x=4;
  int r=0,uid=0;CHECK(df_get_construction_provenance(n,x,3,z,&r,&uid)==2&&kits.count(uid));
  CHECK(!df_designate_structural_stockpile(n,0,5,z)&&!df_designate_structural_stockpile(n,0,6,z));
  if(spare){
   auto before=snap(n);if(const char* dest=std::getenv("FE_SALVAGE_INPUT")){std::ofstream f(dest,std::ios::binary);f.write(reinterpret_cast<const char*>(before.data()),std::streamsize(before.size()));CHECK(bool(f));}World legacy(df_load(before.data(),uint32_t(before.size())),df_destroy);CHECK(legacy);
   CHECK(!df_deconstruct_structural_construction(legacy.get(),x,3,z));int lr=0,lu=0;CHECK(df_get_construction_provenance(legacy.get(),x,3,z,&lr,&lu)==0);
   CHECK(!df_salvage_bridge_segment(n,x,3,z));int sr=0,su=0;CHECK(df_get_construction_provenance(n,x,3,z,&sr,&su)==3&&sr==13&&su==uid);
   auto salvaged=snap(n);World abandoned(df_load(salvaged.data(),uint32_t(salvaged.size())),df_destroy);CHECK(abandoned&&!df_abandon_structural_construction(abandoned.get(),x,3,z));CHECK(df_get_construction_provenance(abandoned.get(),x,3,z,&sr,&su)==0&&checkpoint(abandoned.get()));
   auto jc=df_journal_count(n);CHECK(df_salvage_bridge_segment(n,x,3,z)==-2&&snap(n)==salvaged&&df_journal_count(n)==jc);
   std::cout<<"explicit salvage preserves provenance; legacy deconstruction and explicit abandonment remove it PASS\n";
  }else CHECK(!df_deconstruct_structural_construction(n,x,3,z));
  CHECK(count(3,2)==3&&checkpoint(n));
  CHECK(advance(60)&&count(3,2)==3&&count(3,1)==0&&state(3)==2);
  // Salvage is physically below the missing deck. Add an actual access route.
  std::vector<DFItem> fallen(df_copy_items(n,nullptr,0));df_copy_items(n,fallen.data(),int(fallen.size()));bool lower=false;for(auto v:fallen)if(v.id==uid&&v.z<z)lower=true;CHECK(lower);
  CHECK(!df_fluid_excavate(n,1,4,z-1)&&!df_set_stairs(n,1,4,z-1)&&!df_set_stairs(n,1,4,z));
  if(reserve){
   // No other loose masonry exists. A competing wall is reachable from the
   // same worker and must not consume the retired span's original kit.
   CHECK(!df_designate_structural_wall(n,1,7,z,1));
   CHECK(advance(100)&&checkpoint(n));
   int wr=0,wu=0;CHECK(df_get_construction_provenance(n,1,7,z,&wr,&wu)!=2);
   std::vector<DFItem> protectedItems(df_copy_items(n,nullptr,0));df_copy_items(n,protectedItems.data(),int(protectedItems.size()));
   bool live=false;for(auto v:protectedItems)if(v.id==uid&&v.state!=4)live=true;CHECK(live);
   // Explicit abandonment removes the derived claim, making the same kit
   // available to the competing wall without supplying any new material.
   auto held=snap(n);World abandoned(df_load(held.data(),uint32_t(held.size())),df_destroy);CHECK(abandoned);
   CHECK(!df_abandon_structural_construction(abandoned.get(),x,3,z));int ar=0,au=0;
   for(int i=0;i<300&&df_get_construction_provenance(abandoned.get(),1,7,z,&ar,&au)!=2;++i)CHECK(!df_step(abandoned.get(),1)&&!df_audit_logistics(abandoned.get()));
   CHECK(df_get_construction_provenance(abandoned.get(),1,7,z,&ar,&au)==2&&au==uid&&checkpoint(abandoned.get()));
   std::cout<<"abandonment releases original-kit claim PASS\n";
   CHECK(!df_supply_structural_item(n,4,0,0,z));
   for(int i=0;i<300&&df_get_construction_provenance(n,1,7,z,&wr,&wu)!=2;++i)CHECK(advance(1));
   CHECK(df_get_construction_provenance(n,1,7,z,&wr,&wu)==2&&wu==9&&wr==7);
   std::cout<<"competing wall waits for unprotected kit, consumes UID "<<wu<<"; protected bridge UID "<<uid<<" remains live\n";
  }else if(spare)CHECK(!df_supply_structural_item(n,4,0,0,z));
  CHECK(!df_set_bridge_span_intent(n,2,3,z,0));
  for(int i=0;i<600&&count(3,2)<4;++i)CHECK(advance(1));
  int rebuilt=0;int rc=df_get_construction_provenance(n,x,3,z,&r,&rebuilt);std::cout<<"rebuilt="<<rebuilt<<" wanted="<<uid<<" count="<<count(3,2)<<" pending="<<count(3,1)<<" status="<<rc<<"\n";std::vector<DFItem> diag(df_copy_items(n,nullptr,0));df_copy_items(n,diag.data(),int(diag.size()));for(auto v:diag)std::cout<<"item "<<v.id<<" state="<<v.state<<" at="<<v.x<<","<<v.y<<","<<v.z<<"\n";CHECK(count(3,2)==4&&rc==2&&rebuilt==uid&&checkpoint(n));
  std::cout<<"retired deck removal, original-kit recovery and reactivation PASS uid="<<uid<<"\n";
 }
 std::set<int> used;for(int y:{0,3})for(int x=2;x<=5;++x){int r=0,uid=0;CHECK(df_get_construction_provenance(n,x,y,z,&r,&uid)==2&&r==13&&kits.count(uid)&&used.insert(uid).second);}CHECK(used==kits);if(spare&&!reserve){std::vector<DFItem> left(df_copy_items(n,nullptr,0));df_copy_items(n,left.data(),int(left.size()));bool unused=false;for(auto v:left)if(v.type==4&&!kits.count(v.id)&&v.state!=4)unused=true;CHECK(unused);std::cout<<"competing spare kit remains unconsumed PASS\n";}
 if(damage){
  CHECK(!df_set_bridge_span_intent(n,2,0,z,2)&&state(0)==2);
  CHECK(!df_fluid_excavate(n,1,0,z-1)&&!df_fluid_excavate(n,6,0,z-1));
  CHECK(advance(40)&&count(0,3)==4&&count(0,1)==0&&count(3,2)==4&&state(0)==2&&checkpoint(n));
  // General reconstruction and explicit recipe requeue must respect retirement.
  for(int x=1;x<=5;++x)CHECK(df_queue_structural_recipe(n,x,0,z,1)==-2);
  CHECK(advance(40)&&count(0,3)==4&&count(0,1)==0&&checkpoint(n));
  CHECK(!df_set_bridge_span_intent(n,2,0,z,0)&&state(0)==0&&checkpoint(n));
  CHECK(advance(40)&&count(0,3)==4&&count(0,1)==0&&checkpoint(n));
  std::cout<<"retired damaged span suppresses repair, independent span remains live, active unsupported span safely waits for bank restoration\n";
 }
 auto final=snap(n);std::vector<DFCommand> journal(df_journal_count(n));CHECK(df_journal_copy(n,journal.data(),int(journal.size()))==int(journal.size()));DFStats st{};CHECK(!df_get_stats(n,&st));World replay(df_replay(initial.data(),uint32_t(initial.size()),journal.data(),int(journal.size()),st.tick),df_destroy);CHECK(replay&&snap(replay.get())==final&&checkpoint(n));
 if(const char* prefix=std::getenv("FE_BRIDGE_FIXTURE")){auto write=[&](const std::string& suffix,const std::vector<uint8_t>& bytes){std::ofstream f(std::string(prefix)+suffix,std::ios::binary);f.write(reinterpret_cast<const char*>(bytes.data()),std::streamsize(bytes.size()));return bool(f);};std::vector<uint8_t> wire;auto put=[&](uint32_t v){for(int k=0;k<4;++k)wire.push_back(uint8_t(v>>(8*k)));};put(st.tick);put(uint32_t(journal.size()));for(auto cmd:journal){put(cmd.tick);put(uint32_t(cmd.kind));put(uint32_t(cmd.a));put(uint32_t(cmd.b));put(uint32_t(cmd.c));}CHECK(write(".initial",initial)&&write(".journal",wire)&&write(".expected",final));}
 std::cout<<(concurrent?"two-worker two-span competing logistics":"pause/drain/retire/reactivate lifecycle")<<" eight unique original kits, audit, restore and replay PASS tick="<<st.tick<<"\n";return 0;
}
