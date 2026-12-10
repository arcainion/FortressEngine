#define FE_STAGE515_NO_MAIN
#include "../stage515/qualification.cpp"
#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#include <psapi.h>
#pragma comment(lib,"Psapi.lib")
#else
#include <sys/resource.h>
#endif
static uint64_t peak_rss(){
#ifdef _WIN32
 PROCESS_MEMORY_COUNTERS v{};v.cb=sizeof(v);return GetProcessMemoryInfo(GetCurrentProcess(),&v,sizeof(v))?uint64_t(v.PeakWorkingSetSize):0;
#else
 struct rusage v{};return getrusage(RUSAGE_SELF,&v)==0?uint64_t(v.ru_maxrss)*1024:0;
#endif
}
static bool wait_built(DFWorld* w,int x,int y,int z,int recipe,int uid){
 for(int t=0;t<400;++t){int r=0,id=0;int rc=df_get_construction_provenance(w,x,y,z,&r,&id);
  if(rc==2)return r==recipe&&id==uid;
  if(df_step(w,1)||df_audit_logistics(w))return false;}
 return false;
}
static int wall_case(bool large){
 DFConfig cfg=large?DFConfig{256,256,64,1,42}:DFConfig{8,8,8,1,42};
 World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();auto initial=large?std::vector<uint8_t>{}:snap(n);
 CHECK(!df_journal_begin(n)&&modes(n));int z=n->dwarves[0].z;
 CHECK(!df_designate_structural_wall(n,1,1,z,4)&&!df_supply_structural_item(n,4,0,0,z)&&wait_built(n,1,1,z,7,1));
 // Leave a separate live construction job and actual hauling reservation
 // on the small world. Its physical kit must not be stolen by collapse.
 int activeStage=-1,activeSlot=-1;
 if(!large){
  CHECK(!df_designate_structural_wall(n,5,2,z,4)&&!df_supply_structural_item(n,4,0,0,z));
  for(int t=0;t<150;++t){
   CHECK(!df_step(n,1)&&!df_audit_logistics(n));
   int slot=n->hauling[0];if(slot>=0&&n->items[slot].state==2&&n->public_id(slot)==2){activeSlot=slot;activeStage=n->items[slot].destination;break;}
  }
  CHECK(activeSlot>=0&&activeStage>=0);
 }
 for(int i=0;i<5;++i)CHECK(!df_supply_structural_item(n,7,1,1,z+1));
 int tile=-1,uid=0;uint64_t excess=0;
 auto before=snap(n);CHECK(!before.empty());int j=df_journal_count(n);
 auto queryStart=std::chrono::steady_clock::now();
 CHECK(get(n,tile,uid,excess)&&tile==n->index(1,1,z)&&uid==1&&excess>=29);
 double queryMs=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-queryStart).count();
 auto peakBefore=peak_rss();const size_t frontier=n->structuralFrontier.capacity();
 if(!large)CHECK(!fault_sweep(n,tile,uid));
 else for(int k:{0,1,2,3,4,5}){fail_after=k;int rc=df_apply_structural_overload(n,tile,uid);fail_after=-1;
  CHECK(rc==-3&&snap(n)==before&&df_journal_count(n)==j);}
 auto start=std::chrono::steady_clock::now();CHECK(!df_apply_structural_overload(n,tile,uid));
 double ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
 auto peakAfter=peak_rss();CHECK(peakAfter&&peakBefore);
 CHECK(n->structuralFrontier.capacity()==frontier&&df_journal_count(n)==j+1);
 int r=0,id=0;CHECK(df_get_construction_provenance(n,1,1,z,&r,&id)==3&&r==7&&id==1);
 CHECK(!n->solid(tile)&&!df_audit_logistics(n));
 if(!large){CHECK(n->hauling[0]==activeSlot&&n->items[activeSlot].destination==activeStage&&n->items[activeSlot].state==2&&n->public_id(activeSlot)==2);
  CHECK(df_get_construction_provenance(n,5,2,z,&r,&id)==1&&r==7);
  std::cout<<"OVERLOAD_WALL pending_project_and_carried_uid=PASS excess="<<excess<<" frontier_reuse=PASS\n";
  return finish(n,initial,tile,uid);
 }
 auto after=snap(n);CHECK(!after.empty()&&after!=before);
 // Avoid simultaneous dense load outputs and multiple full worlds.
 std::vector<uint8_t>().swap(before);w.reset();
 World restored(df_load(after.data(),uint32_t(after.size())),df_destroy);
 CHECK(restored&&snap(restored.get())==after&&!df_audit_logistics(restored.get()));
 CHECK(df_get_construction_provenance(restored.get(),1,1,z,&r,&id)==3&&id==1);
 std::cout<<"OVERLOAD_MAX cells=4194304 graph=1 workers=1 query_ms="<<queryMs<<" apply_ms="<<ms<<" peak_before_bytes="<<peakBefore<<" peak_after_bytes="<<peakAfter<<" frontier_capacity="<<frontier<<" six_faults=PASS canonical=PASS\n";
 return 0;
}
static int surface_case(bool floor){
 DFConfig cfg{8,8,8,1,42};World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();auto initial=snap(n);
 CHECK(!df_journal_begin(n)&&modes(n));int z=n->dwarves[0].z;
 CHECK(!df_set_stairs(n,0,0,z)&&!df_set_stairs(n,0,0,z+1));
 CHECK(!df_place_wall(n,1,0,z)&&!df_place_wall(n,2,1,z)&&!df_place_wall(n,3,1,z));
 CHECK(!df_designate_structural_infrastructure(n,2,0,z,2,4)&&!df_supply_structural_item(n,4,0,1,z)&&wait_built(n,2,0,z,14,1));
 CHECK(!df_fluid_excavate(n,2,0,z-1));
 int kind=floor?1:2;
 CHECK(!df_designate_structural_infrastructure(n,2,0,z+1,1,kind)&&!df_supply_structural_item(n,4,0,1,z)&&wait_built(n,2,0,z+1,10+kind,2));
 if(floor){
  CHECK(!df_designate_structural_infrastructure(n,3,0,z+1,4,2)&&!df_supply_structural_item(n,4,0,1,z)&&wait_built(n,3,0,z+1,12,3));
 }
 for(int i=0;i<3;++i)CHECK(!df_supply_structural_item(n,7,floor?3:2,0,z+1));
 int tile=-1,uid=0;uint64_t excess=0;
 CHECK(get(n,tile,uid,excess)&&tile==n->index(2,0,z+1)&&uid==2&&excess>0);
 CHECK(!fault_sweep(n,tile,uid));
 CHECK(!df_apply_structural_overload(n,tile,uid));
 int r=0,id=0;CHECK(df_get_construction_provenance(n,2,0,z+1,&r,&id)==3&&r==10+kind&&id==2);
 if(floor)CHECK(df_get_construction_provenance(n,3,0,z+1,&r,&id)==3&&r==12&&id==3);
 CHECK(df_get_construction_provenance(n,2,0,z,&r,&id)==2&&r==14&&id==1);
 std::vector<DFItem> items(df_copy_items(n,nullptr,0));CHECK(items.size()==size_t(floor?5:4)&&df_copy_items(n,items.data(),int(items.size()))==int(items.size()));
 std::set<int> ids;for(auto item:items)CHECK(ids.insert(item.id).second&&item.id!=1);
 CHECK(ids.size()==items.size()&&ids.count(2));
 std::cout<<"OVERLOAD_SURFACE recipe="<<10+kind<<" excess="<<excess<<" original_kits=PASS dependent_failure="<<(floor?"PASS":"not_applicable")<<"\n";
 return finish(n,initial,tile,uid);
}
#ifndef FE_STAGE516_NO_MAIN
int main(int argc,char** argv){
 std::cout<<std::unitbuf;std::cerr<<std::unitbuf;std::string mode=argc>1?argv[1]:"wall";
 int rc=mode=="wall"?wall_case(false):mode=="maximum"?wall_case(true):mode=="floor"?surface_case(true):mode=="platform"?surface_case(false):1;
 if(!rc)std::cout<<"PASS Stage516 "<<mode<<'\n';return rc;
}

#endif
