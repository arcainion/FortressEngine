// Stage514 builds a test-only engine with the exact pinned v5.3 query.
#define FE_WORLD_LOAD_ENGINE "../stage514/generated_engine.cpp"
#define main stage513_main
#include "../stage513/world_load.cpp"
#undef main
using namespace fortress::load;

static bool exact_reference(DFWorld* w,WorldSnapshot& current){
 WorldSnapshot reference;
 return !w->inspect_world_loads(current)&&!w->inspect_world_loads_reference(reference)&&equal_world(current,reference);
}
static int policy(){
 WorldSnapshot s;s.cells.resize(8);
 for(auto& n:s.cells){n.kind=Surface;n.rank=0;}
 s.cells[0].kind=Stone;s.cells[0].incoming=1000;
 s.cells[1].rank=-1;s.cells[1].incoming=1000;
 s.cells[2].blocked=true;s.cells[2].incoming=1000;
 s.cells[3].kind=Column;s.cells[3].incoming=170;
 s.cells[4].kind=Wall;s.cells[4].incoming=100;
 s.cells[5].incoming=70;
 s.cells[6].incoming=80;s.cells[7].incoming=80;
 auto selected=select_constructed_overload(s);CHECK(selected.tile==6&&selected.excess==20);
 s.cells[6].rank=-1;CHECK(select_constructed_overload(s).tile==7);
 s.cells[7].blocked=true;CHECK(select_constructed_overload(s).tile==3);
 s.cells[3].incoming=s.cells[4].incoming=s.cells[5].incoming=0;
 CHECK(select_constructed_overload(s).tile==-1);
 return 0;
}
// All terrain edits, construction, supply and worker motion use public commands.
// Primitive stairs are explicit access aids; both upper columns and both decks
// must be built autonomously with their four original physical kit IDs.
static int public_stacked(){
 CHECK(!policy());DFConfig cfg{8,8,8,1,42};World w(df_create(&cfg),df_destroy);
 CHECK(w);auto n=w.get();auto initial=snap(n);CHECK(!df_journal_begin(n)&&modes(n)&&!df_enable_automatic_bridge_spans(n));
 const int z=n->dwarves[0].z;
 auto status=[&](int x,int y,int zz,int kind){int k=0;int rc=df_get_structural_infrastructure(n,x,y,zz,&k);return k==kind?rc:0;};
 auto step_until=[&](int x,int y,int zz,int kind){
  for(int t=0;t<350&&status(x,y,zz,kind)!=2;++t)if(df_step(n,1)||df_audit_logistics(n))return false;
  return status(x,y,zz,kind)==2;
 };
 auto supply=[&](){
  if(df_copy_items(n,nullptr,0)!=0||df_supply_structural_item(n,4,0,0,z))return -1;
  DFItem item{};if(df_copy_items(n,&item,1)!=1||item.type!=4)return -1;return item.id;
 };
 auto provenance=[&](int x,int y,int zz,int recipe,int expected){
  int r=0,id=0;return df_get_construction_provenance(n,x,y,zz,&r,&id)==2&&r==recipe&&id==expected;
 };
 std::set<int> ids;
 for(int x:{1,3}){
  CHECK(!df_designate_structural_infrastructure(n,x,1,z,4,4));
  int uid=supply();CHECK(uid>0&&ids.insert(uid).second);
  CHECK(step_until(x,1,z,4)&&provenance(x,1,z,14,uid)&&checkpoint(n));
  std::cout<<"PUBLIC_COLUMN x="<<x<<" uid="<<uid<<" tick="<<n->s.tick<<'\n';
 }
 CHECK(!df_set_stairs(n,0,1,z)&&!df_set_stairs(n,0,1,z+1));
 CHECK(!df_fluid_excavate(n,2,0,z-1));
 CHECK(!df_designate_bridge_span(n,1,0,3,0,z));
 const int lower=supply();CHECK(lower>0&&ids.insert(lower).second);
 CHECK(step_until(2,0,z,3)&&provenance(2,0,z,13,lower)&&checkpoint(n));
 std::cout<<"PUBLIC_LOWER uid="<<lower<<" tick="<<n->s.tick<<'\n';
 CHECK(!df_designate_bridge_span(n,1,1,3,1,z+1));
 const int upper=supply();CHECK(upper>0&&ids.insert(upper).second);
 CHECK(step_until(2,1,z+1,3)&&provenance(2,1,z+1,13,upper)&&checkpoint(n));
 std::cout<<"PUBLIC_UPPER uid="<<upper<<" tick="<<n->s.tick<<'\n';
 // Force the upper left column's geological support to route laterally
 // through the lower left bank's footing; retain the opposite two banks.
 for(auto p:std::array<DFPoint,4>{{{0,1,z-1},{2,1,z-1},{1,2,z-1},{1,1,z-2}}}){
  CHECK(!df_fluid_excavate(n,p.x,p.y,p.z));
 }
 CHECK(status(2,0,z,3)==2&&status(2,1,z+1,3)==2&&status(1,1,z,4)==2);
 // Load the lower deck with real loose tools. No tick or implicit overload
 // failure is allowed to result from the inspection/selection query.
 for(int i=0;i<3;++i)CHECK(!df_supply_structural_item(n,7,2,0,z));
 const auto loaded=snap(n);int j=df_journal_count(n);
 WorldSnapshot s;CHECK(world_check(n,s,true)&&exact_reference(n,s));
 CHECK(s.spans.size()==2&&s.input==s.foundation+s.unresolved&&s.bridgeInput==s.bridgeReactions);
 const int shared=n->index(1,0,z-1),lateral=n->index(1,1,z-1),column=n->index(1,1,z);
 const auto& lo=s.spans[0];const auto& hi=s.spans[1];
 CHECK(lo.nodes[0].anchor&&lo.nodes[2].anchor&&hi.nodes[0].anchor&&hi.nodes[2].anchor);
 CHECK(lo.nodes[0].reaction>0&&hi.nodes[0].reaction>0&&s.cells[column].kind==Column);
 CHECK(s.cells[lateral].rank==s.cells[shared].rank+1&&s.cells[column].rank==s.cells[lateral].rank+1);
 CHECK(s.cells[lateral].incoming>=s.cells[column].total());
 CHECK(s.cells[shared].incoming>=s.cells[lateral].total()+lo.nodes[0].reaction);
 int deck=n->index(2,0,z);auto candidate=select_constructed_overload(s);
 CHECK(s.cells[deck].resource==63&&s.cells[deck].rating()==Overloaded&&candidate.tile==deck&&candidate.excess>=17);
 CHECK(snap(n)==loaded&&df_journal_count(n)==j);
 std::cout<<"PUBLIC_SHARED lower_reaction="<<lo.nodes[0].reaction<<" upper_reaction="<<hi.nodes[0].reaction<<" shared_total="<<s.cells[shared].total()<<" overload_excess="<<candidate.excess<<'\n';
 // One common-footing edit removes both left reactions. Remaining right
 // anchors retain original decks; no overload destruction policy is enabled.
 CHECK(!df_fluid_excavate(n,1,0,z-1)&&!df_audit_logistics(n));
 WorldSnapshot lost;CHECK(world_check(n,lost,true)&&exact_reference(n,lost));
 CHECK(lost.spans.size()==2&&lost.bridgeInput==lost.bridgeReactions&&!lost.bridgeUnresolved);
 for(const auto& span:lost.spans)CHECK(!span.nodes[0].anchor&&span.nodes[2].anchor&&span.nodes[2].reaction==span.deckInput);
 CHECK(provenance(2,0,z,13,lower)&&provenance(2,1,z+1,13,upper));
 CHECK(status(2,0,z,3)==2&&status(2,1,z+1,3)==2);
 auto final=snap(n);std::vector<DFCommand> journal(df_journal_count(n));CHECK(df_journal_copy(n,journal.data(),int(journal.size()))==int(journal.size()));
 World replay(df_replay(initial.data(),uint32_t(initial.size()),journal.data(),int(journal.size()),n->s.tick),df_destroy);WorldSnapshot replayed;
 CHECK(replay&&snap(replay.get())==final&&exact_reference(replay.get(),replayed)&&equal_world(lost,replayed));
 int manualDeck=0;for(const auto& cmd:journal)manualDeck+=cmd.kind==85&&cmd.c==13;CHECK(manualDeck==0);
 std::cout<<"PUBLIC_STACKED four_original_kits=PASS shared_footing=PASS two_left_reactions_lost=PASS right_redistribution=PASS replay=PASS tick="<<n->s.tick<<'\n';
 return 0;
}
static int paired(){
 for(const auto cfg:std::array<DFConfig,3>{{{19,17,21,31,42},{128,128,32,250,42},{256,256,64,1000,42}}}){
  World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();
  // Exercise graph mode on the partial and medium worlds; use the public
  // full enablement chain for both, not a direct feature-flag mutation.
  if(cfg.width<256)CHECK(modes(n));else CHECK(!df_enable_populated_structural(n));
  auto cp=snap(n);CHECK(!cp.empty());
  std::vector<double> oldTimes,newTimes;
  for(int k=0;k<3;++k){
   WorldSnapshot old,now;
   auto timed=[&](bool reference,WorldSnapshot& dst,std::vector<double>& times){
    auto start=std::chrono::steady_clock::now();
    int rc=reference?n->inspect_world_loads_reference(dst):n->inspect_world_loads(dst);
    times.push_back(std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count());return rc;
   };
   if(k%2){CHECK(!timed(false,now,newTimes)&&!timed(true,old,oldTimes));}
   else {CHECK(!timed(true,old,oldTimes)&&!timed(false,now,newTimes));}
   CHECK(equal_world(old,now)&&now.input==now.foundation+now.unresolved);
  }
  std::sort(oldTimes.begin(),oldTimes.end());std::sort(newTimes.begin(),newTimes.end());
  CHECK(snap(n)==cp);
  std::cout<<"PAIRED_LOAD cells="<<n->tiles.size()<<" graph="<<n->graphSupport<<" v53_ms="<<oldTimes[1]<<" v55_ms="<<newTimes[1]<<" exact=PASS checkpoint=PASS\n";
 }
 return 0;
}
int main(int argc,char** argv){
 std::cout<<std::unitbuf;std::cerr<<std::unitbuf;
 std::string mode=argc>1?argv[1]:"public";
 int rc=mode=="paired"?paired():mode=="public"?public_stacked():1;
 if(!rc)std::cout<<"PASS Stage514 "<<mode<<'\n';return rc;
}
