// Serial qualification probe. Counts requested bytes through ordinary global
// new/new[] (not allocator overhead, RSS, aligned allocation or C malloc).
#include <cstdlib>
#include <new>
#include <cstddef>
#include <cstdint>
#include <algorithm>
struct alignas(std::max_align_t) AllocationHeader { size_t bytes; uint64_t generation; };
static bool measuring=false;
static uint64_t generation=0,live=0,peak=0,total=0,calls=0;
void* operator new(std::size_t n){
 if(n>SIZE_MAX-sizeof(AllocationHeader))throw std::bad_alloc();
 auto* h=static_cast<AllocationHeader*>(std::malloc(sizeof(AllocationHeader)+(n?n:1)));
 if(!h)throw std::bad_alloc();h->bytes=n;h->generation=measuring?generation:0;
 if(measuring){live+=n;peak=std::max(peak,live);total+=n;++calls;}return h+1;
}
void operator delete(void* p) noexcept{if(!p)return;auto* h=static_cast<AllocationHeader*>(p)-1;if(measuring&&h->generation==generation)live-=h->bytes;std::free(h);}
void operator delete(void* p,std::size_t) noexcept{::operator delete(p);}
void* operator new[](std::size_t n){return ::operator new(n);}
void operator delete[](void* p) noexcept{::operator delete(p);}
void operator delete[](void* p,std::size_t) noexcept{::operator delete(p);}
#include "../src/engine.cpp"
#include <chrono>
#include <fstream>
#include <iostream>
#include <iterator>
#include <memory>
#define CHECK(x) do{if(!(x)){std::cerr<<__LINE__<<": "<<#x<<'\n';return 1;}}while(0)
using World=std::unique_ptr<DFWorld,decltype(&df_destroy)>;
using Clock=std::chrono::steady_clock;
static std::vector<uint8_t> snap(DFWorld* w){uint32_t n=0;if(df_save_size(w,&n))return {};std::vector<uint8_t> b(n);if(df_save(w,b.data(),n))return {};return b;}
static World restore(const std::vector<uint8_t>& b){return World(df_load(b.data(),uint32_t(b.size())),df_destroy);}
static std::vector<uint8_t> read(const char* f){std::ifstream in(f,std::ios::binary);return {std::istreambuf_iterator<char>(in),{}};}
static void begin(){++generation;live=peak=total=calls=0;measuring=true;}
static void end(const char* mode,size_t cells,int workers,int sample,Clock::time_point start){auto elapsed=std::chrono::duration<double,std::milli>(Clock::now()-start).count();measuring=false;std::cout<<mode<<','<<cells<<','<<workers<<','<<sample<<','<<elapsed<<','<<peak<<','<<total<<','<<calls<<','<<live<<'\n';}
static int at(DFWorld* w,int uid){auto d=w->dwarves[uid-1];return w->index(d.x,d.y,d.z);}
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

int main(int argc,char** argv){CHECK(argc==2);std::cout<<"mode,cells,workers,sample,ms,peak_requested_bytes,total_requested_bytes,allocation_calls,retained_new_bytes\n";
 // Actual scoped publication and first carve from the qualified death fixture.
 auto w=restore(read(argv[1]));CHECK(w&&!df_enable_concurrent_disaster_recovery(w.get())&&!df_enable_cross_level_recovery(w.get())&&!df_enable_recovery_liveness(w.get()));
 while(w->s.tick<608)CHECK(!df_step(w.get(),1));auto pub=snap(w.get());
 while(w->s.tick<623)CHECK(!df_step(w.get(),1));auto carve=snap(w.get());
 for(int phase=0;phase<2;++phase){auto cp=phase?carve:pub;std::vector<uint8_t> expected;
  for(int n=0;n<10;++n){auto probe=restore(cp);CHECK(probe);if(!phase)++probe->s.tick;int face=at(probe.get(),2);probe->budget=20000;
   if(phase)CHECK(probe->terrainAccessDig.wall==367&&probe->terrainAccessDig.progress==9&&probe->terrainAccessDig.face==face);
   begin();auto start=Clock::now();bool ok=probe->terrain_access_step(1,face);end(phase?"actual_carve":"actual_publication",probe->tiles.size(),probe->c.dwarves,n,start);
   CHECK(ok&&!df_audit_logistics(probe.get())&&probe->global_stair_capacity_valid());if(phase)CHECK(!probe->solid(367));else CHECK(probe->terrainAccessDig.wall==367);
   auto bytes=snap(probe.get());if(n==0)expected=bytes;else CHECK(bytes==expected);
  }
 }
 // Isolate the existing terrain rollback image constructor + identical reserve
 // operations. Larger worlds have populated structural / thermal state but no
 // live bridge project; this is a component benchmark, not a large-world carve.
 for(auto cfg:{DFConfig{32,32,12,10,42},DFConfig{128,128,32,100,42},DFConfig{256,256,64,1000,42}}){
  World large(df_create(&cfg),df_destroy);CHECK(large);CHECK(thermal_modes(large.get()));
  for(int n=0;n<5;++n){begin();auto start=Clock::now();{
   DFWorld backup(*large);
   backup.tiles.changedChunks.reserve(large->tiles.changedChunks.capacity());backup.tiles.accessChangedChunks.reserve(large->tiles.accessChangedChunks.capacity());backup.tiles.wakeTiles.reserve(large->tiles.wakeTiles.capacity());backup.structuralFrontier.reserve(large->structuralFrontier.capacity());backup.structuralEvents.reserve(large->structuralEvents.capacity());backup.corridorDigs.reserve(large->corridorDigs.capacity());backup.generalDigs.reserve(large->generalDigs.capacity());
   end("rollback_image_only",large->tiles.size(),cfg.dwarves,n,start);
   CHECK(backup.tiles.size()==large->tiles.size()&&backup.dwarves.size()==large->dwarves.size());
  }}
 }
 return 0;
}
