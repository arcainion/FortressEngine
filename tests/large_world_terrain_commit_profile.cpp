// Serial qualification probe. Counts requested bytes through ordinary global
// new/new[] (not allocator overhead, RSS, aligned allocation or C malloc).
#include <cstdlib>
#include <new>
#include <cstddef>
#include <cstdint>
#include <algorithm>
struct alignas(std::max_align_t) AllocationHeader { size_t bytes; uint64_t generation; };
static bool measuring=false;
static long fail_after=-1;
static uint64_t generation=0,live=0,peak=0,total=0,calls=0;
void* operator new(std::size_t n){
 if(fail_after==0){fail_after=-1;throw std::bad_alloc();}if(fail_after>0)--fail_after;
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

// Controlled local natural soil barrier on a populated world. Exercise the
// same commit path as an admitted terrain project, not its route discovery.
int main(int argc,char** argv){
 CHECK(argc==2||argc==3);bool copyOnly=argc==3&&std::string(argv[2])=="copy";CHECK(argc==2||copyOnly);int which=std::atoi(argv[1]);CHECK(which>=0&&which<=5);
 const DFConfig configs[]={{32,32,12,10,42},{128,128,32,100,42},{256,256,64,1000,42},{64,64,16,25,42},{128,128,32,100,42},{256,256,64,1000,42}};
 const bool canonicalOnce=which>=3;CHECK(!canonicalOnce||!copyOnly);
 auto cfg=configs[which];World w(df_create(&cfg),df_destroy);CHECK(w&&thermal_modes(w.get()));std::cerr<<"world created and activated\n";
 int z=cfg.levels/2-1,x=cfg.width-4,y=cfg.height-4;
 int wall=w->index(x,y,z),face=w->index(x-1,y,z),far=w->index(x+1,y,z);
 for(int a:{face,far}){CHECK(w->solid(a));auto p=w->pos(a);CHECK(!df_fluid_excavate(w.get(),p[0],p[1],p[2]));}
 CHECK(w->terrain_access_barrier(wall)&&w->walkable(face)&&w->walkable(far));
 auto& d=w->dwarves[0];auto fp=w->pos(face);d.x=fp[0];d.y=fp[1];d.z=fp[2];
 DFWorld::TerrainAccessDig q;q.wall=wall;q.face=face;q.far=far;q.worker=1;q.progress=9;
 CHECK(w->terrain_footprint_clear(q)&&w->global_stair_capacity_valid()&&!df_audit_logistics(w.get()));
 std::cerr<<"barrier prepared\n";
 std::vector<uint8_t> cp; if(!copyOnly){cp=snap(w.get());CHECK(!cp.empty());auto canonical=restore(cp);CHECK(canonical&&snap(canonical.get())==cp);w.reset();}
 // Preserve preallocated capacities when cloning the populated source. A
 // default vector copy would otherwise shrink spare capacity and understate
 // the rollback reservation cost relative to the live world.
 auto clone=[&](){if(!copyOnly)return restore(cp);World probe(new DFWorld(*w),df_destroy);
  probe->tiles.changedChunks.reserve(w->tiles.changedChunks.capacity());probe->tiles.accessChangedChunks.reserve(w->tiles.accessChangedChunks.capacity());probe->tiles.wakeTiles.reserve(w->tiles.wakeTiles.capacity());probe->structuralFrontier.reserve(w->structuralFrontier.capacity());probe->structuralEvents.reserve(w->structuralEvents.capacity());probe->corridorDigs.reserve(w->corridorDigs.capacity());probe->generalDigs.reserve(w->generalDigs.capacity());return probe;};
 std::cout<<"mode,cells,workers,sample,ms,peak_requested_bytes,total_requested_bytes,allocation_calls,retained_new_bytes\n";
 std::vector<uint8_t> expected;uint64_t allocationCount=0;
 const int samples=canonicalOnce?1:5;
 for(int n=0;n<samples;++n){auto probe=clone();CHECK(probe);begin();auto start=Clock::now();bool ok=probe->commit_terrain_carve(0,q);end(copyOnly?"actual_horizontal_commit_copy":"actual_horizontal_commit",probe->tiles.size(),cfg.dwarves,n,start);allocationCount=calls;
  CHECK(ok&&!probe->solid(wall)&&probe->walkable(wall)&&!df_audit_logistics(probe.get())&&probe->global_stair_capacity_valid());
  if(!copyOnly){auto bytes=snap(probe.get());CHECK(!bytes.empty());auto restored=restore(bytes);CHECK(restored&&snap(restored.get())==bytes);if(n==0)expected=std::move(bytes);else CHECK(bytes==expected);}
  else CHECK(w->solid(wall)&&probe->dwarves[0].mining==std::min(20,w->dwarves[0].mining+1));
 }
 std::set<uint64_t> positions{0,1,allocationCount/4,allocationCount/2,3*allocationCount/4,allocationCount-1};
 if(canonicalOnce)positions={0,allocationCount-1};
 unsigned rejected=0;for(auto n:positions){auto probe=clone();CHECK(probe);bool threw=false;fail_after=long(n);try{probe->commit_terrain_carve(0,q);}catch(const std::bad_alloc&){threw=true;}fail_after=-1;CHECK(threw);++rejected;CHECK(probe->solid(wall)&&!df_audit_logistics(probe.get()));if(!copyOnly)CHECK(snap(probe.get())==cp);else CHECK(probe->dwarves[0].mining==w->dwarves[0].mining);CHECK(probe->commit_terrain_carve(0,q)&&!probe->solid(wall)&&!df_audit_logistics(probe.get()));if(!copyOnly)CHECK(snap(probe.get())==expected);}
 std::cerr<<"PASS cells="<<size_t(cfg.width)*cfg.height*cfg.levels<<" samples="<<samples<<" allocation_positions="<<rejected<<" calls="<<allocationCount<<(copyOnly?" local_state_and_retry=PASS; canonical_restore=NOT_RUN\n":" canonical_restore_and_retry=PASS\n");
 return 0;
}
