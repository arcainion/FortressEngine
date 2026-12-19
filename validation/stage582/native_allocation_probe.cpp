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
 // Exclusive attribution by allocation origin; frees may cross phase boundaries.
 enum Phase { other,save_size,save_buffer,save,load,tick,rollback,selection,audit,replay,phase_count };
 struct Traffic {std::size_t calls=0,bytes=0;};
 static Traffic phases[phase_count]{};
 static Phase phase=other;
 constexpr unsigned tick_part_count=10;
 static unsigned tick_part=0;
 static Traffic tick_parts[tick_part_count]{},replay_parts[tick_part_count]{};
 // Exact reservation-size signature, scoped only to observed due backups.
 // Retain an independent predicted byte count from the live ledger.
 // Volatile diagnostic only, so optimized builds observe the requested
 // signature across the allocator callback rather than caching its value.
 static volatile size_t history_request=0;
 static size_t history_expected=0,history_matches=0,history_match_bytes=0,history_copy_bytes=0,history_allocator_overhead=0;
 // One-shot ordinary allocation fault, enabled only in the separate save
 // contract sweep (never in measured profile workloads).
 constexpr std::size_t no_fault=std::numeric_limits<std::size_t>::max();
 static std::size_t fail_after=no_fault;
 struct Scope {
  Phase previous;
  explicit Scope(Phase p):previous(phase){phase=p;}
  ~Scope(){phase=previous;}
 };
 static void reset_phases(){for(auto& p:phases)p={};history_request=history_expected=history_matches=history_match_bytes=history_copy_bytes=0;tick_part=0;for(auto& p:tick_parts)p={};for(auto& p:replay_parts)p={};}

 static void* alloc(std::size_t n){
  if(fail_after!=no_fault){if(!fail_after){fail_after=no_fault;throw std::bad_alloc();}--fail_after;}
  if(n>std::numeric_limits<std::size_t>::max()-sizeof(Header))throw std::bad_alloc();
  auto raw=std::malloc(sizeof(Header)+(n?n:1));if(!raw)throw std::bad_alloc();
  auto h=::new(raw) Header{n,magic};
  live+=n;peak=std::max(peak,live);++calls;total+=n;++phases[phase].calls;phases[phase].bytes+=n;
  if(phase==tick||phase==replay){auto& part=(phase==tick?tick_parts:replay_parts)[tick_part];++part.calls;part.bytes+=n;}
  if(phase==rollback&&history_request&&n==history_request){++history_matches;history_match_bytes+=n;}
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

#define FE_GLOBAL_SHARED_FAULT_TRACE
#include "../../src/engine.cpp"
#include <vector>
#define REQUIRE(x) do{if(!(x)){std::fprintf(stderr,"allocation probe failed line %d: %s\n",__LINE__,#x);std::abort();}}while(0)
using Owner=std::unique_ptr<DFWorld,decltype(&df_destroy)>;
using meter::Scope;
// Existing diagnostic hooks are compiled only into this standalone probe.
// Replay remains inclusive (its internal df_step hooks do not reattribute).
static bool tracing_step=false;
static void tick_phase(unsigned p){REQUIRE(p<meter::tick_part_count);meter::tick_part=p;}
static unsigned backups=0,boundaries=0,deferred=0;
static DFWorld* step_world=nullptr;
static const DFWorld::ChunkGrid::TileChunk* tick_chunk_before[1024]{};
static uint64_t tick_revision_before[1024]{};
static size_t chunk_count=0,unchanged_detaches=0,changed_detaches=0;
static void reset_chunk_receipts(){unchanged_detaches=changed_detaches=0;chunk_count=0;}
static void after_backup(){if(tracing_step){
 REQUIRE(meter::phase==meter::rollback&&step_world);++backups;
 const auto& grid=step_world->tiles;chunk_count=grid.chunks.size();REQUIRE(chunk_count<=1024);
 // The outer rollback image pins these payloads until before_selection.
 for(size_t i=0;i<chunk_count;++i){tick_chunk_before[i]=grid.chunks[i].get();tick_revision_before[i]=grid.revisions[i];}
 meter::phase=meter::tick;
}}
static void before_selection(){if(tracing_step){
 REQUIRE(meter::phase==meter::tick&&step_world);++boundaries;
 const auto& grid=step_world->tiles;REQUIRE(grid.chunks.size()==chunk_count);
 for(size_t i=0;i<chunk_count;++i)if(grid.chunks[i].get()!=tick_chunk_before[i]){
  const bool unchanged=grid.revisions[i]==tick_revision_before[i]&&
    !std::memcmp(grid.chunks[i]->data(),tick_chunk_before[i]->data(),DFWorld::ChunkGrid::volume*sizeof(DFTile));
  if(unchanged)++unchanged_detaches;else ++changed_detaches;
 }
 chunk_count=0;meter::phase=meter::selection;
}}
static void after_selection(size_t,size_t,bool was_deferred){
 if(tracing_step){REQUIRE(meter::phase==meter::selection);deferred+=was_deferred;meter::phase=meter::tick;}
}
static void step_once(DFWorld* w){
 // Predict due-epoch rollback via canonical public policy; verify hook counts.
 uint32_t p[8]{};REQUIRE(df_copy_automatic_shared_policy(w,p,8)==8);
 bool due=p[2]&&p[7]+1>p[1]&&(p[7]+1-p[1])%p[2]==0;
 auto b=backups,s=boundaries;
 Scope scope(due?meter::rollback:meter::tick);
 if(due){
  const auto& events=w->structuralEvents;
  REQUIRE(events.size()<events.capacity()&&events.capacity()>=DFWorld::historyLimit);
  meter::history_request=events.capacity()*sizeof(DFStructuralHistoryEvent)+meter::history_allocator_overhead;
  meter::history_expected+=meter::history_request;
  meter::history_copy_bytes+=events.size()*sizeof(DFStructuralHistoryEvent);
 }
 meter::tick_part=0;step_world=w;tracing_step=true;REQUIRE(!df_step(w,1));tracing_step=false;step_world=nullptr;REQUIRE(!meter::tick_part);
 meter::history_request=0;
 REQUIRE(backups-b==unsigned(due)&&boundaries-s==unsigned(due)&&meter::phase==meter::tick);
}
static Owner cold_load(const std::vector<uint8_t>& b){
 Scope scope(meter::load);return Owner(df_load(b.data(),uint32_t(b.size())),df_destroy);
}
static bool audited(DFWorld* w){Scope scope(meter::audit);return !df_audit_logistics(w);}
static Owner replay_world(const std::vector<uint8_t>& origin,const std::vector<DFCommand>& commands,uint32_t tick){
 Scope scope(meter::replay);REQUIRE(!meter::tick_part);Owner result(df_replay(origin.data(),uint32_t(origin.size()),commands.data(),int32_t(commands.size()),tick),df_destroy);REQUIRE(!meter::tick_part);return result;
}
// Optional length-framed raw byte corpus. C stdio is outside the ordinary
// C++ meter, and recording happens after the save-body measurement.
static std::FILE* corpus=nullptr;
static unsigned corpus_records=0;
static void record_image(const std::vector<uint8_t>& b){
 if(!corpus)return;
 const uint32_t n=uint32_t(b.size());
 const uint8_t frame[]={uint8_t(n),uint8_t(n>>8),uint8_t(n>>16),uint8_t(n>>24)};
 REQUIRE(std::fwrite(frame,1,4,corpus)==4&&std::fwrite(b.data(),1,n,corpus)==n);
 ++corpus_records;
}
static std::vector<uint8_t> image(DFWorld* w){
 uint32_t size=0;{Scope scope(meter::save_size);REQUIRE(df_save_size(w,&size)==0&&size>0&&size<=4*1024*1024);}
 std::vector<uint8_t> b;{Scope scope(meter::save_buffer);b.resize(size);}
 {Scope scope(meter::save);REQUIRE(df_save(w,b.data(),size)==0);}record_image(b);return b;
}
static void prepare_public(DFWorld* w,bool projects=true){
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
 if(!projects)return;
 REQUIRE(df_enable_strict_repair_claims(w)==0);
 REQUIRE(df_enable_fair_construction_scheduling(w)==0);
 REQUIRE(df_enable_construction_projects(w)==0&&df_enable_shared_staging(w)==0);
}
// Check exact publication boundaries, checksum/truncation rejection and
// every ordinary allocation failure in two small representative save paths.
// Run before the warmup; fault sweeps do not enter the four profile totals.
static void save_contract(DFWorld* w,bool sweep,unsigned version=0){
 const auto expected=image(w);const uint32_t n=uint32_t(expected.size());
 if(version)REQUIRE(n>=8&&expected[4]==version&&expected[5]==0&&expected[6]==0&&expected[7]==0);
 std::vector<uint8_t> out(n+9,0xa5);
 REQUIRE(df_save(w,out.data()+3,n-1)==-1);
 REQUIRE(std::all_of(out.begin(),out.end(),[](uint8_t v){return v==0xa5;}));
 auto calls=meter::calls;
 REQUIRE(!df_save(w,out.data()+3,n+6));
 const auto allocations=meter::calls-calls;
 REQUIRE(std::equal(expected.begin(),expected.end(),out.begin()+3));
 REQUIRE(std::all_of(out.begin(),out.begin()+3,[](uint8_t v){return v==0xa5;})&&
         std::all_of(out.begin()+3+n,out.end(),[](uint8_t v){return v==0xa5;}));
 Owner q=cold_load(expected);REQUIRE(q&&image(q.get())==expected);
 REQUIRE(!df_load(expected.data(),n-1));
 auto bad=expected;bad.back()^=1;REQUIRE(!df_load(bad.data(),n));
 if(sweep){
  REQUIRE(allocations>0&&allocations<4096);
  for(std::size_t i=0;i<allocations;++i){
   std::fill(out.begin(),out.end(),0xa5);
   const auto live=meter::live;
   meter::fail_after=i;
   const auto rc=df_save(w,out.data()+3,n);
   REQUIRE(meter::fail_after==meter::no_fault&&rc==-3&&meter::live==live);
   REQUIRE(std::all_of(out.begin(),out.end(),[](uint8_t v){return v==0xa5;}));
  }
  REQUIRE(image(w)==expected);
  std::printf("save allocation failure sweep allocations=%zu unchanged=1\n",allocations);
 }
}
static void legacy_save_contract(){
 DFConfig c{16,16,8,0,42};
 Owner w(df_create(&c),df_destroy);REQUIRE(w);save_contract(w.get(),false);
 Owner profile(df_create_profile(&c,1),df_destroy);REQUIRE(profile);save_contract(profile.get(),false);
 REQUIRE(!df_enable_hydrology(w.get()));save_contract(w.get(),false);
 REQUIRE(!df_enable_thermal(w.get()));save_contract(w.get(),false);
 REQUIRE(!df_enable_phases(w.get()));save_contract(w.get(),true);
 REQUIRE(!df_add_water(w.get(),3,3,4)&&!df_add_heat(w.get(),3,3,4)&&!df_step(w.get(),1));save_contract(w.get(),false);
 DFConfig p{24,24,8,4,42};
 Owner populated(df_create(&p),df_destroy);REQUIRE(populated);prepare_public(populated.get());
 save_contract(populated.get(),true);
 // Exercise every changed outer writer, including its nonzero nested offset.
 Owner outer(df_create(&p),df_destroy);REQUIRE(outer);prepare_public(outer.get(),false);
 auto q=outer.get();save_contract(q,false,100);
 REQUIRE(!df_enable_structural_history_causes(q));save_contract(q,false,105);
 REQUIRE(!df_enable_scheduled_demolition(q));save_contract(q,false,101);
 REQUIRE(!df_enable_resilient_demolition(q));save_contract(q,false,102);
 REQUIRE(!df_enable_demolition_evacuation(q));save_contract(q,false,103);
 REQUIRE(!df_enable_region_evacuation(q));save_contract(q,false,104);
 REQUIRE(!df_enable_operational_demolition(q));save_contract(q,false,106);
 REQUIRE(!df_enable_production_demolition(q));save_contract(q,false,107);
 REQUIRE(!df_enable_egress_demolition(q));save_contract(q,false,108);
 REQUIRE(!df_enable_fatal_recovery(q));save_contract(q,false,109);
 REQUIRE(!df_enable_hazard_evacuation(q));save_contract(q,false,110);
 REQUIRE(!df_enable_impact_recovery(q));save_contract(q,false,111);
 REQUIRE(!df_enable_scheduling_closure(q));save_contract(q,false,112);
 REQUIRE(!df_enable_structural_thermal(q));save_contract(q,true,113);
 Owner bridge(df_create(&p),df_destroy);REQUIRE(bridge);prepare_public(bridge.get(),false);
 q=bridge.get();REQUIRE(!df_enable_automatic_bridge_spans(q));save_contract(q,false,125);
 REQUIRE(!df_set_automatic_overload(q,1));save_contract(q,false,171);
 Owner projects(df_create(&p),df_destroy);REQUIRE(projects);prepare_public(projects.get(),false);
 q=projects.get();REQUIRE(!df_enable_strict_repair_claims(q));save_contract(q,false,172);
 REQUIRE(!df_enable_fair_construction_scheduling(q)&&!df_enable_construction_projects(q));save_contract(q,false,173);
 REQUIRE(!df_enable_shared_staging(q)&&!df_configure_automatic_shared_scheduler(q,1,32,65536));save_contract(q,false,175);
 std::printf("PASS Stage582 save envelope contract fixtures=26 sweeps=3 canaries=1 malformed=1 roundtrip=1\n");
}
static uint32_t tile(int x,int y){return (4*48+y)*48+x;}
// Real ordinary-tick history append, followed by an injected scheduler
// boundary failure. Then near-full and full ledger synthetic event pairs
// isolate reserve exhaustion and omission rollback without changing gameplay.
static DFWorld* history_world=nullptr;
static size_t history_before=0;
static bool history_observed=false,history_fault=false,history_saturation=false;
static void history_boundary(){
 auto* w=history_world;
 REQUIRE(w);
 if(history_saturation){
  const int target=w->index(5,3,4);
  meter::fail_after=0;
  w->history_event(1,target,7,0);w->history_event(5,target,7,0);
  w->history_event(1,target,7,0);
  REQUIRE(w->structuralEvents.size()==DFWorld::historyLimit&&w->historyOmitted>0);
  throw std::bad_alloc();
 }
 history_observed=w->structuralEvents.size()>history_before;
 if(history_fault){
  REQUIRE(history_observed);meter::fail_after=0;throw std::bad_alloc();
 }
}
static void history_rollback_contract(){
 const auto initial_live=meter::live;
 {
  DFConfig cfg{48,48,8,32,42};Owner w(df_create(&cfg),df_destroy);REQUIRE(w);
  prepare_public(w.get());
  uint32_t target=tile(5,3),stage=tile(6,3),recipe=7,id=0;
  REQUIRE(!df_enqueue_shared_group(w.get(),200,&target,&stage,&recipe,1,nullptr,0,&id));
  REQUIRE(!df_configure_automatic_shared_scheduler(w.get(),1,65536,65536)&&!df_configure_automatic_shared_lifecycle(w.get(),1));
  REQUIRE(!df_supply_structural_item(w.get(),4,1,1,4));
  global_shared_due_probe=history_boundary;bool tested=false;
  for(unsigned tick=0;tick<180&&!tested;++tick){
   const auto cp=image(w.get());history_world=w.get();history_before=w->structuralEvents.size();
   history_observed=false;REQUIRE(!df_step(w.get(),1));
   if(!history_observed||!history_before)continue;
   const auto expected=image(w.get());
   Owner q=cold_load(cp);REQUIRE(q&&q->ensure_history_index());
   const auto index=q->historySiteIndex;const auto indexed=q->historyIndexed;
   const auto capacity=q->structuralEvents.capacity();
   history_world=q.get();history_fault=true;
   REQUIRE(df_step(q.get(),1)==-3&&meter::fail_after==0);meter::fail_after=meter::no_fault;history_fault=false;
   REQUIRE(q->structuralEvents.capacity()>=capacity&&q->historyIndexed==indexed&&q->historySiteIndex==index&&image(q.get())==cp);
   REQUIRE(!df_step(q.get(),1)&&image(q.get())==expected&&audited(q.get()));
   tested=true;
  }
  REQUIRE(tested);
  for(size_t count:{DFWorld::historyLimit-2,DFWorld::historyLimit}){
   DFConfig c{16,16,8,4,42};Owner q(df_create(&c),df_destroy);REQUIRE(q);prepare_public(q.get());
   REQUIRE(!df_configure_automatic_shared_scheduler(q.get(),1,65536,65536));
   const int target=q->index(5,3,4);
   for(size_t j=0;j<count;j+=2){q->history_event(1,target,7,0);q->history_event(5,target,7,0);}
   const auto cp=image(q.get());Owner check=cold_load(cp);REQUIRE(check&&image(check.get())==cp);check.reset();
   REQUIRE(q->ensure_history_index());const auto capacity=q->structuralEvents.capacity();
   history_world=q.get();history_saturation=true;
   REQUIRE(df_step(q.get(),1)==-3&&meter::fail_after==0);meter::fail_after=meter::no_fault;history_saturation=false;
   REQUIRE(q->structuralEvents.capacity()>=capacity&&q->historyOmitted==0&&q->historyIndexed==count&&image(q.get())==cp);
   global_shared_due_probe=nullptr;
   REQUIRE(!df_step(q.get(),1)&&audited(q.get()));
   global_shared_due_probe=history_boundary;
  }
  global_shared_due_probe=nullptr;history_world=nullptr;
 }
 REQUIRE(meter::live==initial_live);
 std::printf("PASS Stage582 due history rollback real_append=1 near_full=1 full=1 indexed=1 noalloc_restore=1 retry=1 residual_bytes=0\n");
}
static void calibrate_history_allocation(){
 // Some STL implementations align large allocations manually and request
 // extra bytes from operator new. Measure the actual allocator request,
 // independently of the world snapshot and before measured workloads.
 constexpr size_t payload=DFWorld::historyLimit*sizeof(DFStructuralHistoryEvent);
 auto total=meter::total,calls=meter::calls,live=meter::live;
 {
  std::vector<DFStructuralHistoryEvent> events;
  events.reserve(DFWorld::historyLimit);
  REQUIRE(events.capacity()==DFWorld::historyLimit&&meter::calls-calls==1);
  const auto requested=meter::total-total;
  REQUIRE(requested>=payload&&requested-payload<=128);
  meter::history_allocator_overhead=requested-payload;
 }
 REQUIRE(meter::live==live);
 std::printf("history allocation calibration payload_bytes=%zu requested_bytes=%zu overhead_bytes=%zu allocations=1\n",
             payload,payload+meter::history_allocator_overhead,meter::history_allocator_overhead);
}
static void report_tick_parts(const char* mode){
 std::printf("tick chunk receipt workload=%s unchanged_detaches=%zu changed_detaches=%zu\n",mode,unchanged_detaches,changed_detaches);
 static const char* names[]={"outside_tick","setup","structural","rescue","fluid","thermal","growth_planning","worker_preparation","worker_update","final_reconciliation"};
 static_assert(sizeof(names)/sizeof(*names)==meter::tick_part_count);
 for(auto phase:{meter::tick,meter::replay}){
  const auto& parts=phase==meter::tick?meter::tick_parts:meter::replay_parts;
  size_t bytes=0,calls=0;
  for(unsigned i=0;i<meter::tick_part_count;++i){
   bytes+=parts[i].bytes;calls+=parts[i].calls;
   std::printf("tick subphase workload=%s scope=%s name=%s allocations=%zu requested_bytes=%zu\n",mode,phase==meter::tick?"ordinary":"replay",names[i],parts[i].calls,parts[i].bytes);
  }
  REQUIRE(calls==meter::phases[phase].calls&&bytes==meter::phases[phase].bytes);
 }
}
static void report_history(const char* mode){
 std::printf("rollback history signature workload=%s expected_reserve_bytes=%zu matching_allocations=%zu matching_bytes=%zu record_copy_bytes=%zu\n",
          mode,meter::history_expected,meter::history_matches,meter::history_match_bytes,meter::history_copy_bytes);
}

static void workload(){
 DFConfig cfg{48,48,8,32,42};Owner w(df_create(&cfg),df_destroy);REQUIRE(w);
 auto origin=image(w.get());REQUIRE(!df_journal_begin(w.get()));prepare_public(w.get());
 uint32_t targets[]={tile(5,3),tile(5,7)},stages[]={tile(6,3),tile(6,7)},recipes[]={11,7},id=0;
 REQUIRE(!df_enqueue_shared_group(w.get(),200,targets,stages,recipes,2,nullptr,0,&id)&&id==1);
 uint32_t t=tile(7,3),s=stages[0],r=7,dependency=1;
 REQUIRE(!df_enqueue_shared_group(w.get(),190,&t,&s,&r,1,&dependency,1,&id)&&id==2);
 REQUIRE(!df_configure_automatic_shared_scheduler(w.get(),1,32,65536)&&!df_configure_automatic_shared_lifecycle(w.get(),1));
 for(int x=1;x<=3;++x)REQUIRE(!df_supply_structural_item(w.get(),4,x,1,4));
 auto cp=image(w.get());Owner cold=cold_load(cp);REQUIRE(cold);
 uint32_t tick=0,reloads=0;bool migrated=false,done=false;
 for(;tick<500&&!done;){
  ++tick;step_once(w.get());step_once(cold.get());
  REQUIRE(audited(w.get())&&audited(cold.get())&&image(w.get())==image(cold.get()));
  uint32_t p[7]{},q[7]{};REQUIRE(df_copy_construction_project_info(w.get(),1,p,7)==7&&df_copy_construction_project_info(w.get(),2,q,7)==7);
  if(p[2]==2&&!migrated){
   REQUIRE(!df_migrate_completed_shared_staging(w.get(),1,tile(4,3))&&!df_migrate_completed_shared_staging(cold.get(),1,tile(4,3)));
   migrated=true;
  }
  if(tick%16==0){
   auto b=image(cold.get());Owner restored=cold_load(b);REQUIRE(restored);
   cold=std::move(restored);++reloads;
  }
  done=q[2]==2;
 }
 REQUIRE(done&&migrated&&reloads>=2);
 auto final=image(w.get());REQUIRE(final==image(cold.get()));
 auto count=df_journal_count(w.get());REQUIRE(count>0&&count<=768);
 std::vector<DFCommand> commands(size_t(count),DFCommand{});REQUIRE(df_journal_copy(w.get(),commands.data(),count)==count);
 Owner replay=replay_world(origin,commands,tick);
 REQUIRE(replay&&image(replay.get())==final&&audited(replay.get()));
 std::printf("native allocation workload tick=%u reloads=%u journal=%d\n",tick,reloads,count);
}
// Same starting config, group topology, supplies, fixed 24-tick horizon,
// paired saves/reloads/replay. Scheduler policy alone differs at admission.
// Subsequent authoritative trajectories may differ: not a timing benchmark.
static void matched_workload(unsigned credit){
 constexpr uint32_t horizon=24;
 DFConfig cfg{48,48,8,32,42};Owner w(df_create(&cfg),df_destroy);REQUIRE(w);
 auto origin=image(w.get());REQUIRE(!df_journal_begin(w.get()));prepare_public(w.get());
 uint32_t targets[]={tile(5,3),tile(5,7)},stages[]={tile(6,3),tile(6,7)},recipes[]={11,7},id=0;
 REQUIRE(!df_enqueue_shared_group(w.get(),200,targets,stages,recipes,2,nullptr,0,&id)&&id==1);
 if(credit)REQUIRE(!df_configure_automatic_shared_scheduler(w.get(),1,credit,credit)&&!df_configure_automatic_shared_lifecycle(w.get(),1));
 for(int x=1;x<=2;++x)REQUIRE(!df_supply_structural_item(w.get(),4,x,1,4));
 auto cp=image(w.get());Owner cold=cold_load(cp);REQUIRE(cold);
 for(uint32_t tick=1;tick<=horizon;++tick){
  step_once(w.get());step_once(cold.get());
  REQUIRE(audited(w.get())&&audited(cold.get())&&image(w.get())==image(cold.get()));
  if(tick%8==0){auto b=image(cold.get());Owner restored=cold_load(b);REQUIRE(restored);cold=std::move(restored);}
 }
 uint32_t q[7]{};REQUIRE(df_copy_shared_request_info(w.get(),1,q,7)==7);
 REQUIRE(credit>1?(q[6]==1u||q[6]==2u):q[6]==0u);
 uint32_t q2[7]{};REQUIRE(df_copy_shared_request_info(w.get(),2,q2,7)==7);
 REQUIRE(credit>1?(q2[6]==1u||q2[6]==2u):q2[6]==0u);
 auto final=image(w.get());REQUIRE(final==image(cold.get()));
 auto count=df_journal_count(w.get());REQUIRE(count>0&&count<=768);
 std::vector<DFCommand> commands(size_t(count),DFCommand{});REQUIRE(df_journal_copy(w.get(),commands.data(),count)==count);
 Owner replay=replay_world(origin,commands,horizon);
 REQUIRE(replay&&image(replay.get())==final&&audited(replay.get()));
 std::printf("native allocation matched credit=%u ticks=%u reloads=3 request_state=%u journal=%d exact_replay=1\n",credit,horizon,q[6],count);
}
struct Profile {
 std::size_t start_calls=meter::calls,start_total=meter::total,start_live=meter::live,start_frees=meter::releases;
 Profile(){meter::reset_phases();reset_chunk_receipts();backups=boundaries=deferred=0;meter::peak=meter::live;}
 void report(const char* label,unsigned due,unsigned expected_deferred){
  static const char* names[]={"other","save_size","save_buffer","save","load","ordinary_tick","due_rollback_prepare","automatic_boundary","audit","replay_inclusive"};
  static_assert(sizeof(names)/sizeof(*names)==meter::phase_count);
  std::size_t calls=0,bytes=0;
  for(unsigned i=0;i<meter::phase_count;++i){
   auto p=meter::phases[i];calls+=p.calls;bytes+=p.bytes;
   std::printf("phase workload=%s name=%s allocations=%zu requested_bytes=%zu\n",label,names[i],p.calls,p.bytes);
  }
  REQUIRE(calls==meter::calls-start_calls&&bytes==meter::total-start_total);
  REQUIRE(meter::live==start_live&&calls==meter::releases-start_frees&&meter::peak-start_live<=64u*1024u*1024u);
  REQUIRE(backups==due&&boundaries==due&&deferred<=due);
  if(expected_deferred!=UINT32_MAX)REQUIRE(deferred==expected_deferred);
  REQUIRE(meter::phases[meter::save_buffer].bytes>0&&meter::phases[meter::save].bytes>0&&meter::phases[meter::load].bytes>0&&meter::phases[meter::replay].bytes>0);
  REQUIRE(bool(meter::phases[meter::rollback].calls)==bool(due));
  report_history(label);report_tick_parts(label);
  std::printf("PASS Stage582 native allocation phase profile workload=%s allocations=%zu requested_bytes=%zu peak_increment_bytes=%zu due_backups=%u automatic_boundaries=%u deferred=%u residual_bytes=0\n",label,calls,bytes,meter::peak-start_live,backups,boundaries,deferred);
 }
};
// Maximum supported world, populated and deep save feature stack. The
// preallocated caller destination and world are excluded from incremental
// save-body peak. Two identical saves of the same live world, then a cold
// roundtrip, are compared to the raw first save in fixed-size file chunks.
// No large corpus copy or extra temporary vector is part of the measurement.
static void match_maximum_file(const char* path,const uint8_t* data,uint32_t size){
 auto f=std::fopen(path,"rb");REQUIRE(f);
 uint8_t chunk[65536];
 for(size_t at=0;at<size;){
  const auto n=std::min<size_t>(sizeof(chunk),size-at);
  REQUIRE(std::fread(chunk,1,n,f)==n&&std::equal(chunk,chunk+n,data+at));at+=n;
 }
 REQUIRE(std::fgetc(f)==EOF&&!std::ferror(f)&&std::fclose(f)==0);
}
static void maximum_save_contract(const char* path){
 const auto initial_live=meter::live;
 DFConfig config{256,256,64,4,42};
 Owner world(df_create(&config),df_destroy);REQUIRE(world);
 prepare_public(world.get());
 uint32_t n=0;REQUIRE(!df_save_size(world.get(),&n)&&n>100u*1024u*1024u&&n<256u*1024u*1024u);
 std::vector<uint8_t> out(size_t(n)+2,0xa5);
 auto live=meter::live;
 REQUIRE(df_save(world.get(),out.data()+1,n-1)==-1&&meter::live==live);
 REQUIRE(std::all_of(out.begin(),out.end(),[](uint8_t b){return b==0xa5;}));
 size_t bytes=0,peak=0,allocations=0,frees=0;
 constexpr size_t limit=1024ull*1024ull*1024ull;
 for(unsigned run=0;run<2;++run){
  const auto before=meter::live,total=meter::total,calls=meter::calls,releases=meter::releases;
  meter::peak=before;
  REQUIRE(!df_save(world.get(),out.data()+1,n));
  REQUIRE(meter::live==before&&meter::calls-calls==meter::releases-releases&&meter::peak-before<=limit);
  bytes+=meter::total-total;allocations+=meter::calls-calls;frees+=meter::releases-releases;
  peak=std::max(peak,meter::peak-before);
  REQUIRE(out.front()==0xa5&&out.back()==0xa5);
  if(!run){
   auto f=std::fopen(path,"wb");REQUIRE(f&&std::fwrite(out.data()+1,1,n,f)==n&&std::fclose(f)==0);
  }else match_maximum_file(path,out.data()+1,n);
 }
 world.reset();
 world.reset(df_load(out.data()+1,n));REQUIRE(world);
 uint32_t cold_size=0;REQUIRE(!df_save_size(world.get(),&cold_size)&&cold_size==n);
 std::fill(out.begin()+1,out.end()-1,0x5a);
 const auto cold_live=meter::live;
 REQUIRE(!df_save(world.get(),out.data()+1,n)&&meter::live==cold_live&&out.front()==0xa5&&out.back()==0xa5);
 match_maximum_file(path,out.data()+1,n);
 world.reset();std::vector<uint8_t>().swap(out);
 REQUIRE(meter::live==initial_live&&allocations==frees&&bytes>0);
 std::printf("PASS Stage582 maximum save workspace cells=4194304 population=4 save_bytes=%u runs=2 requested_bytes=%zu allocations=%zu frees=%zu peak_increment_bytes=%zu limit_bytes=%zu residual_bytes=0 short_buffer=1 canaries=1 repeat_exact=1 cold_roundtrip=1\n",n,bytes,allocations,frees,peak,limit);
}
int main(int argc,char** argv){
 if(argc==3&&std::strcmp(argv[1],"--maximum")==0){maximum_save_contract(argv[2]);return 0;}
 REQUIRE(argc==1||argc==2);
 if(argc==2){corpus=std::fopen(argv[1],"wb");REQUIRE(corpus);}
 calibrate_history_allocation();
 legacy_save_contract();
 {auto file=corpus;corpus=nullptr;history_rollback_contract();corpus=file;}
 global_shared_tick_phase_probe=tick_phase;
 global_shared_due_backup_probe=after_backup;
 global_shared_due_probe=before_selection;
 global_shared_auto_work_probe=after_selection;

 // Run the identical workload once before establishing the baseline so
 // one-time runtime/native initialization is not confused with retention.
 workload();
 auto baseline=meter::live,begin_calls=meter::calls,begin_frees=meter::releases,begin_total=meter::total;
 meter::peak=baseline;
 meter::reset_phases();reset_chunk_receipts();backups=boundaries=deferred=0;
 constexpr std::size_t max_delta=64u*1024u*1024u;
 for(int run=0;run<2;++run){workload();REQUIRE(meter::live==baseline&&meter::peak-baseline<=max_delta);}
 REQUIRE(meter::calls>begin_calls&&meter::calls-begin_calls==meter::releases-begin_frees);
 std::printf("PASS Stage582 native ordinary allocation scope runs=2 baseline_bytes=%zu peak_increment_bytes=%zu limit_bytes=%zu residual_bytes=%zu allocations=%zu frees=%zu total_requested_bytes=%zu scope=ordinary_cpp_new_delete\n",baseline,meter::peak-baseline,max_delta,meter::live-baseline,meter::calls-begin_calls,meter::releases-begin_frees,meter::total-begin_total);
 std::size_t full_calls=0,full_bytes=0;
 for(const auto& p:meter::phases){full_calls+=p.calls;full_bytes+=p.bytes;}
 REQUIRE(full_calls==meter::calls-begin_calls&&full_bytes==meter::total-begin_total);
 // The full lifecycle workload includes 328 independently observed due ticks.
 REQUIRE(backups==328&&boundaries==328);
 report_history("full_two_runs");report_tick_parts("full_two_runs");
 static const char* full_names[]={"other","save_size","save_buffer","save","load","ordinary_tick","due_rollback_prepare","automatic_boundary","audit","replay_inclusive"};
 for(unsigned i=0;i<meter::phase_count;++i)std::printf("phase workload=full_two_runs name=%s allocations=%zu requested_bytes=%zu\n",full_names[i],meter::phases[i].calls,meter::phases[i].bytes);
 std::printf("PASS Stage582 native allocation phase profile workload=full_two_runs allocations=%zu requested_bytes=%zu due_backups=%u automatic_boundaries=%u deferred=%u residual_bytes=0\n",full_calls,full_bytes,backups,boundaries,deferred);
 {Profile p;matched_workload(0);p.report("disabled",0,0);}
 {Profile p;matched_workload(65536);p.report("ample",48,UINT32_MAX);}
 {Profile p;matched_workload(1);p.report("deferred",48,48);}
 if(corpus){REQUIRE(std::fclose(corpus)==0);std::printf("PASS Stage582 save envelope corpus records=%u\n",corpus_records);}

}
