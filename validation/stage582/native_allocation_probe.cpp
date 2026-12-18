// Standalone native executable, not the shipped DLL. Count requested bytes
// from replacement ordinary C++ allocation functions, excluding malloc,
// over-aligned allocations, CRT bookkeeping, stacks and OS working set.
#include <cstddef>
#include <cstdlib>
#include <cstdint>
#include <cstdio>
#include <new>
#include <limits>
#include <algorithm>
namespace meter {
 struct alignas(std::max_align_t) Header {std::size_t bytes;std::uint64_t cookie;};
 constexpr std::uint64_t magic=0x46454d4554455231ull;
 static std::size_t live=0,peak=0,calls=0,releases=0,total=0;
 static void* alloc(std::size_t n){
  if(n>std::numeric_limits<std::size_t>::max()-sizeof(Header))throw std::bad_alloc();
  auto raw=std::malloc(sizeof(Header)+(n?n:1));if(!raw)throw std::bad_alloc();
  auto h=::new(raw) Header{n,magic};
  live+=n;peak=std::max(peak,live);++calls;total+=n;
  return h+1;
 }
 static void free(void* p) noexcept{
  if(!p)return;auto h=static_cast<Header*>(p)-1;
  if(h->cookie!=magic||h->bytes>live)std::abort();
  live-=h->bytes;h->cookie=0;++releases;std::free(h);
 }
}
void* operator new(std::size_t n){return meter::alloc(n);}
void* operator new[](std::size_t n){return meter::alloc(n);}
void operator delete(void* p) noexcept{meter::free(p);}
void operator delete[](void* p) noexcept{meter::free(p);}
void operator delete(void* p,std::size_t) noexcept{meter::free(p);}
void operator delete[](void* p,std::size_t) noexcept{meter::free(p);}
void* operator new(std::size_t n,const std::nothrow_t&) noexcept{try{return meter::alloc(n);}catch(...){return nullptr;}}
void* operator new[](std::size_t n,const std::nothrow_t&) noexcept{try{return meter::alloc(n);}catch(...){return nullptr;}}
void operator delete(void* p,const std::nothrow_t&) noexcept{meter::free(p);}
void operator delete[](void* p,const std::nothrow_t&) noexcept{meter::free(p);}

#include "../../src/engine.cpp"
#include <vector>
#define REQUIRE(x) do{if(!(x)){std::fprintf(stderr,"allocation probe failed line %d: %s\n",__LINE__,#x);std::abort();}}while(0)
using Owner=std::unique_ptr<DFWorld,decltype(&df_destroy)>;
static std::vector<uint8_t> image(DFWorld* w){
 uint32_t size=0;REQUIRE(df_save_size(w,&size)==0&&size>0&&size<=4*1024*1024);
 std::vector<uint8_t> b(size);REQUIRE(df_save(w,b.data(),size)==0);return b;
}
static void prepare_public(DFWorld* w){
 REQUIRE(df_enable_populated_structural(w)==0);
 REQUIRE(df_enable_incremental_structural(w)==0);
 REQUIRE(df_enable_localized_structural(w)==0);
 REQUIRE(df_enable_structural_cooldown(w)==0);
 REQUIRE(df_enable_burial(w)==0);
 REQUIRE(df_enable_burial_survival(w)==0);
 REQUIRE(df_enable_rescue(w)==0);
 REQUIRE(df_enable_rescue_pathfinding(w)==0);
 REQUIRE(df_enable_concurrent_rescue(w)==0);
 REQUIRE(df_enable_persistent_rescue(w)==0);
 REQUIRE(df_enable_adaptive_rescue(w)==0);
 REQUIRE(df_enable_structural_evacuation(w)==0);
 REQUIRE(df_enable_structural_hauling(w)==0);
 REQUIRE(df_enable_structural_nutrition(w)==0);
 REQUIRE(df_enable_destructible_stockpiles(w)==0);
 REQUIRE(df_enable_dynamic_construction_staging(w)==0);
 REQUIRE(df_enable_resilient_logistics(w)==0);
 REQUIRE(df_enable_logistics_audit(w)==0);
 REQUIRE(df_enable_surface_navigation(w)==0);
 REQUIRE(df_enable_surface_gravity(w)==0);
 REQUIRE(df_enable_foundation_support(w)==0);
 REQUIRE(df_enable_support_graph(w)==0);
 REQUIRE(df_enable_structural_debris(w)==0);
 REQUIRE(df_enable_surface_debris(w)==0);
 REQUIRE(df_enable_debris_impact(w)==0);
 REQUIRE(df_enable_built_kit_provenance(w)==0);
 REQUIRE(df_enable_staircase_support(w)==0);
 REQUIRE(df_enable_unrestricted_hydrology(w)==0);
 REQUIRE(df_enable_flooded_debris_impact(w)==0);
 REQUIRE(df_enable_hydraulic_debris_burial(w)==0);
 REQUIRE(df_enable_extended_hydraulic_displacement(w)==0);
 REQUIRE(df_enable_emergency_access(w)==0);
 REQUIRE(df_enable_corridor_access(w)==0);
 REQUIRE(df_enable_general_access(w)==0);
 REQUIRE(df_enable_cost_aware_access(w)==0);
 REQUIRE(df_enable_persistent_access(w)==0);
 REQUIRE(df_enable_dynamic_access(w)==0);
 REQUIRE(df_enable_fair_access(w)==0);
 REQUIRE(df_enable_durable_access(w)==0);
 REQUIRE(df_enable_immediate_access(w)==0);
 REQUIRE(df_enable_managed_access(w)==0);
 REQUIRE(df_enable_cooled_access(w)==0);
 REQUIRE(df_enable_adaptive_access(w)==0);
 REQUIRE(df_enable_reactive_access(w)==0);
 REQUIRE(df_enable_precise_access(w)==0);
 REQUIRE(df_enable_vertical_access(w)==0);
 REQUIRE(df_enable_stacked_access(w)==0);
 REQUIRE(df_enable_mixed_level_access(w)==0);
 REQUIRE(df_enable_extended_approach(w)==0);
 REQUIRE(df_enable_complete_prefix_access(w)==0);
 REQUIRE(df_enable_indexed_prefix_access(w)==0);
 REQUIRE(df_enable_stair_reconstruction(w)==0);
 REQUIRE(df_enable_reconstruction_policy(w)==0);
 REQUIRE(df_enable_general_reconstruction(w)==0);
 REQUIRE(df_enable_structural_history(w)==0);
 REQUIRE(df_enable_strict_repair_claims(w)==0);
 REQUIRE(df_enable_fair_construction_scheduling(w)==0);
 REQUIRE(df_enable_construction_projects(w)==0&&df_enable_shared_staging(w)==0);
}
static uint32_t tile(int x,int y){return (4*48+y)*48+x;}
static void workload(){
 DFConfig cfg{48,48,8,32,42};Owner w(df_create(&cfg),df_destroy);REQUIRE(w);
 auto origin=image(w.get());REQUIRE(!df_journal_begin(w.get()));prepare_public(w.get());
 uint32_t targets[]={tile(5,3),tile(5,7)},stages[]={tile(6,3),tile(6,7)},recipes[]={11,7},id=0;
 REQUIRE(!df_enqueue_shared_group(w.get(),200,targets,stages,recipes,2,nullptr,0,&id)&&id==1);
 uint32_t t=tile(7,3),s=stages[0],r=7,dependency=1;
 REQUIRE(!df_enqueue_shared_group(w.get(),190,&t,&s,&r,1,&dependency,1,&id)&&id==2);
 REQUIRE(!df_configure_automatic_shared_scheduler(w.get(),1,32,65536)&&!df_configure_automatic_shared_lifecycle(w.get(),1));
 for(int x=1;x<=3;++x)REQUIRE(!df_supply_structural_item(w.get(),4,x,1,4));
 auto cp=image(w.get());Owner cold(df_load(cp.data(),uint32_t(cp.size())),df_destroy);REQUIRE(cold);
 uint32_t tick=0,reloads=0;bool migrated=false,done=false;
 for(;tick<500&&!done;){
  ++tick;REQUIRE(!df_step(w.get(),1)&&!df_step(cold.get(),1));
  REQUIRE(!df_audit_logistics(w.get())&&!df_audit_logistics(cold.get())&&image(w.get())==image(cold.get()));
  uint32_t p[7]{},q[7]{};REQUIRE(df_copy_construction_project_info(w.get(),1,p,7)==7&&df_copy_construction_project_info(w.get(),2,q,7)==7);
  if(p[2]==2&&!migrated){
   REQUIRE(!df_migrate_completed_shared_staging(w.get(),1,tile(4,3))&&!df_migrate_completed_shared_staging(cold.get(),1,tile(4,3)));
   migrated=true;
  }
  if(tick%16==0){
   auto b=image(cold.get());Owner restored(df_load(b.data(),uint32_t(b.size())),df_destroy);REQUIRE(restored);
   cold=std::move(restored);++reloads;
  }
  done=q[2]==2;
 }
 REQUIRE(done&&migrated&&reloads>=2);
 auto final=image(w.get());REQUIRE(final==image(cold.get()));
 auto count=df_journal_count(w.get());REQUIRE(count>0&&count<=768);
 std::vector<DFCommand> commands(size_t(count),DFCommand{});REQUIRE(df_journal_copy(w.get(),commands.data(),count)==count);
 Owner replay(df_replay(origin.data(),uint32_t(origin.size()),commands.data(),count,tick),df_destroy);
 REQUIRE(replay&&image(replay.get())==final&&!df_audit_logistics(replay.get()));
 std::printf("native allocation workload tick=%u reloads=%u journal=%d\n",tick,reloads,count);
}
int main(){
 // Run the identical workload once before establishing the baseline so
 // one-time runtime/native initialization is not confused with retention.
 workload();
 auto baseline=meter::live,begin_calls=meter::calls,begin_frees=meter::releases,begin_total=meter::total;
 meter::peak=baseline;
 constexpr std::size_t max_delta=64u*1024u*1024u;
 for(int run=0;run<2;++run){workload();REQUIRE(meter::live==baseline&&meter::peak-baseline<=max_delta);}
 REQUIRE(meter::calls>begin_calls&&meter::calls-begin_calls==meter::releases-begin_frees);
 std::printf("PASS Stage582 native ordinary allocation scope runs=2 baseline_bytes=%zu peak_increment_bytes=%zu limit_bytes=%zu residual_bytes=%zu allocations=%zu frees=%zu total_requested_bytes=%zu scope=ordinary_cpp_new_delete\n",baseline,meter::peak-baseline,max_delta,meter::live-baseline,meter::calls-begin_calls,meter::releases-begin_frees,meter::total-begin_total);
}
