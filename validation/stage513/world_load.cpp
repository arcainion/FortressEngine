#include <cstdlib>
#include <new>
static bool forbid_alloc=false;
static long fail_after=-1;
static size_t scalar_allocations=0;
void* operator new(std::size_t n){if(forbid_alloc||fail_after==0)throw std::bad_alloc();if(fail_after>0)--fail_after;if(void* p=std::malloc(n?n:1)){++scalar_allocations;return p;}throw std::bad_alloc();}
void operator delete(void* p) noexcept{std::free(p);}
void operator delete(void* p,std::size_t) noexcept{std::free(p);}
#ifndef FE_WORLD_LOAD_ENGINE
#define FE_WORLD_LOAD_ENGINE "../../src/engine.cpp"
#endif
#include FE_WORLD_LOAD_ENGINE
#include <iostream>
#include <chrono>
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
using fortress::load::SpanSnapshot;
static bool equal_load(const SpanSnapshot& a,const SpanSnapshot& b){
 if(std::tie(a.count,a.deckInput,a.reactions,a.deckUnresolved,a.input,a.foundation,a.unresolved)!=std::tie(b.count,b.deckInput,b.reactions,b.deckUnresolved,b.input,b.foundation,b.unresolved))return false;
 for(int i=0;i<a.count;++i){const auto& x=a.nodes[i];const auto& y=b.nodes[i];
  if(std::tie(x.tile,x.deck,x.anchor,x.load,x.reaction,x.leftShare,x.rightShare,x.left,x.right,x.footingTotal,x.footingCapacity,x.footingRating,x.deckRating)!=std::tie(y.tile,y.deck,y.anchor,y.load,y.reaction,y.leftShare,y.rightShare,y.left,y.right,y.footingTotal,y.footingCapacity,y.footingRating,y.deckRating))return false;}
 return true;
}
using fortress::load::WorldSnapshot;
static bool equal_world(const WorldSnapshot& a,const WorldSnapshot& b){
 if(a.selected.tile!=b.selected.tile||a.selected.excess!=b.selected.excess)return false;
 if(std::tie(a.input,a.foundation,a.unresolved,a.geologicalLateral,a.surfaceLateral,a.bridgeInput,a.bridgeReactions,a.bridgeUnresolved,a.groundedSolids,a.groundedSurfaces,a.overloaded)!=std::tie(b.input,b.foundation,b.unresolved,b.geologicalLateral,b.surfaceLateral,b.bridgeInput,b.bridgeReactions,b.bridgeUnresolved,b.groundedSolids,b.groundedSurfaces,b.overloaded)||a.cells.size()!=b.cells.size()||a.spans.size()!=b.spans.size())return false;
 for(size_t i=0;i<a.cells.size();++i){const auto& x=a.cells[i];const auto& y=b.cells[i];
  if(std::tie(x.self,x.worker,x.resource,x.incoming,x.rank,x.kind,x.recipe,x.planned,x.blocked)!=std::tie(y.self,y.worker,y.resource,y.incoming,y.rank,y.kind,y.recipe,y.planned,y.blocked))return false;}
 for(size_t i=0;i<a.spans.size();++i)if(!equal_load(a.spans[i],b.spans[i]))return false;
 return true;
}
static bool world_check(DFWorld* w,WorldSnapshot& out,bool faults=false){
 std::cout<<"WORLD_LOAD_QUERY_BEGIN tick="<<w->s.tick<<'\n';auto before=snap(w);int j=df_journal_count(w);if(w->inspect_world_loads(out)||out.input!=out.foundation+out.unresolved||out.bridgeInput!=out.bridgeReactions+out.bridgeUnresolved)return false;
 const auto reference=fortress::load::select_constructed_overload(out);
 if(out.selected.tile!=reference.tile||out.selected.excess!=reference.excess)return false;
 uint64_t source=0,worker=0,resource=0;for(auto& c:out.cells){source+=c.source();worker+=c.worker;resource+=c.resource;}
 uint64_t expected=0,workers=0;for(auto& d:w->dwarves)if(d.health)workers+=fortress::load::worker_weight;
 for(auto& v:w->items)if(v.state!=4&&v.tile>=0&&v.tile<int(w->tiles.size()))expected+=fortress::load::resource_weight(v.type,v.basaltUnits);
 if(source!=out.input||worker!=workers||resource!=expected||snap(w)!=before||df_journal_count(w)!=j)return false;
 World q(df_load(before.data(),uint32_t(before.size())),df_destroy);WorldSnapshot other;
 if(!q||q->inspect_world_loads(other)||!equal_world(out,other))return false;
 if(faults){int rejected=0;bool success=false;for(int k=0;k<32;++k){
   WorldSnapshot sentinel;sentinel.input=123;fail_after=k;int rc=w->inspect_world_loads(sentinel);fail_after=-1;
   if(rc){if(rc!=-3||sentinel.input!=123||!sentinel.cells.empty()||snap(w)!=before||df_journal_count(w)!=j)return false;++rejected;}
   else{if(!equal_world(out,sentinel))return false;success=true;break;}
  }if(!success||rejected<3)return false;std::cout<<"WORLD_LOAD_FAULTS rejected="<<rejected<<" output_unchanged=PASS checkpoint=PASS\n";
 }
 return true;
}
static bool inspect(DFWorld* w,int bank,SpanSnapshot& s){
 auto before=snap(w);int j=df_journal_count(w);
 forbid_alloc=true;bool ok=w->inspect_bridge_loads(bank,s);forbid_alloc=false;
 if(!ok||s.input!=s.foundation+s.unresolved||s.deckInput!=s.reactions+s.deckUnresolved||snap(w)!=before||df_journal_count(w)!=j)return false;
 World restored(df_load(before.data(),uint32_t(before.size())),df_destroy);SpanSnapshot r{};
 WorldSnapshot world;
 if(!restored||!restored->inspect_bridge_loads(bank,r)||!equal_load(s,r)||!world_check(w,world))return false;
 // The actual bridge fixture has one span, no external platform connections
 // and continuous vertical anchors. Compare the qualified reaction rule.
 if(world.spans.size()!=1)return false;const auto& global=world.spans[0];
 if(global.deckInput!=s.deckInput||global.reactions!=s.reactions||global.deckUnresolved!=s.deckUnresolved)return false;
 for(int i=0;i<s.count;++i)if(global.nodes[i].reaction!=s.nodes[i].reaction)return false;
 return true;
}
static int exhaustive(){
 using namespace fortress::load;
 unsigned cases=0;
 for(int count=3;count<=6;++count)
 for(unsigned deck=0;deck<(1u<<(count-2));++deck)
 for(unsigned anchors=0;anchors<(1u<<count);++anchors){
  SpanSnapshot s{};s.count=count;bool valid=true;
  for(int i=0;i<count;++i){auto& n=s.nodes[i];n.deck=i>0&&i<count-1&&(deck&(1u<<(i-1)));n.anchor=(anchors&(1u<<i))!=0;if(n.anchor&&i>0&&i<count-1&&!n.deck)valid=false;n.load=n.deck?uint64_t(15+i*7):0;}
  if(!valid)continue;distribute(s);CHECK(s.deckInput==s.reactions+s.deckUnresolved);
  for(int i=0;i<count;++i){const auto& n=s.nodes[i];CHECK(!n.reaction||n.anchor);
   if(n.deck){
    int l=-1,r=-1;if(n.anchor)l=i;else{
     for(int j=i-1;j>=0;--j){if(s.nodes[j].anchor){l=j;break;}if(!s.nodes[j].deck)break;}
     for(int j=i+1;j<count;++j){if(s.nodes[j].anchor){r=j;break;}if(!s.nodes[j].deck)break;}}
    CHECK(n.left==l&&n.right==r);
    if(l>=0&&r>=0)CHECK(n.rightShare==n.load*uint64_t(i-l)/uint64_t(r-l)&&n.leftShare+n.rightShare==n.load);
    else if(l>=0)CHECK(n.leftShare==n.load&&!n.rightShare);
    else if(r>=0)CHECK(n.rightShare==n.load&&!n.leftShare);
    else CHECK(!n.leftShare&&!n.rightShare);
   }
  }++cases;
 }
 CHECK(cases==480&&fraction(UINT64_MAX,4,5)==UINT64_MAX/5*4+(UINT64_MAX%5)*4/5);
 std::cout<<"SPAN_LOAD_EXHAUSTIVE cases="<<cases<<" conservation=PASS nearest_anchors=PASS remainder=PASS\n";return 0;
}
static int bridge_case(int argc,char** argv){
 CHECK(!exhaustive());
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
 const int bank=n->index(a.x,a.y,a.z);
 SpanSnapshot both{};CHECK(inspect(n,bank,both)&&both.count==6&&both.nodes[0].anchor&&both.nodes[5].anchor&&both.deckInput>=56&&both.reactions==both.deckInput&&!both.deckUnresolved);
 for(int i=1;i<5;++i)CHECK(both.nodes[i].deck&&both.nodes[i].load>=14);
 CHECK(both.nodes[2].anchor==pier);
 if(pier)CHECK(both.nodes[2].reaction>=both.nodes[2].load);
 else CHECK(both.nodes[0].reaction>0&&both.nodes[5].reaction>0);
 std::cout<<"SPAN_LOAD_BUILT axis="<<(axisY?"Y":"X")<<" pier="<<pier<<" input="<<both.deckInput<<" left="<<both.nodes[0].reaction<<" middle="<<both.nodes[2].reaction<<" right="<<both.nodes[5].reaction<<" conservation=PASS allocation_free=PASS checkpoint=PASS journal_silent=PASS\n";
 if(!pier&&!axisY){
  // Actual carried tool crosses the deck; no private movement.
  CHECK(!df_designate_structural_stockpile(n,6,2,z)&&!df_supply_structural_item(n,7,0,0,z));bool carried=false;DFItem it{};
  for(int t=0;t<300;++t){CHECK(!df_step(n,1)&&audit()&&df_copy_items(n,&it,1)==1);
   if(it.state==2&&it.y==0&&it.z==z&&it.x>=2&&it.x<=5){SpanSnapshot live{};CHECK(inspect(n,bank,live)&&live.nodes[it.x-1].load>=43);carried=true;}
   if(it.state==3)break;
  }
  CHECK(carried&&it.state==3&&it.x==6&&it.y==2);std::cout<<"SPAN_LOAD_CARGO physical_worker_and_tool=PASS\n";
  CHECK(!df_fluid_excavate(n,1,0,z-1));SpanSnapshot one{};CHECK(inspect(n,bank,one)&&!one.nodes[0].anchor&&one.nodes[5].anchor&&one.nodes[5].reaction==one.deckInput&&one.deckInput>=56);
  CHECK(!df_fluid_excavate(n,6,0,z-1));SpanSnapshot none{};CHECK(inspect(n,bank,none)&&!none.nodes[0].anchor&&!none.nodes[5].anchor&&!none.reactions&&!none.deckInput);
  std::cout<<"SPAN_LOAD_BANK_LOSS single="<<one.deckInput<<" both_destroyed=PASS conservation=PASS\n";
 }
 if(pier){
  int recipe=0,uid=0;CHECK(df_get_construction_provenance(n,3,0,z,&recipe,&uid)==2&&kits.count(uid));
  CHECK(df_copy_dwarves(n,&d,1)==1);CHECK(d.x!=3||d.y!=0||d.z!=z);
  CHECK(!df_designate_structural_stockpile(n,0,2,z)&&!df_designate_structural_stockpile(n,0,3,z));CHECK(!df_deconstruct_structural_construction(n,3,0,z)&&status(3)==0&&audit());
  SpanSnapshot gap{};CHECK(inspect(n,bank,gap)&&!gap.nodes[2].deck&&!gap.nodes[2].anchor&&gap.nodes[1].right==-1&&gap.nodes[3].left==-1);std::cout<<"SPAN_LOAD_GAP disconnected_paths=PASS\n";
  bool found=false;std::vector<DFItem> salvage(df_copy_items(n,nullptr,0));CHECK(df_copy_items(n,salvage.data(),int(salvage.size()))==int(salvage.size()));for(auto v:salvage)if(v.id==uid&&v.type==4)found=true;CHECK(found);
  for(int t=0;t<350&&status(3)!=2;++t)CHECK(!df_step(n,1)&&audit());
  int rebuilt=0;int debugrc=df_get_construction_provenance(n,3,0,z,&recipe,&rebuilt);df_copy_dwarves(n,&d,1);std::cout<<"rebuild status="<<status(3)<<" rc="<<debugrc<<" uid="<<rebuilt<<" wanted="<<uid<<" worker="<<d.x<<","<<d.y<<","<<d.z<<"\n";std::vector<DFItem> debugItems(df_copy_items(n,nullptr,0));df_copy_items(n,debugItems.data(),int(debugItems.size()));for(auto v:debugItems)std::cout<<"item "<<v.id<<" state="<<v.state<<" at="<<v.x<<","<<v.y<<","<<v.z<<"\n";CHECK(status(3)==2&&df_get_construction_provenance(n,3,0,z,&recipe,&rebuilt)==2&&rebuilt==uid&&checkpoint(n));
  CHECK(!df_fluid_excavate(n,1,0,z-1)&&!df_fluid_excavate(n,6,0,z-1));for(int u=2;u<=5;++u)CHECK(status(u)==2);CHECK(checkpoint(n)&&audit());
  SpanSnapshot only{};CHECK(inspect(n,bank,only)&&!only.nodes[0].anchor&&!only.nodes[5].anchor&&only.nodes[2].anchor&&only.nodes[2].reaction==only.deckInput&&only.deckInput>=56);std::cout<<"SPAN_LOAD_PIER_ONLY reaction="<<only.deckInput<<" conservation=PASS\n";
  std::cout<<"physical column anchoring, original-kit reconstruction and loss of both banks PASS uid="<<uid<<"\n";
 }
 auto cp=snap(n);std::vector<DFCommand> journal(df_journal_count(n));CHECK(df_journal_copy(n,journal.data(),int(journal.size()))==int(journal.size()));int manual=0;for(auto cmd:journal)manual+=cmd.kind==85;CHECK(manual==(pier?1:0));DFStats st{};CHECK(!df_get_stats(n,&st));World r(df_replay(initial.data(),uint32_t(initial.size()),journal.data(),int(journal.size()),st.tick),df_destroy);CHECK(r&&snap(r.get())==cp);SpanSnapshot finalLoad{},replayedLoad{};CHECK(inspect(n,bank,finalLoad)&&r->inspect_bridge_loads(bank,replayedLoad)&&equal_load(finalLoad,replayedLoad));WorldSnapshot finalWorld,replayWorld;CHECK(world_check(n,finalWorld,true)&&r->inspect_world_loads(replayWorld)==0&&equal_world(finalWorld,replayWorld));std::cout<<"WORLD_LOAD_BRIDGE input="<<finalWorld.input<<" foundation="<<finalWorld.foundation<<" unresolved="<<finalWorld.unresolved<<" spans="<<finalWorld.spans.size()<<" replay=PASS\n";std::cout<<"SPAN_LOAD_REPLAY exact=PASS\n";
 if(const char* prefix=std::getenv("FE_BRIDGE_FIXTURE")){auto write=[&](const std::string& suffix,const std::vector<uint8_t>& bytes){std::ofstream f(std::string(prefix)+suffix,std::ios::binary);f.write(reinterpret_cast<const char*>(bytes.data()),std::streamsize(bytes.size()));return bool(f);};std::vector<uint8_t> wire;auto put=[&](uint32_t v){for(int k=0;k<4;++k)wire.push_back(uint8_t(v>>(8*k)));};put(st.tick);put(uint32_t(journal.size()));for(auto cmd:journal){put(cmd.tick);put(uint32_t(cmd.kind));put(uint32_t(cmd.a));put(uint32_t(cmd.b));put(uint32_t(cmd.c));}CHECK(write(".initial",initial)&&write(".journal",wire)&&write(".expected",cp));}
 std::cout<<"PASS horizontal bridge load inspection\n";std::cout<<"maximum four-segment "<<(pier?"X-axis pier and reconstruction":axisY?"Y-axis far-bank":"X-axis near-bank")<<" autonomous construction, four original kit UIDs, checkpoint and replay PASS tick="<<st.tick<<'\n';return 0;
}

static int graph_case(bool wet){
 DFConfig c{8,8,8,1,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();auto initial=snap(n);CHECK(!df_journal_begin(n));int z=n->dwarves[0].z;CHECK(!df_set_stairs(n,0,0,z)&&!df_set_stairs(n,0,0,z+1));
 CHECK(!df_enable_populated_structural(n)&&!df_enable_incremental_structural(n)&&!df_enable_structural_evacuation(n)&&!df_enable_structural_hauling(n)&&!df_enable_structural_nutrition(n)&&!df_enable_destructible_stockpiles(n)&&!df_enable_dynamic_construction_staging(n)&&!df_enable_resilient_logistics(n)&&!df_enable_logistics_audit(n)&&!df_enable_surface_navigation(n)&&!df_enable_surface_gravity(n)&&!df_enable_foundation_support(n)&&!df_enable_support_graph(n));
 if(wet)CHECK(!df_enable_unrestricted_hydrology(n));CHECK(!df_place_wall(n,1,0,z));CHECK(!df_place_wall(n,2,1,z));CHECK(!df_place_wall(n,3,1,z));
 CHECK(!df_designate_structural_infrastructure(n,2,0,z,2,4));CHECK(!df_supply_structural_item(n,4,0,1,z));
 for(int t=0;t<200&&n->items[0].state!=4;++t){CHECK(!df_step(n,1));CHECK(!df_audit_logistics(n));}CHECK(n->items[0].state==4);
 // Horizontal solid dependency retains connectivity after direct support is removed.
 CHECK(!df_fluid_excavate(n,2,0,z-1));CHECK(df_get_foundation_support(n,2,0,z)==1);CHECK(!n->destroyedColumns.count(n->index(2,0,z)));
 CHECK(!df_designate_structural_infrastructure(n,2,0,z+1,1,2));CHECK(!df_supply_structural_item(n,4,0,1,z));
 for(int t=0;t<200&&n->items[1].state!=4;++t){CHECK(!df_step(n,1));CHECK(!df_audit_logistics(n));}CHECK(n->items[1].state==4);
 // Adjacent platform can use the completed platform as its sole anchor.
 CHECK(!df_designate_structural_infrastructure(n,3,0,z+1,4,2));CHECK(!df_supply_structural_item(n,4,0,1,z));
 for(int t=0;t<200&&n->items[2].state!=4;++t){CHECK(!df_step(n,1));CHECK(!df_audit_logistics(n));}CHECK(n->items[2].state==4);
 WorldSnapshot beforeLoads;CHECK(world_check(n,beforeLoads,true));int column=n->index(2,0,z),platform=n->index(2,0,z+1),peer=n->index(3,0,z+1);CHECK(beforeLoads.cells[column].kind==fortress::load::Column&&beforeLoads.cells[column].rank>=0&&!n->solid(column-c.width*c.height));CHECK(beforeLoads.cells[platform].rank==0&&beforeLoads.cells[peer].rank==1&&beforeLoads.cells[platform].incoming>=14&&beforeLoads.cells[column].incoming>=28&&beforeLoads.surfaceLateral>=14&&beforeLoads.geologicalLateral>=42);std::cout<<"WORLD_LOAD_PLATFORM input="<<beforeLoads.input<<" foundation="<<beforeLoads.foundation<<" unresolved="<<beforeLoads.unresolved<<" geological="<<beforeLoads.geologicalLateral<<" surface="<<beforeLoads.surfaceLateral<<" lateral_column=PASS connected_platform=PASS\n";
 auto cp=snap(n);World loaded(df_load(cp.data(),cp.size()),df_destroy);CHECK(loaded&&snap(loaded.get())==cp&&loaded->graphSupport);
 if(wet){for(int i=0;i<7;++i)CHECK(!df_add_water(n,4,0,z));}CHECK(!df_fluid_excavate(n,2,0,z));int k=0;CHECK(df_get_structural_infrastructure(n,2,0,z,&k)==3&&k==4);CHECK(n->destroyedColumns.count(n->index(2,0,z)));CHECK(n->destroyedSurfaces.count(n->index(2,0,z+1))&&n->destroyedSurfaces.count(n->index(3,0,z+1)));CHECK(!df_audit_logistics(n));WorldSnapshot afterLoads;CHECK(world_check(n,afterLoads)&&afterLoads.cells[platform].kind==fortress::load::Empty&&afterLoads.cells[peer].kind==fortress::load::Empty);std::cout<<"WORLD_LOAD_PLATFORM_LOSS destroyed=PASS conservation=PASS\n";
 if(wet){CHECK(!df_step(n,1));uint64_t water=0;for(size_t i=0;i<n->tiles.size();++i){CHECK(!n->solid(i)||!n->tiles[i].water);water+=n->tiles[i].water;}CHECK(water==7&&n->fluidVolume==7);}cp=snap(n);auto bad=cp;for(int i=0;i<4;++i)bad[16+i]=255;auto sum=checksum(bad.data(),bad.size()-4);for(int i=0;i<4;++i)bad[bad.size()-4+i]=uint8_t(sum>>(8*i));CHECK(!df_load(bad.data(),bad.size()));World loaded2(df_load(cp.data(),cp.size()),df_destroy);CHECK(loaded2&&snap(loaded2.get())==cp);std::vector<DFCommand> j(df_journal_count(n));CHECK(df_journal_copy(n,j.data(),j.size())==int(j.size()));World replay(df_replay(initial.data(),initial.size(),j.data(),j.size(),n->s.tick),df_destroy);CHECK(replay&&snap(replay.get())==cp);WorldSnapshot last,replayed;CHECK(world_check(n,last)&&!replay->inspect_world_loads(replayed)&&equal_world(last,replayed));std::cout<<(wet?"wet ":"dry ")<<"horizontal dependency, column provenance, cascading platforms, checkpoint/replay PASS ticks="<<n->s.tick<<'\n';return 0;
}

// Prepared diagnostic topology: two decks at different heights share a
// geological footing. This intentionally is not a public construction replay.
static int stacked_shared_footing(){
 using namespace fortress::load;
 DFConfig cfg{8,8,8,0,42};DFWorld w(cfg);
 w.structuralEnabled=true;w.graphSupport=true;
 for(size_t i=0;i<w.tiles.size();++i){auto& t=w.tiles[i];t.material=0;t.hardness=0;t.ore=0;}
 auto stone=[&](int x,int y,int z){auto& t=w.tiles[w.index(x,y,z)];t.material=1;t.hardness=5;};
 stone(1,2,0);stone(1,2,1);
 for(int z=1;z<=3;++z)stone(1,1,z);
 auto span=[&](int y,int z){
  int a=w.index(1,y,z),d=w.index(2,y,z),b=w.index(3,y,z);
  w.bridgePlans.emplace(a,b);w.constructionTargets.emplace(a,d);
  w.structuralWorkshops.emplace(a,DFWorld::StructuralWorkshop{13});
 };
 span(2,2);span(1,4);CHECK(w.bridge_plan_geometry_valid());
 WorldSnapshot s;CHECK(!w.inspect_world_loads(s));
 CHECK(s.input==98&&s.foundation==98&&s.unresolved==0);
 CHECK(s.spans.size()==2&&s.bridgeInput==28&&s.bridgeReactions==28&&!s.bridgeUnresolved);
 const int shared=w.index(1,2,1),root=w.index(1,2,0);
 CHECK(s.cells[shared].incoming==70&&s.cells[shared].total()==84&&s.cells[root].total()==98);
 CHECK(s.spans[0].nodes[0].footingTotal==84&&s.spans[1].nodes[0].footingTotal==28);
 CHECK(s.cells[shared].rating()==HighlyLoaded&&s.cells[root].rating()==HighlyLoaded);
 for(const auto& b:s.spans)CHECK(b.count==3&&b.nodes[0].anchor&&!b.nodes[2].anchor&&b.nodes[0].reaction==14);
 auto& gap=w.tiles[w.index(1,1,2)];gap.material=0;gap.hardness=0;
 WorldSnapshot lost;CHECK(!w.inspect_world_loads(lost));
 CHECK(lost.input==84&&lost.foundation==56&&lost.unresolved==28);
 CHECK(lost.bridgeInput==28&&lost.bridgeReactions==14&&lost.bridgeUnresolved==14);
 CHECK(lost.spans[0].nodes[0].anchor&&!lost.spans[1].nodes[0].anchor);
 std::cout<<"WORLD_LOAD_STACKED prepared_shared_footing=PASS reaction=28 foundation=98 support_loss=PASS unresolved=28\n";
 return 0;
}
// Public-generated populated worlds, including partial chunks and maximum
// supported dimensions. Independent terrain/source oracle; no synthetic decks.
static int world_scale(){
 using namespace fortress::load;
 const DFConfig configs[]={{19,17,21,31,42},{128,128,32,250,42},{256,256,64,1000,42}};
 for(const auto& cfg:configs){
  World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();
  CHECK(!df_enable_populated_structural(n));
  auto before=snap(n);CHECK(!before.empty());int journal=df_journal_count(n);
  uint64_t expected=uint64_t(cfg.dwarves)*8,solids=0;
  const auto& tiles=static_cast<const DFWorld&>(*n).tiles;
  for(size_t i=0;i<tiles.size();++i){auto m=tiles[i].material;expected+=m==1?14:m==2?7:0;solids+=m==1||m==2;}
  WorldSnapshot s;
  auto start=std::chrono::steady_clock::now();CHECK(!n->inspect_world_loads(s));
  auto ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
  CHECK(s.cells.size()==tiles.size()&&s.input==expected&&s.foundation==expected&&!s.unresolved&&s.groundedSolids==solids);
  CHECK(s.spans.empty()&&!s.bridgeInput&&!s.groundedSurfaces);
  uint64_t sources=0,workers=0;
  const int plane=cfg.width*cfg.height;
  for(size_t i=0;i<s.cells.size();++i){
   const auto& a=s.cells[i];auto m=tiles[i].material;
   CHECK(a.kind==(m==1?Stone:m==2?Soil:Empty));
   CHECK(a.rank==(m?int(i/plane):-1));sources+=a.source();workers+=a.worker;
  }
  CHECK(sources==expected&&workers==uint64_t(cfg.dwarves)*8);
  for(int k=0;k<2;++k){
   WorldSnapshot sentinel;sentinel.input=123;sentinel.cells.resize(1);sentinel.cells[0].self=456;
   fail_after=k;int rc=n->inspect_world_loads(sentinel);fail_after=-1;
   CHECK(rc==-3&&sentinel.input==123&&sentinel.cells.size()==1&&sentinel.cells[0].self==456);
  }
  WorldSnapshot retry;CHECK(!n->inspect_world_loads(retry)&&equal_world(s,retry));
  CHECK(snap(n)==before&&df_journal_count(n)==journal);
  std::cout<<"WORLD_LOAD_SCALE cells="<<tiles.size()<<" workers="<<cfg.dwarves<<" solids="<<solids<<" input="<<expected<<" query_ms="<<ms<<" output_bytes="<<s.cells.capacity()*sizeof(WorldNode)<<" geology_bound_bytes="<<solids*sizeof(int)<<" oracle=PASS fault_retry=PASS checkpoint=PASS\n";
 }
 return 0;
}
static int multi(){
 // A retained fortress has two actual span plans and physical resource
 // identities. Compare whole-world source terms against the old per-column
 // vertical oracle (each column visited once), never per-span totals.
 std::ifstream f("validation/stage423/fixtures/fair_exchange.initial",std::ios::binary);
 std::vector<uint8_t> cp((std::istreambuf_iterator<char>(f)),{});World w(df_load(cp.data(),uint32_t(cp.size())),df_destroy);CHECK(w&&w->bridgePlans.size()>=2&&snap(w.get())==cp);
 WorldSnapshot s;CHECK(world_check(w.get(),s,true));
 uint64_t oracle=0;for(int y=0;y<w->c.height;++y)for(int x=0;x<w->c.width;++x){fortress::load::ColumnSnapshot c;CHECK(w->inspect_vertical_loads(x,y,c));oracle+=c.input;}
 CHECK(s.input==oracle&&s.spans.size()==w->bridgePlans.size());
 std::cout<<"WORLD_LOAD_MULTI spans="<<s.spans.size()<<" input="<<s.input<<" foundation="<<s.foundation<<" unresolved="<<s.unresolved<<" independent_source_oracle=PASS\n";CHECK(!stacked_shared_footing());CHECK(!world_scale());return 0;
}
int main(int argc,char** argv){
 std::cout<<std::unitbuf;std::cerr<<std::unitbuf;std::cout<<"WORLD_LOAD_BEGIN"<<'\n';
 std::string mode=argc>1?argv[1]:"normal";int rc=mode=="graph"?graph_case(false):mode=="wet"?graph_case(true):mode=="multi"?multi():bridge_case(argc,argv);
 if(!rc)std::cout<<"PASS generalized world load graph\n";return rc;
}
