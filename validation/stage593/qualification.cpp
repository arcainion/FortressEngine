#if defined(_WIN32) && defined(FE_STAGE593_STACK_DIAGNOSTIC)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#endif
#define FE_GLOBAL_SHARED_FAULT_TRACE
#define FE_STAGE584_NO_MAIN
#include "../stage584/qualification.cpp"

#if defined(_WIN32) && defined(FE_STAGE593_STACK_DIAGNOSTIC)
#include <windows.h>
#include <dbghelp.h>
#pragma comment(lib,"Dbghelp.lib")
// Record the first failing array allocation before raising bad_alloc.
// Fixed storage and raw stack capture: no C++ heap usage in the capture.
static void* allocation_frames[48]{};
static USHORT allocation_depth=0;
static const char* allocation_phase=nullptr;
static long allocation_point=-1;
static void stage593_capture_array()noexcept{
 if(!(forbid_alloc||fail_after==0)||allocation_depth)return;
 allocation_phase=lifecycle_fault_phase;allocation_point=lifecycle_fault_point;
 allocation_depth=CaptureStackBackTrace(0,48,allocation_frames,nullptr);
}
static void stage593_reset_stack()noexcept{allocation_depth=0;allocation_phase=nullptr;allocation_point=-1;}
static void stage593_dump_stack(const char* name,void** frames,USHORT depth,bool symbols)noexcept{
 const DWORD64 base=reinterpret_cast<DWORD64>(GetModuleHandleW(nullptr));
 HANDLE process=GetCurrentProcess();
 for(USHORT i=0;i<depth;++i){
  const DWORD64 address=reinterpret_cast<DWORD64>(frames[i]);
  alignas(SYMBOL_INFO) unsigned char storage[sizeof(SYMBOL_INFO)+MAX_SYM_NAME]{};
  auto info=reinterpret_cast<SYMBOL_INFO*>(storage);info->SizeOfStruct=sizeof(SYMBOL_INFO);info->MaxNameLen=MAX_SYM_NAME;
  DWORD64 disp=0;
  std::fprintf(stderr,"STACK %s %u pc=%llx image_relative=%llx",name,unsigned(i),static_cast<unsigned long long>(address),static_cast<unsigned long long>(address>=base?address-base:0));
  if(symbols&&SymFromAddr(process,address,&disp,info)){
   std::fprintf(stderr," symbol=%s+%llx",info->Name,static_cast<unsigned long long>(disp));
   IMAGEHLP_LINE64 line{};line.SizeOfStruct=sizeof(line);DWORD offset=0;
   if(SymGetLineFromAddr64(process,address,&offset,&line))std::fprintf(stderr," file=%s:%lu",line.FileName,static_cast<unsigned long>(line.LineNumber));
  }
  std::fputc('\n',stderr);
 }
}
static void stage593_termination_stack()noexcept{
 void* frames[48]{};USHORT depth=CaptureStackBackTrace(0,48,frames,nullptr);
 // Injection remains armed until entry to terminate; disable only for
 // postmortem symbolization, never to allow the operation to continue.
 fail_after=-1;forbid_alloc=false;
 SymSetOptions(SYMOPT_DEFERRED_LOADS|SYMOPT_UNDNAME|SYMOPT_LOAD_LINES);
 HANDLE process=GetCurrentProcess();bool symbols=SymInitialize(process,nullptr,TRUE)!=FALSE;
 std::fprintf(stderr,"STACK_RECEIPT array_frames=%u phase=%s point=%ld symbols=%d\n",unsigned(allocation_depth),allocation_phase?allocation_phase:"none",allocation_point,int(symbols));
 stage593_dump_stack("allocation",allocation_frames,allocation_depth,symbols);
 stage593_dump_stack("terminate",frames,depth,symbols);
 if(symbols)SymCleanup(process);
 std::fflush(stderr);
}
#else
static void stage593_capture_array()noexcept{}
static void stage593_reset_stack()noexcept{}
static void stage593_termination_stack()noexcept{}
#endif

// Explicitly route array allocations through the inherited fault injector.
// Do not depend on the platform CRT's default new[] forwarding behaviour.
// Scoped, allocation-free accounting of actual array requests and lifetimes.
// Enabled only in the maximum-world probe, not other qualification modes.
struct Stage593ScratchMeter {
 struct Entry {void* ptr=nullptr;size_t bytes=0;};
 Entry entries[8]{};
 size_t attempts=0,successful=0,total=0,live=0,peak=0;
 bool overflow=false;
 void request()noexcept{++attempts;}
 void allocated(void* p,size_t bytes)noexcept{
  ++successful;total+=bytes;live+=bytes;peak=std::max(peak,live);
  for(auto& e:entries)if(!e.ptr){e={p,bytes};return;}
  overflow=true;
 }
 void released(void* p)noexcept{for(auto& e:entries)if(e.ptr&&e.ptr==p){live-=e.bytes;e={};return;}}
};
static Stage593ScratchMeter* stage593_meter=nullptr;
void* operator new[](std::size_t n){
 stage593_capture_array();
 if(stage593_meter)stage593_meter->request();
 void* p=::operator new(n);
 if(stage593_meter)stage593_meter->allocated(p,n);
 return p;
}
void operator delete[](void* p) noexcept{if(stage593_meter)stage593_meter->released(p);::operator delete(p);}
void operator delete[](void* p,std::size_t n) noexcept{if(stage593_meter)stage593_meter->released(p);::operator delete(p,n);}

static int stage593_history(){
 DFConfig cfg{48,48,8,4,42};World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();auto origin=snap(n);
 CHECK(!origin.empty()&&!df_journal_begin(n)&&stage584_modes(n)&&!enable_shared_staging(n));
 int z=n->dwarves[0].z;std::vector<SharedGroupSite> sites;
 for(int y=3;y<45&&sites.size()<65;y+=3)for(int x=3;x<44&&sites.size()<65;x+=4){
  int t=n->index(x,y,z),a=n->index(x+1,y,z);
  if(!construction_pair_preflight(n,t,a,7,false,false))sites.push_back({t,a,7});
 }
 CHECK(sites.size()==65);
 uint32_t id=0;auto start=std::chrono::steady_clock::now();
 for(uint32_t k=1;k<=126;++k){
  CHECK(!enqueue_shared_group(n,k%256,sites.data(),32,nullptr,0,&id)&&id==k&&!cancel_shared_group(n,id)&&stage584_clean(n));
  if(k%32==0)std::cout<<"Stage593 history projects="<<k<<" requests="<<n->sharedStaging->records().size()<<"\n";
 }
 CHECK(!enqueue_shared_group(n,20,sites.data(),32,nullptr,0,&id)&&id==127);
 CHECK(!enqueue_shared_group(n,200,sites.data()+32,32,nullptr,0,&id)&&id==128);
 CHECK(n->sharedStaging->records().size()==4096&&n->sharedStaging->next_id()==4097&&n->constructionProjects->next_id()==129);
 auto cp=snap(n);auto j=journal_of(n);uint32_t bad=999;
 CHECK(enqueue_shared_group(n,255,sites.data()+64,1,nullptr,0,&bad)==-2&&bad==999&&snap(n)==cp&&command_equal(journal_of(n),j));
 World clone(df_load(cp.data(),uint32_t(cp.size())),df_destroy);CHECK(clone&&snap(clone.get())==cp);
 SharedSelectionStats stats;size_t begin=scalar_allocations;auto winner=next_global_shared_group(n,&stats);size_t allocations=scalar_allocations-begin;
 CHECK(winner==128&&next_global_shared_group(clone.get())==winner&&allocations==0&&stats.historyVisits==8192&&stats.projectVisits==256&&stats.physicalChecks==64&&stats.leasedStages==0&&snap(n)==cp);
 std::cout<<"Stage593 full_history selection winner="<<winner<<" history_visits="<<stats.historyVisits<<" project_visits="<<stats.projectVisits<<" physical_checks="<<stats.physicalChecks<<" scalar_allocations="<<allocations<<" save_bytes="<<cp.size()<<"\n";
 // Measure full-history guard and selection overhead with a real admitted
 // registry. Keep the receipt through acquisition to exercise the guard.
 auto receipt=std::make_unique<GlobalSelectionContinuation>();
 uint32_t selected=global_shared_selection_deferred;size_t slices=0,work=0;double maxSlice=0;
 const auto selectStart=std::chrono::steady_clock::now();
 while(selected==global_shared_selection_deferred&&slices<1000){
  DFWorld::GlobalSupportBudget b(257);auto t=std::chrono::steady_clock::now();
  selected=resume_owned_global_selection(n,*receipt,b);
  maxSlice=std::max(maxSlice,std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t).count());
  CHECK(b.used<=257);if(selected==global_shared_selection_deferred)CHECK(b.deferred&&b.used==257);
  work+=b.used;++slices;
 }
 CHECK(selected==128&&receipt->stats.historyVisits==8192&&receipt->stats.projectVisits==256&&receipt->stats.physicalChecks==64&&!receipt->scratch_bytes()&&snap(n)==cp);
 double totalMs=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-selectStart).count();
 double guardMax=0,guardTotal=0;
 for(int i=0;i<20;++i){DFWorld::GlobalSupportBudget zero(0);auto t=std::chrono::steady_clock::now();CHECK(resume_owned_global_selection(n,*receipt,zero)==128&&!zero.used);double ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t).count();guardMax=std::max(guardMax,ms);guardTotal+=ms;}
 auto acquireStart=std::chrono::steady_clock::now();
 CHECK(!acquire_owned_global_selection(n,*receipt,128));
 double acquireMs=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-acquireStart).count();
 std::cout<<"Stage593 history owned_selection requests=4096 projects=128 slices="<<slices<<" work="<<work<<" metadata_bytes="<<sizeof(GlobalSelectionContinuation)<<" max_slice_ms="<<maxSlice<<" total_ms="<<totalMs<<" terminal_guard_mean_ms="<<guardTotal/20<<" terminal_guard_max_ms="<<guardMax<<" acquisition_ms="<<acquireMs<<"\n";
 CHECK(!acquire_shared_group(clone.get(),128,true)&&next_global_shared_group(n)==127);
 CHECK(!acquire_shared_group(n,127,true)&&!acquire_shared_group(clone.get(),127,true)&&n->structuralWorkshops.size()==64&&next_global_shared_group(n)==0&&snap(n)==snap(clone.get()));
 CHECK(!cancel_shared_group(n,128)&&!cancel_shared_group(clone.get(),128)&&!cancel_shared_group(n,127)&&!cancel_shared_group(clone.get(),127));
 CHECK(n->structuralWorkshops.empty()&&n->s.tick==0&&n->sharedStaging->records().size()==4096&&next_global_shared_group(n)==0&&stage584_clean(n)&&snap(n)==snap(clone.get())&&checkpoint(n)&&replay_equal(n,origin));
 // The standalone request decoder permits a terminal repeated target;
 // the cross-registry audit must reject it even with a correct checksum.
 auto b=snap(n);auto get32=[&](size_t at){return uint32_t(b[at])|(uint32_t(b[at+1])<<8)|(uint32_t(b[at+2])<<16)|(uint32_t(b[at+3])<<24);};
 auto put32=[&](size_t at,uint32_t v){for(int i=0;i<4;++i)b[at+i]=uint8_t(v>>(8*i));};
 CHECK(get32(4)==174);size_t shared=20+size_t(get32(12))*4;
 put32(shared+(4+7+2)*4,get32(shared+(4+2)*4));put32(b.size()-4,checksum(b.data(),b.size()-4));
 World invalid(df_load(b.data(),uint32_t(b.size())),df_destroy);CHECK(!invalid);
 double ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
 std::cout<<"PASS Stage593 history requests=4096 projects=128 peak_worksites=64 overflow=PASS historical_duplicate=PASS replay=PASS elapsed_ms="<<ms<<" peak_bytes="<<peak_rss()<<"\n";return 0;
}
static int stage593_indirect(){
 DFConfig cfg{24,24,8,4,42};World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();auto origin=snap(n);
 CHECK(!origin.empty()&&!df_journal_begin(n)&&stage584_modes(n)&&!enable_shared_staging(n));
 const int target=2395,stage=2396;auto p=n->pos(target);
 // Excavate one level below the soil immediately supporting the target.
 // The soil remains connected laterally to the adjacent intact rock.
 CHECK(!df_fluid_excavate(n,p[0],p[1],p[2]-2));
 CHECK(!n->direct_infrastructure_proof(target,11)&&n->infrastructure_supported(target,11)&&n->global_infrastructure_supported(target,11));
 const SharedGroupSite sites[]={{2379,2380,7},{target,stage,11}};
 uint32_t id=0;CHECK(!enqueue_shared_group(n,1,sites,2,nullptr,0,&id)&&id==1);
 auto cp=snap(n);auto restore=[&](){return World(df_load(cp.data(),uint32_t(cp.size())),df_destroy);};
 // Independent cold boundary probes: require the first allocation to
 // propagate as bad_alloc, with no publication or journal mutation.
 auto boundary=[&](const char* phase,auto query){
  World probe=restore();if(!probe||snap(probe.get())!=cp||df_journal_begin(probe.get()))return false;
  bool caught=false;
  stage593_reset_stack();
  FE_GLOBAL_SHARED_SITE("boundary_entry");
  arm_lifecycle_fault(phase,0);
  try{query(probe.get());}catch(const std::bad_alloc&){caught=true;}catch(...){disarm_lifecycle_fault();return false;}
  disarm_lifecycle_fault();
  bool ok=caught&&snap(probe.get())==cp&&df_journal_count(probe.get())==0&&stage584_clean(probe.get())&&next_global_shared_group(probe.get())==id;
  if(ok)std::cout<<"Stage593 boundary "<<phase<<" allocation0=PASS\n";
  return ok;
 };
 // Compare the legacy and global admission predicates without a fault
 // on independent cold restores; neither may modify canonical state.
 {
  World legacy=restore(),global=restore();CHECK(legacy&&global);
  CHECK(!construction_pair_preflight(legacy.get(),target,stage,11,false,false,false));
  CHECK(!construction_pair_preflight(global.get(),target,stage,11,false,false,true));
  CHECK(legacy->staircase_supported(target)&&global->global_staircase_supported(target));
  CHECK(!construction_pair_preflight(legacy.get(),target,stage,8,false,false,false));
  CHECK(!construction_pair_preflight(global.get(),target,stage,8,false,false,true));
  CHECK(snap(legacy.get())==cp&&snap(global.get())==cp&&stage584_clean(legacy.get())&&stage584_clean(global.get()));
  CHECK(construction_pair_preflight(global.get(),target,target,11,false,false,true)==-2);
  CHECK(construction_pair_preflight(global.get(),-1,stage,11,false,false,true)==-1&&snap(global.get())==cp);
 }
 CHECK(boundary("indirect_ground_query",[&](DFWorld* q){(void)q->global_graph_grounded(q->neighbors(target)[4]);}));
 CHECK(boundary("indirect_infrastructure_query",[&](DFWorld* q){(void)q->global_infrastructure_supported(target,11);}));
 CHECK(boundary("indirect_staircase_query",[&](DFWorld* q){(void)q->global_staircase_supported(target);}));
 // The status boundary must not turn allocation failure into a semantic
 // rejection or silently skip a more eligible project.
 auto status_boundary=[&](const char* phase,auto query){
  World probe=restore();if(!probe||snap(probe.get())!=cp||df_journal_begin(probe.get()))return false;
  stage593_reset_stack();
  FE_GLOBAL_SHARED_SITE("boundary_entry");
  arm_lifecycle_fault(phase,0);bool ok=query(probe.get());disarm_lifecycle_fault();
  ok=ok&&snap(probe.get())==cp&&df_journal_count(probe.get())==0&&stage584_clean(probe.get())&&next_global_shared_group(probe.get())==id;
  if(ok)std::cout<<"Stage593 boundary "<<phase<<" allocation0=PASS\n";
  return ok;
 };
 CHECK(status_boundary("indirect_ground_status",[&](DFWorld* q){bool failed=false;return !q->global_graph_grounded(q->neighbors(target)[4],&failed)&&failed;}));
 CHECK(status_boundary("indirect_infrastructure_status",[&](DFWorld* q){bool failed=false;return !q->global_infrastructure_supported(target,11,&failed)&&failed;}));
 CHECK(status_boundary("indirect_staircase_query_status",[&](DFWorld* q){bool failed=false;return !q->global_staircase_supported(target,&failed)&&failed;}));
 CHECK(status_boundary("indirect_raw_preflight",[&](DFWorld* q){return construction_pair_preflight(q,target,stage,11,false,false,true)==-3;}));
 CHECK(status_boundary("indirect_staircase_preflight",[&](DFWorld* q){return construction_pair_preflight(q,target,stage,8,false,false,true)==-3;}));
 CHECK(status_boundary("indirect_preflight_status",[&](DFWorld* q){return global_pair_preflight(q,target,stage,11)==-3;}));
 CHECK(status_boundary("indirect_staircase_status",[&](DFWorld* q){return global_pair_preflight(q,target,stage,8)==-3;}));
 CHECK(status_boundary("indirect_selection_status",[](DFWorld* q){bool failed=false;return next_global_shared_group(q,nullptr,&failed)==global_shared_selection_failed&&failed;}));
 CHECK(status_boundary("indirect_group_selection",[](DFWorld* q){return next_global_shared_group(q)==global_shared_selection_failed;}));
 // The ordinary success and idle outcomes must clear a stale failure flag.
 {
  World probe=restore();CHECK(probe);bool failed=true;
  CHECK(next_global_shared_group(probe.get(),nullptr,&failed)==id&&!failed);
  CHECK(!cancel_shared_group(probe.get(),id));failed=true;
  CHECK(next_global_shared_group(probe.get(),nullptr,&failed)==0&&!failed&&stage584_clean(probe.get()));
 }
 // Lower-priority directly supported project must not become winner
 // when the earlier indirect candidate cannot allocate its frontier.
 {
  World competing=restore();CHECK(competing);
  const SharedGroupSite fallback[]={{2429,2430,7}};uint32_t second=0;
  CHECK(!enqueue_shared_group(competing.get(),0,fallback,1,nullptr,0,&second)&&second==2);
  CHECK(next_global_shared_group(competing.get())==id);
  auto before=snap(competing.get());CHECK(!df_journal_begin(competing.get()));
  bool failed=false;stage593_reset_stack();arm_lifecycle_fault("indirect_competing_selection",0);
  auto winner=next_global_shared_group(competing.get(),nullptr,&failed);disarm_lifecycle_fault();
  CHECK(winner==global_shared_selection_failed&&failed&&snap(competing.get())==before&&!df_journal_count(competing.get())&&stage584_clean(competing.get())&&next_global_shared_group(competing.get())==id);
  stage593_reset_stack();arm_lifecycle_fault("indirect_competing_default_selection",0);
  winner=next_global_shared_group(competing.get());disarm_lifecycle_fault();
  CHECK(winner==global_shared_selection_failed&&snap(competing.get())==before&&!df_journal_count(competing.get())&&stage584_clean(competing.get()));
  // Exercise the actual mutating entry point for BOTH candidates, not just
  // the selector. Neither may receive a worksite under operational failure.
  for(uint32_t candidate:{id,second}){
   stage593_reset_stack();arm_lifecycle_fault("indirect_competing_acquire",0);
   int rc=acquire_shared_group(competing.get(),candidate,true);disarm_lifecycle_fault();
   CHECK(rc==-3&&snap(competing.get())==before&&!df_journal_count(competing.get())&&competing->structuralWorkshops.empty()&&stage584_clean(competing.get())&&next_global_shared_group(competing.get())==id);
  }
  CHECK(acquire_shared_group(competing.get(),second,true)==-2&&snap(competing.get())==before&&!df_journal_count(competing.get()));
  CHECK(!acquire_shared_group(competing.get(),id,true)&&stage584_clean(competing.get())&&checkpoint(competing.get())&&replay_equal(competing.get(),before));
  std::cout<<"Stage593 allocation failure lower_priority_fallback=BLOCKED selection_sentinel=PASS both_acquisitions=REJECTED retry_replay=PASS\n";
 }
 World control=restore();CHECK(control&&snap(control.get())==cp&&!df_journal_begin(control.get()));
 size_t start=scalar_allocations;int rc=acquire_shared_group(control.get(),id,true);size_t count=scalar_allocations-start;
 CHECK(!rc&&count>0&&stage584_clean(control.get()));
 auto expected=snap(control.get());auto expectedJournal=journal_of(control.get());size_t rejected=0,committed=0;
 for(size_t k=0;k<count;++k){
  World test=restore();CHECK(test&&snap(test.get())==cp&&!df_journal_begin(test.get()));
  stage593_reset_stack();
  arm_lifecycle_fault("indirect_global_acquire",long(k));rc=acquire_shared_group(test.get(),id,true);disarm_lifecycle_fault();
  if(rc){CHECK(rc==-3&&snap(test.get())==cp&&df_journal_count(test.get())==0&&stage584_clean(test.get())&&next_global_shared_group(test.get())==id);++rejected;CHECK(!acquire_shared_group(test.get(),id,true));}
  else ++committed;
  CHECK(snap(test.get())==expected&&command_equal(journal_of(test.get()),expectedJournal)&&stage584_clean(test.get()));
 }
 CHECK(rejected>0&&rejected+committed==count&&checkpoint(control.get())&&replay_equal(control.get(),cp));
 CHECK(!acquire_shared_group(n,id,true)&&!df_activate_construction_project(n,id));
 int z=n->dwarves[0].z;
 CHECK(!df_supply_structural_item(n,4,1,1,z)&&!df_supply_structural_item(n,4,2,1,z));
 for(int t=0;t<500&&!(stage584_built(n,2379,7)&&stage584_built(n,target,11));++t)CHECK(!df_step(n,1)&&stage584_clean(n));
 int u=0,v=0;CHECK(stage584_built(n,2379,7,&u)&&stage584_built(n,target,11,&v)&&u!=v&&(u==1||v==1)&&(u==2||v==2)&&!df_complete_construction_project(n,id)&&checkpoint(n)&&replay_equal(n,origin));
 std::cout<<"Stage593 preflight differential legacy_global=PASS staircase=PASS invalid_geometry=PASS invalid_bounds=PASS\n";
 std::cout<<"PASS Stage593 indirect allocations="<<count<<" rejected="<<rejected<<" committed="<<committed<<" reference_support=PASS physical_build=PASS original_kits=2 replay=PASS tick="<<n->s.tick<<"\n";return 0;
}
// Experimental receipt publication differential helper. Separate
// selection and admission budgets; no synchronous fallback.
static bool stage593_receipt_publish(DFWorld* n,uint32_t expected,size_t cap=17){
 using Budget=DFWorld::GlobalSupportBudget;
 uint32_t selected=global_shared_selection_deferred;size_t slices=0;
 while(selected==global_shared_selection_deferred&&slices<200000){
  Budget b(cap);selected=advance_world_scheduler(n,b);++slices;
  if(b.used>cap||(selected==global_shared_selection_deferred&&(!b.deferred||b.used!=cap)))return false;
 }
 if(selected!=expected||!n->schedulerStorage.selection||n->schedulerStorage.selection->scratch_bytes())return false;
 int rc=-4;slices=0;
 while(rc==-4&&slices<200000){
  Budget b(cap);rc=resume_world_scheduler_acquisition(n,expected,b);++slices;
  if(b.used>cap||(rc==-4&&(!b.deferred||b.used!=cap)))return false;
 }
 return rc==0&&!n->schedulerStorage.selection;
}
static int stage593_contention(bool receipt=false){
 DFConfig cfg{24,24,8,8,42};World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();auto origin=snap(n);
 CHECK(!origin.empty()&&!df_journal_begin(n)&&stage584_modes(n)&&!enable_shared_staging(n));
 const std::array<int,8> targets{{2379,2383,2387,2391,2395,2429,2433,2437}};
 for(int batch=0;batch<4;++batch){
  SharedGroupSite root[2],peer[2];
  for(int i=0;i<2;++i){int k=batch*2+i;root[i]={targets[k],targets[k]+1,7+k};peer[i]={targets[k]+2,targets[k]+1,7};}
  uint32_t a=0,b=0;
  CHECK(!enqueue_shared_group(n,240-60*batch,root,2,nullptr,0,&a)&&a==uint32_t(2*batch+1));
  CHECK(!enqueue_shared_group(n,230-60*batch,peer,2,nullptr,0,&b)&&b==a+1);
 }
 auto cp=snap(n);World clone(df_load(cp.data(),uint32_t(cp.size())),df_destroy);CHECK(clone&&snap(clone.get())==cp);
 std::set<int> uids;int z=n->dwarves[0].z;auto start=std::chrono::steady_clock::now();
 for(int batch=0;batch<4;++batch)for(int side=0;side<2;++side){
  uint32_t id=uint32_t(2*batch+side+1);SharedSelectionStats stats;
  CHECK(next_global_shared_group(n,&stats)==id&&next_global_shared_group(clone.get())==id);
  CHECK((receipt?stage593_receipt_publish(n,id):!acquire_shared_group(n,id,true))&&!acquire_shared_group(clone.get(),id,true)&&snap(n)==snap(clone.get())&&!df_activate_construction_project(n,id)&&!df_activate_construction_project(clone.get(),id));
  for(int i=0;i<2;++i)CHECK(!df_supply_structural_item(n,4,1+i,1,z)&&!df_supply_structural_item(clone.get(),4,1+i,1,z));
  auto complete=[&](DFWorld* q){for(int i=0;i<2;++i){int k=2*batch+i;if(!stage584_built(q,targets[k]+2*side,side?7:7+k))return false;}return true;};
  for(int t=0;t<500&&!complete(n);++t)CHECK(!df_step(n,1)&&!df_step(clone.get(),1)&&stage584_clean(n)&&snap(n)==snap(clone.get()));
  CHECK(complete(n)&&complete(clone.get())&&!df_complete_construction_project(n,id)&&!df_complete_construction_project(clone.get(),id));
  for(int i=0;i<2;++i){int k=batch*2+i,uid=0;CHECK(stage584_built(n,targets[k]+2*side,side?7:7+k,&uid)&&uids.insert(uid).second);
   if(!side){uint32_t request=uint32_t(batch*4+i+1);CHECK(!migrate_completed_shared_staging(n,request,targets[k]-1)&&!migrate_completed_shared_staging(clone.get(),request,targets[k]-1));}
  }
  CHECK(stage584_clean(n)&&snap(n)==snap(clone.get())&&checkpoint(n));
  std::cout<<"Stage593 service project="<<id<<" tick="<<n->s.tick<<" distinct_uids="<<uids.size()<<" history_visits="<<stats.historyVisits<<" physical_checks="<<stats.physicalChecks<<"\n";
 }
 CHECK(uids.size()==16&&n->items.size()==16&&next_global_shared_group(n)==0&&stage584_clean(n)&&snap(n)==snap(clone.get())&&replay_equal(n,origin));
 double ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
 std::cout<<"PASS Stage593 "<<(receipt?"receipt_contention":"contention")<<" projects=8 recipes=8 distinct_kits=16 migrations=8 checkpoint_replay=PASS tick="<<n->s.tick<<" elapsed_ms="<<ms<<" peak_bytes="<<peak_rss()<<"\n";return 0;
}
// Differential topology microfixtures. Direct edits below are confined to
// fresh, disposable worlds; they deliberately do not claim legal lifecycle,
// provenance, persistence or replay. The public-command fixture is separate.
static bool stage593_support_case(DFWorld* n,int target,int recipe,bool expected,const char* label,size_t& faults){
 const bool reference=n->infrastructure_supported(target,recipe);
 if(reference!=expected||n->direct_infrastructure_proof(target,recipe))return false;
 const auto revision=n->tiles.mutationRevision;
 const auto cacheHits=n->groundCacheHits,cacheMisses=n->groundCacheMisses;
 const auto worksites=n->structuralWorkshops.size(),targets=n->constructionTargets.size();
 auto unchanged=[&](){return n->tiles.mutationRevision==revision&&n->groundCacheHits==cacheHits&&n->groundCacheMisses==cacheMisses&&n->structuralWorkshops.size()==worksites&&n->constructionTargets.size()==targets;};
 bool failed=false;size_t start=scalar_allocations;
 const bool actual=n->global_infrastructure_supported(target,recipe,&failed);
 const size_t allocations=scalar_allocations-start;
 if(failed||actual!=expected||!unchanged())return false;
 for(size_t k=0;k<allocations;++k){
  failed=false;stage593_reset_stack();arm_lifecycle_fault(label,long(k));
  const bool result=n->global_infrastructure_supported(target,recipe,&failed);
  disarm_lifecycle_fault();
  if(result||!failed||!unchanged())return false;
  failed=false;
  if(n->global_infrastructure_supported(target,recipe,&failed)!=expected||failed||!unchanged())return false;
  ++faults;
 }
 std::cout<<"Stage593 support "<<label<<" recipe="<<recipe<<" supported="<<expected<<" allocations="<<allocations<<" differential=PASS\n";
 return true;
}
static int stage593_support(){
 const DFConfig cfg{24,24,8,4,42};size_t cases=0,faults=0;
 for(int axis=0;axis<2;++axis){
  auto at=[&](DFWorld* n,int x,int z){return axis?n->index(8,x,z):n->index(x,8,z);};
  auto open=[&](DFWorld* n,int x,int z){auto& t=n->tiles[at(n,x,z)];t.material=0;t.stairs=0;t.water=0;};
  auto complete=[&](DFWorld* n,int x,int z,int recipe){const int stage=n->index(1,x,z);n->constructionTargets.emplace(stage,at(n,x,z));n->structuralWorkshops.emplace(stage,DFWorld::StructuralWorkshop{recipe,0});};
  for(int scenario=0;scenario<4;++scenario){
   World w(df_create(&cfg),df_destroy);CHECK(w&&stage584_modes(w.get()));auto n=w.get();
   for(int x=8;x<=10;++x)open(n,x,4);
   open(n,8,3);open(n,9,3);open(n,10,2);
   // Two completed surfaces lead to a laterally grounded anchor. Remove
   // the intervening deck, mark it destroyed, or remove its final footing.
   if(scenario!=1)complete(n,9,4,11);
   complete(n,10,4,12);
   if(scenario==2)n->destroyedSurfaces.insert(at(n,9,4));
   if(scenario==3)open(n,10,3);
   const char* labels[]={"lateral_chain","lateral_gap","lateral_destroyed","lateral_anchor_lost"};
   for(int recipe:{11,12}){
    CHECK(stage593_support_case(n,at(n,8,4),recipe,scenario==0,labels[scenario],faults));++cases;
   }
   const bool expected=scenario==0;
   CHECK(n->walkable(at(n,9,4))==expected);
   bool failed=false;CHECK(n->global_walkable(at(n,9,4),&failed)==expected&&!failed);
  }
  for(int scenario=0;scenario<5;++scenario){
   World w(df_create(&cfg),df_destroy);CHECK(w&&stage584_modes(w.get()));auto n=w.get();
   for(int x=6;x<=10;++x)open(n,x,4);
   for(int x:{7,8,10})open(n,x,3);
   open(n,6,2);
   n->bridgePlans.emplace(at(n,6,4),at(n,10,4));
   complete(n,7,4,13);
   if(scenario>=1)n->destroyedSurfaces.insert(at(n,7,4));
   if(scenario>=2){
    // Only the right neighbouring completed deck and its column can
    // support the candidate; the right bank has no footing.
    open(n,9,2);complete(n,9,3,14);complete(n,9,4,13);
    n->automaticBridgeSpans=scenario!=4;
    if(scenario==3)n->destroyedColumns.insert(at(n,9,3));
   }
   const char* labels[]={"span_bank","span_destroyed_deck","span_pier","span_destroyed_pier","span_pier_disabled"};
   CHECK(n->bridge_span(at(n,8,4)).first==at(n,6,4));
   CHECK(stage593_support_case(n,at(n,8,4),13,scenario==0||scenario==2,labels[scenario],faults));++cases;
  }
 }
 // Public-command case: register a one-cell span over excavated soil;
 // its first bank has a lateral rather than a vertical foundation.
 World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();auto origin=snap(n);
 CHECK(!origin.empty()&&!df_journal_begin(n)&&stage584_modes(n));
 CHECK(!df_fluid_excavate(n,7,8,3)&&!df_fluid_excavate(n,6,8,2));
 CHECK(!df_designate_bridge_span(n,6,8,8,8,4));
 const int target=n->index(7,8,4);
 CHECK(n->bridge_span(target).first==n->index(6,8,4));
 auto before=snap(n);auto commands=journal_of(n);
 CHECK(!before.empty()&&stage593_support_case(n,target,13,true,"registered_public_bank",faults));++cases;
 CHECK(snap(n)==before&&command_equal(journal_of(n),commands)&&stage584_clean(n)&&checkpoint(n)&&replay_equal(n,origin));
 CHECK(cases==27&&faults>0);
 std::cout<<"PASS Stage593 support cases="<<cases<<" axes=2 allocation_rollbacks="<<faults<<" lateral_surfaces=PASS registered_banks=PASS registered_piers=PASS public_span_replay=PASS\n";
 return 0;
}
// Maximum legal geometry. Synthetic topology is intentionally isolated
// from physical lifecycle tests; no save, replay, tick or acquisition claims.
static int stage593_maximum(){
 const DFConfig cfg{256,256,64,4,42};
 const auto start=std::chrono::steady_clock::now();
 World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();
 const size_t cells=n->tiles.size(),arrayBytes=cells*sizeof(int);
 CHECK(cells==4194304&&arrayBytes==16777216);
 const auto createMs=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
 const auto initialPeak=peak_rss();
 n->graphSupport=true;n->foundationSupport=true;n->surfaceNavigation=true;n->staircaseSupport=true;
 auto open=[&](int x,int y,int z){auto& t=n->tiles[n->index(x,y,z)];t.material=0;t.stairs=0;t.water=0;};
 const int direct=n->index(130,128,32),indirect=n->index(128,128,32);
 const int target=n->index(126,128,32),anchor=n->index(127,128,32),stage=n->index(1,127,32);
 open(128,128,30);open(126,128,31);open(127,128,30);
 n->constructionTargets.emplace(stage,anchor);n->structuralWorkshops.emplace(stage,DFWorld::StructuralWorkshop{11,0});
 CHECK(n->direct_infrastructure_proof(direct,11)&&!n->direct_infrastructure_proof(indirect,11)&&!n->direct_infrastructure_proof(target,11));
 size_t cases=0,rollbacks=0,maxScratch=0;
 auto measure=[&](const char* name,auto query,bool expected,size_t arrays,size_t simultaneous,int repeats){
  const auto rev=n->tiles.mutationRevision;
  const auto hits=n->groundCacheHits,misses=n->groundCacheMisses;
  const auto targets=n->constructionTargets.size(),worksites=n->structuralWorkshops.size();
  const auto unchanged=[&](){return n->tiles.mutationRevision==rev&&n->groundCacheHits==hits&&n->groundCacheMisses==misses&&n->constructionTargets.size()==targets&&n->structuralWorkshops.size()==worksites;};
  double times[5]{};
  for(int i=0;i<repeats;++i){
   Stage593ScratchMeter m;bool failed=false;
   auto t=std::chrono::steady_clock::now();stage593_meter=&m;
   const bool result=query(&failed);
   stage593_meter=nullptr;times[i]=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t).count();
   if(result!=expected||failed||m.overflow||m.live||m.attempts!=arrays||m.successful!=arrays||m.total!=arrays*arrayBytes||m.peak!=simultaneous*arrayBytes||!unchanged())return false;
   maxScratch=std::max(maxScratch,m.peak);
  }
  for(size_t k=0;k<arrays;++k){
   Stage593ScratchMeter m;bool failed=false;
   stage593_reset_stack();arm_lifecycle_fault(name,long(k));stage593_meter=&m;
   const bool result=query(&failed);
   stage593_meter=nullptr;disarm_lifecycle_fault();
   if(result||!failed||m.overflow||m.live||m.attempts!=k+1||m.successful!=k||m.total!=k*arrayBytes||m.peak>simultaneous*arrayBytes||!unchanged())return false;
   Stage593ScratchMeter retry;failed=false;stage593_meter=&retry;
   const bool retried=query(&failed);stage593_meter=nullptr;
   if(retried!=expected||failed||retry.overflow||retry.live||retry.successful!=arrays||retry.peak!=simultaneous*arrayBytes||!unchanged())return false;
   ++rollbacks;
  }
  std::sort(times,times+repeats);
  std::cout<<"Stage593 maximum "<<name<<" supported="<<expected<<" arrays="<<arrays<<" total_scratch_bytes="<<arrays*arrayBytes<<" peak_live_scratch_bytes="<<simultaneous*arrayBytes<<" min_ms="<<times[0]<<" median_ms="<<times[repeats/2]<<" max_ms="<<times[repeats-1]<<" repeats="<<repeats<<" process_peak_bytes="<<peak_rss()<<"\n";
  ++cases;return true;
 };
 CHECK(measure("direct_floor",[&](bool* f){return n->global_infrastructure_supported(direct,11,f);},true,0,0,5));
 CHECK(measure("indirect_floor",[&](bool* f){return n->global_infrastructure_supported(indirect,11,f);},true,1,1,5));
 CHECK(measure("nested_lateral_floor",[&](bool* f){return n->global_infrastructure_supported(target,11,f);},true,2,2,5));
 n->constructionTargets.erase(stage);n->structuralWorkshops.erase(stage);
 CHECK(measure("unsupported_floor",[&](bool* f){return n->global_infrastructure_supported(target,11,f);},false,1,1,5));
 // Disconnect the entire seeded solid mass from z=0. Its known expected
 // negative result follows from the empty base, not a second huge STL BFS.
 // The reachable solid region has 31 full layers minus the three edits.
 for(int y=0;y<256;++y)for(int x=0;x<256;++x)open(x,y,0);
 const size_t reachableSolids=size_t(31)*256*256-3;
 CHECK(measure("dense_disconnected_foundation",[&](bool* f){return n->global_graph_grounded(n->index(128,128,31),f);},false,1,1,3));
 CHECK(cases==5&&rollbacks==5&&maxScratch==2*arrayBytes);
 std::cout<<"PASS Stage593 maximum cells="<<cells<<" cases="<<cases<<" allocation_rollbacks="<<rollbacks<<" dense_reachable_solids="<<reachableSolids<<" max_live_scratch_bytes="<<maxScratch<<" create_ms="<<createMs<<" initial_peak_bytes="<<initialPeak<<" final_peak_bytes="<<peak_rss()<<"\n";
 return 0;
}
// Real physical lifecycle and shared acquisition, using command mutations
// only. Bridge footprint admission remains excluded from shared projects.
static int stage593_physical(bool receipt=false){
 {
  DFConfig cfg{24,24,8,4,42};World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();auto origin=snap(n);
  CHECK(!origin.empty()&&!df_journal_begin(n)&&stage584_modes(n)&&!enable_shared_staging(n));
  const int z=n->dwarves[0].z,anchor=n->index(8,8,z),target=n->index(9,8,z),stage=n->index(9,9,z);
  CHECK(!df_fluid_excavate(n,9,8,z-1));
  CHECK(!df_designate_structural_infrastructure(n,8,8,z,1,1)&&!df_supply_structural_item(n,4,1,1,z));
  for(int t=0;t<500&&!stage584_built(n,anchor,11);++t)CHECK(!df_step(n,1)&&stage584_clean(n));
  int a=0,b=0;CHECK(stage584_built(n,anchor,11,&a)&&a==1&&checkpoint(n));
  CHECK(!n->direct_infrastructure_proof(target,11)&&n->infrastructure_supported(target,11));
  bool failed=false;CHECK(n->global_infrastructure_supported(target,11,&failed)&&!failed);
  SharedGroupSite site{target,stage,11};uint32_t id=0;
  CHECK(!enqueue_shared_group(n,10,&site,1,nullptr,0,&id)&&id==1&&next_global_shared_group(n)==id);
  if(receipt){
   auto cp=snap(n);World reference(df_load(cp.data(),uint32_t(cp.size())),df_destroy);
   CHECK(reference&&!acquire_shared_group(reference.get(),id,true)&&stage593_receipt_publish(n,id)&&snap(reference.get())==snap(n));
  }else CHECK(!acquire_shared_group(n,id,true));
  CHECK(!df_activate_construction_project(n,id)&&!df_supply_structural_item(n,4,2,1,z));
  for(int t=0;t<500&&!stage584_built(n,target,11);++t)CHECK(!df_step(n,1)&&stage584_clean(n));
  CHECK(stage584_built(n,target,11,&b)&&b==2&&a!=b&&!df_complete_construction_project(n,id));
  CHECK(n->global_walkable(target)&&n->walkable(target)&&stage584_clean(n)&&checkpoint(n));
  auto before=snap(n);auto commands=journal_of(n);
  // Completed shared members remain protected by the current ownership policy.
  CHECK(df_deconstruct_structural_construction(n,9,8,z)==-2&&snap(n)==before&&command_equal(journal_of(n),commands)&&replay_equal(n,origin));
  std::cout<<"Stage593 physical lateral_shared=PASS original_kits=2 protected_demolition=PASS replay=PASS tick="<<n->s.tick<<"\n";
 }
 {
  DFConfig cfg{8,8,8,1,42};World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();auto origin=snap(n);
  CHECK(!origin.empty()&&!df_journal_begin(n)&&stage584_modes(n));
  if(receipt)CHECK(!enable_shared_staging(n));
  const int z=n->dwarves[0].z;
  for(int y=0;y<8;++y)for(int x=3;x<=5;++x)CHECK(!df_fluid_excavate(n,x,y,z-1));
  // Known public bridge-span geometry; the first bank is indirectly grounded.
  CHECK(!df_fluid_excavate(n,2,0,z-2)&&!df_designate_bridge_span(n,2,0,6,0,z));
  if(receipt){
   // Registered spans are intentionally excluded from shared admission.
   auto before=snap(n);auto commands=journal_of(n);uint32_t id=999;
   SharedGroupSite site{n->index(3,0,z),n->index(2,0,z),13};
   CHECK(enqueue_shared_group(n,10,&site,1,nullptr,0,&id)==-2&&id==999&&snap(n)==before&&command_equal(journal_of(n),commands));
   CHECK(next_global_shared_group(n)==0);
  }
  CHECK(checkpoint(n));
  std::set<int> uids;
  for(int x=3;x<=5;++x){
   const int target=n->index(x,0,z),stage=n->index(x-1,0,z);
   CHECK(!construction_pair_preflight(n,target,stage,13,false,false,true));
   CHECK(!df_designate_structural_infrastructure(n,x,0,z,1,3)&&!df_supply_structural_item(n,4,0,0,z));
   for(int t=0;t<500&&!stage584_built(n,target,13);++t)CHECK(!df_step(n,1)&&stage584_clean(n));
   int uid=0;CHECK(stage584_built(n,target,13,&uid)&&uids.insert(uid).second&&uid==x-2);
   CHECK(n->infrastructure_supported(target,13)&&n->global_infrastructure_supported(target,13)&&n->global_walkable(target)&&checkpoint(n));
  }
  DFPoint route[64];DFRouteStats rs{};
  CHECK(df_plan_route(n,{2,0,z},{6,0,z},4096,route,64,&rs)==5);
  // Select an unoccupied end segment; its remaining neighbours retain
  // an independent bank path. Demolition must release the original kit.
  int x=5;for(const auto& d:n->dwarves)if(d.health>0&&d.x==5&&d.y==0&&d.z==z)x=3;
  int uid=0;CHECK(stage584_built(n,n->index(x,0,z),13,&uid));
  CHECK(!df_deconstruct_structural_construction(n,x,0,z));
  int recipe=-1,removed=-1;CHECK(df_get_construction_provenance(n,x,0,z,&recipe,&removed)==0);
  bool released=false;for(const auto& item:n->items)if(int(item.uid)==uid&&item.state!=4)released=true;
  CHECK(released&&!n->global_walkable(n->index(x,0,z)));
  for(int j=3;j<=5;++j)if(j!=x)CHECK(stage584_built(n,n->index(j,0,z),13)&&n->infrastructure_supported(n->index(j,0,z),13)&&n->global_infrastructure_supported(n->index(j,0,z),13));
  CHECK(stage584_clean(n)&&checkpoint(n)&&replay_equal(n,origin));
  std::cout<<"Stage593 physical bridge_segments=3 original_kits=3 demolished_end="<<x<<" original_kit_released=PASS remaining_support=PASS replay=PASS tick="<<n->s.tick<<"\n";
 }
 std::cout<<"PASS Stage593 "<<(receipt?"receipt_physical":"physical")<<" lateral_shared=PASS bridge_segments=3 protected_demolition=PASS bridge_demolition=PASS replay=PASS"<<(receipt?" registered_shared_rejection=PASS":"")<<"\n";
 return 0;
}
// Maximum-world selector-only benchmark. Synthetic registry and geometry
// isolate screening cost from admission, physical construction and replay.
static int stage593_arbitration(){
 const DFConfig cfg{256,256,64,4,42};World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();
 const size_t cells=n->tiles.size(),arrayBytes=cells*sizeof(int);CHECK(cells==4194304);
 n->graphSupport=true;n->foundationSupport=true;n->surfaceNavigation=true;n->staircaseSupport=true;n->structuralNutrition=true;
 n->constructionProjects=std::make_unique<fortress::ConstructionProjects>(uint32_t(cells));
 n->sharedStaging=std::make_unique<fortress::SharedStagingRequests>(uint32_t(cells));
 auto open=[&](int x,int y,int z){auto& t=n->tiles[n->index(x,y,z)];t.material=0;t.stairs=0;t.water=0;};
 for(uint32_t i=0;i<8;++i){
  int x=32+int(i)*4;uint32_t target=uint32_t(n->index(x,64,32)),stage=uint32_t(n->index(x+1,64,32));
  open(x,64,30);
  CHECK(n->constructionProjects->create(2*i,{target},{},{11})==i+1);
  CHECK(n->sharedStaging->enqueue(i+1,target,stage,11,2*i)==i+1);
  CHECK(!n->direct_infrastructure_proof(int(target),11));
 }
 auto sample=[&](const char* label,uint32_t expected,size_t arrays){
  const auto rev=n->tiles.mutationRevision;const auto hits=n->groundCacheHits,misses=n->groundCacheMisses;
  const auto unchanged=[&](){return n->tiles.mutationRevision==rev&&n->groundCacheHits==hits&&n->groundCacheMisses==misses&&n->structuralWorkshops.empty()&&n->constructionTargets.empty()&&n->sharedStaging->records().size()==8&&n->constructionProjects->records().size()==8;};
  double times[3]{};
  for(int i=0;i<3;++i){
   Stage593ScratchMeter m;SharedSelectionStats stats;bool failed=false;
   auto start=std::chrono::steady_clock::now();stage593_meter=&m;
   auto winner=next_global_shared_group(n,&stats,&failed);stage593_meter=nullptr;
   times[i]=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
   if(winner!=expected||failed||m.overflow||m.live||m.attempts!=arrays||m.successful!=arrays||m.total!=arrays*arrayBytes||m.peak!=arrayBytes||stats.historyVisits!=16||stats.projectVisits!=16||stats.physicalChecks!=8||stats.leasedStages||!unchanged())return false;
  }
  for(size_t k:{size_t(0),arrays-1}){
   Stage593ScratchMeter m;bool failed=false;stage593_reset_stack();arm_lifecycle_fault(label,long(k));stage593_meter=&m;
   auto winner=next_global_shared_group(n,nullptr,&failed);stage593_meter=nullptr;disarm_lifecycle_fault();
   if(winner!=global_shared_selection_failed||!failed||m.overflow||m.live||m.attempts!=k+1||m.successful!=k||!unchanged())return false;
   if(next_global_shared_group(n)!=expected||!unchanged())return false;
  }
  std::sort(times,times+3);
  std::cout<<"Stage593 arbitration "<<label<<" candidates=8 winner="<<expected<<" arrays="<<arrays<<" total_scratch_bytes="<<arrays*arrayBytes<<" peak_live_scratch_bytes="<<arrayBytes<<" min_ms="<<times[0]<<" median_ms="<<times[1]<<" max_ms="<<times[2]<<" sampled_faults=2 retry=PASS process_peak_bytes="<<peak_rss()<<"\n";
  return true;
 };
 CHECK(sample("indirect_candidates",8,8));
 for(int y=0;y<256;++y)for(int x=0;x<256;++x)open(x,y,0);
 CHECK(sample("dense_disconnected_candidates",0,16));
 std::cout<<"PASS Stage593 arbitration cells="<<cells<<" candidates=8 scenarios=2 sampled_faults=4 history_visits=16 project_visits=16 physical_checks=8 peak_live_scratch_bytes="<<arrayBytes<<"\n";
 return 0;
}
// Operation-local deterministic budget: retry from scratch, never publish
// an incomplete winner. No tick integration or persistent continuation yet.
static int stage593_budget(){
 DFConfig cfg{24,24,8,4,42};World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();auto origin=snap(n);
 CHECK(!origin.empty()&&!df_journal_begin(n)&&stage584_modes(n)&&!enable_shared_staging(n));
 const int target=2395,stage=2396;auto xyz=n->pos(target);
 CHECK(!df_fluid_excavate(n,xyz[0],xyz[1],xyz[2]-2));
 SharedGroupSite a{target,stage,11},b{2429,2430,7};uint32_t first=0,second=0;
 CHECK(!enqueue_shared_group(n,10,&a,1,nullptr,0,&first)&&!enqueue_shared_group(n,0,&b,1,nullptr,0,&second));
 auto cp=snap(n);auto journal=journal_of(n);auto revision=n->tiles.mutationRevision;
 auto unchanged=[&](){return snap(n)==cp&&command_equal(journal_of(n),journal)&&n->tiles.mutationRevision==revision&&stage584_clean(n);};
 DFWorld::GlobalSupportBudget full(1000000);bool failed=true;SharedSelectionStats stats;
 CHECK(next_global_shared_group(n,&stats,&failed,&full)==first&&!failed&&!full.deferred&&full.used>n->tiles.size()&&unchanged());
 const size_t work=full.used;CHECK(full.remaining+work==1000000);
 size_t tested=0;
 for(size_t cap:{size_t(0),size_t(1),size_t(8),n->tiles.size()-1,n->tiles.size(),work/2,work-1,work,work+1}){
  DFWorld::GlobalSupportBudget budget(cap);failed=true;Stage593ScratchMeter meter;
  stage593_meter=&meter;const auto winner=next_global_shared_group(n,nullptr,&failed,&budget);stage593_meter=nullptr;
  CHECK(!failed&&!meter.live&&!meter.overflow&&budget.used<=cap&&budget.remaining+budget.used==cap&&unchanged());
  if(cap<work){CHECK(winner==global_shared_selection_deferred&&budget.deferred);if(cap<n->tiles.size())CHECK(meter.attempts==0);}
  else CHECK(winner==first&&!budget.deferred&&budget.used==work);
  ++tested;
 }
 // Allocation failure after admission of scratch must remain operational,
 // not deferral. No allocation can be attempted with an insufficient cap.
 DFWorld::GlobalSupportBudget zeroBudget(0);Stage593ScratchMeter sm;failed=true;
 arm_lifecycle_fault("budget_before_allocation",0);stage593_meter=&sm;
 auto winner=next_global_shared_group(n,nullptr,&failed,&zeroBudget);stage593_meter=nullptr;disarm_lifecycle_fault();
 CHECK(winner==global_shared_selection_deferred&&zeroBudget.deferred&&!failed&&!sm.attempts&&unchanged());
 DFWorld::GlobalSupportBudget enough(work);failed=false;
 arm_lifecycle_fault("budget_operational_failure",0);
 winner=next_global_shared_group(n,nullptr,&failed,&enough);disarm_lifecycle_fault();
 CHECK(winner==global_shared_selection_failed&&failed&&!enough.deferred&&unchanged());
 DFWorld::GlobalSupportBudget preflight(0);
 CHECK(global_pair_preflight(n,target,stage,11,false,&preflight)==-4&&preflight.deferred&&unchanged());
 CHECK(next_global_shared_group(n)==first&&checkpoint(n)&&replay_equal(n,origin));
 std::cout<<"PASS Stage593 budget exact_work="<<work<<" tested_caps="<<tested<<" no_partial_winner=PASS scratch_admission=PASS distinct_failure=PASS checkpoint_replay=PASS\n";
 return 0;
}
// Budget slices below the full scratch size must eventually complete;
// preserve the exact synchronous predicate and reject stale continuation.
static int stage593_resume(){
 using Result=DFWorld::GlobalGroundingResult;using State=DFWorld::GlobalGroundingContinuation;
 using Budget=DFWorld::GlobalSupportBudget;
 DFConfig cfg{24,24,8,4,42};World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();auto origin=snap(n);
 CHECK(!origin.empty()&&!df_journal_begin(n)&&stage584_modes(n));
 const int target=n->index(11,8,3),direct=n->index(12,8,3);
 CHECK(!df_fluid_excavate(n,11,8,2)&&n->global_graph_grounded(target)&&n->global_graph_grounded(direct));
 const auto cp=snap(n);const auto commands=journal_of(n);const auto rev=n->tiles.mutationRevision;
 const auto hits=n->groundCacheHits,misses=n->groundCacheMisses;
 size_t completed=0;
 for(int a:{-1,direct,target})for(size_t cap:{size_t(1),size_t(17),size_t(257)}){
  State state;Budget zero(0);CHECK(n->resume_global_grounding(state,a,zero)==Result::deferred&&zero.deferred&&!state.scratch_bytes());
  size_t slices=0,charged=0,allocStart=scalar_allocations;Result r=Result::deferred;
  while(r==Result::deferred&&slices<100000){
   Budget slice(cap);const size_t beforeInit=state.initialized,beforeVisited=state.visited;
   r=n->resume_global_grounding(state,a,slice);++slices;charged+=slice.used;
   CHECK(slice.used<=cap&&state.initialized>=beforeInit&&state.visited>=beforeVisited&&state.scratch_bytes()<=n->tiles.size()*sizeof(int));
   if(r==Result::deferred)CHECK(slice.deferred&&slice.used==cap);
  }
  CHECK(r==(a<0?Result::unsupported:Result::supported)&&!state.scratch_bytes()&&scalar_allocations-allocStart==size_t(a==target));
  Budget terminal(0);CHECK(n->resume_global_grounding(state,a,terminal)==r&&!terminal.used);
  CHECK(snap(n)==cp&&command_equal(journal_of(n),commands)&&n->tiles.mutationRevision==rev&&n->groundCacheHits==hits&&n->groundCacheMisses==misses&&stage584_clean(n));
  std::cout<<"Stage593 resume target="<<a<<" cap="<<cap<<" slices="<<slices<<" charged="<<charged<<" initialized="<<state.initialized<<" visited="<<state.visited<<" result="<<(r==Result::supported?"supported":"unsupported")<<"\n";++completed;
 }
 // Allocation rejection occurs at source and retains no frontier.
 State fault;Budget admission(64);
 stage593_reset_stack();arm_lifecycle_fault("resume_frontier_allocate",0);
 const auto rejected=n->resume_global_grounding(fault,target,admission);disarm_lifecycle_fault();
 CHECK(rejected==Result::failed&&!fault.scratch_bytes()&&!admission.deferred&&snap(n)==cp&&command_equal(journal_of(n),commands));
 State retry;Budget ample(100000);CHECK(n->resume_global_grounding(retry,target,ample)==Result::supported&&!retry.scratch_bytes());
 // Invalidated after a legal terrain edit, including a completed proof.
 State stale;Budget first(64);CHECK(n->resume_global_grounding(stale,target,first)==Result::deferred&&stale.scratch_bytes());
 CHECK(!df_fluid_excavate(n,10,8,2));
 Budget next(64);CHECK(n->resume_global_grounding(stale,target,next)==Result::invalidated&&!stale.scratch_bytes());
 Budget terminal(0);CHECK(n->resume_global_grounding(retry,target,terminal)==Result::invalidated);
 CHECK(checkpoint(n)&&replay_equal(n,origin)&&stage584_clean(n));
 // Synthetic marker replacement with unchanged count and terrain revision.
 // This specifically guards against invalidation by size alone.
 State marker; n->destroyedColumns.insert(n->index(1,1,1));Budget firstMarker(64);
 CHECK(n->resume_global_grounding(marker,target,firstMarker)==Result::deferred&&marker.scratch_bytes());
 const auto markerRev=n->tiles.mutationRevision;
 n->destroyedColumns.erase(n->index(1,1,1));n->destroyedColumns.insert(n->index(2,1,1));
 Budget markerSlice(64);CHECK(n->tiles.mutationRevision==markerRev&&n->resume_global_grounding(marker,target,markerSlice)==Result::invalidated&&!marker.scratch_bytes());
 // Max legal geometry, dense negative topology; no synthetic persistence
 // claim. 65,536 units per slice, far below one full frontier initialization.
 DFConfig big{256,256,64,4,42};World dense(df_create(&big),df_destroy);CHECK(dense);auto d=dense.get();
 for(int y=0;y<256;++y)for(int x=0;x<256;++x)d->tiles[d->index(x,y,0)].material=0;
 const int root=d->index(128,128,31);const size_t denseCells=d->tiles.size();
 CHECK(denseCells==4194304&&!d->global_graph_grounded(root));
 State progress;size_t slices=0,total=0,maxScratch=0;Result result=Result::deferred;
 auto start=std::chrono::steady_clock::now();double maxSliceMs=0;
 while(result==Result::deferred&&slices<200){
  Budget slice(65536);auto t=std::chrono::steady_clock::now();
  result=d->resume_global_grounding(progress,root,slice);
  maxSliceMs=std::max(maxSliceMs,std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t).count());
  CHECK(slice.used<=65536);if(result==Result::deferred)CHECK(slice.deferred&&slice.used==65536);
  total+=slice.used;++slices;maxScratch=std::max(maxScratch,progress.scratch_bytes());
 }
 CHECK(result==Result::unsupported&&!progress.scratch_bytes()&&progress.initialized==denseCells&&progress.visited==size_t(31)*256*256&&maxScratch==denseCells*sizeof(int));
 std::cout<<"PASS Stage593 resume small_cases="<<completed<<" dense_cells="<<denseCells<<" dense_visited="<<progress.visited<<" dense_slices="<<slices<<" dense_work="<<total<<" peak_scratch_bytes="<<maxScratch<<" max_slice_ms="<<maxSliceMs<<" total_ms="<<std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count()<<" allocation_failure=PASS revision_invalidation=PASS exact_marker_invalidation=PASS replay=PASS\n";
 return 0;
}
// Nested support must finish even with a one-unit slice, and match the
// synchronous graph predicate for lateral, registered and paired anchors.
static int stage593_nested(){
 using Result=DFWorld::GlobalGroundingResult;using State=DFWorld::GlobalInfrastructureContinuation;using Budget=DFWorld::GlobalSupportBudget;
 DFConfig cfg{24,24,8,4,42};size_t cases=0,rollbacks=0;
 auto run=[&](DFWorld* n,int target,int recipe,bool expected,size_t cap){
  const bool legacy=n->infrastructure_supported(target,recipe),global=n->global_infrastructure_supported(target,recipe);
  if(legacy!=expected||global!=expected){std::cerr<<"Stage593 nested reference mismatch target="<<target<<" recipe="<<recipe<<" expected="<<expected<<" legacy="<<legacy<<" global="<<global<<" revision="<<n->tiles.mutationRevision<<"\n";return false;}
  const auto rev=n->tiles.mutationRevision,hits=n->groundCacheHits,misses=n->groundCacheMisses;
  State st;Result r=Result::deferred;size_t slices=0,work=0,peak=0;
  while(r==Result::deferred&&slices<100000){
   Budget budget(cap);r=n->resume_global_infrastructure(st,target,recipe,budget);
   ++slices;work+=budget.used;peak=std::max(peak,st.scratch_bytes());
   if(budget.used>cap||(r==Result::deferred&&(!budget.deferred||budget.used!=cap)))return false;
  }
  if(r!=(expected?Result::supported:Result::unsupported)||st.scratch_bytes()||peak>n->tiles.size()*sizeof(int)||n->tiles.mutationRevision!=rev||n->groundCacheHits!=hits||n->groundCacheMisses!=misses)return false;
  Budget zero(0);if(n->resume_global_infrastructure(st,target,recipe,zero)!=r||zero.used)return false;
  std::cout<<"Stage593 nested recipe="<<recipe<<" supported="<<expected<<" cap="<<cap<<" slices="<<slices<<" work="<<work<<" peak_scratch_bytes="<<peak<<"\n";++cases;return true;
 };
 for(int axis=0;axis<2;++axis){
  auto at=[&](DFWorld* n,int x,int z){return axis?n->index(8,x,z):n->index(x,8,z);};
  auto open=[&](DFWorld* n,int x,int z){auto& t=n->tiles[at(n,x,z)];t.material=0;t.stairs=0;t.water=0;};
  auto complete=[&](DFWorld* n,int x,int z,int recipe){int stage=n->index(1,x,z);n->constructionTargets.emplace(stage,at(n,x,z));n->structuralWorkshops.emplace(stage,DFWorld::StructuralWorkshop{recipe,0});};
  for(int scenario=0;scenario<4;++scenario){
   World w(df_create(&cfg),df_destroy);CHECK(w&&stage584_modes(w.get()));auto n=w.get();
   open(n,8,3);open(n,9,3);open(n,10,2);
   if(scenario!=1)complete(n,9,4,11);
   complete(n,10,4,12);
   if(scenario==2)n->destroyedSurfaces.insert(at(n,9,4));
   if(scenario==3)open(n,10,3);
   for(int recipe:{11,12})for(size_t cap:{size_t(1),size_t(257)})CHECK(run(n,at(n,8,4),recipe,scenario==0,cap));
  }
  for(int scenario=0;scenario<5;++scenario){
   World w(df_create(&cfg),df_destroy);CHECK(w&&stage584_modes(w.get()));auto n=w.get();
   for(int x:{7,8,10})open(n,x,3);open(n,6,2);
   n->bridgePlans.emplace(at(n,6,4),at(n,10,4));complete(n,7,4,13);
   if(scenario>=1)n->destroyedSurfaces.insert(at(n,7,4));
   if(scenario>=2){
    open(n,9,2);complete(n,9,3,14);complete(n,9,4,13);n->automaticBridgeSpans=scenario!=4;
    if(scenario==3)n->destroyedColumns.insert(at(n,9,3));
   }
   for(size_t cap:{size_t(1),size_t(257)})CHECK(run(n,at(n,8,4),13,scenario==0||scenario==2,cap));
  }
 }
 // Unregistered bridge requires BOTH banks on one axis, not either alone.
 {
  World w(df_create(&cfg),df_destroy);CHECK(w&&stage584_modes(w.get()));auto n=w.get();
  const int target=n->index(8,8,4);
  for(int x:{7,9})n->tiles[n->index(x,8,2)].material=0;
  for(int y:{7,9})n->tiles[n->index(8,y,3)].material=0;
  CHECK(run(n,target,13,true,1)&&run(n,target,13,true,257));
  const int removed=n->index(9,8,3);auto revision=n->tiles.mutationRevision;
  n->tiles[removed].material=0;n->tiles.changed(removed);
  CHECK(n->tiles.mutationRevision!=revision&&!n->global_infrastructure_supported(target,13)&&!n->infrastructure_supported(target,13));
  CHECK(run(n,target,13,false,1)&&run(n,target,13,false,257));
 }
 // Public-command registered span: canonical query invariance and replay.
 {
  World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();auto origin=snap(n);
  CHECK(!origin.empty()&&!df_journal_begin(n)&&stage584_modes(n));
  CHECK(!df_fluid_excavate(n,7,8,3)&&!df_fluid_excavate(n,6,8,2)&&!df_designate_bridge_span(n,6,8,8,8,4));
  const int target=n->index(7,8,4);auto cp=snap(n);auto journal=journal_of(n);
  CHECK(run(n,target,13,true,1)&&run(n,target,13,true,257));
  State fault;Budget enough(128);stage593_reset_stack();arm_lifecycle_fault("nested_ground_allocate",0);
  auto r=n->resume_global_infrastructure(fault,target,13,enough);disarm_lifecycle_fault();
  CHECK(r==Result::failed&&!fault.scratch_bytes()&&snap(n)==cp&&command_equal(journal_of(n),journal));++rollbacks;
  State stale;Budget first(128);CHECK(n->resume_global_infrastructure(stale,target,13,first)==Result::deferred&&stale.scratch_bytes());
  CHECK(!df_fluid_excavate(n,5,8,2));Budget next(128);
  CHECK(n->resume_global_infrastructure(stale,target,13,next)==Result::invalidated&&!stale.scratch_bytes()&&checkpoint(n)&&replay_equal(n,origin)&&stage584_clean(n));
  // Same-count registered geometry replacement invalidates a proof.
  State span;Budget start(128);CHECK(n->resume_global_infrastructure(span,target,13,start)==Result::deferred&&span.scratch_bytes());
  n->bridgePlans.begin()->second=n->index(9,8,4);Budget again(128);
  CHECK(n->resume_global_infrastructure(span,target,13,again)==Result::invalidated&&!span.scratch_bytes());
 }
 // Workshop completion and destroyed surface changes may occur without a
 // terrain revision; exact topology snapshots must reject both.
 {
  World w(df_create(&cfg),df_destroy);CHECK(w&&stage584_modes(w.get()));auto n=w.get();
  int target=n->index(8,8,4),anchor=n->index(9,8,4),stage=n->index(1,9,4);
  n->tiles[n->index(8,8,3)].material=0;n->tiles[n->index(9,8,2)].material=0;
  n->constructionTargets.emplace(stage,anchor);n->structuralWorkshops.emplace(stage,DFWorld::StructuralWorkshop{11,0});
  State st;Budget first(128);CHECK(n->resume_global_infrastructure(st,target,11,first)==Result::deferred&&st.scratch_bytes());
  auto rev=n->tiles.mutationRevision;n->structuralWorkshops.at(stage).orders=1;Budget next(128);
  CHECK(n->tiles.mutationRevision==rev&&n->resume_global_infrastructure(st,target,11,next)==Result::invalidated&&!st.scratch_bytes());
  n->structuralWorkshops.at(stage).orders=0;
  n->destroyedSurfaces.insert(n->index(3,3,4));State marker;Budget begin(128);
  CHECK(n->resume_global_infrastructure(marker,target,11,begin)==Result::deferred&&marker.scratch_bytes());
  n->destroyedSurfaces.erase(n->index(3,3,4));n->destroyedSurfaces.insert(anchor);Budget change(128);
  CHECK(n->tiles.mutationRevision==rev&&n->resume_global_infrastructure(marker,target,11,change)==Result::invalidated&&!marker.scratch_bytes());
 }
 CHECK(cases==58&&rollbacks==1);
 std::cout<<"PASS Stage593 nested cases="<<cases<<" allocation_rollbacks="<<rollbacks<<" lateral=PASS registered_banks_piers=PASS paired_banks=PASS exact_topology_invalidation=PASS public_span_replay=PASS\n";return 0;
}
// Compare complete ordinary preflight, not only support predicates.
static int stage593_preflight(){
 using Budget=DFWorld::GlobalSupportBudget;
 DFConfig cfg{24,24,8,4,42};size_t cases=0;
 auto run=[&](DFWorld* n,int target,int staging,int recipe,int expected,size_t cap){
  int sync=global_pair_preflight(n,target,staging,recipe);
  if(sync!=expected){std::cerr<<"Stage593 preflight reference mismatch recipe="<<recipe<<" expected="<<expected<<" actual="<<sync<<"\n";return false;}
  auto rev=n->tiles.mutationRevision,hits=n->groundCacheHits,misses=n->groundCacheMisses;
  GlobalPairContinuation st;int rc=-4;size_t slices=0,work=0,peak=0;
  while(rc==-4&&slices<100000){
   Budget slice(cap);rc=resume_global_pair_preflight(n,st,target,staging,recipe,slice);
   ++slices;work+=slice.used;peak=std::max(peak,st.scratch_bytes());
   if(slice.used>cap||(rc==-4&&(!slice.deferred||slice.used!=cap)))return false;
  }
  if(rc!=expected||st.scratch_bytes()||peak>n->tiles.size()*sizeof(int)||n->tiles.mutationRevision!=rev||n->groundCacheHits!=hits||n->groundCacheMisses!=misses){
   std::cerr<<"Stage593 preflight continuation mismatch recipe="<<recipe<<" expected="<<expected<<" actual="<<rc<<" slices="<<slices<<"\n";return false;
  }
  Budget zero(0);if(resume_global_pair_preflight(n,st,target,staging,recipe,zero)!=rc||zero.used)return false;
  std::cout<<"Stage593 preflight recipe="<<recipe<<" result="<<rc<<" cap="<<cap<<" slices="<<slices<<" work="<<work<<" peak_scratch_bytes="<<peak<<"\n";++cases;return true;
 };
 {
  World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();auto origin=snap(n);
  CHECK(!origin.empty()&&!df_journal_begin(n)&&stage584_modes(n)&&!enable_shared_staging(n));
  int target=2395,staging=2396;auto pos=n->pos(target);
  CHECK(!df_fluid_excavate(n,pos[0],pos[1],pos[2]-2));
  auto cp=snap(n);auto journal=journal_of(n);
  for(size_t cap:{size_t(1),size_t(257)}){
   for(int recipe:{7,8,11,14})CHECK(run(n,target,staging,recipe,0,cap));
   CHECK(run(n,target,staging+1,11,-2,cap)&&run(n,-1,staging,11,-1,cap));
  }
  GlobalPairContinuation fault;Budget enough(128);
  stage593_reset_stack();arm_lifecycle_fault("preflight_resume_allocate",0);
  int rc=resume_global_pair_preflight(n,fault,target,staging,11,enough);disarm_lifecycle_fault();
  CHECK(rc==-3&&!fault.scratch_bytes()&&snap(n)==cp&&command_equal(journal_of(n),journal));
  GlobalPairContinuation pending;Budget first(128);
  CHECK(resume_global_pair_preflight(n,pending,target,staging,11,first)==-4&&pending.scratch_bytes());
  // A live staging reservation must prevent a previously started proof
  // from being accepted. Synthetic marker only; remove before replay.
  n->structuralStockpiles.insert(staging);Budget again(128);
  CHECK(resume_global_pair_preflight(n,pending,target,staging,11,again)==-2&&!pending.scratch_bytes());
  n->structuralStockpiles.erase(staging);
  Budget noRetry(128);CHECK(resume_global_pair_preflight(n,pending,target,staging,11,noRetry)==-5);
  CHECK(snap(n)==cp&&command_equal(journal_of(n),journal)&&checkpoint(n)&&replay_equal(n,origin)&&stage584_clean(n));
  GlobalPairContinuation stale;Budget begin(128);
  CHECK(resume_global_pair_preflight(n,stale,target,staging,8,begin)==-4&&stale.scratch_bytes());
  CHECK(!df_fluid_excavate(n,pos[0],pos[1],pos[2]-1));Budget changed(128);
  CHECK(resume_global_pair_preflight(n,stale,target,staging,8,changed)==-5&&!stale.scratch_bytes());
  for(size_t cap:{size_t(1),size_t(257)})CHECK(run(n,target,staging,8,-2,cap)&&run(n,target,staging,11,-2,cap));
  CHECK(checkpoint(n)&&replay_equal(n,origin));
 }
 {
  // Isolated registered-deck staging topology. Both stage and target
  // require indirect geological support; no synthetic persistence claim.
  World w(df_create(&cfg),df_destroy);CHECK(w&&stage584_modes(w.get()));auto n=w.get();
  int bank=n->index(6,8,4),staging=n->index(7,8,4),target=n->index(8,8,4);
  n->tiles[n->index(6,8,2)].material=0;
  for(int x:{7,8,9})n->tiles[n->index(x,8,3)].material=0;
  n->bridgePlans.emplace(bank,n->index(10,8,4));n->constructionTargets.emplace(bank,staging);n->structuralWorkshops.emplace(bank,DFWorld::StructuralWorkshop{13,0});
  CHECK(!n->direct_infrastructure_proof(staging,13)&&!n->solid(n->neighbors(staging)[4]));
  for(size_t cap:{size_t(1),size_t(257)})CHECK(run(n,target,staging,13,0,cap));
  n->destroyedSurfaces.insert(staging);
  for(size_t cap:{size_t(1),size_t(257)})CHECK(run(n,target,staging,13,-2,cap));
 }
 // Maximum-world nested preflight through a completed lateral surface.
 // Direct stage and indirect target; retain only a single dense array.
 {
  DFConfig big{256,256,64,4,42};World w(df_create(&big),df_destroy);CHECK(w);auto n=w.get();
  n->graphSupport=true;n->foundationSupport=true;n->surfaceNavigation=true;n->staircaseSupport=true;n->structuralNutrition=true;
  int target=n->index(126,128,32),staging=n->index(125,128,32),anchor=n->index(127,128,32),site=n->index(1,127,32);
  n->tiles[n->index(126,128,31)].material=0;n->tiles[n->index(127,128,30)].material=0;
  n->constructionTargets.emplace(site,anchor);n->structuralWorkshops.emplace(site,DFWorld::StructuralWorkshop{11,0});
  CHECK(!global_pair_preflight(n,target,staging,11));
  GlobalPairContinuation st;size_t slices=0,work=0,peak=0;int rc=-4;double maximum=0;
  auto start=std::chrono::steady_clock::now();
  while(rc==-4&&slices<200){
   Budget b(65536);auto t=std::chrono::steady_clock::now();rc=resume_global_pair_preflight(n,st,target,staging,11,b);
   maximum=std::max(maximum,std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t).count());
   ++slices;work+=b.used;peak=std::max(peak,st.scratch_bytes());CHECK(b.used<=65536);
  }
  CHECK(!rc&&!st.scratch_bytes()&&peak==16777216&&slices>1);
  std::cout<<"Stage593 preflight maximum cells="<<n->tiles.size()<<" slices="<<slices<<" work="<<work<<" peak_scratch_bytes="<<peak<<" max_slice_ms="<<maximum<<" total_ms="<<std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count()<<"\n";
 }
 CHECK(cases==20);
 std::cout<<"PASS Stage593 preflight cases="<<cases<<" max_world=PASS staging_deck=PASS staircase=PASS live_guard=PASS allocation_failure=PASS invalidation=PASS replay=PASS\n";return 0;
}
// Complete resumable selection: exact winner, no partial publication,
// registry and mutation generation invalidation, maximum-world slicing.
static int stage593_selection(){
 using State=GlobalSelectionContinuation;using Budget=DFWorld::GlobalSupportBudget;
 const auto deferred=global_shared_selection_deferred,invalidated=global_shared_selection_invalidated,failed=global_shared_selection_failed;
 size_t cases=0;
 auto run=[&](DFWorld* n,uint32_t expected,size_t cap,size_t projects,size_t requests,size_t checks){
  SharedSelectionStats ref; if(next_global_shared_group(n,&ref)!=expected)return false;
  auto st=std::make_unique<State>();uint32_t winner=deferred;size_t slices=0,work=0,peak=0;double maximum=0;
  auto rev=n->tiles.mutationRevision,hits=n->groundCacheHits,misses=n->groundCacheMisses;auto start=std::chrono::steady_clock::now();
  while(winner==deferred&&slices<200000){
   Budget b(cap);auto t=std::chrono::steady_clock::now();winner=resume_global_shared_group(n,*st,1,b);
   maximum=std::max(maximum,std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t).count());
   ++slices;work+=b.used;peak=std::max(peak,st->scratch_bytes());
   if(b.used>cap||(winner==deferred&&(!b.deferred||b.used!=cap)))return false;
  }
  if(winner!=expected||st->scratch_bytes()||peak>n->tiles.size()*sizeof(int)||st->stats.projectVisits!=2*projects||st->stats.historyVisits!=2*requests||st->stats.physicalChecks!=checks||st->stats.leasedStages!=ref.leasedStages||n->tiles.mutationRevision!=rev||n->groundCacheHits!=hits||n->groundCacheMisses!=misses)return false;
  Budget zero(0);if(resume_global_shared_group(n,*st,1,zero)!=winner||zero.used)return false;
  std::cout<<"Stage593 selection cells="<<n->tiles.size()<<" winner="<<winner<<" cap="<<cap<<" slices="<<slices<<" work="<<work<<" checks="<<checks<<" leases="<<st->stats.leasedStages<<" peak_scratch_bytes="<<peak<<" max_slice_ms="<<maximum<<" total_ms="<<std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count()<<"\n";
  ++cases;return true;
 };
 {
  DFConfig cfg{24,24,8,4,42};World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();auto origin=snap(n);
  CHECK(!origin.empty()&&!df_journal_begin(n)&&stage584_modes(n)&&!enable_shared_staging(n));
  int target=2395,stage=2396;auto pos=n->pos(target);
  CHECK(!df_fluid_excavate(n,pos[0],pos[1],pos[2]-2));
  SharedGroupSite a{target,stage,11},b{2429,2430,7},c{2431,2430,7};
  uint32_t first=0,second=0,third=0;
  CHECK(!enqueue_shared_group(n,10,&a,1,nullptr,0,&first)&&!enqueue_shared_group(n,0,&b,1,nullptr,0,&second)&&!enqueue_shared_group(n,1,&c,1,nullptr,0,&third));
  auto cp=snap(n);auto journal=journal_of(n);
  for(size_t cap:{size_t(1),size_t(17),size_t(257)})CHECK(run(n,first,cap,3,3,3));
  CHECK(snap(n)==cp&&command_equal(journal_of(n),journal));
  {
   auto st=std::make_unique<State>();Budget b(128);stage593_reset_stack();arm_lifecycle_fault("selection_resume_allocate",0);
   auto rc=resume_global_shared_group(n,*st,1,b);disarm_lifecycle_fault();
   CHECK(rc==failed&&!st->scratch_bytes()&&snap(n)==cp&&command_equal(journal_of(n),journal));
  }
  {
   auto st=std::make_unique<State>();Budget b(128);
   CHECK(resume_global_shared_group(n,*st,1,b)==deferred&&st->scratch_bytes());
   Budget next(128);CHECK(resume_global_shared_group(n,*st,2,next)==invalidated&&!st->scratch_bytes());
  }
  {
   auto st=std::make_unique<State>();Budget b(128);
   CHECK(resume_global_shared_group(n,*st,1,b)==deferred&&st->scratch_bytes());
   n->structuralStockpiles.insert(stage);Budget next(128);
   CHECK(resume_global_shared_group(n,*st,1,next)==invalidated&&!st->scratch_bytes());
   n->structuralStockpiles.erase(stage);
  }
  {
   auto st=std::make_unique<State>();Budget b(128);
   CHECK(resume_global_shared_group(n,*st,1,b)==deferred&&st->scratch_bytes());
   // Same request count, no journal/tick/terrain change: exact registry
   // receipt must detect a direct synthetic project state transition.
   CHECK(n->constructionProjects->cancel(third));Budget next(128);
   CHECK(resume_global_shared_group(n,*st,1,next)==invalidated&&!st->scratch_bytes());
  }
  // Restore canonical checkpoint after synthetic mutation, discard states.
  w.reset(df_load(cp.data(),uint32_t(cp.size())));CHECK(w);n=w.get();
  CHECK(!df_journal_begin(n)&&snap(n)==cp);
  CHECK(!acquire_shared_group(n,first,true));
  CHECK(run(n,second,1,3,3,2)); // first leased, remaining tied effective priorities: older wins
  CHECK(!cancel_shared_group(n,first)&&stage584_clean(n)&&checkpoint(n)&&replay_equal(n,cp));
  CHECK(run(n,second,257,3,3,2));
 }
 {
  DFConfig cfg{256,256,64,4,42};World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();
  n->graphSupport=true;n->foundationSupport=true;n->surfaceNavigation=true;n->staircaseSupport=true;n->structuralNutrition=true;
  n->constructionProjects=std::make_unique<fortress::ConstructionProjects>(uint32_t(n->tiles.size()));
  n->sharedStaging=std::make_unique<fortress::SharedStagingRequests>(uint32_t(n->tiles.size()));
  for(uint32_t i=0;i<8;++i){
   int x=32+int(i)*4;uint32_t target=uint32_t(n->index(x,64,32)),stage=uint32_t(n->index(x+1,64,32));
   n->tiles[n->index(x,64,30)].material=0;
   CHECK(n->constructionProjects->create(2*i,{target},{},{11})==i+1&&n->sharedStaging->enqueue(i+1,target,stage,11,2*i)==i+1);
  }
  CHECK(run(n,8,65536,8,8,8));
  for(int y=0;y<256;++y)for(int x=0;x<256;++x)n->tiles[n->index(x,y,0)].material=0;
  CHECK(run(n,0,65536,8,8,8));
 }
 CHECK(cases==7);
 std::cout<<"PASS Stage593 selection cases="<<cases<<" max_world=PASS exact_winner=PASS fifo=PASS live_lease=PASS registry_invalidation=PASS generation_invalidation=PASS live_guard=PASS allocation_failure=PASS replay=PASS\n";return 0;
}
// Engine-owned lifetime receipts cannot survive mutation, load or rollback.
static int stage593_lifetime(){
 using State=GlobalSelectionContinuation;using Budget=DFWorld::GlobalSupportBudget;
 const auto deferred=global_shared_selection_deferred,invalidated=global_shared_selection_invalidated;
 DFConfig cfg{24,24,8,4,42};World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();auto origin=snap(n);
 CHECK(!origin.empty()&&!df_journal_begin(n)&&stage584_modes(n)&&!enable_shared_staging(n));
 SharedGroupSite a{2395,2396,11},b{2429,2430,7};auto xyz=n->pos(a.target);
 CHECK(!df_fluid_excavate(n,xyz[0],xyz[1],xyz[2]-2));
 uint32_t first=0,second=0;CHECK(!enqueue_shared_group(n,10,&a,1,nullptr,0,&first)&&!enqueue_shared_group(n,0,&b,1,nullptr,0,&second));
 auto cp=snap(n);auto journal=journal_of(n);
 auto ready=[&](State& st){Budget budget(1000000);return resume_owned_global_selection(n,st,budget)==first&&!st.scratch_bytes();};
 auto unchanged=[&](){return snap(n)==cp&&command_equal(journal_of(n),journal)&&stage584_clean(n);};
 {
  auto st=std::make_unique<State>();Budget slice(128);
  CHECK(resume_owned_global_selection(n,*st,slice)==deferred&&st->scratch_bytes());
  auto generation=n->schedulerGeneration.value;
  DFStats stats{};CHECK(!df_get_stats(n,&stats)&&n->schedulerGeneration.value==generation);
  // Even a rejected mutable public command conservatively invalidates.
  CHECK(df_designate_mine(n,-1,-1,-1)<0&&n->schedulerGeneration.value!=generation);
  Budget next(128);CHECK(resume_owned_global_selection(n,*st,next)==invalidated&&!st->scratch_bytes()&&unchanged());
 }
 {
  auto st=std::make_unique<State>();CHECK(ready(*st));
  auto generation=n->schedulerGeneration.value;
  DFWorld backup(*n);CHECK(backup.schedulerGeneration.value!=generation&&n->schedulerGeneration.value==generation);
  *n=std::move(backup);CHECK(n->schedulerGeneration.value!=generation&&unchanged());
  CHECK(acquire_owned_global_selection(n,*st,first)==-5&&unchanged());
 }
 {
  auto st=std::make_unique<State>();CHECK(ready(*st));
  World loaded(df_load(cp.data(),uint32_t(cp.size())),df_destroy);CHECK(loaded&&loaded->schedulerGeneration.value!=n->schedulerGeneration.value&&snap(loaded.get())==cp);
  CHECK(acquire_owned_global_selection(loaded.get(),*st,first)==-5&&snap(loaded.get())==cp&&unchanged());
 }
 // Existing actual acquisition failure must invalidate a prior receipt,
 // even when authoritative state and journal are rolled back exactly.
 {
  auto st=std::make_unique<State>();CHECK(ready(*st));
  stage593_reset_stack();arm_lifecycle_fault("owned_acquisition_failure",0);
  int rc=acquire_shared_group(n,first,true);disarm_lifecycle_fault();
  CHECK(rc==-3&&unchanged()&&acquire_owned_global_selection(n,*st,first)==-5&&unchanged());
 }
 {
  auto st=std::make_unique<State>();CHECK(ready(*st));
  auto before=n->schedulerGeneration.value;
  CHECK(!cancel_shared_group(n,first)&&n->schedulerGeneration.value!=before);
  auto cancelled=snap(n);auto commands=journal_of(n);
  CHECK(acquire_owned_global_selection(n,*st,first)==-5&&snap(n)==cancelled&&command_equal(journal_of(n),commands));
 }
 auto fresh=std::make_unique<State>();Budget freshBudget(1000000);
 CHECK(resume_owned_global_selection(n,*fresh,freshBudget)==second);
 CHECK(!acquire_owned_global_selection(n,*fresh,second)&&acquire_owned_global_selection(n,*fresh,second)==-2);
 CHECK(stage584_clean(n)&&checkpoint(n)&&replay_equal(n,origin));
 std::cout<<"PASS Stage593 lifetime rejected_mutation=PASS rollback_assignment=PASS load_identity=PASS allocation_failure=PASS cancelled_winner=PASS single_use=PASS replay=PASS\n";return 0;
}
// Caller-driven cross-tick progress. Ordinary tick changes need not
// invalidate structural evidence; real terrain changes still must.
static int stage593_cross_tick(){
 using State=GlobalSelectionContinuation;using Budget=DFWorld::GlobalSupportBudget;
 const auto deferred=global_shared_selection_deferred,invalidated=global_shared_selection_invalidated;
 DFConfig cfg{24,24,8,4,42};
 auto prepare=[&](DFWorld* n,uint32_t* first,uint32_t* second){
  if(!stage584_modes(n)||enable_shared_staging(n))return false;
  SharedGroupSite a{2395,2396,11},b{2429,2430,7};auto xyz=n->pos(a.target);
  return !df_fluid_excavate(n,xyz[0],xyz[1],xyz[2]-2)&&!enqueue_shared_group(n,10,&a,1,nullptr,0,first)&&!enqueue_shared_group(n,0,&b,1,nullptr,0,second);
 };
 {
  World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();auto origin=snap(n);uint32_t first=0,second=0;
  CHECK(!origin.empty()&&!df_journal_begin(n)&&prepare(n,&first,&second));
  auto st=std::make_unique<State>(),strict=std::make_unique<State>();
  Budget strictSlice(128);CHECK(resume_owned_global_selection(n,*strict,strictSlice)==deferred);
  auto generation=n->schedulerGeneration.value,revision=n->tiles.mutationRevision;
  uint32_t winner=deferred;size_t slices=0,work=0,ticks=0;
  while(winner==deferred&&slices<100){
   Budget slice(128);winner=resume_owned_global_selection(n,*st,slice,true);++slices;work+=slice.used;
   CHECK(slice.used<=128);
   if(winner==deferred){
    CHECK(slice.deferred&&slice.used==128&&!df_step(n,1));++ticks;
    CHECK(n->schedulerGeneration.value==generation&&n->tiles.mutationRevision==revision&&stage584_clean(n));
    if(ticks==1){Budget next(128);CHECK(resume_owned_global_selection(n,*strict,next)==invalidated&&!strict->scratch_bytes());}
   }
  }
  CHECK(winner==first&&slices>1&&ticks==slices-1&&n->s.tick==ticks&&!st->scratch_bytes()&&next_global_shared_group(n)==first);
  // A completed cross-tick receipt remains admissible after another
  // benign tick, but strict receipts and a changed policy do not.
  CHECK(!df_step(n,1)&&n->schedulerGeneration.value==generation&&n->tiles.mutationRevision==revision);
  Budget zero(0);CHECK(resume_owned_global_selection(n,*st,zero,true)==first&&!zero.used);
  CHECK(!acquire_owned_global_selection(n,*st,first)&&stage584_clean(n)&&checkpoint(n)&&replay_equal(n,origin));
  std::cout<<"Stage593 cross_tick quiet ticks="<<n->s.tick<<" slices="<<slices<<" work="<<work<<" winner="<<winner<<" acquire=PASS replay=PASS\n";
 }
 {
  World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();uint32_t first=0,second=0;
  CHECK(prepare(n,&first,&second));
  // An explicit public command changes the generation even if tick
  // continuation was opted in, including invalid step arguments.
  auto st=std::make_unique<State>();Budget b(128);
  CHECK(resume_owned_global_selection(n,*st,b,true)==deferred&&st->scratch_bytes());
  auto generation=n->schedulerGeneration.value;
  CHECK(df_step(n,10001)==-1&&n->schedulerGeneration.value!=generation);
  Budget next(128);CHECK(resume_owned_global_selection(n,*st,next,true)==invalidated&&!st->scratch_bytes());
  auto wrong=std::make_unique<State>();Budget start(128);
  CHECK(resume_owned_global_selection(n,*wrong,start,true)==deferred&&wrong->scratch_bytes());
  Budget change(128);CHECK(resume_owned_global_selection(n,*wrong,change,false)==invalidated&&!wrong->scratch_bytes());
 }
 {
  World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();auto origin=snap(n);uint32_t first=0,second=0;
  CHECK(!origin.empty()&&!df_journal_begin(n)&&prepare(n,&first,&second));
  // Real water movement during df_step publishes a tile revision. Place
  // water above the starting surface, away from either admitted site.
  const int z=n->dwarves[0].z;
  CHECK(!df_add_water(n,5,5,z+1));
  auto st=std::make_unique<State>(),done=std::make_unique<State>();
  Budget b(128),ample(1000000);
  CHECK(resume_owned_global_selection(n,*st,b,true)==deferred&&st->scratch_bytes());
  CHECK(resume_owned_global_selection(n,*done,ample,true)==first);
  auto revision=n->tiles.mutationRevision;
  CHECK(!df_step(n,1)&&n->tiles.mutationRevision!=revision);
  Budget next(128);CHECK(resume_owned_global_selection(n,*st,next,true)==invalidated&&!st->scratch_bytes());
  auto cp=snap(n);auto journal=journal_of(n);
  CHECK(acquire_owned_global_selection(n,*done,first)==-5&&snap(n)==cp&&command_equal(journal_of(n),journal));
  auto retry=std::make_unique<State>();Budget full(1000000);
  CHECK(resume_owned_global_selection(n,*retry,full,true)==next_global_shared_group(n)&&checkpoint(n)&&replay_equal(n,origin));
 }
 std::cout<<"PASS Stage593 cross_tick quiet_progress=PASS strict_tick_rejection=PASS failed_step_invalidation=PASS policy_guard=PASS terrain_tick_invalidation=PASS stale_winner=PASS replay=PASS\n";return 0;
}
// Localized terrain receipts retain all previously read chunks, including
// negative frontier neighbors. Public remote water movement must not force
// a restart; a new grounding path across a previously negative boundary must.
static int stage593_localized(){
 using State=GlobalSelectionContinuation;using Budget=DFWorld::GlobalSupportBudget;
 const auto deferred=global_shared_selection_deferred,invalidated=global_shared_selection_invalidated;
 {
  DFConfig cfg{48,48,8,4,42};World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();auto origin=snap(n);
  CHECK(!origin.empty()&&!df_journal_begin(n)&&stage584_modes(n)&&!enable_shared_staging(n));
  const int target=n->index(8,8,4),stage=n->index(9,8,4),remote=n->index(40,40,5);
  CHECK(!df_fluid_excavate(n,8,8,2));
  SharedGroupSite a{target,stage,11},b{n->index(11,8,4),n->index(12,8,4),7};uint32_t first=0,second=0;
  CHECK(!enqueue_shared_group(n,10,&a,1,nullptr,0,&first)&&!enqueue_shared_group(n,0,&b,1,nullptr,0,&second));
  CHECK(!df_add_water(n,40,40,5));
  auto st=std::make_unique<State>(),strict=std::make_unique<State>();
  Budget begin(1024),old(1024);
  CHECK(resume_owned_global_selection(n,*st,begin,true,true)==deferred&&st->scratch_bytes());
  CHECK(resume_owned_global_selection(n,*strict,old,true)==deferred&&strict->scratch_bytes());
  CHECK(st->terrainReads.contains(n->tiles.chunk_index(target))&&!st->terrainReads.contains(n->tiles.chunk_index(remote))&&!SelectionTerrainReadScope::active);
  size_t slices=1,work=begin.used,changedTicks=0;uint32_t winner=deferred;auto gen=n->schedulerGeneration.value;
  while(winner==deferred&&slices<100){
   auto rev=n->tiles.mutationRevision;CHECK(!df_step(n,1)&&n->schedulerGeneration.value==gen);
   if(rev!=n->tiles.mutationRevision)++changedTicks;
   if(slices==1){CHECK(rev!=n->tiles.mutationRevision);Budget next(1024);CHECK(resume_owned_global_selection(n,*strict,next,true)==invalidated&&!strict->scratch_bytes());}
   Budget slice(1024);winner=resume_owned_global_selection(n,*st,slice,true,true);
   ++slices;work+=slice.used;CHECK(slice.used<=1024&&!SelectionTerrainReadScope::active);
  }
  CHECK(winner==first&&changedTicks>0&&st->terrainRebases>0&&!st->scratch_bytes()&&next_global_shared_group(n)==first);
  CHECK(!st->terrainReads.contains(n->tiles.chunk_index(remote))&&st->terrainReads.count()>0);
  auto cp=snap(n);auto j=journal_of(n);
  CHECK(!acquire_owned_global_selection(n,*st,first)&&stage584_clean(n)&&checkpoint(n)&&replay_equal(n,origin));
  std::cout<<"Stage593 localized remote ticks="<<n->s.tick<<" changed_ticks="<<changedTicks<<" rebases="<<st->terrainRebases<<" chunks="<<st->terrainReads.count()<<" slices="<<slices<<" work="<<work<<" winner="<<winner<<" acquire=PASS replay=PASS\n";
 }
 {
  // Synthetic isolated solid component: the empty x=16 seam is read but
  // never enqueued. Adding one seam tile connects to the grounded right
  // half; a terminal negative receipt must detect that read dependency.
  DFConfig cfg{32,16,8,0,42};World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();
  n->graphSupport=true;n->foundationSupport=true;n->surfaceNavigation=true;n->staircaseSupport=true;n->structuralNutrition=true;
  n->constructionProjects=std::make_unique<fortress::ConstructionProjects>(uint32_t(n->tiles.size()));
  n->sharedStaging=std::make_unique<fortress::SharedStagingRequests>(uint32_t(n->tiles.size()));
  int target=n->index(15,8,4),stage=n->index(14,8,4),boundary=n->index(16,8,3);
  for(int y=0;y<16;++y){
   for(int x=0;x<16;++x){int a=n->index(x,y,0);n->tiles[a].material=0;n->tiles.changed(a);}
   for(int z=0;z<4;++z){int a=n->index(16,y,z);n->tiles[a].material=0;n->tiles.changed(a);}
  }
  CHECK(n->constructionProjects->create(10,{uint32_t(target)},{},{11})==1&&n->sharedStaging->enqueue(1,uint32_t(target),uint32_t(stage),11,10)==1);
  CHECK(next_global_shared_group(n)==0);
  auto st=std::make_unique<State>();Budget full(1000000);
  CHECK(resume_owned_global_selection(n,*st,full,true,true)==0&&!st->scratch_bytes()&&st->terrainReads.contains(n->tiles.chunk_index(boundary)));
  n->tiles[boundary].material=1;n->tiles.changed(boundary);
  Budget zero(0);CHECK(resume_owned_global_selection(n,*st,zero,true,true)==invalidated&&next_global_shared_group(n)==1);
  auto fresh=std::make_unique<State>();Budget again(1000000);
  CHECK(resume_owned_global_selection(n,*fresh,again,true,true)==1);
  // Even an unrelated edit inside a read chunk conservatively invalidates.
  int sameChunk=n->index(0,0,7);n->tiles.changed(sameChunk);
  Budget terminal(0);CHECK(resume_owned_global_selection(n,*fresh,terminal,true,true)==invalidated&&!SelectionTerrainReadScope::active);
 }
 {
  // Real active construction completes while a second project is queued.
  // Keep a completed localized receipt and require invalidation at the
  // actual physical/registry transition, not just synthetic marker edits.
  DFConfig cfg{24,24,8,4,42};World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();auto origin=snap(n);
  CHECK(!origin.empty()&&!df_journal_begin(n)&&stage584_modes(n)&&!enable_shared_staging(n));
  SharedGroupSite a{2379,2380,7},b{2429,2430,7};uint32_t first=0,second=0;
  CHECK(!enqueue_shared_group(n,10,&a,1,nullptr,0,&first)&&!enqueue_shared_group(n,0,&b,1,nullptr,0,&second)&&!acquire_shared_group(n,first,true)&&!df_activate_construction_project(n,first));
  auto xyz=n->pos(a.stage);CHECK(!df_supply_structural_item(n,4,xyz[0],xyz[1],xyz[2]));
  auto st=std::make_unique<State>();Budget full(1000000);
  CHECK(resume_owned_global_selection(n,*st,full,true,true)==second);
  bool invalid=false;
  for(int i=0;i<500&&!stage584_built(n,a.target,7);++i){
   CHECK(!df_step(n,1));Budget zero(0);auto winner=resume_owned_global_selection(n,*st,zero,true,true);
   if(winner==invalidated)invalid=true;else CHECK(winner==second&&!invalid);
  }
  CHECK(stage584_built(n,a.target,7)&&invalid&&!df_complete_construction_project(n,first)&&stage584_clean(n));
  auto cp=snap(n);auto j=journal_of(n);
  CHECK(acquire_owned_global_selection(n,*st,second)==-2&&snap(n)==cp&&command_equal(journal_of(n),j));
  auto fresh=std::make_unique<State>();Budget next(1000000);
  CHECK(resume_owned_global_selection(n,*fresh,next,true,true)==second&&!acquire_owned_global_selection(n,*fresh,second)&&stage584_clean(n)&&checkpoint(n)&&replay_equal(n,origin));
  std::cout<<"Stage593 localized completed_project tick="<<n->s.tick<<" invalidated=PASS fresh_acquire=PASS replay=PASS\n";
 }
 std::cout<<"PASS Stage593 localized remote_progress=PASS negative_boundary=PASS same_chunk=PASS physical_completion=PASS stale_winner=PASS replay=PASS\n";return 0;
}
// Combined maximum legal geometry and full history, in one executable.
// Paired quiet strict/localized measurements isolate active observer cost
// more closely than comparisons between separate CI runners. Remote
// synthetic edits exercise repeated dependency rebasing, not tick replay.
static int stage593_combined(){
 using State=GlobalSelectionContinuation;using Budget=DFWorld::GlobalSupportBudget;
 using SS=fortress::SharedStagingRequests::State;
 const auto deferred=global_shared_selection_deferred,invalidated=global_shared_selection_invalidated;
 DFConfig cfg{256,256,64,4,42};World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();
 const size_t cells=n->tiles.size();CHECK(cells==4194304&&n->tiles.lastMutation.size()==1024);
 n->graphSupport=true;n->foundationSupport=true;n->surfaceNavigation=true;n->staircaseSupport=true;n->structuralNutrition=true;
 n->constructionProjects=std::make_unique<fortress::ConstructionProjects>(uint32_t(cells));
 n->sharedStaging=std::make_unique<fortress::SharedStagingRequests>(uint32_t(cells));
 std::vector<uint32_t> history;
 for(int j=0;j<32;++j)history.push_back(uint32_t(n->index(4+j*4,32,32)));
 for(uint32_t i=1;i<=126;++i){
  CHECK(n->constructionProjects->create(0,history)==i);
  for(auto target:history){
   uint32_t q=n->sharedStaging->enqueue(i,target,target+1,7,0);
   CHECK(q&&n->sharedStaging->cancel(q));
  }
  CHECK(n->constructionProjects->cancel(i));
 }
 for(uint32_t i=0;i<8;++i){
  std::vector<uint32_t> targets,recipes;
  const int x=32+int(i)*4;
  for(int j=0;j<8;++j){targets.push_back(uint32_t(n->index(x,64+2*j,32)));recipes.push_back(j?7:11);}
  auto root=n->index(x,64,30);n->tiles[root].material=0;n->tiles.changed(root);
  CHECK(n->constructionProjects->create(2*i,targets,{},recipes)==127+i);
  for(size_t j=0;j<targets.size();++j)CHECK(n->sharedStaging->enqueue(127+i,targets[j],targets[j]+1,recipes[j],2*i));
 }
 CHECK(n->sharedStaging->records().size()==4096&&n->constructionProjects->records().size()==134);
 const int remote=n->index(240,240,63);const size_t remoteChunk=n->tiles.chunk_index(remote);
 size_t executions=0;
 struct Metrics {size_t slices=0,work=0,peak=0;double total=0,maximum=0;};
 auto run=[&](const char* label,uint32_t expected,size_t checks,bool local,bool churn,Metrics& m){
  auto state=std::make_unique<State>();uint32_t winner=deferred;
  const auto gen=n->schedulerGeneration.value,hits=n->groundCacheHits,misses=n->groundCacheMisses;
  size_t edits=0;double sum=0;
  while(winner==deferred&&m.slices<2000){
   Budget slice(65536);auto start=std::chrono::steady_clock::now();
   winner=resume_owned_global_selection(n,*state,slice,true,local);
   double elapsed=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
   sum+=elapsed;m.maximum=std::max(m.maximum,elapsed);++m.slices;m.work+=slice.used;m.peak=std::max(m.peak,state->scratch_bytes());
   if(slice.used>65536||SelectionTerrainReadScope::active||state->terrainReads.contains(remoteChunk))return false;
   if(winner==deferred){
    if(!slice.deferred||slice.used!=65536)return false;
    if(churn){
     // Published synthetic remote changes between slices, with no public
     // mutation entry or simulation tick. The uppermost chunk cannot be
     // read by these same-level/downward support queries.
     n->tiles[remote].water=1-n->tiles[remote].water;n->tiles.changed(remote);++edits;
    }
   }
  }
  m.total=sum;
  if(winner!=expected||state->scratch_bytes()||m.peak!=cells*sizeof(int)||
     state->stats.historyVisits!=8192||state->stats.projectVisits!=268||state->stats.physicalChecks!=checks||state->stats.leasedStages||
     n->schedulerGeneration.value!=gen||n->groundCacheHits!=hits||n->groundCacheMisses!=misses||
     n->sharedStaging->records().size()!=4096||n->constructionProjects->records().size()!=134||
     !n->structuralWorkshops.empty()||!n->constructionTargets.empty()||
     (local&&!state->terrainReads.count())||(!local&&state->terrainReads.count())||state->terrainRebases!=edits)return false;
  Budget zero(0);if(resume_owned_global_selection(n,*state,zero,true,local)!=expected||zero.used)return false;
  std::cout<<"Stage593 combined "<<label<<" localized="<<local<<" churn="<<churn<<" winner="<<winner<<" slices="<<m.slices<<" work="<<m.work<<" checks="<<checks<<" read_chunks="<<state->terrainReads.count()<<" rebases="<<state->terrainRebases<<" peak_scratch_bytes="<<m.peak<<" max_slice_ms="<<m.maximum<<" sum_slice_ms="<<m.total<<" metadata_bytes="<<sizeof(State)<<"\n";
  ++executions;return true;
 };
 for(int scenario=0;scenario<2;++scenario){
  const char* label=scenario?"dense":"indirect";uint32_t expected=scenario?0:134;size_t checks=scenario?8:64;
  if(scenario)for(int y=0;y<256;++y)for(int x=0;x<256;++x){int a=n->index(x,y,0);n->tiles[a].material=0;n->tiles.changed(a);}
  SharedSelectionStats stats;CHECK(next_global_shared_group(n,&stats)==expected&&stats.historyVisits==8192&&stats.projectVisits==268&&stats.physicalChecks==checks);
  Metrics strict,local,churn;
  CHECK(run(label,expected,checks,false,false,strict)&&run(label,expected,checks,true,false,local)&&run(label,expected,checks,true,true,churn));
  CHECK(strict.slices==local.slices&&strict.slices==churn.slices&&strict.work==local.work&&strict.work==churn.work);
  CHECK(next_global_shared_group(n)==expected);
  std::cout<<"Stage593 combined comparison "<<label<<" active_observer_ratio="<<local.total/std::max(0.000001,strict.total)<<" repeated_rebase_ratio="<<churn.total/std::max(0.000001,local.total)<<"\n";
 }
 CHECK(executions==6);
 std::cout<<"PASS Stage593 combined cells="<<cells<<" requests=4096 projects=134 executions="<<executions<<" exact_work=PASS repeated_rebases=PASS one_frontier=PASS reference=PASS\n";return 0;
}
// Differential guarded acquisition on public-command canonical state.
// Preserve full synchronous winner authority and publication preflight;
// remove only the redundant intermediate physical observation.
static int stage593_receipt_acquire(){
 using State=GlobalSelectionContinuation;using Budget=DFWorld::GlobalSupportBudget;
 DFConfig cfg{24,24,8,4,42};World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();
 CHECK(stage584_modes(n)&&!enable_shared_staging(n));
 const int target=2395,stage=2396;auto xyz=n->pos(target);
 CHECK(!df_fluid_excavate(n,xyz[0],xyz[1],xyz[2]-2));
 SharedGroupSite sites[]={{2379,2380,7},{target,stage,11}},other{2429,2430,7};
 uint32_t first=0,second=0;
 CHECK(!enqueue_shared_group(n,10,sites,2,nullptr,0,&first)&&!enqueue_shared_group(n,0,&other,1,nullptr,0,&second));
 auto cp=snap(n);CHECK(!cp.empty());
 auto restore=[&](){return World(df_load(cp.data(),uint32_t(cp.size())),df_destroy);};
 auto ready=[&](DFWorld* q,State& state){Budget full(1000000);return resume_owned_global_selection(q,state,full,true,true)==first&&!state.scratch_bytes();};
 World manual=restore(),guarded=restore();CHECK(manual&&guarded&&!df_journal_begin(manual.get())&&!df_journal_begin(guarded.get()));
 auto state=std::make_unique<State>();CHECK(ready(guarded.get(),*state));
 Stage593ScratchMeter ordinary,optimized;
 size_t before=scalar_allocations;auto start=std::chrono::steady_clock::now();stage593_meter=&ordinary;
 int rc=acquire_shared_group(manual.get(),first,true);stage593_meter=nullptr;
 size_t ordinaryAllocations=scalar_allocations-before;double ordinaryMs=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();CHECK(!rc);
 before=scalar_allocations;start=std::chrono::steady_clock::now();stage593_meter=&optimized;
 rc=acquire_owned_global_selection(guarded.get(),*state,first);stage593_meter=nullptr;
 size_t optimizedAllocations=scalar_allocations-before;double optimizedMs=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();CHECK(!rc);
 CHECK(!ordinary.live&&!optimized.live&&!ordinary.overflow&&!optimized.overflow&&ordinary.attempts==optimized.attempts+1&&ordinaryAllocations==optimizedAllocations+1);
 CHECK(snap(manual.get())==snap(guarded.get())&&command_equal(journal_of(manual.get()),journal_of(guarded.get()))&&stage584_clean(guarded.get())&&checkpoint(guarded.get())&&replay_equal(guarded.get(),cp));
 size_t rejected=0;
 for(size_t point=0;point<optimizedAllocations;++point){
  World probe=restore();CHECK(probe&&!df_journal_begin(probe.get()));
  auto receipt=std::make_unique<State>();CHECK(ready(probe.get(),*receipt));
  stage593_reset_stack();arm_lifecycle_fault("receipt_acquisition",long(point));
  rc=acquire_owned_global_selection(probe.get(),*receipt,first);disarm_lifecycle_fault();
  if(rc!=-3){std::cerr<<"Stage593 receipt fault point="<<point<<" rc="<<rc<<"\n";return 1;}
  CHECK(snap(probe.get())==cp&&df_journal_count(probe.get())==0&&stage584_clean(probe.get())&&!receipt->scratch_bytes()&&acquire_owned_global_selection(probe.get(),*receipt,first)==-2);
  auto retry=std::make_unique<State>();CHECK(ready(probe.get(),*retry)&&!acquire_owned_global_selection(probe.get(),*retry,first)&&snap(probe.get())==snap(manual.get())&&command_equal(journal_of(probe.get()),journal_of(manual.get())));
  ++rejected;
 }
 std::cout<<"PASS Stage593 receipt_acquire ordinary_arrays="<<ordinary.attempts<<" optimized_arrays="<<optimized.attempts<<" ordinary_allocations="<<ordinaryAllocations<<" optimized_allocations="<<optimizedAllocations<<" rejected="<<rejected<<" ordinary_ms="<<ordinaryMs<<" optimized_ms="<<optimizedMs<<" checkpoint=PASS replay=PASS retry=PASS\n";return 0;
}
// Budget-aware guarded acquisition and world-owned derived storage.
// The budget meters synchronous support, not backup/audit wall time.
static int stage593_owned_budget(){
 using State=GlobalSelectionContinuation;using Budget=DFWorld::GlobalSupportBudget;
 const auto deferred=global_shared_selection_deferred,invalidated=global_shared_selection_invalidated,failed=global_shared_selection_failed;
 DFConfig cfg{24,24,8,4,42};World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();
 CHECK(stage584_modes(n)&&!enable_shared_staging(n));
 const int target=2395,stage=2396;auto xyz=n->pos(target);
 CHECK(!df_fluid_excavate(n,xyz[0],xyz[1],xyz[2]-2));
 SharedGroupSite sites[]={{2379,2380,7},{target,stage,11}},other{2429,2430,7};
 uint32_t first=0,second=0;
 CHECK(!enqueue_shared_group(n,10,sites,2,nullptr,0,&first)&&!enqueue_shared_group(n,0,&other,1,nullptr,0,&second));
 auto cp=snap(n);CHECK(!cp.empty());
 auto restore=[&](){return World(df_load(cp.data(),uint32_t(cp.size())),df_destroy);};
 auto ready=[&](DFWorld* q){
  uint32_t winner=deferred;size_t slices=0;
  while(winner==deferred&&slices<100){Budget b(128);winner=advance_world_scheduler(q,b);if(b.used>128)return false;++slices;}
  return winner==first&&q->schedulerStorage.selection&&!q->schedulerStorage.selection->scratch_bytes();
 };
 World manual=restore(),qualified=restore();CHECK(manual&&qualified&&!df_journal_begin(manual.get())&&!df_journal_begin(qualified.get()));
 CHECK(!acquire_shared_group(manual.get(),first,true)&&ready(qualified.get()));
 Budget ample(1000000);CHECK(!acquire_world_scheduler(qualified.get(),first,ample)&&!ample.deferred);
 const size_t required=ample.used;
 CHECK(required>qualified->tiles.size()&&!qualified->schedulerStorage.selection&&snap(qualified.get())==snap(manual.get())&&command_equal(journal_of(qualified.get()),journal_of(manual.get()))&&checkpoint(qualified.get())&&replay_equal(qualified.get(),cp));
 size_t cases=0;
 for(size_t cap:{size_t(0),size_t(1),required/2,required-1,required,required+1}){
  World probe=restore();CHECK(probe&&!df_journal_begin(probe.get())&&ready(probe.get()));
  Budget admission(cap);const int rc=acquire_world_scheduler(probe.get(),first,admission);
  CHECK(admission.used<=cap&&!probe->schedulerStorage.selection&&acquire_world_scheduler(probe.get(),first,admission)==-2);
  if(cap<required){
   CHECK(rc==-4&&admission.deferred&&snap(probe.get())==cp&&df_journal_count(probe.get())==0&&stage584_clean(probe.get()));
   CHECK(ready(probe.get()));Budget retry(required);CHECK(!acquire_world_scheduler(probe.get(),first,retry)&&retry.used==required);
  }else CHECK(!rc&&!admission.deferred&&admission.used==required);
  CHECK(snap(probe.get())==snap(manual.get())&&command_equal(journal_of(probe.get()),journal_of(manual.get())));++cases;
 }
 {
  World probe=restore();CHECK(probe);auto q=probe.get();
  Budget zero(0);CHECK(advance_world_scheduler(q,zero)==deferred&&!q->schedulerStorage.selection);
  stage593_reset_stack();arm_lifecycle_fault("owned_storage_allocate",0);Budget start(128);
  auto rc=advance_world_scheduler(q,start);disarm_lifecycle_fault();
  CHECK(rc==failed&&!q->schedulerStorage.selection&&snap(q)==cp);
  Budget slice(128);CHECK(advance_world_scheduler(q,slice)==deferred&&q->schedulerStorage.selection&&q->schedulerStorage.selection->scratch_bytes());
  CHECK(snap(q)==cp);
  // Copy/rollback and loading do not retain derived storage.
  DFWorld backup(*q);CHECK(!backup.schedulerStorage.selection&&q->schedulerStorage.selection);
  auto pinned=q->schedulerStorage.selection;
  *q=std::move(backup);CHECK(!q->schedulerStorage.selection&&snap(q)==cp);
  Budget stale(128);CHECK(resume_owned_global_selection(q,*pinned,stale,true,true)==invalidated&&!pinned->scratch_bytes());
  World loaded=restore();CHECK(loaded&&!loaded->schedulerStorage.selection&&snap(loaded.get())==cp);
  CHECK(ready(q));
  // Rejected mutable API changes lifetime; stale slot is discarded.
  CHECK(df_designate_mine(q,-1,-1,-1)<0);Budget next(128);
  CHECK(advance_world_scheduler(q,next)==invalidated&&!q->schedulerStorage.selection&&snap(q)==cp);
 }
 std::cout<<"PASS Stage593 owned_budget exact_work="<<required<<" caps="<<cases<<" no_partial_publication=PASS retry=PASS allocation_failure=PASS rollback_storage=PASS load_storage=PASS replay=PASS\n";return 0;
}
// Receipt-based publication is separate from the synchronous reference.
// Qualify small-budget progress, canonical differential replay, stale
// admission rejection, and exhaustive faults in both finite-budget paths.
static int stage593_receipt_authority(){
 using Budget=DFWorld::GlobalSupportBudget;
 const auto deferred=global_shared_selection_deferred;
 DFConfig cfg{24,24,8,4,42};World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();
 CHECK(stage584_modes(n)&&!enable_shared_staging(n));
 const int target=2395,stage=2396;auto xyz=n->pos(target);
 CHECK(!df_fluid_excavate(n,xyz[0],xyz[1],xyz[2]-2));
 SharedGroupSite sites[]={{2379,2380,7},{target,stage,11}},other{2429,2430,7};uint32_t first=0,second=0;
 CHECK(!enqueue_shared_group(n,10,sites,2,nullptr,0,&first)&&!enqueue_shared_group(n,0,&other,1,nullptr,0,&second));
 auto cp=snap(n);CHECK(!cp.empty());
 auto restore=[&](){return World(df_load(cp.data(),uint32_t(cp.size())),df_destroy);};
 auto ready=[&](DFWorld* q){Budget full(1000000);return advance_world_scheduler(q,full)==first&&q->schedulerStorage.selection&&!q->schedulerStorage.selection->scratch_bytes();};
 World manual=restore();CHECK(manual&&!df_journal_begin(manual.get())&&!acquire_shared_group(manual.get(),first,true));
 auto reference=snap(manual.get());auto commands=journal_of(manual.get());
 size_t exact=0,executions=0;
 for(size_t cap:{size_t(1),size_t(2),size_t(17)}){
  World probe=restore();CHECK(probe&&!df_journal_begin(probe.get())&&ready(probe.get()));
  Budget zero(0);CHECK(resume_world_scheduler_acquisition(probe.get(),first,zero)==-4&&probe->schedulerStorage.selection&&snap(probe.get())==cp);
  size_t slices=0,work=0;int rc=-4;
  while(rc==-4&&slices<100){
   Budget b(cap);rc=resume_world_scheduler_acquisition(probe.get(),first,b);++slices;work+=b.used;
   CHECK(b.used<=cap);
   if(rc==-4)CHECK(b.deferred&&b.used==cap&&probe->schedulerStorage.selection&&snap(probe.get())==cp&&df_journal_count(probe.get())==0&&stage584_clean(probe.get()));
  }
  CHECK(!rc&&!probe->schedulerStorage.selection&&snap(probe.get())==reference&&command_equal(journal_of(probe.get()),commands)&&checkpoint(probe.get())&&replay_equal(probe.get(),cp));
  if(!exact)exact=work;CHECK(work==exact&&work==5);
  std::cout<<"Stage593 receipt_authority cap="<<cap<<" slices="<<slices<<" admission_work="<<work<<" replay=PASS\n";++executions;
 }
 {
  World probe=restore();CHECK(probe&&!df_journal_begin(probe.get())&&ready(probe.get()));
  Budget one(1);CHECK(resume_world_scheduler_acquisition(probe.get(),first,one)==-4);
  CHECK(!cancel_shared_group(probe.get(),first));auto cancelled=snap(probe.get());auto journal=journal_of(probe.get());
  Budget full(1000000);CHECK(resume_world_scheduler_acquisition(probe.get(),first,full)==-5&&!probe->schedulerStorage.selection&&snap(probe.get())==cancelled&&command_equal(journal_of(probe.get()),journal));
 }
 {
  // Genuine tick progress while the receipt admission cursor is live.
  World probe=restore();CHECK(probe&&!df_journal_begin(probe.get())&&ready(probe.get()));
  auto generation=probe->schedulerGeneration.value;auto revision=probe->tiles.mutationRevision;
  int rc=-4;size_t ticks=0;
  while(rc==-4&&ticks<10){
   Budget one(1);rc=resume_world_scheduler_acquisition(probe.get(),first,one);
   if(rc==-4){CHECK(!df_step(probe.get(),1)&&probe->schedulerGeneration.value==generation&&probe->tiles.mutationRevision==revision);++ticks;}
  }
  CHECK(!rc&&ticks==4&&stage584_clean(probe.get())&&checkpoint(probe.get())&&replay_equal(probe.get(),cp));
 }
 size_t faultCounts[2]{},arrayCounts[2]{};
 for(int variant=0;variant<2;++variant){
  auto acquire=[&](DFWorld* q){Budget budget(1000000);return variant?resume_world_scheduler_acquisition(q,first,budget):acquire_world_scheduler(q,first,budget);};
  World measured=restore();CHECK(measured&&!df_journal_begin(measured.get())&&ready(measured.get()));
  Stage593ScratchMeter meter;size_t before=scalar_allocations;auto start=std::chrono::steady_clock::now();
  stage593_meter=&meter;int rc=acquire(measured.get());stage593_meter=nullptr;
  const size_t allocations=scalar_allocations-before;double ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
  CHECK(!rc&&allocations&&!meter.live&&!meter.overflow&&snap(measured.get())==reference&&command_equal(journal_of(measured.get()),commands));
  arrayCounts[variant]=meter.attempts;
  for(size_t point=0;point<allocations;++point){
   World probe=restore();CHECK(probe&&!df_journal_begin(probe.get())&&ready(probe.get()));
   stage593_reset_stack();arm_lifecycle_fault(variant?"receipt_authority":"finite_budget_acquisition",long(point));
   rc=acquire(probe.get());disarm_lifecycle_fault();
   if(rc!=-3){std::cerr<<"Stage593 receipt_authority variant="<<variant<<" fault="<<point<<" rc="<<rc<<"\n";return 1;}
   CHECK(!probe->schedulerStorage.selection&&snap(probe.get())==cp&&df_journal_count(probe.get())==0&&stage584_clean(probe.get()));
   CHECK(ready(probe.get())&&!acquire(probe.get())&&snap(probe.get())==reference&&command_equal(journal_of(probe.get()),commands));
   ++faultCounts[variant];
  }
  std::cout<<"Stage593 receipt_authority variant="<<variant<<" arrays="<<arrayCounts[variant]<<" allocations="<<allocations<<" rejected="<<faultCounts[variant]<<" acquisition_ms="<<ms<<"\n";
 }
 CHECK(executions==3&&arrayCounts[0]==3&&arrayCounts[1]==0);
 std::cout<<"PASS Stage593 receipt_authority exact_work="<<exact<<" caps="<<executions<<" finite_faults="<<faultCounts[0]<<" receipt_faults="<<faultCounts[1]<<" cross_tick=PASS stale=PASS atomicity=PASS replay=PASS\n";return 0;
}
// Indirect stair support, nonpreemptive live lease contention, and cold
// reload of a deferred admission. The explicit publication boundary is
// canonical; derived progress is deliberately not serialized.
static int stage593_receipt_boundary(){
 using Budget=DFWorld::GlobalSupportBudget;
 using SS=fortress::SharedStagingRequests::State;
 DFConfig cfg{24,24,8,4,42};World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();auto origin=snap(n);
 CHECK(!origin.empty()&&!df_journal_begin(n)&&stage584_modes(n)&&!enable_shared_staging(n));
 const int target=2395,stage=2396;auto xyz=n->pos(target);
 CHECK(!df_fluid_excavate(n,xyz[0],xyz[1],xyz[2]-2));
 SharedGroupSite stair{target,stage,8},peer{2397,stage,7},other{2429,2430,7};
 uint32_t first=0,second=0,third=0;
 CHECK(!enqueue_shared_group(n,200,&stair,1,nullptr,0,&first)&&!enqueue_shared_group(n,100,&peer,1,nullptr,0,&second)&&!enqueue_shared_group(n,0,&other,1,nullptr,0,&third));
 CHECK(!n->direct_foundation_proof(n->neighbors(target)[4])&&n->global_staircase_supported(target));
 auto cp=snap(n);World reference(df_load(cp.data(),uint32_t(cp.size())),df_destroy);CHECK(reference);
 CHECK(stage593_receipt_publish(n,first)&&!acquire_shared_group(reference.get(),first,true)&&snap(n)==snap(reference.get()));
 CHECK(n->sharedStaging->lease(uint32_t(stage))==first&&next_global_shared_group(n)==third);
 Budget full(1000000);CHECK(advance_world_scheduler(n,full)==third);
 Budget one(1);CHECK(resume_world_scheduler_acquisition(n,third,one)==-4&&n->schedulerStorage.selection&&n->schedulerStorage.selection->admissionCursor==1);
 auto pending=snap(n);auto commands=journal_of(n);
 World cold(df_load(pending.data(),uint32_t(pending.size())),df_destroy);CHECK(cold&&!cold->schedulerStorage.selection&&snap(cold.get())==pending);
 // Loading does not cause a commit. Only explicit scheduler publication
 // changes canonical state, at the same tick in both live and cold worlds.
 CHECK(!df_journal_begin(cold.get()));
 Budget rest(1000000);CHECK(!resume_world_scheduler_acquisition(n,third,rest)&&stage593_receipt_publish(cold.get(),third)&&!acquire_shared_group(reference.get(),third,true));
 CHECK(n->s.tick==cold->s.tick&&snap(n)==snap(cold.get())&&snap(n)==snap(reference.get())&&stage584_clean(n));
 CHECK(n->sharedStaging->find(second)->state==SS::queued&&n->sharedStaging->lease(uint32_t(stage))==first);
 CHECK(!cancel_shared_group(n,first)&&!cancel_shared_group(reference.get(),first)&&!cancel_shared_group(cold.get(),first));
 CHECK(next_global_shared_group(n)==second&&stage593_receipt_publish(n,second)&&stage593_receipt_publish(cold.get(),second)&&!acquire_shared_group(reference.get(),second,true));
 CHECK(snap(n)==snap(cold.get())&&snap(n)==snap(reference.get())&&stage584_clean(n)&&checkpoint(n)&&replay_equal(n,origin)&&replay_equal(cold.get(),pending));
 std::cout<<"PASS Stage593 receipt_boundary indirect_stair=PASS live_lease=PASS release=PASS cold_admission=PASS same_tick=PASS replay=PASS\n";return 0;
}
// Maximum legal geometry and history, with fully enabled production modes.
// Construct bounded terminal history directly to isolate transaction cost,
// not to claim a public-command history or journal replay for this fixture.
static int stage593_prepare_maximum_history(DFWorld* n,uint32_t& first,uint32_t& second,bool indirect=false){
 CHECK(n->tiles.size()==4194304);
 const int z=n->dwarves[0].z;std::vector<uint32_t> history;
 for(int j=0;j<32;++j)history.push_back(uint32_t(n->index(4+j*4,32,z)));
 for(uint32_t i=1;i<=126;++i){
  CHECK(n->constructionProjects->create(0,history)==i);
  for(auto target:history){auto q=n->sharedStaging->enqueue(i,target,target+1,7,0);CHECK(q&&n->sharedStaging->cancel(q));}
  CHECK(n->constructionProjects->cancel(i));
 }
 SharedGroupSite sites[32];first=second=0;
 for(int j=0;j<32;++j)sites[j]={n->index(4+j*4,64,z),n->index(5+j*4,64,z),7};
 if(indirect){
  CHECK(z>=2&&!df_fluid_excavate(n,4,64,z-2));sites[0].recipe=11;
  CHECK(!n->direct_infrastructure_proof(sites[0].target,11)&&n->global_infrastructure_supported(sites[0].target,11));
 }
 CHECK(!enqueue_shared_group(n,10,sites,32,nullptr,0,&first)&&first==127);
 for(int j=0;j<32;++j)sites[j]={n->index(4+j*4,80,z),n->index(5+j*4,80,z),7};
 CHECK(!enqueue_shared_group(n,0,sites,32,nullptr,0,&second)&&second==128);
 CHECK(n->sharedStaging->records().size()==4096&&stage584_clean(n)&&next_global_shared_group(n)==first);
 return 0;
}
static size_t stage593_receipt_backup_count=0;
static void stage593_receipt_backup_observe(){++stage593_receipt_backup_count;}
static int stage593_receipt_maximum(){
 using Budget=DFWorld::GlobalSupportBudget;
 DFConfig cfg{256,256,64,4,42};World w(df_create(&cfg),df_destroy);CHECK(w&&stage584_modes(w.get())&&!enable_shared_staging(w.get()));auto n=w.get();
 uint32_t first=0,second=0;CHECK(!stage593_prepare_maximum_history(n,first,second));
 double backupMs=0,auditMs=0,acquireMs=0;
 {
  auto start=std::chrono::steady_clock::now();DFWorld backup(*n);prepare_lifecycle_rollback(backup,n);
  backupMs=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
  CHECK(!backup.schedulerStorage.selection&&backup.tiles.chunks.size()==n->tiles.chunks.size()&&backup.tiles.chunks[0]==n->tiles.chunks[0]&&stage584_clean(&backup));
 }
 auto start=std::chrono::steady_clock::now();CHECK(n->audit_logistics());auditMs=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
 Budget full(1000000);CHECK(advance_world_scheduler(n,full)==first);
 Budget admission(1000000);Stage593ScratchMeter meter;start=std::chrono::steady_clock::now();stage593_meter=&meter;
 stage593_receipt_backup_count=0;global_shared_receipt_backup_probe=stage593_receipt_backup_observe;
 int rc=resume_world_scheduler_acquisition(n,first,admission);stage593_meter=nullptr;global_shared_receipt_backup_probe=nullptr;
 CHECK(stage593_receipt_backup_count==1);
 acquireMs=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
 CHECK(!rc&&admission.used==4128&&!meter.attempts&&!meter.live&&!n->schedulerStorage.selection&&n->structuralWorkshops.size()==32&&stage584_clean(n)&&next_global_shared_group(n)==second);
 CHECK(!cancel_shared_group(n,first)&&n->structuralWorkshops.empty()&&stage584_clean(n));
 std::cout<<"PASS Stage593 receipt_maximum cells="<<n->tiles.size()<<" requests=4096 projects=128 members=32 admission_work="<<admission.used<<" backup_ms="<<backupMs<<" audit_ms="<<auditMs<<" acquisition_ms="<<acquireMs<<" peak_bytes="<<peak_rss()<<" arrays=0 cancellation=PASS\n";return 0;
}
// Canonical epoch scheduling: publication depends on persisted cadence
// and credit, never on a warm receipt or how df_step is partitioned.
static int stage593_auto_epoch(){
 using SS=fortress::SharedStagingRequests::State;
 using Budget=DFWorld::GlobalSupportBudget;
 DFConfig cfg{24,24,8,4,42};World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();auto origin=snap(n);
 CHECK(!origin.empty()&&!df_journal_begin(n)&&stage584_modes(n)&&!enable_shared_staging(n));
 SharedGroupSite a{2395,2396,11},b{2429,2430,7};auto xyz=n->pos(a.target);
 CHECK(!df_fluid_excavate(n,xyz[0],xyz[1],xyz[2]-2));
 uint32_t first=0,second=0;
 CHECK(!enqueue_shared_group(n,10,&a,1,nullptr,0,&first)&&!enqueue_shared_group(n,0,&b,1,nullptr,0,&second));
 auto disabled=snap(n);auto oldCommands=journal_of(n);
 CHECK(configure_automatic_shared_scheduler(n,0,1,1)==-1&&configure_automatic_shared_scheduler(n,1,0,1)==-1&&
       configure_automatic_shared_scheduler(n,1025,128,16384)==-1&&configure_automatic_shared_scheduler(n,1,256,128)==-1&&
       configure_automatic_shared_scheduler(n,1,128,AutomaticSharedScheduler::maxCredit+1)==-1&&snap(n)==disabled&&command_equal(journal_of(n),oldCommands));
 CHECK(!configure_automatic_shared_scheduler(n,2,128,16384));
 auto configured=snap(n);CHECK(configured.size()==disabled.size()+20&&configured[4]==175&&checkpoint(n));
 auto journalCount=df_journal_count(n);
 // Warm selection may be complete before the first due tick, but it
 // cannot authorize early automatic publication or alter cold timing.
 Budget warm(1000000);CHECK(advance_world_scheduler(n,warm)==first);
 World cold(df_load(configured.data(),uint32_t(configured.size())),df_destroy),batch(df_load(configured.data(),uint32_t(configured.size())),df_destroy);
 CHECK(cold&&batch&&!cold->schedulerStorage.selection&&!batch->schedulerStorage.selection);
 auto leased=[&](DFWorld* q,uint32_t id){return q->sharedStaging->find(id)->state==SS::leased;};
 uint32_t firstTick=0,secondTick=0;size_t reloads=0;
 for(uint32_t tick=1;tick<=16;++tick){
  CHECK(!df_step(n,1)&&!df_step(cold.get(),1)&&snap(n)==snap(cold.get())&&stage584_clean(n));
  if(leased(n,first)&&!firstTick)firstTick=tick;
  if(leased(n,second)&&!secondTick)secondTick=tick;
  if(tick<=12){
   CHECK(!firstTick&&!secondTick&&n->automaticSharedScheduler.credit==(128u<<(tick/2)));
  }
  if(tick%2==0)CHECK(!n->schedulerStorage.selection);
  if(tick==2){
   auto state=snap(n);auto j=journal_of(n);
   CHECK(!configure_automatic_shared_scheduler(n,2,128,16384)&&snap(n)==state&&command_equal(journal_of(n),j));
  }
  auto state=snap(cold.get());cold.reset(df_load(state.data(),uint32_t(state.size())));
  CHECK(cold&&!cold->schedulerStorage.selection&&snap(cold.get())==state);++reloads;
 }
 CHECK(firstTick==14&&secondTick==16&&n->automaticSharedScheduler.credit==128&&df_journal_count(n)==journalCount);
 CHECK(!df_step(batch.get(),16)&&snap(batch.get())==snap(n)&&replay_equal(n,origin));
 // Both leases exist before either project is activated. Automatic
 // arbitration is acquisition only; construction activation stays explicit.
 CHECK(n->structuralWorkshops.size()==2&&!df_activate_construction_project(n,first)&&!df_activate_construction_project(n,second));
 int z=n->dwarves[0].z;CHECK(!df_supply_structural_item(n,4,1,1,z)&&!df_supply_structural_item(n,4,2,1,z));
 auto active=snap(n);cold.reset(df_load(active.data(),uint32_t(active.size())));CHECK(cold);
 auto complete=[&](DFWorld* q){return stage584_built(q,a.target,11)&&stage584_built(q,b.target,7);};
 for(int t=0;t<500&&!complete(n);++t)CHECK(!df_step(n,1)&&!df_step(cold.get(),1)&&snap(n)==snap(cold.get())&&stage584_clean(n));
 CHECK(complete(n)&&complete(cold.get())&&!df_complete_construction_project(n,first)&&!df_complete_construction_project(n,second)&&
       !df_complete_construction_project(cold.get(),first)&&!df_complete_construction_project(cold.get(),second)&&snap(n)==snap(cold.get()));
 CHECK(checkpoint(n)&&replay_equal(n,origin));
 size_t automaticCommands=0;for(const auto& c:journal_of(n))if(c.kind==229)++automaticCommands;
 CHECK(!automaticCommands);
 uint32_t completionTick=n->s.tick;CHECK(!configure_automatic_shared_scheduler(n,0,0,0)&&!n->automaticSharedScheduler.period&&snap(n)[4]==174&&checkpoint(n)&&replay_equal(n,origin));
 std::cout<<"Stage593 auto_epoch first_tick="<<firstTick<<" second_tick="<<secondTick<<" completed_tick="<<completionTick<<" cold_reloads="<<reloads<<" automatic_journal229="<<automaticCommands<<"\n";
 // Correct checksums must not authorize invalid canonical scheduler data.
 auto reject=[&](size_t offset,uint32_t value){
  auto bytes=configured;for(int i=0;i<4;++i)bytes[offset+i]=uint8_t(value>>(8*i));
  auto sum=checksum(bytes.data(),bytes.size()-4);
  for(int i=0;i<4;++i)bytes[bytes.size()-4+i]=uint8_t(sum>>(8*i));
  World invalid(df_load(bytes.data(),uint32_t(bytes.size())),df_destroy);return !invalid;
 };
 CHECK(reject(20,1)&&reject(24,0)&&reject(24,1025)&&reject(28,0)&&reject(32,64)&&reject(36,129)&&reject(36,16385));
 // Due-boundary rollback must preserve tick, allowance and journal on
 // allocation failure. A successful retry matches the uninterrupted world.
 {
  World probe(df_load(configured.data(),uint32_t(configured.size())),df_destroy);CHECK(probe&&!df_journal_begin(probe.get())&&!df_step(probe.get(),1));
  auto before=snap(probe.get());auto commands=journal_of(probe.get());
  stage593_reset_stack();arm_lifecycle_fault("automatic_due_backup",0);
  int rc=df_step(probe.get(),1);disarm_lifecycle_fault();
  CHECK(rc==-3&&snap(probe.get())==before&&command_equal(journal_of(probe.get()),commands)&&probe->s.tick==1);
  World reference(df_load(before.data(),uint32_t(before.size())),df_destroy);CHECK(reference&&!df_step(reference.get(),1)&&!df_step(probe.get(),1)&&snap(reference.get())==snap(probe.get()));
 }
 // A deliberately inadequate ceiling defers deterministically, never
 // publishes partial state, and remains recoverable by reconfiguration.
 {
  World probe(df_load(configured.data(),uint32_t(configured.size())),df_destroy);CHECK(probe&&!df_journal_begin(probe.get()));
  CHECK(!configure_automatic_shared_scheduler(probe.get(),1,1,2)&&!df_step(probe.get(),4)&&probe->automaticSharedScheduler.credit==2&&
        !leased(probe.get(),first)&&!leased(probe.get(),second)&&checkpoint(probe.get())&&replay_equal(probe.get(),configured));
  CHECK(!configure_automatic_shared_scheduler(probe.get(),1,16384,16384)&&!df_step(probe.get(),1)&&leased(probe.get(),first)&&checkpoint(probe.get())&&replay_equal(probe.get(),configured));
 }
 std::cout<<"PASS Stage593 auto_epoch cold_tick=PASS partition=PASS concurrent_leases=PASS physical_completion=PASS journal_once=PASS corrupt_envelope=PASS rollback=PASS ceiling=PASS disable=PASS replay=PASS\n";return 0;
}
// Exhaust every allocation observed specifically after ordinary due-tick
// work and before/inside automatic publication. Outer tick image already
// exists at this instrumentation boundary. Ordinary tick allocations are
// not counted by this sweep; first outer-backup failure is covered by
// auto_epoch and sampled below for a multi-step committed prefix.
static size_t auto_fault_begin=0;
static long auto_fault_point=-1;
static void stage593_auto_due_probe(){
 auto_fault_begin=scalar_allocations;
 if(auto_fault_point>=0)arm_lifecycle_fault("automatic_scheduler_boundary",auto_fault_point);
}
static int stage593_auto_faults(){
 using PS=fortress::ConstructionProjects::State;
 DFConfig cfg{24,24,8,4,42};World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();
 CHECK(stage584_modes(n)&&!enable_shared_staging(n));
 SharedGroupSite a{2395,2396,11},b{2429,2430,7};auto xyz=n->pos(a.target);
 CHECK(!df_fluid_excavate(n,xyz[0],xyz[1],xyz[2]-2));
 uint32_t first=0,second=0;
 CHECK(!enqueue_shared_group(n,10,&a,1,nullptr,0,&first)&&!enqueue_shared_group(n,0,&b,1,nullptr,0,&second));
 CHECK(!configure_automatic_shared_scheduler(n,2,16384,16384)&&!configure_automatic_shared_lifecycle(n,true));
 auto configured=snap(n);CHECK(!configured.empty()&&!df_step(n,1));auto before=snap(n);
 auto restore=[&](){return World(df_load(before.data(),uint32_t(before.size())),df_destroy);};
 World reference=restore();CHECK(reference&&!df_journal_begin(reference.get()));
 auto_fault_point=-1;global_shared_due_probe=stage593_auto_due_probe;
 Stage593ScratchMeter meter;stage593_meter=&meter;
 int rc=df_step(reference.get(),1);
 stage593_meter=nullptr;global_shared_due_probe=nullptr;
 const size_t count=scalar_allocations-auto_fault_begin;
 CHECK(!rc&&count&&meter.attempts>=1&&!meter.live&&reference->constructionProjects->find(first)->state==PS::active&&df_journal_count(reference.get())==0);
 auto expected=snap(reference.get());size_t rejected=0,recovered=0;
 for(size_t k=0;k<count;++k){
  World probe=restore();CHECK(probe&&!df_journal_begin(probe.get()));
  stage593_reset_stack();auto_fault_point=long(k);global_shared_due_probe=stage593_auto_due_probe;
  rc=df_step(probe.get(),1);
  global_shared_due_probe=nullptr;auto_fault_point=-1;disarm_lifecycle_fault();
  if(rc==-3){
   CHECK(snap(probe.get())==before&&probe->s.tick==1&&!probe->schedulerStorage.selection&&df_journal_count(probe.get())==0&&stage584_clean(probe.get()));
   CHECK(!df_step(probe.get(),1)&&snap(probe.get())==expected);++rejected;
  }else if(!rc){
   // Some derived index allocations deliberately recover by rebuilding.
   CHECK(snap(probe.get())==expected&&stage584_clean(probe.get()));++recovered;
  }else{std::cerr<<"Stage593 auto fault point="<<k<<" rc="<<rc<<"\n";return 1;}
  CHECK(df_journal_count(probe.get())==0&&checkpoint(probe.get())&&replay_equal(probe.get(),before));
 }
 CHECK(rejected&&rejected+recovered==count);
 // Fail a later due boundary in a multi-tick call: tick1 is committed,
 // tick2 rolled back, not the entire batch.
 World batch(df_load(configured.data(),uint32_t(configured.size())),df_destroy);CHECK(batch&&!df_journal_begin(batch.get()));
 auto_fault_point=0;global_shared_due_probe=stage593_auto_due_probe;
 rc=df_step(batch.get(),2);
 global_shared_due_probe=nullptr;auto_fault_point=-1;disarm_lifecycle_fault();
 CHECK(rc==-3&&batch->s.tick==1&&snap(batch.get())==before&&df_journal_count(batch.get())==0&&!df_step(batch.get(),1)&&snap(batch.get())==expected);
 std::cout<<"PASS Stage593 auto_faults boundary_allocations="<<count<<" rejected="<<rejected<<" recovered="<<recovered<<" arrays="<<meter.attempts<<" prefix=PASS rollback=PASS retry=PASS replay=PASS\n";return 0;
}
// Sustained actual automatic lifecycle. Two independent groups may be
// active together; a dependent group waits for physical completion and a
// competing staging group waits for explicit completed-lease migration.
static int stage593_auto_lifecycle(){
 using PS=fortress::ConstructionProjects::State;
 using SS=fortress::SharedStagingRequests::State;
 DFConfig cfg{24,24,8,8,42};World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();auto origin=snap(n);
 CHECK(!origin.empty()&&!df_journal_begin(n)&&stage584_modes(n)&&!enable_shared_staging(n));
 auto before=snap(n);auto journal=journal_of(n);
 CHECK(configure_automatic_shared_lifecycle(n,true)==-2&&snap(n)==before&&command_equal(journal_of(n),journal));
 SharedGroupSite a{2395,2396,11},b{2429,2430,7},c{2379,2380,7},d{2397,2396,7};auto xyz=n->pos(a.target);
 CHECK(!df_fluid_excavate(n,xyz[0],xyz[1],xyz[2]-2));
 uint32_t first=0,second=0,dependent=0,peer=0;
 CHECK(!enqueue_shared_group(n,200,&a,1,nullptr,0,&first)&&!enqueue_shared_group(n,100,&b,1,nullptr,0,&second)&&
       !enqueue_shared_group(n,180,&c,1,&first,1,&dependent)&&!enqueue_shared_group(n,190,&d,1,nullptr,0,&peer));
 CHECK(!configure_automatic_shared_scheduler(n,1,16384,65536)&&!configure_automatic_shared_lifecycle(n,true));
 auto configured=snap(n);CHECK(configured[4]==176&&checkpoint(n));
 int z=n->dwarves[0].z;CHECK(!df_supply_structural_item(n,4,1,1,z)&&!df_supply_structural_item(n,4,2,1,z)&&!df_supply_structural_item(n,4,3,1,z)&&!df_supply_structural_item(n,4,4,1,z));
 // Real fluid movement away from the sites. Further public water
 // commands below are mirrored in the cold reference and journal.
 CHECK(!df_add_water(n,22,22,z+1));
 auto cp=snap(n);World cold(df_load(cp.data(),uint32_t(cp.size())),df_destroy);CHECK(cold&&cold->automaticSharedScheduler.lifecycle);
 auto state=[&](DFWorld* q,uint32_t id){return q->constructionProjects->find(id)->state;};
 auto allDone=[&](DFWorld* q){for(auto id:{first,second,dependent,peer})if(state(q,id)!=PS::completed)return false;return true;};
 uint32_t firstDone=0,dependentStart=0,peerStart=0,migrationTick=0;size_t maxActive=0,changedTicks=0,reloads=0,waterCommands=1;
 bool migrated=false;
 for(int t=0;t<600&&!allDone(n);++t){
  if(t&&t%13==0&&std::as_const(n->tiles)[n->index(22,22,z+1)].water<7){
   CHECK(!df_add_water(n,22,22,z+1)&&!df_add_water(cold.get(),22,22,z+1));++waterCommands;
  }
  auto revision=n->tiles.mutationRevision;
  CHECK(!df_step(n,1)&&!df_step(cold.get(),1)&&snap(n)==snap(cold.get())&&stage584_clean(n));
  if(n->tiles.mutationRevision!=revision)++changedTicks;
  size_t active=0;for(auto id:{first,second,dependent,peer})active+=state(n,id)==PS::active;
  maxActive=std::max(maxActive,active);
  if(state(n,first)==PS::completed&&!firstDone)firstDone=n->s.tick;
  if(state(n,dependent)==PS::active&&!dependentStart)dependentStart=n->s.tick;
  if(state(n,peer)==PS::active&&!peerStart)peerStart=n->s.tick;
  if(!firstDone)CHECK(state(n,dependent)==PS::draft&&n->sharedStaging->find(dependent)->state==SS::queued);
  if(!migrated){
   CHECK(state(n,peer)==PS::draft&&n->sharedStaging->find(peer)->state==SS::queued);
   if(firstDone){
    CHECK(!migrate_completed_shared_staging(n,first,a.target-1)&&!migrate_completed_shared_staging(cold.get(),first,a.target-1));
    migrated=true;migrationTick=n->s.tick;
   }
  }
  if(n->s.tick%7==0){
   auto bytes=snap(cold.get());cold.reset(df_load(bytes.data(),uint32_t(bytes.size())));
   CHECK(cold&&snap(cold.get())==bytes&&cold->automaticSharedScheduler.lifecycle);++reloads;
  }
 }
 CHECK(allDone(n)&&allDone(cold.get())&&maxActive>=2&&changedTicks>0&&migrated&&firstDone&&dependentStart>=firstDone&&peerStart>migrationTick&&waterCommands>1);
 std::set<int> uids;
 for(auto site:{a,b,c,d}){int uid=0;CHECK(stage584_built(n,site.target,site.recipe,&uid)&&uids.insert(uid).second);}
 CHECK(snap(n)==snap(cold.get())&&checkpoint(n)&&replay_equal(n,origin));
 size_t duplicate=0;for(const auto& cmd:journal_of(n))if(cmd.kind==215||cmd.kind==216||cmd.kind==229)++duplicate;
 CHECK(!duplicate);
 auto done=snap(n);CHECK(!configure_automatic_shared_lifecycle(n,false)&&snap(n)[4]==175&&snap(n).size()==done.size()&&checkpoint(n)&&replay_equal(n,origin));
 CHECK(!configure_automatic_shared_scheduler(n,0,0,0)&&snap(n)[4]==174&&checkpoint(n)&&replay_equal(n,origin));
 std::cout<<"PASS Stage593 auto_lifecycle projects=4 kits="<<uids.size()<<" max_active="<<maxActive<<" first_complete="<<firstDone<<" dependent_active="<<dependentStart<<" peer_active="<<peerStart<<" migration_tick="<<migrationTick<<" tick="<<n->s.tick<<" changed_ticks="<<changedTicks<<" water_commands="<<waterCommands<<" reloads="<<reloads<<" duplicate_commands="<<duplicate<<" replay=PASS\n";return 0;
}
// Actual maximum-capacity due tick, not an isolated acquisition or backup.
// Keep the timed control free of save/load allocations. Process peak is a
// monotonic high-water mark, not an exclusive rollback-image measurement.
static std::chrono::steady_clock::time_point auto_maximum_boundary_time,auto_maximum_backup_time;
static size_t auto_maximum_boundary_peak=0,auto_maximum_backup_peak=0,auto_maximum_backup_count=0;
static void stage593_auto_maximum_backup_boundary(){
 ++auto_maximum_backup_count;auto_maximum_backup_time=std::chrono::steady_clock::now();auto_maximum_backup_peak=peak_rss();
}
static Stage593ScratchMeter* auto_maximum_scratch=nullptr;
static void stage593_auto_maximum_profile_boundary(){
 auto_maximum_boundary_time=std::chrono::steady_clock::now();
 auto_maximum_boundary_peak=peak_rss();
 stage593_meter=auto_maximum_scratch;
 auto_fault_begin=scalar_allocations;
}
static int stage593_auto_maximum(){
 using PS=fortress::ConstructionProjects::State;
 using SS=fortress::SharedStagingRequests::State;
 const DFConfig cfg{256,256,64,4,42};
 const uint32_t credit=1000000;
 auto prepare=[&](DFWorld* q){
  uint32_t first=0,second=0;
  return q&&stage584_modes(q)&&!enable_shared_staging(q)&&
   !stage593_prepare_maximum_history(q,first,second)&&first==127&&second==128&&
   !configure_automatic_shared_scheduler(q,2,credit,credit)&&
   !configure_automatic_shared_lifecycle(q,true)&&!df_journal_begin(q);
 };
 auto active=[&](DFWorld* q){
  if(q->s.tick!=2||q->constructionProjects->find(127)->state!=PS::active||
     q->constructionProjects->find(128)->state!=PS::draft||
     q->structuralWorkshops.size()!=32||q->schedulerStorage.selection||
     q->automaticSharedScheduler.credit!=credit||df_journal_count(q)!=0||
     q->sharedStaging->records().size()!=4096||q->constructionProjects->records().size()!=128||
     !stage584_clean(q))return false;
  size_t leased=0,queued=0;
  for(const auto& e:q->sharedStaging->records()){
   if(e.second.state==SS::leased)++leased;
   if(e.second.state==SS::queued)++queued;
  }
  return leased==32&&queued==32;
 };
 using Clock=std::chrono::steady_clock;
 auto elapsed=[](Clock::time_point a,Clock::time_point b){return std::chrono::duration<double,std::milli>(b-a).count();};
 std::vector<uint8_t> expected,before;
 size_t boundaryAllocs=0;
 {
  World control(df_create(&cfg),df_destroy);CHECK(prepare(control.get()));auto n=control.get();
  auto begin=Clock::now();CHECK(!df_step(n,1));const auto ordinaryMs=elapsed(begin,Clock::now());
  CHECK(n->s.tick==1&&n->structuralWorkshops.empty());
  const auto preDuePeak=peak_rss();
  Stage593ScratchMeter scratch;
  auto_maximum_scratch=&scratch;global_shared_due_probe=stage593_auto_maximum_profile_boundary;
  auto_maximum_backup_count=stage593_receipt_backup_count=0;
  global_shared_due_backup_probe=stage593_auto_maximum_backup_boundary;
  global_shared_receipt_backup_probe=stage593_receipt_backup_observe;
  begin=Clock::now();int rc=df_step(n,1);auto end=Clock::now();
  boundaryAllocs=scalar_allocations-auto_fault_begin;
  stage593_meter=nullptr;auto_maximum_scratch=nullptr;global_shared_due_probe=nullptr;
  global_shared_due_backup_probe=nullptr;global_shared_receipt_backup_probe=nullptr;
  const auto duePeak=peak_rss();
  CHECK(!rc&&auto_maximum_backup_count==1&&stage593_receipt_backup_count==0&&
        auto_maximum_backup_time>=begin&&auto_maximum_boundary_time>=auto_maximum_backup_time&&auto_maximum_boundary_time<=end&&
        boundaryAllocs&& !scratch.overflow&&!scratch.live&&active(n));
  std::cout<<"Stage593 auto_maximum profile cells="<<n->tiles.size()<<" workers="<<n->dwarves.size()
           <<" requests=4096 projects=128 members=32 pre_due_peak_bytes="<<preDuePeak
           <<" backup_peak_bytes="<<auto_maximum_backup_peak<<" boundary_peak_bytes="<<auto_maximum_boundary_peak<<" due_peak_bytes="<<duePeak
           <<" outer_backups="<<auto_maximum_backup_count<<" receipt_backups="<<stage593_receipt_backup_count
           <<" ordinary_ms="<<ordinaryMs<<" due_ms="<<elapsed(begin,end)<<" entry_and_backup_ms="<<elapsed(begin,auto_maximum_backup_time)
           <<" ordinary_due_ms="<<elapsed(auto_maximum_backup_time,auto_maximum_boundary_time)
           <<" scheduler_and_exit_ms="<<elapsed(auto_maximum_boundary_time,end)
           <<" scheduler_allocations="<<boundaryAllocs<<" scheduler_arrays="<<scratch.attempts
           <<" scheduler_peak_array_bytes="<<scratch.peak<<"\n";
  // Serialization deliberately starts only after resource receipts.
  expected=snap(n);CHECK(!expected.empty()&&expected[4]==176);
 }
 {
  World baseline(df_create(&cfg),df_destroy);CHECK(prepare(baseline.get())&&!df_step(baseline.get(),1));
  before=snap(baseline.get());CHECK(!before.empty()&&before[4]==176);
 }
 {
  World probe(df_load(before.data(),uint32_t(before.size())),df_destroy);
  CHECK(probe&&snap(probe.get())==before&&!df_journal_begin(probe.get()));
  auto n=probe.get();
  // First outer-image failure, before any ordinary tick mutation.
  arm_lifecycle_fault("auto_maximum_backup",0);int rc=df_step(n,1);disarm_lifecycle_fault();
  CHECK(rc==-3&&n->s.tick==1&&snap(n)==before&&!df_journal_count(n)&&stage584_clean(n));
  // The first scheduler allocation after ordinary tick work must reject.
  auto_fault_point=0;global_shared_due_probe=stage593_auto_due_probe;
  rc=df_step(n,1);
  global_shared_due_probe=nullptr;auto_fault_point=-1;disarm_lifecycle_fault();
  CHECK(rc==-3&&n->s.tick==1&&snap(n)==before&&!df_journal_count(n)&&stage584_clean(n));
  // Sample the final observed scheduler allocation. A derived index may
  // recover instead of rejecting, but may never change canonical outcome.
  auto_fault_point=long(boundaryAllocs-1);global_shared_due_probe=stage593_auto_due_probe;
  rc=df_step(n,1);
  global_shared_due_probe=nullptr;auto_fault_point=-1;disarm_lifecycle_fault();
  if(rc==-3){
   CHECK(n->s.tick==1&&snap(n)==before&&!df_journal_count(n)&&stage584_clean(n));
   CHECK(!df_step(n,1));
  }else CHECK(!rc);
  CHECK(active(n)&&snap(n)==expected);
  std::cout<<"Stage593 auto_maximum late_sample="<<(rc==-3?"rejected":"recovered")
           <<" allocation_index="<<boundaryAllocs-1<<" canonical_retry=PASS\n";
 }
 {
  // Independent prepared world: a two-tick call must retain tick 1
  // when the due boundary of tick 2 rejects.
  World batch(df_create(&cfg),df_destroy);CHECK(prepare(batch.get()));auto n=batch.get();
  auto_fault_point=0;global_shared_due_probe=stage593_auto_due_probe;
  int rc=df_step(n,2);
  global_shared_due_probe=nullptr;auto_fault_point=-1;disarm_lifecycle_fault();
  CHECK(rc==-3&&n->s.tick==1&&snap(n)==before&&!df_journal_count(n)&&stage584_clean(n));
  CHECK(!df_step(n,1)&&active(n)&&snap(n)==expected);
  CHECK(replay_equal(n,before));
 }
 std::cout<<"PASS Stage593 auto_maximum cells=4194304 workers=4 requests=4096 projects=128 members=32 save_bytes="
          <<expected.size()<<" backup_fault=PASS boundary_first=PASS boundary_last=PASS prefix=PASS cold_load=PASS retry=PASS replay=PASS\n";return 0;
}
// Compare each due attempt against a genuinely cold canonical reference.
// Work debit is logical, not a claim that exact guard scans cost nothing.
struct Stage593AutoWorkReceipt {size_t reused=0,logical=0;bool deferred=false,seen=false;};
static Stage593AutoWorkReceipt stage593_auto_work;
static void stage593_auto_work_observe(size_t reused,size_t logical,bool deferred){
 stage593_auto_work={reused,logical,deferred,true};
}
static int stage593_auto_reuse(){
 using PS=fortress::ConstructionProjects::State;
 using SS=fortress::SharedStagingRequests::State;
 DFConfig cfg{24,24,8,4,42};World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();auto origin=snap(n);
 CHECK(!origin.empty()&&!df_journal_begin(n)&&stage584_modes(n)&&!enable_shared_staging(n));
 SharedGroupSite a{2395,2396,11},b{2429,2430,7};auto xyz=n->pos(a.target);
 CHECK(!df_fluid_excavate(n,xyz[0],xyz[1],xyz[2]-2));
 uint32_t first=0,second=0;
 CHECK(!enqueue_shared_group(n,10,&a,1,nullptr,0,&first)&&!enqueue_shared_group(n,0,&b,1,nullptr,0,&second));
 // Start with an intentionally inadequate fixed allowance: warm attempts
 // may save work but cannot advance publication beyond the cold allowance.
 CHECK(!configure_automatic_shared_scheduler(n,1,128,128)&&!configure_automatic_shared_lifecycle(n,true));
 auto configured=snap(n);CHECK(!configured.empty()&&configured[4]==176);
 World cold(df_load(configured.data(),uint32_t(configured.size())),df_destroy);CHECK(cold);
 size_t reusedTicks=0,reusedWork=0,logicalWork=0,peakScratch=0,reloads=0,changedTicks=0;
 auto tick=[&](bool mustDiscard=false){
  auto revision=n->tiles.mutationRevision;
  stage593_auto_work={};global_shared_auto_work_probe=stage593_auto_work_observe;
  int warmRC=df_step(n,1);auto warm=stage593_auto_work;
  stage593_auto_work={};int coldRC=df_step(cold.get(),1);auto ref=stage593_auto_work;
  global_shared_auto_work_probe=nullptr;
  if(warmRC||coldRC||!warm.seen||!ref.seen||ref.reused||warm.reused>warm.logical||
     warm.logical!=ref.logical||warm.deferred!=ref.deferred||(mustDiscard&&warm.reused)||
     snap(n)!=snap(cold.get())||!stage584_clean(n)||n->schedulerStorage.selection)return false;
  if(warm.reused){++reusedTicks;reusedWork+=warm.reused;}
  logicalWork+=warm.logical;
  if(n->schedulerStorage.automatic){
   if(!warm.deferred||n->schedulerStorage.automaticWork!=warm.logical)return false;
   peakScratch=std::max(peakScratch,n->schedulerStorage.automatic->scratch_bytes());
  }else if(n->schedulerStorage.automaticWork)return false;
  if(revision!=n->tiles.mutationRevision)++changedTicks;
  auto bytes=snap(cold.get());cold.reset(df_load(bytes.data(),uint32_t(bytes.size())));
  if(!cold||cold->schedulerStorage.automatic||cold->schedulerStorage.automaticWork||snap(cold.get())!=bytes)return false;
  ++reloads;return true;
 };
 auto leased=[&](uint32_t id){return n->sharedStaging->find(id)->state==SS::leased;};
 for(int i=0;i<32;++i)CHECK(tick()&&!leased(first)&&!leased(second)&&n->automaticSharedScheduler.credit==128);
 CHECK(reusedTicks&&reusedWork&&n->schedulerStorage.automatic);
 // Warm outer rollback must discard derived work and preserve exact
 // canonical state, including the deferred allowance and recorded commands.
 auto before=snap(n);auto commands=journal_of(n);
 arm_lifecycle_fault("auto_reuse_backup",0);int rc=df_step(n,1);disarm_lifecycle_fault();
 CHECK(rc==-3&&snap(n)==before&&command_equal(journal_of(n),commands)&&!n->schedulerStorage.automatic&&!n->schedulerStorage.automaticWork);
 CHECK(tick(true)&&n->schedulerStorage.automatic);
 // Real external terrain edit invalidates the old prefix. It is legal to
 // retain allocated storage until the next due tick, never to authorize it.
 int z=n->dwarves[0].z;
 CHECK(!df_add_water(n,22,22,z+1)&&!df_add_water(cold.get(),22,22,z+1)&&tick(true));
 // Escalating allowance must eventually publish both groups on exactly
 // the same tick as a cold attempt, including all physical lifecycle effects.
 CHECK(!configure_automatic_shared_scheduler(n,1,128,16384)&&!configure_automatic_shared_scheduler(cold.get(),1,128,16384));
 CHECK(!n->schedulerStorage.automatic&&!cold->schedulerStorage.automatic);
 uint32_t firstTick=0,secondTick=0;
 for(int i=0;i<64&&!secondTick;++i){
  CHECK(tick());if(leased(first)&&!firstTick)firstTick=n->s.tick;
  if(leased(second))secondTick=n->s.tick;
 }
 CHECK(firstTick&&secondTick>firstTick&&n->constructionProjects->find(first)->state==PS::active&&n->constructionProjects->find(second)->state==PS::active);
 CHECK(!df_supply_structural_item(n,4,1,1,z)&&!df_supply_structural_item(cold.get(),4,1,1,z)&&
       !df_supply_structural_item(n,4,2,1,z)&&!df_supply_structural_item(cold.get(),4,2,1,z));
 auto done=[&](){return n->constructionProjects->find(first)->state==PS::completed&&n->constructionProjects->find(second)->state==PS::completed;};
 for(int i=0;i<512&&!done();++i)CHECK(tick());
 CHECK(done()&&stage584_built(n,a.target,11)&&stage584_built(n,b.target,7));
 const uint32_t completion=n->s.tick;
 // Keep service running after completion; empty queue must not retain or
 // allocate selector work. Repeated public water edits exercise churn.
 for(int i=0;i<128;++i){
  if(i%17==0&&std::as_const(n->tiles)[n->index(22,22,z+1)].water<7)
   CHECK(!df_add_water(n,22,22,z+1)&&!df_add_water(cold.get(),22,22,z+1));
  CHECK(tick()&&!n->schedulerStorage.automatic&&!n->schedulerStorage.selection);
 }
 CHECK(changedTicks&&snap(n)==snap(cold.get())&&checkpoint(n)&&replay_equal(n,origin));
 for(const auto& cmd:journal_of(n))CHECK(cmd.kind!=215&&cmd.kind!=216&&cmd.kind!=229);
 CHECK(!configure_automatic_shared_scheduler(n,0,0,0)&&!n->schedulerStorage.automatic&&checkpoint(n)&&replay_equal(n,origin));
 std::cout<<"PASS Stage593 auto_reuse reused_ticks="<<reusedTicks<<" reused_work="<<reusedWork<<" logical_work="<<logicalWork
          <<" peak_scratch_bytes="<<peakScratch<<" first_tick="<<firstTick<<" second_tick="<<secondTick<<" completed_tick="<<completion
          <<" service_tick="<<n->s.tick<<" cold_reloads="<<reloads<<" changed_ticks="<<changedTicks
          <<" ceiling=PASS invalidation=PASS rollback=PASS cold_equivalence=PASS replay=PASS\n";return 0;
}
// Maximum canonical terrain and history, real due ticks, indirect support.
// Two separately bounded slots may coexist between due ticks. Measure
// logical frontier capacity separately from process high-water and time.
static int stage593_auto_retained_maximum(){
 using Budget=DFWorld::GlobalSupportBudget;
 using PS=fortress::ConstructionProjects::State;
 const DFConfig cfg{256,256,64,4,42};World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();
 uint32_t first=0,second=0;
 CHECK(stage584_modes(n)&&!enable_shared_staging(n));
 std::cout<<"Stage593 auto_retained_maximum setup cells="<<n->tiles.size()<<" surface_z="<<n->dwarves[0].z<<"\n";
 CHECK(!stage593_prepare_maximum_history(n,first,second,true));
 std::cout<<"Stage593 auto_retained_maximum history_ready first="<<first<<" second="<<second<<"\n";
 const size_t arrayBytes=n->tiles.size()*sizeof(int);
 CHECK(arrayBytes==16777216&&!configure_automatic_shared_scheduler(n,1,65536,65536)&&!configure_automatic_shared_lifecycle(n,true)&&!df_journal_begin(n));
 auto origin=snap(n);CHECK(!origin.empty()&&origin[4]==176);
 World cold(df_load(origin.data(),uint32_t(origin.size())),df_destroy);CHECK(cold);
 size_t reused=0,logical=0,peak=0,dual=0,checks=0,coldReloads=1,invalidations=0;
 double warmMs=0,coldMs=0;
 auto tick=[&](bool discard=false){
  // A cold-derived reference starts each epoch with no cached work.
  // Actual canonical reload is sampled separately below.
  cold->schedulerStorage.clear_automatic();cold->schedulerStorage.selection.reset();
  stage593_auto_work={};global_shared_auto_work_probe=stage593_auto_work_observe;
  auto start=std::chrono::steady_clock::now();int rc=df_step(n,1);
  double wm=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();auto a=stage593_auto_work;
  stage593_auto_work={};start=std::chrono::steady_clock::now();int cr=df_step(cold.get(),1);
  double cm=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();auto b=stage593_auto_work;
  global_shared_auto_work_probe=nullptr;
  std::cout<<"Stage593 auto_retained_maximum step tick="<<n->s.tick<<" warm_rc="<<rc<<" cold_rc="<<cr
           <<" warm_work="<<a.logical<<" cold_work="<<b.logical<<" reused="<<a.reused
           <<" deferred="<<a.deferred<<" credit="<<n->automaticSharedScheduler.credit
           <<" scratch="<<(n->schedulerStorage.automatic?n->schedulerStorage.automatic->scratch_bytes():0)
           <<" worksites="<<n->structuralWorkshops.size()<<"\n";
  if(rc||cr||!a.seen||!b.seen||b.reused||a.logical!=b.logical||a.deferred!=b.deferred||
     a.reused>a.logical||(discard&&a.reused)||n->schedulerStorage.selection||!stage584_clean(n)||snap(n)!=snap(cold.get()))return false;
  warmMs+=wm;coldMs+=cm;reused+=a.reused;logical+=a.logical;++checks;if(discard)++invalidations;
  if(n->schedulerStorage.automatic){
   auto scratch=n->schedulerStorage.automatic->scratch_bytes();
   if(scratch>arrayBytes||!a.deferred||n->schedulerStorage.automaticWork!=a.logical)return false;
   peak=std::max(peak,scratch);
  }else if(n->schedulerStorage.automaticWork)return false;
  return true;
 };
 auto retained=[&](){return n->schedulerStorage.automatic&&n->schedulerStorage.automatic->scratch_bytes()==arrayBytes;};
 CHECK(tick()&&retained()&&n->structuralWorkshops.empty());
 // Manual allocation failure must not disturb the independent automatic
 // frontier. Then build a second actual live frontier under the same cap.
 auto before=snap(n);auto autoPtr=n->schedulerStorage.automatic.get();
 arm_lifecycle_fault("auto_maximum_manual_storage",0);Budget rejected(65536);
 auto result=advance_world_scheduler(n,rejected);disarm_lifecycle_fault();
 CHECK(result==global_shared_selection_failed&&!n->schedulerStorage.selection&&n->schedulerStorage.automatic.get()==autoPtr&&snap(n)==before);
 Budget manual(65536);
 CHECK(advance_world_scheduler(n,manual)==global_shared_selection_deferred&&n->schedulerStorage.selection&&
       n->schedulerStorage.selection.get()!=autoPtr&&n->schedulerStorage.selection->scratch_bytes()==arrayBytes&&retained());
 dual=n->schedulerStorage.selection->scratch_bytes()+n->schedulerStorage.automatic->scratch_bytes();
 CHECK(dual==2*arrayBytes&&snap(n)==before);
 std::cout<<"Stage593 auto_retained_maximum dual_scratch_bytes="<<dual
          <<" metadata_bytes_each="<<sizeof(GlobalSelectionContinuation)<<"\n";
 {
  DFWorld backup(*n);CHECK(!backup.schedulerStorage.selection&&!backup.schedulerStorage.automatic&&!backup.schedulerStorage.automaticWork);
 }
 CHECK(tick()&&retained()&&reused&&n->structuralWorkshops.empty());
 // Fault while a maximum frontier is live must release derived state,
 // then retry with the exact same canonical outcome.
 before=snap(n);
 arm_lifecycle_fault("auto_maximum_retained_backup",0);int rc=df_step(n,1);disarm_lifecycle_fault();
 CHECK(rc==-3&&!n->schedulerStorage.automatic&&!n->schedulerStorage.automaticWork&&snap(n)==before);
 CHECK(tick(true)&&retained());
 // Sample actual cold load while the warm frontier remains allocated.
 cold.reset(df_load(before.data(),uint32_t(before.size())));CHECK(cold&&!cold->schedulerStorage.automatic);
 CHECK(!df_step(cold.get(),1)&&snap(n)==snap(cold.get()));++coldReloads;
 int z=n->dwarves[0].z;
 for(int i=0;i<2;++i){
  CHECK(!df_add_water(n,240,240,z+1)&&!df_add_water(cold.get(),240,240,z+1)&&tick(true)&&retained());
 }
 // Increase the canonical allowance. Both groups must eventually lease
 // and activate without a warm publication advantage. No kit supply:
 // this gate qualifies acquisition, not physical completion of 64 sites.
 CHECK(!configure_automatic_shared_scheduler(n,1,65536,16777216)&&!configure_automatic_shared_scheduler(cold.get(),1,65536,16777216));
 CHECK(!n->schedulerStorage.automatic);
 uint32_t firstTick=0,secondTick=0;
 for(int i=0;i<32&&!secondTick;++i){
  CHECK(tick());
  if(n->constructionProjects->find(first)->state==PS::active&&!firstTick)firstTick=n->s.tick;
  if(n->constructionProjects->find(second)->state==PS::active)secondTick=n->s.tick;
 }
 CHECK(firstTick&&secondTick>firstTick&&n->structuralWorkshops.size()==64&&peak==arrayBytes&&reused&&
       n->sharedStaging->records().size()==4096&&!n->schedulerStorage.automatic&&stage584_clean(n));
 CHECK(snap(n)==snap(cold.get())&&replay_equal(n,origin));
 for(const auto& cmd:journal_of(n))CHECK(cmd.kind!=215&&cmd.kind!=216&&cmd.kind!=229);
 std::cout<<"PASS Stage593 auto_retained_maximum cells=4194304 requests=4096 projects=128 checks="<<checks
          <<" reused_work="<<reused<<" logical_work="<<logical<<" peak_scratch_bytes="<<peak<<" dual_scratch_bytes="<<dual
          <<" continuation_metadata_bytes="<<sizeof(GlobalSelectionContinuation)<<" process_peak_bytes="<<peak_rss()
          <<" warm_step_ms="<<warmMs<<" cold_step_ms="<<coldMs<<" first_tick="<<firstTick<<" second_tick="<<secondTick
          <<" cold_loads="<<coldReloads<<" invalidations="<<invalidations<<" rollback=PASS manual_pressure=PASS replay=PASS\n";return 0;
}
// A terminal selection can defer during member admission. Retained
// admission must debit the same prefix, never acquire partially, and
// preserve live lease priority until the owner explicitly releases it.
static int stage593_auto_admission(){
 using Budget=DFWorld::GlobalSupportBudget;
 using SS=fortress::SharedStagingRequests::State;
 DFConfig cfg{24,24,8,4,42};World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();auto origin=snap(n);
 CHECK(!origin.empty()&&!df_journal_begin(n)&&stage584_modes(n)&&!enable_shared_staging(n));
 SharedGroupSite a{2395,2396,11},b{2397,2396,7},c{2429,2430,7};auto pos=n->pos(a.target);
 CHECK(!df_fluid_excavate(n,pos[0],pos[1],pos[2]-2));
 uint32_t first=0,peer=0,other=0;
 CHECK(!enqueue_shared_group(n,200,&a,1,nullptr,0,&first)&&!enqueue_shared_group(n,100,&b,1,nullptr,0,&peer)&&!enqueue_shared_group(n,0,&c,1,nullptr,0,&other));
 // Size the selection on an independent canonical world AFTER ordinary
 // tick work, at precisely the state where the first due attempt runs.
 // Do not use an optimistic pre-tick proof or keep a large receipt on the
 // Windows default stack. The measured reference never publishes.
 size_t selectionWork=0;
 {
  auto state=snap(n);World sizing(df_load(state.data(),uint32_t(state.size())),df_destroy);
  CHECK(sizing&&!sizing->automaticSharedScheduler.period&&!df_step(sizing.get(),1));
  auto selection=std::make_unique<GlobalSelectionContinuation>();Budget full(1000000);
  CHECK(resume_owned_global_selection(sizing.get(),*selection,full,true,true)==first);
  selectionWork=full.used;
 }
 CHECK(selectionWork>0&&selectionWork<AutomaticSharedScheduler::maxCredit/2);
 const uint32_t cap=uint32_t(selectionWork+1);
 std::cout<<"Stage593 auto_admission setup selection_work="<<selectionWork<<" cap="<<cap<<"\n";
 CHECK(!configure_automatic_shared_scheduler(n,1,cap,cap*2));
 auto initial=snap(n);World cold(df_load(initial.data(),uint32_t(initial.size())),df_destroy);CHECK(cold);
 CHECK(!df_step(n,1)&&!df_step(cold.get(),1)&&snap(n)==snap(cold.get()));
 const auto& deferred=n->schedulerStorage.automatic;
 std::cout<<"Stage593 auto_admission deferred tick="<<n->s.tick<<" work="<<n->schedulerStorage.automaticWork
          <<" phase="<<(deferred?int(deferred->phase):-1)<<" cursor="<<(deferred?deferred->admissionCursor:0)
          <<" worksites="<<n->structuralWorkshops.size()<<"\n";
 CHECK(n->schedulerStorage.automatic&&n->schedulerStorage.automatic->phase==GlobalSelectionContinuation::Phase::terminal&&
       n->schedulerStorage.automatic->admissionCursor==1&&n->schedulerStorage.automaticWork==cap&&n->structuralWorkshops.empty());
 auto pending=snap(n);auto commands=journal_of(n);
 cold.reset(df_load(pending.data(),uint32_t(pending.size())));CHECK(cold&&!cold->schedulerStorage.automatic);
 // A warm terminal prefix reaches publication without another support
 // allocation. Inject the first actual allocation after ordinary tick.
 auto_fault_point=0;global_shared_due_probe=stage593_auto_due_probe;
 int rc=df_step(n,1);
 global_shared_due_probe=nullptr;auto_fault_point=-1;disarm_lifecycle_fault();
 CHECK(rc==-3&&snap(n)==pending&&command_equal(journal_of(n),commands)&&!n->schedulerStorage.automatic&&stage584_clean(n));
 // Re-create warm pending state independently, so the successful
 // publication tests real reuse rather than only the cold retry.
 World warm(df_load(initial.data(),uint32_t(initial.size())),df_destroy);CHECK(warm&&!df_step(warm.get(),1)&&snap(warm.get())==pending&&warm->schedulerStorage.automatic);
 stage593_auto_work={};global_shared_auto_work_probe=stage593_auto_work_observe;
 rc=df_step(warm.get(),1);auto receipt=stage593_auto_work;global_shared_auto_work_probe=nullptr;
 std::cout<<"Stage593 auto_admission warm_publication rc="<<rc<<" reused="<<receipt.reused
          <<" logical="<<receipt.logical<<" deferred="<<receipt.deferred<<"\n";
 CHECK(!rc&&receipt.seen&&receipt.reused==cap&&!receipt.deferred&&!df_step(n,1)&&!df_step(cold.get(),1)&&
       snap(warm.get())==snap(n)&&snap(n)==snap(cold.get()));
 CHECK(n->sharedStaging->lease(uint32_t(a.stage))==first&&n->sharedStaging->find(peer)->state==SS::queued);
 uint32_t otherTick=0,peerTick=0;
 for(int i=0;i<16&&!otherTick;++i){
  CHECK(!df_step(n,1)&&!df_step(cold.get(),1)&&snap(n)==snap(cold.get())&&n->sharedStaging->lease(uint32_t(a.stage))==first);
  if(n->sharedStaging->find(other)->state==SS::leased)otherTick=n->s.tick;
 }
 CHECK(otherTick&&n->sharedStaging->find(peer)->state==SS::queued);
 CHECK(!cancel_shared_group(n,first)&&!cancel_shared_group(cold.get(),first));
 for(int i=0;i<16&&!peerTick;++i){
  CHECK(!df_step(n,1)&&!df_step(cold.get(),1)&&snap(n)==snap(cold.get()));
  if(n->sharedStaging->find(peer)->state==SS::leased)peerTick=n->s.tick;
 }
 CHECK(peerTick>otherTick&&n->sharedStaging->lease(uint32_t(a.stage))==peer&&stage584_clean(n)&&checkpoint(n)&&replay_equal(n,origin));
 for(const auto& cmd:journal_of(n))CHECK(cmd.kind!=229);
 std::cout<<"PASS Stage593 auto_admission selection_work="<<selectionWork<<" retained_admission_work="<<receipt.reused
          <<" publication_work="<<receipt.logical<<" independent_tick="<<otherTick<<" peer_tick="<<peerTick
          <<" rollback=PASS cold_admission=PASS nonpreemptive=PASS release=PASS replay=PASS\n";return 0;
}
// Test real ordinary-tick terrain churn on a maximum canonical world.
// Strict reference retains quiet prefixes but drops them on ANY revision
// change, reproducing v2i.51 behavior without a production policy switch.
struct Stage593AutoTerrainObservation {
 bool cached=false,changed=false,observed=false,unread=false,lifetime=false;
 size_t work=0;
};
static DFWorld* stage593_auto_terrain_world=nullptr;
static bool stage593_auto_terrain_strict=false;
static Stage593AutoTerrainObservation stage593_auto_terrain;
static void stage593_auto_terrain_observe(){
 auto n=stage593_auto_terrain_world;
 if(!n||!n->schedulerStorage.automatic)return;
 const auto& st=*n->schedulerStorage.automatic;
 auto& o=stage593_auto_terrain;
 o.cached=true;o.work=n->schedulerStorage.automaticWork;
 o.changed=st.topology.revision!=n->tiles.mutationRevision;
 o.lifetime=st.generation==n->schedulerGeneration.value&&st.journalSize==n->journal.size();
 for(size_t k=0;k<n->tiles.lastMutation.size();++k)
  if(n->tiles.lastMutation[k]>st.topology.revision){
   if(st.terrainReads.contains(k))o.observed=true;else o.unread=true;
  }
 if(stage593_auto_terrain_strict&&o.changed)n->schedulerStorage.clear_automatic();
}
static int stage593_auto_localized(){
 using PS=fortress::ConstructionProjects::State;
 const DFConfig cfg{256,256,64,4,42};World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();
 uint32_t first=0,second=0;
 CHECK(stage584_modes(n)&&!enable_shared_staging(n)&&!stage593_prepare_maximum_history(n,first,second,true));
 const int z=n->dwarves[0].z,target=n->index(4,64,z),remote=n->index(240,240,z+6),local=n->index(12,72,z+5);
 CHECK(remote>=0&&local>=0&&n->tiles.chunk_index(target)==n->tiles.chunk_index(local)&&
       n->tiles.chunk_index(target)!=n->tiles.chunk_index(remote));
 CHECK(!df_add_water(n,240,240,z+6)&&!configure_automatic_shared_scheduler(n,1,65536,65536)&&
       !configure_automatic_shared_lifecycle(n,true)&&!df_journal_begin(n));
 auto origin=snap(n);CHECK(!origin.empty()&&origin[4]==176);
 World strict(df_load(origin.data(),uint32_t(origin.size())),df_destroy);CHECK(strict);
 size_t checks=0,remoteRebases=0,observedRejects=0,commandRejects=0,warmReused=0,strictReused=0,logical=0,peak=0;
 double warmMs=0,strictMs=0;
 struct Receipt {int rc=0;Stage593AutoWorkReceipt work;Stage593AutoTerrainObservation terrain;double ms=0;};
 auto step=[&](DFWorld* q,bool isStrict){
  stage593_auto_terrain_world=q;stage593_auto_terrain_strict=isStrict;stage593_auto_terrain={};stage593_auto_work={};
  global_shared_due_probe=stage593_auto_terrain_observe;global_shared_auto_work_probe=stage593_auto_work_observe;
  auto start=std::chrono::steady_clock::now();int rc=df_step(q,1);
  double ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
  global_shared_due_probe=nullptr;global_shared_auto_work_probe=nullptr;stage593_auto_terrain_world=nullptr;
  return Receipt{rc,stage593_auto_work,stage593_auto_terrain,ms};
 };
 auto tick=[&](){
  auto a=step(n,false),b=step(strict.get(),true);++checks;
  const auto& t=a.terrain;
  std::cout<<"Stage593 auto_localized tick="<<n->s.tick<<" changed="<<t.changed<<" observed="<<t.observed
           <<" unread="<<t.unread<<" lifetime="<<t.lifetime<<" warm_reused="<<a.work.reused
           <<" strict_reused="<<b.work.reused<<" logical="<<a.work.logical<<" rc="<<a.rc<<"/"<<b.rc<<"\n";
  if(a.rc||b.rc||!a.work.seen||!b.work.seen||a.work.logical!=b.work.logical||
     a.work.deferred!=b.work.deferred||a.work.reused>a.work.logical||b.work.reused>b.work.logical||
     (b.terrain.changed&&b.work.reused)||n->schedulerStorage.selection||strict->schedulerStorage.selection||
     !stage584_clean(n)||snap(n)!=snap(strict.get())||SelectionTerrainReadScope::active)return false;
  if(t.cached&&!t.lifetime){if(a.work.reused)return false;++commandRejects;}
  if(t.cached&&t.lifetime&&t.changed&&t.observed){if(a.work.reused)return false;++observedRejects;}
  if(t.cached&&t.lifetime&&t.changed&&t.unread&&!t.observed&&a.work.reused){
   if(a.work.reused!=t.work||b.work.reused)return false;
   ++remoteRebases;
  }
  if(n->schedulerStorage.automatic){
   auto scratch=n->schedulerStorage.automatic->scratch_bytes();
   if(scratch>n->tiles.size()*sizeof(int)||n->schedulerStorage.automaticWork!=a.work.logical)return false;
   peak=std::max(peak,scratch);
  }
  warmReused+=a.work.reused;strictReused+=b.work.reused;logical+=a.work.logical;warmMs+=a.ms;strictMs+=b.ms;
  return true;
 };
 CHECK(tick()&&n->schedulerStorage.automatic&&n->schedulerStorage.automatic->scratch_bytes()==16777216);
 CHECK(n->schedulerStorage.automatic->terrainReads.contains(n->tiles.chunk_index(target))&&
       !n->schedulerStorage.automatic->terrainReads.contains(n->tiles.chunk_index(remote)));
 // Water falls across multiple ticks, without another public mutation.
 for(int i=0;i<5;++i)CHECK(tick()&&n->structuralWorkshops.empty());
 CHECK(remoteRebases>=2&&warmReused>strictReused);
 // Actual cold load of the strict reference while warm work survives.
 auto cp=snap(strict.get());strict.reset(df_load(cp.data(),uint32_t(cp.size())));
 CHECK(strict&&!strict->schedulerStorage.automatic&&snap(strict.get())==cp);
 // Public edits retain the strict lifetime fence, even if remote.
 CHECK(!df_add_water(n,240,240,z+6)&&!df_add_water(strict.get(),240,240,z+6)&&tick()&&commandRejects);
 // Water in the already-observed target chunk moves during subsequent
 // ordinary ticks. Reject those prefixes even without a lifetime change.
 CHECK(!df_add_water(n,12,72,z+5)&&!df_add_water(strict.get(),12,72,z+5)&&tick());
 for(int i=0;i<4;++i)CHECK(tick()&&n->structuralWorkshops.empty());
 CHECK(observedRejects>=2&&commandRejects>=2);
 // Failure at the outer rollback image must clear a live rebased prefix,
 // preserve canonical bytes, and permit the same successful retry.
 CHECK(n->schedulerStorage.automatic);
 cp=snap(n);auto commands=journal_of(n);
 arm_lifecycle_fault("auto_localized_backup",0);int rc=df_step(n,1);disarm_lifecycle_fault();
 CHECK(rc==-3&&!n->schedulerStorage.automatic&&!n->schedulerStorage.automaticWork&&
       snap(n)==cp&&command_equal(journal_of(n),commands)&&tick());
 // Raise the allowance; both groups must activate on identical ticks.
 CHECK(!configure_automatic_shared_scheduler(n,1,65536,16777216)&&
       !configure_automatic_shared_scheduler(strict.get(),1,65536,16777216));
 uint32_t firstTick=0,secondTick=0;
 for(int i=0;i<32&&!secondTick;++i){
  CHECK(tick());
  if(n->constructionProjects->find(first)->state==PS::active&&!firstTick)firstTick=n->s.tick;
  if(n->constructionProjects->find(second)->state==PS::active)secondTick=n->s.tick;
 }
 CHECK(firstTick&&secondTick>firstTick&&n->structuralWorkshops.size()==64&&peak==16777216&&
       !n->schedulerStorage.automatic&&stage584_clean(n)&&snap(n)==snap(strict.get())&&replay_equal(n,origin));
 for(const auto& cmd:journal_of(n))CHECK(cmd.kind!=215&&cmd.kind!=216&&cmd.kind!=229);
 std::cout<<"PASS Stage593 auto_localized cells=4194304 requests=4096 projects=128 checks="<<checks
          <<" remote_rebases="<<remoteRebases<<" observed_rejections="<<observedRejects<<" command_rejections="<<commandRejects
          <<" warm_reused="<<warmReused<<" strict_reused="<<strictReused<<" logical_work="<<logical
          <<" warm_step_ms="<<warmMs<<" strict_step_ms="<<strictMs<<" peak_scratch_bytes="<<peak
          <<" first_tick="<<firstTick<<" second_tick="<<secondTick<<" cold_load=PASS rollback=PASS replay=PASS\n";return 0;
}
// Synthetic isolated negative seam, using actual automatic due ticks.
// No persistence or physical publication claim for private preparation.
static int stage593_auto_negative(){
 using Budget=DFWorld::GlobalSupportBudget;
 using State=GlobalSelectionContinuation;
 DFConfig cfg{32,16,8,0,42};World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();
 n->graphSupport=true;n->foundationSupport=true;n->surfaceNavigation=true;n->staircaseSupport=true;n->structuralNutrition=true;
 n->constructionProjects=std::make_unique<fortress::ConstructionProjects>(uint32_t(n->tiles.size()));
 n->sharedStaging=std::make_unique<fortress::SharedStagingRequests>(uint32_t(n->tiles.size()));
 const int target=n->index(15,8,4),stage=n->index(14,8,4),boundary=n->index(16,8,3);
 for(int y=0;y<16;++y){
  for(int x=0;x<16;++x){int a=n->index(x,y,0);n->tiles[a].material=0;n->tiles.changed(a);}
  for(int z=0;z<4;++z){int a=n->index(16,y,z);n->tiles[a].material=0;n->tiles.changed(a);}
 }
 CHECK(n->constructionProjects->create(10,{uint32_t(target)},{},{11})==1&&n->sharedStaging->enqueue(1,uint32_t(target),uint32_t(stage),11,10)==1);
 CHECK(next_global_shared_group(n)==0);
 size_t work=0;
 {
  auto receipt=std::make_unique<State>();Budget full(1000000);
  CHECK(resume_owned_global_selection(n,*receipt,full,true,true)==0&&receipt->terrainReads.contains(n->tiles.chunk_index(boundary))&&receipt->checks[0].seen&&!receipt->checks[0].accepted);
  work=full.used;
 }
 CHECK(work>1&&work<AutomaticSharedScheduler::maxCredit);
 const uint32_t cap=uint32_t(work-1);
 CHECK(!configure_automatic_shared_scheduler(n,1,cap,cap));
 auto step=[&](){
  stage593_auto_work={};global_shared_auto_work_probe=stage593_auto_work_observe;
  int rc=df_step(n,1);global_shared_auto_work_probe=nullptr;return rc;
 };
 auto deferred=[&](){
  auto st=n->schedulerStorage.automatic;
  return st&&st->phase==State::Phase::score&&st->checks[0].seen&&!st->checks[0].accepted&&
         !st->scratch_bytes()&&st->terrainReads.contains(n->tiles.chunk_index(boundary))&&
         n->schedulerStorage.automaticWork==cap&&n->structuralWorkshops.empty()&&
         stage593_auto_work.seen&&stage593_auto_work.deferred&&stage593_auto_work.logical==cap;
 };
 CHECK(!step()&&deferred()&&!stage593_auto_work.reused);
 CHECK(!step()&&deferred()&&stage593_auto_work.reused==cap);
 const auto gen=n->schedulerGeneration.value;const auto journalSize=n->journal.size();
 CHECK(!std::as_const(n->tiles)[boundary].material);
 // Change a field of the negative neighbor without connecting geology.
 // No command or generation change can mask the dependency check.
 n->tiles[boundary].water=1;n->tiles.changed(boundary);
 CHECK(n->schedulerGeneration.value==gen&&n->journal.size()==journalSize);
 CHECK(!step()&&deferred()&&!stage593_auto_work.reused&&n->schedulerGeneration.value==gen&&next_global_shared_group(n)==0);
 CHECK(!step()&&deferred()&&stage593_auto_work.reused==cap);
 // Open the seam, independently compare the old negative receipt with
 // the new supported winner. This final check does not publish.
 n->tiles[boundary].water=0;n->tiles[boundary].material=1;n->tiles.changed(boundary);
 auto stale=n->schedulerStorage.automatic;Budget zero(0);
 CHECK(resume_owned_global_selection(n,*stale,zero,true,true)==global_shared_selection_invalidated&&next_global_shared_group(n)==1);
 n->schedulerStorage.clear_automatic();
 auto fresh=std::make_unique<State>();Budget full(1000000);
 CHECK(resume_owned_global_selection(n,*fresh,full,true,true)==1&&n->structuralWorkshops.empty()&&!SelectionTerrainReadScope::active);
 std::cout<<"PASS Stage593 auto_negative negative_work="<<work<<" retained_work="<<cap<<" due_ticks="<<n->s.tick
          <<" negative_chunk=PASS automatic_rejection=PASS reopened_winner=PASS synthetic_scope=1\n";return 0;
}
static void stage593_auto_localized_fault_probe(){
 stage593_auto_terrain_observe();stage593_auto_due_probe();
}
// Public-command terminal admission under real ordinary-tick flow.
// Sweep the observed post-ordinary-tick allocation points in both paths.
static int stage593_auto_admission_localized(){
 using Budget=DFWorld::GlobalSupportBudget;
 using SS=fortress::SharedStagingRequests::State;
 using State=GlobalSelectionContinuation;
 size_t rejected=0,recovered=0,totalFaults=0,remoteWork=0,localWork=0,cases=0;
 for(bool observed:{false,true}){
  DFConfig cfg{48,48,8,4,42};World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();auto origin=snap(n);
  CHECK(!origin.empty()&&!df_journal_begin(n)&&stage584_modes(n)&&!enable_shared_staging(n));
  const int target=n->index(8,8,4),stage=n->index(9,8,4);
  SharedGroupSite a{target,stage,11},b{n->index(10,8,4),stage,7},c{n->index(11,8,4),n->index(12,8,4),7};
  uint32_t first=0,peer=0,other=0;
  CHECK(!df_fluid_excavate(n,8,8,2)&&!enqueue_shared_group(n,200,&a,1,nullptr,0,&first)&&
        !enqueue_shared_group(n,100,&b,1,nullptr,0,&peer)&&!enqueue_shared_group(n,0,&c,1,nullptr,0,&other));
  const int wx=observed?2:40,wy=observed?2:40,water=n->index(wx,wy,7);
  CHECK((n->tiles.chunk_index(water)==n->tiles.chunk_index(target))==observed&&!df_add_water(n,wx,wy,7));
  size_t selectionWork=0;
  {
   auto bytes=snap(n);World sizing(df_load(bytes.data(),uint32_t(bytes.size())),df_destroy);CHECK(sizing&&!df_step(sizing.get(),1));
   auto receipt=std::make_unique<State>();Budget full(1000000);
   CHECK(resume_owned_global_selection(sizing.get(),*receipt,full,true,true)==first);
   selectionWork=full.used;
  }
  CHECK(selectionWork>0&&selectionWork<AutomaticSharedScheduler::maxCredit/2);
  uint32_t cap=uint32_t(selectionWork+1);
  CHECK(!configure_automatic_shared_scheduler(n,1,cap,cap*2));
  auto initial=snap(n);CHECK(!initial.empty()&&!df_step(n,1));
  auto pending=snap(n);
  auto hasTerminal=[&](DFWorld* q){
   auto st=q->schedulerStorage.automatic;
   return st&&st->phase==State::Phase::terminal&&st->result==first&&st->admissionCursor==1&&
          st->admissionCount==1&&q->schedulerStorage.automaticWork==cap&&q->structuralWorkshops.empty()&&
          st->terrainReads.contains(q->tiles.chunk_index(target))&&st->terrainReads.contains(q->tiles.chunk_index(water))==observed;
  };
  CHECK(hasTerminal(n));
  World cold(df_load(pending.data(),uint32_t(pending.size())),df_destroy);CHECK(cold&&!cold->schedulerStorage.automatic);
  struct Result {int rc=0;size_t allocations=0;Stage593AutoWorkReceipt work;Stage593AutoTerrainObservation terrain;};
  auto step=[&](DFWorld* q,long fault){
   stage593_auto_terrain_world=q;stage593_auto_terrain_strict=false;stage593_auto_terrain={};stage593_auto_work={};
   auto_fault_point=fault;global_shared_due_probe=stage593_auto_localized_fault_probe;
   global_shared_auto_work_probe=stage593_auto_work_observe;
   int rc=df_step(q,1);size_t count=scalar_allocations-auto_fault_begin;
   global_shared_due_probe=nullptr;global_shared_auto_work_probe=nullptr;stage593_auto_terrain_world=nullptr;
   auto_fault_point=-1;disarm_lifecycle_fault();
   return Result{rc,count,stage593_auto_work,stage593_auto_terrain};
  };
  auto aResult=step(n,-1),bResult=step(cold.get(),-1);
  std::cout<<"Stage593 auto_admission_localized observed="<<observed<<" changed="<<aResult.terrain.changed
           <<" read_change="<<aResult.terrain.observed<<" unread_change="<<aResult.terrain.unread
           <<" reused="<<aResult.work.reused<<" logical="<<aResult.work.logical<<" allocations="<<aResult.allocations
           <<" rc="<<aResult.rc<<"/"<<bResult.rc<<"\n";
  CHECK(!aResult.rc&&!bResult.rc&&aResult.terrain.cached&&aResult.terrain.lifetime&&aResult.terrain.changed&&
        aResult.terrain.observed==observed&&(observed||aResult.terrain.unread)&&aResult.work.seen&&bResult.work.seen&&
        aResult.work.reused==(observed?0:cap)&&!bResult.work.reused&&aResult.work.logical==bResult.work.logical&&
        !aResult.work.deferred&&!bResult.work.deferred&&snap(n)==snap(cold.get())&&stage584_clean(n));
  CHECK(n->sharedStaging->lease(uint32_t(stage))==first&&n->sharedStaging->find(peer)->state==SS::queued&&n->structuralWorkshops.size()==1);
  if(observed)localWork=aResult.work.logical;else remoteWork=aResult.work.reused;
  auto expected=snap(n);CHECK(aResult.allocations>0);
  size_t variantRejected=0,variantRecovered=0;
  for(size_t k=0;k<aResult.allocations;++k){
   World probe(df_load(initial.data(),uint32_t(initial.size())),df_destroy);
   CHECK(probe&&!df_step(probe.get(),1)&&hasTerminal(probe.get())&&snap(probe.get())==pending);
   auto commands=journal_of(probe.get());auto result=step(probe.get(),long(k));
   CHECK(result.terrain.changed&&result.terrain.observed==observed&&result.terrain.lifetime);
   if(result.rc==-3){
    CHECK(snap(probe.get())==pending&&command_equal(journal_of(probe.get()),commands)&&
          !probe->schedulerStorage.automatic&&!probe->schedulerStorage.selection&&stage584_clean(probe.get()));
    CHECK(!df_step(probe.get(),1)&&snap(probe.get())==expected);++variantRejected;
   }else{
    CHECK(!result.rc&&snap(probe.get())==expected&&stage584_clean(probe.get()));++variantRecovered;
   }
  }
  CHECK(variantRejected&&variantRejected+variantRecovered==aResult.allocations);
  rejected+=variantRejected;recovered+=variantRecovered;totalFaults+=aResult.allocations;
  uint32_t otherTick=0,peerTick=0;
  for(int i=0;i<16&&!otherTick;++i){
   CHECK(!df_step(n,1)&&!df_step(cold.get(),1)&&snap(n)==snap(cold.get())&&n->sharedStaging->lease(uint32_t(stage))==first);
   if(n->sharedStaging->find(other)->state==SS::leased)otherTick=n->s.tick;
  }
  CHECK(otherTick&&n->sharedStaging->find(peer)->state==SS::queued&&!cancel_shared_group(n,first)&&!cancel_shared_group(cold.get(),first));
  for(int i=0;i<16&&!peerTick;++i){
   CHECK(!df_step(n,1)&&!df_step(cold.get(),1)&&snap(n)==snap(cold.get()));
   if(n->sharedStaging->find(peer)->state==SS::leased)peerTick=n->s.tick;
  }
  CHECK(peerTick>otherTick&&n->sharedStaging->lease(uint32_t(stage))==peer&&stage584_clean(n)&&checkpoint(n)&&replay_equal(n,origin));
  for(const auto& cmd:journal_of(n))CHECK(cmd.kind!=229);
  std::cout<<"Stage593 auto_admission_localized fault_receipt observed="<<observed<<" rejected="<<variantRejected
           <<" recovered="<<variantRecovered<<" other_tick="<<otherTick<<" peer_tick="<<peerTick<<"\n";++cases;
 }
 CHECK(cases==2&&remoteWork&&localWork&&rejected+recovered==totalFaults);
 std::cout<<"PASS Stage593 auto_admission_localized cases="<<cases<<" remote_reused="<<remoteWork
          <<" observed_logical_work="<<localWork<<" allocations="<<totalFaults<<" rejected="<<rejected<<" recovered="<<recovered
          <<" cold=PASS rollback=PASS nonpreemptive=PASS release=PASS replay=PASS\n";return 0;
}
// Feature228 public entry points: no private mutations after prerequisites.
// Read-only fixed word buffers, config faults, automatic physical lifecycle,
// migration, cancellation, disabled policy and exact replay.
static int stage593_auto_public(){
 using PS=fortress::ConstructionProjects::State;
 DFConfig cfg{24,24,8,8,42};World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();auto origin=snap(n);
 CHECK(df_abi_version()==1&&df_feature_version()>=228&&!origin.empty()&&!df_journal_begin(n));
 std::array<uint32_t,8> policy{};policy.fill(99);
 CHECK(df_copy_automatic_shared_policy(nullptr,policy.data(),8)==-1&&df_copy_automatic_shared_policy(n,nullptr,0)==8&&
       df_copy_automatic_shared_policy(n,policy.data(),7)==-1&&df_copy_automatic_shared_policy(n,nullptr,8)==-1&&
       std::all_of(policy.begin(),policy.end(),[](uint32_t v){return v==99;}));
 const std::array<uint32_t,8> disabled{};
 CHECK(df_copy_automatic_shared_policy(n,policy.data(),8)==8&&policy==disabled);
 CHECK(df_enable_shared_staging(n)==-2&&df_configure_automatic_shared_scheduler(n,1,128,16384)==-2&&
       df_configure_automatic_shared_lifecycle(n,1)==-2&&df_copy_shared_requests(n,0,nullptr,0)==-2&&snap(n)==origin);
 CHECK(stage584_modes(n)&&!df_enable_shared_staging(n));
 auto setup=snap(n);auto commands=journal_of(n);
 CHECK(!df_enable_shared_staging(n)&&snap(n)==setup&&command_equal(journal_of(n),commands));
 CHECK(df_configure_automatic_shared_scheduler(n,1025,128,16384)==-1&&
       df_configure_automatic_shared_scheduler(n,0,128,128)==-1&&
       df_configure_automatic_shared_scheduler(n,1,0,128)==-1&&
       df_configure_automatic_shared_scheduler(n,1,256,128)==-1&&
       df_configure_automatic_shared_scheduler(n,1,1,134217729)==-1&&
       df_configure_automatic_shared_lifecycle(n,2)==-1&&snap(n)==setup&&command_equal(journal_of(n),commands));
 uint32_t first=999,peer=999,other=999,cancelled=999;
 uint32_t a=2395,sa=2396,ar=11,b=2397,br=7,c=2429,sc=2430,d=2379,sd=2380;
 auto xyz=n->pos(int(a));CHECK(!df_fluid_excavate(n,xyz[0],xyz[1],xyz[2]-2));
 setup=snap(n);commands=journal_of(n);
 CHECK(df_enqueue_shared_group(n,200,&a,&sa,nullptr,1,nullptr,0,&first)==-1&&
       df_enqueue_shared_group(n,200,&a,&sa,&ar,33,nullptr,0,&first)==-1&&first==999&&snap(n)==setup&&command_equal(journal_of(n),commands));
 CHECK(!df_enqueue_shared_group(n,200,&a,&sa,&ar,1,nullptr,0,&first)&&first==1&&
       !df_enqueue_shared_group(n,190,&b,&sa,&br,1,nullptr,0,&peer)&&peer==2&&
       !df_enqueue_shared_group(n,100,&c,&sc,&br,1,nullptr,0,&other)&&other==3&&
       !df_enqueue_shared_group(n,0,&d,&sd,&br,1,nullptr,0,&cancelled)&&cancelled==4);
 CHECK(!df_cancel_shared_group(n,cancelled)&&df_migrate_completed_shared_staging(n,first,a-1)==-2);
 std::array<uint32_t,4> ids{};ids.fill(99);
 CHECK(df_copy_shared_requests(n,0,nullptr,0)==4&&df_copy_shared_requests(n,0,ids.data(),3)==-1&&
       std::all_of(ids.begin(),ids.end(),[](uint32_t v){return v==99;})&&df_copy_shared_requests(n,0,ids.data(),4)==4&&
       ids[0]==1&&ids[1]==2&&ids[2]==3&&ids[3]==4);
 CHECK(df_copy_shared_requests(n,peer,nullptr,0)==1&&df_copy_shared_requests(n,999,nullptr,0)==-2);
 std::array<uint32_t,7> info{};info.fill(99);
 CHECK(df_copy_shared_request_info(n,first,nullptr,0)==7&&df_copy_shared_request_info(n,first,info.data(),6)==-1&&
       df_copy_shared_request_info(n,999,info.data(),7)==-2&&std::all_of(info.begin(),info.end(),[](uint32_t v){return v==99;}));
 CHECK(df_copy_shared_request_info(n,cancelled,info.data(),7)==7&&info[6]==3);
 // Force the journal reserve allocation to fail without relying on the
 // implementation's previous vector capacity. Observe canonical rollback.
 auto before=snap(n);commands=journal_of(n);
 {decltype(n->journal) tight(n->journal.begin(),n->journal.end());n->journal.swap(tight);}
 arm_lifecycle_fault("public_scheduler_configure",0);int rc=df_configure_automatic_shared_scheduler(n,1,128,16384);disarm_lifecycle_fault();
 CHECK(rc==-3&&snap(n)==before&&command_equal(journal_of(n),commands));
 CHECK(!df_configure_automatic_shared_scheduler(n,1,128,16384)&&!df_configure_automatic_shared_lifecycle(n,1));
 auto configured=snap(n);commands=journal_of(n);
 CHECK(!df_configure_automatic_shared_scheduler(n,1,128,16384)&&!df_configure_automatic_shared_lifecycle(n,1)&&
       snap(n)==configured&&command_equal(journal_of(n),commands));
 CHECK(df_copy_automatic_shared_policy(n,policy.data(),8)==8&&policy[0]==1&&policy[1]==0&&policy[2]==1&&policy[3]==128&&policy[4]==16384&&policy[5]==128&&policy[6]==1);
 int z=n->dwarves[0].z;
 CHECK(!df_supply_structural_item(n,4,1,1,z)&&!df_supply_structural_item(n,4,2,1,z)&&!df_supply_structural_item(n,4,3,1,z));
 auto cp=snap(n);World cold(df_load(cp.data(),uint32_t(cp.size())),df_destroy);CHECK(cold);
 auto done=[&](DFWorld* q,uint32_t id){return q->constructionProjects->find(id)->state==PS::completed;};
 bool migrated=false;uint32_t migrationTick=0,peerTick=0;size_t checks=0;
 for(int i=0;i<600&&!(done(n,first)&&done(n,other)&&done(n,peer));++i){
  CHECK(!df_step(n,1)&&!df_step(cold.get(),1)&&snap(n)==snap(cold.get())&&stage584_clean(n));++checks;
  if(!migrated){
   CHECK(df_copy_shared_request_info(n,peer,info.data(),7)==7&&info[6]==0);
   if(done(n,first)){
    CHECK(!df_migrate_completed_shared_staging(n,first,a-1)&&!df_migrate_completed_shared_staging(cold.get(),first,a-1));
    migrated=true;migrationTick=n->s.tick;
    CHECK(df_copy_shared_request_info(n,first,info.data(),7)==7&&info[3]==sa&&info[6]==2&&n->explicit_construction_stage(int(a))==int(a-1));
   }
  }else if(!peerTick&&n->constructionProjects->find(peer)->state!=PS::draft)peerTick=n->s.tick;
 }
 CHECK(migrated&&peerTick>migrationTick&&done(n,first)&&done(n,other)&&done(n,peer)&&snap(n)==snap(cold.get()));
 CHECK(df_copy_automatic_shared_policy(n,policy.data(),8)==8&&policy[7]==n->s.tick&&policy[6]==1&&checkpoint(n)&&replay_equal(n,origin));
 auto tick=n->s.tick;CHECK(!df_configure_automatic_shared_scheduler(n,0,0,0)&&df_copy_automatic_shared_policy(n,policy.data(),8)==8&&
       policy[0]==1&&policy[1]==0&&policy[2]==0&&policy[3]==0&&policy[4]==0&&policy[5]==0&&policy[6]==0&&policy[7]==tick&&checkpoint(n)&&replay_equal(n,origin));
 for(const auto& cmd:journal_of(n))CHECK(cmd.kind!=215&&cmd.kind!=216&&cmd.kind!=229);
 std::cout<<"PASS Stage593 auto_public feature="<<df_feature_version()<<" checks="<<checks<<" migration_tick="<<migrationTick
          <<" peer_tick="<<peerTick<<" completed_tick="<<tick<<" buffers=PASS config_fault=PASS idempotent=PASS replay=PASS disabled=PASS\n";return 0;
}
int main(int argc,char** argv){
 lifecycle_diagnostics();
 std::set_terminate([](){std::fprintf(stderr,"STAGE593_TERMINATE phase=%s point=%ld remaining=%ld selection_site=%s\n",lifecycle_fault_phase,lifecycle_fault_point,fail_after,global_shared_fault_site);std::fflush(stderr);stage593_termination_stack();std::abort();});
 std::cout<<std::unitbuf;std::cerr<<std::unitbuf;
 std::string mode=argc==2?argv[1]:"";return mode=="history"?stage593_history():mode=="indirect"?stage593_indirect():mode=="contention"?stage593_contention():mode=="support"?stage593_support():mode=="maximum"?stage593_maximum():mode=="physical"?stage593_physical():mode=="arbitration"?stage593_arbitration():mode=="budget"?stage593_budget():mode=="resume"?stage593_resume():mode=="nested"?stage593_nested():mode=="preflight"?stage593_preflight():mode=="selection"?stage593_selection():mode=="lifetime"?stage593_lifetime():mode=="cross_tick"?stage593_cross_tick():mode=="localized"?stage593_localized():mode=="combined"?stage593_combined():mode=="receipt_acquire"?stage593_receipt_acquire():mode=="owned_budget"?stage593_owned_budget():mode=="receipt_authority"?stage593_receipt_authority():mode=="receipt_contention"?stage593_contention(true):mode=="receipt_physical"?stage593_physical(true):mode=="receipt_boundary"?stage593_receipt_boundary():mode=="receipt_maximum"?stage593_receipt_maximum():mode=="auto_epoch"?stage593_auto_epoch():mode=="auto_faults"?stage593_auto_faults():mode=="auto_lifecycle"?stage593_auto_lifecycle():mode=="auto_maximum"?stage593_auto_maximum():mode=="auto_reuse"?stage593_auto_reuse():mode=="auto_retained_maximum"?stage593_auto_retained_maximum():mode=="auto_admission"?stage593_auto_admission():mode=="auto_localized"?stage593_auto_localized():mode=="auto_negative"?stage593_auto_negative():mode=="auto_admission_localized"?stage593_auto_admission_localized():mode=="auto_public"?stage593_auto_public():1;
}
