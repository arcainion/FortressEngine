#include "coordinator/material_envelope.h"
#include "fortress.h"
#include "burial.h"
#include "rescue_reservations.h"
#include "construction_projects.h"
#include "shared_staging_requests.h"
#include "rescue_frontier.h"
#include "structural_load.h"
#include <algorithm>
#include <atomic>
#include <iterator>
#ifdef DF_RESCUE_PROFILE
#include <chrono>
#endif
#include <climits>
#include <tuple>
#include <array>
#include <limits>
#include <queue>
#include <vector>
#include <cstdint>
#include <cstdlib>
#include <type_traits>
#include <set>
#include <unordered_set>
#include <map>
#include <memory>
#include <cstring>
#include <stdexcept>
#include <utility>
static_assert(sizeof(DFConfig)==20 && sizeof(DFTile)==28 && sizeof(DFDwarf)==68 && sizeof(DFStats)==44);
namespace {
struct Recipe { int first, second, output, ticks; };
constexpr Recipe recipes[]={{1,0,0,30},{1,0,3,30},{3,3,4,30},{2,5,6,100},{6,6,7,150},{8,0,9,20},{9,0,10,50},{9,0,11,50}};
constexpr bool accepts(int kind,int slot,int type){return (kind==0&&slot==0&&type==3)||type==(slot?recipes[kind].second:recipes[kind].first);}
}
// Opt-in test diagnostic only: no allocation, persistent state, or ABI.
#ifdef FE_DEMOLITION_FAULT_TRACE
static thread_local const char* demolition_fault_site="outside demolition";
#define FE_DEMOLITION_SITE(label) (demolition_fault_site=(label))
#else
#define FE_DEMOLITION_SITE(label) ((void)0)
#endif
// Test-only phase receipt for global shared construction arbitration.
#ifdef FE_GLOBAL_SHARED_FAULT_TRACE
static thread_local const char* global_shared_fault_site="outside selection";
// Qualification-only injection boundary after ordinary tick work and
// before automatic selection. Not present in production library builds.
static thread_local void (*global_shared_due_probe)()=nullptr;
static thread_local void (*global_shared_tick_phase_probe)(unsigned)=nullptr;
#define FE_TICK_PHASE(n) do{if(global_shared_tick_phase_probe)global_shared_tick_phase_probe(n);}while(0)
static thread_local void (*global_shared_due_backup_probe)()=nullptr;
static thread_local void (*global_shared_receipt_backup_probe)()=nullptr;
static thread_local void (*global_shared_auto_work_probe)(size_t,size_t,bool)=nullptr;
#define FE_GLOBAL_SHARED_SITE(label) (global_shared_fault_site=(label))
#else
#define FE_GLOBAL_SHARED_SITE(label) ((void)0)
#define FE_TICK_PHASE(n) ((void)0)
#endif
// Keep the exception-to-status boundary out of MSVC's caller inlining.
#if defined(_MSC_VER)
#define FE_GLOBAL_SHARED_NOINLINE __declspec(noinline)
#elif defined(__GNUC__) || defined(__clang__)
#define FE_GLOBAL_SHARED_NOINLINE __attribute__((noinline))
#else
#define FE_GLOBAL_SHARED_NOINLINE
#endif
// Keep the allocating global support paths separate from the legacy
// cached dispatcher. Diagnostic builds may omit the leaf noinline hints.
#if defined(FE_GLOBAL_SUPPORT_DIAGNOSTIC_INLINE)
#define FE_GLOBAL_SUPPORT_NOINLINE
#else
#define FE_GLOBAL_SUPPORT_NOINLINE FE_GLOBAL_SHARED_NOINLINE
#endif
static void collect_demolition_hazards(DFWorld* w);
static void schedule_bridge_spans(DFWorld* w);
// Supply outer envelope geometry to nested legacy validation on this thread only.
static thread_local const std::map<int,int>* bridgeLoadPlans=nullptr;
// Only envelope172 may authorize generalized strict terrain records in its inner bridge envelope.
static thread_local bool strictTerrainLoad=false;
static thread_local const std::set<int>* naturalStairLoadPairs=nullptr;
static thread_local bool bridgeLoadAutomatic=false, bridgeLoadAccess=false, bridgeLoadDrain=false, bridgeLoadBottom=false;
struct BridgeLoadScope {
 const std::map<int,int>* prior;const std::set<int>* priorNatural;bool priorAutomatic,priorAccess,priorDrain,priorBottom;
 explicit BridgeLoadScope(const std::map<int,int>* p,bool automatic,bool access=false,bool drain=false,bool bottom=false,const std::set<int>* natural=nullptr):prior(bridgeLoadPlans),priorNatural(naturalStairLoadPairs),priorAutomatic(bridgeLoadAutomatic),priorAccess(bridgeLoadAccess),priorDrain(bridgeLoadDrain),priorBottom(bridgeLoadBottom){bridgeLoadPlans=p;bridgeLoadAutomatic=automatic;bridgeLoadAccess=access;bridgeLoadDrain=drain;bridgeLoadBottom=bottom;naturalStairLoadPairs=natural;}
 ~BridgeLoadScope(){bridgeLoadPlans=prior;bridgeLoadAutomatic=priorAutomatic;bridgeLoadAccess=priorAccess;bridgeLoadDrain=priorDrain;bridgeLoadBottom=priorBottom;naturalStairLoadPairs=priorNatural;}
};
// Deep-copy ownership for structural-phase rollback; never alias the ledger.
template<class T> struct RollbackOwned : std::unique_ptr<T> {
 using Base=std::unique_ptr<T>;
 using Base::Base; using Base::operator=;
 RollbackOwned()=default;
 RollbackOwned(const RollbackOwned& x):Base(x?std::make_unique<T>(*x):nullptr){}
 RollbackOwned(RollbackOwned&&) noexcept=default;
 RollbackOwned& operator=(RollbackOwned&&) noexcept=default;
};
// Dense lattice and navigation state: share bounded pages in a rollback image.
// Page indices are linear tile indices; serialization remains unchanged.
// Copying the directory can allocate, but never modifies its source.
template<class T,size_t PageSize=4096> class RollbackPages {
 static constexpr size_t pageSize=PageSize;
 using Page=std::array<T,pageSize>;
 std::vector<std::shared_ptr<Page>> pages;
 size_t count=0;
public:
 RollbackPages()=default;
 RollbackPages(const RollbackPages&)=default;
 RollbackPages& operator=(const RollbackPages&)=default;
 RollbackPages(RollbackPages&& other) noexcept {swap(other);}
 RollbackPages& operator=(RollbackPages&& other) noexcept {if(this!=&other){clear();swap(other);}return *this;}
 void clear() noexcept {pages.clear();count=0;}
 explicit RollbackPages(size_t n,T value=T{}) {assign(n,value);}
 size_t size() const noexcept {return count;}
 bool empty() const noexcept {return count==0;}
 void swap(RollbackPages& other) noexcept {pages.swap(other.pages);std::swap(count,other.count);}
 void assign(size_t n,T value){RollbackPages next;next.pages.reserve((n+pageSize-1)/pageSize);for(size_t i=0;i<n;i+=pageSize){auto p=std::make_shared<Page>();p->fill(value);next.pages.push_back(std::move(p));}next.count=n;swap(next);}
 // For derived sparse tables, a uniform sentinel page can be shared
 // across logical pages. Every mutable access still detaches via prepare().
 void assign_uniform_shared(size_t n,T value){
  RollbackPages next;
  if(n){auto p=std::make_shared<Page>();p->fill(value);next.pages.assign((n+pageSize-1)/pageSize,p);}
  next.count=n;swap(next);
 }
 // Sequential cold publication: fill pages directly rather than calling
 // prepare()/operator[] for every cell. No partially published directory.
 template<class Generate> void assign_generated(size_t n,Generate generate){
  RollbackPages next;next.pages.reserve((n+pageSize-1)/pageSize);
  for(size_t i=0;i<n;i+=pageSize){
   auto p=std::make_shared<Page>();size_t length=std::min(pageSize,n-i);
   for(size_t j=0;j<length;++j)(*p)[j]=generate(i+j);
   next.pages.push_back(std::move(p));
  }
  next.count=n;swap(next);
 }
 void resize(size_t n){if(n==count)return;RollbackPages next(n);for(size_t i=0;i<std::min(n,count);++i)next[i]=std::as_const(*this)[i];swap(next);}
 const T& operator[](size_t i)const noexcept{return (*pages[i/pageSize])[i%pageSize];}
 void prepare(size_t i){auto& p=pages[i/pageSize];if(!p.unique())p=std::make_shared<Page>(*p);}
 T& operator[](size_t i){prepare(i);return (*pages[i/pageSize])[i%pageSize];}
 // Test/diagnostic identity only; does not expose mutable page storage.
 const void* page_identity(size_t i)const noexcept{return pages[i/pageSize].get();}
};
// Noncanonical lifetime stamp. No allocation, and rollback assignment
// must never restore a prior receipt's generation. Saturate at zero
// (fail closed) instead of reusing a generation after counter exhaustion.
static uint64_t next_scheduler_generation() noexcept {
 static std::atomic<uint64_t> next{1};
 auto value=next.load(std::memory_order_relaxed);
 while(value&&value!=UINT64_MAX){
  if(next.compare_exchange_weak(value,value+1,std::memory_order_relaxed))return value;
 }
 return 0;
}
struct SchedulerGeneration {
 uint64_t value=next_scheduler_generation();
 SchedulerGeneration()noexcept=default;
 SchedulerGeneration(const SchedulerGeneration&)noexcept{}
 SchedulerGeneration(SchedulerGeneration&&)noexcept{}
 SchedulerGeneration& operator=(const SchedulerGeneration&)noexcept{invalidate();return *this;}
 SchedulerGeneration& operator=(SchedulerGeneration&&)noexcept{invalidate();return *this;}
 void invalidate()noexcept{value=next_scheduler_generation();}
};
// Selection-local read receipt: one bit per 16^3 chunk, maximum legal
// geometry 16*16*4 chunks. Capture only within serialized read-only
// selection calls; never persist a pointer to a continuation in a world.
// This records negative frontier reads as well as positive support.
struct SelectionTerrainReads {
 static constexpr size_t capacity=1024;
 std::array<uint64_t,capacity/64> bits{};
 bool overflow=false;
 void mark(size_t k)noexcept{if(k>=capacity){overflow=true;return;}bits[k/64]|=uint64_t(1)<<(k%64);}
 bool contains(size_t k)const noexcept{return k<capacity&&(bits[k/64]&(uint64_t(1)<<(k%64)));}
 size_t count()const noexcept{size_t n=0;for(auto word:bits)while(word){word&=word-1;++n;}return n;}
};
struct SelectionTerrainReadScope {
 static thread_local SelectionTerrainReadScope* active;
 const void* grid;SelectionTerrainReads* reads;SelectionTerrainReadScope* prior;
 SelectionTerrainReadScope(const void* g,SelectionTerrainReads* r)noexcept:grid(g),reads(r),prior(active){if(reads)active=this;}
 ~SelectionTerrainReadScope(){if(reads)active=prior;}
 static void observe(const void* grid,size_t k)noexcept{if(active&&active->grid==grid)active->reads->mark(k);}
};
thread_local SelectionTerrainReadScope* SelectionTerrainReadScope::active=nullptr;
// Derived, lazy scheduler storage. Rollback images never copy an active
// search or its scratch; assignment discards the destination receipt.
// shared_ptr supports an incomplete continuation type here and permits
// a local lifetime pin while the acquisition transaction replaces DFWorld.
struct GlobalSelectionContinuation;
struct OwnedSchedulerStorage {
 std::shared_ptr<GlobalSelectionContinuation> selection;
 // Automatic deferred work is separate from caller-driven receipts.
 std::shared_ptr<GlobalSelectionContinuation> automatic;
 size_t automaticWork=0;
 void clear_automatic()noexcept{automatic.reset();automaticWork=0;}
 OwnedSchedulerStorage()noexcept=default;
 OwnedSchedulerStorage(const OwnedSchedulerStorage&)noexcept{}
 OwnedSchedulerStorage(OwnedSchedulerStorage&&)noexcept{}
 OwnedSchedulerStorage& operator=(const OwnedSchedulerStorage&)noexcept{selection.reset();clear_automatic();return *this;}
 OwnedSchedulerStorage& operator=(OwnedSchedulerStorage&&)noexcept{selection.reset();clear_automatic();return *this;}
};
// Canonical automatic scheduling policy. Derived search receipts do
// not determine the publication tick: each due epoch reconstructs from
// the current canonical world using the persisted deterministic allowance.
struct AutomaticSharedScheduler {
 static constexpr uint32_t maxPeriod=1024,maxCredit=1u<<27;
 uint32_t epoch=0,period=0,initial=0,ceiling=0,credit=0;
 bool lifecycle=false;
 bool valid(uint32_t tick)const noexcept{
  if(!period)return !epoch&&!initial&&!ceiling&&!credit&&!lifecycle;
  if(epoch>tick||period>maxPeriod||!initial||initial>ceiling||ceiling>maxCredit||credit<initial||credit>ceiling)return false;
  uint32_t v=initial;
  while(v<credit)v=std::min(ceiling,v*2);
  return v==credit;
 }
 bool due(uint32_t tick)const noexcept{return period&&tick>epoch&&(tick-epoch)%period==0;}
 void deferred()noexcept{credit=std::min(ceiling,credit*2);}
 void completed()noexcept{credit=initial;}
};
// A history ledger is append-only during simulation, and its live buffer is
// pre-reserved for noexcept event publication. A rollback snapshot needs
// only its actual records; restoring it can reuse the destination reserve.
// Preserve that reserve on every whole-world move assignment, including
// nested rollback or staged publication. No allocation on restoration.
struct StructuralHistoryEvents : std::vector<DFStructuralHistoryEvent> {
 using Base=std::vector<DFStructuralHistoryEvent>;
 StructuralHistoryEvents()=default;
 StructuralHistoryEvents(const StructuralHistoryEvents&)=default;
 StructuralHistoryEvents(StructuralHistoryEvents&&)=default;
 StructuralHistoryEvents& operator=(const StructuralHistoryEvents&)=default;
 StructuralHistoryEvents& operator=(StructuralHistoryEvents&& other) noexcept {
  static_assert(std::is_nothrow_default_constructible<DFStructuralHistoryEvent>::value&&
                std::is_nothrow_copy_assignable<DFStructuralHistoryEvent>::value,
                "reserved history restoration must not throw");
  if(this==&other)return *this;
  if(capacity()>other.capacity()){
   // Both the size and capacity are bounded by the existing destination.
   // resize/copy of these trivial records cannot allocate or throw.
   resize(other.size());
   std::copy(other.begin(),other.end(),begin());
   other.clear();
  }else Base::operator=(std::move(other));
  return *this;
 }
};
struct DFWorld {
 SchedulerGeneration schedulerGeneration;
 OwnedSchedulerStorage schedulerStorage;
 AutomaticSharedScheduler automaticSharedScheduler;
 // Experimental isolated thermofluid state; temperature = energy / (8 + magma depth).
 static constexpr uint32_t ambientEnergy=8*293, thermalBudget=4096, maxThermalEnergy=1000000;
 RollbackOwned<fortress::BurialLedger> burial;
 bool burialSurvival=false; DFBurialStats burialStats{};
#ifdef DF_RESCUE_PROFILE
 struct RescueProfile { uint64_t ranking=0,bfs=0,route=0,calls=0; } rescueProfile;
 struct RescueTimer { uint64_t& total; std::chrono::steady_clock::time_point start=std::chrono::steady_clock::now(); ~RescueTimer(){total+=std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now()-start).count();} };
#endif
 struct RescueFailure {uint32_t target,origin,tick,reason;};
 std::map<std::pair<uint32_t,uint32_t>,RescueFailure> rescueFailures;
 bool adaptiveRescue=false; uint32_t rescueQuietTicks=0; uint32_t rescueCapacity=8; bool persistentRescue=false; std::map<int,fortress::RescueFrontier> rescueFrontiers;
 // Transient load-only records. Validate using fully restored surface/graph
 // navigation; the inner rescue envelope precedes those mode wrappers.
 std::map<int,std::vector<int>> rescueFrontierLoad;
 // One separately owned, same-level emergency access excavation. Progress is
 // authoritative; candidate discovery is bounded and recomputed after interruption.
 bool emergencyAccess=false;
 struct AccessDig {uint32_t victim=0,worker=0,tile=0,progress=0;} accessDig;
 bool corridorAccess=false;
 static constexpr unsigned corridorLimit=8,corridorWalls=3;
 std::vector<AccessDig> corridorDigs;
 bool generalAccess=false, costAwareAccess=false;
 uint32_t accessAdmissionCursor=0; // last attempted victim, persisted for fair budget rotation
 static constexpr unsigned generalSteps=8;
 struct GeneralDig {uint32_t victim=0,worker=0,progress=0;std::vector<int> path;};
 std::vector<GeneralDig> generalDigs;
 // Geometry-only weighted frontiers. Dynamic safety and worker availability
 // are checked at admission, never persisted as stale eligibility.
 bool persistentAccess=false,dynamicAccess=false,fairAccess=false,durableAccess=false,immediateAccess=false,managedAccess=false,cooledAccess=false,adaptiveAccess=false,reactiveAccess=false,preciseAccess=false,verticalAccess=false,stackedAccess=false,mixedLevelAccess=false,extendedApproach=false,completePrefixAccess=false,indexedPrefixAccess=false,stairReconstruction=false,reconstructionPolicy=false,generalReconstruction=false;
 // Authoritative opt-in append-only structural lifecycle ledger. No allocation
 // in event hooks after activation; omission is explicit rather than affecting gameplay.
 static constexpr size_t historyLimit=65536;
 bool structuralHistory=false, structuralHistoryCauses=false;
 bool hazardEvacuation=false, impactRecovery=false, schedulingClosure=false;
 int hazardScanCursor=-1; // last attempted target; persisted for fair traversal under queue churn
 unsigned hazardPreviewAttempts=0,hazardPreviewSnapshots=0; // transient diagnostic counters
 static constexpr size_t evacuationRouteLimit=256;
 std::map<uint32_t,std::vector<int>> evacuationRoutes; // remaining path including current tile
 std::set<int> evacuationHazards; // derived each tick
 bool fatalRecovery=false; // dead worker records are not physical corpse entities
 bool scheduledDemolition=false, resilientDemolition=false, evacuationDemolition=false, regionEvacuation=false, operationalDemolition=false, productionDemolition=false, egressDemolition=false;
 static constexpr unsigned demolitionLimit=64,demolitionTicks=5;
 struct DemolitionJob {int recipe,uid;uint32_t worker=0,progress=0;int face=-1;};
 std::map<int,DemolitionJob> demolitionJobs;
 std::set<uint32_t> demolitionWorked;
 unsigned demolitionPreviews=0;
 bool demolition_face(int a) const {return general_open_safe(a)&&!tiles[a].water&&!unsafe_heat(a);}
 bool demolition_identity(int a,const DemolitionJob& job) const {auto p=pos(a);int r=0,u=0;return df_get_construction_provenance(this,p[0],p[1],p[2],&r,&u)==2&&r==job.recipe&&u==job.uid;}
 bool demolition_rescue_reserved(uint32_t id) const {
  if(rescueWorker==id||accessDig.worker==id)return true;
  for(const auto& e:rescueJobs.jobs())if(e.second.worker==id)return true;
  for(const auto& e:corridorDigs)if(e.worker==id)return true;
  for(const auto& e:generalDigs)if(e.worker==id)return true;
  return false;
 }
 bool evacuation_hazard(int a) const {return demolitionJobs.count(a)||evacuationHazards.count(a);}
 bool evacuate_hazard(size_t i,int at){
  auto id=uint32_t(i+1);auto& d=dwarves[i];
  if(!evacuation_hazard(at)||!demolition_face(at)||tasks[i].target>=0||building[i]>=0||hauling[i]>=0||nutrition[i]>=0||demolition_rescue_reserved(id)){evacuationRoutes.erase(id);return false;}
  auto valid=[&](const std::vector<int>& path){if(path.size()<2||path.front()!=at||evacuation_hazard(path.back()))return false;for(size_t j=1;j<path.size();++j){auto ns=neighbors(path[j-1]);auto k=std::find(ns.begin(),ns.end(),path[j]);if(k==ns.end()||!edge(path[j-1],path[j],int(k-ns.begin()))||!demolition_face(path[j])||(j+1<path.size()&&!evacuation_hazard(path[j])))return false;}return true;};
  auto it=evacuationRoutes.find(id);
  if(it==evacuationRoutes.end()||!valid(it->second)){
   evacuationRoutes.erase(id);
   struct Node{int tile,parent;};std::vector<Node> q{{at,-1}};std::set<int> seen{at};int goal=-1;
   for(size_t head=0;head<q.size()&&escapeBudget&&goal<0;++head){--escapeBudget;auto ns=neighbors(q[head].tile);for(int k=0;k<6;++k){int b=ns[k];if(!edge(q[head].tile,b,k)||!demolition_face(b)||seen.count(b)||q.size()>=evacuationRouteLimit)continue;seen.insert(b);q.push_back({b,int(head)});if(!evacuation_hazard(b)){goal=int(q.size()-1);break;}}}
   if(goal<0)return true;
   std::vector<int> path;for(int j=goal;j>=0;j=q[j].parent)path.push_back(q[j].tile);std::reverse(path.begin(),path.end());it=evacuationRoutes.emplace(id,std::move(path)).first;
  }
  auto& path=it->second;auto p=pos(path[1]);d.x=p[0];d.y=p[1];d.z=p[2];d.activity=1;path.erase(path.begin());if(path.size()==1)evacuationRoutes.erase(it);return true;
 }
 void reconcile_evacuation(){if(!hazardEvacuation)return;for(auto it=evacuationRoutes.begin();it!=evacuationRoutes.end();){size_t i=it->first-1;const auto& d=dwarves[i];if(demolitionJobs.empty()||!d.health||index(d.x,d.y,d.z)!=it->second.front()||demolition_rescue_reserved(it->first)||tasks[i].target>=0||building[i]>=0||hauling[i]>=0||nutrition[i]>=0)it=evacuationRoutes.erase(it);else ++it;}}
 // Direct occupancy evacuation is deliberately limited to idle workers. No
 // active rescue, transport, construction, nutrition or mining is preempted.
 bool evacuate_demolition_target(size_t i,int at){
  if(hazardEvacuation)return evacuate_hazard(i,at);
  if(!evacuationDemolition||!demolitionJobs.count(at)||!demolition_face(at))return false;
  auto id=uint32_t(i+1);if(tasks[i].target>=0||building[i]>=0||hauling[i]>=0||nutrition[i]>=0||demolition_rescue_reserved(id))return false;
  auto move=[&](int b){auto p=pos(b);auto& d=dwarves[i];d.x=p[0];d.y=p[1];d.z=p[2];d.activity=1;return true;};
  if(regionEvacuation){
   // Search only the connected queued region; move one live edge per tick.
   struct Node{int tile,first;};std::array<Node,demolitionLimit> q{};size_t head=0,tail=1;q[0]={at,-1};
   while(head<tail&&escapeBudget){--escapeBudget;auto n=q[head++];auto ns=neighbors(n.tile);
    for(int k=0;k<6;++k){int b=ns[k];if(!edge(n.tile,b,k)||!demolition_face(b))continue;
     int first=n.first<0?b:n.first;if(!demolitionJobs.count(b))return move(first);
     if(tail<q.size()&&std::none_of(q.begin(),q.begin()+tail,[&](const Node& e){return e.tile==b;}))q[tail++]={b,first};
    }
   }return false;
  }
  auto ns=neighbors(at);for(int k=0;k<6;++k){int b=ns[k];if(!edge(at,b,k)||!demolition_face(b)||demolitionJobs.count(b))continue;return move(b);}
  return false;
 }
 void reset_demolition(DemolitionJob& job){job.worker=job.progress=0;job.face=-1;}
 bool demolition_work(size_t i,int at){
  if(!scheduledDemolition||demolitionJobs.empty()||!demolition_face(at))return false;
  auto id=uint32_t(i+1);auto& d=dwarves[i];
  if(tasks[i].target>=0||building[i]>=0||hauling[i]>=0||nutrition[i]>=0||demolition_rescue_reserved(id))return false;
  auto own=std::find_if(demolitionJobs.begin(),demolitionJobs.end(),[&](const auto& e){return e.second.worker==id;});
  auto it=own;
  if(it==demolitionJobs.end()){it=demolitionJobs.begin();std::advance(it,(uint64_t(s.tick)+id)%demolitionJobs.size());}
  for(size_t attempt=0;attempt<demolitionJobs.size();++attempt){
   if(it==demolitionJobs.end())it=demolitionJobs.begin();auto candidate=it++;
   int target=candidate->first;auto& job=candidate->second;if(job.worker&&job.worker!=id)continue;
   if(!demolition_identity(target,job)||(coupledHeat&&unsafe_heat(target))||demolition_kit_hot(job.uid))continue;
   auto ns=neighbors(target);int face=-1;
   if(resilientDemolition){
    // Retain a reachable reserved face; otherwise try safe faces in stable distance order.
    std::vector<int> faces;for(int k=0;k<4;++k){int b=ns[k];if(demolition_face(b)&&connected(at,b)&&(!evacuationDemolition||!demolitionJobs.count(b))&&(!hazardEvacuation||!evacuation_hazard(b)))faces.push_back(b);}
    std::stable_sort(faces.begin(),faces.end(),[&](int a,int b){return distance(at,a)<distance(at,b);});
    if(job.worker==id){auto old=std::find(faces.begin(),faces.end(),job.face);if(old!=faces.end())std::rotate(faces.begin(),old,old+1);}
    for(int b:faces){
     if(at==b){face=b;break;}
     if(budget<=0)break;DFRouteStats stats{};std::vector<int> path;int rc=safe_route(at,b,uint32_t(std::min(512,budget)),path,stats,true);budget-=int(stats.operations);work.expansions+=stats.operations;
     if(rc||path.size()<2)continue;
     job.worker=id;job.face=b;job.progress=0;demolitionWorked.insert(id);auto p=pos(path[1]);d.x=p[0];d.y=p[1];d.z=p[2];d.activity=1;return true;
    }
    if(face<0){if(job.worker==id)reset_demolition(job);continue;}
    if(job.worker==id&&job.face!=face)reset_demolition(job);
   }else{
   if(job.worker==id&&job.face>=0&&demolition_face(job.face))face=job.face;
   else {if(job.worker==id)reset_demolition(job);for(int k=0;k<4;++k){int b=ns[k];if(demolition_face(b)&&connected(at,b)&&(face<0||distance(at,b)<distance(at,face)))face=b;}}
   if(face<0){if(job.worker==id)reset_demolition(job);continue;}
   if(at!=face){
    if(budget<=0)return false;DFRouteStats stats{};std::vector<int> path;int rc=safe_route(at,face,uint32_t(std::min(512,budget)),path,stats);budget-=int(stats.operations);work.expansions+=stats.operations;
    if(rc||path.size()<2||!demolition_face(path[1])){if(job.worker==id)reset_demolition(job);continue;}
    job.worker=id;job.face=face;job.progress=0;demolitionWorked.insert(id);auto p=pos(path[1]);d.x=p[0];d.y=p[1];d.z=p[2];d.activity=1;return true;
   }
   }
   auto p=pos(target);
   if(job.progress==0||job.progress+1==demolitionTicks){
    if(demolitionPreviews>=8){if(resilientDemolition&&job.worker==id&&job.progress){demolitionWorked.insert(id);d.activity=1;return true;}if(job.worker==id)reset_demolition(job);return false;}++demolitionPreviews;
    DFDeconstructionImpact impact{};int rc=operationalDemolition?df_preview_structural_reservation_losses(this,p[0],p[1],p[2],&impact,nullptr,0):df_preview_structural_deconstruction(this,p[0],p[1],p[2],&impact);
    if(rc==-3&&strict_demolition_tick_atomicity())throw std::bad_alloc();
    if(rc||impact.dependent_losses||impact.workers_affected||impact.rescue_assignments_lost){if(job.worker==id)reset_demolition(job);if(schedulingClosure)return false;continue;}
   }
   job.worker=id;job.face=face;demolitionWorked.insert(id);d.activity=1;d.work=clamp(d.work+20);
   if(job.progress+1<demolitionTicks){++job.progress;return true;}
   // Autonomous commits are reproduced by ticks, not external journal commands.
   struct RestoreRecording{DFWorld* w;bool old;~RestoreRecording(){w->recording=old;}} restore{this,recording};recording=false;
   FE_DEMOLITION_SITE("authoritative_commit");
   int rc=df_deconstruct_structural_construction(this,p[0],p[1],p[2]);
   if(rc==-3&&strict_demolition_tick_atomicity())throw std::bad_alloc();
   if(rc){auto q=demolitionJobs.find(target);if(q!=demolitionJobs.end())reset_demolition(q->second);}
   FE_DEMOLITION_SITE("authoritative_commit_return");return true;
  }return false;
 }
 void reconcile_demolition(){if(!scheduledDemolition)return;for(auto it=demolitionJobs.begin();it!=demolitionJobs.end();){auto& job=it->second;if(!demolition_identity(it->first,job)){it=demolitionJobs.erase(it);continue;}if(job.worker&&(!demolitionWorked.count(job.worker)||demolition_rescue_reserved(job.worker)||!dwarves[job.worker-1].health||(burial&&burial->buried(job.worker))))reset_demolition(job);++it;}}

 uint32_t historyOmitted=0;
 int historyDemolitionTarget=-1; // transient, only within composite command 128
 int historyEditTarget=-1;unsigned historyEditCause=0; // transient public terrain edit scope
 struct HistoryEditScope {
  DFWorld* w;int target;unsigned cause;
  HistoryEditScope(DFWorld* q,int a,unsigned k):w(q),target(q->historyEditTarget),cause(q->historyEditCause){q->historyEditTarget=a;q->historyEditCause=k;}
  ~HistoryEditScope(){w->historyEditTarget=target;w->historyEditCause=cause;}
 };
 StructuralHistoryEvents structuralEvents;
 // Derived on demand; authoritative history only appends. Do not allocate in
 // noexcept lifecycle hooks. Failed cache allocation falls back to the scan.
 mutable std::map<int,std::vector<uint32_t>> historySiteIndex;
 mutable size_t historyIndexed=0;
 bool ensure_history_index() const noexcept {
  try{if(historyIndexed>structuralEvents.size()){historySiteIndex.clear();historyIndexed=0;}
   while(historyIndexed<structuralEvents.size()){const auto& e=structuralEvents[historyIndexed];historySiteIndex[index(e.x,e.y,e.z)].push_back(uint32_t(historyIndexed));++historyIndexed;}
   return true;
  }catch(...){historySiteIndex.clear();historyIndexed=0;return false;}
 }
 void history_event(unsigned kind,int target,int recipe,int uid) noexcept {
  if(!structuralHistory)return;
  if(structuralEvents.size()==historyLimit){if(historyOmitted<UINT32_MAX)++historyOmitted;return;}
  auto p=pos(target);structuralEvents.push_back({s.tick,kind,p[0],p[1],p[2],recipe,uid});
 }
 void history_destroy(int target,int recipe,int id) noexcept {
  if(scheduledDemolition)demolitionJobs.erase(target);
  if(!structuralHistory)return;
  // Only explicit physical construction is covered, never primitive terrain.
  for(auto e:constructionTargets)if(e.second==target){unsigned kind=target==historyDemolitionTarget?6:3;
   if(structuralHistoryCauses&&kind==3){if(target==historyEditTarget)kind=historyEditCause;else if(historyDemolitionTarget>=0||historyEditTarget>=0)kind=9;}
   history_event(kind,target,recipe,public_id(id));return;}
 }
 std::map<int,int> pendingInfrastructureRepair;
 std::set<int> suppressedReconstruction;
 // Derived terrain-only certificates. Dynamic ownership and occupants are
 // deliberately excluded; each use rechecks those authoritative registries.
 struct AccessSafetyCert {bool safe=false;std::set<int> chunks;};
 static constexpr size_t accessSafetyLimit=1024;
 mutable std::map<int,AccessSafetyCert> accessSafetyCache;
 mutable std::map<int,std::set<int>> accessSafetyDependents;
 // A route certificate aggregates the terrain dependencies of its remaining
 // barriers. Dynamic ownership, occupants, walkability and deadlines stay live.
 static constexpr size_t accessRouteSafetyLimit=256;
 mutable std::map<std::vector<int>,AccessSafetyCert> accessRouteSafetyCache;
 mutable std::map<int,std::set<std::vector<int>>> accessRouteSafetyDependents;
 mutable uint64_t accessRouteHits=0,accessRouteBuilds=0,accessRouteInvalidations=0,accessRouteChunkChecks=0;
 mutable uint64_t accessSafetyRevision=0;
 mutable size_t accessSafetyDeadColumns=0;
 mutable uint64_t accessCertificateHits=0,accessCertificateBuilds=0,accessCertificateInvalidations=0,accessCertificateChunkChecks=0;
 static constexpr unsigned accessSlice=32,accessMaskWords=12,accessMaxNodes=724;
 // Compact canonical node: local search bounds fit the smaller fields.
 struct AccessNode {
  int32_t tile;int16_t parent;uint8_t depth,walls;
  AccessNode(int t,int p,unsigned d,unsigned w):tile(t),parent(static_cast<int16_t>(p)),depth(static_cast<uint8_t>(d)),walls(static_cast<uint8_t>(w)){}
 };
 static_assert(sizeof(AccessNode)==8,"compact access node layout");
 static_assert(accessMaxNodes<32767 && generalSteps+1<256 && corridorWalls<256,"access node bounds");
 // One bit per (local tile, wall count); no per-node tree allocation.
 struct AccessVisited {
  static constexpr size_t words=accessMaskWords*(corridorWalls+1);
  std::vector<uint32_t> bits;
  size_t entries=0;
  bool count(int bit,unsigned walls) const {return !bits.empty() && (bits[walls*accessMaskWords+unsigned(bit)/32]&(uint32_t(1)<<(unsigned(bit)%32)));}
  void insert(int bit,unsigned walls){if(bits.empty())bits.resize(words);if(!count(bit,walls)){bits[walls*accessMaskWords+unsigned(bit)/32]|=uint32_t(1)<<(unsigned(bit)%32);++entries;}}
  size_t size() const{return entries;}
  bool empty() const{return !entries;}
  void clear(){std::vector<uint32_t>().swap(bits);entries=0;}
 };
 using AccessOrdinal=uint16_t;
 using AccessEntry=std::pair<uint16_t,AccessOrdinal>;
 static_assert(accessMaxNodes<65536 && generalSteps+1+9*corridorWalls<65536,"compact access queue bounds");
 static_assert(sizeof(AccessEntry)==4,"compact access queue layout");
 struct AccessFrontier {
  int target=-1; unsigned popped=0;
  uint32_t recheckNode=0,recheckWorker=0; // 1-based settled ordinal and worker ID
  uint32_t durableWorker=0; // stable identity independent of frontier geometry
  std::array<uint32_t,accessMaskWords> mask{};
  std::vector<AccessNode> nodes;
  std::vector<AccessOrdinal> settled; // derived exactly by canonical frontier reconstruction
  // Derived durable-mode acceleration; never encoded in checkpoints.
  uint64_t maskCheckedRevision=0;
  size_t indexedSettled=0;
  // Derived secondary reverse candidates, rebuilt from settled ordinals on load.
  std::map<int,std::vector<AccessOrdinal>> alternateOrigins;
  std::array<uint32_t,accessMaskWords> indexedOrigins{};
  std::vector<AccessOrdinal> candidateOrigins;
  AccessVisited seen;
  std::priority_queue<AccessEntry,std::vector<AccessEntry>,std::greater<AccessEntry>> pending;
 };
 std::map<uint32_t,AccessFrontier> accessFrontiers;
 static constexpr size_t managedFrontierLimit=64;
 // Evicted exhausted frontiers retain worker identity and target, not derived nodes.
 std::map<uint32_t,std::pair<int,uint32_t>> evictedAccess;
 uint64_t accessEvictions=0,accessCapacityDeferrals=0,accessInternalCancellations=0;
 // Canonical eviction timestamps, independent of whether a worker was attempted.
 static constexpr uint32_t accessCooldownTicks=12;
 std::map<uint32_t,uint32_t> accessCooldown;
 uint64_t accessCooldownDeferrals=0,accessRepairWakeups=0,accessPriorityDeferrals=0;
 uint64_t accessInternalWakeups=0,accessWorkerWakeups=0;
 uint64_t accessWakeTileChecks=0,accessWakeFallbacks=0,accessVerticalAdmissions=0;
 // Phase-local revision baseline: never serialize derived chunk revisions.
 void reactive_terrain_boundary(uint64_t& before){
  if(!reactiveAccess)return;
  if(before!=tiles.mutationRevision){
   const bool precise=preciseAccess&&!tiles.wakeOverflow;
   if(preciseAccess&&!precise)++accessWakeFallbacks;
   for(auto it=accessCooldown.begin();it!=accessCooldown.end();){const auto& d=dwarves[it->first-1];bool dirty=false;
    if(precise){
     for(int tile:tiles.wakeTiles){++accessWakeTileChecks;const auto p=pos(tile);
      if(p[2]<=d.z+1+access_vertical_reach()&&std::abs(p[0]-d.x)+std::abs(p[1]-d.y)<=int(generalSteps+2)){dirty=true;break;}
     }
    }else for(int cz=0;cz<=std::min(int(c.levels)-1,d.z+1+access_vertical_reach())/16&&!dirty;++cz)
     for(int cy=std::max(0,d.y-10)/16;cy<=std::min(int(c.height)-1,d.y+10)/16&&!dirty;++cy)
      for(int cx=std::max(0,d.x-10)/16;cx<=std::min(int(c.width)-1,d.x+10)/16;++cx){
       int dx=std::max({0,cx*16-d.x,d.x-(cx*16+15)}),dy=std::max({0,cy*16-d.y,d.y-(cy*16+15)});
       if(dx+dy<=int(generalSteps+2)&&tiles.lastMutation[(cz*tiles.ny+cy)*tiles.nx+cx]>before){dirty=true;break;}
      }
    if(dirty){it=accessCooldown.erase(it);++accessInternalWakeups;}else ++it;
   }
  }
  before=tiles.mutationRevision;
  tiles.wakeTiles.clear();tiles.wakeOverflow=false;
 }
 // Ordinary hauling and construction workers remain available for interruption.
 std::vector<int> reactive_worker_origins() const {
  std::vector<int> origins(dwarves.size(),-1);
  for(size_t i=0;i<dwarves.size();++i){const auto& d=dwarves[i];if(d.health&&!burial->buried(uint32_t(i+1))){int a=index(d.x,d.y,d.z);if(general_open_safe(a))origins[i]=a;}}
  for(const auto& e:rescueJobs.jobs())origins[e.second.worker-1]=-1;
  for(const auto& e:generalDigs)origins[e.worker-1]=-1;
  return origins;
 }
 void reactive_worker_boundary(const std::vector<int>& before){
  if(!reactiveAccess||accessCooldown.empty())return;
  const auto after=reactive_worker_origins();
  // Only changed eligible origins can trigger the boundary test. Keep the
  // original worker-ID ordering, including workers released from assignments.
  std::vector<size_t> arrivals;
  for(size_t j=0;j<after.size();++j)if(after[j]>=0&&after[j]!=before[j])arrivals.push_back(j);
  if(arrivals.empty())return;
  for(auto it=accessCooldown.begin();it!=accessCooldown.end();){const auto& d=dwarves[it->first-1];bool arrived=false;
   auto local=[&](int a){if(a<0)return false;auto p=pos(a);int distance=std::abs(p[0]-d.x)+std::abs(p[1]-d.y);
    if(p[2]==d.z)return distance<=int(generalSteps+1);if(mixedLevelAccess)return std::abs(p[2]-d.z)<=access_vertical_reach()&&distance+std::abs(p[2]-d.z)<=int(generalSteps+1);std::vector<int> prefix;return verticalAccess&&distance+std::abs(p[2]-d.z)<=int(generalSteps+1)&&access_stair_prefix(a,d.z,prefix);};
   for(size_t j:arrivals)if(local(after[j])&&(stackedAccess||!local(before[j]))){arrived=true;break;}
   if(arrived){it=accessCooldown.erase(it);++accessWorkerWakeups;}else ++it;
  }
 }
 // Burial damage is fixed at 50 health/tick. Equal deadlines remain eligible for rotation.
 static int access_survival_ticks(int health){return (health+49)/50;}
 int victim_survival_ticks(const DFDwarf& d)const{int loss=50+(coupledStrength?thermal_damage(index(d.x,d.y,d.z)):0);return (d.health+loss-1)/loss;}
 bool victim_deadline_feasible(const DFDwarf& d,int64_t travel,int64_t excavation)const{return d.health>0&&travel+excavation<=victim_survival_ticks(d);}
 // Conservative horizontal search footprint plus adjacent foundation columns.
 // A public edit is an authoritative event; no revision history is serialized.
 void wake_access_on_edit(int tile){
  if(!adaptiveAccess||tile<0)return;
  const auto p=pos(tile);
  for(auto it=accessCooldown.begin();it!=accessCooldown.end();){const auto& d=dwarves[it->first-1];
   if(p[2]<=d.z+1+access_vertical_reach()&&std::abs(p[0]-d.x)+std::abs(p[1]-d.y)<=generalSteps+2){it=accessCooldown.erase(it);++accessRepairWakeups;}else ++it;
  }
  // Direct excavation can recover a victim before the next tick.
  prune_access_frontiers();
 }
 bool access_cooling(uint32_t id) const {
  auto it=accessCooldown.find(id);return cooledAccess&&it!=accessCooldown.end()&&uint32_t(s.tick-it->second)<accessCooldownTicks;
 }
 void prune_access_cooldown(){
  for(auto it=accessCooldown.begin();it!=accessCooldown.end();){auto id=it->first;const auto& d=dwarves[id-1];
   if(!d.health||!burial->buried(id)||accessFrontiers.count(id)||rescueJobs.jobs().count(uint32_t(index(d.x,d.y,d.z)))||std::any_of(generalDigs.begin(),generalDigs.end(),[&](const GeneralDig& g){return g.victim==id;})||uint32_t(s.tick-it->second)>=accessCooldownTicks)it=accessCooldown.erase(it);else ++it;}
 }
 bool audit_access_cooldown() const {
  if(!cooledAccess)return accessCooldown.empty()&&!adaptiveAccess;
  if(!managedAccess||accessCooldown.size()>dwarves.size())return false;
  for(const auto& e:accessCooldown){auto id=e.first;if(!id||id>dwarves.size()||!e.second||e.second>s.tick||s.tick-e.second>=accessCooldownTicks||accessFrontiers.count(id))return false;const auto& d=dwarves[id-1];if(!d.health||!burial->buried(id)||rescueJobs.jobs().count(uint32_t(index(d.x,d.y,d.z)))||std::any_of(generalDigs.begin(),generalDigs.end(),[&](const GeneralDig& g){return g.victim==id;}))return false;}
  return true;
 }
 bool make_access_room(uint32_t id){
  if(!managedAccess||accessFrontiers.count(id)||accessFrontiers.size()<managedFrontierLimit)return true;
  auto it=std::find_if(accessFrontiers.begin(),accessFrontiers.end(),[](const auto& e){return e.second.pending.empty();});
  if(cooledAccess&&it!=accessFrontiers.end()){
   // Highest remaining health is least urgent; deterministic ID tie-break.
   for(auto jt=std::next(it);jt!=accessFrontiers.end();++jt)if(jt->second.pending.empty()&&std::make_pair(dwarves[jt->first-1].health,jt->first)>std::make_pair(dwarves[it->first-1].health,it->first))it=jt;
  }
  if(it==accessFrontiers.end()){++accessCapacityDeferrals;return false;}
  if(adaptiveAccess&&victim_survival_ticks(dwarves[id-1])>victim_survival_ticks(dwarves[it->first-1])){++accessPriorityDeferrals;return false;}
  if(cooledAccess)accessCooldown.insert_or_assign(it->first,s.tick);
  if(it->second.durableWorker)evictedAccess.insert_or_assign(it->first,std::make_pair(it->second.target,it->second.durableWorker));
  accessFrontiers.erase(it);++accessEvictions;return true;
 }
 void prune_evicted_access(){
  for(auto it=evictedAccess.begin();it!=evictedAccess.end();){const auto id=it->first;const auto& d=dwarves[id-1];
   if(!d.health||!burial->buried(id)||index(d.x,d.y,d.z)!=it->second.first||rescueJobs.jobs().count(uint32_t(it->second.first))||accessFrontiers.count(id)||std::any_of(generalDigs.begin(),generalDigs.end(),[&](const GeneralDig& g){return g.victim==id;}))it=evictedAccess.erase(it);else ++it;}
 }
 bool audit_managed_access() const {
  if(!audit_access_cooldown())return false;
  if(!managedAccess)return evictedAccess.empty();
  if(!immediateAccess||accessFrontiers.size()>managedFrontierLimit||evictedAccess.size()>dwarves.size())return false;
  for(const auto& e:evictedAccess){auto id=e.first,worker=e.second.second;if(!id||id>dwarves.size()||!worker||worker>dwarves.size()||worker==id||accessFrontiers.count(id))return false;const auto& d=dwarves[id-1];if(!d.health||!burial->buried(id)||index(d.x,d.y,d.z)!=e.second.first||rescueJobs.jobs().count(uint32_t(e.second.first))||std::any_of(generalDigs.begin(),generalDigs.end(),[&](const GeneralDig& g){return g.victim==id;}))return false;}
  return true;
 }
 void internal_access_boundary(){if(managedAccess&&!generalDigs.empty()){auto count=generalDigs.size();cancel_unsafe_access();accessInternalCancellations+=count-generalDigs.size();}}
 uint32_t accessFrontierResumes=0,accessFrontierRestarts=0,accessFrontierPops=0;
 uint64_t accessMaskBuilds=0,accessMaskHits=0,accessMaskChunkChecks=0,accessOriginIndexVisits=0,accessExhaustedSeenReleased=0;
 uint32_t accessSearchOps=0,accessCachedAlternativeChecks=0,accessCachedAlternativeAdmissions=0,accessIneligibleSkips=0;
 uint32_t accessRecheckVisits=0,accessRecheckAttempts=0,accessRecheckAdmissions=0,accessAlternativeProbes=0,accessAlternativeAdmissions=0;
 uint32_t accessSafetyChecks=0,accessSafetyHits=0; // derived per-tick discovery diagnostics
 bool concurrentRescue=false; fortress::RescueReservations rescueJobs; std::set<size_t> rescueWorked;
 bool rescueEnabled=false, rescuePathfinding=false; uint32_t rescueSearchOps=0; uint32_t rescueVictim=0,rescueWorker=0,rescueProgress=0; uint64_t rescueRecovered=0; size_t rescueBusy=SIZE_MAX;
 bool structuralEnabled=false, populatedStructural=false; uint64_t structuralMoves=0; DFStructuralImpact impact{};
 bool structuralEvacuation=false; uint64_t structuralEscapes=0;
 bool incrementalStructural=false, structuralBlocked=false; uint32_t structuralStage=0, structuralCursor=0, structuralHead=0, structuralOps=0;
 bool impactCooldown=false; std::vector<uint32_t> lastImpact; bool localizedStructural=false; std::set<int> deferredCollapse; int retryAfter=-1;
 std::vector<uint8_t> structuralMarks; std::vector<int> structuralFrontier;
 uint64_t feasibilityRevision=1;
 void structural_restart(){++feasibilityRevision;if(!incrementalStructural)return;structuralStage=1;structuralBlocked=false;structuralCursor=structuralHead=0;structuralFrontier.clear();deferredCollapse.clear();retryAfter=-1;}

 bool nutritionRecovery=false; bool telemetry=false; DFEnvironmentalStats env{};
 bool coupledHeat=false, coupledMagma=false;
 bool coupledStrength=false, coupledItemHeat=false, basaltRecovery=false, basaltLogistics=false;
 bool basaltProvenance=false, fairThermalEgress=false, sharedThermalEgress=false, resumableThermalEgress=false;
 // Persistent discovery is only a refuge hint, never an authoritative path.
 // Bound its storage; current-phase reverse traversal validates every edge.
 static constexpr size_t thermalDiscoveryLimit=65536, thermalSeedLimit=16;
 std::vector<int> thermalDiscovery, thermalDiscoveryParents, thermalSeeds, thermalPathHint;
 std::set<int> thermalDiscoverySeen;
 size_t thermalDiscoveryHead=0;
 bool thermalFieldPrepared=false;
 enum class ThermalDiscoveryResult { Idle, Deferred, Found, UnreachableCurrent, ExhaustedSnapshot, StorageLimit };
 ThermalDiscoveryResult thermalDiscoveryResult=ThermalDiscoveryResult::Idle;
 int thermalDiscoveryOrigin=-1;
 void clear_thermal_discovery(){thermalDiscovery.clear();thermalDiscoveryParents.clear();thermalDiscoverySeen.clear();thermalDiscoveryHead=0;}

 // Tick-local distance-gradient cache; never serialized or reused across phases.
 std::map<int,int> thermalEgressField;
 static constexpr size_t basaltTransferLimit=4096;
 // tick, donor UID, receiver UID, tile, units moved, enthalpy moved, donor/receiver units before.
 using BasaltTransfer=std::array<uint32_t,8>;
 // Store optional custody counters in the existing history vector allocation.
 // The first backing row is metadata, never an exposed/wire transfer record.
 // Empty ordinary worlds retain the exact pre-FE019 DFWorld footprint.
 struct BasaltHistory {
  std::vector<BasaltTransfer> rows;
  size_t size()const noexcept{return rows.empty()?0:rows.size()-1;}
  bool empty()const noexcept{return size()==0;}
  size_t capacity()const noexcept{return rows.capacity()?rows.capacity()-1:0;}
  void reserve(size_t n){rows.reserve(n+1);if(rows.empty())rows.push_back({});}
  BasaltTransfer& operator[](size_t i){return rows[i+1];}
  const BasaltTransfer& operator[](size_t i)const{return rows[i+1];}
  void push_back(const BasaltTransfer& e){if(rows.empty())reserve(1);rows.push_back(e);}
  uint64_t counter(size_t i)const noexcept{return rows.empty()?0:uint64_t(rows[0][i])|(uint64_t(rows[0][i+1])<<32);}
  void set_custody(uint64_t imported,uint64_t exported){
   if(rows.empty()){if(!imported&&!exported)return;reserve(0);}
   rows[0][0]=uint32_t(imported);rows[0][1]=uint32_t(imported>>32);
   rows[0][2]=uint32_t(exported);rows[0][3]=uint32_t(exported>>32);
  }
  void restore(std::vector<BasaltTransfer>&& history,uint64_t imported,uint64_t exported){
   if(history.empty()&&!imported&&!exported)return;
   reserve(history.size());rows.insert(rows.end(),history.begin(),history.end());set_custody(imported,exported);
  }
 } basaltTransfers;
 uint64_t basaltImported()const noexcept{return basaltTransfers.counter(0);}
 uint64_t basaltExported()const noexcept{return basaltTransfers.counter(2);}
 bool basaltCustody()const noexcept{return basaltImported()||basaltExported();}
 uint64_t basaltTransferTotal=0;
 size_t basaltTransferHead=0; // derived circular storage; wire order remains oldest first
 const BasaltTransfer& basalt_transfer_at(size_t i) const {return basaltTransfers[(basaltTransferHead+i)%basaltTransfers.size()];}
 void append_basalt_transfer(const BasaltTransfer& e){
  if(basaltTransfers.size()==basaltTransferLimit){basaltTransfers[basaltTransferHead]=e;basaltTransferHead=(basaltTransferHead+1)%basaltTransferLimit;}else basaltTransfers.push_back(e);
  ++basaltTransferTotal;
 }
 uint64_t basaltHarvested=0,basaltRecycled=0; // recovered phase mass, in seventh-of-a-stone units
 uint64_t itemEnergyAdded=0,itemEnergyRemoved=0; // item boundary: creation, consumption and paired lattice transfers
 // Exposure belongs to the physical kit slot, survives cooling and salvage.
 // On failure the salvage transaction resets the exposure (reusable masonry).
 static constexpr uint32_t thermalStrengthLimit=100;
 std::map<int,uint32_t> thermalWeakening;
 uint64_t thermalFailures=0,buriedThermalLost=0;
 int thermalFailedSite=-1; // transient, never serialized

 RollbackPages<uint8_t> coupledHot; // derived from the energy lattice
 bool coupledHeatChanged=false;
 bool thermalEnabled=false, phaseEnabled=false, vaporTransport=false, populatedThermal=false, thermalHazards=false, safeThermalRoutes=false;
 RollbackPages<uint8_t> steam, rock; uint64_t evaporated=0, condensed=0; uint32_t rockVolume=0;
 RollbackPages<uint32_t> heat; RollbackPages<uint8_t> magma;
 std::set<int> thermalActive;
 int thermalCursor=-1; uint32_t thermalProbes=0, magmaVolume=0;
 uint64_t thermalEnergy=0, energyAdded=0, energyRemoved=0, magmaAdded=0, magmaRemoved=0;
 DFConfig c; uint32_t rng; uint32_t generationProfile=0; bool fluidEnabled=false, populatedFluid=false, unrestrictedFluid=false, waterChanged=false; std::map<int,int> hydraulic; std::set<int> protectedWater, floodChangedTiles; std::set<int> wet; int fluidCursor=-1; uint32_t fluidVolume=0,fluidProbes=0,escapeBudget=0; uint64_t waterAdded=0,waterRemoved=0; DFStats s{}; struct ChunkGrid {
  static constexpr int side=16, volume=4096;
  int w,h,l,nx,ny,nz; size_t count;
  // Shared only while a structural rollback image is alive. Mutable tile
  // access detaches its chunk before returning a reference; const reads never
  // detach. A failed detach leaves the original chunk untouched.
  using TileChunk=std::vector<DFTile>;
  std::vector<std::shared_ptr<TileChunk>> chunks; std::vector<uint64_t> revisions,lastMutation; uint64_t mutationRevision=1;
  // Bounded, deduplicated dirty queue; capacity is reserved before any edits.
  std::vector<uint8_t> queued;std::vector<int> changedChunks;
  mutable std::vector<uint8_t> accessQueued;mutable std::vector<int> accessChangedChunks;
  // Phase-local exact mutation locations; duplicates are allowed. On overflow
  // fall back to the complete chunk revision history, never drop an event.
  static constexpr size_t wakeLimit=4096;
  bool trackWake=false,wakeOverflow=false;std::vector<int> wakeTiles;
  void begin_wake_tracking(){wakeTiles.clear();wakeOverflow=false;wakeTiles.reserve(wakeLimit);trackWake=true;}
  void end_wake_tracking(){trackWake=false;wakeTiles.clear();wakeOverflow=false;}
  void clear_access_changed_chunks() const {for(int k:accessChangedChunks)accessQueued[k]=0;accessChangedChunks.clear();}
  void clear_changed_chunks(){for(int k:changedChunks)queued[k]=0;changedChunks.clear();}
  ChunkGrid(int x,int y,int z):w(x),h(y),l(z),nx((x+15)/16),ny((y+15)/16),nz((z+15)/16),count(size_t(x)*y*z),chunks(size_t(nx)*ny*nz),revisions(chunks.size(),1),lastMutation(chunks.size(),1),queued(chunks.size(),0),accessQueued(chunks.size(),0) {changedChunks.reserve(chunks.size());accessChangedChunks.reserve(chunks.size());for(auto& c:chunks)c=std::make_shared<TileChunk>(volume);}
  size_t size()const{return count;}
  void changed(size_t i){if(trackWake&&!wakeOverflow){if(wakeTiles.size()<wakeLimit)wakeTiles.push_back(int(i));else wakeOverflow=true;}++mutationRevision;int x=int(i%w),y=int((i/w)%h),z=int(i/(w*h));int k=(z/16*ny+y/16)*nx+x/16;++revisions[k];lastMutation[k]=mutationRevision;if(!queued[k]){changedChunks.push_back(k);queued[k]=1;}if(!accessQueued[k]){accessChangedChunks.push_back(k);accessQueued[k]=1;}}
  size_t chunk_index(size_t i)const{int x=int(i%w),y=int((i/w)%h),z=int(i/(w*h));return size_t((z/16*ny+y/16)*nx+x/16);}
  size_t chunk_offset(size_t i)const{int x=int(i%w),y=int((i/w)%h),z=int(i/(w*h));return size_t(((z%16)*16+y%16)*16+x%16);}
  DFTile& operator[](size_t i){auto& p=chunks[chunk_index(i)];if(!p.unique())p=std::make_shared<TileChunk>(*p);return (*p)[chunk_offset(i)];}
  const DFTile& operator[](size_t i)const{const size_t k=chunk_index(i);SelectionTerrainReadScope::observe(this,k);return (*chunks[k])[chunk_offset(i)];}
 } tiles; std::set<int> designated; std::vector<DFDwarf> dwarves;
 struct Order {int recipe,remaining,progress=0;}; std::vector<Order> orders;
 struct Task {int target=-1,progress=0;}; std::vector<Task> tasks;
 // Derived scheduling index: available jobs grouped by chunk, reservations by tile.
 std::map<int,std::set<int>> available;
 std::map<int,size_t> owners;
 DFWorkStats work{};
 DFPortalWorkStats portalWork{};
 int budget=0;
 // Per-worker search; canonical state is start, goal and heap pops.
 // Rebuild derived frontier/path by replaying these pops when loading.
 struct Route {
  using Node=std::array<int,3>;
  int start=-1,goal=-1; uint32_t pops=0; bool hierarchical=false;
  struct OpenQueue : std::priority_queue<Node,std::vector<Node>,std::greater<Node>> {
   void clear() noexcept { this->c.clear(); }
  };
  OpenQueue open;
  std::map<int,std::pair<int,int>> seen; // cost, parent
  std::vector<int> path;
  // Empty std::map construction can allocate a sentinel on MSVC.
  // Clear existing containers without constructing a temporary Route.
  void reset() noexcept { open.clear(); seen.clear(); path.clear(); start=goal=-1; pops=0; hierarchical=false; }
 };
 std::vector<Route> routes;
 // Physical economy is opt-in via the first stockpile designation. Legacy inventory stays separate.
 struct Item {int type, tile, state=0, worker=0, destination=-1, uid=0;bool storedInput=false;uint32_t enthalpy=0;uint8_t basaltUnits=0;};
 std::array<std::set<int>,12> materialAvailable; // derived, only loose/stored
 // Derived index: removals and (in scalable mode) insertions update warm groups; movement invalidates one type.
 struct ComponentMaterialIndex {bool valid=false;std::map<int,std::set<int>> byRoot;std::map<int,int> rootByItem;};
 std::array<ComponentMaterialIndex,12> componentIndex;
 uint64_t componentIndexRebuilds=0,componentIndexVisits=0,componentIndexHits=0,componentIndexErases=0,componentIndexInserts=0;
 void invalidate_material_index(){for(auto& entry:componentIndex)entry.valid=false;invalidate_ready_workshops();}
 void material_insert(int type,int id,int suppliedTile=-1){
  if(basaltRecovery&&suppliedTile<0&&id>=0&&size_t(id)<items.size()&&partial_basalt(id))return;
  if(!materialAvailable[type].insert(id).second)return;
  int tile=suppliedTile>=0?suppliedTile:items.at(id).tile;invalidate_ready_at(tile,type);
  auto& cache=componentIndex[type];
  if(!scalableWorkshopScheduling||!cache.valid||connectivityDirty){cache.valid=false;return;}
  if(tile<0||tile>=int(tiles.size())||!walkable(tile))return;
  // A valid cache and clean connectivity share the same component labels.
  // If a derived allocation fails, discard the cache; authoritative insertion stays valid.
  try{int r=root(tile);cache.byRoot[r].insert(id);cache.rootByItem.emplace(id,r);++componentIndexInserts;}catch(...){cache.valid=false;}
 }
 void material_erase(int type,int id){if(materialAvailable[type].erase(id))invalidate_ready_at(items.at(id).tile,type);auto& cache=componentIndex[type];if(!cache.valid)return;auto it=cache.rootByItem.find(id);if(it==cache.rootByItem.end())return;auto group=cache.byRoot.find(it->second);group->second.erase(id);if(group->second.empty())cache.byRoot.erase(group);cache.rootByItem.erase(it);++componentIndexErases;}
 const std::set<int>& indexed_pool(int type,int a){
  static const std::set<int> empty;
  if(!walkable(a))return empty;ensure_connectivity();auto& cache=componentIndex[type];
  if(!cache.valid){cache.byRoot.clear();cache.rootByItem.clear();++componentIndexRebuilds;for(int id:materialAvailable[type]){++componentIndexVisits;const auto& v=items[id];if((v.state!=0&&v.state!=3)||!walkable(v.tile))continue;int r=root(v.tile);cache.byRoot[r].insert(id);cache.rootByItem.emplace(id,r);}cache.valid=true;}else ++componentIndexHits;
  auto it=cache.byRoot.find(root(a));return it==cache.byRoot.end()?empty:it->second;
 }
 std::vector<Item> items;
 std::set<int> retired;
 bool longHorizon=false;
 uint32_t nextUid=1,reused=0,harvested=0,foodConsumed=0,drinkConsumed=0;
 std::array<uint32_t,8> completed{};
 int public_id(int slot) const{return slot<0?0:(items[slot].uid?items[slot].uid:slot+1);}
 bool item_room()const{return nextUid<=uint32_t(INT32_MAX)&&(items.size()<maxItems||(longHorizon&&!retired.empty()));}
 void retire(int slot){retire_item_heat(slot);thermalWeakening.erase(slot);retired.insert(slot);auto& v=items[slot];v.state=4;v.tile=-1;v.worker=0;v.destination=-1;}
 std::set<int> stockpiles, freeStockpiles, looseItems;
 std::set<int> structuralStockpiles;
 bool structuralHauling=false;
 int kitchen=-1; uint32_t kitchenOrders=0,kitchenProgress=0;
 struct StructuralRecipe {int input,output;uint32_t ticks;int second=0;uint32_t primaryQty=1,secondaryQty=1;};
 static bool is_construction(int recipe){return recipe>=7&&recipe<=14;}
 static StructuralRecipe structural_recipe(int id){switch(id){case 1:return {9,10,10};case 2:return {9,11,15};case 3:return {1,3,20};case 4:return {2,6,40,5};case 5:return {6,7,30,5};case 6:return {3,4,30,6,2,1};case 7:case 8:case 9:return {4,0,20};case 10:case 12:case 13:case 14:return {4,0,30};case 11:return {4,0,20};default:return {0,0,0};}}
 struct StructuralWorkshop {int recipe;uint32_t orders=0,progress=0,automatic=0;bool activeAuto=false;};
 std::map<int,StructuralWorkshop> structuralWorkshops;
 // Preserve tick-local ordinal order; reuse the snapshot across ticks until membership changes.
 // Live reservation, connectivity, terrain and order checks remain authoritative.
 std::vector<int> pendingWorkshopSnapshot;
 uint32_t pendingWorkshopTick=UINT32_MAX;
 bool pendingMembershipDirty=true;
 bool pendingMembershipFull=true;
 std::set<int> pendingMembershipChanges;
 uint64_t pendingMembershipVisits=0;

 uint64_t readyWorkshopRevision=1,readyWorkshopBuildVisits=0,readyWorkshopHits=0;
 struct ReadyWorkshopGroup{uint64_t revision=0;uint32_t materialMask=0,dirtyRecipes=0;std::set<size_t> ordinals;
  std::array<std::set<size_t>,15> byRecipe;
  std::array<uint32_t,15> recipeMaterials{};
  // Derived terrain-feasible subset of quantity-ready ordinals. No ownership is cached.
  std::set<size_t> terrainEligible;
  std::map<int,std::set<size_t>> terrainByChunk;
  std::map<size_t,std::vector<int>> terrainOrdinalChunks;
  bool terrainComplete=false;
  uint64_t terrainRevision=0,structuralRevision=0;
  size_t terrainDeadColumns=0,terrainDeadSurfaces=0;
 };
 uint64_t readyLocalInvalidations=0,readyIrrelevantChanges=0;
 std::map<int,ReadyWorkshopGroup> readyWorkshopGroups;
 uint64_t terrainReadinessVisits=0,terrainReadinessHits=0,terrainReadinessRebuilds=0;
 uint64_t terrainPartialUpdates=0,terrainPartialVisits=0,terrainChunkChecks=0;
 void remove_terrain_links(ReadyWorkshopGroup& g,size_t ordinal){
  auto it=g.terrainOrdinalChunks.find(ordinal);if(it==g.terrainOrdinalChunks.end())return;
  for(int k:it->second){auto rev=g.terrainByChunk.find(k);if(rev!=g.terrainByChunk.end()){rev->second.erase(ordinal);if(rev->second.empty())g.terrainByChunk.erase(rev);}}
  g.terrainOrdinalChunks.erase(it);
 }
 bool terrain_readiness_current(const ReadyWorkshopGroup& group) const{
  return group.terrainRevision==tiles.mutationRevision&&group.structuralRevision==feasibilityRevision&&group.terrainDeadColumns==destroyedColumns.size()&&group.terrainDeadSurfaces==destroyedSurfaces.size();
 }
 // Staging-key certificates survive component/ordinal rebuilds. Direct terrain
 // and stockpile membership are checked live; only dependency-certified support
 // is reused. Unknown support modes use the existing authoritative predicate.
 struct TerrainEligibility {int target,recipe;bool direct,supported;size_t deadColumns,deadSurfaces;std::vector<std::pair<int,uint64_t>> dependencies;};
 std::map<int,TerrainEligibility> terrainCertificates;
 uint64_t terrainCertificateHits=0,terrainCertificateDependencyChecks=0;
 bool indexed_construction_terrain_clear(int b,int recipe){
  int a=construction_target(b);
  if(!graphSupport||!foundationSupport||!staircaseSupport){++terrainReadinessVisits;return construction_terrain_clear(b);}
  bool direct=pass(a)&&!tiles[a].stairs&&!tiles[a].water&&!structuralStockpiles.count(a)&&(!(coupledHeat&&phaseEnabled)||(!steam[a]&&(!coupledMagma||!rock[a])&&!unsafe_heat(a)));
  auto it=terrainCertificates.find(b);
  if(it!=terrainCertificates.end()){
   const auto& c=it->second;
   bool valid=c.target==a&&c.recipe==recipe&&c.direct==direct&&c.deadColumns==destroyedColumns.size()&&c.deadSurfaces==destroyedSurfaces.size();
   if(valid)for(auto d:c.dependencies){++terrainCertificateDependencyChecks;if(tiles.revisions[d.first]!=d.second){valid=false;break;}}
   if(valid){++terrainCertificateHits;return c.supported;}
  }
  ++terrainReadinessVisits;
  bool supported=direct&&pending_construction_supported(b,a,recipe);
  TerrainEligibility cert{a,recipe,direct,supported,destroyedColumns.size(),destroyedSurfaces.size(),{}};
  // A direct rejection needs no support proof. A wall has no separate support
  // predicate. All other supported modes provide the exact examined chunks.
  if(direct&&recipe>=8){auto proof=pendingSupport.find(b);if(proof==pendingSupport.end())return supported;cert.dependencies=proof->second.dependencies;}
  if(terrainCertificates.size()>=256&&it==terrainCertificates.end())terrainCertificates.erase(terrainCertificates.begin());
  terrainCertificates.insert_or_assign(b,std::move(cert));return supported;
 }
 void update_terrain_ordinal(ReadyWorkshopGroup& group,size_t ordinal){
  int b=pendingWorkshopSnapshot[ordinal];auto ws=structuralWorkshops.find(b);
  remove_terrain_links(group,ordinal);
  if(ws==structuralWorkshops.end()||!ws->second.orders){group.terrainEligible.erase(ordinal);return;}
  int recipe=ws->second.recipe;
  if(!is_construction(recipe)){group.terrainEligible.insert(ordinal);return;}
  bool eligible=indexed_construction_terrain_clear(b,recipe);
  if(eligible)group.terrainEligible.insert(ordinal);else group.terrainEligible.erase(ordinal);
  auto cert=terrainCertificates.find(b);
  if(!graphSupport||!foundationSupport||!staircaseSupport||cert==terrainCertificates.end()){group.terrainComplete=false;return;}
  // Include the target chunk even for direct rejection or unsupported walls.
  std::set<int> chunks{chunk(construction_target(b))};for(auto d:cert->second.dependencies)chunks.insert(d.first);
  auto& keys=group.terrainOrdinalChunks[ordinal];keys.assign(chunks.begin(),chunks.end());for(int k:keys)group.terrainByChunk[k].insert(ordinal);
 }
 void invalidate_ready_workshops() noexcept {if(componentReadinessScheduling)++readyWorkshopRevision;}
 // Component labels are valid only while connectivity and the workshop index agree.
 // A cold or ambiguous topology event retains conservative global invalidation.
 void invalidate_ready_at(int tile,int type=0){
  if(!componentReadinessScheduling)return;
  if(!workshopComponentValid||connectivityDirty||tile<0||size_t(tile)>=tiles.size()||!walkable(tile)||local[tile]==INT32_MIN){invalidate_ready_workshops();return;}
  auto it=readyWorkshopGroups.find(root(tile));
  if(it==readyWorkshopGroups.end()||it->second.revision!=readyWorkshopRevision)return;
  if(type && !(it->second.materialMask&(1u<<type))){++readyIrrelevantChanges;return;}
  if(!type){it->second.revision=0;}
  else{for(size_t recipe=1;recipe<it->second.recipeMaterials.size();++recipe)
    if(it->second.recipeMaterials[recipe]&(1u<<type))it->second.dirtyRecipes|=1u<<recipe;}
  ++readyLocalInvalidations;
 }
 void invalidate_ready_move(int from,int to,int type){
  if(!componentReadinessScheduling)return;
  if(workshopComponentValid&&!connectivityDirty&&from>=0&&to>=0&&size_t(from)<tiles.size()&&size_t(to)<tiles.size()&&walkable(from)&&walkable(to)&&local[from]!=INT32_MIN&&local[to]!=INT32_MIN&&root(from)==root(to))return;
  invalidate_ready_at(from,type);invalidate_ready_at(to,type);
 }
 void pending_membership_changed(int b) noexcept {
  clearance_membership_changed(b);
  pendingMembershipDirty=true;invalidate_ready_workshops();
  if(!componentReadinessScheduling||pendingMembershipFull)return;
  try{pendingMembershipChanges.insert(b);}catch(...){pendingMembershipFull=true;pendingMembershipChanges.clear();}
 }
 uint64_t workshopSnapshotVisits=0,workshopCandidateVisits=0;
 // Keep the original pending-order rotation; index only free destinations.
 std::set<size_t> pendingFreeOrdinals;
 bool pendingFreeValid=false,destinationIndexValid=false;
 bool workshopComponentValid=false;
 std::map<int,std::set<size_t>> workshopComponents;
 uint64_t workshopComponentVisits=0,workshopComponentHits=0,nutritionCandidateVisits=0,destinationIndexInserts=0,materialIndexMoves=0;
 const std::set<size_t>& component_workshops(int a){
  static const std::set<size_t> empty;
  if(!walkable(a))return empty;
  ensure_connectivity();
  if(!workshopComponentValid){workshopComponents.clear();readyWorkshopGroups.clear();
   for(size_t ordinal:pendingFreeOrdinals){++workshopComponentVisits;int b=pendingWorkshopSnapshot[ordinal];if(walkable(b))workshopComponents[root(b)].insert(ordinal);}
   workshopComponentValid=true;
  }else ++workshopComponentHits;
  auto it=workshopComponents.find(root(a));return it==workshopComponents.end()?empty:it->second;
 }
 // Quantity readiness is necessary, not sufficient; retain original ordinals.
 const std::set<size_t>& ready_workshops(int a){
  const auto& free=component_workshops(a);if(free.empty())return free;
  auto& group=readyWorkshopGroups[root(a)];
  if(group.revision==readyWorkshopRevision&&!group.dirtyRecipes){++readyWorkshopHits;return group.ordinals;}
  // Rebuild recipe membership only when the free-workshop set or topology changes.
  // Material-only events retain the existing buckets and revisit dependent recipes.
  if(group.revision!=readyWorkshopRevision){
   group.ordinals.clear();group.terrainEligible.clear();group.terrainByChunk.clear();group.terrainOrdinalChunks.clear();group.terrainComplete=false;group.terrainRevision=0;group.materialMask=0;group.dirtyRecipes=0;
   for(auto& bucket:group.byRecipe)bucket.clear();group.recipeMaterials.fill(0);
   for(size_t ordinal:free){const auto& job=structuralWorkshops.at(pendingWorkshopSnapshot[ordinal]);int recipe=job.recipe;
    group.byRecipe[recipe].insert(ordinal);auto r=structural_recipe(recipe);
    group.recipeMaterials[recipe]=(1u<<r.input)|(r.second?1u<<r.second:0u);
    group.materialMask|=group.recipeMaterials[recipe];group.dirtyRecipes|=1u<<recipe;
   }
  }
  for(int recipe=1;recipe<15;++recipe){if(!(group.dirtyRecipes&(1u<<recipe)))continue;
   auto r=structural_recipe(recipe);size_t primary=indexed_pool(r.input,a).size();
   bool enough=primary>=r.primaryQty;if(r.second)enough=r.second==r.input?primary>=size_t(r.primaryQty)+r.secondaryQty:enough&&indexed_pool(r.second,a).size()>=r.secondaryQty;
   for(size_t ordinal:group.byRecipe[recipe]){++readyWorkshopBuildVisits;if(enough){bool added=group.ordinals.insert(ordinal).second;if(added){if(terrain_readiness_current(group))update_terrain_ordinal(group,ordinal);else group.terrainRevision=0;}}else{group.ordinals.erase(ordinal);group.terrainEligible.erase(ordinal);remove_terrain_links(group,ordinal);}}
  }
  group.dirtyRecipes=0;group.revision=readyWorkshopRevision;return group.ordinals;
 }
 // Filtering preserves the original ordinal rotation, never the rank in the subset.
 // Geometry/destruction changes invalidate conservatively; reservations and material
 // events patch a warm subset. Physical blockers remain live in haul().
 const std::set<size_t>& feasible_workshops(int a){
  const auto& ready=ready_workshops(a);if(ready.empty())return ready;
  auto& group=readyWorkshopGroups.at(root(a));
  if(terrain_readiness_current(group)){++terrainReadinessHits;return group.terrainEligible;}
  // Only tile revision changes with known dependencies can patch a warm group.
  // Other structural mutations (stockpiles, mapping or destruction) rebuild.
  if(group.terrainRevision&&group.terrainComplete&&group.structuralRevision==feasibilityRevision&&group.terrainDeadColumns==destroyedColumns.size()&&group.terrainDeadSurfaces==destroyedSurfaces.size()){
   std::set<size_t> affected;
   for(const auto& entry:group.terrainByChunk){++terrainChunkChecks;if(tiles.lastMutation[entry.first]>group.terrainRevision)affected.insert(entry.second.begin(),entry.second.end());}
   ++terrainPartialUpdates;for(size_t ordinal:affected){++terrainPartialVisits;update_terrain_ordinal(group,ordinal);}
  }else{
   group.terrainRevision=0;group.terrainEligible.clear();group.terrainByChunk.clear();group.terrainOrdinalChunks.clear();group.terrainComplete=true;++terrainReadinessRebuilds;
   for(size_t ordinal:ready)update_terrain_ordinal(group,ordinal);
  }
  group.structuralRevision=feasibilityRevision;group.terrainDeadColumns=destroyedColumns.size();group.terrainDeadSurfaces=destroyedSurfaces.size();group.terrainRevision=tiles.mutationRevision;
  return group.terrainEligible;
 }
 std::map<int,std::set<int>> destinationsByRoot;
 std::map<int,int> destinationRoot;
 uint64_t destinationIndexVisits=0,destinationIndexHits=0,destinationCandidateVisits=0;
 void refresh_pending_workshops(){
  if(pendingWorkshopTick==s.tick)return;
  if(componentReadinessScheduling&&!pendingMembershipDirty&&pendingFreeValid){pendingWorkshopTick=s.tick;return;}
  invalidate_ready_workshops();
  // Preserve the frozen within-tick snapshot and sorted ordinal rotation.
  // At the next boundary, patch membership from changed authoritative keys.
  if(componentReadinessScheduling&&!pendingMembershipFull&&pendingFreeValid){
   for(int b:pendingMembershipChanges){++pendingMembershipVisits;
    auto job=structuralWorkshops.find(b);bool pending=job!=structuralWorkshops.end()&&job->second.orders;
    auto it=std::lower_bound(pendingWorkshopSnapshot.begin(),pendingWorkshopSnapshot.end(),b);
    bool present=it!=pendingWorkshopSnapshot.end()&&*it==b;
    if(pending&&!present)pendingWorkshopSnapshot.insert(it,b);else if(!pending&&present)pendingWorkshopSnapshot.erase(it);
   }
  }else{
   pendingWorkshopSnapshot.clear();
   for(const auto& e:structuralWorkshops){++workshopSnapshotVisits;if(e.second.orders)pendingWorkshopSnapshot.push_back(e.first);}
  }
  pendingFreeOrdinals.clear();workshopComponentValid=false;
  for(size_t ordinal=0;ordinal<pendingWorkshopSnapshot.size();++ordinal)if(freeStockpiles.count(pendingWorkshopSnapshot[ordinal]))pendingFreeOrdinals.insert(ordinal);
  pendingMembershipDirty=false;pendingMembershipFull=false;pendingMembershipChanges.clear();pendingFreeValid=true;pendingWorkshopTick=s.tick;
 }
 // Update just the affected recipe bucket on actual free-membership changes.
 uint64_t readyReservationUpdates=0;
 void update_recipe_reservation(int b,size_t ordinal,bool free){
  if(!componentReadinessScheduling)return;
  if(!workshopComponentValid||connectivityDirty||!walkable(b)||local[b]==INT32_MIN){invalidate_ready_workshops();return;}
  auto it=readyWorkshopGroups.find(root(b));if(it==readyWorkshopGroups.end()||it->second.revision!=readyWorkshopRevision)return;
  auto ws=structuralWorkshops.find(b);if(ws==structuralWorkshops.end()){it->second.revision=0;return;}
  auto& group=it->second;int recipe=ws->second.recipe;auto& bucket=group.byRecipe[recipe];
  if(free){if(!bucket.insert(ordinal).second)return;auto r=structural_recipe(recipe);group.recipeMaterials[recipe]=(1u<<r.input)|(r.second?1u<<r.second:0u);group.materialMask|=group.recipeMaterials[recipe];group.dirtyRecipes|=1u<<recipe;}
  else{if(!bucket.erase(ordinal))return;group.ordinals.erase(ordinal);group.terrainEligible.erase(ordinal);remove_terrain_links(group,ordinal);if(bucket.empty()){group.recipeMaterials[recipe]=0;group.dirtyRecipes&=~(1u<<recipe);group.materialMask=0;for(auto mask:group.recipeMaterials)group.materialMask|=mask;}}
  ++readyReservationUpdates;
 }
 void update_pending_free(int b,bool free) noexcept {
  if(!scalableWorkshopScheduling||!pendingFreeValid||(!componentReadinessScheduling&&pendingWorkshopTick!=s.tick))return;
  auto it=std::lower_bound(pendingWorkshopSnapshot.begin(),pendingWorkshopSnapshot.end(),b);
  if(it==pendingWorkshopSnapshot.end()||*it!=b)return;
  size_t ordinal=size_t(it-pendingWorkshopSnapshot.begin());
  if(!free){if(!pendingFreeOrdinals.erase(ordinal))return;try{update_recipe_reservation(b,ordinal,false);}catch(...){invalidate_ready_workshops();}if(workshopComponentValid){if(connectivityDirty)workshopComponentValid=false;else if(walkable(b)){auto group=workshopComponents.find(root(b));if(group!=workshopComponents.end())group->second.erase(ordinal);}else workshopComponentValid=false;}return;}
  auto ws=structuralWorkshops.find(b);
  if(ws==structuralWorkshops.end()||!ws->second.orders)return;
  try{if(!pendingFreeOrdinals.insert(ordinal).second)return;if(workshopComponentValid){if(connectivityDirty)workshopComponentValid=false;else if(walkable(b))workshopComponents[root(b)].insert(ordinal);}update_recipe_reservation(b,ordinal,true);}catch(...){pendingFreeValid=false;workshopComponentValid=false;invalidate_ready_workshops();}
 }
 std::pair<std::set<int>::iterator,bool> free_destination_insert(int b){
  auto result=freeStockpiles.insert(b);if(!scalableWorkshopScheduling)return result;
  update_pending_free(b,true);
  if(result.second&&!structuralWorkshops.count(b)){
   if(componentReadinessScheduling&&destinationIndexValid&&!connectivityDirty){try{if(walkable(b)){int r=root(b);destinationsByRoot[r].insert(b);destinationRoot.emplace(b,r);++destinationIndexInserts;}}catch(...){destinationIndexValid=false;}}
   else destinationIndexValid=false;
  }
  return result;
 }
 size_t free_destination_erase(int b){
  size_t result=freeStockpiles.erase(b);if(!scalableWorkshopScheduling)return result;
  update_pending_free(b,false);
  if(destinationIndexValid){auto it=destinationRoot.find(b);if(it!=destinationRoot.end()){
   auto group=destinationsByRoot.find(it->second);group->second.erase(b);
   if(group->second.empty())destinationsByRoot.erase(group);destinationRoot.erase(it);
  }}return result;
 }
 const std::set<int>& indexed_destinations(int a){
  static const std::set<int> empty;
  if(!walkable(a))return empty;ensure_connectivity();
  if(!destinationIndexValid){destinationsByRoot.clear();destinationRoot.clear();
   for(int b:freeStockpiles){++destinationIndexVisits;if(structuralWorkshops.count(b)||!walkable(b))continue;
    int r=root(b);destinationsByRoot[r].insert(b);destinationRoot.emplace(b,r);
   }destinationIndexValid=true;
  }else ++destinationIndexHits;
  auto it=destinationsByRoot.find(root(a));return it==destinationsByRoot.end()?empty:it->second;
 }
 size_t workshop_limit()const{return scalableWorkshopScheduling?256u:64u;}
bool extendedCrafting=false,multiCrafting=false;std::multimap<int,int> smeltHeld;bool quantityCrafting=false;
 std::array<uint32_t,12> industrialTargets{};
 bool industrialPlanning=false,industrialReconciliation=false;
 bool dynamicConstructionStaging=false, resilientLogistics=false;
 struct LogisticsRecord{uint32_t uid=0,worker=0,start=0,updated=0;int source=-1,destination=-1,target=-1;uint32_t phase=0,reason=0;};
 struct BuiltKit {int item; bool destroyed;};
 bool componentReadinessScheduling=false; bool scalableWorkshopScheduling=false; bool indexedMaterialScheduling=false; bool componentMaterialScheduling=false; bool fairConstructionScheduling=false; bool staircaseSupport=false; bool builtKitProvenance=false; std::map<int,BuiltKit> builtKits;
 bool extendedHydraulicDisplacement=false; bool hydraulicDebrisBurial=false; bool floodedDebrisImpact=false; bool debrisImpact=false; bool surfaceDebris=false; std::map<int,int> surfaceKits; bool debrisEnabled=false; std::map<int,int> columnKits; bool graphSupport=false; std::set<int> destroyedColumns; bool foundationSupport=false; bool surfaceGravity=false; bool surfaceNavigation=false;std::set<int> destroyedSurfaces;
 bool logisticsAudit=false;std::vector<LogisticsRecord> logistics;
 void log_begin(size_t i,int id){if(!logisticsAudit)return;auto& v=items[id];auto ws=structuralWorkshops.find(v.destination);int target=ws!=structuralWorkshops.end()&&is_construction(ws->second.recipe)?construction_target(v.destination):-1;if(target<0&&construction_owned(v.tile))target=v.tile;logistics[i]={uint32_t(v.uid),uint32_t(dwarves[i].id),s.tick,s.tick,v.tile,v.destination,target,uint32_t(v.state),0};}
 void log_phase(size_t i,uint32_t phase,uint32_t reason=0){if(logisticsAudit){logistics[i].phase=phase;logistics[i].reason=reason;logistics[i].updated=s.tick;}}
 bool audit_column_kits()const{if(!debrisEnabled)return columnKits.empty()&&surfaceKits.empty()&&!surfaceDebris;std::set<int> active;for(auto k:columnKits){if(k.first<0||k.first>=int(tiles.size())||!completed_column(k.first)||k.second<0||k.second>=int(items.size())||items[k.second].type!=4)return false;if(!destroyedColumns.count(k.first)){const auto& v=items[k.second];if(v.state!=4||v.worker||v.destination!=-1||!active.insert(k.second).second||looseItems.count(k.second)||materialAvailable[4].count(k.second))return false;}}for(auto e:constructionTargets)if(completed_column(e.second)&&!columnKits.count(e.second))return false;if(!surfaceDebris)return surfaceKits.empty();for(auto k:surfaceKits){if(k.first<0||k.first>=int(tiles.size())||!constructed_surface(k.first)||k.second<0||k.second>=int(items.size())||items[k.second].type!=4)return false;if(!destroyedSurfaces.count(k.first)){const auto& v=items[k.second];if(v.state!=4||v.worker||v.destination!=-1||!active.insert(k.second).second||looseItems.count(k.second)||materialAvailable[4].count(k.second))return false;}}for(auto e:constructionTargets)if(constructed_surface(e.second)&&!surfaceKits.count(e.second))return false;return true;}
 int completed_built_recipe(int a)const{for(const auto& e:structuralWorkshops)if(!e.second.orders&&e.second.recipe>=7&&e.second.recipe<=10&&construction_target(e.first)==a)return e.second.recipe;return 0;}
 bool audit_built_kits()const{
  if(!builtKitProvenance)return builtKits.empty();if(!surfaceDebris)return false;
  std::set<int> active;for(auto k:columnKits)if(!destroyedColumns.count(k.first))active.insert(k.second);for(auto k:surfaceKits)if(!destroyedSurfaces.count(k.first))active.insert(k.second);
  for(auto k:builtKits){int a=k.first,id=k.second.item,r=completed_built_recipe(a);if(a<0||a>=int(tiles.size())||id<0||id>=int(items.size())||items[id].type!=4)return false;
   // A destroyed record may coexist with an explicitly requeued construction.
   if(k.second.destroyed){if(!r){bool pending=false;for(auto e:structuralWorkshops)if(e.second.orders&&e.second.recipe>=7&&e.second.recipe<=10&&construction_target(e.first)==a)pending=true;if(!pending)return false;}else if(r>=8&&tiles[a].stairs)return false;continue;}
   if(!r||(r==7?!solid(a):solid(a)||tiles[a].stairs!=r-6))return false;
   const auto& v=items[id];if(v.state!=4||v.worker||v.destination!=-1||!active.insert(id).second||looseItems.count(id)||materialAvailable[4].count(id))return false;
  }
  for(auto e:constructionTargets){int r=completed_built_recipe(e.second);if(r&&!builtKits.count(e.second))return false;}
  return true;
 }
 bool audit_logistics()const{if(!project_members_valid()||!explicit_construction_ownership_valid()||!strict_repair_claims_valid()||!natural_stairs_valid()||!terrain_access_record_valid()||!gravity_delivery_valid()||!clearance_ownership_valid()||!salvage_project_valid()||!audit_pending_infrastructure()||!audit_built_kits()||!audit_column_kits()||!logisticsAudit||logistics.size()!=dwarves.size()||hauling.size()!=dwarves.size())return false;std::set<int> owned,dests;for(size_t i=0;i<hauling.size();++i){int id=hauling[i];const auto& l=logistics[i];if(l.phase>4||l.start>l.updated||l.updated>s.tick||l.reason>4)return false;if(l.phase){if(!l.uid||l.uid>=nextUid||l.worker!=uint32_t(dwarves[i].id)||l.source<0||l.destination<0||l.source>=int(tiles.size())||l.destination>=int(tiles.size())||l.target< -1||l.target>=int(tiles.size())||(l.phase==4)!=(l.reason!=0))return false;}else if(l.uid||l.worker||l.start||l.updated||l.source!=-1||l.destination!=-1||l.target!=-1||l.reason)return false;if(id<0){if(l.phase==1||l.phase==2)return false;continue;}if(id>=int(items.size())||!owned.insert(id).second)return false;const auto& v=items[id];if(v.type<1||v.type>11||v.worker!=dwarves[i].id||v.state!=int(l.phase)||(v.state!=1&&v.state!=2)||v.uid!=int(l.uid)||v.destination!=l.destination||!dests.insert(v.destination).second||!structuralStockpiles.count(v.destination)||freeStockpiles.count(v.destination)||looseItems.count(id)||materialAvailable[v.type].count(id))return false;if(v.state==2&&v.tile!=index(dwarves[i].x,dwarves[i].y,dwarves[i].z))return false;if(structuralWorkshops.count(v.destination)&&strict_repair_kit_blocked(id,v.destination))return false;}for(auto h:smeltHeld){if(h.second<0||h.second>=int(items.size())||!owned.insert(h.second).second||!dests.count(h.first))return false;const auto& v=items[h.second];if(v.type<1||v.type>11||v.state!=13||v.worker||v.destination!=-1||looseItems.count(h.second)||materialAvailable[v.type].count(h.second))return false;}for(size_t i=0;i<items.size();++i)if((items[i].state==1||items[i].state==2||items[i].state==13)&&!owned.count(int(i)))return false;return true;}

 std::map<int,int> constructionTargets; // staging -> explicit target
 // Inclusive canonical bank endpoints. Existing workshops/kits own each segment.
 static constexpr int bridgeSpanLimit=4, bridgePlanLimit=64;
 std::map<int,int> bridgePlans;
 bool automaticBridgeSpans=false, automaticSalvageAccess=false, managedSalvageProjects=false, resilientSalvageProjects=false, transactionalSupportSalvage=false, cascadingBridgeRecovery=false, clearanceAwareRecovery=false, accessReassignment=false, clearanceLifecycle=false, perProjectClearance=false, exhaustionRecovery=false, fairClearanceRecovery=false, survivableBridgeRecovery=false, componentBridgeRecovery=false, crossClaimRecovery=false, bottomUpRecovery=false, gravityMaterialDelivery=false, saturatedStairRecovery=false, dependencyDeckRecovery=false, hardenedDeckRecovery=false, terrainAccessRecovery=false, naturalStairRecovery=false, corridorTerrainRecovery=false, turningTerrainRecovery=false, exclusiveTerrainRecovery=false, stagedTerrainRecovery=false, dynamicTerrainRecovery=false, transitTerrainRecovery=false, frontierTerrainRecovery=false, generalizedFrontierRecovery=false;
 struct TerrainAccessDig {int wall=-1,face=-1,far=-1,kit1=-1,kit2=-1,worker=0,progress=0;std::array<int,4> route{{-1,-1,-1,-1}};uint32_t upward=0;std::array<int,4> faces{{-1,-1,-1,-1}};};
 TerrainAccessDig terrainAccessDig;
 // Two slots serviced in the existing deterministic worker order.
 bool concurrentTerrainRecovery=false, concurrentTopologyRecovery=false, concurrentDisasterRecovery=false, crossLevelRecovery=false, recoveryLiveness=false;
 bool automaticOverload=false; // persisted only in envelope 171
 bool strictRepairClaims=false; // opt-in outer envelope 172; no duplicate ownership ledger
 RollbackOwned<fortress::ConstructionProjects> constructionProjects; // experimental opt-in envelope 173
 RollbackOwned<fortress::SharedStagingRequests> sharedStaging; // experimental opt-in envelope 174
 // Derived negative certificate: exact input equality, not a hash or a
 // mutation counter. Never persisted; immutable when shared by rollback copies.
 struct LoadNegativeCertificate {
  std::vector<uint8_t> terrain;
  std::shared_ptr<const std::vector<uint8_t>> sharedTerrain;
  std::vector<uint64_t> sparse;
  const std::vector<uint8_t>& terrain_key() const noexcept {return sharedTerrain?*sharedTerrain:terrain;}
 };
 std::shared_ptr<const LoadNegativeCertificate> loadNegativeCertificate;
 // Bounded immutable previous solution for phased dynamic propagation.
 // Exact topology metadata is shared across warm publications; no authority
 // or mutable terrain is retained. Full legal world sizes are admitted.
 static constexpr size_t dynamicLoadCellLimit=4194304,dynamicLoadPageSize=256,dynamicSpanPageSize=16;
 // Admission estimate for one published derived solution, not a process
 // RSS limit. Dense inspection remains authoritative if admission fails.
 static constexpr size_t dynamicLoadPublicationBudget=256u*1024u*1024u;
 // Modeled incremental scratch limit, not a process RSS or dense solve cap.
 static constexpr size_t dynamicLoadScratchBudget=96u*1024u*1024u;
 enum class LoadFallback {None,PageCoverage,ScratchBudget,SourceCoverage};
 struct LoadAdaptiveStop {LoadFallback reason;};
 struct PagedLoadSnapshot : fortress::load::WorldLoadLedger {
  RollbackPages<fortress::load::WorldNode,dynamicLoadPageSize> cells;
  RollbackPages<fortress::load::SpanSnapshot,dynamicSpanPageSize> spans;
 };
 // Built once per exact topology. Span indices follow canonical plan order.
 // A shared bank can have multiple anchor consumers, including another
 // span whose deck loads did not change.
 struct BridgeLoadDependencies {
  struct Anchor {size_t span;int node;};
  std::map<int,size_t> deckOwner;
  std::map<int,std::vector<Anchor>> footingConsumers;
 };
 struct DynamicLoadWork {
  bool warm=false;
  size_t floors=0,spans=0,solids=0,ratedCells=0,detachedPages=0;
  size_t candidatePages=0,candidateScannedCells=0,candidateTreeWrites=0,scratchPages=0;
  size_t footingRefreshes=0,detachedSpanPages=0;
  LoadFallback fallback=LoadFallback::None;
  size_t scratchBytes=0,abandonedPages=0,changedSources=0;
 };
 // A leaf summarizes one load page; internal nodes summarize the
 // better child. COW tree pages share all untouched summaries.
 struct LoadCandidateIndex {
  using Candidate=fortress::load::OverloadCandidate;
  struct Summary {Candidate best;size_t count=0;};
  RollbackPages<Summary,64> tree;
  size_t leaves=0;
  static Summary combine(const Summary& a,const Summary& b) noexcept {
   Summary result=a;result.count+=b.count;
   if(b.best.excess>a.best.excess||(b.best.excess&&b.best.excess==a.best.excess&&b.best.tile<a.best.tile))result.best=b.best;
   return result;
  }
  static bool equal(const Summary& a,const Summary& b) noexcept {
   return a.count==b.count&&a.best.tile==b.best.tile&&a.best.excess==b.best.excess;
  }
  void init(size_t cells){
   size_t pages=(cells+dynamicLoadPageSize-1)/dynamicLoadPageSize;leaves=1;while(leaves<pages)leaves*=2;
   tree.assign_uniform_shared(2*leaves,Summary{});
  }
  void seed(size_t a,uint64_t excess){
   if(!excess)return;
   size_t p=leaves+a/dynamicLoadPageSize;
   Summary one{{int(a),excess},1};tree[p]=combine(std::as_const(tree)[p],one);
  }
  void finish(){
   for(size_t p=leaves-1;p>0;--p){
    const auto& view=std::as_const(tree);auto sum=combine(view[2*p],view[2*p+1]);
    if(sum.count)tree[p]=sum;
   }
  }
  void replace_page(size_t page,Summary sum,size_t& writes){
   size_t p=leaves+page;const auto& view=std::as_const(tree);
   while(!equal(view[p],sum)){
    tree[p]=sum;++writes;if(p==1)break;p/=2;sum=combine(view[2*p],view[2*p+1]);
   }
  }
  size_t size() const noexcept {return leaves?tree[1].count:0;}
  bool empty() const noexcept {return !size();}
  Candidate best() const noexcept {return leaves?tree[1].best:Candidate{};}
 };
 struct DynamicLoadCache {
  std::shared_ptr<const LoadNegativeCertificate> topology;
  std::shared_ptr<const BridgeLoadDependencies> bridgeDependencies;
  PagedLoadSnapshot snapshot;
  std::vector<int> sources;
  LoadCandidateIndex candidates;
  DynamicLoadWork work;
  size_t estimatedPublicationBytes=0;
 };
 mutable std::shared_ptr<const DynamicLoadCache> dynamicLoadCache;
 static uint64_t load_candidate_excess(const fortress::load::WorldNode& node) noexcept {
  using namespace fortress::load;
  if(node.blocked||node.rank<0||(node.kind!=Wall&&node.kind!=Column&&node.kind!=Surface)||node.rating()!=Overloaded)return 0;
  return node.total()-fortress::load::capacity(node.kind);
 }
 // Immutable derived solid-routing topology. No dynamic load or physical
 // identity lives here; copies of a world can share only read-only data.
 struct SolidLoadTopology {
  int width=0,height=0,levels=0;bool graph=false;
  std::vector<uint8_t> material;
  std::vector<int> destroyed,order,ranks;
 };
 mutable std::shared_ptr<const SolidLoadTopology> solidLoadTopology;
 static constexpr size_t solidLoadCellLimit=4194304;
 static uint8_t load_material_key(const DFTile& t) noexcept {
  return uint8_t(t.material==1?1:t.material==2?2:0);
 }
 bool solid_load_topology_matches() const noexcept {
  const auto& key=solidLoadTopology;
  if(!key||key->width!=c.width||key->height!=c.height||key->levels!=c.levels||
     key->graph!=graphSupport||key->destroyed.size()!=destroyedColumns.size()||
     key->material.size()!=tiles.chunks.size()*ChunkGrid::volume||
     key->order.size()!=key->ranks.size())return false;
  if(!std::equal(key->destroyed.begin(),key->destroyed.end(),destroyedColumns.begin()))return false;
  size_t at=0;for(const auto& chunk:tiles.chunks)for(const auto& t:*chunk)
   if(key->material[at++]!=load_material_key(t))return false;
  return true;
 }
 void remember_solid_load_topology(std::vector<int>& order,const fortress::load::WorldSnapshot& r) const noexcept {
  try{
   if(tiles.size()>solidLoadCellLimit||tiles.chunks.size()>loadCertificateTerrainLimit/ChunkGrid::volume||
      destroyedColumns.size()>loadCertificateWordLimit||order.size()>solidLoadCellLimit)return;
   auto key=std::make_shared<SolidLoadTopology>();key->width=c.width;key->height=c.height;key->levels=c.levels;key->graph=graphSupport;
   key->destroyed.assign(destroyedColumns.begin(),destroyedColumns.end());
   key->material.reserve(tiles.chunks.size()*ChunkGrid::volume);
   for(const auto& chunk:tiles.chunks)for(const auto& t:*chunk)key->material.push_back(load_material_key(t));
   key->ranks.reserve(order.size());for(int a:order)key->ranks.push_back(r.cells[a].rank);
   key->order=std::move(order);solidLoadTopology=std::move(key);
  }catch(...){/* optional cache publication must never fail a valid solve */}
 }
 static constexpr size_t loadCertificateWordLimit=262144,loadCertificateTerrainLimit=8388608;
 static uint8_t load_tile_key(const DFTile& t) noexcept {
  return uint8_t(unsigned(t.material==1)+2u*unsigned(t.material==2)+4u*unsigned(t.stairs!=0));
 }
 // Chunk-local exact byte certificates. Compute a contiguous block before
 // comparing it: avoid a data-dependent per-cell mismatch branch and let
 // the platform's byte comparison operate on contiguous bytes. No hash,
 // mutable chunk identity, revision assumption or notification dependency.
 // Include padded chunk cells exactly as the earlier scalar certificate did.
 bool load_terrain_matches_block(const std::vector<uint8_t>& key,size_t* checkedChunks=nullptr,
                                 size_t* mismatchChunk=nullptr) const noexcept {
  if(checkedChunks)*checkedChunks=0;
  if(mismatchChunk)*mismatchChunk=SIZE_MAX;
  if(key.size()!=tiles.chunks.size()*ChunkGrid::volume)return false;
  std::array<uint8_t,ChunkGrid::volume> actual;
  for(size_t k=0;k<tiles.chunks.size();++k){
   const auto& chunk=*tiles.chunks[k];
   for(size_t i=0;i<actual.size();++i)actual[i]=load_tile_key(chunk[i]);
   if(checkedChunks)++*checkedChunks;
   if(std::memcmp(actual.data(),key.data()+k*ChunkGrid::volume,actual.size())!=0){
    if(mismatchChunk)*mismatchChunk=k;return false;
   }
  }
  return true;
 }
 // MSVC Stage526 measured scalar faster than the block encoder; preserve
 // exact semantics and chunk diagnostics in both implementations.
 bool load_terrain_matches_scalar(const std::vector<uint8_t>& key,size_t* checkedChunks=nullptr,
                                  size_t* mismatchChunk=nullptr) const noexcept {
  if(checkedChunks)*checkedChunks=0;
  if(mismatchChunk)*mismatchChunk=SIZE_MAX;
  if(key.size()!=tiles.chunks.size()*ChunkGrid::volume)return false;
  size_t at=0;
  for(size_t k=0;k<tiles.chunks.size();++k){
   if(checkedChunks)++*checkedChunks;
   for(const auto& t:*tiles.chunks[k])if(key[at++]!=load_tile_key(t)){
    if(mismatchChunk)*mismatchChunk=k;return false;
   }
  }
  return true;
 }
 bool load_terrain_matches(const std::vector<uint8_t>& key,size_t* checkedChunks=nullptr,
                           size_t* mismatchChunk=nullptr) const noexcept {
#if defined(_MSC_VER) && !defined(__clang__)
  return load_terrain_matches_scalar(key,checkedChunks,mismatchChunk);
#else
  return load_terrain_matches_block(key,checkedChunks,mismatchChunk);
#endif
 }
 // Enumerate every sparse dependency read by inspect_world_loads. Counts
 // separate variable-length collections. Extra inputs may cause false
 // misses, never false hits. Physical identities are rechecked on positives.
 template<class Emit> void visit_load_topology_dependencies(Emit emit) const {
  emit(c.width);emit(c.height);emit(c.levels);emit(graphSupport);emit(automaticBridgeSpans);
  emit(destroyedColumns.size());for(int a:destroyedColumns)emit(a);
  emit(destroyedSurfaces.size());for(int a:destroyedSurfaces)emit(a);
  emit(constructionTargets.size());
  for(const auto& e:constructionTargets){
   emit(e.first);emit(e.second);
   auto it=structuralWorkshops.find(e.first);emit(it!=structuralWorkshops.end());
   if(it!=structuralWorkshops.end()){emit(it->second.recipe);emit(it->second.orders!=0);}
   auto k=builtKits.find(e.second);emit(k!=builtKits.end());
   if(k!=builtKits.end())emit(k->second.destroyed);
  }
  emit(bridgePlans.size());for(const auto& e:bridgePlans){emit(e.first);emit(e.second);}
 }
 template<class Emit> void visit_load_dependencies(Emit emit) const {
  visit_load_topology_dependencies(emit);
  emit(dwarves.size());for(const auto& d:dwarves){emit(d.health!=0);if(d.health)emit(index(d.x,d.y,d.z));}
  emit(items.size());for(const auto& item:items){
   bool active=item.state!=4&&item.tile>=0&&size_t(item.tile)<tiles.size();
   emit(active);if(active){emit(item.tile);emit(fortress::load::resource_weight(item.type,item.basaltUnits));}
  }
 }
 bool dynamic_load_matches() const noexcept {
  if(!dynamicLoadCache||tiles.size()>dynamicLoadCellLimit)return false;
  const auto& key=dynamicLoadCache->topology;
  if(!key||dynamicLoadCache->snapshot.cells.size()!=tiles.size())return false;
  size_t at=0;bool same=true;
  visit_load_topology_dependencies([&](uint64_t x){if(at>=key->sparse.size()||key->sparse[at]!=x)same=false;++at;});
  if(!same||at!=key->sparse.size())return false;
  return load_terrain_matches(key->terrain);
 }
 // Saturating budget accounting includes logical page payloads and
 // directories, candidate summaries, certificate bounds, source capacity
 // and a conservative bridge index allowance. Allocator overhead, old
 // retained generations, dense scratch and world authority are separate.
 size_t estimate_dynamic_publication(const fortress::load::WorldSnapshot& r,
                                     size_t budget=dynamicLoadPublicationBudget) const noexcept {
  using namespace fortress::load;
  size_t bytes=0;bool exceeded=false;
  auto charge=[&](size_t count,size_t unit){
   if(exceeded||!unit)return;
   if(count>(budget-bytes)/unit){exceeded=true;return;}bytes+=count*unit;
  };
  const size_t pages=(r.cells.size()+dynamicLoadPageSize-1)/dynamicLoadPageSize;
  const size_t spanPages=(r.spans.size()+dynamicSpanPageSize-1)/dynamicSpanPageSize;
  size_t leaves=1;while(leaves<pages)leaves*=2;
  charge(1,sizeof(DynamicLoadCache)+sizeof(BridgeLoadDependencies)+sizeof(LoadNegativeCertificate)+4096);
  charge(pages,dynamicLoadPageSize*sizeof(WorldNode)+64);
  charge(spanPages,dynamicSpanPageSize*sizeof(SpanSnapshot)+64);
  charge((2*leaves+63)/64,64*sizeof(LoadCandidateIndex::Summary)+64);
  charge(tiles.chunks.size(),ChunkGrid::volume);
  charge(loadCertificateWordLimit,2*sizeof(uint64_t));
  charge(dwarves.size(),2*sizeof(int));charge(items.size(),2*sizeof(int));
  for(const auto& span:r.spans)charge(size_t(span.count),256);
  return exceeded?SIZE_MAX:bytes;
 }
 void remember_dynamic_load(const fortress::load::WorldSnapshot& r,
       std::shared_ptr<const LoadNegativeCertificate> topology={},
       size_t budget=dynamicLoadPublicationBudget,const DynamicLoadWork* fallbackWork=nullptr) const noexcept {
  using namespace fortress::load;
  try{
   if(tiles.size()>dynamicLoadCellLimit||
      tiles.chunks.size()>loadCertificateTerrainLimit/ChunkGrid::volume)return;
   const size_t estimate=estimate_dynamic_publication(r,budget);
   if(estimate==SIZE_MAX)return;
   if(!topology){
    auto key=std::make_shared<LoadNegativeCertificate>();bool overflow=false;
    visit_load_topology_dependencies([&](uint64_t x){if(key->sparse.size()<loadCertificateWordLimit)key->sparse.push_back(x);else overflow=true;});
    if(overflow)return;
    key->terrain.reserve(tiles.chunks.size()*ChunkGrid::volume);
    for(const auto& chunk:tiles.chunks)for(const auto& t:*chunk)key->terrain.push_back(load_tile_key(t));
    topology=std::move(key);
   }
   auto next=std::make_shared<DynamicLoadCache>();next->topology=std::move(topology);next->estimatedPublicationBytes=estimate;
   auto& dst=next->snapshot;
   static_cast<WorldLoadLedger&>(dst)=static_cast<const WorldLoadLedger&>(r);
   auto dependencies=std::make_shared<BridgeLoadDependencies>();
   dst.spans.assign(r.spans.size(),SpanSnapshot{});
   const int plane=c.width*c.height;
   for(size_t i=0;i<r.spans.size();++i){
    const auto& span=r.spans[i];dst.spans[i]=span;
    for(int j=0;j<span.count;++j){
     const auto& node=span.nodes[j];
     if(node.deck&&!dependencies->deckOwner.emplace(node.tile,i).second)return;
     if(node.anchor){
      if(node.tile<plane||size_t(node.tile)>=r.cells.size())return;
      dependencies->footingConsumers[node.tile-plane].push_back({i,j});
     }
    }
   }
   next->bridgeDependencies=std::move(dependencies);
   next->candidates.init(r.cells.size());
   dst.cells.assign_generated(r.cells.size(),[&](size_t a){
    const auto& node=r.cells[a];
    if(node.worker||node.resource)next->sources.push_back(int(a));
    next->candidates.seed(a,load_candidate_excess(node));return node;
   });
   next->candidates.finish();if(fallbackWork)next->work=*fallbackWork;
   next->work.ratedCells=r.cells.size();dynamicLoadCache=std::move(next);
  }catch(...){/* publication is optional; prior immutable solution remains valid for its own key */}
 }
 bool load_negative_matches(bool* terrainMismatch=nullptr) const noexcept {
  if(terrainMismatch)*terrainMismatch=false;
  const auto& key=loadNegativeCertificate;if(!key)return false;
  size_t at=0;bool same=true;
  visit_load_dependencies([&](uint64_t x){if(at>=key->sparse.size()||key->sparse[at]!=x)same=false;++at;});
  if(!same||at!=key->sparse.size())return false;
  bool match=load_terrain_matches(key->terrain_key());
  if(terrainMismatch)*terrainMismatch=!match;
  return match;
 }
 void remember_load_negative() noexcept {
  // Optional acceleration must not turn a successful dense inspection
  // into a failed simulation boundary. Oversize and OOM fall back to dense.
  loadNegativeCertificate.reset();
  try{
   if(tiles.chunks.size()>loadCertificateTerrainLimit/ChunkGrid::volume)return;
   auto key=std::make_shared<LoadNegativeCertificate>();bool overflow=false;
   visit_load_dependencies([&](uint64_t x){if(key->sparse.size()<loadCertificateWordLimit)key->sparse.push_back(x);else overflow=true;});
   if(overflow)return;
   // Called only after successful candidate inspection. A non-null dynamic
   // cache was just published for this topology (cold miss clears old key).
   // Reuse its immutable exact terrain bytes, never mutable chunk storage.
   if(dynamicLoadCache){
    auto topology=dynamicLoadCache->topology;
    key->sharedTerrain=std::shared_ptr<const std::vector<uint8_t>>(topology,&topology->terrain);
   }else{
    key->terrain.reserve(tiles.chunks.size()*ChunkGrid::volume);
    for(const auto& chunk:tiles.chunks)for(const auto& t:*chunk)key->terrain.push_back(load_tile_key(t));
   }
   loadNegativeCertificate=std::move(key);
  }catch(...){/* cache absent; next boundary uses the authoritative graph */}
 }

 TerrainAccessDig secondaryTerrainDig;
 int secondaryPinnedKit=-1, secondaryDeferredKit=-1;
 unsigned secondaryMisses=0, secondarySearches=0;
 void swap_terrain_slots() noexcept {
  using std::swap;swap(terrainAccessDig,secondaryTerrainDig);swap(pinnedTerrainKit,secondaryPinnedKit);
  swap(deferredTerrainKit,secondaryDeferredKit);swap(terrainGoalMisses,secondaryMisses);swap(deferredTerrainSearches,secondarySearches);
 }

 static constexpr size_t naturalStairLimit=16;
 std::set<int> naturalStairs; // lower tile of a carved natural stair pair
 // Capacity-only claims for future project owners; active terrain work owns
 // its pending vertical stages implicitly. Fixed slots make commits nonallocating.
 bool globalStairReservations=false;
 std::array<uint32_t,naturalStairLimit> stairClaims{};
 bool geologicalDegradation=false, downwardTerrainRecovery=false, capacityAwareTerrainRecovery=false, multistageDownwardRecovery=false, saturatedHorizontalRecovery=false, mixedDirectionRecovery=false;
 bool pinnedGoalRecovery=false, deepDescentRecovery=false, fairGoalRecovery=false; int pinnedTerrainKit=-1;
 // One bounded deferred slot; no new material reservation or dynamic allocation.
 static constexpr unsigned goalMissLimit=3, goalDeferralSearches=6;
 int deferredTerrainKit=-1; unsigned terrainGoalMisses=0, deferredTerrainSearches=0;
 static constexpr uint32_t geologicalDamageLimit=100;
 std::map<int,uint32_t> geologicalDamage; // cumulative exposure by installed pair
 int deliveryKit=-1, deliveryShaft=-1, deliveryTemporaryStage=-1;
 static constexpr size_t clearancePileLimit=32;
 std::set<int> autonomousClearance;
 // Span start owns a temporary destination; -1 is a conservative legacy owner.
 std::map<int,int> clearanceOwners;
 bool clearance_span_complete(int lo,int hi)const{
  if(salvageProject.lower>=0&&salvageProject.span==lo)return false;
  int stride=0,length=0;if(!bridge_geometry(lo,hi,stride,length))return false;
  for(int a=lo;a<=hi;a+=stride){int below=neighbors(a)[4];
   if((a!=lo&&a!=hi&&(constructed_surface(a)!=13||destroyedSurfaces.count(a)))||destroyedColumns.count(below)||pendingInfrastructureRepair.count(a)||pendingInfrastructureRepair.count(below))return false;
  }return true;
 }
 bool clearance_complete(int a)const{
  if(!perProjectClearance)return false;
  auto o=clearanceOwners.find(a);if(o==clearanceOwners.end())return false;
  if(o->second>=0){auto span=bridgePlans.find(o->second);return span!=bridgePlans.end()&&clearance_span_complete(span->first,span->second);}
  if(salvageProject.lower>=0)return false;
  for(auto span:bridgePlans)if(!clearance_span_complete(span.first,span.second))return false;return true;
 }

 bool clearance_idle(int a)const{
  if(!structuralStockpiles.count(a)||a==kitchen||structuralWorkshops.count(a)||construction_owned(a)||salvage_reserved(a)||itemsByTile.count(a))return false;
  for(const auto& d:dwarves)if(d.health&&index(d.x,d.y,d.z)==a)return false;
  for(const auto& v:items)if((v.state==1||v.state==2||v.state==9||v.state==13)&&(v.tile==a||v.destination==a))return false;
  return true;
 }
 bool clearance_ownership_valid()const{
  if(!clearanceLifecycle)return autonomousClearance.empty()&&clearanceOwners.empty();
  if(perProjectClearance){if(clearanceOwners.size()!=autonomousClearance.size())return false;for(auto o:clearanceOwners)if(!autonomousClearance.count(o.first)||(o.second!=-1&&!bridgePlans.count(o.second)))return false;}else if(!clearanceOwners.empty())return false;
  if(autonomousClearance.size()>clearancePileLimit)return false;
  for(int a:autonomousClearance)if(a<0||a>=int(tiles.size())||!structuralStockpiles.count(a)||a==kitchen||structuralWorkshops.count(a)||construction_owned(a)||bridge_footprint(a))return false;
  return true;
 }
 struct CancelledAccessHaul {int kit=-1,worker=0;uint32_t tick=0;};
 std::array<CancelledAccessHaul,2> cancelledAccessHauls{};
 struct SalvageProject {int lower=-1, first=-1, second=-1, kit1=-1, kit2=-1, span=-1;};
 SalvageProject salvageProject;
 int salvageCursor=-1;
 bool salvage_project_valid()const{
  const auto& p=salvageProject;
  if(!managedSalvageProjects)return p.lower==-1&&salvageCursor==-1;
  if(salvageCursor!=-1&&!bridgePlans.count(salvageCursor))return false;
  if(p.lower==-1)return p.first==-1&&p.second==-1&&p.kit1==-1&&p.kit2==-1&&p.span==-1;
  if(p.lower<0||p.lower>=int(tiles.size())||p.second<0||p.second>=int(tiles.size())||!bridgePlans.count(p.span)||p.span!=salvageCursor)return false;
  int upper=neighbors(p.lower)[5];if(upper<0)return false;
  auto ns=neighbors(upper);bool bottom=bottomUpRecovery&&pos(p.second)[2]==pos(p.lower)[2];if(bottom)ns=neighbors(p.lower);if(std::find(ns.begin(),ns.begin()+4,p.second)==ns.begin()+4)return false;
  auto kit=[&](int id){return id>=0&&id<int(items.size())&&items[id].type==4;};
  if(!kit(p.kit2)||p.kit1==p.kit2||p.first==p.second)return false;
  if(resilientSalvageProjects){
   if(p.first>=int(tiles.size())||p.first< -1||bridge_footprint(upper)||bridge_footprint(p.second)||(p.first>=0&&bridge_footprint(p.first)))return false;
   auto owns=[&](int id,int stage,int target){if(id<0)return id==-1;if(!kit(id))return false;const auto& v=items[id];
    if(v.state==4){auto b=builtKits.find(target);return b!=builtKits.end()&&b->second.item==id&&!b->second.destroyed;}
    // Stockpile transport does not consume a reservation. Only an unrelated
    // pending workshop destination represents a conflicting consumer.
    auto j=structuralWorkshops.find(v.destination);return (v.state!=1&&v.state!=2)||v.destination==stage||j==structuralWorkshops.end()||!j->second.orders;};
   if(!owns(p.kit1,p.first,p.lower)||!owns(p.kit2,p.second,upper))return false;
  }
  return p.first==-1?p.kit1==-1:(p.first>=0&&p.first<int(tiles.size())&&kit(p.kit1)&&(bottom?(pos(p.first)[2]==pos(p.lower)[2]&&distance(p.first,p.lower)==1):salvage_ledge_geometry(p.lower,p.first,8)));
 }
 bool salvage_kit_blocked(int id,int staging)const{
  const auto& p=salvageProject;if(!managedSalvageProjects||p.lower<0)return false;
  int target=construction_target(staging),upper=neighbors(p.lower)[5];
  if(staging==p.first&&target==p.lower)return id!=p.kit1;
  if(staging==p.second&&target==upper)return id!=p.kit2;
  return id==p.kit1||id==p.kit2;
 }
 // An up-stair may be installed from a safe adjacent ledge one level above.
 bool salvage_ledge_geometry(int target,int staging,int recipe)const{
  if(!automaticSalvageAccess||(recipe!=8&&!(bottomUpRecovery&&recipe==9)))return false;
  auto t=pos(target),a=pos(staging);return a[2]==t[2]+(recipe==8?1:-1)&&std::abs(a[0]-t[0])+std::abs(a[1]-t[1])==1;
 }
 bool salvage_open(int a)const{
  return a>=0&&pass(a)&&!tiles[a].water&&!unsafe_heat(a)&&!tiles[a].designation&&
   (!phaseEnabled||(!steam[a]&&(!coupledMagma||(!magma[a]&&!rock[a]))));
 }
 bool salvage_reserved(int a,bool terrain=true)const{
  if(terrain&&terrain_footprint_reserved(a))return true;
  if(a<0||hydraulic.count(a)||stockpiles.count(a)||workshops.count(a)||farms.count(a)||builds.count(a)||
     evacuation_hazard(a)||rescueJobs.jobs().count(uint32_t(a)))return true;
  if(accessDig.worker&&accessDig.tile==uint32_t(a))return true;
  for(const auto& e:corridorDigs)if(e.tile==uint32_t(a))return true;
  for(const auto& e:generalDigs)if(std::find(e.path.begin(),e.path.end(),a)!=e.path.end())return true;
  for(const auto& e:demolitionJobs)if(e.second.face==a)return true;
  return false;
 }
 bool bridge_footprint(int a)const{
  if(bridge_span(a).first>=0||bridgePlans.count(a))return true;
  for(auto e:bridgePlans)if(e.second==a)return true;
  return false;
 }
 bool salvage_ledge_safe(int target,int stage)const{
  if(bottomUpRecovery&&pos(stage)[2]+1==pos(target)[2]){
   int lower=neighbors(target)[4];auto k=builtKits.find(lower);
   return salvage_open(target)&&salvage_open(lower)&&salvage_open(stage)&&walkable(stage)&&staircase_supported(stage)&&k!=builtKits.end()&&!k->second.destroyed&&stair_up(tiles[lower].stairs)&&!bridge_footprint(target)&&!bridge_footprint(stage)&&!salvage_reserved(target)&&!salvage_reserved(lower)&&!salvage_reserved(stage);
  }
  int upper=neighbors(target)[5];return salvage_open(target)&&salvage_open(upper)&&salvage_open(stage)&&
   walkable(stage)&&staircase_supported(stage)&&!tiles[upper].stairs&&!construction_owned(upper)&&!structuralStockpiles.count(upper)&&
   !bridge_footprint(upper)&&!bridge_footprint(stage)&&!salvage_reserved(target)&&!salvage_reserved(upper)&&!salvage_reserved(stage);
 }
 // Absent means active. Retired intent retains geometry and physical support.
 std::map<int,int> bridgeIntent;
 int bridge_intent(int lo)const{auto it=bridgeIntent.find(lo);return it==bridgeIntent.end()?0:it->second;}
 bool bridge_pending(int lo,int hi)const{
  int stride=0,length=0;if(!bridge_geometry(lo,hi,stride,length))return false;
  for(auto job:constructionTargets){if(job.second<=lo||job.second>=hi||(job.second-lo)%stride)continue;
   auto it=structuralWorkshops.find(job.first);if(it!=structuralWorkshops.end()&&it->second.orders)return true;}
  return false;
 }
 bool bridge_geometry(int lo,int hi,int& stride,int& length)const{
  if(lo<0||hi<=lo||hi>=int(tiles.size()))return false;
  auto a=pos(lo),b=pos(hi);if(a[2]==0||a[2]!=b[2])return false;
  if(a[1]==b[1]){stride=1;length=b[0]-a[0];}
  else if(a[0]==b[0]){stride=c.width;length=b[1]-a[1];}else return false;
  return length>=2&&length<=bridgeSpanLimit+1;
 }
 bool bridge_plan_geometry_valid()const{
  if(bridgePlans.size()>bridgePlanLimit)return false;std::set<int> used;
  for(auto e:bridgePlans){int stride=0,length=0;if(!bridge_geometry(e.first,e.second,stride,length))return false;
   for(int a=e.first;a<=e.second;a+=stride)if(!used.insert(a).second)return false;}
  return true;
 }
 std::pair<int,int> bridge_span(int a)const{
  for(auto e:bridgePlans){int stride=0,length=0;if(bridge_geometry(e.first,e.second,stride,length)&&a>e.first&&a<e.second&&(a-e.first)%stride==0)return e;}
  return {-1,-1};
 }
 bool bridge_stage(int target,int staging)const{
  auto e=bridge_span(target);if(e.first<0)return false;
  int stride=0,length=0;if(!bridge_geometry(e.first,e.second,stride,length))return false;
  return (staging==target-stride||staging==target+stride)&&staging>=e.first&&staging<=e.second;
 }
 bool bridge_deck_stage(int target,int staging)const{
  return bridge_stage(target,staging)&&bridge_span(staging).first>=0&&constructed_surface(staging)==13&&!destroyedSurfaces.count(staging);
 }
 // A deck tile may be the registered staging stockpile for its neighbour.
 // This remains true after damage; it is not evidence of traversability.
 bool bridge_stage_site(int a)const{
  if(bridge_span(a).first<0)return false;
  auto ct=constructionTargets.find(a);auto ws=structuralWorkshops.find(a);
  return ct!=constructionTargets.end()&&ws!=structuralWorkshops.end()&&ws->second.recipe==13&&bridge_stage(ct->second,a)&&bridge_span(ct->second).first>=0;
 }
 bool bridge_bank(int a,std::set<int>* deps=nullptr)const{
  if(deps)deps->insert(chunk(a));int below=neighbors(a)[4];if(below<0)return false;
  if(deps)deps->insert(chunk(below));return !solid(a)&&!tiles[a].stairs&&solid(below)&&foundation_connected(below,deps);
 }
 bool bridge_pier(int a,std::set<int>* deps=nullptr)const{
  if(!automaticBridgeSpans)return false;int below=neighbors(a)[4];if(below<0)return false;
  if(deps){deps->insert(chunk(a));deps->insert(chunk(below));}
  return completed_column(below)&&!destroyedColumns.count(below)&&bridge_bank(a,deps);
 }
 bool bridge_segment_supported(int target,std::set<int>* deps=nullptr)const{
  auto e=bridge_span(target);int stride=0,length=0;if(!bridge_geometry(e.first,e.second,stride,length))return false;
  if(deps)deps->insert(chunk(target));
  if(bridge_pier(target,deps))return true;
  for(int direction:{-stride,stride}){
   int bank=direction<0?e.first:e.second;
   for(int a=target+direction;;a+=direction){
    if(deps)deps->insert(chunk(a));
    if(a==bank){if(bridge_bank(a,deps))return true;break;}
    if(solid(a)||destroyedSurfaces.count(a)||constructed_surface(a)!=13)break;
    if(bridge_pier(a,deps))return true;
   }
  }
  return false;
 }

 bool destructibleStockpiles=false;
 bool structuralNutrition=false, structuralNutritionReservations=false;
 // Derived index for isolated structural loose resources.
 std::map<int,std::set<int>> itemsByTile;
 // Derived ordered index of explicit pending construction sites with physical blockers.
 // Spatial mutations update the relevant target only. Mapping/membership changes
 // patch changed keys on demand; legacy scheduling keeps its original traversal.
 bool clearanceIndexValid=false;
 std::map<int,int> clearanceStageByTarget,clearanceTargetByStage;
 std::set<int> clearanceMembershipChanges;
 std::set<int> occupiedConstructionStages;
 uint64_t clearanceBuildVisits=0,clearanceCandidateVisits=0,clearanceSpatialUpdates=0,clearanceMembershipVisits=0;
 void clearance_membership_changed(int staging) noexcept {
  if(!componentReadinessScheduling||!clearanceIndexValid)return;
  try{clearanceMembershipChanges.insert(staging);}catch(...){clearanceIndexValid=false;}
 }
 void refresh_clearance_tile(int tile) noexcept {
  if(!componentReadinessScheduling||!clearanceIndexValid)return;
  auto stage=clearanceStageByTarget.find(tile);if(stage==clearanceStageByTarget.end())return;
  auto at=itemsByTile.find(tile);bool occupied=at!=itemsByTile.end()&&!at->second.empty();
  try{if(occupied)occupiedConstructionStages.insert(stage->second);else occupiedConstructionStages.erase(stage->second);++clearanceSpatialUpdates;}
  catch(...){clearanceIndexValid=false;}
 }
 void spatial_insert(int tile,int id){itemsByTile[tile].insert(id);refresh_clearance_tile(tile);}
 void spatial_erase(int tile,int id,bool eraseEmpty=true){
  auto at=itemsByTile.find(tile);if(at==itemsByTile.end()){if(!eraseEmpty)throw std::out_of_range("missing item tile");return;}
  at->second.erase(id);if(eraseEmpty&&at->second.empty())itemsByTile.erase(at);refresh_clearance_tile(tile);
 }
 void add_clearance_stage(int staging,int target){
  auto job=structuralWorkshops.find(staging);if(job==structuralWorkshops.end()||!job->second.orders)return;
  clearanceStageByTarget.emplace(target,staging);clearanceTargetByStage.emplace(staging,target);
  auto at=itemsByTile.find(target);if(at!=itemsByTile.end()&&!at->second.empty())occupiedConstructionStages.insert(staging);
 }
 const std::set<int>& clearance_candidates(){
  if(!clearanceIndexValid){clearanceStageByTarget.clear();clearanceTargetByStage.clear();occupiedConstructionStages.clear();
   for(auto ct:constructionTargets){++clearanceBuildVisits;add_clearance_stage(ct.first,ct.second);}
   clearanceMembershipChanges.clear();clearanceIndexValid=true;
  }else if(!clearanceMembershipChanges.empty()){
   // Remove old keys before adding new keys: staging reassignment can move a
   // target between keys in either sorted order. Re-read authority after both.
   clearanceIndexValid=false;
   for(int staging:clearanceMembershipChanges){++clearanceMembershipVisits;auto old=clearanceTargetByStage.find(staging);
    if(old!=clearanceTargetByStage.end()){clearanceStageByTarget.erase(old->second);clearanceTargetByStage.erase(old);}occupiedConstructionStages.erase(staging);
   }
   for(int staging:clearanceMembershipChanges){auto ct=constructionTargets.find(staging);if(ct!=constructionTargets.end())add_clearance_stage(staging,ct->second);}
   clearanceMembershipChanges.clear();clearanceIndexValid=true;
  }return occupiedConstructionStages;
 }

 std::vector<int> hauling;
 bool physicalNutrition=false;
 bool drinkDeficit=false;
 std::vector<int> brewCandidates;
 std::map<int,int> automation; // tile -> repeating recipe; 5 = planting

 std::vector<int> nutrition;
 static constexpr size_t maxItems=100000;
 // Construction orders keyed by target tile. Internal slots are reused only after consumption.
 struct Build {int worker=0,item=-1,face=-1,progress=0,kind=0,second=-1;};
 std::map<int,Build> builds;
 std::set<int> workshops;
 struct Farm {int item=-1, remaining=0;};
 std::map<int,Farm> farms;
 static constexpr int growthTicks=120;
 int create_loose(int type,int tile,uint32_t initialHeat=293,uint8_t basaltUnits=0){if(!item_room())throw std::runtime_error("item capacity");bool reuse=longHorizon&&!retired.empty();int id=reuse?*retired.begin():int(items.size());Item v{type,tile,0,0,-1,int(nextUid)};uint32_t oldHeat=reuse?items[id].enthalpy:0;
  if(coupledItemHeat){if(initialHeat>maxItemEnthalpy||itemEnergyAdded>UINT64_MAX-initialHeat||itemEnergyRemoved>UINT64_MAX-oldHeat)throw std::overflow_error("item energy boundary");v.enthalpy=initialHeat;v.basaltUnits=basaltUnits;}
  // Reserve the new slot before exposing its ID through any authoritative index.
  if(!reuse&&items.size()==items.capacity())items.reserve(std::min(maxItems,std::max<size_t>(1,items.size()*2)));
  try{if(structuralEnabled)spatial_insert(tile,id);looseItems.insert(id);if(!basaltUnits||basaltUnits==7)material_insert(type,id,tile);if(reuse){thermalWeakening.erase(id);if(basaltRecovery)basaltRecycled+=items[id].basaltUnits;items[id]=v;retired.erase(id);++reused;}else items.push_back(v);}catch(...){looseItems.erase(id);materialAvailable[type].erase(id);componentIndex[type].valid=false;invalidate_ready_workshops();if(structuralEnabled)spatial_erase(tile,id);throw;}++nextUid;if(coupledItemHeat){itemEnergyAdded+=initialHeat;itemEnergyRemoved+=oldHeat;}return id;}
 bool station(int t,int kind)const{return kind==5?farms.count(t)!=0:workshops.count(t)!=0;}
 std::vector<int> building;
 bool buildable(int a)const{if((populatedThermal&&(magma[a]||steam[a]||rock[a]))||!pass(a)||tiles[a].stairs||tiles[a].water||stockpiles.count(a)||workshops.count(a)||farms.count(a))return false;
  for(auto& item:items)if(item.state!=4&&item.tile==a)return false;
  return true;}
 // A transient observer is installed only on a staged FE-008 candidate.
 // Thread-local observer avoids changing the size or allocation profiles of
 // ordinary DFWorld instances. Only the exact candidate emits events.
 inline static thread_local const DFWorld* productionTraceWorld=nullptr;
 inline static thread_local std::vector<DFNativeProductionEvent>* productionTrace=nullptr;
 inline static thread_local bool coupledTraceOverflow=false;
 inline static thread_local bool continuousReservationTrace=false;
 inline static thread_local bool localConsolidationTrace=false;
 inline static thread_local bool nutritionTrace=false;
 inline static thread_local bool rescueTrace=false;
 // Kind 12 records the exact old and new structural custody tuple before
 // mutation. The staged trace transaction rejects overflow as a whole.
 void trace_reservation(int id,int site,int state,int worker,int destination){
  if(!continuousReservationTrace||productionTraceWorld!=this||!productionTrace)return;
  if(productionTrace->size()>=8192){coupledTraceOverflow=true;return;}
  trace_production(id,12,0,site,items[id].type,state,worker,destination);
 }
 void trace_production(int id,int kind,int recipe,int site,int type,int state,int worker,int destination,int secondary=0){
  if(productionTraceWorld!=this||!productionTrace)return;
  const auto& v=items[id];
  if(productionTrace->size()>=8192)throw std::length_error("production trace capacity");
  productionTrace->push_back({s.tick,uint32_t(productionTrace->size()),kind,recipe,site,public_id(id),v.type,type,v.state,state,v.worker,worker,v.destination,destination,secondary});
 }
 void release_build(size_t i){int a=building[i];if(a<0)return;auto& b=builds.at(a);
  for(int id:{b.item,b.second})if(id>=0){auto& item=items[id];trace_production(id,3,b.kind,a,item.type,0,0,-1);if(item.state==6){auto& d=dwarves[i];item.tile=index(d.x,d.y,d.z);}item.state=0;item.worker=0;item.destination=-1;if((!unrestrictedFluid&&!structuralHauling)||pass(items[id].tile)){looseItems.insert(id);material_insert(items[id].type,id);}}
  int kind=b.kind;b=Build{};b.kind=kind;building[i]=-1;routes[i].reset();if(dwarves[i].activity==7)dwarves[i].activity=0;
 }
 bool construct(size_t i,int a){auto& d=dwarves[i];int target=building[i];
  if(target<0){if(builds.empty()||budget<=0||(s.tick+d.id)%5!=0)return false;
   auto job=builds.begin();if(builds.size()>16){int origin=physicalNutrition&&c.dwarves>32&&(s.tick/5+d.id)%4!=0?std::max(0,a-c.width):int((uint64_t(s.tick)/5+d.id)%tiles.size());job=builds.lower_bound(origin);if(job==builds.end())job=builds.begin();}
   size_t priority=drinkDeficit?std::min<size_t>(16,brewCandidates.size()):0;
   for(size_t probes=0;probes<priority+std::min<size_t>(16,builds.size());++probes){auto selected=job;if(probes<priority){auto j=brewCandidates[(size_t(d.id)+s.tick/5+probes)%brewCandidates.size()];selected=builds.find(j);if(selected==builds.end())continue;}else if(++job==builds.end())job=builds.begin();auto& entry=*selected;int t=entry.first;auto& b=entry.second;if(b.worker||unsafe_heat(t)||(unrestrictedFluid&&(!pass(t)||(b.kind==5&&std::as_const(tiles)[t].water)))||(b.kind==0?!buildable(t):!station(t,b.kind)))continue;
    int face=-1;for(int k=0;k<4;++k){int v=neighbors(t)[k];if(pass(v)&&!unsafe_heat(v)&&!builds.count(v)&&connected(a,v)){face=v;break;}}if(face<0)continue;
    int first=-1,second=-1,inspected=0;
    bool multi=recipes[b.kind].second!=0;
    // Merge relevant material indexes in the original cyclic ID order.
    const int count=int(items.size());
    const int origin=(multi||(physicalNutrition&&c.dwarves>32))&&count?int((uint64_t(s.tick)/5+d.id)%count):0;
    int cursor=0;
    while(cursor<count){int best=count;
     for(int type=1;type<=11;++type){if(!accepts(b.kind,0,type)&&(!multi||!accepts(b.kind,1,type)))continue;
      auto& ids=materialAvailable[type];if(ids.empty())continue;
      auto it=ids.lower_bound((origin+cursor)%count);if(it==ids.end())it=ids.begin();
      int offset=(*it-origin+count)%count;if(offset>=cursor)best=std::min(best,offset);
     }
     if(best==count)break;
     cursor=best+1;int j=(origin+best)%count;auto& item=items[j];
     if(!multi&&++inspected>64)break;
     if(!connected(a,item.tile)||!connected(item.tile,face))continue;
     if(!multi&&physicalNutrition&&c.dwarves>32){if(accepts(b.kind,0,item.type)&&(first<0||distance(a,item.tile)+distance(item.tile,face)<distance(a,items[first].tile)+distance(items[first].tile,face)))first=j;}
     else if(first<0&&accepts(b.kind,0,item.type)){first=int(j);if(!multi)break;}
     else if(multi&&second<0&&accepts(b.kind,1,item.type))second=int(j);
     if(first>=0&&second>=0)break;
    }
    if(first<0||(multi&&second<0))continue;
    for(int id:{first,second})if(id>=0){auto& item=items[id];trace_production(id,1,b.kind,t,item.type,5,d.id,face);if(item.state==3)free_destination_insert(item.tile);else looseItems.erase(id);material_erase(item.type,id);item.state=5;item.worker=d.id;item.destination=face;}
    b={d.id,first,face,0,b.kind,second};building[i]=target=t;break;
   }if(target<0)return false;
  }
  auto& b=builds.at(target);int active=recipes[b.kind].second&&items[b.item].state==7?b.second:b.item;auto& item=items[active];d.activity=7;
  if(unsafe_heat(target)||unsafe_heat(b.face)||(unrestrictedFluid&&(!pass(target)||(b.kind==5&&tiles[target].water)))||(b.kind==0?!buildable(target):!station(target,b.kind))||!pass(b.face)){release_build(i);return true;}
  int goal=item.state==5?item.tile:b.face;
  if(a!=goal){int step=next(i,a,goal);if(step==-2)return true;if(step<0){release_build(i);return true;}auto p=pos(step);d.x=p[0];d.y=p[1];d.z=p[2];if(item.state==6)item.tile=step;return true;}
  routes[i]=Route{};if(item.state==5){trace_production(active,2,b.kind,target,item.type,6,item.worker,item.destination);item.state=6;return true;}
  if(recipes[b.kind].second){
   if(active==b.item){trace_production(active,2,b.kind,target,item.type,7,item.worker,item.destination);item.state=7;return true;}
   if(++b.progress<recipes[b.kind].ticks)return true;
   auto& first=items[b.item];trace_production(b.item,4,b.kind,target,recipes[b.kind].output,0,0,-1,public_id(active));trace_production(active,5,b.kind,target,item.type,4,0,-1,public_id(b.item));first.type=recipes[b.kind].output;first.state=0;first.worker=0;first.destination=-1;looseItems.insert(b.item);material_insert(items[b.item].type,b.item);
   retire(active);if(longHorizon)++completed[b.kind];building[i]=-1;builds.erase(target);return true;
  }
  if(b.kind==5){if(++b.progress<recipes[5].ticks)return true;trace_production(active,4,b.kind,target,item.type,8,0,-1);item.tile=target;item.state=8;item.worker=0;item.destination=-1;farms.at(target)={active,growthTicks};if(longHorizon)++completed[b.kind];building[i]=-1;builds.erase(target);return true;}
  if(b.kind==1||b.kind>=6){if(++b.progress<recipes[b.kind].ticks)return true;
   trace_production(active,4,b.kind,target,recipes[b.kind].output,0,0,-1);item.type=recipes[b.kind].output;item.state=0;item.worker=0;item.destination=-1;looseItems.insert(b.item);material_insert(items[b.item].type,b.item);if(longHorizon)++completed[b.kind];building[i]=-1;builds.erase(target);return true;
  }
  for(auto& other:dwarves)if(index(other.x,other.y,other.z)==target)return true;
  for(auto& e:builds)if(e.second.face==target)return true;
  if(++b.progress<30)return true;
  // Commit only after the material is physically present and target is legal.
  trace_production(active,5,b.kind,target,item.type,4,0,-1);retire(active);if(longHorizon)++completed[b.kind];
  auto& t=tiles[target];t.material=1;t.hardness=5;t.ore=0;tiles.changed(target);building[i]=-1;builds.erase(target);topology_removed(target);return true;
 }

 void relocate_structural_item(int id,int a){auto& v=items[id];if(v.tile==a)return;bool available=materialAvailable[v.type].count(id)!=0;if(available)invalidate_ready_move(v.tile,a,v.type);bool incremental=available&&componentReadinessScheduling&&componentIndex[v.type].valid&&!connectivityDirty; if(available&&!incremental)componentIndex[v.type].valid=false;spatial_insert(a,id);spatial_erase(v.tile,id);v.tile=a;if(incremental){auto& cache=componentIndex[v.type];try{auto old=cache.rootByItem.find(id);if(old!=cache.rootByItem.end()){auto group=cache.byRoot.find(old->second);group->second.erase(id);if(group->second.empty())cache.byRoot.erase(group);cache.rootByItem.erase(old);}if(walkable(a)){int r=root(a);cache.byRoot[r].insert(id);cache.rootByItem.emplace(id,r);}++materialIndexMoves;}catch(...){cache.valid=false;}}}
 // Held resources are physical inputs; all must be returned on cancellation.
 void release_smelt(int b){auto range=smeltHeld.equal_range(b);for(auto h=range.first;h!=range.second;++h){int id=h->second;auto& v=items[id];trace_reservation(id,b,v.storedInput&&structuralStockpiles.count(v.tile)?3:0,0,-1);v.state=v.storedInput&&structuralStockpiles.count(v.tile)?3:0;v.storedInput=false;v.worker=0;v.destination=-1;if(pass(v.tile)){material_insert(v.type,id);if(v.state==0)looseItems.insert(id);}}smeltHeld.erase(b);}
 bool held_at(int b,int a,bool storedOnly=false)const{auto range=smeltHeld.equal_range(b);for(auto h=range.first;h!=range.second;++h){const auto& v=items[h->second];if(v.tile==a&&(!storedOnly||v.storedInput))return true;}return false;}
 int construction_target(int staging)const{if(staging<0||staging>=int(tiles.size()))return -1;auto it=constructionTargets.find(staging);if(it!=constructionTargets.end())return it->second;auto p=pos(staging);return index(p[0]+1,p[1],p[2]);}
 // Explicit project identity is the target; the staging tile is its current
 // worksite, not an independent project. Keep legacy implicit workshops distinct.
 int explicit_construction_stage(int target)const{
  if(target<0||target>=int(tiles.size()))return -1;
  for(const auto& e:constructionTargets)if(e.second==target)return e.first;
  return -1;
 }
 bool project_draft_target(int target)const noexcept{
  if(!constructionProjects||target<0)return false;
  const auto* p=constructionProjects->find(constructionProjects->owner(uint32_t(target)));
  return p&&p->state==fortress::ConstructionProjects::State::draft;
 }
 bool shared_completed_target(int target)const noexcept{
  if(!sharedStaging||target<0)return false;
  for(const auto& e:sharedStaging->records())if(e.second.target==uint32_t(target)&&e.second.state==fortress::SharedStagingRequests::State::completed)return true;
  return false;
 }
 bool project_owns_target(int target)const noexcept{return target>=0&&((constructionProjects&&constructionProjects->owner(uint32_t(target)))||(sharedStaging&&sharedStaging->target_owner(uint32_t(target)))||shared_completed_target(target));}
 const fortress::SharedStagingRequests::Request* shared_project(uint32_t id)const noexcept{
  if(sharedStaging)for(const auto& e:sharedStaging->records())if(e.second.project==id)return &e.second;
  return nullptr;
 }
 bool shared_footprint(int tile)const noexcept{
  if(!sharedStaging||tile<0)return false;
  for(const auto& e:sharedStaging->records()){const auto& q=e.second;if(fortress::SharedStagingRequests::live(q.state)&&(q.target==uint32_t(tile)||q.stage==uint32_t(tile)))return true;}
  return false;
 }
 bool project_ready_for_activation(uint32_t id)const noexcept{
  if(!constructionProjects||!constructionProjects->ready(id))return false;
  if(sharedStaging)for(const auto& e:sharedStaging->records())if(e.second.project==id&&e.second.state!=fortress::SharedStagingRequests::State::leased)return false;
  return true;
 }
 uint32_t next_project_ready()const noexcept{
  if(!constructionProjects)return 0;if(!sharedStaging)return constructionProjects->next_ready();
  const fortress::ConstructionProjects::Project* best=nullptr;
  for(const auto& e:constructionProjects->records())if(project_ready_for_activation(e.first)&&(!best||e.second.priority>best->priority))best=&e.second;
  return best?best->id:0;
 }
 bool shared_staging_valid()const{
  if(!sharedStaging)return true;
  using SS=fortress::SharedStagingRequests::State;using PS=fortress::ConstructionProjects::State;
  if(!constructionProjects)return false;
  // Bounded per-project member masks and stages. One history pass avoids
  // repeatedly scanning all historical requests for each project/member.
  constexpr size_t slots=fortress::ConstructionProjects::record_limit+1;
  struct Members {uint32_t mask=0;size_t count=0,queued=0,leased=0,terminal=0;std::array<uint32_t,32> stages{};};
  std::array<Members,slots> coverage{};
  for(const auto& e:constructionProjects->records()){
   const auto& p=e.second;if(!p.id||p.id>=slots||p.targets.empty()||p.targets.size()>32)return false;
  }
  for(const auto& f:sharedStaging->records()){
   const auto& q=f.second;
   if(!q.project||q.project>=slots)return false;
   const auto* project=constructionProjects->find(q.project);if(!project)return false;
   const auto& p=*project;auto& m=coverage[q.project];
   if(m.count>=p.targets.size()||q.target>=tiles.size()||q.stage>=tiles.size()||q.target==q.stage)return false;
   auto it=std::lower_bound(p.targets.begin(),p.targets.end(),q.target);
   if(it==p.targets.end()||*it!=q.target||p.recipe_at(size_t(it-p.targets.begin()))!=q.recipe||p.priority!=q.priority)return false;
   const uint32_t bit=uint32_t(1)<<size_t(it-p.targets.begin());
   if(m.mask&bit)return false;
   // A group's original staging tiles must be distinct, even in history;
   // terminal records cannot conceal an intra-group cross-role overlap.
   if(std::binary_search(p.targets.begin(),p.targets.end(),q.stage))return false;
   for(size_t i=0;i<m.count;++i)if(m.stages[i]==q.stage)return false;
   m.mask|=bit;m.stages[m.count++]=q.stage;
    auto t=pos(int(q.target)),a=pos(int(q.stage));
    if(t[2]!=a[2]||std::abs(t[0]-a[0])+std::abs(t[1]-a[1])!=1)return false;
    if(q.state==SS::queued){
     ++m.queued;if(p.state!=PS::draft||explicit_construction_stage(int(q.target))>=0)return false;
    }else if(q.state==SS::leased){
     ++m.leased;if(p.state==PS::cancelled||explicit_construction_stage(int(q.target))!=int(q.stage))return false;
     auto j=structuralWorkshops.find(int(q.stage));if(j==structuralWorkshops.end()||uint32_t(j->second.recipe)!=q.recipe||!structuralStockpiles.count(int(q.stage)))return false;
    }else if(q.state==SS::completed){
     ++m.terminal;const int stage=explicit_construction_stage(int(q.target));
     if(p.state!=PS::completed||stage<0||stage==int(q.stage))return false;
     auto j=structuralWorkshops.find(stage);if(j==structuralWorkshops.end()||uint32_t(j->second.recipe)!=q.recipe||!structuralStockpiles.count(stage))return false;
     // Released leases retain a durable target-keyed physical claim even
     // during destruction or pending reconstruction. Never accept an
     // absent/initial-pending site as a previously completed member.
     int recipe=0,uid=0;
     int provenance=df_get_construction_provenance(this,t[0],t[1],t[2],&recipe,&uid);
     if(provenance<2||provenance>4||uint32_t(recipe)!=q.recipe||uid<=0)return false;
     auto alt=pos(stage);if(t[2]!=alt[2]||std::abs(t[0]-alt[0])+std::abs(t[1]-alt[1])!=1)return false;
    }else{++m.terminal;if(p.state!=PS::cancelled)return false;}
  }
  for(const auto& e:constructionProjects->records()){
   const auto& p=e.second;const auto& m=coverage[p.id];
   if(m.count!=p.targets.size()||(m.queued&&m.queued!=m.count)||(p.state==PS::cancelled&&m.terminal!=m.count))return false;
   if(p.state==PS::draft&&m.leased&&!constructionProjects->ready(p.id))return false;
   if(p.state==PS::active&&m.leased!=m.count)return false;
  }
  return true;
 }
 bool project_members_valid()const{
  if(!constructionProjects)return true;
  if(!strictRepairClaims||!generalReconstruction||!logisticsAudit||!shared_staging_valid())return false;
  for(const auto& e:constructionProjects->records()){
   const auto& p=e.second;if(!fortress::ConstructionProjects::owns(p.state))continue;
   auto request=shared_project(p.id);if(request&&request->state==fortress::SharedStagingRequests::State::queued)continue; // audit above forbids partially acquired groups
   for(size_t i=0;i<p.targets.size();++i){
    auto target=p.targets[i];int stage=explicit_construction_stage(int(target));if(stage<0)return false;
    auto j=structuralWorkshops.find(stage);
    if(j==structuralWorkshops.end()||uint32_t(j->second.recipe)!=p.recipe_at(i))return false;
    if(p.state==fortress::ConstructionProjects::State::draft){
     if(j->second.orders!=1||j->second.progress||builtKits.count(int(target))||surfaceKits.count(int(target))||columnKits.count(int(target))||pendingInfrastructureRepair.count(int(target)))return false;
     for(int id:hauling)if(id>=0&&items[id].destination==stage)return false;
    }
   }
  }
  return true;
 }
 bool explicit_construction_ownership_valid()const{
  for(const auto& e:constructionTargets){
   if(e.first<0||e.first>=int(tiles.size())||e.second<0||e.second>=int(tiles.size())||e.first==e.second)return false;
   auto job=structuralWorkshops.find(e.first);
   if(job==structuralWorkshops.end()||!is_construction(job->second.recipe)||!structuralStockpiles.count(e.first)||explicit_construction_stage(e.second)!=e.first)return false;
  }
  return true;
 }
 bool construction_owned(int target,int except=-1)const{for(const auto& e:structuralWorkshops)if(e.first!=except&&is_construction(e.second.recipe)&&construction_target(e.first)==target)return true;return false;}
 // Local support screening, not a structural stress solver. A bridge tile spans one cell between two banks.
 // Implicit directed support graph: each solid node depends on the solid immediately below.
 bool completed_column(int a)const{for(auto e:constructionTargets){if(e.second==a){auto w=structuralWorkshops.find(e.first);if(w!=structuralWorkshops.end()&&!w->second.orders&&w->second.recipe==14)return true;}}return false;}
 // Derived, bounded cache. Dependency revisions include examined empty frontier cells,
 // so adding a new anchor invalidates negative results as well as removing old anchors.
 struct GroundCacheEntry {bool grounded;std::vector<std::pair<int,uint64_t>> dependencies;};
 mutable std::map<int,GroundCacheEntry> groundCache;
 // Reverse index of cached foundation certificates by dependency chunk.
 mutable std::map<int,std::set<int>> groundDependents;
 mutable uint64_t groundReverseVisits=0;
 void erase_ground_certificate(int a)const{
  auto it=groundCache.find(a);if(it==groundCache.end())return;
  for(auto d:it->second.dependencies){auto rev=groundDependents.find(d.first);if(rev!=groundDependents.end()){rev->second.erase(a);if(rev->second.empty())groundDependents.erase(rev);}}
  groundCache.erase(it);
 }
 void invalidate_ground_chunk(int a)const{
  if(!staircaseSupport||a<0)return;
  int k=chunk(a);auto it=groundDependents.find(k);if(it==groundDependents.end())return;
  std::vector<int> affected(it->second.begin(),it->second.end());
  for(int q:affected){++groundReverseVisits;auto e=groundCache.find(q);if(e==groundCache.end())continue;
   bool stale=false;for(auto d:e->second.dependencies)if(d.first==k&&d.second!=tiles.revisions[k]){stale=true;break;}if(stale){erase_ground_certificate(q);++groundCacheInvalidations;}}
 }
 mutable size_t groundCacheDestroyedCount=0;
 mutable uint64_t groundCacheHits=0,groundCacheMisses=0,groundCacheInvalidations=0;
 bool graph_grounded_reference(int a,std::set<int>* dependencies=nullptr)const{
  auto eligible=[&](int n){if(n<0||n>=int(tiles.size()))return false;if(dependencies)dependencies->insert(chunk(n));return solid(n)&&!destroyedColumns.count(n);};
  if(!eligible(a))return false;
  std::set<int> seen{a};std::vector<int> pending{a};
  for(size_t i=0;i<pending.size();++i){int b=pending[i];if(pos(b)[2]==0)return true;auto ns=neighbors(b);for(int k=0;k<5;++k){int n=ns[k];if(eligible(n)&&seen.insert(n).second)pending.push_back(n);}}
  return false;
 }
 bool graph_grounded(int a,std::set<int>* dependencies=nullptr)const{
  if(a<0||a>=int(tiles.size()))return false;
  // Destruction markers can change before the associated terrain revision changes.
  if(groundCacheDestroyedCount!=destroyedColumns.size()){groundCache.clear();groundDependents.clear();groundCacheDestroyedCount=destroyedColumns.size();}
  auto it=groundCache.find(a);
  if(it!=groundCache.end()){
   bool valid=true;for(auto d:it->second.dependencies)if(tiles.revisions[d.first]!=d.second){valid=false;break;}
   if(valid){if(dependencies)for(auto d:it->second.dependencies)dependencies->insert(d.first);++groundCacheHits;return it->second.grounded;}
   ++groundCacheInvalidations;erase_ground_certificate(a);
  }
  ++groundCacheMisses;std::set<int> deps;
  // A continuous vertical column is a constructive proof of foundation support.
  // Only that path is needed for a positive certificate; if interrupted, retain
  // the complete reference search (including its negative frontier dependencies).
  bool result=false;
  for(int b=a;b>=0;b=neighbors(b)[4]){
   deps.insert(chunk(b));
   if(!solid(b)||destroyedColumns.count(b))break;
   if(pos(b)[2]==0){result=true;break;}
  }
  if(!result){deps.clear();result=graph_grounded_reference(a,&deps);}
  if(dependencies)dependencies->insert(deps.begin(),deps.end());
  GroundCacheEntry entry{result,{}};for(int k:deps)entry.dependencies.emplace_back(k,tiles.revisions[k]);
  if(groundCache.size()>=256)erase_ground_certificate(groundCache.begin()->first);
  auto inserted=groundCache.emplace(a,std::move(entry));
  if(staircaseSupport)for(auto d:inserted.first->second.dependencies)groundDependents[d.first].insert(a);
  return result;
 }
 bool foundation_connected(int a,std::set<int>* dependencies=nullptr)const{if(graphSupport)return graph_grounded(a,dependencies);if(!solid(a))return false;while(pos(a)[2]>0){a=neighbors(a)[4];if(!solid(a))return false;}return true;}
 // A positive direct foundation proof is allocation-free and equivalent
 // to the continuous vertical path checked by graph_grounded. Negative
 // results are inconclusive: the full graph may find a lateral anchor.
 // Optional operation-local deterministic accounting; no canonical state.
 // A charge is all-or-nothing. Deferred is sticky and not a negative proof.
 struct GlobalSupportBudget {
  size_t remaining,used=0;
  bool deferred=false;
  explicit GlobalSupportBudget(size_t limit):remaining(limit){}
  bool charge(size_t work=1)noexcept{
   if(deferred)return false;
   if(work>remaining){deferred=true;return false;}
   remaining-=work;used+=work;return true;
  }
 };
 static bool global_charge(GlobalSupportBudget* budget,size_t work=1)noexcept{return !budget||budget->charge(work);}
 bool direct_foundation_proof(int a,GlobalSupportBudget* budget=nullptr)const{
  if(!global_charge(budget))return false;
  if(a<0||a>=int(tiles.size()))return false;
  if(pos(a)[2]==0)return true;
  int b=neighbors(a)[4];
  if(!foundationSupport)return solid(b);
  for(;b>=0;b=neighbors(b)[4]){
   if(!global_charge(budget))return false;
   if(!solid(b)||destroyedColumns.count(b))return false;
   if(pos(b)[2]==0)return true;
  }
  return false;
 }
 bool direct_infrastructure_proof(int a,int recipe,GlobalSupportBudget* budget=nullptr)const{
  if(!global_charge(budget))return false;
  if(a<0||a>=int(tiles.size())||recipe<11||recipe>14||!graphSupport)return false;
  if(recipe!=13)return direct_foundation_proof(a,budget);
  if(bridge_span(a).first>=0)return false;
  auto ns=neighbors(a);
  auto bank=[&](int b){return b>=0&&!solid(b)&&direct_foundation_proof(b,budget);};
  return (bank(ns[0])&&bank(ns[1]))||(bank(ns[2])&&bank(ns[3]));
 }
 // Uncached FIFO traversal: -2 is unseen, -1 is the end of the
 // queue, and every other value is the next visited tile. A tile is
 // enqueued once. One array allocation, no STL growth or container
 // proxy allocation; scratch is never published to the world.
 // A status-aware transaction catches exhaustion at its origin, rather
 // than depending on unwinding through nested support predicates.
 static FE_GLOBAL_SUPPORT_NOINLINE int* allocate_global_support(size_t n,bool* failed){
  if(!failed)return new int[n]; // standalone throwing query contract
  if(*failed)return nullptr;
  try{return new int[n];}
  catch(const std::bad_alloc&){*failed=true;return nullptr;}
 }
 struct GlobalSupportFrontier {
  std::unique_ptr<int[]> links;
  int first=-1,last=-1;
  explicit GlobalSupportFrontier(size_t n,bool* failed):links(allocate_global_support(n,failed)){if(links)std::fill_n(links.get(),n,-2);}
  explicit operator bool()const noexcept{return bool(links);}
  bool unseen(int a)const noexcept{return links[a]==-2;}
  void push(int a)noexcept{links[a]=-1;if(last<0)first=a;else links[last]=a;last=a;}
  int next(int a)const noexcept{return links[a];}
 };
 // Caller-owned, transient continuation for a single grounded-solid query.
 // The caller must retain the same live world instance, serialize access,
 // and discard continuations before load/rollback/replacement. Not a save
 // field or a tick scheduler. Terrain revisions and exact destroyed-column
 // markers reject stale work across ordinary edits of that live world.
 enum class GlobalGroundingResult {deferred,supported,unsupported,failed,invalidated};
 struct GlobalGroundingContinuation {
  enum class Phase {fresh,vertical,allocate,initialize,search,terminal};
  Phase phase=Phase::fresh;
  GlobalGroundingResult result=GlobalGroundingResult::deferred;
  const DFWorld* owner=nullptr;
  uint64_t revision=0;
  size_t cells=0,initialized=0,visited=0;
  // Current production workshop limit is at most 256. Fail closed if a
  // future mode exceeds this guard rather than silently truncate markers.
  std::array<int,256> destroyed{};
  size_t destroyedCount=0;
  int target=-1,cursor=-1,tail=-1;
  std::unique_ptr<int[]> links;
  size_t scratch_bytes()const noexcept{return links?cells*sizeof(int):0;}
  GlobalGroundingResult finish(GlobalGroundingResult r)noexcept{
   links.reset();phase=Phase::terminal;result=r;return r;
  }
 };
 FE_GLOBAL_SUPPORT_NOINLINE GlobalGroundingResult resume_global_grounding(GlobalGroundingContinuation& state,int target,GlobalSupportBudget& budget)const{
  using Result=GlobalGroundingResult;using Phase=GlobalGroundingContinuation::Phase;
  if(state.phase!=Phase::fresh){
   // Always check before returning even a previously completed proof.
   if(state.owner!=this||state.target!=target||state.cells!=tiles.size()||state.revision!=tiles.mutationRevision||
      state.destroyedCount!=destroyedColumns.size()||!std::equal(destroyedColumns.begin(),destroyedColumns.end(),state.destroyed.begin()))
    return state.finish(Result::invalidated);
   if(state.phase==Phase::terminal)return state.result;
  }else{
   if(!budget.charge())return Result::deferred;
   state.owner=this;state.target=target;state.cells=tiles.size();state.revision=tiles.mutationRevision;
   state.destroyedCount=destroyedColumns.size();
   if(state.destroyedCount>state.destroyed.size()){
    // Keep the terminal guard safe on later calls.
    state.destroyedCount=0;return state.finish(Result::invalidated);
   }
   std::copy(destroyedColumns.begin(),destroyedColumns.end(),state.destroyed.begin());
   if(target<0||target>=int(state.cells)||!solid(target)||destroyedColumns.count(target))return state.finish(Result::unsupported);
   state.cursor=target;state.phase=Phase::vertical;
  }
  if(state.phase==Phase::vertical){
   while(state.cursor>=0){
    if(!budget.charge())return Result::deferred;
    int b=state.cursor;
    if(!solid(b)||destroyedColumns.count(b))break;
    if(pos(b)[2]==0)return state.finish(Result::supported);
    state.cursor=neighbors(b)[4];
   }
   state.phase=Phase::allocate;
  }
  if(state.phase==Phase::allocate){
   // Reserve raw (uninitialized) storage once; initialize in budget slices.
   // Allocation itself is a single admission unit, not a latency guarantee.
   if(!budget.charge())return Result::deferred;
   bool failed=false;state.links.reset(allocate_global_support(state.cells,&failed));
   if(failed||!state.links)return state.finish(Result::failed);
   state.phase=Phase::initialize;
  }
  if(state.phase==Phase::initialize){
   if(state.initialized<state.cells){
    if(budget.deferred||!budget.remaining){budget.charge();return Result::deferred;}
    const size_t count=std::min(budget.remaining,state.cells-state.initialized);
    if(!budget.charge(count))return Result::deferred;
    std::fill_n(state.links.get()+state.initialized,count,-2);state.initialized+=count;
    if(state.initialized<state.cells){budget.charge();return Result::deferred;}
   }
   state.cursor=state.tail=target;state.links[target]=-1;state.phase=Phase::search;
  }
  while(state.cursor>=0){
   if(!budget.charge())return Result::deferred;
   int b=state.cursor;++state.visited;
   if(pos(b)[2]==0)return state.finish(Result::supported);
   auto ns=neighbors(b);
   for(int k=0;k<5;++k){int v=ns[k];if(v>=0&&state.links[v]==-2&&solid(v)&&!destroyedColumns.count(v)){
    state.links[v]=-1;state.links[state.tail]=v;state.tail=v;
   }}
   state.cursor=state.links[b];
  }
  return state.finish(Result::unsupported);
 }
 // Resumable graph-mode infrastructure proof. A surface search visits only
 // completed workshop targets plus its candidate, so fixed storage replaces
 // the second dense frontier. One nested geological continuation at a time.
 // Same live-world / serialized access / discard-before-rollback contract
 // as GlobalGroundingContinuation. No canonical or persisted state.
 struct GlobalInfrastructureContinuation {
  using Result=GlobalGroundingResult;
  struct Anchor {int first=-2,second=-1;}; // -1 true, -2 false
  const DFWorld* owner=nullptr;
  uint64_t revision=0;size_t cells=0;
  int target=-1,recipe=0;
  bool started=false,terminal=false,automatic=false,nodeReady=false,registered=false;
  Result result=Result::deferred;
  std::array<std::pair<int,int>,256> completed{};
  std::array<std::pair<int,int>,bridgePlanLimit> spans{};
  std::array<int,256> deadColumns{},deadSurfaces{};
  size_t completedCount=0,spanCount=0,columnCount=0,surfaceCount=0;
  std::array<int,257> queue{};
  size_t head=0,count=0;
  std::array<Anchor,2*bridgeSpanLimit+3> anchors{};
  size_t anchorCount=0,anchorIndex=0;
  bool second=false;
  GlobalGroundingContinuation ground;
  size_t scratch_bytes()const noexcept{return ground.scratch_bytes();}
  Result finish(Result r)noexcept{ground.links.reset();terminal=true;result=r;return r;}
 };
 bool infrastructure_continuation_topology(GlobalInfrastructureContinuation& st,bool capture)const{
  if(!graphSupport||!foundationSupport||constructionTargets.size()>st.completed.size()||
     structuralWorkshops.size()>st.completed.size()||bridgePlans.size()>st.spans.size()||
     destroyedColumns.size()>st.deadColumns.size()||destroyedSurfaces.size()>st.deadSurfaces.size())return false;
  if(!capture&&(st.owner!=this||st.revision!=tiles.mutationRevision||st.cells!=tiles.size()||st.automatic!=automaticBridgeSpans||
     st.spanCount!=bridgePlans.size()||st.columnCount!=destroyedColumns.size()||st.surfaceCount!=destroyedSurfaces.size()))return false;
  size_t k=0;
  for(auto e:constructionTargets){
   auto w=structuralWorkshops.find(e.first);
   if(w==structuralWorkshops.end()||w->second.orders||w->second.recipe<11||w->second.recipe>14)continue;
   const std::pair<int,int> item{e.second,w->second.recipe};
   if(capture)st.completed[k]=item;
   else if(k>=st.completedCount||st.completed[k]!=item)return false;
   ++k;
  }
  if(!capture&&k!=st.completedCount)return false;
  if(capture){
   st.owner=this;st.revision=tiles.mutationRevision;st.cells=tiles.size();st.automatic=automaticBridgeSpans;
   st.completedCount=k;st.spanCount=bridgePlans.size();st.columnCount=destroyedColumns.size();st.surfaceCount=destroyedSurfaces.size();
   std::copy(bridgePlans.begin(),bridgePlans.end(),st.spans.begin());
   std::copy(destroyedColumns.begin(),destroyedColumns.end(),st.deadColumns.begin());
   std::copy(destroyedSurfaces.begin(),destroyedSurfaces.end(),st.deadSurfaces.begin());
   return true;
  }
  return std::equal(bridgePlans.begin(),bridgePlans.end(),st.spans.begin(),[](const auto& a,const auto& b){return a.first==b.first&&a.second==b.second;})&&
   std::equal(destroyedColumns.begin(),destroyedColumns.end(),st.deadColumns.begin())&&
   std::equal(destroyedSurfaces.begin(),destroyedSurfaces.end(),st.deadSurfaces.begin());
 }
 FE_GLOBAL_SUPPORT_NOINLINE GlobalGroundingResult resume_global_infrastructure(GlobalInfrastructureContinuation& st,int target,int recipe,GlobalSupportBudget& budget)const{
  using Result=GlobalGroundingResult;
  if(st.started){
   if(st.target!=target||st.recipe!=recipe||!infrastructure_continuation_topology(st,false))return st.finish(Result::invalidated);
   if(st.terminal)return st.result;
  }else{
   if(!budget.charge())return Result::deferred;
   st.started=true;st.target=target;st.recipe=recipe;
   if(!infrastructure_continuation_topology(st,true)||recipe<11||recipe>14)return st.finish(Result::invalidated);
   if(target<0||target>=int(tiles.size()))return st.finish(Result::unsupported);
   st.queue[0]=target;st.count=1;
  }
  auto root=[&](int a){return a<0?-2:pos(a)[2]==0?-1:neighbors(a)[4];};
  while(st.head<st.count){
   const int b=st.queue[st.head],r=st.head==0?recipe:constructed_surface(b);
   if(!st.nodeReady){
    if(!budget.charge())return Result::deferred;
    st.anchorCount=st.anchorIndex=0;st.second=false;st.registered=false;
    auto append=[&](int first,int second=-1){st.anchors[st.anchorCount++]={first,second};};
    auto span=r==13?bridge_span(b):std::pair<int,int>{-1,-1};
    if(span.first>=0){
     st.registered=true;int stride=0,length=0;
     if(!bridge_geometry(span.first,span.second,stride,length))return st.finish(Result::invalidated);
     auto bank=[&](int a){int below=neighbors(a)[4];if(below>=0&&!solid(a)&&!tiles[a].stairs&&solid(below))append(below);};
     auto pier=[&](int a){int below=neighbors(a)[4];if(automaticBridgeSpans&&below>=0&&completed_column(below)&&!destroyedColumns.count(below))bank(a);};
     pier(b);
     for(int direction:{-stride,stride})for(int a=b+direction;;a+=direction){
      if(a==(direction<0?span.first:span.second)){bank(a);break;}
      if(solid(a)||destroyedSurfaces.count(a)||constructed_surface(a)!=13)break;
      pier(a);
     }
    }else if(r==13){
     auto ns=neighbors(b);
     for(int k:{0,2})if(ns[k]>=0&&ns[k+1]>=0&&!solid(ns[k])&&!solid(ns[k+1]))append(root(ns[k]),root(ns[k+1]));
    }else append(root(b));
    st.nodeReady=true;
   }
   while(st.anchorIndex<st.anchorCount){
    const auto a=st.anchors[st.anchorIndex];
    const int q=st.second?a.second:a.first;
    Result res;
    if(q<0){if(!budget.charge())return Result::deferred;res=q==-1?Result::supported:Result::unsupported;}
    else res=resume_global_grounding(st.ground,q,budget);
    if(res==Result::deferred)return res;
    if(res==Result::failed||res==Result::invalidated)return st.finish(res);
    st.ground=GlobalGroundingContinuation{};
    if(res==Result::supported){
     if(st.second)return st.finish(Result::supported);
     st.second=true;continue;
    }
    ++st.anchorIndex;st.second=false;
   }
   // Registered segments are terminal branches in the reference surface
   // graph. Columns have no lateral surface traversal.
   if(!st.registered&&recipe!=14){
    auto ns=neighbors(b);
    for(int k=0;k<4;++k){
     int v=ns[k];if(v<0||solid(v)||destroyedSurfaces.count(v)||!constructed_surface(v))continue;
     if(std::find(st.queue.begin(),st.queue.begin()+st.count,v)!=st.queue.begin()+st.count)continue;
     if(st.count==st.queue.size())return st.finish(Result::invalidated);
     st.queue[st.count++]=v;
    }
   }
   ++st.head;st.nodeReady=false;
  }
  return st.finish(Result::unsupported);
 }
 FE_GLOBAL_SUPPORT_NOINLINE bool global_graph_grounded(int a,bool* failed=nullptr,GlobalSupportBudget* budget=nullptr)const{if((failed&&*failed)||!global_charge(budget))return false;
  if(a<0||a>=int(tiles.size())||!solid(a)||destroyedColumns.count(a))return false;
  for(int b=a;b>=0;b=neighbors(b)[4]){
   if(!global_charge(budget))return false;
   if(!solid(b)||destroyedColumns.count(b))break;
   if(pos(b)[2]==0)return true;
  }
  if(!global_charge(budget,tiles.size()))return false;
  GlobalSupportFrontier pending(tiles.size(),failed);if(!pending)return false;pending.push(a);
  for(int b=pending.first;b>=0;b=pending.next(b)){
   if(!global_charge(budget))return false;
   if(pos(b)[2]==0)return true;auto ns=neighbors(b);
   for(int k=0;k<5;++k){int n=ns[k];if(n>=0&&pending.unseen(n)&&solid(n)&&!destroyedColumns.count(n))pending.push(n);}
  }
  return false;
 }
 FE_GLOBAL_SUPPORT_NOINLINE bool global_foundation_connected(int a,bool* failed=nullptr,GlobalSupportBudget* budget=nullptr)const{if((failed&&*failed)||!global_charge(budget))return false;
  if(graphSupport)return global_graph_grounded(a,failed,budget);
  if(!solid(a))return false;
  while(pos(a)[2]>0){if(!global_charge(budget))return false;a=neighbors(a)[4];if(!solid(a))return false;}
  return true;
 }
 FE_GLOBAL_SUPPORT_NOINLINE bool global_bridge_segment_supported(int target,bool* failed=nullptr,GlobalSupportBudget* budget=nullptr)const{if((failed&&*failed)||!global_charge(budget))return false;
  auto e=bridge_span(target);int stride=0,length=0;if(!bridge_geometry(e.first,e.second,stride,length))return false;
  auto bank=[&](int a){int below=neighbors(a)[4];return below>=0&&!solid(a)&&!tiles[a].stairs&&solid(below)&&global_foundation_connected(below,failed,budget);};
  auto pier=[&](int a){int below=neighbors(a)[4];return automaticBridgeSpans&&below>=0&&completed_column(below)&&!destroyedColumns.count(below)&&bank(a);};
  if(pier(target))return true;
  if((failed&&*failed)||(budget&&budget->deferred))return false;
  for(int direction:{-stride,stride})for(int a=target+direction;;a+=direction){
   if(!global_charge(budget))return false;
   if(a==(direction<0?e.first:e.second)){if(bank(a))return true;if((failed&&*failed)||(budget&&budget->deferred))return false;break;}
   if(solid(a)||destroyedSurfaces.count(a)||constructed_surface(a)!=13)break;
   if(pier(a))return true;if((failed&&*failed)||(budget&&budget->deferred))return false;
  }
  return false;
 }
 FE_GLOBAL_SUPPORT_NOINLINE bool global_infrastructure_supported(int a,int recipe,bool* failed=nullptr,GlobalSupportBudget* budget=nullptr)const{if((failed&&*failed)||!global_charge(budget))return false;
  if(a<0||a>=int(tiles.size()))return false;
  if(recipe==13&&bridge_span(a).first>=0)return global_bridge_segment_supported(a,failed,budget);
  if(direct_infrastructure_proof(a,recipe,budget))return !(budget&&budget->deferred);
  if(budget&&budget->deferred)return false;
  auto grounded=[&](int b){return !(failed&&*failed)&&global_charge(budget)&&b>=0&&(pos(b)[2]==0||(foundationSupport?global_foundation_connected(neighbors(b)[4],failed,budget):solid(neighbors(b)[4])));};
  auto anchor=[&](int b,int r){auto ns=neighbors(b);if(r!=13)return grounded(b);return (grounded(ns[0])&&grounded(ns[1])&&!solid(ns[0])&&!solid(ns[1]))||(grounded(ns[2])&&grounded(ns[3])&&!solid(ns[2])&&!solid(ns[3]));};
  if(graphSupport&&recipe>=11&&recipe<=13){
   // As in the reference graph, the candidate itself may not yet exist.
   // Try its anchor before allocating the lateral surface search.
   if(anchor(a,recipe))return true;
   if((failed&&*failed)||!global_charge(budget,tiles.size()))return false;
   GlobalSupportFrontier pending(tiles.size(),failed);if(!pending)return false;pending.push(a);
   for(int b=pending.first;b>=0;b=pending.next(b)){
    if(!global_charge(budget))return false;
    int r=b==a?recipe:constructed_surface(b);
    if(r==13&&bridge_span(b).first>=0){if(global_bridge_segment_supported(b,failed,budget))return true;if((failed&&*failed)||(budget&&budget->deferred))return false;continue;}
    if(b!=a&&anchor(b,r))return true;
    if((failed&&*failed)||(budget&&budget->deferred))return false;
    auto ns=neighbors(b);for(int k=0;k<4;++k){int v=ns[k];if(v>=0&&pending.unseen(v)&&!solid(v)&&!destroyedSurfaces.count(v)&&constructed_surface(v))pending.push(v);}
   }
   return false;
  }
  if(recipe==13){auto ns=neighbors(a);return (grounded(ns[0])&&grounded(ns[1])&&(fluidEnabled?!solid(ns[0]):pass(ns[0]))&&(fluidEnabled?!solid(ns[1]):pass(ns[1])))||(grounded(ns[2])&&grounded(ns[3])&&(fluidEnabled?!solid(ns[2]):pass(ns[2]))&&(fluidEnabled?!solid(ns[3]):pass(ns[3])));}
  return grounded(a);
 }
 bool infrastructure_supported(int a,int recipe,std::set<int>* deps=nullptr)const{if(a<0||a>=int(tiles.size()))return false;
  if(recipe==13&&bridge_span(a).first>=0)return bridge_segment_supported(a,deps);auto touch=[&](int b){if(deps&&b>=0)deps->insert(chunk(b));};touch(a);auto ns=neighbors(a);auto grounded=[&](int b){touch(b);if(b>=0)touch(neighbors(b)[4]);return b>=0&&(pos(b)[2]==0||(foundationSupport?foundation_connected(neighbors(b)[4],deps):solid(neighbors(b)[4])));};if(graphSupport&&recipe>=11&&recipe<=13){auto anchor=[&](int b,int r){auto n=neighbors(b);if(r!=13)return grounded(b);return (grounded(n[0])&&grounded(n[1])&&!solid(n[0])&&!solid(n[1]))||(grounded(n[2])&&grounded(n[3])&&!solid(n[2])&&!solid(n[3]));};std::set<int> seen{a};std::vector<int> q{a};for(size_t i=0;i<q.size();++i){int b=q[i];touch(b);int r=b==a?recipe:constructed_surface(b);if(r==13&&bridge_span(b).first>=0){if(bridge_segment_supported(b,deps))return true;continue;}if(anchor(b,r))return true;auto n=neighbors(b);for(int k=0;k<4;++k){int v=n[k];touch(v);if(v>=0&&!solid(v)&&!destroyedSurfaces.count(v)&&constructed_surface(v)&&seen.insert(v).second)q.push_back(v);}}return false;}if(recipe==13)return (grounded(ns[0])&&grounded(ns[1])&&(fluidEnabled?!solid(ns[0]):pass(ns[0]))&&(fluidEnabled?!solid(ns[1]):pass(ns[1])))||(grounded(ns[2])&&grounded(ns[3])&&(fluidEnabled?!solid(ns[2]):pass(ns[2]))&&(fluidEnabled?!solid(ns[3]):pass(ns[3])));return grounded(a);}
 // Load is carried by a continuous stack of physical stairs or grounded solid.
 // Primitive stairs are access aids rather than structural anchors.
 bool staircase_supported(int a,std::set<int>* deps=nullptr)const{
  if(a<0||a>=int(tiles.size()))return false;
  if(deps)deps->insert(chunk(a));
  while(pos(a)[2]>0){int b=neighbors(a)[4];if(deps)deps->insert(chunk(b));if(solid(b))return graph_grounded(b,deps);
   auto k=builtKits.find(b);if(k==builtKits.end()||k->second.destroyed||tiles[b].stairs<2)return false;a=b;}
  return true;
 }
 FE_GLOBAL_SUPPORT_NOINLINE bool global_staircase_supported(int a,bool* failed=nullptr,GlobalSupportBudget* budget=nullptr)const{if((failed&&*failed)||!global_charge(budget))return false;
  if(a<0||a>=int(tiles.size()))return false;
  while(pos(a)[2]>0){if(!global_charge(budget))return false;int b=neighbors(a)[4];if(solid(b))return global_graph_grounded(b,failed,budget);
   auto k=builtKits.find(b);if(k==builtKits.end()||k->second.destroyed||tiles[b].stairs<2)return false;a=b;}
  return true;
 }
 // Persistent positive AND negative support certificates for pending construction.
 // Keep direct terrain and physical clearance checks live; support graph dependency
 // revisions cover examined anchors and negative search frontiers.
 struct PendingSupport {int recipe,target;bool supported;size_t deadColumns,deadSurfaces;std::vector<std::pair<int,uint64_t>> dependencies;};
 mutable std::map<int,PendingSupport> pendingSupport;
 mutable uint64_t pendingSupportHits=0,pendingSupportChecks=0;
 bool pending_construction_supported(int staging,int a,int recipe)const{
  auto evaluate=[&](std::set<int>* deps){if(reconstructionPolicy&&recipe==7){auto k=builtKits.find(a);if(k!=builtKits.end()&&k->second.destroyed)return pos(a)[2]==0||graph_grounded(neighbors(a)[4],deps);}return recipe<11?(!staircaseSupport||recipe<8||staircase_supported(a,deps)):infrastructure_supported(a,recipe,deps);};
  if(!componentReadinessScheduling||!graphSupport||!foundationSupport||!staircaseSupport||recipe<8)return evaluate(nullptr);
  auto it=pendingSupport.find(staging);
  if(it!=pendingSupport.end()){
   const auto& cert=it->second;bool valid=cert.recipe==recipe&&cert.target==a&&cert.deadColumns==destroyedColumns.size()&&cert.deadSurfaces==destroyedSurfaces.size();
   if(valid)for(auto d:cert.dependencies)if(tiles.revisions[d.first]!=d.second){valid=false;break;}
   if(valid){++pendingSupportHits;return cert.supported;}
  }
  ++pendingSupportChecks;std::set<int> deps;deps.insert(chunk(a));bool result=evaluate(&deps);
  PendingSupport cert{recipe,a,result,destroyedColumns.size(),destroyedSurfaces.size(),{}};
  for(int k:deps)cert.dependencies.emplace_back(k,tiles.revisions[k]);
  // Bound stale staging-key history; cold queries reconstruct from authority.
  if(pendingSupport.size()>=256&&it==pendingSupport.end())pendingSupport.erase(pendingSupport.begin());
  pendingSupport.insert_or_assign(staging,std::move(cert));return result;
 }
 bool construction_terrain_clear(int staging)const{int a=construction_target(staging);auto ws=structuralWorkshops.find(staging);return (ws==structuralWorkshops.end()||!salvage_ledge_geometry(a,staging,ws->second.recipe)||salvage_ledge_safe(a,staging))&&pass(a)&&(!coupledHeat||!unsafe_heat(a))&&(!(coupledHeat&&phaseEnabled)||(!steam[a]&&(!coupledMagma||!rock[a])))&&!tiles[a].stairs&&!tiles[a].water&&(!structuralStockpiles.count(a)||(ws!=structuralWorkshops.end()&&ws->second.recipe==13&&bridge_stage_site(a)))&&(ws==structuralWorkshops.end()||pending_construction_supported(staging,a,ws->second.recipe));}
 bool construction_items_clear(int staging)const{auto it=itemsByTile.find(construction_target(staging));return it==itemsByTile.end()||it->second.empty();}
 bool construction_clear(int staging)const{return construction_terrain_clear(staging)&&construction_items_clear(staging);}
 void drop_haul(size_t i,uint32_t reason=1){int id=hauling[i];if(id<0)return;log_phase(i,4,reason);auto& item=items[id];release_smelt(item.destination);
  if(item.destination==kitchen)kitchenProgress=0;auto ws=structuralWorkshops.find(item.destination);if(ws!=structuralWorkshops.end()){ws->second.progress=0;ws->second.activeAuto=false;}
  if(item.state==2){auto& d=dwarves[i];int a=index(d.x,d.y,d.z);if(structuralHauling)relocate_structural_item(id,a);else item.tile=a;}
  if(!structuralHauling||(structuralStockpiles.count(item.destination)&&pass(item.destination)))free_destination_insert(item.destination);trace_reservation(id,item.destination,item.storedInput&&structuralStockpiles.count(item.tile)?3:0,0,-1);item.state=item.storedInput&&structuralStockpiles.count(item.tile)?3:0;item.storedInput=false;item.worker=0;item.destination=-1;if((!unrestrictedFluid&&!structuralHauling)||pass(items[id].tile)){if(item.state==0)looseItems.insert(id);material_insert(items[id].type,id);}hauling[i]=-1;routes[i].reset();if(gravityMaterialDelivery&&deliveryKit==id)clear_gravity_delivery();
 }
 // Reconcile assignments before rescue or worker decisions without creating items.
 void reconcile_hauling(){if(!resilientLogistics)return;for(size_t i=0;i<hauling.size();++i){if(hauling[i]<0)continue;const auto& d=dwarves[i];const auto& v=items[hauling[i]];int a=index(d.x,d.y,d.z);bool heldDisconnected=false;if(surfaceNavigation){auto held=smeltHeld.equal_range(v.destination);for(auto h=held.first;h!=held.second;++h){if(!connected(items[h->second].tile,v.destination)){heldDisconnected=true;break;}}}if(!d.health||(burial&&burial->buried(uint32_t(i+1)))||!pass(a)||!pass(v.tile)||!pass(v.destination)||!structuralStockpiles.count(v.destination)||heldDisconnected||(surfaceNavigation&&(!connected(a,v.tile)||!connected(v.tile,v.destination))))drop_haul(i,!d.health?4:(burial&&burial->buried(uint32_t(i+1)))?3:1);}}
 // A registered span may use a physical column immediately under a bank
 // or an interior deck cell. Geometry persists during a disaster, so the
 // association must not depend on the column currently being supported.
 bool bridge_column_site(int site)const{
  if(site<0||site>=int(tiles.size()))return false;
  const int above=neighbors(site)[5];if(above<0)return false;
  for(const auto& plan:bridgePlans){int stride=0,length=0;
   if(bridge_geometry(plan.first,plan.second,stride,length)&&above>=plan.first&&above<=plan.second&&(above-plan.first)%stride==0)return true;
  }
  return false;
 }
 // Recovery ownership is derived from authoritative bridge provenance, not
 // from a second inventory or a transient worker reservation. Ordinary clearance
 // and stockpile transport may still move a protected kit.
 // The existing provenance records are the authoritative claim ledger.
 // Suppression retains the claim; permanent abandonment erases provenance.
 int strict_repair_original(int target)const{
  if(target<0)return -1;
  auto b=builtKits.find(target);if(b!=builtKits.end()&&b->second.destroyed)return b->second.item;
  auto p=pendingInfrastructureRepair.find(target);if(p!=pendingInfrastructureRepair.end())return p->second;
  if(destroyedColumns.count(target)){auto k=columnKits.find(target);if(k!=columnKits.end())return k->second;}
  if(destroyedSurfaces.count(target)){auto k=surfaceKits.find(target);if(k!=surfaceKits.end())return k->second;}
  return -1;
 }
 bool strict_repair_kit_blocked(int candidate,int staging)const{
  if(!strictRepairClaims||items[candidate].type!=4)return false;
  auto stage=constructionTargets.find(staging);
  int target=stage==constructionTargets.end()?-1:stage->second;
  int original=strict_repair_original(target);
  if(original>=0&&candidate!=original)return true; // no spare substitution
  for(auto e:builtKits)if(e.second.destroyed&&e.second.item==candidate&&e.first!=target)return true;
  for(auto e:pendingInfrastructureRepair)if(e.second==candidate&&e.first!=target)return true;
  // Iterate destroyed records, not the entire installed infrastructure inventory.
  for(int a:destroyedColumns)if(a!=target){auto k=columnKits.find(a);if(k!=columnKits.end()&&k->second==candidate)return true;}
  for(int a:destroyedSurfaces)if(a!=target){auto k=surfaceKits.find(a);if(k!=surfaceKits.end()&&k->second==candidate)return true;}
  return false;
 }
 bool strict_repair_claims_valid()const{
  if(!strictRepairClaims)return true;
  if(!generalReconstruction||!builtKitProvenance||!logisticsAudit)return false;
  for(const auto& job:structuralWorkshops)if(is_construction(job.second.recipe)&&!constructionTargets.count(job.first))return false;
  std::set<int> ids,sites;
  auto check=[&](int target,int id){
   if(target<0||target>=int(tiles.size())||id<0||id>=int(items.size())||!ids.insert(id).second||!sites.insert(target).second)return false;
   const auto& v=items[id];if(v.type!=4||v.state<0||v.state>3||reconstruction_stage(target)<0)return false;
   if((v.state==1||v.state==2)&&structuralWorkshops.count(v.destination)){
    auto stage=constructionTargets.find(v.destination);if(stage==constructionTargets.end()||stage->second!=target)return false;
   }
   return true;
  };
  for(auto e:builtKits)if(e.second.destroyed&&!check(e.first,e.second.item))return false;
  for(auto e:pendingInfrastructureRepair)if(!check(e.first,e.second))return false;
  for(auto a:destroyedColumns){auto k=columnKits.find(a);if(k==columnKits.end()||!check(a,k->second))return false;}
  for(auto a:destroyedSurfaces){auto k=surfaceKits.find(a);if(k==surfaceKits.end()||!check(a,k->second))return false;}
  if(!strict_terrain_claim_valid(terrainAccessDig)||(concurrentTerrainRecovery&&!strict_terrain_claim_valid(secondaryTerrainDig)))return false;
  return true;
 }
 bool bridge_provenance_kit_blocked(int candidate,int staging)const{
  if(strict_repair_kit_blocked(candidate,staging))return true;
  if(!automaticBridgeSpans||!generalReconstruction||items[candidate].type!=4)return false;
  if(salvage_kit_blocked(candidate,staging))return true;
  const int target=construction_target(staging);
  for(const auto& plan:bridgePlans){int stride=0,length=0;
   if(!bridge_geometry(plan.first,plan.second,stride,length))continue;
   for(int site=plan.first;site<=plan.second;site+=stride){
    if(site!=target&&site!=plan.first&&site!=plan.second){
     auto pending=pendingInfrastructureRepair.find(site);
     if(pending!=pendingInfrastructureRepair.end()&&pending->second==candidate)return true;
     if(destroyedSurfaces.count(site)){auto kit=surfaceKits.find(site);
      if(kit!=surfaceKits.end()&&kit->second==candidate)return true;}
    }
    const int below=neighbors(site)[4];
    if(below<0||below==target)continue;
    // Pending repair records are also used by floors, stairs and bridges.
    // Only a physical column under the span owns a support-material claim.
    auto pending=pendingInfrastructureRepair.find(below);
    if(pending!=pendingInfrastructureRepair.end()&&pending->second==candidate){
     int stage=reconstruction_stage(below);
     if(stage>=0&&structuralWorkshops.at(stage).recipe==14)return true;
    }
    if(destroyedColumns.count(below)){auto kit=columnKits.find(below);
     if(kit!=columnKits.end()&&kit->second==candidate)return true;}
   }
  }
  return false;
 }
 // Only active spans with actual destroyed or pending physical provenance
 // can claim the emergency spare floor. A new incomplete span is not a disaster.
 bool bridge_disaster_pending()const{
  for(auto plan:bridgePlans){if(bridge_intent(plan.first)!=0)continue;int stride=0,length=0;
   if(!bridge_geometry(plan.first,plan.second,stride,length))continue;
   for(int a=plan.first;a<=plan.second;a+=stride){int below=neighbors(a)[4];
    if((a!=plan.first&&a!=plan.second&&(destroyedSurfaces.count(a)||pendingInfrastructureRepair.count(a)))||destroyedColumns.count(below))return true;
    if(pendingInfrastructureRepair.count(below)){int stage=reconstruction_stage(below);if(stage>=0&&structuralWorkshops.at(stage).recipe==14)return true;}
   }
  }return false;
 }
 bool bridge_kit_for_other_job(int candidate,int staging){
  if(pinnedGoalRecovery&&(pinnedTerrainKit>=0||deferredTerrainKit>=0||secondaryPinnedKit>=0||secondaryDeferredKit>=0)&&staging>=0){
   auto owner=surfaceKits.find(construction_target(staging));
   auto pending=pendingInfrastructureRepair.find(construction_target(staging));
   for(int protectedKit:{pinnedTerrainKit,deferredTerrainKit,secondaryPinnedKit,secondaryDeferredKit})if(protectedKit>=0&&candidate!=protectedKit&&terrain_goal_pending(protectedKit)&&((owner!=surfaceKits.end()&&owner->second==protectedKit)||(pending!=pendingInfrastructureRepair.end()&&pending->second==protectedKit)))return true;
  }
  if(terrain_project_kit(candidate))return true;
  if(bridge_provenance_kit_blocked(candidate,staging))return true;
  if(!survivableBridgeRecovery||items[candidate].type!=4||salvageProject.lower>=0||!bridge_disaster_pending())return false;
  // Existing original repair claims, free candidate ledges and ordinary
  // transport are not spare consumption. Preserve the last two unclaimed
  // available kits for access publication until a project owns its pair.
  auto job=structuralWorkshops.find(staging);if(job==structuralWorkshops.end()||!is_construction(job->second.recipe))return false;
  if(bridge_provenance_kit_blocked(candidate,-1))return false;
  unsigned spare=0;for(int id:materialAvailable[4])if(!bridge_provenance_kit_blocked(id,-1)&&(!componentBridgeRecovery||(!unsafe_item_source(id)&&connected(items[candidate].tile,items[id].tile)))&&++spare>2)return false;
  return true;
 }
 bool access_worker_deferred(int kit,int stage,size_t worker){
  if(!accessReassignment||salvageProject.lower<0||(kit!=salvageProject.kit1&&kit!=salvageProject.kit2))return false;
  for(auto h:cancelledAccessHauls)if(h.kit==kit&&h.worker==dwarves[worker].id&&s.tick-h.tick<40){
   for(size_t j=0;j<dwarves.size();++j){const auto& d=dwarves[j];if(j==worker||!d.health||hauling[j]>=0||(burial&&burial->buried(d.id))||demolition_rescue_reserved(d.id)||(exhaustionRecovery&&(tasks[j].target>=0||building[j]>=0||nutrition[j]>=0)))continue;int a=index(d.x,d.y,d.z);if(!unsafe_heat(a)&&connected(a,items[kit].tile)&&connected(a,stage))return true;}
  }return false;
 }
 bool scoped_access_kit(int id)const{return exhaustionRecovery&&salvageProject.lower>=0&&(id==salvageProject.kit1||id==salvageProject.kit2);}
 void reservation_preflight_failed(){portalCandidates.clear();local.clear();components.clear();boundary.clear();regions.clear();dirtyChunks.clear();connectivityDirty=true;groundCache.clear();groundDependents.clear();pendingSupport.clear();destinationIndexValid=false;workshopComponentValid=false;invalidate_material_index();}
 void commit_single_reservation(size_t i,int candidate,int b){
  auto& v=items[candidate];if(v.state==3){v.storedInput=true;extendedCrafting=true;}
  trace_reservation(candidate,b,1,dwarves[i].id,b);v.state=1;v.worker=dwarves[i].id;v.destination=b;freeStockpiles.erase(b);looseItems.erase(candidate);materialAvailable[v.type].erase(candidate);hauling[i]=candidate;
  destinationIndexValid=false;pendingFreeValid=false;workshopComponentValid=false;invalidate_material_index();log_begin(i,candidate);
 }
 int reserve_access_assignment(size_t i,int a){
  if(!exhaustionRecovery||salvageProject.lower<0||hauling[i]>=0||!dwarves[i].health||tasks[i].target>=0||building[i]>=0||nutrition[i]>=0)return -1;
  const auto p=salvageProject;
  try{for(auto demand:{std::make_pair(p.kit1,p.first),std::make_pair(p.kit2,p.second)}){
   int id=demand.first,b=demand.second;if(id<0||b<0||!freeStockpiles.count(b)||!materialAvailable[4].count(id))continue;
   auto job=structuralWorkshops.find(b);if(job==structuralWorkshops.end()||!job->second.orders||(job->second.recipe!=8&&job->second.recipe!=9)||!construction_terrain_clear(b)||!construction_items_clear(b))continue;
   const auto& v=items[id];if((v.state!=0&&v.state!=3)||unsafe_item_source(id)||bridge_kit_for_other_job(id,b)||access_worker_deferred(id,b,i))continue;
   std::vector<int> path;DFRouteStats first{},second{};if(safe_route(a,v.tile,4096,path,first,true)||safe_route(v.tile,b,4096,path,second,true))continue;
   commit_single_reservation(i,id,b);job->second.activeAuto=false;return id;
  }}catch(...){reservation_preflight_failed();throw;}return -1;
 }
 // A delivery uses an ordinary exclusively reserved haul to a grounded ledge.
 // The adjacent shaft is only a release point, never a walking destination.
 int delivery_landing(size_t i,int stage,int shaft,bool proposed=false){
  if(!gravityMaterialDelivery||!surfaceGravity||!bridge_disaster_pending()||salvageProject.lower>=0||!salvage_open(stage)||!walkable(stage)||(!proposed&&!structuralStockpiles.count(stage))||structuralWorkshops.count(stage)||stage==kitchen||autonomousClearance.count(stage)||construction_owned(stage)||tiles[stage].stairs||bridge_footprint(stage)||bridge_column_site(stage)||salvage_reserved(stage))return -1;
  if(proposed&&(structuralStockpiles.count(stage)||itemsByTile.count(stage)||!staircase_supported(stage)))return -1;
  auto ns=neighbors(stage);if(std::find(ns.begin(),ns.begin()+4,shaft)==ns.begin()+4||shaft<0||!salvage_open(shaft)||walkable(shaft)||tiles[shaft].stairs||construction_owned(shaft)||structuralStockpiles.count(shaft)||bridge_footprint(shaft)||bridge_column_site(shaft)||salvage_reserved(shaft)||itemsByTile.count(shaft))return -1;
  int landing=gravity_landing(shaft);if(landing<0||landing==shaft||pos(shaft)[2]!=pos(landing)[2]+1||!salvage_open(landing)||!walkable(landing)||tiles[landing].stairs||construction_owned(landing)||bridge_footprint(landing)||bridge_column_site(landing)||salvage_reserved(landing))return -1;
  for(const auto& d:dwarves)if(d.health){int a=index(d.x,d.y,d.z);if(a==landing||a==shaft||gravity_landing(a)==landing)return -1;}
  // At full clearance capacity a dry, unreserved temporary cell may
  // already contain an ordinary stored ore. A falling kit remains loose;
  // it neither takes that storage slot nor changes the ore's ownership.
  bool occupiedBuffer=structuralStockpiles.count(landing)!=0;
  if(occupiedBuffer&&(!autonomousClearance.count(landing)||freeStockpiles.count(landing)||structuralWorkshops.count(landing)||landing==kitchen))return -1;
  for(const auto& v:items)if((v.state==1||v.state==2||v.state==9||v.state==13)&&(v.tile==landing||v.destination==landing))return -1;
  bool ore=false;auto contents=itemsByTile.find(landing);if(contents!=itemsByTile.end())for(int id:contents->second){const auto& v=items[id];
   if(occupiedBuffer&&v.type==2&&v.state==3&&!v.worker&&materialAvailable[2].count(id)&&!unsafe_item_source(id)){if(ore)return -1;ore=true;continue;}
   if(v.type!=4||v.state!=0||terrain_project_kit(id)||bridge_provenance_kit_blocked(id,-1)||unsafe_item_source(id))return -1;
  }if(occupiedBuffer&&!ore)return -1;
  // Require a live isolated recipient with a stranded original repair and
  // fewer than two locally available spares; never feed a connected worker.
  for(size_t j=0;j<dwarves.size();++j){const auto& d=dwarves[j];if(j==i||!d.health||(burial&&burial->buried(d.id)))continue;int a=index(d.x,d.y,d.z);if(connected(stage,a)||!connected(a,landing))continue;
   std::vector<int> path;DFRouteStats stats{};if(safe_route(a,landing,4096,path,stats,true))continue;
   bool demand=false;auto stranded=[&](int target,int id){const auto& v=items[id];if((v.state!=0&&v.state!=3)||!connected(a,v.tile))return false;int b=reconstruction_stage(target);if(b>=0)return !connected(a,b);auto span=bridge_span(target);return span.first>=0&&!connected(a,span.first)&&!connected(a,span.second);};
   for(auto claim:pendingInfrastructureRepair)if(stranded(claim.first,claim.second)){demand=true;break;}
   if(!demand)for(int target:destroyedSurfaces){auto k=surfaceKits.find(target);if(k!=surfaceKits.end()&&stranded(target,k->second)){demand=true;break;}}
   if(!demand)continue;unsigned spare=0;for(int id:materialAvailable[4])if(!bridge_provenance_kit_blocked(id,-1)&&!unsafe_item_source(id)&&connected(a,items[id].tile))++spare;
   if(spare<2)return landing;
  }return -1;
 }
 void clear_gravity_delivery() noexcept{
  if(deliveryTemporaryStage>=0){int stage=deliveryTemporaryStage;freeStockpiles.erase(stage);structuralStockpiles.erase(stage);destinationIndexValid=false;clearanceIndexValid=false;structural_restart();}
  deliveryKit=deliveryShaft=deliveryTemporaryStage=-1;
 }
 int reserve_gravity_delivery(size_t i,int a){
  if(!gravityMaterialDelivery||deliveryKit>=0||hauling[i]>=0||!dwarves[i].health||salvageProject.lower>=0||!bridge_disaster_pending())return -1;
  try{
   auto attempt=[&](int stage,bool proposed){if(!connected(a,stage))return -1;for(int shaft:neighbors(stage)){if(delivery_landing(i,stage,shaft,proposed)<0)continue;
    for(int id:materialAvailable[4]){const auto& v=items[id];if((v.state!=0&&v.state!=3)||terrain_project_kit(id)||bridge_provenance_kit_blocked(id,-1)||unsafe_item_source(id)||!connected(a,v.tile))continue;
     std::vector<int> path;DFRouteStats first{},second{};if(safe_route(a,v.tile,4096,path,first,true)||safe_route(v.tile,stage,4096,path,second,true))continue;
     // Only fallible authoritative publication precedes the nonallocating reservation commit.
     if(proposed){if(!structuralStockpiles.insert(stage).second)continue;deliveryTemporaryStage=stage;structural_restart();}
     commit_single_reservation(i,id,stage);deliveryKit=id;deliveryShaft=shaft;return id;
    }
   }return -1;};
   for(int stage:freeStockpiles){int id=attempt(stage,false);if(id>=0)return id;}
   // At most one private, reserved ledge exists. Search a bounded neighbourhood
   // of accessible spare kits (no free-stockpile or clearance-cap dependency).
   std::set<int> examined;for(int id:materialAvailable[4]){const auto& v=items[id];if(bridge_provenance_kit_blocked(id,-1)||unsafe_item_source(id)||!connected(a,v.tile))continue;auto p=pos(v.tile);
    for(int radius=0;radius<=16;++radius)for(int dy=-radius;dy<=radius;++dy)for(int dx=-radius;dx<=radius;++dx){if(std::abs(dx)+std::abs(dy)!=radius)continue;int stage=index(p[0]+dx,p[1]+dy,p[2]);if(stage<0||!examined.insert(stage).second||!walkable(stage)||structuralStockpiles.count(stage))continue;int result=attempt(stage,true);if(result>=0)return result;}
   }
  }catch(...){reservation_preflight_failed();throw;}return -1;
 }
 bool finish_gravity_delivery(size_t i,int stage){
  int id=hauling[i];if(!gravityMaterialDelivery||id<0||id!=deliveryKit)return false;
  const auto& d=dwarves[i];const auto& kit=items[id];if(kit.state!=2||kit.destination!=stage||kit.tile!=stage||index(d.x,d.y,d.z)!=stage)return false;
  int shaft=deliveryShaft,landing=-1;try{landing=delivery_landing(i,stage,shaft);}catch(...){reservation_preflight_failed();throw;}
  if(landing<0){if(deliveryTemporaryStage>=0){drop_haul(i);return true;}clear_gravity_delivery();return false;} // ordinary reserved storage fallback
  DFWorld backup(*this);
  backup.tiles.changedChunks.reserve(tiles.changedChunks.capacity());backup.tiles.accessChangedChunks.reserve(tiles.accessChangedChunks.capacity());backup.tiles.wakeTiles.reserve(tiles.wakeTiles.capacity());backup.structuralFrontier.reserve(structuralFrontier.capacity());backup.structuralEvents.reserve(structuralEvents.capacity());backup.corridorDigs.reserve(corridorDigs.capacity());backup.generalDigs.reserve(generalDigs.capacity());
  try{ // release sideways, then apply the existing gravity landing rule
   relocate_structural_item(id,shaft);relocate_structural_item(id,landing);
   auto& v=items[id];trace_reservation(id,stage,0,0,-1);v.state=0;v.worker=0;v.destination=-1;v.storedInput=false;refresh_structural_items(landing);
   if(deliveryTemporaryStage<0)free_destination_insert(stage);log_phase(i,3);hauling[i]=-1;clear_gravity_delivery();return true;
  }catch(...){*this=std::move(backup);throw;}
 }
 bool gravity_delivery_valid()const{
  if(deliveryKit<0)return deliveryShaft==-1&&deliveryTemporaryStage==-1;
  if(!gravityMaterialDelivery||deliveryKit>=int(items.size())||deliveryShaft<0||deliveryShaft>=int(tiles.size()))return false;
  const auto& v=items[deliveryKit];if(v.type!=4||(v.state!=1&&v.state!=2)||v.worker<=0||v.worker>int(hauling.size())||hauling[v.worker-1]!=deliveryKit||v.destination<0||v.destination>=int(tiles.size())||!structuralStockpiles.count(v.destination)||structuralWorkshops.count(v.destination)||v.destination==kitchen||bridge_provenance_kit_blocked(deliveryKit,-1))return false;
  if(deliveryTemporaryStage!=-1&&(deliveryTemporaryStage!=v.destination||autonomousClearance.count(v.destination)))return false;auto ns=neighbors(v.destination);return std::find(ns.begin(),ns.begin()+4,deliveryShaft)!=ns.begin()+4;
 }
 // A repair kit can itself obstruct its target. Route it directly into
 // its existing construction reservation when pickup alone clears the site.
 // Strict mode generalizes the qualified bridge-column path to every explicit
 // repair recipe: no intermediate ordinary stockpile or substitute kit needed.
 int reserve_self_blocking_repair(size_t i,int a){
  if((!componentBridgeRecovery&&!strictRepairClaims)||hauling[i]>=0||!dwarves[i].health)return -1;
  try{for(auto ct:constructionTargets){int stage=ct.first,target=ct.second;
   auto job=structuralWorkshops.find(stage);if(job==structuralWorkshops.end()||!job->second.orders||(!strictRepairClaims&&(job->second.recipe!=14||!bridge_column_site(target)))||!freeStockpiles.count(stage)||!construction_terrain_clear(stage))continue;
   int id=-1;
   if(strictRepairClaims&&is_construction(job->second.recipe)&&!suppressedReconstruction.count(target))id=strict_repair_original(target);
   if(id<0&&componentBridgeRecovery&&job->second.recipe==14&&bridge_column_site(target)){
    auto repair=pendingInfrastructureRepair.find(target);if(repair!=pendingInfrastructureRepair.end())id=repair->second;
   }
   if(id<0)continue;
   auto at=itemsByTile.find(target);if(at==itemsByTile.end()||at->second.size()!=1||!at->second.count(id))continue;
   const auto& v=items[id];if(v.type!=4||v.state!=0||v.worker||v.tile!=target||!materialAvailable[4].count(id)||unsafe_item_source(id)||bridge_kit_for_other_job(id,stage))continue;
   std::vector<int> path;DFRouteStats first{},second{};if(safe_route(a,target,4096,path,first,true)||safe_route(target,stage,4096,path,second,true))continue;
   commit_single_reservation(i,id,stage);job->second.activeAuto=false;return id;
  }}catch(...){reservation_preflight_failed();throw;}return -1;
 }
 // Recover a deceased or buried carrier's original non-span kit before
 // ordinary clearance or new production takes this worker. The existing
 // persisted logistics record is a hint only; current provenance, availability,
 // destination ownership and both dry routes remain the authority.
 int reserve_interrupted_original(size_t i,int a){
  if(!strictRepairClaims||hauling[i]>=0||!dwarves[i].health||budget<=0)return -1;
  if(std::none_of(logistics.begin(),logistics.end(),[](const LogisticsRecord& l){return l.phase==4&&(l.reason==3||l.reason==4);}))return -1;
  try{
   int remaining=std::min(4096,budget);
   // Rotating worker-log order avoids static priority between interrupted hauls.
   for(size_t k=0;k<logistics.size()&&remaining>0;++k){
    --remaining;--budget;++work.expansions;
    size_t previous=(size_t(s.tick)+i+k)%logistics.size();
    const auto& l=logistics[previous];
    if(previous==i||l.phase!=4||(l.reason!=3&&l.reason!=4)||l.target<0||
       (dwarves[previous].health&&(!burial||!burial->buried(uint32_t(previous+1)))))continue;
    int target=l.target;
    if(!strict_nonbridge_target(target)||suppressedReconstruction.count(target))continue;
    int id=strict_repair_original(target);if(id<0||id>=int(items.size())||uint32_t(public_id(id))!=l.uid)continue;
    const auto& v=items[id];
    if(v.type!=4||(v.state!=0&&v.state!=3)||v.worker||!materialAvailable[4].count(id)||unsafe_item_source(id))continue;
    int stage=reconstruction_stage(target);if(stage<0||!freeStockpiles.count(stage)||!construction_clear(stage))continue;
    auto job=structuralWorkshops.find(stage);if(job==structuralWorkshops.end()||!job->second.orders||!is_construction(job->second.recipe)||bridge_kit_for_other_job(id,stage)||scoped_access_kit(id)||access_worker_deferred(id,stage,i))continue;
    std::vector<int> path;
    if(!terrain_access_route(a,v.tile,remaining,path)||!terrain_access_route(v.tile,stage,remaining,path))continue;
    commit_single_reservation(i,id,stage);job->second.activeAuto=false;return id;
   }
  }catch(...){reservation_preflight_failed();throw;}
  return -1;
 }
 // Move a cross-claimed blocker only to its own ready repair job.
 int reserve_cross_claim_repair(size_t i,int a){
  if(!crossClaimRecovery||hauling[i]>=0||!dwarves[i].health)return -1;
  try{for(auto ct:constructionTargets){int blocked=ct.second;
   auto job=structuralWorkshops.find(ct.first);if(job==structuralWorkshops.end()||!job->second.orders||!construction_terrain_clear(ct.first)||!bridge_column_site(blocked))continue;
   auto at=itemsByTile.find(blocked);if(at==itemsByTile.end())continue;
   for(int id:at->second){const auto& v=items[id];if(v.type!=4||v.state!=0||v.worker||!materialAvailable[4].count(id)||unsafe_item_source(id))continue;
    for(auto claim:pendingInfrastructureRepair){if(claim.first==blocked||claim.second!=id)continue;
     int stage=reconstruction_stage(claim.first);if(stage<0||!freeStockpiles.count(stage)||!construction_terrain_clear(stage)||!construction_items_clear(stage))continue;
     auto owner=structuralWorkshops.find(stage);if(owner==structuralWorkshops.end()||!owner->second.orders||(owner->second.recipe!=13&&owner->second.recipe!=14)||(owner->second.recipe==13?bridge_span(claim.first).first<0:!bridge_column_site(claim.first))||bridge_kit_for_other_job(id,stage))continue;
     std::vector<int> path;DFRouteStats first{},second{};if(safe_route(a,blocked,4096,path,first,true)||safe_route(blocked,stage,4096,path,second,true))continue;
     commit_single_reservation(i,id,stage);owner->second.activeAuto=false;return id;
    }
   }
  }}catch(...){reservation_preflight_failed();throw;}return -1;
 }
 // Fallible route preflight precedes the authoritative reservation.
 int reserve_exhaustion_drain(size_t i,int a){
  if(!exhaustionRecovery||hauling[i]>=0)return -1;
  const auto& d=dwarves[i];
  try{
   for(int source:autonomousClearance){
    if((!clearance_complete(source)&&autonomousClearance.size()<clearancePileLimit)||!connected(a,source))continue;
    auto at=itemsByTile.find(source);if(at==itemsByTile.end())continue;
    for(int candidate:at->second){auto& v=items[candidate];
     if(v.state!=3||v.worker||!materialAvailable[v.type].count(candidate)||unsafe_item_source(candidate)||bridge_kit_for_other_job(candidate,-1))continue;
     for(int b:freeStockpiles){
      if(b==source||autonomousClearance.count(b)||b==kitchen||structuralWorkshops.count(b)||construction_owned(b)||itemsByTile.count(b)||!walkable(b)||unsafe_heat(b)||!salvage_open(b))continue;
      std::vector<int> path;DFRouteStats first{},second{};
      if(safe_route(a,source,4096,path,first,true)||safe_route(source,b,4096,path,second,true))continue;
      commit_single_reservation(i,candidate,b);return candidate;
     }
    }
   }
  }catch(...){reservation_preflight_failed();throw;}
  return -1;
 }
 bool haul(size_t i,int a){if(structuralEnabled&&!structuralHauling)return false;auto& d=dwarves[i];int id=hauling[i];
  // FE-026 opt-in one local merge per eligible worker update. No route or
  // custody is synthesized outside the native scheduler. Legacy ticks never
  // enter this branch; the coordinator command records the selected dialect.
  if(id<0&&localConsolidationTrace&&productionTraceWorld==this&&local_basalt_merge(i,a))return true;
  if(id<0){if((looseItems.empty()&&structuralWorkshops.empty()&&(!perProjectClearance||autonomousClearance.empty()))||(!gravityMaterialDelivery&&freeStockpiles.empty())||budget<=0||(s.tick+d.id)%5!=0)return false;
   // At the hard cap, first try a real drain into available permanent
   // storage. Otherwise unrelated clearance can consume that only outlet
   // before an exchange becomes possible. Existing hauls are not preempted.
   if(survivableBridgeRecovery&&!componentBridgeRecovery&&autonomousClearance.size()==clearancePileLimit&&bridge_disaster_pending())id=reserve_exhaustion_drain(i,a);
   if(id<0&&gravityMaterialDelivery)id=reserve_gravity_delivery(i,a);
   if(id<0&&(componentBridgeRecovery||strictRepairClaims))id=reserve_self_blocking_repair(i,a);
   if(id<0&&strictRepairClaims)id=reserve_interrupted_original(i,a);
   if(id<0&&crossClaimRecovery)id=reserve_cross_claim_repair(i,a);
   // Clear explicit construction targets using ordinary, exclusively reserved stockpile hauling.
   if(id<0&&structuralHauling&&!constructionTargets.empty()){
    auto clear_stage=[&](int staging,int target){if(project_draft_target(target))return;++clearanceCandidateVisits;auto job=structuralWorkshops.find(staging);if(job==structuralWorkshops.end()||!job->second.orders||!construction_terrain_clear(staging))return;
     auto at=itemsByTile.find(target);if(at==itemsByTile.end())return;size_t probes=0;
     for(int candidate:at->second){if(++probes>16&&!indexedMaterialScheduling)break;auto& v=items[candidate];if(v.state!=0||terrain_project_kit(candidate)||unsafe_item(candidate)||(coupledItemHeat&&unsafe_heat(v.tile))||!connected(a,v.tile))continue;
      const auto& destinations=scalableWorkshopScheduling?indexed_destinations(v.tile):freeStockpiles;
      auto dest=destinations.lower_bound(int((uint64_t(s.tick)+d.id)%tiles.size()));if(dest==destinations.end())dest=destinations.begin();size_t dc=indexedMaterialScheduling?destinations.size():std::min<size_t>(16,destinations.size());
      for(size_t j=0;j<dc;++j){int b=*dest;if(++dest==destinations.end())dest=destinations.begin();if(scalableWorkshopScheduling)++destinationCandidateVisits;if(clearance_complete(b)||b==kitchen||structuralWorkshops.count(b)||construction_owned(b)||!pass(b)||(coupledItemHeat&&unsafe_heat(b))||!connected(v.tile,b))continue;
       trace_reservation(candidate,b,1,d.id,b);v.state=1;v.worker=d.id;v.destination=b;free_destination_erase(b);looseItems.erase(candidate);material_erase(v.type,candidate);hauling[i]=id=candidate;break;}if(id>=0)break;
     }
    };
    if(componentReadinessScheduling){for(int staging:clearance_candidates()){clear_stage(staging,constructionTargets.at(staging));if(id>=0)break;}}
    else{for(const auto& ct:constructionTargets){clear_stage(ct.first,ct.second);if(id>=0)break;}}
   }
   if(id<0&&componentBridgeRecovery&&autonomousClearance.size()==clearancePileLimit&&bridge_disaster_pending())id=reserve_exhaustion_drain(i,a);
   // Project kit ownership is published separately from physical movement.
   if(id<0&&exhaustionRecovery&&reserve_access_assignment(i,a)>=0){d.activity=6;return true;}
   // Production gets first opportunity at accessible inputs, with bounded rotating probes.
   if(id<0&&!structuralWorkshops.empty()){
    // Worker-local material view: valid until this worker reserves a job.
    std::map<int,std::vector<int>> componentPools;
    auto reachable_pool=[&](int type)->const std::vector<int>&{
     auto [entry,fresh]=componentPools.try_emplace(type);auto& result=entry->second;
     if(fresh){const auto& pool=indexedMaterialScheduling?indexed_pool(type,a):materialAvailable[type];if(!pool.empty()){
      auto it=pool.lower_bound(int((uint64_t(s.tick)+d.id)%items.size()));if(it==pool.end())it=pool.begin();
      for(size_t k=0;k<pool.size();++k){int candidate=*it;if(++it==pool.end())it=pool.begin();const auto& v=items[candidate];if((v.state==0||v.state==3)&&!unsafe_item_source(candidate)&&(indexedMaterialScheduling||connected(a,v.tile)))result.push_back(candidate);}
     }}return result;
    };
    auto ws=structuralWorkshops.lower_bound(int((uint64_t(s.tick)+d.id)%tiles.size()));if(ws==structuralWorkshops.end())ws=structuralWorkshops.begin();
    // Rotate in workshop ordinal space, not tile-ID space. Legacy cap is 64.
    // Examine every entry once so completed or inaccessible jobs cannot hide a ready job.
    if(fairConstructionScheduling&&!scalableWorkshopScheduling){ws=structuralWorkshops.begin();std::advance(ws,(uint64_t(s.tick)/5+uint64_t(d.id)/5)%structuralWorkshops.size());}
    if(scalableWorkshopScheduling)refresh_pending_workshops();
    size_t count=scalableWorkshopScheduling?pendingWorkshopSnapshot.size():fairConstructionScheduling?structuralWorkshops.size():std::min<size_t>(16,structuralWorkshops.size());
    size_t rotation=count?(uint64_t(s.tick)/5+uint64_t(d.id)/5)%count:0;
    const bool useFreeIndex=scalableWorkshopScheduling&&pendingFreeValid;
    const auto& candidates=useFreeIndex&&componentReadinessScheduling?feasible_workshops(a):pendingFreeOrdinals;
    size_t candidateCount=useFreeIndex?candidates.size():count;
    auto ordinal=candidates.lower_bound(rotation);if(ordinal==candidates.end())ordinal=candidates.begin();
    for(size_t k=0;k<candidateCount&&id<0;++k){int b;StructuralWorkshop job;if(scalableWorkshopScheduling){size_t slot=(rotation+k)%count;if(useFreeIndex){slot=*ordinal;if(++ordinal==candidates.end())ordinal=candidates.begin();}b=pendingWorkshopSnapshot[slot];job=structuralWorkshops.at(b);++workshopCandidateVisits;}else{b=ws->first;job=ws->second;if(++ws==structuralWorkshops.end())ws=structuralWorkshops.begin();}if(!job.orders||!freeStockpiles.count(b)||(coupledItemHeat&&unsafe_heat(b))||(is_construction(job.recipe)&&(project_draft_target(construction_target(b))||!construction_terrain_clear(b)||(constructionTargets.count(b)&&!construction_items_clear(b)))))continue;if(componentMaterialScheduling&&!connected(a,b))continue;auto recipe=structural_recipe(job.recipe);if(recipe.second){std::vector<int> selected;selected.reserve(recipe.primaryQty+recipe.secondaryQty);bool complete=true;
     for(auto req:{std::make_pair(recipe.input,recipe.primaryQty),std::make_pair(recipe.second,recipe.secondaryQty)}){auto& pool=materialAvailable[req.first];uint32_t count=0;if(componentMaterialScheduling){for(int candidate:reachable_pool(req.first)){if(count==req.second)break;if(!bridge_kit_for_other_job(candidate,b)&&!scoped_access_kit(candidate)&&!access_worker_deferred(candidate,b,i)&&std::find(selected.begin(),selected.end(),candidate)==selected.end()){selected.push_back(candidate);++count;}}}else if(!pool.empty()){auto it=pool.lower_bound(int((uint64_t(s.tick)+d.id)%items.size()));if(it==pool.end())it=pool.begin();for(size_t probe=0;probe<std::min<size_t>(16,pool.size())&&count<req.second;++probe){int candidate=*it;if(++it==pool.end())it=pool.begin();auto& v=items[candidate];if(!bridge_kit_for_other_job(candidate,b)&&!scoped_access_kit(candidate)&&!access_worker_deferred(candidate,b,i)&&std::find(selected.begin(),selected.end(),candidate)==selected.end()&&(v.state==0||v.state==3)&&!unsafe_item_source(candidate)&&connected(a,v.tile)&&connected(v.tile,b)){selected.push_back(candidate);++count;}}}if(count!=req.second){complete=false;break;}}
     if(!complete)continue;
     // Allocate transaction records before mutating any authoritative item.
     try{for(size_t j=1;j<selected.size();++j)smeltHeld.emplace(b,selected[j]);}catch(...){smeltHeld.erase(b);throw;}
     for(int candidate:selected){auto& v=items[candidate];v.storedInput=v.state==3;trace_reservation(candidate,b,13,0,-1);v.state=13;looseItems.erase(candidate);material_erase(v.type,candidate);}int first=selected.front();auto& v=items[first];trace_reservation(first,b,1,d.id,b);v.state=1;v.worker=d.id;v.destination=b;free_destination_erase(b);hauling[i]=id=first;structuralWorkshops.at(b).activeAuto=job.automatic==job.orders;continue;}auto& avail=materialAvailable[recipe.input];if(avail.empty())continue;
     if(stairReconstruction&&job.recipe>=(reconstructionPolicy?7:8)&&job.recipe<=(generalReconstruction?14:10)){
      int target=construction_target(b),candidate=-1;auto kit=builtKits.find(target);
      if(kit!=builtKits.end()&&kit->second.destroyed)candidate=kit->second.item;
      if(generalReconstruction){auto pending=pendingInfrastructureRepair.find(target);if(pending!=pendingInfrastructureRepair.end())candidate=pending->second;}
      if(candidate>=0){
       if(avail.count(candidate)&&!bridge_kit_for_other_job(candidate,b)&&!scoped_access_kit(candidate)&&!access_worker_deferred(candidate,b,i)){auto& item=items[candidate];
        if((item.state==0||item.state==3)&&!unsafe_item_source(candidate)&&connected(a,item.tile)&&connected(item.tile,b)){
         if(item.state==3){item.storedInput=true;extendedCrafting=true;}trace_reservation(candidate,b,1,d.id,b);item.state=1;item.worker=d.id;item.destination=b;
         free_destination_erase(b);looseItems.erase(candidate);material_erase(recipe.input,candidate);hauling[i]=id=candidate;structuralWorkshops.at(b).activeAuto=false;continue;
        }
       }
       // A planned bridge repair must not consume a spare while its original
       // recoverable kit is in a normal haul. Preserve existing fallback if the
       // original has already been consumed or is disconnected from the stage.
       if(strictRepairClaims)continue; // original unavailable: wait, never substitute
       const auto& original=items[candidate];
       if(automaticBridgeSpans&&((job.recipe==13&&bridge_span(target).first>=0)||(job.recipe==14&&bridge_column_site(target)))&&
          (original.state==1||original.state==2)&&connected(original.tile,b))continue;
       if(automaticSalvageAccess&&((job.recipe==13&&bridge_span(target).first>=0)||(job.recipe==14&&bridge_column_site(target)))&&
          (original.state==0||original.state==1||original.state==2||original.state==3)&&!connected(original.tile,b))continue;
      }
     }
     // Prefer a kit already at this construction staging tile, preserving normal exclusive ownership checks.
     if(fairConstructionScheduling&&is_construction(job.recipe)){auto local=itemsByTile.find(b);if(local!=itemsByTile.end()){for(int candidate:local->second){if(!avail.count(candidate)||bridge_kit_for_other_job(candidate,b)||scoped_access_kit(candidate)||access_worker_deferred(candidate,b,i)||unsafe_item_source(candidate)||!connected(a,b))continue;auto& item=items[candidate];if(item.state!=0&&item.state!=3)continue;if(item.state==3){item.storedInput=true;extendedCrafting=true;}trace_reservation(candidate,b,1,d.id,b);item.state=1;item.worker=d.id;item.destination=b;free_destination_erase(b);looseItems.erase(candidate);material_erase(recipe.input,candidate);hauling[i]=id=candidate;structuralWorkshops.at(b).activeAuto=job.automatic==job.orders;break;}}if(id>=0)continue;}
     if(componentMaterialScheduling){const auto& reachable=reachable_pool(recipe.input);auto eligible=std::find_if(reachable.begin(),reachable.end(),[&](int candidate){return !bridge_kit_for_other_job(candidate,b)&&!scoped_access_kit(candidate)&&!access_worker_deferred(candidate,b,i);});if(eligible!=reachable.end()){int candidate=*eligible;auto& item=items[candidate];if(item.state==3){item.storedInput=true;extendedCrafting=true;}trace_reservation(candidate,b,1,d.id,b);item.state=1;item.worker=d.id;item.destination=b;free_destination_erase(b);looseItems.erase(candidate);material_erase(recipe.input,candidate);hauling[i]=id=candidate;structuralWorkshops.at(b).activeAuto=job.automatic==job.orders;}continue;}
     auto it=avail.lower_bound(int((uint64_t(s.tick)+d.id)%items.size()));if(it==avail.end())it=avail.begin();for(size_t j=0;j<std::min<size_t>(16,avail.size());++j){int candidate=*it;if(++it==avail.end())it=avail.begin();auto& item=items[candidate];if((item.state!=0&&item.state!=3)||bridge_kit_for_other_job(candidate,b)||scoped_access_kit(candidate)||access_worker_deferred(candidate,b,i)||unsafe_item_source(candidate)||!connected(a,item.tile)||!connected(item.tile,b))continue;if(item.state==3){item.storedInput=true;extendedCrafting=true;}trace_reservation(candidate,b,1,d.id,b);item.state=1;item.worker=d.id;item.destination=b;free_destination_erase(b);looseItems.erase(candidate);material_erase(recipe.input,candidate);hauling[i]=id=candidate;structuralWorkshops.at(b).activeAuto=job.automatic==job.orders;break;}
    }
   }
   if(id<0&&exhaustionRecovery)id=reserve_exhaustion_drain(i,a);
   if(id<0&&perProjectClearance&&!exhaustionRecovery){
    // Drain only completed projects into ordinary permanent destinations.
    // Route checks precede the nonallocating reservation commit.
    for(int source:autonomousClearance){if(!clearance_complete(source)||!connected(a,source))continue;
     auto at=itemsByTile.find(source);if(at==itemsByTile.end())continue;
     for(int candidate:at->second){auto& v=items[candidate];if(v.state!=3||v.worker||!materialAvailable[v.type].count(candidate)||unsafe_item_source(candidate))continue;
      for(int b:freeStockpiles){if(b==source||autonomousClearance.count(b)||b==kitchen||structuralWorkshops.count(b)||construction_owned(b)||itemsByTile.count(b)||!walkable(b)||unsafe_heat(b))continue;
       std::vector<int> path;DFRouteStats st{};if(safe_route(a,source,4096,path,st,true)||safe_route(source,b,4096,path,st,true))continue;
       v.storedInput=true;trace_reservation(candidate,b,1,d.id,b);v.state=1;v.worker=d.id;v.destination=b;extendedCrafting=true;free_destination_erase(b);material_erase(v.type,candidate);hauling[i]=id=candidate;break;
      }if(id>=0)break;
     }if(id>=0)break;
    }
   }
   if(id<0&&basaltLogistics)id=reserve_basalt_haul(i,a);
   if(id<0){
   if(looseItems.empty())return false;
   if(indexedMaterialScheduling){
    int general=-1,crop=-1;
    const auto& destinations=scalableWorkshopScheduling?indexed_destinations(a):freeStockpiles;
    auto dest=destinations.lower_bound(int((uint64_t(s.tick)+d.id)%tiles.size()));if(dest==destinations.end())dest=destinations.begin();
    for(size_t j=0;j<destinations.size();++j){int b=*dest;if(++dest==destinations.end())dest=destinations.begin();if(scalableWorkshopScheduling)++destinationCandidateVisits;if((survivableBridgeRecovery&&autonomousClearance.count(b))||clearance_complete(b)||structuralWorkshops.count(b)||(coupledItemHeat&&unsafe_heat(b))||!connected(a,b))continue;if(b==kitchen){if(kitchenOrders&&crop<0)crop=b;}else{if(general<0)general=b;if(crop<0)crop=b;}if(general>=0&&crop>=0)break;}
    if(general<0&&crop<0)return false;
    int origin=int((uint64_t(s.tick)+d.id)%items.size()),best=-1,bestRank=INT_MAX;
    for(int type=1;type<=11;++type){if((type==9?crop:general)<0)continue;const auto& pool=indexed_pool(type,a);auto it=pool.lower_bound(origin);if(it==pool.end())it=pool.begin();for(size_t j=0;j<pool.size();++j){int candidate=*it;if(++it==pool.end())it=pool.begin();if(!looseItems.count(candidate)||terrain_project_kit(candidate)||unsafe_item_source(candidate))continue;int rank=candidate-origin;if(rank<0)rank+=int(items.size());if(rank<bestRank){best=candidate;bestRank=rank;}break;}}
    if(best<0)return false;auto& item=items[best];int b=item.type==9?crop:general;trace_reservation(best,b,1,d.id,b);item.state=1;item.worker=d.id;item.destination=b;free_destination_erase(b);looseItems.erase(best);material_erase(item.type,best);hauling[i]=id=best;
   }else{
   // Bounded candidate probes; rotate starting item and destination to avoid head-of-line blocking.
   auto it=looseItems.lower_bound(int((uint64_t(s.tick)+d.id)%items.size()));if(it==looseItems.end())it=looseItems.begin();
   int count=std::min<size_t>(16,looseItems.size());for(int k=0;k<count;++k){int candidate=*it;if(++it==looseItems.end())it=looseItems.begin();auto& item=items[candidate];if(terrain_project_kit(candidate)||unsafe_item_source(candidate)||!connected(a,item.tile))continue;
    auto dest=freeStockpiles.lower_bound(int((uint64_t(s.tick)+d.id)%tiles.size()));if(dest==freeStockpiles.end())dest=freeStockpiles.begin();int dc=std::min<size_t>(16,freeStockpiles.size());
    for(int j=0;j<dc;++j){int b=*dest;if(++dest==freeStockpiles.end())dest=freeStockpiles.begin();if((survivableBridgeRecovery&&autonomousClearance.count(b))||clearance_complete(b)||(coupledItemHeat&&unsafe_heat(b))||!connected(item.tile,b)||(b==kitchen&&(item.type!=9||!kitchenOrders))||structuralWorkshops.count(b))continue;
     trace_reservation(candidate,b,1,d.id,b);item.state=1;item.worker=d.id;item.destination=b;free_destination_erase(b);looseItems.erase(candidate);material_erase(item.type,candidate);hauling[i]=id=candidate;break;}if(id>=0)break;}
   if(id<0)return false;}}
  }
  if(logisticsAudit&&(logistics[i].phase!=1&&logistics[i].phase!=2))log_begin(i,id);auto& item=items[id];if(coupledHeat){bool hot=unsafe_item(id)||unsafe_heat(item.tile)||unsafe_heat(item.destination);auto held=smeltHeld.equal_range(item.destination);for(auto h=held.first;h!=held.second;++h)hot|=unsafe_item(h->second)||unsafe_heat(items[h->second].tile);if(hot){drop_haul(i);return true;}}if(structuralHauling&&(!pass(item.tile)||!structuralStockpiles.count(item.destination)||!pass(item.destination))){drop_haul(i);return true;}auto construction=structuralWorkshops.find(item.destination);if(construction!=structuralWorkshops.end()&&strict_repair_kit_blocked(id,item.destination)){drop_haul(i);return true;}if(construction!=structuralWorkshops.end()&&is_construction(construction->second.recipe)&&(project_draft_target(construction_target(item.destination))||!construction_terrain_clear(item.destination))){drop_haul(i);return true;}int goal=item.state==1?item.tile:item.destination;d.activity=6;
  if(a==goal){routes[i]=Route{};if(item.state==1){if(item.storedInput){item.storedInput=false;if(structuralStockpiles.count(a)&&pass(a))free_destination_insert(a);}trace_reservation(id,item.destination,2,item.worker,item.destination);item.state=2;log_phase(i,2);return true;}
   auto ws=structuralWorkshops.find(a);if(ws!=structuralWorkshops.end()){auto& job=ws->second;auto recipe=structural_recipe(job.recipe);if(recipe.second){auto range=smeltHeld.equal_range(a);if(smeltHeld.count(a)!=recipe.primaryQty+recipe.secondaryQty-1||!job.orders){drop_haul(i);return true;}auto nextInput=range.second;for(auto h=range.first;h!=range.second;++h){auto& v=items[h->second];if(!pass(v.tile)){drop_haul(i);return true;}if(nextInput==range.second&&(v.tile!=a||v.storedInput||(recipe.primaryQty==1&&recipe.secondaryQty==1&&item.type==recipe.input)))nextInput=h;}
    if(nextInput!=range.second){int other=nextInput->second;auto& v=items[other];trace_reservation(id,a,13,0,-1);item.state=13;item.worker=0;item.destination=-1;trace_reservation(other,a,1,d.id,a);v.state=1;v.worker=d.id;v.destination=a;nextInput->second=id;hauling[i]=other;log_begin(i,other);return true;}
    if(job.progress+1<recipe.ticks){++job.progress;return true;}if(!item_room())return true;try{if(coupledItemHeat){std::vector<int> inputs{id};for(auto h=range.first;h!=range.second;++h)inputs.push_back(h->second);if(!thermal_product(recipe.output,a,inputs))return true;}else create_loose(recipe.output,a);}catch(...){if(coupledItemHeat&&productionTraceWorld==this)throw;return true;}auto retire=[&](int j){auto& input=items[j];spatial_erase(a,j,false);input.state=4;input.worker=0;input.destination=-1;input.storedInput=false;};retire(id);for(auto h=range.first;h!=range.second;++h)retire(h->second);smeltHeld.erase(a);log_phase(i,3);hauling[i]=-1;free_destination_insert(a);--job.orders;if(!job.orders){pending_membership_changed(a);update_pending_free(a,false);}if(job.activeAuto)--job.automatic;job.activeAuto=false;job.progress=0;return true;}if(!job.orders||item.type!=recipe.input){drop_haul(i);return true;}if(is_construction(job.recipe)){int target=construction_target(a);if(!construction_terrain_clear(a)){drop_haul(i);return true;}if(!construction_clear(a)){if(constructionTargets.count(a)){drop_haul(i);}return true;}for(const auto& worker:dwarves)if((!fatalRecovery||worker.health>0)&&index(worker.x,worker.y,worker.z)==target)return true;if(job.progress+1<recipe.ticks){++job.progress;return true;}
   // Preserve the burial ledger's complete occupancy invariant when rebuilding
   // solid construction at a deceased worker's retained location. No living
   // worker is encased; no health, death or rescue-success counter changes.
   std::unique_ptr<fortress::BurialLedger> encased;
   if(fatalRecovery&&burial&&(job.recipe==7||job.recipe==14))for(const auto& worker:dwarves)if(!worker.health&&index(worker.x,worker.y,worker.z)==target){if(!encased)encased=std::make_unique<fortress::BurialLedger>(*burial);if(!encased->bury(uint32_t(worker.id),uint32_t(target),true))throw std::logic_error("duplicate deceased occupancy");}
   auto& input=items[id];if(structuralHistory&&constructionTargets.count(a)){bool repair=pendingInfrastructureRepair.count(target)||(builtKits.count(target)&&builtKits.at(target).destroyed)||destroyedColumns.count(target)||destroyedSurfaces.count(target);history_event(repair?4:2,target,job.recipe,public_id(id));}if(generalReconstruction&&job.recipe>=11){pendingInfrastructureRepair.erase(target);if(job.recipe==14){destroyedColumns.erase(target);columnKits.insert_or_assign(target,id);}else{destroyedSurfaces.erase(target);surfaceKits.insert_or_assign(target,id);}}else{if(debrisEnabled&&job.recipe==14)columnKits.emplace(target,id);if(surfaceDebris&&job.recipe>=11&&job.recipe<=13)surfaceKits.emplace(target,id);}if(builtKitProvenance&&job.recipe>=7&&job.recipe<=10)builtKits.insert_or_assign(target,BuiltKit{id,false});spatial_erase(a,id);input.state=4;input.worker=0;input.destination=-1;input.storedInput=false;log_phase(i,3);hauling[i]=-1;free_destination_insert(a);--job.orders;if(!job.orders){pending_membership_changed(a);update_pending_free(a,false);}job.progress=0;job.activeAuto=false;register_structure_work(target,job.recipe,a);auto& t=tiles[target];if(job.recipe==7||job.recipe==14){t.material=1;t.hardness=5;t.ore=0;if(encased)burial=std::move(encased);tiles.changed(target);topology_removed(target);}else if(job.recipe<=10){t.stairs=job.recipe-6;tiles.changed(target);topology_added(target);}else{tiles.changed(target);if(surfaceNavigation)topology_added(target);}structural_restart();return true;}if(job.progress+1<recipe.ticks){++job.progress;return true;}if(!item_room())return true;try{if(coupledItemHeat){if(!thermal_product(recipe.output,a,{id}))return true;}else create_loose(recipe.output,a);}catch(...){if(coupledItemHeat&&productionTraceWorld==this)throw;return true;}auto& input=items[id];spatial_erase(a,id,false);input.state=4;input.worker=0;input.destination=-1;log_phase(i,3);hauling[i]=-1;free_destination_insert(a);--job.orders;if(!job.orders){pending_membership_changed(a);update_pending_free(a,false);}if(job.activeAuto)--job.automatic;job.activeAuto=false;job.progress=0;return true;}
   if(a==kitchen){if(!kitchenOrders){drop_haul(i);return true;}if(kitchenProgress<9){++kitchenProgress;return true;}if(!item_room())return true;try{if(coupledItemHeat){if(!thermal_product(10,a,{id}))return true;}else create_loose(10,a);}catch(...){if(coupledItemHeat&&productionTraceWorld==this)throw;return true;}auto& input=items[id];spatial_erase(a,id,false);input.state=4;input.worker=0;input.destination=-1;log_phase(i,3);hauling[i]=-1;free_destination_insert(a);--kitchenOrders;kitchenProgress=0;return true;}
   if(gravityMaterialDelivery&&finish_gravity_delivery(i,a))return true;
   if(basaltLogistics&&partial_basalt(id)){finish_basalt_haul(i,id,a);return true;}
   trace_reservation(id,a,3,0,-1);item.tile=a;item.state=3;material_insert(item.type,id);item.worker=0;item.destination=-1;log_phase(i,3);hauling[i]=-1;return true;}
  int step=-1;if(structuralHauling){if(budget<=0)return true;DFRouteStats stats{};std::vector<int> path;int rc=safe_route(a,goal,uint32_t(std::min(4096,budget)),path,stats);budget-=int(stats.operations);work.expansions+=stats.operations;if(rc==-4){drop_haul(i);return true;}if(!rc&&path.size()>1)step=path[1];}else step=next(i,a,goal);if(step==-2)return true;if(step<0){drop_haul(i);return true;}
  auto p=pos(step);d.x=p[0];d.y=p[1];d.z=p[2];if(item.state==2){if(structuralHauling)relocate_structural_item(id,step);else item.tile=step;}return true;
 }

 static constexpr uint32_t maxRoutePops=200000;
 int distance(int a,int b)const{auto p=pos(a),q=pos(b);return std::abs(p[0]-q[0])+std::abs(p[1]-q[1])+std::abs(p[2]-q[2]);}
 void begin_route(Route& r,int a,int b){r=Route{};r.start=a;r.goal=b;r.seen.emplace(a,std::make_pair(0,-1));r.open.push({10*distance(a,b),0,a});}
 void route_pop(Route& r,bool safe=false,bool dry=false,int blocked=-2){
  auto n=r.open.top();r.open.pop();++r.pops;int a=n[2];auto v=r.seen.at(a);if(-n[1]!=v.first)return;
  if(a==r.goal){for(int b=a;b>=0;b=r.seen.at(b).second)r.path.push_back(b);std::reverse(r.path.begin(),r.path.end());return;}
  auto ns=neighbors(a);for(int k=0;k<6;++k){int b=ns[k];if(b==blocked||!edge(a,b,k)||(safe&&unsafe_heat(b))||(dry&&!demolition_face(b)))continue;int cost=v.first+10+5*std::as_const(tiles)[b].water;auto it=r.seen.find(b);if(it==r.seen.end()||cost<it->second.first){r.seen[b]={cost,a};r.open.push({cost+10*distance(b,r.goal),-cost,b});}}
 }
 // Safe searches are atomic: only explicit completed paths are persisted.
 int safe_route(int a,int b,uint32_t limit,std::vector<int>& path,DFRouteStats& stats,bool dry=false){
  if(!connected(a,b)||unsafe_heat(a)||unsafe_heat(b))return -2;
  Route r;begin_route(r,a,b);
  while(r.path.empty()&&!r.open.empty()&&stats.operations<limit){route_pop(r,true,dry);++stats.operations;++stats.tiles_expanded;}
  if(r.path.empty())return r.open.empty()?-3:-4;
  path=std::move(r.path);return 0;
 }
 int next(size_t worker,int a,int b){
  if(unsafe_heat(b))return -1;
  if(a==b)return a;
  if(!connected(a,b)){++nav.rejected;return -1;}
  auto& r=routes[worker];int local=1000;
  if(safeThermalRoutes){
   if(r.goal==b&&!r.path.empty()){
    auto it=std::find(r.path.begin(),r.path.end(),a);
    if(telemetry&&it!=r.path.end()&&std::any_of(it,r.path.end(),[&](int v){return unsafe_heat(v);}))++env.route_invalidations;
    if(it!=r.path.end()&&std::all_of(it,r.path.end(),[&](int v){return pass(v)&&!unsafe_heat(v);})&&++it!=r.path.end()){++work.cache_hits;return *it;}
   }
   r=Route{};if(budget<=0){++work.deferred;return -2;}
   ++work.searches;DFRouteStats stats{};std::vector<int> path;
   int rc=safe_route(a,b,uint32_t(std::min(4096,budget)),path,stats);budget-=int(stats.operations);work.expansions+=stats.operations;
   if(nutritionRecovery&&rc==-4){++work.deferred;return -2;}
   if(rc||path.size()>4096)return -1;
   r.start=a;r.goal=b;r.hierarchical=true;r.path=std::move(path);return r.path[1];
  }
  if(r.goal!=b){++work.searches;
   if(chunk(a)!=chunk(b)&&distance(a,b)>=48&&c.dwarves<=32&&budget>0){
    ++portalWork.attempts;DFRouteStats stats{};std::vector<int> path;
    int rc=portal_route(a,b,uint32_t(std::min(local,budget)),path,stats);
    budget-=int(stats.operations);local-=int(stats.operations);work.expansions+=stats.operations;portalWork.operations+=stats.operations;
    if(rc==0&&path.size()<=4096){r=Route{};r.start=a;r.goal=b;r.hierarchical=true;r.path=std::move(path);++portalWork.accepted;}
    else {++portalWork.fallbacks;begin_route(r,a,b);}
   }else begin_route(r,a,b);
  }else ++work.cache_hits;
  while(r.path.empty()&&!r.open.empty()&&r.pops<maxRoutePops&&budget>0&&local>0){route_pop(r);--budget;--local;++work.expansions;}
  if(!r.path.empty()){auto it=std::find(r.path.begin(),r.path.end(),a);if(it==r.path.end()||++it==r.path.end())return -1;return *it;}
  if(r.open.empty()||r.pops==maxRoutePops)return -1;
  ++work.deferred;return -2;
 }

 int chunk(int a)const {auto p=pos(a);return (p[2]/16*tiles.ny+p[1]/16)*tiles.nx+p[0]/16;}
 void offer(int a){if(!owners.count(a))available[chunk(a)].insert(a);}
 void remove_offer(int a){auto it=available.find(chunk(a));if(it!=available.end()){it->second.erase(a);if(it->second.empty())available.erase(it);}}
 void release(size_t i){int a=tasks[i].target;if(a>=0){owners.erase(a);if(designated.count(a))offer(a);}tasks[i]={};routes[i].reset();}
 void reserve(size_t i,int a){owners.emplace(a,i);remove_offer(a);tasks[i].target=a;}
 void rebuild_jobs(){for(int a:designated)offer(a);for(size_t i=0;i<tasks.size();++i)if(tasks[i].target>=0){owners.emplace(tasks[i].target,i);remove_offer(tasks[i].target);}}
 // Local DSU within each chunk; global DSU over local region representatives.
 RollbackPages<int> local, components;
 std::vector<std::vector<int>> boundary, regions;
 // Immutable geometric candidates; physical eligibility is always checked live.
 std::vector<std::shared_ptr<const std::vector<int>>> portalCandidates;
 std::set<int> dirtyChunks;
 bool connectivityDirty=true;
 DFNavStats nav{};
 DFGraphStats graph{};
 static int find_root(RollbackPages<int>& v,int a){const auto& read=std::as_const(v);while(read[a]>=0){int p=read[a];if(read[p]>=0)v[a]=read[p];a=p;}return a;}
 static void merge(RollbackPages<int>& v,int a,int b){a=find_root(v,a);b=find_root(v,b);if(a==b)return;if(v[a]>v[b])std::swap(a,b);v[a]+=v[b];v[b]=a;}
 int root(int a){return find_root(components,find_root(local,a));}
 void join(int a,int b){a=root(a);b=root(b);if(a==b)return;merge(components,a,b);--nav.components;}
 bool on_boundary(int a){auto ns=neighbors(a);for(int b:ns)if(b>=0&&chunk(b)!=chunk(a))return true;return false;}
 void add_edges(int a){if(!walkable(a))return;invalidate_material_index();destinationIndexValid=false;workshopComponentValid=false;int k=chunk(a);if(local[a]==INT32_MIN){local[a]=components[a]=-1;++nav.components;regions[k].push_back(a);if(on_boundary(a)){if(size_t(k)<portalCandidates.size())portalCandidates[k].reset();auto& bs=boundary[k];bs.insert(std::lower_bound(bs.begin(),bs.end(),a),a);}}auto ns=neighbors(a);for(int d=0;d<6;++d){int b=ns[d];if(edge(a,b,d)&&local[b]!=INT32_MIN){join(a,b);if(chunk(b)==k)merge(local,a,b);}}}
 // A changed tile affects its passability, stair edges, and the safety of the tile below.
 // Retain only frontiers whose discovered region cannot have queried these dependencies.
 void invalidate_rescue_topology(int a){
  if(accessDig.victim){const auto& v=dwarves[accessDig.victim-1];if(int(accessDig.tile)==a||index(v.x,v.y,v.z)==a)accessDig={};}
  if(corridorAccess)prune_corridor_access();if(persistentAccess)prune_access_frontiers();
  rescueFailures.clear();
  if(!adaptiveRescue){rescueFrontiers.clear();return;}
  if(rescueFrontiers.empty())return;
  std::set<int> affected;
  auto add=[&](int v){if(v<0)return;affected.insert(v);for(int n:neighbors(v))if(n>=0)affected.insert(n);};
  add(a);add(a-c.width*c.height);
  if(graphSupport)add(neighbors(a)[5]);
  for(auto it=rescueFrontiers.begin();it!=rescueFrontiers.end();){
   bool hit=it->first==a;
   for(int v:affected)if(it->second.discovered(v)){hit=true;break;}
   if(hit)it=rescueFrontiers.erase(it);else ++it;
  }
 }
 void topology_added(int a){prune_natural_stairs();invalidate_surfaces(a);refresh_structural_items(a);if(destructibleStockpiles&&structuralHauling&&structuralStockpiles.count(a)&&pass(a)){bool used=false;auto it=itemsByTile.find(a);if(it!=itemsByTile.end())for(int id:it->second)used|=items[id].state==3||items[id].storedInput;for(int id:hauling)if(id>=0&&items[id].destination==a)used=true;if(!used)free_destination_insert(a);}invalidate_rescue_topology(a);for(auto& r:routes)if(r.start>=0&&!r.hierarchical)r=Route{};if(!connectivityDirty)add_edges(a);else dirtyChunks.insert(chunk(a));}
 // Read each physical tile directly in its chunk. The flat cell ID and
 // scan order remain identical to the canonical z/y/x DSU construction.
 void rebuild_chunk(int k){
  const int cx=k%tiles.nx,cy=(k/tiles.nx)%tiles.ny,cz=k/(tiles.nx*tiles.ny);
  const int x0=cx*16,y0=cy*16,z0=cz*16;
  const int x1=std::min(c.width,x0+16),y1=std::min(c.height,y0+16),z1=std::min(c.levels,z0+16);
  const int plane=c.width*c.height;
  const auto& data=*tiles.chunks[k];
  const auto* below=cz?tiles.chunks[k-tiles.nx*tiles.ny].get():nullptr;
  if(size_t(k)<portalCandidates.size())portalCandidates[k].reset();
  auto& bs=boundary[k];auto& rs=regions[k];bs.clear();rs.clear();
  std::vector<int> members;
  for(int z=z0;z<z1;++z)for(int y=y0;y<y1;++y)for(int x=x0;x<x1;++x){
   const int a=z*plane+y*c.width+x,off=((z-z0)*16+y-y0)*16+x-x0;
   const auto& t=data[off];bool open=t.material==0&&t.water<7;
   if(open&&surfaceNavigation&&!t.stairs&&z>0){
    const auto& foot=z>z0?data[off-256]:(*below)[off+15*256];
    if(foot.material!=1&&foot.material!=2){const int recipe=constructed_surface(a);open=recipe&&!destroyedSurfaces.count(a)&&infrastructure_supported(a,recipe);}
   }
   const int label=open?-1:INT32_MIN;
   if(std::as_const(local)[a]!=label)local[a]=label;
   if(open)members.push_back(a);++graph.tiles_relabelled;
  }
  // Within this rebuilt chunk the labels are the exact walkability snapshot.
  // Preserve positive x/y/z edge order; vertical edges still require stairs.
  const auto& labels=std::as_const(local);
  for(int a:members){
   const auto p=pos(a);const int x=p[0],y=p[1],z=p[2];
   if(x+1<x1&&labels[a+1]!=INT32_MIN)merge(local,a,a+1);
   if(y+1<y1&&labels[a+c.width]!=INT32_MIN)merge(local,a,a+c.width);
   if(z+1<z1&&labels[a+plane]!=INT32_MIN&&vertical_edge(a,a+plane,5))merge(local,a,a+plane);
   if((x==x0&&x>0)||(x+1==x1&&x+1<c.width)||(y==y0&&y>0)||(y+1==y1&&y+1<c.height)||(z==z0&&z>0)||(z+1==z1&&z+1<c.levels))bs.push_back(a);
  }
  for(int a:members)if(labels[a]<0)rs.push_back(a);
  ++graph.chunks_rebuilt;
 }
 void ensure_connectivity(){
  if(!connectivityDirty)return;
  const auto oldNav=nav;const auto oldGraph=graph;
  try{
   invalidate_material_index();destinationIndexValid=false;workshopComponentValid=false;
   if(local.empty()){portalCandidates.clear();local.assign_uniform_shared(tiles.size(),INT32_MIN);boundary.resize(tiles.chunks.size());regions.resize(tiles.chunks.size());for(int k=0;k<int(boundary.size());++k)dirtyChunks.insert(k);}
   for(int k:dirtyChunks)rebuild_chunk(k);
   components.assign_uniform_shared(tiles.size(),INT32_MIN);nav.components=0;
   for(auto& rs:regions)for(int a:rs)if(std::as_const(local)[a]<0&&std::as_const(local)[a]!=INT32_MIN){components[a]=-1;++nav.components;}
   graph.portal_edges=0;
   // Do not evaluate physical edges that cannot cross a chunk boundary.
   // Cache only geometry, not physical eligibility or DSU roots.
   // A remote support change or adjacent dirty chunk may change edge()
   // without changing the source boundary; evaluate it on every union.
   portalCandidates.resize(boundary.size());
   const int plane=c.width*c.height;
   // Empty chunks need no individually allocated candidate payload.
   // The aliasing pointer has no control block and refers to immutable
   // static storage; copies and resets remain nonallocating.
   static const std::vector<int> noCandidates;
   const std::shared_ptr<const std::vector<int>> emptyCandidates(
       std::shared_ptr<const std::vector<int>>{}, &noCandidates);
   for(size_t k=0;k<boundary.size();++k){
    auto& cache=portalCandidates[k];
    if(!cache){
     std::vector<int> next;
     for(int a:boundary[k]){
      const auto p=pos(a);
      if((p[0]&15)==15&&p[0]+1<c.width)next.push_back(a*4);
      if((p[1]&15)==15&&p[1]+1<c.height)next.push_back(a*4+1);
      if((p[2]&15)==15&&p[2]+1<c.levels)next.push_back(a*4+2);
     }
     if(next.empty())cache=emptyCandidates;
     else cache=std::make_shared<const std::vector<int>>(std::move(next));
    }
    for(int entry:*cache){
     const int a=entry/4,axis=entry%4;
     const int b=a+(axis==0?1:axis==1?c.width:plane);
     if(edge(a,b,axis*2+1)){join(a,b);++graph.portal_edges;}
    }
   }
   dirtyChunks.clear();connectivityDirty=false;++nav.rebuilds;
  }catch(...){
   // A partially initialized DSU is never a usable cache. Retry from
   // cold derived state; leave the authoritative world unchanged.
   reservation_preflight_failed();nav=oldNav;graph=oldGraph;throw;
  }
 }
 void topology_removed(int a){prune_natural_stairs();invalidate_surfaces(a);if(structuralHauling&&!pass(a)){for(const auto& ws:structuralWorkshops)if(is_construction(ws.second.recipe)&&construction_target(ws.first)==a){for(size_t i=0;i<hauling.size();++i)if(hauling[i]>=0&&items[hauling[i]].destination==ws.first)drop_haul(i);}}if(multiCrafting&&!pass(a)){for(size_t i=0;i<hauling.size();++i)if(hauling[i]>=0){if(held_at(items[hauling[i]].destination,a))drop_haul(i);}}if(destructibleStockpiles&&structuralHauling&&!pass(a)&&structuralStockpiles.count(a)){free_destination_erase(a);for(size_t j=0;j<hauling.size();++j)if(hauling[j]>=0&&items[hauling[j]].destination==a)drop_haul(j);}if(structuralHauling&&!pass(a)){auto it=itemsByTile.find(a);if(it!=itemsByTile.end()){std::vector<int> ids(it->second.begin(),it->second.end());for(int id:ids)if(items[id].state==1||(resilientLogistics&&items[id].state==2))drop_haul(size_t(items[id].worker-1));else if(items[id].state==9&&structuralNutritionReservations)release_nutrition(size_t(items[id].worker-1));}}refresh_structural_items(a);invalidate_rescue_topology(a);for(auto& r:routes){if(!r.hierarchical){r=Route{};continue;} bool valid=true;for(size_t i=0;i<r.path.size();++i){int v=r.path[i];if(!pass(v)){valid=false;break;}if(i){int prev=r.path[i-1];auto ns=neighbors(prev);auto it=std::find(ns.begin(),ns.end(),v);if(it==ns.end()||!edge(prev,v,int(it-ns.begin()))){valid=false;break;}}}if(!valid)r=Route{};}dirtyChunks.insert(chunk(a));connectivityDirty=true;}
 bool connected(int a,int b){if(!walkable(a)||!walkable(b))return false;ensure_connectivity();return root(a)==root(b);}



 // Query-only hierarchical planner: region-hop A* (zero heuristic = Dijkstra),
 // followed by weighted local A*. No worker state or save format changes.
 int portal_route(int a,int b,uint32_t limit,std::vector<int>& result,DFRouteStats& stats){
  if(!connected(a,b))return -2;
  auto spend=[&](){if(stats.operations>=limit)return false;++stats.operations;return true;};
  int start=find_root(local,a),goal=find_root(local,b);
  struct Link {int prev,exit,entry;};
  std::map<int,Link> parent;std::queue<int> frontier;
  parent.emplace(start,Link{-1,-1,-1});frontier.push(start);
  while(!parent.count(goal)&&!frontier.empty()){
   int r=frontier.front();frontier.pop();++stats.regions_expanded;
   for(int v:boundary[chunk(r)]){
    if(!spend())return -4;
    if(find_root(local,v)!=r)continue;
    auto ns=neighbors(v);for(int d=0;d<6;++d){int u=ns[d];
     if(!edge(v,u,d)||chunk(u)==chunk(v))continue;
     int next=find_root(local,u);
     if(parent.emplace(next,Link{r,v,u}).second)frontier.push(next);
    }
   }
  }
  if(!parent.count(goal))return -3; // inconsistent connectivity cache
  std::vector<Link> links;for(int r=goal;r!=start;r=parent.at(r).prev)links.push_back(parent.at(r));
  std::reverse(links.begin(),links.end());stats.portals=uint32_t(links.size());
  result.push_back(a);
  auto refine=[&](int from,int to){
   if(from==to)return 0;
   using Node=std::array<int,3>;
   std::map<int,std::pair<int,int>> prev;
   std::priority_queue<Node,std::vector<Node>,std::greater<Node>> q;
   prev.emplace(from,std::make_pair(0,-1));q.push({10*distance(from,to),0,from});
   bool found=false;
   while(!q.empty()){
    if(!spend())return -4;
    auto n=q.top();q.pop();int v=n[2];int g=prev.at(v).first;if(g!=-n[1])continue;
    ++stats.tiles_expanded;if(v==to){found=true;break;}auto ns=neighbors(v);
    for(int d=0;d<6;++d){int u=ns[d];if(!edge(v,u,d)||chunk(u)!=chunk(from))continue;
     int cost=g+10+5*tiles[u].water;auto it=prev.find(u);if(it==prev.end()||cost<it->second.first){prev[u]={cost,v};q.push({cost+10*distance(u,to),-cost,u});}}
   }
   if(!found)return -3;
   std::vector<int> reverse;for(int v=to;v!=from;v=prev.at(v).second)reverse.push_back(v);
   result.insert(result.end(),reverse.rbegin(),reverse.rend());return 0;
  };
  int at=a;for(auto link:links){int rc=refine(at,link.exit);if(rc)return rc;result.push_back(link.entry);at=link.entry;}
  return refine(at,b);
 }

 std::vector<DFCommand> journal; bool recording=false;

 uint32_t random(){rng=rng*1664525u+1013904223u;return rng;}
 int index(int x,int y,int z) const {if(x<0||y<0||z<0||x>=c.width||y>=c.height||z>=c.levels)return -1;return (z*c.height+y)*c.width+x;}
 std::array<int,3> pos(int i)const{return {i%c.width,(i/c.width)%c.height,i/(c.width*c.height)};}
 bool solid(int i)const{return i>=0&&(tiles[i].material==1||tiles[i].material==2);}
 // v5.1 derived vertical-only inspection. No serialized state or C ABI changes.
 bool inspect_vertical_loads(int x,int y,fortress::load::ColumnSnapshot& out) const noexcept;
 bool inspect_bridge_loads(int bank,fortress::load::SpanSnapshot& out) const noexcept;
 int inspect_world_loads(fortress::load::WorldSnapshot& out) const noexcept;
 int inspect_world_loads_impl(fortress::load::WorldSnapshot& out,bool reuseSolidTopology) const noexcept;
 int inspect_world_loads_incremental(fortress::load::WorldSnapshot& out,size_t* propagated=nullptr) const noexcept;
 int inspect_world_loads_incremental_impl(fortress::load::WorldSnapshot* out,fortress::load::OverloadCandidate* selected,size_t* propagated,size_t publicationBudget=dynamicLoadPublicationBudget,size_t scratchBudget=dynamicLoadScratchBudget,size_t pageLimitOverride=0,bool sourcePreflight=true) const noexcept;
 int constructed_surface(int a)const{for(auto e:constructionTargets){if(e.second!=a)continue;auto w=structuralWorkshops.find(e.first);if(w!=structuralWorkshops.end()&&!w->second.orders&&w->second.recipe>=11&&w->second.recipe<=13)return w->second.recipe;}return 0;}
 FE_GLOBAL_SUPPORT_NOINLINE bool global_walkable(int a,bool* failed=nullptr,GlobalSupportBudget* budget=nullptr)const{if((failed&&*failed)||!global_charge(budget))return false;if(!pass(a))return false;if(!surfaceNavigation)return true;if(tiles[a].stairs||pos(a)[2]==0||solid(neighbors(a)[4]))return true;int recipe=constructed_surface(a);return recipe&&!destroyedSurfaces.count(a)&&global_infrastructure_supported(a,recipe,failed,budget);}
 bool walkable(int a)const{if(!pass(a))return false;if(!surfaceNavigation)return true;if(tiles[a].stairs||pos(a)[2]==0||solid(neighbors(a)[4]))return true;int recipe=constructed_surface(a);return recipe&&!destroyedSurfaces.count(a)&&infrastructure_supported(a,recipe);}
 // Gravity is independent of water depth: flooded supported ground is not a void.
 int gravity_landing(int a)const{if(a<0||solid(a))return a;while(pos(a)[2]>0&&!tiles[a].stairs&&!solid(neighbors(a)[4])){int recipe=constructed_surface(a);if(recipe&&!destroyedSurfaces.count(a)&&infrastructure_supported(a,recipe))break;int b=neighbors(a)[4];if(b<0||solid(b))break;a=b;}return a;}
 // Kind 14 uses a victim ID (actor domain, not an item UID).
 // Progress is encoded in before/after_type; state 1 denotes a live job.
 // secondary_uid=1 denotes recovery, zero denotes release without recovery.
 void trace_rescue_change(const fortress::RescueReservation* before,const fortress::RescueReservation* after,bool recovered=false){
  if(!rescueTrace||productionTraceWorld!=this||!productionTrace||(!before&&!after))return;
  const auto& r=before?*before:*after;
  if(productionTrace->size()>=8192)throw std::length_error("rescue trace capacity");
  productionTrace->push_back({s.tick,uint32_t(productionTrace->size()),14,0,int(r.tile),int(r.victim),
   before?int(before->progress):0,after?int(after->progress):0,before?1:0,after?1:0,
   before?int(before->worker):0,after?int(after->worker):0,before?int(before->tile):-1,after?int(after->tile):-1,recovered?1:0});
 }
 bool cancel_rescue_job(uint32_t tile){
  auto it=rescueJobs.jobs().find(tile);if(it==rescueJobs.jobs().end())return false;
  auto before=it->second;trace_rescue_change(&before,nullptr,burial&&!burial->buried(before.victim));
  return rescueJobs.cancel(tile);
 }
 void cancel_falling_rescue(size_t i){
  const uint32_t worker=uint32_t(i+1);
  if(accessDig.worker==worker)accessDig={};
  if(corridorAccess)corridorDigs.erase(std::remove_if(corridorDigs.begin(),corridorDigs.end(),[&](const AccessDig& r){return r.worker==worker;}),corridorDigs.end());
  if(generalAccess)generalDigs.erase(std::remove_if(generalDigs.begin(),generalDigs.end(),[&](const GeneralDig& r){return r.worker==worker;}),generalDigs.end());
  if(rescueWorker==worker){if(rescueVictim&&rescueVictim<=dwarves.size()){const auto& v=dwarves[rescueVictim-1];rescueFrontiers.erase(index(v.x,v.y,v.z));}rescueVictim=rescueWorker=rescueProgress=0;}
  for(auto it=rescueJobs.jobs().begin();it!=rescueJobs.jobs().end();){auto r=(it++)->second;if(r.worker==worker){cancel_rescue_job(r.tile);rescueFrontiers.erase(int(r.tile));}}
  if(rescueBusy==i)rescueBusy=SIZE_MAX;rescueWorked.erase(i);
 }
 // A falling masonry kit can obstruct a dry, directly ground-supported landing.
 // The kit remains the sole inventory identity; the ore-free rubble voxel is an
 // obstruction removed by rescue/excavation, not a second recoverable item.
 // Wet impacts injure and interrupt work without creating a solid voxel or
 // displacing water. One impact per landing cell per gravity resolution.
 void flooded_masonry_impact(int b){
  if(!floodedDebrisImpact||b<0||solid(b)||!tiles[b].water)return;
  for(size_t i=0;i<dwarves.size();++i){auto& d=dwarves[i];if(!d.health||(burial&&burial->buried(uint32_t(i+1)))||index(d.x,d.y,d.z)!=b)continue;
   if(impactCooldown&&lastImpact[i]&&s.tick-lastImpact[i]<10)continue;
   if(impactCooldown)lastImpact[i]=s.tick;
   int damage=std::min(d.health,1000);d.health-=damage;impact.health_lost+=damage;++impact.hits;if(!d.health)++impact.deaths;
   cancel_falling_rescue(i);release_nutrition(i);drop_haul(i,d.health?1:4);release_build(i);release(i);d.activity=0;
  }
 }
 // A pure, bounded plan: no water, terrain, or ownership mutations during search.
 static constexpr size_t hydraulicDisplacementLimit=4096;
 struct HydraulicDisplacementPlan {
  std::array<std::pair<int,int>,7> transfers{};
  int used=0,remaining=0;
  size_t visited=0,neighborProbes=0;
  bool budgetExhausted=false;
 };
 HydraulicDisplacementPlan plan_hydraulic_displacement(int b) const {
  HydraulicDisplacementPlan result;
  if(!water_cell(b)||hydraulic.count(b)||!tiles[b].water)return result;
  result.remaining=tiles[b].water;result.visited=1;
  uint32_t remainingEnergy=(coupledHeat&&phaseEnabled)?heat[b]:0;
  auto admit=[&](int a){int q=std::min(result.remaining,std::max(0,water_capacity(a)-tiles[a].water));
   if(coupledHeat&&phaseEnabled){const uint32_t t=(remainingEnergy-latent(b))/(capacity(b)-tiles[b].water+result.remaining);if(t)q=std::min(q,int((maxThermalEnergy-heat[a])/t));remainingEnergy-=t*uint32_t(q);}
   if(q){result.transfers[result.used++]={a,q};result.remaining-=q;}};
  if(!extendedHydraulicDisplacement){
   auto ns=neighbors(b);for(int k:{5,0,1,2,3}){++result.neighborProbes;int a=ns[k];if(!water_cell(a)||hydraulic.count(a))continue;admit(a);if(!result.remaining)break;}
  }else{
   // Membership is unordered, but traversal is exclusively the ordered FIFO.
   std::unordered_set<int> visited{b};std::vector<int> frontier{b};
   for(size_t cursor=0;cursor<frontier.size()&&result.remaining&&visited.size()<hydraulicDisplacementLimit;++cursor){
    auto ns=neighbors(frontier[cursor]);
    for(int k:{5,0,1,2,3,4}){
     ++result.neighborProbes;int a=ns[k];if(!water_cell(a)||hydraulic.count(a)||water_capacity(a)<=0||!visited.insert(a).second)continue;
     admit(a);if(!result.remaining||visited.size()==hydraulicDisplacementLimit)break;
     frontier.push_back(a);
    }
   }
   result.visited=visited.size();result.budgetExhausted=result.remaining>0&&result.visited==hydraulicDisplacementLimit;
  }
  return result;
 }
 // Preflight the entire displacement before committing any water movement.
 // No water is destroyed, and hydraulic boundary cells are not modified.
 bool hydraulic_masonry_burial(int b){
  if(!hydraulicDebrisBurial||(thermalEnabled&&!coupledHeat)||((coupledHeat&&phaseEnabled)&&(steam[b]||(coupledMagma&&(magma[b]||rock[b]))))||!water_cell(b)||!tiles[b].water||hydraulic.count(b)||tiles[b].stairs||construction_owned(b)||structuralStockpiles.count(b)||tiles[b].designation)return false;
  int below=neighbors(b)[4];if(below<0||!solid(below)||!graph_grounded(below))return false;
  structural_index();auto found=structuralOccupancy.find(b);if(found==structuralOccupancy.end()||std::none_of(found->second.begin(),found->second.end(),[&](size_t i){return dwarves[i].health>0;}))return false;
  auto plan=plan_hydraulic_displacement(b);if(plan.remaining)return false;
  for(int k=0;k<plan.used;++k)water_move(b,plan.transfers[k].first,plan.transfers[k].second);
  if(structural_impact(b))throw std::logic_error("hydraulic debris impact requires burial");
  auto& t=tiles[b];t.material=1;t.hardness=1;t.ore=0;tiles.changed(b);topology_removed(b);structural_restart();return true;
 }
 void masonry_impact(int b){
  if(floodedDebrisImpact&&b>=0&&tiles[b].water){if(!hydraulic_masonry_burial(b))flooded_masonry_impact(b);return;}
  if(!debrisImpact||!pass(b)||((coupledHeat&&phaseEnabled)&&(steam[b]||(coupledMagma&&(magma[b]||rock[b]))))||tiles[b].water||tiles[b].stairs||construction_owned(b)||structuralStockpiles.count(b)||tiles[b].designation)return;
  int below=neighbors(b)[4];if(below<0||!solid(below)||!graph_grounded(below))return;
  // Rebuild occupancy after all falling workers have reached their landings.
  structural_index();auto found=structuralOccupancy.find(b);if(found==structuralOccupancy.end()||std::none_of(found->second.begin(),found->second.end(),[&](size_t i){return dwarves[i].health>0;}))return;
  if(structural_impact(b))throw std::logic_error("debris impact requires burial");
  auto& t=tiles[b];t.material=1;t.hardness=1;t.ore=0;tiles.changed(b);topology_removed(b);structural_restart();
 }
 // Pre-tick risk predicate for a first impact from already loose masonry.
 // This is an observation, not a gravity operation: no item or worker is
 // moved, and no availability entry is changed. Include stored loose kits
 // that have lost support, regardless of present landing occupancy because
 // worker gravity runs before item impact. A stable kit is not a trigger.
 // The first structural phase of tick can itself displace terrain onto
 // a worker or remove support for a later gravity phase. Use the existing
 // scan-only proof: a dirty scanner is not automatically a collapse risk,
 // and idle incremental worlds with no deferred collapse stay on the
 // fast path. Nonincremental structural phases have no such proof.
 bool strict_structural_impact_pending()const{
  if(!structuralEnabled||!populatedStructural||dwarves.empty())return false;
  if(!incrementalStructural)return true;
  if(!structuralStage)return !deferredCollapse.empty();
  return !structural_scan_only();
 }
 // Later structural failure can release supported masonry after the first
 // scanner has finished. Conservatively protect scheduled demolition,
 // strength-enabled installed construction, and heated natural stair
 // foundations. Do not predict the exact failure dose from pre-diffusion
 // temperature: heat can move during this same tick.
 // Scheduled demolition's public preview and lifecycle helpers report
 // resource/internal failure as -3. In this strict protected scheduler
 // scope, propagate that failure instead of treating it as ordinary
 // admission rejection or resetting a job after a partially executed tick.
 bool strict_demolition_tick_atomicity()const{
  return strictRepairClaims&&concurrentDisasterRecovery&&debrisImpact&&generalizedFrontierRecovery&&bool(burial);
 }
 bool strict_late_structural_impact_pending()const{
  if(scheduledDemolition&&!demolitionJobs.empty())return true;
  if(coupledStrength&&(!builtKits.empty()||!columnKits.empty()||!surfaceKits.empty()))return true;
  if(geologicalDegradation&&!naturalStairs.empty()){
   if(!thermalActive.empty())return true;
   for(int lower:naturalStairs){int foot=neighbors(lower)[4];if(geological_footing_eligible(foot)&&temperature(foot)>650)return true;}
  }
  return false;
 }
 bool strict_falling_impact_pending()const{
  if(!surfaceGravity||!debrisImpact)return false;
  for(int id:materialAvailable[4]){
   const auto& v=items[id];
   if((v.state==0||v.state==3)&&v.tile>=0&&gravity_landing(v.tile)!=v.tile)return true;
  }
  return false;
 }
 void resolve_surface_gravity(){if(!surfaceGravity)return;
  for(size_t i=0;i<dwarves.size();++i){auto& d=dwarves[i];if(!d.health||(burial&&burial->buried(uint32_t(i+1))))continue;int a=index(d.x,d.y,d.z),b=gravity_landing(a);if(a==b)continue;
   // Impact invalidates service ownership immediately, even at the final gravity boundary.
   if(impactRecovery){auto id=uint32_t(i+1);for(auto& e:demolitionJobs)if(e.second.worker==id)reset_demolition(e.second);demolitionWorked.erase(id);evacuationRoutes.erase(id);}
   // Falling terrain workers cannot continue their old work face. Keep the
   // original pin so a surviving or replacement worker can replan from the
   // actual landing. Do not alter historical non-strict trajectories.
   if(strictRepairClaims&&concurrentTerrainRecovery){
    if(terrainAccessDig.worker==int(i+1))terrainAccessDig={};
    if(secondaryTerrainDig.worker==int(i+1))secondaryTerrainDig={};
   }
   cancel_falling_rescue(i);drop_haul(i,d.health<=250*(d.z-pos(b)[2])?4:1);release_nutrition(i);release_build(i);release(i);routes[i]=Route{};auto p=pos(b);int levels=d.z-p[2];d.x=p[0];d.y=p[1];d.z=p[2];d.health=std::max(0,d.health-250*levels);d.activity=0;}
  // Release reservations before moving any resource. Held inputs are released with the primary haul.
  for(size_t i=0;i<hauling.size();++i){int id=hauling[i];if(id<0)continue;const auto& item=items[id];bool falling=gravity_landing(item.tile)!=item.tile||gravity_landing(item.destination)!=item.destination;
   // Remote held inputs may lose support independently of the primary haul.
   auto held=smeltHeld.equal_range(item.destination);for(auto h=held.first;h!=held.second&&!falling;++h){int a=items[h->second].tile;falling=gravity_landing(a)!=a;}
   if(falling)drop_haul(i);
  }
  for(size_t i=0;i<nutrition.size();++i){int id=nutrition[i];if(id>=0&&gravity_landing(items[id].tile)!=items[id].tile)release_nutrition(i);}
  std::set<int> masonryLandings;
  for(size_t i=0;i<items.size();++i){auto& v=items[i];if(v.state!=0&&v.state!=3)continue;int a=v.tile,b=gravity_landing(a);if(a==b)continue;if(v.state==3&&structuralStockpiles.count(a)&&pass(a))free_destination_insert(a);v.state=0;v.worker=0;v.destination=-1;v.storedInput=false;relocate_structural_item(int(i),b);material_erase(v.type,int(i));looseItems.erase(int(i));refresh_structural_items(b);if(debrisImpact&&v.type==4)masonryLandings.insert(b);}
  for(int b:masonryLandings)masonry_impact(b);
 }
 void release_surface_kit(int a){auto k=surfaceKits.find(a);if(k==surfaceKits.end())return;int id=k->second;if(structuralHistory)for(auto e:constructionTargets)if(e.second==a){history_destroy(a,structuralWorkshops.at(e.first).recipe,id);break;}auto& v=items[id];v.state=0;v.tile=a;v.worker=0;v.destination=-1;v.storedInput=false;retired.erase(id);spatial_insert(a,id);refresh_structural_items(a);}
 // A terrain edit affects its own walking volume and the cell directly above it.
 void dirty_surface_neighborhood(int a){if(a<0)return;dirtyChunks.insert(chunk(a));int above=neighbors(a)[5];if(above>=0)dirtyChunks.insert(chunk(above));connectivityDirty=true;}
 // Derived positive certificates for live construction; never serialized.
 struct StructureCertificate {int recipe;std::vector<std::pair<int,uint64_t>> dependencies;};
 std::map<int,StructureCertificate> structureCertificates;
 std::map<int,std::set<int>> structureDependents;
 uint64_t structureChecks=0,structureHits=0,structureReverseVisits=0;
 // Ordered candidate keys reproduce historical phase/ledger order. Derived only.
 struct StructureWork {int recipe,key;};
 bool structureWorklistEnabled=true,structureWorkReady=false;
 std::map<int,StructureWork> structureWork;
 std::array<std::set<int>,3> structurePending;
 std::vector<uint64_t> structureSeenRevisions;
 uint64_t structureSeenMutation=0,structureRevisionVisits=0,structureRevisionSkips=0;
 uint64_t structureCandidateVisits=0,structureBootstrapVisits=0;
 static int structure_phase(int r){return r<=10?0:r==14?1:2;}
 bool use_structure_worklist()const{return staircaseSupport&&structureWorklistEnabled;}
 void queue_structure_work(int a){auto it=structureWork.find(a);if(it!=structureWork.end())structurePending[structure_phase(it->second.recipe)].insert(it->second.key);}
 void register_structure_work(int a,int r,int staging){if(!use_structure_worklist()||!structureWorkReady)return;structureWork.insert_or_assign(a,StructureWork{r,r<=10?a:staging});queue_structure_work(a);}
 void retire_structure_work(int a){auto it=structureWork.find(a);if(it==structureWork.end())return;structurePending[structure_phase(it->second.recipe)].erase(it->second.key);structureWork.erase(it);}
 void reset_structure_work(){structureWorkReady=false;structureWork.clear();for(auto& q:structurePending)q.clear();structureSeenRevisions.clear();structureSeenMutation=0;structureCertificates.clear();structureDependents.clear();}
 void erase_structure_certificate(int a){auto it=structureCertificates.find(a);if(it==structureCertificates.end())return;for(auto d:it->second.dependencies){auto rev=structureDependents.find(d.first);if(rev!=structureDependents.end()){rev->second.erase(a);if(rev->second.empty())structureDependents.erase(rev);}}structureCertificates.erase(it);}
 void invalidate_structure_dependency(int k,bool revisionOnly=false){auto it=structureDependents.find(k);if(it==structureDependents.end())return;std::vector<int> affected(it->second.begin(),it->second.end());for(int q:affected){++structureReverseVisits;
  if(revisionOnly){auto cert=structureCertificates.find(q);if(cert==structureCertificates.end())continue;bool stale=false;for(auto d:cert->second.dependencies)if(d.first==k&&d.second!=tiles.revisions[k]){stale=true;break;}if(!stale)continue;}
  queue_structure_work(q);erase_structure_certificate(q);}}
 void invalidate_structure_chunk(int a){if(staircaseSupport&&a>=0)invalidate_structure_dependency(chunk(a));}
 void synchronize_structure_work(){
  if(!use_structure_worklist())return;
  if(!structureWorkReady){reset_structure_work();structureWorkReady=true;structureSeenRevisions=tiles.revisions;structureSeenMutation=tiles.mutationRevision;tiles.clear_changed_chunks();
   for(auto k:builtKits){++structureBootstrapVisits;if(!k.second.destroyed){int r=completed_built_recipe(k.first);if(r)register_structure_work(k.first,r,k.first);}}
   for(auto e:constructionTargets){++structureBootstrapVisits;auto w=structuralWorkshops.find(e.first);if(w==structuralWorkshops.end()||w->second.orders)continue;int r=w->second.recipe;if((r==14&&!destroyedColumns.count(e.second))||(r>=11&&r<=13&&!destroyedSurfaces.count(e.second)))register_structure_work(e.second,r,e.first);}
   return;
  }
  // Catch revisions outside a topology callback, including two-cell moves.
  if(structureSeenMutation==tiles.mutationRevision){++structureRevisionSkips;return;}
  // Sort the deduplicated queue to retain the former chunk-index ordering.
  std::sort(tiles.changedChunks.begin(),tiles.changedChunks.end());
  for(int k:tiles.changedChunks){++structureRevisionVisits;if(structureSeenRevisions[k]!=tiles.revisions[k]){structureSeenRevisions[k]=tiles.revisions[k];invalidate_structure_dependency(k,true);}}
  tiles.clear_changed_chunks();
  structureSeenMutation=tiles.mutationRevision;
 }
 template<class F> void visit_structure_candidates(int phase,F action){
  if(!use_structure_worklist()){
   if(phase==0){for(auto& k:builtKits)if(!k.second.destroyed){++structureCandidateVisits;action(k.first,completed_built_recipe(k.first));}}
   else for(auto e:constructionTargets){++structureCandidateVisits;int a=e.second,r=phase==1?(completed_column(a)?14:0):constructed_surface(a);if(r&&(!staircaseSupport||(phase==1?!destroyedColumns.count(a):!destroyedSurfaces.count(a))))action(a,r);}
   return;
  }
  // The enclosing topology callback has synchronized all revisions. Internal
  // destruction marks explicitly invalidate dependencies before mutating tiles.
  auto& q=structurePending[phase];int cursor=-1;
  // Re-query by key after every action, including recursive topology callbacks.
  // Earlier keys remain pending: the historical pass cannot revisit them.
  for(;;){auto it=q.upper_bound(cursor);if(it==q.end())break;cursor=*it;q.erase(it);int a=phase==0?cursor:constructionTargets.at(cursor);auto work=structureWork.find(a);if(work==structureWork.end())continue;int r=work->second.recipe;++structureCandidateVisits;action(a,r);}
 }
 bool structure_supported(int a,int r){
  if(coupledStrength&&a==thermalFailedSite)return false;
  auto supported=[&](std::set<int>* deps){if(deps)deps->insert(chunk(a));if(r==7||r==14)return solid(a)&&graph_grounded(a,deps);if(r>=8&&r<=10)return !solid(a)&&tiles[a].stairs==r-6&&(!staircaseSupport||staircase_supported(a,deps));return (fluidEnabled?!solid(a):pass(a))&&infrastructure_supported(a,r,deps);};
  if(!staircaseSupport)return supported(nullptr);
  auto it=structureCertificates.find(a);if(it!=structureCertificates.end()){bool valid=it->second.recipe==r;for(auto d:it->second.dependencies)if(tiles.revisions[d.first]!=d.second){valid=false;break;}if(valid){++structureHits;return true;}erase_structure_certificate(a);}
  ++structureChecks;std::set<int> deps;if(!supported(&deps))return false;
  StructureCertificate cert{r,{}};for(int k:deps){cert.dependencies.emplace_back(k,tiles.revisions[k]);structureDependents[k].insert(a);}structureCertificates.emplace(a,std::move(cert));return true;
 }
 void invalidate_built_kits(){
  if(!builtKitProvenance)return;
  std::vector<int> cleared;
  visit_structure_candidates(0,[&](int a,int r){bool failed=r>=7&&!structure_supported(a,r);if(!failed)return;
   auto& k=builtKits.at(a);history_destroy(a,r,k.item);k.destroyed=true;retire_structure_work(a);invalidate_structure_chunk(a);int id=k.item;auto& v=items[id];v.state=0;v.tile=a;v.worker=0;v.destination=-1;v.storedInput=false;retired.erase(id);spatial_insert(a,id);
   if(r==7&&solid(a)){excavate_phase_rock(a);auto& t=tiles[a];t.material=t.hardness=t.ore=0;if(burial)for(auto uid:burial->recover(uint32_t(a),false))structuralOccupancy[a].insert(uid-1);if(concurrentRescue)cancel_rescue_job(uint32_t(a));tiles.changed(a);cleared.push_back(a);}
   if(staircaseSupport&&r>=8&&tiles[a].stairs){tiles[a].stairs=0;tiles.changed(a);invalidate_ground_chunk(a);}
   refresh_structural_items(a);dirty_surface_neighborhood(a);invalidate_rescue_topology(a);
  });
  for(int a:cleared)topology_added(a);
 }
 void invalidate_surfaces(int changed=-1){if(!surfaceNavigation)return;invalidate_ground_chunk(changed);invalidate_structure_chunk(changed);if(changed<0)reset_structure_work();synchronize_structure_work();invalidate_built_kits();if(graphSupport){std::vector<int> failed;visit_structure_candidates(1,[&](int a,int r){if(!structure_supported(a,r)&&destroyedColumns.insert(a).second){retire_structure_work(a);if(solid(a)||debrisEnabled){invalidate_structure_chunk(a);failed.push_back(a);}}});for(int a:failed){excavate_phase_rock(a);auto& t=tiles[a];t.material=t.hardness=t.ore=0;if(debrisEnabled){auto k=columnKits.find(a);if(k!=columnKits.end()){int id=k->second;history_destroy(a,14,id);auto& v=items[id];v.state=0;v.tile=a;v.worker=0;v.destination=-1;v.storedInput=false;retired.erase(id);spatial_insert(a,id);refresh_structural_items(a);}}if(burial)for(auto id:burial->recover(uint32_t(a),false))structuralOccupancy[a].insert(id-1);if(concurrentRescue)cancel_rescue_job(uint32_t(a));tiles.changed(a);}for(int a:failed)topology_added(a);}visit_structure_candidates(2,[&](int a,int recipe){if(!structure_supported(a,recipe)&&destroyedSurfaces.insert(a).second){retire_structure_work(a);invalidate_structure_chunk(a);dirty_surface_neighborhood(a);if(graphSupport)invalidate_rescue_topology(a);if(surfaceDebris)release_surface_kit(a);}});for(auto& route:routes)route=Route{};if(graphSupport&&changed>=0)dirty_surface_neighborhood(changed);else for(int k=0;k<int(tiles.chunks.size());++k)dirtyChunks.insert(k);connectivityDirty=true;}
 bool pass(int i)const{return i>=0&&tiles[i].material==0&&tiles[i].water<7;}
 std::array<int,6> neighbors(int i)const{auto p=pos(i);return {index(p[0]-1,p[1],p[2]),index(p[0]+1,p[1],p[2]),index(p[0],p[1]-1,p[2]),index(p[0],p[1]+1,p[2]),index(p[0],p[1],p[2]-1),index(p[0],p[1],p[2]+1)};}
 static bool stair_up(int v){return v==1||v==2||v==4;}
 static bool stair_down(int v){return v==1||v==3||v==4;}
 bool vertical_edge(int a,int b,int dir)const{return dir==5?(stair_up(tiles[a].stairs)&&stair_down(tiles[b].stairs)):(stair_down(tiles[a].stairs)&&stair_up(tiles[b].stairs));}
 bool edge(int a,int b,int dir)const{return walkable(b)&&(!surfaceNavigation||walkable(a))&&(dir<4||vertical_edge(a,b,dir));}
 explicit DFWorld(DFConfig cfg):c(cfg),rng(cfg.seed),tiles(c.width,c.height,c.levels),tasks(c.dwarves),routes(c.dwarves),hauling(c.dwarves,-1),nutrition(c.dwarves,-1),building(c.dwarves,-1){
  // Seeded block terrain with a continuous starting surface and underground ore.
  int surface=c.levels/2;
  for(int z=0;z<c.levels;++z)for(int y=0;y<c.height;++y)for(int x=0;x<c.width;++x){auto& t=tiles[index(x,y,z)];auto r=random();t.material=z<surface?(z==surface-1?2:1):0;t.hardness=t.material==1?5+int(r%5):t.material==2?2:0;t.temperature=20+(surface-z)/3;t.ore=t.material==1&&r%11==0?1:0;}
  // Open a stone-faced test chamber on the starting layer.
  for(int y=0;y<c.height;++y){auto& t=tiles[index(c.width-1,y,surface)];t.material=1;t.hardness=5;t.ore=y%3==0;}
  s.food=c.dwarves*5;s.drink=c.dwarves*8;s.iron_ore=4;s.coal=4;s.raw_meat=10;
  for(int i=0;i<c.dwarves;++i){DFDwarf d{};d.id=i+1;d.x=i%(c.width-1);d.y=(i/(c.width-1))%c.height;d.z=surface;d.food=6000+int(random()%3001);d.drink=6000+int(random()%3001);d.sleep=6000+int(random()%3001);d.social=4000+int(random()%4001);d.work=3000+int(random()%4001);d.health=d.stamina=10000;d.mood=6500;d.stress=2000;d.mining=1+int(random()%5);d.crafting=2;d.farming=1;dwarves.push_back(d);}
 }
 // Profile 1 uses integer-only, coordinate-addressed noise. It does not consume
 // simulation RNG state, so generation order cannot perturb worker initialization.
 static uint32_t geo_hash(uint32_t seed,int x,int y,int channel){
  uint32_t h=seed ^ (uint32_t(x)*0x9e3779b9u) ^ (uint32_t(y)*0x85ebca6bu) ^ (uint32_t(channel)*0xc2b2ae35u);
  h^=h>>16;h*=0x7feb352du;h^=h>>15;h*=0x846ca68bu;return h^(h>>16);
 }
 int geo_noise(int x,int y,int spacing,int channel) const {
  int ix=x/spacing,iy=y/spacing,fx=x%spacing,fy=y%spacing;
  auto v=[&](int a,int b){return int(geo_hash(c.seed,a,b,channel)%1024);};
  return (v(ix,iy)*(spacing-fx)*(spacing-fy)+v(ix+1,iy)*fx*(spacing-fy)+v(ix,iy+1)*(spacing-fx)*fy+v(ix+1,iy+1)*fx*fy)/(spacing*spacing);
 }
 void generate_geology(){
  generationProfile=1;
  const int base=c.levels/2,cx=c.width/2,cy=c.height/2;
  const int x0=c.width/4,x1=c.width-x0,y0=c.height/4,y1=c.height-y0;
  std::vector<int> surface(size_t(c.width)*c.height);
  for(int y=0;y<c.height;++y)for(int x=0;x<c.width;++x){
   int amplitude=std::min(7,c.levels/4);
   int relief=(geo_noise(x,y,16,1)-512)*amplitude/512+(geo_noise(x,y,8,2)-512)*amplitude/1024;
   int h=std::clamp(base+relief,3,c.levels-2);
   if(x>=x0&&x<x1&&y>=y0&&y<y1)h=base;
   surface[y*c.width+x]=h;
   int coal=geo_noise(x,y,8,3),iron=geo_noise(x,y,12,4);
   int coalDepth=2+geo_noise(x,y,16,5)/512;
   int ironDepth=std::min(base-1,4+geo_noise(x,y,16,6)*std::max(1,base-4)/1024);
   for(int z=0;z<c.levels;++z){auto& t=tiles[index(x,y,z)];t={};int depth=h-z;t.temperature=20+depth/3;
    if(depth<=0)continue;
    if(depth==1){t.material=2;t.hardness=2;continue;}
    t.material=1;t.hardness=depth<=std::max(3,c.levels/6)?5:depth<=std::max(5,c.levels/3)?8:12;
    if(depth==coalDepth&&coal>=550)t.ore=2;
    else if(std::abs(depth-ironDepth)<=1&&iron>=600)t.ore=1;
   }
  }
  // Overlapping integer ellipsoids form chamber complexes; preserve the soil
  // cap, bottom bedrock, and the central embark shaft's surrounding rock.
  int chambers=std::max(2,c.width*c.height/512);
  for(int n=0;n<chambers;++n){
   uint32_t h=geo_hash(c.seed,n,0,7),j=geo_hash(c.seed,n,0,8);
   int x=n==0?c.width/4:3+int(h%uint32_t(c.width-6));
   int y=n==0?c.height/4:3+int(j%uint32_t(c.height-6));
   int z=1+int((h>>16)%uint32_t(std::max(1,base-3)));
   int rx=std::min(c.width/4,3+int((j>>16)%6)),ry=std::min(c.height/4,3+int((h>>24)%6)),rz=std::min(3,std::max(1,base/4));
   for(int zz=std::max(1,z-rz);zz<=std::min(c.levels-2,z+rz);++zz)
   for(int yy=std::max(1,y-ry);yy<=std::min(c.height-2,y+ry);++yy)
   for(int xx=std::max(1,x-rx);xx<=std::min(c.width-2,x+rx);++xx){
    if(std::abs(xx-cx)<=3&&std::abs(yy-cy)<=3)continue;
    if(surface[yy*c.width+xx]-zz<3)continue;
    int dx=xx-x,dy=yy-y,dz=zz-z;
    if(dx*dx*ry*ry*rz*rz+dy*dy*rx*rx*rz*rz+dz*dz*rx*rx*ry*ry>rx*rx*ry*ry*rz*rz)continue;
    auto& t=tiles[index(xx,yy,zz)];t.material=t.hardness=t.ore=0;
   }
  }
  // Explicit embark infrastructure: dry, connected stair shaft and two
  // exposed starter seams. These guarantees are part of profile 1, not random luck.
  for(int z=base-3;z<=base;++z){auto& t=tiles[index(cx,cy,z)];t.material=t.hardness=t.ore=0;t.stairs=1;}
  for(int y=cy-1;y<=cy+1;++y)for(int x=cx+1;x<=cx+2;++x){
   tiles[index(x,y,base-2)].ore=2;tiles[index(x,y,base-3)].ore=1;
  }
  for(size_t i=0;i<dwarves.size();++i){auto& d=dwarves[i];d.x=x0+int(i%size_t(x1-x0));d.y=y0+int((i/size_t(x1-x0))%size_t(y1-y0));d.z=base;}
 }
 // FE-027: the recipe field binds the consumer; secondary_uid carries
 // the exact enthalpy removed only on consumption. No synthetic endpoint.
 void trace_nutrition(int id,int actor,int state,int worker,int destination){
  if(nutritionTrace&&productionTraceWorld==this&&productionTrace)
   trace_production(id,13,actor,items[id].tile,items[id].type,state,worker,destination,state==4?int(items[id].enthalpy):0);
 }
 // A nutritional reservation is exclusive and persists as item state 9.
 void release_nutrition(size_t i){int id=nutrition[i];if(id<0)return;auto& v=items[id];int restored=(structuralNutritionReservations&&v.destination==v.tile&&structuralStockpiles.count(v.tile))?3:0;trace_nutrition(id,dwarves[i].id,restored,0,-1);v.state=restored;v.worker=0;v.destination=-1;if((!unrestrictedFluid&&!structuralNutritionReservations)||pass(v.tile)){if(v.state==0)looseItems.insert(id);material_insert(v.type,id);}nutrition[i]=-1;routes[i].reset();}
 bool nourish(size_t i){auto& d=dwarves[i];int a=index(d.x,d.y,d.z),id=nutrition[i];
  if(id<0){if(d.drink>=3000&&d.food>=3000)return false;int best=-1,dist=0;
   // Prefer thirst relief, then meals, then raw crops. Rotate bounded probes.
   std::vector<int> selectedPath;
   if(nutritionRecovery){
    // A bounded rotating sample, ranked by distance, with route validation before reservation.
    int remaining=4096;
    for(int type:{11,10,9}){
     if(type==11?d.drink>=3000:d.food>=3000)continue;
     auto& ids=materialAvailable[type];if(ids.empty())continue;
     auto it=ids.lower_bound(int((uint64_t(s.tick)+d.id)%items.size()));if(it==ids.end())it=ids.begin();
     std::vector<std::pair<int,int>> candidates;
     for(size_t n=0;n<std::min<size_t>(32,ids.size());++n){int j=*it;if(++it==ids.end())it=ids.begin();int b=items[j].tile;if(!unsafe_heat(b)&&connected(a,b))candidates.emplace_back(distance(a,b),j);}
     std::sort(candidates.begin(),candidates.end());
     for(auto candidate:candidates){int j=candidate.second,b=items[j].tile;if(a==b){best=j;break;}
      if(budget<=0||remaining<=0){++work.deferred;break;}
      DFRouteStats st{};std::vector<int> path;++work.searches;
      // Share the per-worker allowance across alternatives, rather than exhaust it on one.
      int rc=safe_route(a,b,uint32_t(std::min({1024,budget,remaining})),path,st);
      budget-=int(st.operations);remaining-=int(st.operations);work.expansions+=st.operations;
      if(rc==0&&path.size()<=4096){best=j;selectedPath=std::move(path);break;}
      if(rc==-4)++work.deferred;
     }if(best>=0||budget<=0||remaining<=0)break;
    }
   }else{
   for(int type:{11,10,9}){if(type==11?d.drink>=3000:d.food>=3000)continue;auto& ids=materialAvailable[type];if(ids.empty())continue;auto it=ids.lower_bound(int((uint64_t(s.tick)+d.id)%items.size()));if(it==ids.end())it=ids.begin();for(size_t n=0;n<std::min<size_t>(32,ids.size());++n){int j=*it;if(++it==ids.end())it=ids.begin();if(!connected(a,items[j].tile))continue;int dd=distance(a,items[j].tile);if(best<0||dd<dist){best=j;dist=dd;}}if(best>=0)break;}
   }
   if(best<0)return false;
   drop_haul(i);release_build(i);release(i);auto& v=items[best];if(v.state==3)free_destination_insert(v.tile);else looseItems.erase(best);material_erase(v.type,best);v.state=9;v.worker=d.id;v.destination=-1;nutrition[i]=id=best;
   if(!selectedPath.empty()){auto& r=routes[i];r.start=a;r.goal=v.tile;r.hierarchical=true;r.path=std::move(selectedPath);}
  }
  auto& v=items[id];d.activity=v.type==11?3:2;if(a==v.tile){if(v.type==11)d.drink=10000;else d.food=10000;retire(id);if(longHorizon){if(v.type==11)++drinkConsumed;else ++foodConsumed;}nutrition[i]=-1;routes[i]=Route{};return true;}
  int step=next(i,a,v.tile);if(step==-2)return true;if(step<0){release_nutrition(i);return true;}auto p=pos(step);d.x=p[0];d.y=p[1];d.z=p[2];return true;
 }
 // Local consumption is atomic; remote nutrition reservations are a later increment.
 bool structural_remote_nourish(size_t i){
  auto& d=dwarves[i];int a=index(d.x,d.y,d.z),id=nutrition[i];if(!pass(a))return false;
  if(id<0){const bool emergency=survivableBridgeRecovery&&(salvageProject.lower>=0||bridge_disaster_pending());const int threshold=emergency?4500:3000;
   if(d.drink>=threshold&&d.food>=threshold)return false;int best=-1;
   for(int type:{11,10,9}){if(type==11?d.drink>=threshold:d.food>=threshold)continue;const auto& ids=componentReadinessScheduling?indexed_pool(type,a):materialAvailable[type];if(ids.empty())continue;auto it=ids.lower_bound(int((uint64_t(s.tick)+d.id)%items.size()));if(it==ids.end())it=ids.begin();int dist=INT_MAX;for(size_t n=0;n<(componentReadinessScheduling?ids.size():std::min<size_t>(32,ids.size()));++n){if(componentReadinessScheduling)++nutritionCandidateVisits;int j=*it;if(++it==ids.end())it=ids.begin();auto& v=items[j];if(!pass(v.tile)||unsafe_item(j)||(coupledHeat&&unsafe_heat(v.tile))||!connected(a,v.tile))continue;int dd=distance(a,v.tile);if(emergency){if(budget<=0)break;std::vector<int> path;DFRouteStats st{};int rc=safe_route(a,v.tile,uint32_t(std::min(4096,budget)),path,st,true);budget-=int(st.operations);work.expansions+=st.operations;if(rc)continue;dd=int(path.size());}if(dd<dist){best=j;dist=dd;}}if(best>=0)break;}
   if(best<0)return false;drop_haul(i);release_build(i);release(i);auto& v=items[best];trace_nutrition(best,d.id,9,d.id,v.state==3?v.tile:-1);v.destination=v.state==3?v.tile:-1;looseItems.erase(best);material_erase(v.type,best);v.state=9;v.worker=d.id;nutrition[i]=id=best;
  }
  auto& v=items[id];if(!pass(v.tile)||unsafe_item(id)||(coupledHeat&&unsafe_heat(v.tile))){release_nutrition(i);return true;}d.activity=v.type==11?3:2;
  if(a==v.tile){trace_nutrition(id,d.id,4,0,-1);retire_item_heat(id);if(v.destination==a&&structuralStockpiles.count(a))free_destination_insert(a);spatial_erase(a,id);v.state=4;v.worker=0;v.destination=-1;nutrition[i]=-1;routes[i]=Route{};if(v.type==11)d.drink=10000;else d.food=10000;return true;}
  if(budget<=0)return true;DFRouteStats st{};std::vector<int> path;int rc=safe_route(a,v.tile,uint32_t(std::min(4096,budget)),path,st);budget-=int(st.operations);work.expansions+=st.operations;if(rc||path.size()<2){release_nutrition(i);return true;}auto p=pos(path[1]);d.x=p[0];d.y=p[1];d.z=p[2];return true;
 }
 bool structural_nourish(size_t i){if(structuralNutritionReservations)return structural_remote_nourish(i);auto& d=dwarves[i];int a=index(d.x,d.y,d.z);if(!pass(a))return false;auto it=itemsByTile.find(a);if(it==itemsByTile.end())return false;int id=-1;for(int type:{11,10,9}){if(type==11?d.drink>=3000:d.food>=3000)continue;for(int j:it->second){const auto& v=items[j];if(v.type==type&&(v.state==0||v.state==3)&&!unsafe_item(j)){id=j;break;}}if(id>=0)break;}if(id<0)return false;drop_haul(i);auto& v=items[id];trace_nutrition(id,d.id,4,0,-1);retire_item_heat(id);if(v.state==3)free_destination_insert(a);looseItems.erase(id);material_erase(v.type,id);spatial_erase(a,id);v.state=4;v.worker=0;v.destination=-1;if(v.type==11){d.drink=10000;d.activity=3;}else{d.food=10000;d.activity=2;}return true;}
 static int clamp(int v){return std::clamp(v,0,10000);}
 // Bounded deterministic fallback across equal/deeper traversable tiles.
 // The search is recomputed after fluid flow, so no stale escape path is saved.
 int escape_step(int at){
  if(!escapeBudget)return -1;
  struct Node{int tile,first;};std::vector<Node> q{{at,-1}};std::set<int> seen{at};
  for(size_t head=0;head<q.size()&&head<256&&escapeBudget;++head){--escapeBudget;auto n=q[head];auto ns=neighbors(n.tile);
   for(int k=0;k<6;++k){int b=ns[k];if(!(unrestrictedFluid?(b>=0&&tiles[b].material==0&&(!surfaceNavigation||gravity_landing(b)==b)&&(k<4||vertical_edge(n.tile,b,k))):edge(n.tile,b,k))||(coupledHeat&&unsafe_heat(b))||!seen.insert(b).second)continue;int first=n.first<0?b:n.first;
    if(tiles[b].water<(unrestrictedFluid?5:tiles[at].water)&&(!coupledHeat||!unsafe_heat(b)))return first;
    if(q.size()<256)q.push_back({b,first});
   }
  }return -1;
 }
 void environmental_damage(DFDwarf& d,int a,bool thermal){
  int t=thermal?temperature(a):0; int h=thermal?std::max(0,(t-330)/5):0,m=thermal?100*magma[a]:0,v=thermal&&t>=373?10*steam[a]:0,f=tiles[a].water==7?100:0;
  int loss=std::min(d.health,h+m+v+f); d.health=clamp(d.health-loss);
  if(!telemetry)return;
  env.temperature_damage+=h;env.magma_damage+=m;env.steam_damage+=v;env.drowning_damage+=f;env.actual_health_lost+=loss;
  if(!d.health){if((h>0)+(m>0)+(v>0)+(f>0)>1)++env.mixed_deaths;else if(h)++env.thermal_deaths;else if(m)++env.magma_deaths;else if(v)++env.steam_deaths;else if(f)++env.drowning_deaths;}
 }
 void evacuation_result(int b){if(telemetry){++env.evacuation_attempts;if(b>=0)++env.evacuation_steps;else ++env.evacuation_failures;}}
 int thermal_damage(int a) const {if(!thermalHazards||a<0)return 0;int t=temperature(a);return std::max(0,(t-330)/5)+100*magma[a]+(t>=373?10*steam[a]:0);}
 bool unsafe_heat(int a) const {return thermal_damage(a)>0;}
 // The supported origin can be flooded to depth seven and therefore non-walkable.
 // Permit departure, but never traverse another deep flooded or unsupported cell.
 bool thermal_transit(int a) const {return a>=0&&walkable(a)&&gravity_landing(a)==a&&tiles[a].water<5;}
 bool thermal_refuge(int a) const {return thermal_transit(a)&&!unsafe_heat(a)&&!steam[a]&&!magma[a];}
 bool thermal_exposed(int a) const {return unsafe_heat(a)||steam[a]||magma[a]||tiles[a].water>=5;}
 // Shared, bounded reverse search seeded by an actual forward-discovered
 // refuge. Every published next step has a finite chain to a refuge; no
 // unexpanded or truncated search is interpreted as physical infeasibility.
 int shared_thermal_escape(int at){
  if(solid(at)||gravity_landing(at)!=at)return -1;
  auto valid=[&](int a,int b,int k){return thermal_transit(b)&&(k<4||vertical_edge(a,b,k));};
  auto known=thermalEgressField.find(at);if(known!=thermalEgressField.end())return known->second;
  auto ns=neighbors(at);for(int k=0;k<6;++k)if(valid(at,ns[k],k)&&thermalEgressField.count(ns[k]))return ns[k];
  if(!escapeBudget)return -1;
  struct Node{int tile,parent;};std::vector<Node> q{{at,-1}};std::set<int> seen{at};int goal=-1;bool seed=false;
  // Give a single unknown origin at most 1024 pops before yielding. The
  // shared reverse field amortizes searches for other workers in the region.
  for(size_t h=0;h<q.size()&&h<1024&&escapeBudget&&goal<0;++h){--escapeBudget;auto a=q[h].tile;auto adjacent=neighbors(a);for(int k=0;k<6;++k){int b=adjacent[k];if(!valid(a,b,k)||!seen.insert(b).second)continue;
   q.push_back({b,int(h)});if(thermal_refuge(b)||thermalEgressField.count(b)){goal=int(q.size()-1);seed=thermal_refuge(b);break;}}}
  if(goal<0)return -1;
  const int refuge=q[goal].tile;int next=refuge;
  if(seed)thermalEgressField.emplace(refuge,-1);
  for(int j=q[goal].parent;j>=0;j=q[j].parent){int a=q[j].tile;if(thermal_transit(a))thermalEgressField.emplace(a,next);if(j==0)break;next=a;}
  const int first=next;
  if(seed){
   // Traverse reversed directional edges. Seed a new field at the refuge;
   // retain established paths and visit each local cell once in this sweep.
   std::vector<int> reverse{refuge};std::set<int> visited{refuge};
   for(size_t h=0;h<reverse.size()&&escapeBudget;++h){--escapeBudget;int b=reverse[h];auto adjacent=neighbors(b);for(int k=0;k<6;++k){int a=adjacent[k];if(!thermal_transit(a)||(k>=4&&!vertical_edge(a,b,k^1))||!visited.insert(a).second)continue;
    thermalEgressField.emplace(a,thermal_refuge(a)?-1:b);reverse.push_back(a);}}
  }
  return first;
 }
 // Continue discovery across ticks, even if a single origin needs more
 // than the global budget. Historical nodes are only candidates; no worker
 // follows these edges. A completed historical scan is not proof of current
 // physical infeasibility (terrain/phase changes can reopen paths).
 void append_thermal_discovery(int a,int parent){
  thermalDiscovery.push_back(a);
  try{thermalDiscoveryParents.push_back(parent);}catch(...){thermalDiscovery.pop_back();throw;}
  try{thermalDiscoverySeen.insert(a);}catch(...){thermalDiscoveryParents.pop_back();thermalDiscovery.pop_back();throw;}
 }
 void begin_thermal_discovery(int at){
  if(!thermalDiscovery.empty())return;
  append_thermal_discovery(at,-1);
  thermalDiscoveryOrigin=at;thermalDiscoveryResult=ThermalDiscoveryResult::Deferred;
 }
 void remember_thermal_seed(int a){
  if(std::find(thermalSeeds.begin(),thermalSeeds.end(),a)!=thermalSeeds.end())return;
  if(thermalSeeds.size()==thermalSeedLimit){std::rotate(thermalSeeds.begin(),thermalSeeds.begin()+1,thermalSeeds.end());thermalSeeds.back()=a;}
  else thermalSeeds.push_back(a);
 }
 void complete_thermal_discovery(size_t goal){
  std::vector<int> hint; // refuge first, followed by historical parents
  for(int i=int(goal);i>=0;i=thermalDiscoveryParents[size_t(i)])hint.push_back(thermalDiscovery[size_t(i)]);
  remember_thermal_seed(hint.front());thermalPathHint.swap(hint);
  clear_thermal_discovery();thermalDiscoveryResult=ThermalDiscoveryResult::Found;
 }
 void resume_thermal_discovery(){
  const bool fresh=thermalDiscoveryHead==0&&thermalDiscovery.size()==1;
  thermalDiscoveryOrigin=thermalDiscovery.empty()?-1:thermalDiscovery.front();
  while(thermalDiscoveryHead<thermalDiscovery.size()&&escapeBudget){
   int a=thermalDiscovery[thermalDiscoveryHead];--escapeBudget;
   if(thermal_refuge(a)){complete_thermal_discovery(thermalDiscoveryHead);return;}
   if((thermalDiscoveryHead==0&&!solid(a)&&gravity_landing(a)==a)||thermal_transit(a)){
    auto ns=neighbors(a);for(int k=0;k<6;++k){int b=ns[k];if(!thermal_transit(b)||(k>=4&&!vertical_edge(a,b,k))||thermalDiscoverySeen.count(b))continue;
     if(thermalDiscovery.size()==thermalDiscoveryLimit){clear_thermal_discovery();thermalDiscoveryResult=ThermalDiscoveryResult::StorageLimit;return;}
     append_thermal_discovery(b,int(thermalDiscoveryHead));
     if(thermal_refuge(b)){complete_thermal_discovery(thermalDiscovery.size()-1);return;}
    }
   }++thermalDiscoveryHead;
  }
  if(thermalDiscoveryHead==thermalDiscovery.size()){clear_thermal_discovery();thermalDiscoveryResult=fresh?ThermalDiscoveryResult::UnreachableCurrent:ThermalDiscoveryResult::ExhaustedSnapshot;}
  else thermalDiscoveryResult=ThermalDiscoveryResult::Deferred;
 }
 void seed_resumable_thermal_field(std::vector<int>& reverse){
  // Seed hints survive, but never stale movement edges. Only current safe
  // seeds are retained; reverse search traverses current directed edges.
  thermalSeeds.erase(std::remove_if(thermalSeeds.begin(),thermalSeeds.end(),[&](int a){return !thermal_refuge(a);}),thermalSeeds.end());
  for(int a:thermalSeeds)if(thermalEgressField.emplace(a,-1).second)reverse.push_back(a);
  // Validate the historical parent chain FROM the current refuge outward.
  // A path cell is published only after its complete suffix has been checked.
  // This lets reverse discovery expand along a long corridor rather than
  // repeatedly spending the full budget on a distant seed's neighborhood.
  if(!thermalPathHint.empty()&&!thermal_refuge(thermalPathHint.front()))thermalPathHint.clear();
  if(!thermalPathHint.empty()){
   int b=thermalPathHint.front();if(thermalEgressField.emplace(b,-1).second)reverse.push_back(b);
   for(size_t i=1;i<thermalPathHint.size()&&escapeBudget;++i){--escapeBudget;int a=thermalPathHint[i];auto ns=neighbors(a);auto it=std::find(ns.begin(),ns.end(),b);
    if(!thermal_transit(a)||it==ns.end()||(it-ns.begin()>=4&&!vertical_edge(a,b,int(it-ns.begin())))){thermalPathHint.resize(i);break;}
    if(thermalEgressField.emplace(a,thermal_refuge(a)?-1:b).second)reverse.push_back(a);b=a;
   }
  }

 }
 void expand_resumable_thermal_field(std::vector<int>& reverse,size_t& h,int reserve){
  for(;h<reverse.size()&&escapeBudget>reserve;++h){--escapeBudget;int b=reverse[h];auto ns=neighbors(b);
   for(int k=0;k<6;++k){int a=ns[k];if(!thermal_transit(a)||(k>=4&&!vertical_edge(a,b,k^1))||thermal_refuge(a))continue;
    if(thermalEgressField.emplace(a,b).second)reverse.push_back(a);
   }
  }
 }
 int known_resumable_step(int at) const {
  if(solid(at)||gravity_landing(at)!=at)return -1;
  auto known=thermalEgressField.find(at);if(known!=thermalEgressField.end())return known->second;
  auto ns=neighbors(at);for(int k=0;k<6;++k){int b=ns[k];if(thermal_transit(b)&&(k<4||vertical_edge(at,b,k))&&(thermal_refuge(b)||thermalEgressField.count(b)))return b;}
  return -1;
 }
 bool discovery_origin_covered() const {
  if(thermalDiscovery.empty())return false;int a=thermalDiscovery.front();
  return solid(a)||gravity_landing(a)!=a||thermal_refuge(a)||known_resumable_step(a)>=0;
 }
 int resumable_thermal_escape(int at){
  if(solid(at)||gravity_landing(at)!=at)return -1;
  if(!thermalFieldPrepared){
   thermalFieldPrepared=true;std::vector<int> reverse;size_t head=0;
   // Existing verified route hints get first service. A pending discovery
   // may have become unnecessary when the same route field expands farther
   // on a fresh tick. Reserve a bounded share for genuinely uncovered roots.
   seed_resumable_thermal_field(reverse);
   if(discovery_origin_covered())clear_thermal_discovery();
   if(!thermalDiscovery.empty()&&!reverse.empty()){
    expand_resumable_thermal_field(reverse,head,1024);
    if(discovery_origin_covered())clear_thermal_discovery();
   }
   if(thermalDiscovery.empty()&&reverse.empty())begin_thermal_discovery(at);
   if(!thermalDiscovery.empty()){
    resume_thermal_discovery();
    if(thermalDiscoveryResult==ThermalDiscoveryResult::Found)seed_resumable_thermal_field(reverse);
   }
   expand_resumable_thermal_field(reverse,head,0);
  }
  int step=known_resumable_step(at);if(step>=0)return step;
  // At most one pending origin. The next tick revalidates prior routes and
  // then resumes this search if its origin still lacks a safe gradient.
  if(thermalDiscovery.empty()&&thermalDiscoveryResult!=ThermalDiscoveryResult::UnreachableCurrent&&thermalDiscoveryResult!=ThermalDiscoveryResult::ExhaustedSnapshot&&thermalDiscoveryResult!=ThermalDiscoveryResult::StorageLimit)begin_thermal_discovery(at);
  return -1;
 }
 int thermal_escape(int at){
  if(resumableThermalEgress)return resumable_thermal_escape(at);
  if(sharedThermalEgress)return shared_thermal_escape(at);
  if(!escapeBudget)return -1;
  // The search queues at most 256 cells. A fixed open-addressed visited
  // table has room for the origin and all 6*256 neighbor examinations.
  // Preserve exact FIFO order, neighbor order and expansion accounting.
  struct Node{int tile,first;};std::array<Node,256> q;size_t tail=1;q[0]={at,-1};
  std::array<uint32_t,2048> seen{};
  auto visit=[&](int b){uint32_t key=uint32_t(b)+1;size_t h=(key*2654435761u)&2047u;while(seen[h]&&seen[h]!=key)h=(h+1)&2047u;if(seen[h])return false;seen[h]=key;return true;};visit(at);
  for(size_t h=0;h<tail&&escapeBudget;++h){--escapeBudget;auto n=q[h];auto ns=neighbors(n.tile);for(int k=0;k<6;++k){int b=ns[k];if(b<0||tiles[b].material||(coupledHeat&&gravity_landing(b)!=b)||(k>=4&&!vertical_edge(n.tile,b,k))||(basaltLogistics&&(!walkable(b)||tiles[b].water>=5||(n.tile==at?gravity_landing(at)!=at:!walkable(n.tile))))||!visit(b))continue;int first=n.first<0?b:n.first;if(!unsafe_heat(b)&&tiles[b].water<5&&(!basaltLogistics||(!steam[b]&&!magma[b])))return first;if(tail<q.size())q[tail++]={b,first};}}
  return -1;
 }
 // Natural stair pairs are grounded on an independent continuous column
 // of natural terrain. They never own or manufacture a masonry kit.
 bool natural_stair_footing(int a)const{
  if(a<0||a>=int(tiles.size())||pos(a)[2]==0)return false;
  for(int b=neighbors(a)[4];b>=0;b=neighbors(b)[4]){
   if(!solid(b)||builtKits.count(b)||columnKits.count(b)||destroyedColumns.count(b))return false;
   if(pos(b)[2]==0)return true;
  }return false;
 }
 // Installed natural stair foundations are required for ongoing access.
 // Do not excavate them as another recovery barrier, even after a project ends.
 bool installed_natural_footing(int a)const{
  if(a<0)return false;
  for(int lower:naturalStairs)for(int b=neighbors(lower)[4];b>=0;b=neighbors(b)[4])if(b==a)return true;
  return false;
 }
 bool natural_pair_valid(int a)const{
  if(a<0||a>=int(tiles.size())||!natural_stair_footing(a))return false;
  int b=neighbors(a)[5];return b>=0&&tiles[a].material==0&&tiles[b].material==0&&tiles[a].stairs==2&&tiles[b].stairs==3&&!builtKits.count(a)&&!builtKits.count(b)&&!columnKits.count(a)&&!columnKits.count(b);
 }
 bool natural_stairs_valid()const{
  if(naturalStairs.size()>naturalStairLimit||(!naturalStairRecovery&&!naturalStairs.empty()))return false;
  for(int a:naturalStairs)if(!natural_pair_valid(a))return false;
  if(!geologicalDegradation&&!geologicalDamage.empty())return false;
  for(auto e:geologicalDamage)if(!naturalStairs.count(e.first)||!e.second||e.second>=geologicalDamageLimit)return false;
  return true;
 }
 void prune_natural_stairs(){
  if(!naturalStairRecovery)return;
  for(auto it=naturalStairs.begin();it!=naturalStairs.end();){int a=*it;if(natural_pair_valid(a)){++it;continue;}
   int b=neighbors(a)[5];geologicalDamage.erase(a);naturalStairs.erase(it);
   if(tiles[a].stairs==2&&!builtKits.count(a)){tiles[a].stairs=0;tiles.changed(a);topology_removed(a);}
   if(b>=0&&tiles[b].stairs==3&&!builtKits.count(b)){tiles[b].stairs=0;tiles.changed(b);topology_removed(b);}
   structural_restart();it=naturalStairs.begin();
  }
 }
 bool natural_stair_candidate(int wall,int upperWorker=-1)const{
  if(!naturalStairRecovery||natural_stair_occupied()>=naturalStairLimit||!terrain_access_barrier(wall,upperWorker)||!natural_stair_footing(wall))return false;
  int top=neighbors(wall)[5];if(!salvage_open(top)||!walkable(top)||tiles[top].stairs||builtKits.count(top)||columnKits.count(top)||surfaceKits.count(top)||stockpiles.count(top)||workshops.count(top)||farms.count(top)||builds.count(top)||hydraulic.count(top)||pendingInfrastructureRepair.count(top)||destroyedSurfaces.count(top)||destroyedColumns.count(top))return false;
  auto n=neighbors(top);for(int k=0;k<4;++k)if(salvage_open(n[k])&&walkable(n[k])&&natural_stair_footing(n[k]))return true;return false;
 }
 // Existing horizontal records retain their encoding. A vertical record has
 // far directly above the natural barrier.
 // Persist final landing while advancing the current wall and work face.
 int terrain_corridor_direction(const TerrainAccessDig& q)const{
  auto n=neighbors(q.wall);for(int k=0;k<4;++k)if(n[k]==q.face){int a=q.wall;for(int count=1;count<=4;++count){a=neighbors(a)[k^1];if(a<0)break;if(a==q.far)return k^1;}break;}return -1;
 }
 bool terrain_corridor_safe(const TerrainAccessDig& q)const{
  int dir=terrain_corridor_direction(q);if(dir<0)return false;
  for(int a=q.wall;a!=q.far;a=neighbors(a)[dir])if(!terrain_access_barrier(a))return false;
  return true;
 }
 // A bounded simple sequence of same-level barriers, optionally ending in a
 // natural vertical carve. The fixed-size tail is part of envelope 149 only.
 // Envelope 159 reserves mask 16 for an exclusively downward staged route.
 bool staged_descent(const TerrainAccessDig& q)const{return multistageDownwardRecovery&&q.upward==16;}
 bool staged_descent_shape(const TerrainAccessDig& q)const{
  if(q.wall<0||q.route[0]!=q.wall||q.faces[0]!=q.face||q.far<0||q.far>=int(tiles.size()))return false;
  int last=-1;bool ended=false;
  for(unsigned j=0;j<q.route.size();++j){int a=q.route[j],f=q.faces[j];if(a==-1){if(f!=-1)return false;ended=true;continue;}
   if(ended||a<0||a>=int(tiles.size())||f<0||f>=int(tiles.size())||pos(a)[2]==0||neighbors(a)[5]!=f)return false;
   if(last>=0&&pos(last)[2]!=pos(f)[2])return false;
   auto p=pos(a);for(unsigned k=0;k<j;++k){auto b=pos(q.route[k]);if(p[0]==b[0]&&p[1]==b[1])return false;}
   last=a;
  }
  if(last<0)return false;auto ns=neighbors(last);return std::find(ns.begin(),ns.begin()+4,q.far)!=ns.begin()+4;
 }
 // Envelope 161: bit 9 marks a mixed project; bits 0..3 ascend,
 // bits 5..8 descend. Bit 4 remains reserved for legacy all-downward routes.
 static constexpr uint32_t mixedDirectionMarker=512u;
 bool mixed_project(const TerrainAccessDig& q)const{return mixedDirectionRecovery&&(q.upward&mixedDirectionMarker);}
 bool stage_down(const TerrainAccessDig& q,unsigned j)const{return staged_descent(q)||(mixed_project(q)&&(q.upward&(32u<<j)));}
 bool stage_vertical(const TerrainAccessDig& q,unsigned j)const{return stage_down(q,j)||(q.upward&(1u<<j));}
 int stage_end(const TerrainAccessDig& q,unsigned j)const{return (q.upward&(1u<<j))&&!stage_down(q,j)?neighbors(q.route[j])[5]:q.route[j];}
 bool mixed_shape(const TerrainAccessDig& q)const{
  if(!mixed_project(q)||(q.upward&~1007u)||q.wall<0||q.route[0]!=q.wall||q.faces[0]!=q.face||q.far<0||q.far>=int(tiles.size()))return false;
  auto valid=[&](int a){return a>=0&&a<int(tiles.size());};
  std::array<int,12> used{};unsigned count=0,nused=0;int end=-1;
  auto add=[&](int a){if(!valid(a)||nused>=used.size()||std::find(used.begin(),used.begin()+nused,a)!=used.begin()+nused)return false;used[nused++]=a;return true;};
  for(unsigned j=0;j<4;++j){int a=q.route[j],f=q.faces[j];bool down=stage_down(q,j),up=q.upward&(1u<<j);
   if(a==-1){if(f!=-1||down||up)return false;continue;}
   if(j!=count||!valid(a)||!valid(f)||(down&&up))return false;
   if(j&&pos(end)[2]!=pos(f)[2])return false;
   if(f!=end&&!add(f))return false;
   if(down){if(neighbors(a)[5]!=f)return false;}else{auto ns=neighbors(f);if(std::find(ns.begin(),ns.begin()+4,a)==ns.begin()+4)return false;}
   if(!add(a))return false;end=stage_end(q,j);if(up&&!add(end))return false;
   ++count;
  }
  if(!count)return false;
  for(unsigned j=0;j<count;++j)if(stage_vertical(q,j)){
   int a=q.route[j],top=neighbors(a)[5];
   for(unsigned k=0;k<count;++k)if(k!=j){int b=q.route[k];if(b==top)return false;
    for(int footing=neighbors(a)[4];footing>=0;footing=neighbors(footing)[4])if(b==footing)return false;
   }
  }
  if(q.upward&(1u<<(count-1)))return q.far==end;
  auto ns=neighbors(end);return std::find(ns.begin(),ns.begin()+4,q.far)!=ns.begin()+4&&std::find(used.begin(),used.begin()+nused,q.far)==used.begin()+nused;
 }
 bool terrain_staged_shape(const TerrainAccessDig& q)const{
  if(mixed_project(q))return mixed_shape(q);
  if(staged_descent(q))return staged_descent_shape(q);
  if(q.route[0]!=q.wall||q.wall<0||q.face<0||q.far<0||q.face>=int(tiles.size())||q.far>=int(tiles.size())||q.upward>15)return false;
  int prev=q.face;unsigned count=0;bool ended=false;std::array<int,13> used{};used.fill(-1);size_t nused=0;used[nused++]=prev;
  auto add=[&](int a){if(a<0||a>=int(tiles.size())||nused>=used.size()||std::find(used.begin(),used.begin()+nused,a)!=used.begin()+nused)return false;used[nused++]=a;return true;};
  for(unsigned j=0;j<q.route.size();++j){int a=q.route[j];if(a==-1){ended=true;continue;}
   if(transitTerrainRecovery){int f=q.faces[j];if(f<0||f>=int(tiles.size())||(j==0&&f!=q.face)||(j&&f!=prev&&(pos(f)[2]!=pos(prev)[2]||!add(f))))return false;prev=f;}
   if(ended||a==q.far||!add(a))return false;auto n=neighbors(prev);if(std::find(n.begin(),n.begin()+4,a)==n.begin()+4)return false;
   ++count;prev=a;if(q.upward&(1u<<j)){prev=neighbors(a)[5];if(!add(prev))return false;}
  }
  if(!count||(q.upward>>count))return false;
  if(transitTerrainRecovery)for(unsigned j=count;j<q.faces.size();++j)if(q.faces[j]!=-1)return false;
  if(q.upward&(1u<<(count-1))){if(q.far!=prev)return false;}else{auto n=neighbors(prev);if(std::find(n.begin(),n.begin()+4,q.far)==n.begin()+4||std::find(used.begin(),used.begin()+nused,q.far)!=used.begin()+nused)return false;}
  for(unsigned j=0;j<count;++j)if(q.upward&(1u<<j))for(int b=neighbors(q.route[j])[4];b>=0;b=neighbors(b)[4])if(std::find(q.route.begin(),q.route.end(),b)!=q.route.end())return false;
  return true;
 }
 bool terrain_turning_shape(const TerrainAccessDig& q)const{
  if(stagedTerrainRecovery)return terrain_staged_shape(q);
  if(q.upward)return false;
  if(!turningTerrainRecovery||q.route[0]!=q.wall||q.wall<0||q.face<0||q.far<0||q.face>=int(tiles.size())||q.far>=int(tiles.size()))return false;
  int prev=q.face,last=-1;bool ended=false;
  for(size_t j=0;j<q.route.size();++j){int a=q.route[j];if(a==-1){ended=true;continue;}
   if(ended||a<0||a>=int(tiles.size())||a==q.face||a==q.far)return false;
   for(size_t k=0;k<j;++k)if(q.route[k]==a)return false;
   auto n=neighbors(prev);if(std::find(n.begin(),n.begin()+4,a)==n.begin()+4)return false;
   last=prev=a;
  }
  if(last<0)return false;auto n=neighbors(last);return q.far==n[5]||std::find(n.begin(),n.begin()+4,q.far)!=n.begin()+4;
 }
 size_t natural_stair_claimed()const{
  size_t n=0;for(auto v:stairClaims)n+=v;return n;
 }
 // Excludes the current active route: replacement may reuse its own capacity.
 size_t natural_stair_occupied()const{return naturalStairs.size()+(globalStairReservations?natural_stair_claimed():0)+(concurrentTerrainRecovery?terrain_stair_required(secondaryTerrainDig):0);}
 size_t terrain_stair_required(const TerrainAccessDig& q)const{
  if(q.wall<0)return 0;
  size_t n=0;for(unsigned j=0;j<q.route.size();++j)if(q.route[j]>=0&&stage_vertical(q,j))++n;
  if(q.route[0]<0&&q.wall<int(tiles.size())&&(downward_project(q)||q.far==neighbors(q.wall)[5]))return 1;
  return n;
 }
 bool global_stair_capacity_valid()const{
  for(auto n:stairClaims)if(n>4||(!globalStairReservations&&n))return false;
  return !globalStairReservations||natural_stair_occupied()+terrain_stair_required(terrainAccessDig)<=naturalStairLimit;
 }
 bool terrain_stair_capacity(const TerrainAccessDig& q)const{
  if(!dynamicTerrainRecovery)return true;
  size_t required=0;for(unsigned j=0;j<q.route.size();++j)if(q.route[j]>=0&&stage_vertical(q,j))++required;
  if(globalStairReservations)required=terrain_stair_required(q);
  return natural_stair_occupied()+required<=naturalStairLimit;
 }
 bool terrain_turning_safe(const TerrainAccessDig& q)const{
  if(!terrain_turning_shape(q)||!terrain_stair_capacity(q))return false;
  if(mixed_project(q)){for(unsigned j=0;j<q.route.size()&&q.route[j]>=0;++j){int a=q.route[j];if(stage_vertical(q,j)?!natural_stair_candidate(a,stage_down(q,j)&&j==0?q.worker-1:-1):!terrain_access_barrier(a))return false;}return true;}
  if(staged_descent(q)){for(unsigned j=0;j<q.route.size()&&q.route[j]>=0;++j)if(!natural_stair_candidate(q.route[j],j==0?q.worker-1:-1))return false;return true;}
  for(size_t j=0;j<q.route.size()&&q.route[j]>=0;++j){int a=q.route[j];bool last=j+1==q.route.size()||q.route[j+1]<0;
   if(!((stagedTerrainRecovery?bool(q.upward&(1u<<j)):(last&&q.far==neighbors(a)[5]))?natural_stair_candidate(a):terrain_access_barrier(a)))return false;
  }return true;
 }
 // Exclusive work footprint is derived from the persisted pending project.
 // The active face, landing, remaining walls and overhead cells are reserved;
 // ordinary walking, emergency hazards and already excavated terrain are not frozen.
 template<class F> void visit_terrain_footprint(const TerrainAccessDig& q,F visit)const{
  if(q.wall<0)return;
  auto add=[&](int a){if(a>=0&&a<int(tiles.size()))visit(a);};
  auto barrier=[&](int a){add(a);add(neighbors(a)[5]);};
  add(q.face);add(q.far);
  if(q.route[0]>=0){for(unsigned j=0;j<q.route.size();++j){int a=q.route[j];if(a<0||a>=int(tiles.size()))continue;barrier(a);if(transitTerrainRecovery)add(q.faces[j]);
    if(dynamicTerrainRecovery&&stage_vertical(q,j))for(int b=neighbors(a)[4];b>=0;b=neighbors(b)[4])add(b);
   }}
  else if(downward_project(q)){barrier(q.wall);for(int b=neighbors(q.wall)[4];b>=0;b=neighbors(b)[4])add(b);}
  else if(q.wall<int(tiles.size())){int dir=terrain_corridor_direction(q),a=q.wall;for(int n=0;n<4&&a>=0&&a!=q.far;++n){barrier(a);if(dir<0)break;a=neighbors(a)[dir];}}
 }
 bool terrain_footprint_reserved(int a)const{
  if(!exclusiveTerrainRecovery||a<0||(terrainAccessDig.wall<0&&(!concurrentTerrainRecovery||secondaryTerrainDig.wall<0)))return false;
  if(dynamicTerrainRecovery&&(installed_natural_footing(a)||naturalStairs.count(a)||naturalStairs.count(neighbors(a)[4])))return true;
  bool found=false;visit_terrain_footprint(terrainAccessDig,[&](int b){found|=a==b;});if(concurrentTerrainRecovery)visit_terrain_footprint(secondaryTerrainDig,[&](int b){found|=a==b;});return found;
 }
 bool terrain_footprints_disjoint(const TerrainAccessDig& a,const TerrainAccessDig& b)const{
  bool clear=true;visit_terrain_footprint(a,[&](int x){visit_terrain_footprint(b,[&](int y){if(x==y)clear=false;});});return clear;
 }
 // A single downward connector excavates wall and installs stairs at
 // wall/face; far is an adjacent, already-open destination, not a carve.
 // Only the exact underside of the owned destroyed deck may be visited as
 // a read-only endpoint. It stays reserved against other projects and edits.
 bool strict_span_descent_endpoint(const TerrainAccessDig& q,int a)const{
  if(!strictRepairClaims||q.kit2!=-1||q.kit1<0||q.kit1>=int(items.size())||
     a<0||a!=q.far||!downward_shape(q)||!bridge_column_site(a))return false;
  int target=neighbors(a)[5];auto span=bridge_span(target);
  if(span.first<0||bridge_intent(span.first)!=0||suppressedReconstruction.count(target)||
     strict_repair_original(target)!=q.kit1||!terrain_goal_pending(q.kit1)||
     columnKits.count(a)||destroyedColumns.count(a)||pendingInfrastructureRepair.count(a)||builtKits.count(a)||surfaceKits.count(a))return false;
  // No relaxation of actual carve, upper landing or vertical footing.
  return a!=q.wall&&a!=q.face;
 }
 bool terrain_footprint_clear(const TerrainAccessDig& q,bool dynamic=true)const{
  if(concurrentTerrainRecovery&&dynamic&&!terrain_footprints_disjoint(q,secondaryTerrainDig))return false;
  bool clear=true;visit_terrain_footprint(q,[&](int a){if((dynamicTerrainRecovery&&tiles[a].designation)||structuralStockpiles.count(a)||structuralWorkshops.count(a)||construction_owned(a)||bridge_footprint(a)||(bridge_column_site(a)&&!strict_span_descent_endpoint(q,a))||hydraulic.count(a)||(dynamic&&salvage_reserved(a,false)))clear=false;});return clear;
 }
 bool terrain_project_kit(int id)const{return exclusiveTerrainRecovery&&((terrainAccessDig.wall>=0&&(terrainAccessDig.kit1==id||terrainAccessDig.kit2==id))||(concurrentTerrainRecovery&&secondaryTerrainDig.wall>=0&&(secondaryTerrainDig.kit1==id||secondaryTerrainDig.kit2==id)));}
 bool downward_project(const TerrainAccessDig& q)const{
  return downwardTerrainRecovery&&q.wall>=0&&q.wall<int(tiles.size())&&q.route[0]==-1&&q.face==neighbors(q.wall)[5];
 }
 bool downward_shape(const TerrainAccessDig& q)const{
  if(!downward_project(q)||q.face<0||q.far<0||q.far>=int(tiles.size()))return false;
  auto ns=neighbors(q.wall);return std::find(ns.begin(),ns.begin()+4,q.far)!=ns.begin()+4;
 }
 // Strict original-only access projects own a route to an active repair,
 // not the material itself. Spare-pair projects must not claim repair kits.
 bool strict_terrain_claim_valid(const TerrainAccessDig& q)const{
  if(!strictRepairClaims||q.wall<0)return true;
  if(q.kit1<0||q.kit1>=int(items.size()))return false;
  if(q.kit2==-1)return terrain_goal_pending(q.kit1)&&strict_repair_kit_blocked(q.kit1,-1);
  if(q.kit2<0||q.kit2>=int(items.size()))return false;
  return !strict_repair_kit_blocked(q.kit1,-1)&&!strict_repair_kit_blocked(q.kit2,-1);
 }
 // A pin owns the search objective, not physical material or an excavation footprint.
 bool terrain_goal_allowed(int id)const{
  if(strictRepairClaims&&(!terrain_goal_pending(id)||!strict_repair_kit_blocked(id,-1)))return false;
  if(concurrentTerrainRecovery&&(id==secondaryPinnedKit||id==secondaryDeferredKit))return false;
  if(pinnedGoalRecovery&&pinnedTerrainKit>=0)return pinnedTerrainKit==id;
  if(fairGoalRecovery&&deferredTerrainKit>=0)return deferredTerrainSearches?deferredTerrainKit!=id:deferredTerrainKit==id;
  return true;
 }
 bool terrain_original_only()const{return concurrentTerrainRecovery||(pinnedGoalRecovery&&(pinnedTerrainKit>=0||(fairGoalRecovery&&deferredTerrainKit>=0)));}
 bool registered_terrain_goal_allowed(int id)const{
  return terrain_goal_allowed(id)&&strict_nonbridge_goal_target(id,true)<0;
 }
 // Non-span repairs share the authoritative construction/provenance ledger.
 // Registered span decks and their support columns retain historical priority.
 bool strict_nonbridge_target(int a)const{
  return bridge_span(a).first<0&&!bridge_column_site(a);
 }
 int strict_nonbridge_goal_target(int id,bool pendingOnly)const{
  if(!strictRepairClaims||!generalizedFrontierRecovery||id<0||id>=int(items.size())||items[id].type!=4)return -1;
  for(auto e:constructionTargets){
   int a=e.second;if(!strict_nonbridge_target(a))continue;
   if(strict_repair_original(a)==id)return a;
   if(!pendingOnly){
    auto b=builtKits.find(a);if(b!=builtKits.end()&&b->second.item==id)return a;
    auto c=columnKits.find(a);if(c!=columnKits.end()&&c->second==id)return a;
    auto s=surfaceKits.find(a);if(s!=surfaceKits.end()&&s->second==id)return a;
   }
  }return -1;
 }
 bool strict_nonbridge_recovery_pending()const{
  if(!strictRepairClaims||!generalizedFrontierRecovery)return false;
  for(auto e:constructionTargets)if(strict_nonbridge_target(e.second)&&!suppressedReconstruction.count(e.second)&&strict_repair_original(e.second)>=0)return true;
  return false;
 }
 bool terrain_goal_known(int id)const{
  if(id<0||id>=int(items.size())||items[id].type!=4)return false;
  if(strict_nonbridge_goal_target(id,false)>=0)return true;
  for(auto e:surfaceKits)if(e.second==id&&bridge_span(e.first).first>=0)return true;
  for(auto e:pendingInfrastructureRepair)if(e.second==id&&bridge_span(e.first).first>=0)return true;
  return false;
 }
 bool terrain_goal_pending(int id)const{
  if(id<0||id>=int(items.size())||items[id].type!=4||items[id].state==4)return false;
  int target=strict_nonbridge_goal_target(id,true);if(target>=0)return !suppressedReconstruction.count(target);
  for(auto e:surfaceKits)if(e.second==id&&destroyedSurfaces.count(e.first)){auto span=bridge_span(e.first);return span.first>=0&&bridge_intent(span.first)==0&&!suppressedReconstruction.count(e.first);}
  for(auto e:pendingInfrastructureRepair)if(e.second==id){auto span=bridge_span(e.first);return span.first>=0&&bridge_intent(span.first)==0&&!suppressedReconstruction.count(e.first);}
  return false;
 }
 bool terrain_goal_pending()const{return terrain_goal_pending(pinnedTerrainKit);}
 void reconcile_terrain_goal(){
  // Release only the invalid connector. Pins for a still-pending original
  // remain available for deterministic replan by a replacement worker.
  if(strictRepairClaims){
   if(!strict_terrain_claim_valid(terrainAccessDig))terrainAccessDig={};
   if(concurrentTerrainRecovery&&!strict_terrain_claim_valid(secondaryTerrainDig))secondaryTerrainDig={};
  }
  if(pinnedGoalRecovery&&pinnedTerrainKit>=0&&!terrain_goal_pending()){terrainAccessDig={};pinnedTerrainKit=-1;terrainGoalMisses=0;}
  if(fairGoalRecovery&&deferredTerrainKit>=0&&!terrain_goal_pending(deferredTerrainKit)){deferredTerrainKit=-1;deferredTerrainSearches=0;}
  if(concurrentTerrainRecovery){if(secondaryPinnedKit>=0&&!terrain_goal_pending(secondaryPinnedKit)){secondaryTerrainDig={};secondaryPinnedKit=-1;secondaryMisses=0;}
   if(secondaryDeferredKit>=0&&!terrain_goal_pending(secondaryDeferredKit)){secondaryDeferredKit=-1;secondarySearches=0;}}

 }
 // Commit only after a completed scheduled search and all fallible live checks.
 // A budget-limited miss is not proof of permanent obstruction. Keep provenance,
 // temporarily exclude the failed goal, and periodically retry it. Never preempt
 // a live project and never spend extra search operations in the same attempt.
 void terrain_fair_search_result(bool found){
  if(!fairGoalRecovery)return;
  if(pinnedTerrainKit<0&&deferredTerrainKit>=0&&!deferredTerrainSearches){
   pinnedTerrainKit=deferredTerrainKit;deferredTerrainKit=-1;terrainGoalMisses=0;
  }
  if(deferredTerrainSearches)--deferredTerrainSearches;
  if(found){terrainGoalMisses=0;return;}
  if(pinnedTerrainKit<0)return;
  if(terrainGoalMisses<goalMissLimit)++terrainGoalMisses;
  if(terrainGoalMisses==goalMissLimit&&(deferredTerrainKit<0||!deferredTerrainSearches)){
   int failed=pinnedTerrainKit;pinnedTerrainKit=deferredTerrainKit;
   deferredTerrainKit=failed;deferredTerrainSearches=goalDeferralSearches;terrainGoalMisses=0;
  }
 }
 bool terrain_access_record_valid() const {
  if(!global_stair_capacity_valid()||!terrain_access_record_valid_one(terrainAccessDig,pinnedTerrainKit,deferredTerrainKit,terrainGoalMisses,deferredTerrainSearches))return false;
  if(!concurrentTerrainRecovery)return true;
  if(!globalStairReservations||!terrain_access_record_valid_one(secondaryTerrainDig,secondaryPinnedKit,secondaryDeferredKit,secondaryMisses,secondarySearches))return false;
  if(terrainAccessDig.wall>=0&&secondaryTerrainDig.wall>=0&&(terrainAccessDig.worker==secondaryTerrainDig.worker||!terrain_footprints_disjoint(terrainAccessDig,secondaryTerrainDig)))return false;
  for(int a:{pinnedTerrainKit,deferredTerrainKit})for(int b:{secondaryPinnedKit,secondaryDeferredKit})if(a>=0&&a==b)return false;
  return (terrainAccessDig.wall<0||terrainAccessDig.kit2==-1)&&(secondaryTerrainDig.wall<0||secondaryTerrainDig.kit2==-1);
 }
 bool terrain_access_record_valid_one(const TerrainAccessDig& q,int pinnedTerrainKit,int deferredTerrainKit,unsigned terrainGoalMisses,unsigned deferredTerrainSearches)const{
  if(pinnedTerrainKit < -1||(!pinnedGoalRecovery&&pinnedTerrainKit!=-1)|| (pinnedTerrainKit>=0&&!terrain_goal_known(pinnedTerrainKit)))return false;
  if(!fairGoalRecovery&&(deferredTerrainKit!=-1||terrainGoalMisses||deferredTerrainSearches))return false;
  if(fairGoalRecovery&&(deferredTerrainKit < -1||terrainGoalMisses>goalMissLimit||deferredTerrainSearches>goalDeferralSearches||
     (pinnedTerrainKit<0&&terrainGoalMisses)||(q.wall>=0&&terrainGoalMisses)||
     (deferredTerrainKit<0&&deferredTerrainSearches)||(deferredTerrainKit>=0&&(deferredTerrainKit==pinnedTerrainKit||!terrain_goal_known(deferredTerrainKit)))))return false;
  if(pinnedGoalRecovery&&q.wall>=0&&((q.kit2==-1&&pinnedTerrainKit!=q.kit1)||(q.kit2!=-1&&(pinnedTerrainKit>=0||deferredTerrainKit>=0))))return false;
  bool hasRoute=q.route[0]>=0;if(transitTerrainRecovery&&!hasRoute&&std::any_of(q.faces.begin(),q.faces.end(),[](int a){return a!=-1;}))return false;if(q.upward&&(!stagedTerrainRecovery||!hasRoute))return false;for(int a:q.route)if(a!=-1&&!hasRoute)return false;
  // Persisted dynamic projects reserve capacity for every remaining carve.
  if(hasRoute&&(!terrain_turning_shape(q)||(!concurrentTerrainRecovery&&!terrain_stair_capacity(q))))return false;
  if(q.wall==-1)return q.face==-1&&q.far==-1&&q.kit1==-1&&q.kit2==-1&&!q.worker&&!q.progress;
  if(!terrainAccessRecovery||q.wall<0||q.face<0||q.far<0||q.wall>=int(tiles.size())||q.face>=int(tiles.size())||q.far>=int(tiles.size())||q.worker<1||q.worker>int(dwarves.size())||q.progress<0||q.progress>=10||q.kit1<0||q.kit1>=int(items.size())||(!(frontierTerrainRecovery&&q.kit2==-1)&&(q.kit2<=q.kit1||q.kit2>=int(items.size()))))return false;
  if(staged_descent(q)||mixed_project(q))return hasRoute&&q.kit2==-1&&items[q.kit1].type==4&&frontier_repair_stage(q.kit1)>=0&&terrain_footprint_clear(q,false);
  if(downward_project(q))return downward_shape(q)&&(concurrentTerrainRecovery||natural_stair_occupied()<naturalStairLimit)&&items[q.kit1].type==4&&(q.kit2==-1?frontier_repair_stage(q.kit1)>=0:items[q.kit2].type==4)&&terrain_footprint_clear(q,false);
  auto p=pos(q.wall),a=pos(q.face),b=pos(q.far);
  bool horizontal=b[2]==p[2]&&a[0]+b[0]==2*p[0]&&a[1]+b[1]==2*p[1];
  bool vertical=naturalStairRecovery&&q.far==neighbors(q.wall)[5];
  return a[2]==p[2]&&std::abs(a[0]-p[0])+std::abs(a[1]-p[1])==1&&(horizontal||vertical||(corridorTerrainRecovery&&terrain_corridor_direction(q)>=0)||hasRoute)&&items[q.kit1].type==4&&((frontierTerrainRecovery&&q.kit2==-1)?(hasRoute&&(generalizedFrontierRecovery||(q.route[1]<0&&q.upward==1))&&frontier_repair_stage(q.kit1)>=0):items[q.kit2].type==4)&&(!exclusiveTerrainRecovery||terrain_footprint_clear(q,false));
 }
 bool terrain_access_barrier(int a,int upperWorker=-1)const{
  if(a<0||(dynamicTerrainRecovery&&installed_natural_footing(a))||!access_barrier_terrain(a,nullptr,true)||!access_barrier_dynamic_safe(a,upperWorker)||bridge_column_site(a)||bridge_footprint(a)||salvage_reserved(a,false)||construction_owned(a)||destroyedColumns.count(a)||destroyedSurfaces.count(a)||pendingInfrastructureRepair.count(a))return false;
  int above=neighbors(a)[5];return above<0||(!bridge_footprint(above)&&!bridge_column_site(above)&&!salvage_reserved(above,false)&&!structuralStockpiles.count(above)&&!structuralWorkshops.count(above)&&!construction_owned(above)&&!builtKits.count(above)&&!columnKits.count(above));
 }
 // Original deck kit identifies a repair-frontier project (kit2 == -1).
 // This record never claims a spare, nor changes the existing 16-pair limit.
 int frontier_repair_stage(int id)const{
  int other=strict_nonbridge_goal_target(id,true);
  if(other>=0)return suppressedReconstruction.count(other)?-1:reconstruction_stage(other);
  // A strict registered deck can retain its original UID in either ledger.
  if(strictRepairClaims)for(const auto& e:pendingInfrastructureRepair)if(e.second==id){
   auto span=bridge_span(e.first);
   if(span.first<0||bridge_intent(span.first)!=0||suppressedReconstruction.count(e.first))continue;
   int stage=reconstruction_stage(e.first);
   if(stage>=0&&structuralWorkshops.at(stage).recipe==13&&bridge_stage(e.first,stage))return stage;
  }
  for(const auto& e:surfaceKits)if(e.second==id&&destroyedSurfaces.count(e.first)&&bridge_span(e.first).first>=0){
   if(strictRepairClaims&&suppressedReconstruction.count(e.first))continue;
   int stage=reconstruction_stage(e.first);if(stage>=0&&structuralWorkshops.at(stage).recipe==13&&bridge_stage(e.first,stage)&&bridge_intent(bridge_span(e.first).first)==0)return stage;
  }return -1;
 }
 bool frontier_repair_live(const TerrainAccessDig& q,int origin,int& remaining){
  if(!frontierTerrainRecovery||q.kit2!=-1||q.kit1<0||q.kit1>=int(items.size()))return false;
  int stage=frontier_repair_stage(q.kit1);if(stage<0||!freeStockpiles.count(stage)||!walkable(stage)||!salvage_open(stage)||tiles[stage].stairs||connected(origin,stage))return false;
  int target=construction_target(stage);if(suppressedReconstruction.count(target)||!construction_terrain_clear(stage))return false;
  if(!(strictRepairClaims&&generalizedFrontierRecovery&&strict_nonbridge_target(target))){
   if(!bridge_segment_supported(target))return false;
   auto span=bridge_span(target);if(stage==span.first||stage==span.second){if(!bridge_bank(stage))return false;}else if(!bridge_deck_stage(target,stage)||!bridge_segment_supported(stage))return false;
  }
  const auto& v=items[q.kit1];if(v.type!=4||(v.state!=0&&v.state!=3)||v.worker||!materialAvailable[4].count(q.kit1)||unsafe_item_source(q.kit1))return false;
  std::vector<int> path;return terrain_access_route(origin,v.tile,remaining,path)&&terrain_access_route(q.far,stage,remaining,path);
 }
 bool terrain_access_kit(int id)const{
  if(id<0||id>=int(items.size()))return false;const auto& v=items[id];
  return v.type==4&&(v.state==0||v.state==3)&&!v.worker&&materialAvailable[4].count(id)&&!bridge_provenance_kit_blocked(id,-1)&&!unsafe_item_source(id)&&salvage_open(v.tile)&&walkable(v.tile);
 }
 bool terrain_access_route(int a,int b,int& remaining,std::vector<int>& path){
  if(remaining<=0||!salvage_open(a)||!salvage_open(b)||!walkable(a)||!walkable(b)||!connected(a,b))return false;
  DFRouteStats st{};int rc=safe_route(a,b,uint32_t(remaining),path,st,true);remaining-=int(st.operations);budget-=int(st.operations);work.expansions+=st.operations;return !rc;
 }
 // Only the root is a hypothetical just-carved landing. All transit cells
 // beyond it must be physically open, safe and walkable.
 std::vector<int> terrain_transit_faces(int root,int& remaining) {
  std::vector<int> out; if(root<0||remaining<=0)return out;
  std::array<int,64> nodes{}, depths{};nodes[0]=root;size_t head=0,tail=1;
  while(head<tail&&remaining>0){int a=nodes[head],d=depths[head++];--remaining;--budget;++work.expansions;out.push_back(a);if(d==4)continue;
   auto ns=neighbors(a);for(int k=0;k<4;++k){int b=ns[k];if(b<0||!salvage_open(b)||!walkable(b)||std::find(nodes.begin(),nodes.begin()+tail,b)!=nodes.begin()+tail||tail==nodes.size())continue;nodes[tail]=b;depths[tail++]=d+1;}
  }return out;
 }
 bool terrain_transits_safe(const TerrainAccessDig& q,int& remaining){
  if(!transitTerrainRecovery)return true;
  for(unsigned j=1;j<q.route.size()&&q.route[j]>=0;++j){int end=stage_end(q,j-1);if(q.faces[j]==end)continue;auto faces=terrain_transit_faces(end,remaining);if(std::find(faces.begin(),faces.end(),q.faces[j])==faces.end())return false;}
  return true;
 }
// A deeply buried strict original is not an available haul resource.
// Its dry overhead landing can nevertheless be an access objective.
// Only the exact pending deck's vertical impact column qualifies; the
// planner still has to construct ordinary safe connectors to that bank.
// This does not alter the item, revive a victim or authorize excavation
// of the debris itself. Live rescue retains its existing priority.
 int strict_deep_impact_endpoint(int id)const{
  if(!strictRepairClaims||!generalizedFrontierRecovery||!concurrentDisasterRecovery||!debrisImpact||
     !burial||!burial->size()||id<0||id>=int(items.size())||!terrain_goal_pending(id))return -1;
  const auto& v=items[id];int target=strict_nonbridge_goal_target(id,true),a=v.tile;
  if(target<0||a<0||v.type!=4||v.state!=0||v.worker||materialAvailable[4].count(id)||unsafe_item_source(id))return -1;
  auto t=pos(target),b=pos(a);
  if(t[0]!=b[0]||t[1]!=b[1]||t[2]-b[2]<2||tiles[a].material!=1||tiles[a].hardness!=1||
     tiles[a].ore||tiles[a].stairs||tiles[a].designation||tiles[a].water||unsafe_heat(a)||!natural_stair_footing(a)||
     installed_natural_footing(a)||construction_owned(a)||builtKits.count(a)||columnKits.count(a)||surfaceKits.count(a)||
     structuralStockpiles.count(a)||structuralWorkshops.count(a)||bridge_footprint(a)||bridge_column_site(a))return -1;
  int top=neighbors(a)[5];
  if(top<0||!demolition_face(top)||!salvage_open(top)||tiles[top].stairs||itemsByTile.count(top)||
     construction_owned(top)||structuralStockpiles.count(top)||structuralWorkshops.count(top)||bridge_footprint(top)||
     bridge_column_site(top)||builtKits.count(top)||columnKits.count(top)||surfaceKits.count(top))return -1;
  bool victim=false;for(const auto& d:dwarves)if(burial->buried(d.id)&&index(d.x,d.y,d.z)==a){victim=true;break;}
  return victim?top:-1;
 }
 int strict_recovery_source(int id)const{
  int impact=strict_deep_impact_endpoint(id);return impact>=0?impact:items[id].tile;
 }
 bool reverse_frontier_live(const TerrainAccessDig& q,int origin,int& remaining){
  if(q.kit1<0||q.kit1>=int(items.size())||q.kit2!=-1)return false;
  int stage=frontier_repair_stage(q.kit1);if(stage<0||!connected(origin,stage)||!freeStockpiles.count(stage)||!salvage_open(stage)||!walkable(stage)||!construction_terrain_clear(stage))return false;
  const auto& v=items[q.kit1];int impact=strict_deep_impact_endpoint(q.kit1);
  int source=impact>=0?impact:v.tile;
  if(v.type!=4||(v.state!=0&&v.state!=3)||v.worker||(impact<0&&!materialAvailable[4].count(q.kit1))||unsafe_item_source(q.kit1)||connected(origin,source))return false;
  // A dry search permits its start cell under a solid ceiling, but cannot
  // enter that cell on the return trip. Require both remote endpoints to be
  // valid dry destinations in the new recovery policy.
  if(deepDescentRecovery&&(!demolition_face(q.far)||!demolition_face(source)))return false;
  std::vector<int> path;return terrain_access_route(origin,stage,remaining,path)&&terrain_access_route(q.far,source,remaining,path);
 }
 // After a disaster both endpoints may be outside the surviving worker's
 // component. Permit a single safe connector to either endpoint, retaining
 // the original pin so the next search can join the remaining component.
 bool partial_frontier_live(const TerrainAccessDig& q,int origin,int& remaining){
  if(!crossLevelRecovery||(q.kit1!=pinnedTerrainKit&&(pinnedTerrainKit>=0||q.kit1!=deferredTerrainKit||deferredTerrainSearches))||!terrain_goal_allowed(q.kit1)||q.kit2!=-1||q.kit1<0||q.kit1>=int(items.size()))return false;
  int stage=frontier_repair_stage(q.kit1);const auto& v=items[q.kit1];
  if(stage<0||connected(origin,stage)||connected(origin,v.tile)||!freeStockpiles.count(stage)||!construction_terrain_clear(stage)||!demolition_face(stage)||!demolition_face(v.tile)||!demolition_face(q.far))return false;
  if(v.type!=4||(v.state!=0&&v.state!=3)||v.worker||!materialAvailable[4].count(q.kit1)||unsafe_item_source(q.kit1))return false;
  std::vector<int> path;return terrain_access_route(q.far,stage,remaining,path)||terrain_access_route(q.far,v.tile,remaining,path);
 }
 bool repair_frontier_live(const TerrainAccessDig& q,int origin,int& remaining){
  if(partial_frontier_live(q,origin,remaining))return true;
  if(capacityAwareTerrainRecovery&&q.kit1>=0&&q.kit1<int(items.size())){
   int stage=frontier_repair_stage(q.kit1);if(stage>=0&&connected(origin,stage))return reverse_frontier_live(q,origin,remaining);
  }
  return frontier_repair_live(q,origin,remaining);
 }
 bool downward_live(const TerrainAccessDig& q,int origin,int& remaining,std::vector<int>& path){
  if(!downward_shape(q)||!natural_stair_candidate(q.wall,q.worker-1)||!terrain_footprint_clear(q)||connected(origin,q.far)||!terrain_access_route(origin,q.face,remaining,path))return false;
  std::vector<int> other;
  if(q.kit2==-1){if(partial_frontier_live(q,origin,remaining))return true;if(capacityAwareTerrainRecovery)return reverse_frontier_live(q,origin,remaining);int stage=frontier_repair_stage(q.kit1);if(stage<0||!connected(origin,stage)||!freeStockpiles.count(stage)||!salvage_open(stage)||!walkable(stage)||!construction_terrain_clear(stage))return false;
   const auto& v=items[q.kit1];if(v.type!=4||(v.state!=0&&v.state!=3)||v.worker||!materialAvailable[4].count(q.kit1)||unsafe_item_source(q.kit1))return false;
   return terrain_access_route(origin,stage,remaining,other)&&terrain_access_route(q.far,v.tile,remaining,other);
  }
  for(int id:{q.kit1,q.kit2})if(!terrain_access_kit(id)||!terrain_access_route(q.far,items[id].tile,remaining,other))return false;
  return true;
 }
 TerrainAccessDig find_downward_terrain(size_t i,int origin,int& remaining,bool repairs=true,bool sparePairs=true){
  TerrainAccessDig result;if(!downwardTerrainRecovery||natural_stair_occupied()>=naturalStairLimit||pos(origin)[2]<2)return result;
  int search=std::min(2048,remaining/2),initial=search;auto p=pos(origin);std::vector<int> goals,spares;
  if(repairs)for(auto e:surfaceKits){if(search<=0||goals.size()>=64)break;--search;--budget;++work.expansions;if(!registered_terrain_goal_allowed(e.second))continue;int stage=frontier_repair_stage(e.second);if(stage>=0&&connected(origin,stage)&&!connected(origin,items[e.second].tile))goals.push_back(e.second);}
  if(sparePairs&&!terrain_original_only())for(int id:materialAvailable[4]){if(search<=0||spares.size()>=64)break;--search;--budget;++work.expansions;if(terrain_access_kit(id)&&!connected(origin,items[id].tile))spares.push_back(id);}
  if(capacityAwareTerrainRecovery&&goals.empty()&&spares.size()<2){remaining-=initial-search;return result;}
  for(int radius=0;radius<=16&&search>0;++radius)for(int dy=-radius;dy<=radius&&search>0;++dy)for(int dx=-radius;dx<=radius&&search>0;++dx){
   if(std::abs(dx)+std::abs(dy)!=radius)continue;--search;--budget;++work.expansions;int face=index(p[0]+dx,p[1]+dy,p[2]);if(face<0||!connected(origin,face))continue;int wall=neighbors(face)[4];if(!natural_stair_candidate(wall,int(i)))continue;
   auto ns=neighbors(wall);for(int k=0;k<4&&search>0;++k){int far=ns[k];if(!salvage_open(far)||!walkable(far)||connected(origin,far))continue;
    for(int id:goals){if(search<=0)break;--search;--budget;++work.expansions;TerrainAccessDig q{wall,face,far,id,-1,int(i+1),0};std::vector<int> path;if(downward_live(q,origin,search,path)){remaining-=initial-search;return q;}}
    int first=-1;for(int id:spares){if(search<=0)break;--search;--budget;++work.expansions;std::vector<int> path;if(!terrain_access_route(far,items[id].tile,search,path))continue;if(first<0){first=id;continue;}TerrainAccessDig q{wall,face,far,first,id,int(i+1),0};if(downward_live(q,origin,search,path)){remaining-=initial-search;return q;}}
   }
  }remaining-=initial-search;return result;
 }
 // Search only original repair goals, preserving the legacy spare policy.
 bool descent_search(TerrainAccessDig& q,int origin,unsigned depth,unsigned limit,const std::vector<int>& goals,int& remaining){
  if(remaining<=0)return false;--remaining;--budget;++work.expansions;
  int a=q.route[depth-1];
  if(depth==limit){for(int k=0;k<4&&remaining>0;++k){int far=neighbors(a)[k];if(!salvage_open(far)||!walkable(far)||connected(origin,far))continue;
    q.far=far;if(!staged_descent_shape(q)||!terrain_stair_capacity(q)||!terrain_footprint_clear(q))continue;
    for(int id:goals){if(remaining<=0)break;--remaining;--budget;++work.expansions;q.kit1=id;if(reverse_frontier_live(q,origin,remaining))return true;}
   }return false;}
  for(int f:terrain_transit_faces(a,remaining)){if(remaining<=0)break;if(f==a)continue;--remaining;--budget;++work.expansions;int b=neighbors(f)[4];
   if(!natural_stair_candidate(b))continue;auto p=pos(b);bool distinct=true;for(unsigned j=0;j<depth;++j){auto t=pos(q.route[j]);if(t[0]==p[0]&&t[1]==p[1])distinct=false;}if(!distinct)continue;
   q.route[depth]=b;q.faces[depth]=f;if(descent_search(q,origin,depth+1,limit,goals,remaining))return true;q.route[depth]=q.faces[depth]=-1;
  }return false;
 }
 TerrainAccessDig find_multistage_descent(size_t i,int origin,int& remaining,unsigned minimumDepth=2,const std::vector<int>* strictGoals=nullptr){
  TerrainAccessDig result;if(!multistageDownwardRecovery||natural_stair_occupied()+minimumDepth>naturalStairLimit||pos(origin)[2]<=int(minimumDepth))return result;
  int search=remaining-std::min(1024,remaining/4),initial=search;auto p=pos(origin);std::vector<int> goals;
  if(strictGoals){
   // Only exact pending strict non-span originals, not arbitrary spare kits.
   // Reuse the established bounded multistage search and live validators.
   if(!strictRepairClaims)return result;
   for(int id:*strictGoals){
    if(search<=0||goals.size()>=64)break;--search;--budget;++work.expansions;
    if(strict_nonbridge_goal_target(id,true)<0||!terrain_goal_allowed(id)||p[2]-pos(strict_recovery_source(id))[2]<int(minimumDepth))continue;
    int stage=frontier_repair_stage(id);
    if(stage>=0&&connected(origin,stage)&&!connected(origin,strict_recovery_source(id)))goals.push_back(id);
   }
  }else for(auto e:surfaceKits){if(search<=0||goals.size()>=64)break;--search;--budget;++work.expansions;if(!registered_terrain_goal_allowed(e.second))continue;int stage=frontier_repair_stage(e.second);if(stage>=0&&connected(origin,stage)&&!connected(origin,items[e.second].tile))if(minimumDepth==2||p[2]-pos(items[e.second].tile)[2]>=int(minimumDepth))goals.push_back(e.second);}
  // Strict deep claims have a known remote component. Spend a bounded
  // fraction near its actual landing before the historical worker sweep;
  // unrelated surface faces otherwise consume the whole local search.
  // Each goal gets a share of the remaining local allowance, and every
  // candidate uses the existing descent shape, capacity and live checks.
  if(strictGoals&&!goals.empty()&&search>0){
   int local=search/2,localStart=local;
   for(size_t j=0;j<goals.size()&&local>0;++j){
    int id=goals[j];auto source=pos(strict_recovery_source(id));
    unsigned depth=unsigned(p[2]-source[2]);
    if(depth<minimumDepth||depth>4||depth>=unsigned(p[2])||depth+natural_stair_occupied()>naturalStairLimit)continue;
    int allowance=local/int(goals.size()-j),before=allowance;
    const std::vector<int> exact{id};
    for(int radius=0;radius<=4&&allowance>0;++radius)for(int dy=-radius;dy<=radius&&allowance>0;++dy)for(int dx=-radius;dx<=radius&&allowance>0;++dx){
     if(std::abs(dx)+std::abs(dy)!=radius)continue;--allowance;--budget;++work.expansions;
     int face=index(source[0]+dx,source[1]+dy,p[2]);if(face<0||!connected(origin,face))continue;
     int wall=neighbors(face)[4];if(!natural_stair_candidate(wall,int(i)))continue;
     std::vector<int> path;if(!terrain_access_route(origin,face,allowance,path))continue;
     TerrainAccessDig q{wall,face,-1,id,-1,int(i+1),0};q.upward=16;q.route[0]=wall;q.faces[0]=face;
     if(descent_search(q,origin,1,depth,exact,allowance)){
      local-=before-allowance;search-=localStart-local;remaining-=initial-search;return q;
     }
    }
    local-=before-allowance;
   }
   search-=localStart-local;
  }
  if(!goals.empty())for(unsigned limit=minimumDepth;limit<=4&&limit+natural_stair_occupied()<=naturalStairLimit&&limit<unsigned(p[2])&&search>0;++limit){
   for(int radius=0;radius<=16&&search>0;++radius)for(int dy=-radius;dy<=radius&&search>0;++dy)for(int dx=-radius;dx<=radius&&search>0;++dx){
    if(std::abs(dx)+std::abs(dy)!=radius)continue;--search;--budget;++work.expansions;int f=index(p[0]+dx,p[1]+dy,p[2]);if(f<0||!connected(origin,f))continue;int a=neighbors(f)[4];if(!natural_stair_candidate(a,int(i)))continue;
    std::vector<int> path;if(!terrain_access_route(origin,f,search,path))continue;TerrainAccessDig q{a,f,-1,-1,-1,int(i+1),0};q.upward=16;q.route[0]=a;q.faces[0]=f;
    if(descent_search(q,origin,1,limit,goals,search)){remaining-=initial-search;return q;}
   }
  }remaining-=initial-search;return result;
 }
 bool terrain_access_live(const TerrainAccessDig& q,int origin,int& remaining,std::vector<int>& path){
  if(!strict_terrain_claim_valid(q))return false;
  if(globalStairReservations&&!terrain_stair_capacity(q))return false;
  if(mixed_project(q))return terrain_turning_safe(q)&&terrain_footprint_clear(q)&&!connected(origin,q.far)&&terrain_transits_safe(q,remaining)&&repair_frontier_live(q,origin,remaining)&&terrain_access_route(origin,q.face,remaining,path);
  if(staged_descent(q)){
   if(!terrain_turning_safe(q)||!terrain_footprint_clear(q)||connected(origin,q.far))return false;
   for(unsigned j=1;j<q.route.size()&&q.route[j]>=0;++j){auto faces=terrain_transit_faces(q.route[j-1],remaining);if(std::find(faces.begin(),faces.end(),q.faces[j])==faces.end())return false;}
   return reverse_frontier_live(q,origin,remaining)&&terrain_access_route(origin,q.face,remaining,path);
  }
  if(downward_project(q))return downward_live(q,origin,remaining,path);
  if(exclusiveTerrainRecovery&&!terrain_footprint_clear(q))return false;
  if(!(q.route[0]>=0?terrain_turning_safe(q):(q.far==neighbors(q.wall)[5]?natural_stair_candidate(q.wall):(corridorTerrainRecovery?terrain_corridor_safe(q):terrain_access_barrier(q.wall))))||connected(origin,q.far))return false;
  if(frontierTerrainRecovery&&q.kit2==-1)return (!generalizedFrontierRecovery||terrain_transits_safe(q,remaining))&&repair_frontier_live(q,origin,remaining)&&terrain_access_route(origin,q.face,remaining,path);
  if(!terrain_access_kit(q.kit1)||!terrain_access_kit(q.kit2))return false;
  if(!terrain_transits_safe(q,remaining)||!terrain_access_route(origin,q.face,remaining,path))return false;
  std::vector<int> other;for(int id:{q.kit1,q.kit2})if(!terrain_access_route(q.far,items[id].tile,remaining,other))return false;
  return true;
 }
 // Search a bounded simple path through natural barriers. A final vertical
 // stage may join an upper component. Search order and work limits are fixed.
 bool terrain_turning_search(TerrainAccessDig& q,int origin,int depth,int limit,const std::vector<int>& remote,int& remaining){
  if(remaining<=0)return false;--remaining;--budget;++work.expansions;
  int a=q.route[depth-1];auto n=neighbors(a);
  if(depth==limit){for(int k=0;k<6&&remaining>0;++k){if(k==4)continue;int far=n[k];if(far<0||far==q.face||std::find(q.route.begin(),q.route.end(),far)!=q.route.end()||!salvage_open(far)||!walkable(far)||connected(origin,far)||(k==5&&!natural_stair_candidate(a)))continue;
    int first=-1;std::vector<int> path;for(int id:remote){if(!terrain_access_route(far,items[id].tile,remaining,path))continue;if(first<0){first=id;continue;}q.far=far;q.kit1=first;q.kit2=id;if(!exclusiveTerrainRecovery||terrain_footprint_clear(q))return true;}
   }return false;
  }
  for(int k=0;k<4&&remaining>0;++k){int b=n[k];if(b==q.face||std::find(q.route.begin(),q.route.end(),b)!=q.route.end()||!terrain_access_barrier(b))continue;
   q.route[depth]=b;if(terrain_turning_search(q,origin,depth+1,limit,remote,remaining))return true;q.route[depth]=-1;
  }return false;
 }
 // Iterative-depth search: all route types compete at each depth. Each
 // node is charged, and a candidate is published only after live preflight.
 bool staged_terrain_search(TerrainAccessDig& q,int origin,int depth,int limit,const std::vector<int>& remote,int& remaining,bool frontier=false){
  if(remaining<=0)return false;--remaining;--budget;++work.expansions;
  int a=q.route[depth-1];auto n=neighbors(a);
  for(int up=0;up<=1&&remaining>0;++up){
   if(up&&((saturatedHorizontalRecovery&&natural_stair_occupied()>=naturalStairLimit)||!natural_stair_candidate(a)))continue;
   if(up)q.upward|=1u<<(depth-1);else q.upward&=~(1u<<(depth-1));
   int end=up?n[5]:a;auto adjacent=neighbors(end);
   if(depth==limit){for(int k=0;k<(up?1:4)&&remaining>0;++k){int far=up?end:adjacent[k];if(far<0||!salvage_open(far)||!walkable(far)||connected(origin,far))continue;
     q.far=far;if(!terrain_staged_shape(q)||!terrain_stair_capacity(q)||!terrain_footprint_clear(q))continue;
     if(frontier){for(int id:remote){if(remaining<=0)break;--remaining;--budget;++work.expansions;q.kit1=id;q.kit2=-1;int stage=frontier_repair_stage(id);if(stage>=0&&(capacityAwareTerrainRecovery||connected(far,stage))&&repair_frontier_live(q,origin,remaining))return true;}continue;}
     int first=-1;std::vector<int> path;for(int id:remote){if(!terrain_access_route(far,items[id].tile,remaining,path))continue;if(first<0){first=id;continue;}q.kit1=first;q.kit2=id;return true;}
    }}else if(transitTerrainRecovery){
    auto faces=terrain_transit_faces(end,remaining);
    for(int face:faces){auto around=neighbors(face);for(int k=0;k<4&&remaining>0;++k){int b=around[k];if(b==q.face||std::find(q.route.begin(),q.route.end(),b)!=q.route.end()||!terrain_access_barrier(b))continue;
     q.faces[depth]=face;q.route[depth]=b;if(staged_terrain_search(q,origin,depth+1,limit,remote,remaining,frontier))return true;q.route[depth]=-1;q.faces[depth]=-1;
    }}
   }else for(int k=0;k<4&&remaining>0;++k){int b=adjacent[k];if(b==q.face||std::find(q.route.begin(),q.route.end(),b)!=q.route.end()||!terrain_access_barrier(b))continue;
     q.route[depth]=b;if(staged_terrain_search(q,origin,depth+1,limit,remote,remaining,frontier))return true;q.route[depth]=-1;
    }
   q.upward&=~(1u<<(depth-1));
  }return false;
 }
 TerrainAccessDig find_staged_terrain(size_t i,int origin,const std::vector<int>& remote,int& remaining,bool frontier=false,bool saturated=false){
  TerrainAccessDig result;auto p=pos(origin);
  // Reserve part of the same budget for the live route check.
  int search=std::max(0,remaining-std::min(1024,remaining/4));int initial=search;
  struct Start{int wall,face;};std::vector<Start> starts;
  for(int radius=1;radius<=(saturated?16:8)&&search>0;++radius)for(int dz=(saturated?-4:0);dz<=(saturated?4:0)&&search>0;++dz){
   int r=radius-std::abs(dz);if(r<0||p[2]+dz<0||p[2]+dz>=c.levels)continue;
   for(int dy=-r;dy<=r&&search>0;++dy)for(int dx=-r;dx<=r&&search>0;++dx){
   if(std::abs(dx)+std::abs(dy)!=r)continue;int wall=index(p[0]+dx,p[1]+dy,p[2]+dz);if(saturated&&wall<0)continue;
   --search;--budget;++work.expansions;if(!terrain_access_barrier(wall))continue;auto n=neighbors(wall);
   for(int k=0;k<4&&search>0;++k){int face=n[k];if(face<0||!connected(origin,face))continue;
    TerrainAccessDig probe;probe.wall=wall;probe.face=face;probe.far=face;probe.route[0]=wall;
    if(!terrain_footprint_clear(probe))continue;std::vector<int> path;if(terrain_access_route(origin,face,search,path))starts.push_back({wall,face});}
  }}
  for(int limit=1;limit<=4&&search>0;++limit)for(auto start:starts){TerrainAccessDig q;q.wall=start.wall;q.face=start.face;q.worker=int(i+1);q.route[0]=q.wall;if(transitTerrainRecovery)q.faces[0]=q.face;
   if(staged_terrain_search(q,origin,1,limit,remote,search,frontier)){remaining-=initial-search;return q;}if(search<=0)break;}
  remaining-=initial-search;return result;
 }
 TerrainAccessDig find_frontier_terrain(size_t i,int origin,int& remaining){
  TerrainAccessDig result;if(!frontierTerrainRecovery||(!generalizedFrontierRecovery&&natural_stair_occupied()<naturalStairLimit-2)||natural_stair_occupied()>=naturalStairLimit)return result;
  // Reserve half the caller's budget for ordinary spare-access search and live checks.
  int search=std::min(remaining/2,2048),initial=search;auto p=pos(origin);
  for(int radius=1;radius<=16&&search>0;++radius)for(int dy=-radius;dy<=radius&&search>0;++dy)for(int dx=-radius;dx<=radius&&search>0;++dx){
   if(std::abs(dx)+std::abs(dy)!=radius)continue;--search;--budget;++work.expansions;
   int wall=index(p[0]+dx,p[1]+dy,p[2]);if(!natural_stair_candidate(wall))continue;auto ns=neighbors(wall);int far=ns[5];if(connected(origin,far))continue;
   for(int k=0;k<4&&search>0;++k){int face=ns[k];if(face<0||!connected(origin,face))continue;
    for(const auto& e:surfaceKits){if(search<=0)break;--search;--budget;++work.expansions;if(!registered_terrain_goal_allowed(e.second)||!destroyedSurfaces.count(e.first))continue;
     TerrainAccessDig q{wall,face,far,e.second,-1,int(i+1),0};q.route[0]=wall;q.faces[0]=face;q.upward=1;
     int stage=frontier_repair_stage(e.second);if(stage<0||!connected(far,stage)||!terrain_footprint_clear(q))continue;std::vector<int> path;
     if(frontier_repair_live(q,origin,search)&&terrain_access_route(origin,face,search,path)){remaining-=initial-search;return q;}
    }
   }
  }remaining-=initial-search;return result;
 }
 // At saturation only horizontal routes can increase connectivity without
 // deleting existing stair identities. Reserve the normal publication preflight
 // budget, but do not split the original-repair search with impossible descents.
 TerrainAccessDig find_saturated_horizontal(size_t i,int origin,int& remaining){
  TerrainAccessDig result;if(!saturatedHorizontalRecovery||natural_stair_occupied()!=naturalStairLimit||remaining<=0)return result;
  int search=remaining,initial=search;std::vector<int> goals;
  for(const auto& e:surfaceKits){if(search<=0||goals.size()>=64)break;--search;--budget;++work.expansions;
   int id=e.second;if(!registered_terrain_goal_allowed(id))continue;int stage=frontier_repair_stage(id);if(stage<0)continue;const auto& v=items[id];
   if(v.type!=4||(v.state!=0&&v.state!=3)||v.worker||!materialAvailable[4].count(id)||unsafe_item_source(id))continue;
   bool localStage=connected(origin,stage),localKit=connected(origin,v.tile);if(localStage==localKit)continue;
   std::vector<int> path;if(terrain_access_route(origin,localStage?stage:v.tile,search,path))goals.push_back(id);
  }
  if(!goals.empty())result=find_staged_terrain(i,origin,goals,search,true,true);
  remaining-=initial-search;return result;
 }
 // Bounded mixed original-material search. Direction order and depth are fixed.
 bool mixed_search(TerrainAccessDig& q,int origin,int face,unsigned depth,unsigned limit,const std::vector<int>& goals,int& remaining){
  if(remaining<=0)return false;--remaining;--budget;++work.expansions;
  auto ns=neighbors(face);
  for(int kind:{2,0,1})for(int k=0;k<(kind==2?1:4)&&remaining>0;++k){
   --remaining;--budget;++work.expansions;int a=ns[kind==2?4:k];
   if(a<0||std::find(q.route.begin(),q.route.begin()+depth,a)!=q.route.begin()+depth)continue;
   if(kind?!natural_stair_candidate(a,kind==2&&depth==0?q.worker-1:-1):!terrain_access_barrier(a))continue;
   q.route[depth]=a;q.faces[depth]=face;if(depth==0){q.wall=a;q.face=face;}
   uint32_t saved=q.upward;if(kind==1)q.upward|=1u<<depth;if(kind==2)q.upward|=32u<<depth;
   int end=stage_end(q,depth);auto adjacent=neighbors(end);
   if(terrain_stair_capacity(q)){
    if(depth+1==limit){unsigned down=(q.upward>>5)&15u;if(down&&down!=((1u<<limit)-1))for(int f=0;f<(kind==1?1:4)&&remaining>0;++f){
      int far=kind==1?end:adjacent[f];if(!salvage_open(far)||!walkable(far)||connected(origin,far))continue;q.far=far;
      if(!mixed_shape(q)||!terrain_footprint_clear(q))continue;
      for(int id:goals){if(remaining<=0)break;--remaining;--budget;++work.expansions;q.kit1=id;std::vector<int> path;if(terrain_access_live(q,origin,remaining,path))return true;}
     }
    }else for(int next:terrain_transit_faces(end,remaining)){if(remaining<=0)break;if(mixed_search(q,origin,next,depth+1,limit,goals,remaining))return true;}
   }
   q.upward=saved;q.route[depth]=q.faces[depth]=-1;
  }return false;
 }
 TerrainAccessDig find_mixed_terrain(size_t i,int origin,int& remaining){
  TerrainAccessDig result;if(!mixedDirectionRecovery||natural_stair_occupied()>=naturalStairLimit||remaining<=0)return result;
  int search=remaining-std::min(1024,remaining/4),initial=search;std::vector<int> goals,faces;auto p=pos(origin);
  for(auto e:surfaceKits){if(search<=0||goals.size()>=64)break;--search;--budget;++work.expansions;
   if(!registered_terrain_goal_allowed(e.second))continue;int stage=frontier_repair_stage(e.second);if(stage<0)continue;const auto& v=items[e.second];if(v.type!=4||(v.state!=0&&v.state!=3)||v.worker||!materialAvailable[4].count(e.second)||unsafe_item_source(e.second))continue;
   if(connected(origin,stage)==connected(origin,v.tile))continue;goals.push_back(e.second);
  }
  if(!goals.empty())for(int r=0;r<=8&&search>0;++r)for(int dy=-r;dy<=r&&search>0;++dy)for(int dx=-r;dx<=r&&search>0;++dx){
   if(std::abs(dx)+std::abs(dy)!=r)continue;--search;--budget;++work.expansions;int f=index(p[0]+dx,p[1]+dy,p[2]);if(f<0||!connected(origin,f)||!salvage_open(f)||!walkable(f))continue;
   auto ns=neighbors(f);bool candidate=natural_stair_candidate(ns[4],int(i));for(int k=0;k<4&&!candidate;++k)candidate=terrain_access_barrier(ns[k]);if(candidate)faces.push_back(f);
  }
  for(unsigned limit=2;limit<=4&&search>0;++limit)for(int f:faces){if(search<=0)break;TerrainAccessDig q;q.worker=int(i+1);q.upward=mixedDirectionMarker;
   if(mixed_search(q,origin,f,0,limit,goals,search)){remaining-=initial-search;return q;}
  }
  remaining-=initial-search;return result;
 }
 // Discover bounded cross-level work faces, then search up to four horizontal
 // or upward stages before the older same-elevation searches.
 TerrainAccessDig find_cross_level_recovery(size_t i,int origin,int& remaining){
  TerrainAccessDig none; if(!crossLevelRecovery||remaining<=0)return none;
  const int id=pinnedTerrainKit>=0?pinnedTerrainKit:(!deferredTerrainSearches?deferredTerrainKit:-1);
  if(id<0)return none;
  const int stage=frontier_repair_stage(id);if(stage<0||(connected(origin,stage)&&connected(origin,items[id].tile)))return none;
  int search=remaining-std::min(1024,remaining/4),initial=search;auto p=pos(origin);
  std::array<int,256> faces{};size_t head=0,tail=1;faces[0]=origin;
  struct Start{int wall,face,score;};std::vector<Start> starts;
  auto score=[&](int a){auto b=pos(a);auto dist=[&](int t){auto v=pos(t);return std::abs(b[0]-v[0])+std::abs(b[1]-v[1])+std::abs(b[2]-v[2]);};return std::min(connected(origin,stage)?100000:dist(stage),connected(origin,items[id].tile)?100000:dist(items[id].tile));};
  while(head<tail&&search>0){int f=faces[head++];--search;--budget;++work.expansions;auto ns=neighbors(f);
   for(int k=0;k<6&&search>0;++k){int b=ns[k];if(b<0)continue;
    if(k<4&&terrain_access_barrier(b)){TerrainAccessDig probe;probe.wall=b;probe.face=probe.far=f;probe.route[0]=b;if(terrain_footprint_clear(probe))starts.push_back({b,f,score(b)});}
    if(tail<faces.size()&&edge(f,b,k)&&salvage_open(b)&&demolition_face(b)&&std::find(faces.begin(),faces.begin()+tail,b)==faces.begin()+tail){auto v=pos(b);if(std::abs(v[0]-p[0])+std::abs(v[1]-p[1])+std::abs(v[2]-p[2])<=16&&std::abs(v[2]-p[2])<=4)faces[tail++]=b;}
   }
  }
  std::sort(starts.begin(),starts.end(),[](const Start& a,const Start& b){return std::tie(a.score,a.wall,a.face)<std::tie(b.score,b.wall,b.face);});
  std::vector<int> goals{id};
  for(int limit=1;limit<=4&&search>0;++limit)for(auto start:starts){if(search<=0)break;
   TerrainAccessDig q;q.wall=start.wall;q.face=start.face;q.worker=int(i+1);q.route[0]=q.wall;q.faces[0]=q.face;
   if(staged_terrain_search(q,origin,1,limit,goals,search,true)){std::vector<int> path;if(terrain_access_live(q,origin,search,path)){remaining-=initial-search;return q;}}
  }
  remaining-=initial-search;return none;
 }
 // Find downward starts at any bounded reachable work face, rather than only
 // the worker's elevation. Keep the same route/capacity/live safety checks.
 TerrainAccessDig find_cross_level_descent(size_t i,int origin,int& remaining){
  TerrainAccessDig none; if(remaining<=0||natural_stair_occupied()>=naturalStairLimit)return none;
  int id=pinnedTerrainKit>=0?pinnedTerrainKit:(!deferredTerrainSearches?deferredTerrainKit:-1);
  if(id<0||!terrain_goal_allowed(id))return none;
  int stage=frontier_repair_stage(id);if(stage<0||!connected(origin,stage)||connected(origin,items[id].tile))return none;
  int search=remaining/2,initial=search;auto p=pos(origin),target=pos(items[id].tile);
  std::array<int,256> faces{};size_t head=0,tail=1;faces[0]=origin;
  struct Start{int wall,face,score;};std::vector<Start> starts;
  while(head<tail&&search>0){int f=faces[head++];--search;--budget;++work.expansions;auto ns=neighbors(f);int a=ns[4];
   if(natural_stair_candidate(a,int(i))){auto v=pos(a);starts.push_back({a,f,std::abs(v[0]-target[0])+std::abs(v[1]-target[1])+std::abs(v[2]-target[2])});}
   for(int k=0;k<6;++k){int b=ns[k];if(b<0||tail==faces.size()||!edge(f,b,k)||!salvage_open(b)||!demolition_face(b)||std::find(faces.begin(),faces.begin()+tail,b)!=faces.begin()+tail)continue;auto v=pos(b);if(std::abs(v[0]-p[0])+std::abs(v[1]-p[1])+std::abs(v[2]-p[2])<=16&&std::abs(v[2]-p[2])<=4)faces[tail++]=b;}
  }
  std::sort(starts.begin(),starts.end(),[](const Start& a,const Start& b){return std::tie(a.score,a.wall,a.face)<std::tie(b.score,b.wall,b.face);});
  std::vector<int> goals{id};
  for(unsigned limit=1;limit<=4&&limit+natural_stair_occupied()<=naturalStairLimit&&search>0;++limit)for(auto start:starts){if(search<=0)break;
   TerrainAccessDig q{start.wall,start.face,-1,id,-1,int(i+1),0};q.upward=16;q.route[0]=q.wall;q.faces[0]=q.face;
   if(descent_search(q,origin,1,limit,goals,search)){std::vector<int> path;if(terrain_access_live(q,origin,search,path)){remaining-=initial-search;return q;}}
  }
  remaining-=initial-search;return none;
 }
 // Generalized non-span access uses the same persisted connector, route
 // preflight, footprint exclusion and natural-stair transaction as bridge work.
 // Search is bounded by the caller's 4096-operation budget, in staging order.
 TerrainAccessDig find_strict_nonbridge_access(size_t i,int origin,int& remaining){
  TerrainAccessDig none;if(!strict_nonbridge_recovery_pending()||remaining<=0)return none;
  int search=remaining-std::min(1024,remaining/4),initial=search;
  std::vector<int> goals;auto p=pos(origin);
  for(auto e:constructionTargets){
   if(search<=0||goals.size()>=64)break;--search;--budget;++work.expansions;
   int id=strict_repair_original(e.second);if(id<0||!strict_nonbridge_target(e.second)||!terrain_goal_allowed(id))continue;
   const auto& v=items[id];int impact=strict_deep_impact_endpoint(id),source=impact>=0?impact:v.tile;
   if(v.type!=4||(v.state!=0&&v.state!=3)||v.worker||(impact<0&&!materialAvailable[4].count(id))||unsafe_item_source(id))continue;
   if(!freeStockpiles.count(e.first)||!construction_terrain_clear(e.first)||connected(origin,e.first)==connected(origin,source))continue;
   goals.push_back(id);
  }
  if(goals.empty()){remaining-=initial-search;return none;}
  // A deep non-span original was absent from the registered-only descent
  // selector. Reserve at most half of this search for a true multi-level
  // descent before sweeping single-level or horizontal candidates.
  if(multistageDownwardRecovery&&search>0&&std::any_of(goals.begin(),goals.end(),[&](int id){
   int stage=frontier_repair_stage(id);return stage>=0&&connected(origin,stage)&&p[2]-pos(strict_recovery_source(id))[2]>=2;
  })){
   int deep=search/2,before=deep;
   auto candidate=find_multistage_descent(i,origin,deep,2,&goals);
   search-=before-deep;
   if(candidate.wall>=0){remaining-=initial-search;return candidate;}
  }
  if(downwardTerrainRecovery&&natural_stair_occupied()<naturalStairLimit&&p[2]>=2){
   int descent=std::min(2048,search/2),before=descent;
   for(int radius=0;radius<=16&&descent>0;++radius)for(int dy=-radius;dy<=radius&&descent>0;++dy)for(int dx=-radius;dx<=radius&&descent>0;++dx){
    if(std::abs(dx)+std::abs(dy)!=radius)continue;--descent;--budget;++work.expansions;
    int face=index(p[0]+dx,p[1]+dy,p[2]);if(face<0||!connected(origin,face))continue;
    int wall=neighbors(face)[4];if(!natural_stair_candidate(wall,int(i)))continue;auto ns=neighbors(wall);
    for(int k=0;k<4&&descent>0;++k){int far=ns[k];if(!salvage_open(far)||!walkable(far)||connected(origin,far))continue;
     for(int id:goals){if(descent<=0)break;--descent;--budget;++work.expansions;
      TerrainAccessDig q{wall,face,far,id,-1,int(i+1),0};std::vector<int> route;
      if(downward_live(q,origin,descent,route)){search-=before-descent;remaining-=initial-search;return q;}
     }
    }
   }search-=before-descent;
  }
  if(stagedTerrainRecovery&&search>0)none=find_staged_terrain(i,origin,goals,search,true);
  remaining-=initial-search;
  if(none.wall<0&&remaining>0&&recoveryLiveness){
   int pin=pinnedTerrainKit>=0?pinnedTerrainKit:(!deferredTerrainSearches?deferredTerrainKit:-1);
   if(strict_nonbridge_goal_target(pin,true)>=0){
    none=find_cross_level_descent(i,origin,remaining);
    if(none.wall<0&&remaining>0)none=find_cross_level_recovery(i,origin,remaining);
   }
  }
  return none;
 }
 // Start at the stranded material instead of sweeping an unrelated worker
 // radius. Every candidate still passes the same dry route, footprint, peer
 // and stair-capacity checks. The search is a bounded hint, not a reachability
 // certificate; fall back to the established search on a miss.
 TerrainAccessDig find_claim_local_descent(size_t i,int origin,int& remaining,bool nonbridge,bool interruptedOnly=false){
  TerrainAccessDig none;
  if(!strictRepairClaims||!downwardTerrainRecovery||remaining<=0||natural_stair_occupied()>=naturalStairLimit)return none;
  int search=std::min(1024,remaining/2),initial=search;
  for(auto ct:constructionTargets){
   if(search<=0)break;--search;--budget;++work.expansions;
   int target=ct.second,id=strict_repair_original(target);
   if(id<0||strict_nonbridge_target(target)!=nonbridge||!terrain_goal_allowed(id))continue;
   if(interruptedOnly&&std::none_of(logistics.begin(),logistics.end(),[&](const LogisticsRecord& l){return l.phase==4&&(l.reason==3||l.reason==4)&&l.target==target&&l.uid==uint32_t(public_id(id));}))continue;
   if(frontier_repair_stage(id)!=ct.first||!freeStockpiles.count(ct.first)||!construction_terrain_clear(ct.first)||!connected(origin,ct.first))continue;
   const auto& v=items[id];if(v.type!=4||(v.state!=0&&v.state!=3)||v.worker||!materialAvailable[4].count(id)||unsafe_item_source(id)||connected(origin,v.tile))continue;
   auto p=pos(v.tile);
   // First test the actual landing and its dry component within distance 4.
   for(int radius=0;radius<=4&&search>0;++radius)for(int dy=-radius;dy<=radius&&search>0;++dy)for(int dx=-radius;dx<=radius&&search>0;++dx){
    if(std::abs(dx)+std::abs(dy)!=radius)continue;--search;--budget;++work.expansions;
    int far=index(p[0]+dx,p[1]+dy,p[2]);if(!salvage_open(far)||!walkable(far)||!connected(far,v.tile)||connected(origin,far))continue;
    for(int k=0;k<4&&search>0;++k){
     --search;--budget;++work.expansions;int wall=neighbors(far)[k];if(!natural_stair_candidate(wall,int(i)))continue;
     int face=neighbors(wall)[5];if(face<0||!connected(origin,face))continue;
     TerrainAccessDig q{wall,face,far,id,-1,int(i+1),0};std::vector<int> path;
     if(terrain_access_live(q,origin,search,path)){remaining-=initial-search;return q;}
    }
   }
  }
  remaining-=initial-search;return none;
 }
 // Alternating scheduled search opportunities need no new persisted cursor.
 // A retained pin (or due deferred goal) overrides category arbitration.
 bool prefer_strict_nonbridge(size_t i)const{
  return ((uint64_t(s.tick)+i)/10)%2==0;
 }
 TerrainAccessDig find_terrain_access(size_t i,int origin,int& remaining){
  TerrainAccessDig result;if(!terrainAccessRecovery||remaining<=0||salvageProject.lower>=0||deliveryKit>=0)return result;
  bool span=bridge_disaster_pending(),other=strict_nonbridge_recovery_pending();
  if(!span&&!other)return result;
  unsigned alive=0;for(const auto& d:dwarves)if(d.health)++alive;if(alive!=1&&!concurrentTerrainRecovery)return result;
  if(!span){
   if(std::any_of(logistics.begin(),logistics.end(),[](const LogisticsRecord& l){return l.phase==4&&(l.reason==3||l.reason==4);})){
    auto q=find_claim_local_descent(i,origin,remaining,true,true);if(q.wall>=0)return q;
   }
   return find_strict_nonbridge_access(i,origin,remaining);
  }
  if(!other){
   // Retain the bounded local original-material probe after mixed demand ends.
   // Otherwise expensive legacy mixed/deep searches can starve nearby landings.
   if(strictRepairClaims){auto q=find_claim_local_descent(i,origin,remaining,false);if(q.wall>=0)return q;}
   return find_registered_terrain_access(i,origin,remaining);
  }
  int pin=pinnedTerrainKit>=0?pinnedTerrainKit:(!deferredTerrainSearches?deferredTerrainKit:-1);
  if(pin>=0){
   if(strict_nonbridge_goal_target(pin,true)>=0)return find_strict_nonbridge_access(i,origin,remaining);
   if(strictRepairClaims){auto q=find_claim_local_descent(i,origin,remaining,false);if(q.wall>=0)return q;}
   return find_registered_terrain_access(i,origin,remaining);
  }
  // No starvation by category priority: reserve a quarter of the same budget
  // for the other category if the first search cannot publish a connector.
  // Neither search changes authoritative ownership or the peer slot.
  bool nonbridge=prefer_strict_nonbridge(i);
  auto search=[&](bool otherCategory,int& available){
   auto local=find_claim_local_descent(i,origin,available,otherCategory);if(local.wall>=0)return local;
   if(otherCategory)return find_strict_nonbridge_access(i,origin,available);
   // Try a direct descent first in mixed demand. Keep the established deeper
   // registered search as fallback, never change the pure-span trajectory.
   if(downwardTerrainRecovery){auto q=find_downward_terrain(i,origin,available,true,false);if(q.wall>=0)return q;}
   return find_registered_terrain_access(i,origin,available);
  };
  int first=remaining-remaining/4,initial=first;
  auto q=search(nonbridge,first);remaining-=initial-first;
  if(q.wall>=0)return q;
  return search(!nonbridge,remaining);
 }
 TerrainAccessDig find_registered_terrain_access(size_t i,int origin,int& remaining){
  TerrainAccessDig result;
  if(recoveryLiveness){auto q=find_cross_level_descent(i,origin,remaining);if(q.wall>=0)return q;}
  if(crossLevelRecovery){auto q=find_cross_level_recovery(i,origin,remaining);if(q.wall>=0)return q;}
  if(saturatedHorizontalRecovery&&natural_stair_occupied()==naturalStairLimit){auto q=find_saturated_horizontal(i,origin,remaining);if(q.wall>=0)return q;}
  // Deep original goals get a bounded pure-descent attempt before the more
  // expensive mixed search. Older envelopes retain their exact policy.
  if(deepDescentRecovery&&remaining>0){
   auto q=find_multistage_descent(i,origin,remaining,3);if(q.wall>=0)return q;
  }
  if(mixedDirectionRecovery){auto q=find_mixed_terrain(i,origin,remaining);if(q.wall>=0)return q;}
  if(downwardTerrainRecovery){auto q=find_downward_terrain(i,origin,remaining,true,!capacityAwareTerrainRecovery);if(q.wall>=0)return q;}
  if(multistageDownwardRecovery&&remaining>0){auto q=find_multistage_descent(i,origin,remaining);if(q.wall>=0)return q;}
  if(frontierTerrainRecovery){auto q=find_frontier_terrain(i,origin,remaining);if(q.wall>=0)return q;}
  if(generalizedFrontierRecovery&&remaining>0&&!(saturatedHorizontalRecovery&&natural_stair_occupied()==naturalStairLimit)){
   // A distinct bounded goal search also permits horizontal-only access at
   // full stair capacity. Do not spend the spare-material budget on dead ends.
   int search=remaining/2,initial=search;std::vector<int> goals;
   for(const auto& e:surfaceKits){if(search<=0||goals.size()>=64)break;--search;--budget;++work.expansions;
    if(!registered_terrain_goal_allowed(e.second))continue;int stage=frontier_repair_stage(e.second);if(stage<0||(!capacityAwareTerrainRecovery&&connected(origin,stage)))continue;
    const auto& v=items[e.second];if(v.type!=4||(v.state!=0&&v.state!=3)||v.worker||!materialAvailable[4].count(e.second)||unsafe_item_source(e.second))continue;
    std::vector<int> path;if(capacityAwareTerrainRecovery&&connected(origin,stage)){
     if(!connected(origin,v.tile)&&terrain_access_route(origin,stage,search,path))goals.push_back(e.second);
    }else if(terrain_access_route(origin,v.tile,search,path))goals.push_back(e.second);
   }
   TerrainAccessDig q;if(!goals.empty())q=find_staged_terrain(i,origin,goals,search,true);remaining-=initial-search;if(q.wall>=0)return q;
  }
  if(terrain_original_only())return result;
  // Only after bounded original-repair searches may a spare-pair route compete.
  if(capacityAwareTerrainRecovery&&remaining>0){auto q=find_downward_terrain(i,origin,remaining,false,true);if(q.wall>=0)return q;}
  // Bound candidate inventory and footprint. A reachable pair already suffices.
  std::vector<int> remote;unsigned local=0,examined=0;
  for(int id:materialAvailable[4]){if(++examined>64)return result;if(!terrain_access_kit(id))continue;std::vector<int> path;
   if(terrain_access_route(origin,items[id].tile,remaining,path)){if(++local>=2)return result;}else if(!connected(origin,items[id].tile))remote.push_back(id);
  }
  if(remote.size()<2)return result;if(stagedTerrainRecovery)return find_staged_terrain(i,origin,remote,remaining);auto p=pos(origin);
  for(int radius=1;radius<=8&&remaining>0;++radius)for(int dy=-radius;dy<=radius&&remaining>0;++dy)for(int dx=-radius;dx<=radius&&remaining>0;++dx){
   if(std::abs(dx)+std::abs(dy)!=radius)continue;int wall=index(p[0]+dx,p[1]+dy,p[2]);if(!terrain_access_barrier(wall))continue;auto n=neighbors(wall);
   for(int k=0;k<4&&remaining>0;++k){int face=n[k],far=n[k^1];if(face<0||far<0||connected(origin,far)||!salvage_open(far)||!walkable(far))continue;
    std::vector<int> path;if(!terrain_access_route(origin,face,remaining,path))continue;
    int first=-1;for(int id:remote){if(!terrain_access_route(far,items[id].tile,remaining,path))continue;if(first<0){first=id;continue;}TerrainAccessDig q{wall,face,far,first,id,int(i+1),0};if(!exclusiveTerrainRecovery||terrain_footprint_clear(q))return q;}
   }
  }
  if(corridorTerrainRecovery)for(int radius=1;radius<=8&&remaining>0;++radius)for(int dy=-radius;dy<=radius&&remaining>0;++dy)for(int dx=-radius;dx<=radius&&remaining>0;++dx){
   if(std::abs(dx)+std::abs(dy)!=radius)continue;int wall=index(p[0]+dx,p[1]+dy,p[2]);if(!terrain_access_barrier(wall))continue;
   auto n=neighbors(wall);for(int k=0;k<4&&remaining>0;++k){int face=n[k];std::vector<int> path;if(!terrain_access_route(origin,face,remaining,path))continue;
    int far=n[k^1];for(int count=2;count<=4&&far>=0&&remaining>0;++count){if(!terrain_access_barrier(far))break;far=neighbors(far)[k^1];if(far<0)break;if(!salvage_open(far)||!walkable(far)||connected(origin,far))continue;
     int first=-1;for(int id:remote){if(!terrain_access_route(far,items[id].tile,remaining,path))continue;if(first<0){first=id;continue;}TerrainAccessDig q{wall,face,far,first,id,int(i+1),0};if(!exclusiveTerrainRecovery||terrain_footprint_clear(q))return q;}
    }
   }
  }
  if(naturalStairRecovery)for(int radius=1;radius<=8&&remaining>0;++radius)for(int dy=-radius;dy<=radius&&remaining>0;++dy)for(int dx=-radius;dx<=radius&&remaining>0;++dx){
   if(std::abs(dx)+std::abs(dy)!=radius)continue;int wall=index(p[0]+dx,p[1]+dy,p[2]);if(!natural_stair_candidate(wall))continue;auto n=neighbors(wall);int far=n[5];if(connected(origin,far))continue;
   for(int k=0;k<4&&remaining>0;++k){int face=n[k];std::vector<int> path;if(!terrain_access_route(origin,face,remaining,path))continue;
    int first=-1;for(int id:remote){if(!terrain_access_route(far,items[id].tile,remaining,path))continue;if(first<0){first=id;continue;}TerrainAccessDig q{wall,face,far,first,id,int(i+1),0};if(!exclusiveTerrainRecovery||terrain_footprint_clear(q))return q;}
   }
  }
  if(turningTerrainRecovery)for(int radius=1;radius<=8&&remaining>0;++radius)for(int dy=-radius;dy<=radius&&remaining>0;++dy)for(int dx=-radius;dx<=radius&&remaining>0;++dx){
   if(std::abs(dx)+std::abs(dy)!=radius)continue;int wall=index(p[0]+dx,p[1]+dy,p[2]);if(!terrain_access_barrier(wall))continue;auto n=neighbors(wall);
   for(int k=0;k<4&&remaining>0;++k){int face=n[k];std::vector<int> path;if(!terrain_access_route(origin,face,remaining,path))continue;
    for(int count=2;count<=4&&remaining>0;++count){TerrainAccessDig q;q.wall=wall;q.face=face;q.worker=int(i+1);q.route[0]=wall;
     if(terrain_turning_search(q,origin,1,count,remote,remaining))return q;
    }
   }
  }return result;
 }
 // Horizontal excavation can remove the walking surface immediately above it.
 // Prove that the other slot's live access and material-delivery connections
 // survive removal of that tile before committing. A bounded failed proof
 // defers this carve without dropping its route or spending its reservation.
 bool terrain_peer_carve_safe(const TerrainAccessDig& q,bool vertical,int& remaining){
  if(!concurrentTopologyRecovery||vertical)return true;
  int top=neighbors(q.wall)[5];if(top<0||!walkable(top)||tiles[top].stairs)return true;
  auto preserve=[&](int a,int b){
   if(a<0||b<0||!connected(a,b)||!connected(a,top))return true;
   if(a==top||b==top)return false;
   if(remaining<=0)return false;
   Route r;begin_route(r,a,b);
   while(r.path.empty()&&!r.open.empty()&&remaining>0){route_pop(r,true,true,top);--remaining;--budget;++work.expansions;}
   return !r.path.empty();
  };
  const auto& peer=secondaryTerrainDig;
  if(peer.wall>=0){const auto& d=dwarves[peer.worker-1];int at=index(d.x,d.y,d.z);
   if(!preserve(at,peer.face)||!preserve(at,frontier_repair_stage(peer.kit1))||!preserve(at,items[peer.kit1].tile))return false;
   for(unsigned j=1;j<peer.route.size()&&peer.route[j]>=0;++j){int end=stage_end(peer,j-1);if(!preserve(end,peer.faces[j]))return false;}
  }
  // Keep the physical return path available after a peer finishes excavation
  // and before its original material has been installed.
  for(int id:{secondaryPinnedKit,secondaryDeferredKit})if(id>=0&&terrain_goal_pending(id)){
   int stage=frontier_repair_stage(id);if(stage<0){for(auto e:pendingInfrastructureRepair)if(e.second==id){stage=reconstruction_stage(e.first);break;}}
   if(!preserve(items[id].tile,stage))return false;
  }
  return true;
 }
 // A genuine dual-ready mutual guard rejection is a trigger to search,
 // not permission to weaken either guard. Replan only to a single horizontal
 // connector whose overhead support loss leaves both projects' live dry
 // connections intact. Preserve goals and the peer record; charge the tick budget.
 // Recheck both sides of an original-material horizontal connector against
 // loss of its overhead walking surface. No cached certificate survives edits.
 bool terrain_own_carve_safe(const TerrainAccessDig& q,int origin,int& remaining){
  if(q.kit1<0||q.kit1>=int(items.size())||q.kit2!=-1||q.route[0]!=q.wall||q.route[1]>=0)return false;
  int top=neighbors(q.wall)[5];
  if(top<0||!walkable(top)||tiles[top].stairs)return true;
  auto preserve=[&](int a,int b){
   if(a<0||b<0||!connected(a,b)||!connected(a,top))return true;
   if(a==top||b==top||remaining<=0)return false;
   Route r;begin_route(r,a,b);
   while(r.path.empty()&&!r.open.empty()&&remaining>0){route_pop(r,true,true,top);--remaining;--budget;++work.expansions;}
   return !r.path.empty();
  };
  int stage=frontier_repair_stage(q.kit1),kit=items[q.kit1].tile;
  return preserve(origin,q.face)&&preserve(origin,kit)&&preserve(origin,stage)&&
         preserve(q.far,kit)&&preserve(q.far,stage)&&remaining>0;
 }
 bool replan_mutual_terrain(const TerrainAccessDig& q,int origin,int& remaining){
  if(!concurrentTopologyRecovery||!stagedTerrainRecovery||!transitTerrainRecovery||remaining<=0||
     q.kit2!=-1||q.progress!=9||origin!=q.face||pinnedTerrainKit!=q.kit1)return false;
  auto peer=secondaryTerrainDig;
  if(peer.wall<0||peer.worker<=0||peer.worker>int(dwarves.size())||peer.kit2!=-1||
     peer.progress!=9||secondaryPinnedKit!=peer.kit1)return false;
  const auto& worker=dwarves[peer.worker-1];int other=index(worker.x,worker.y,worker.z);
  if(!worker.health||other!=peer.face||(burial&&burial->buried(uint32_t(peer.worker))))return false;
  {
   struct Scope{DFWorld& w;Scope(DFWorld& v):w(v){w.swap_terrain_slots();}~Scope(){w.swap_terrain_slots();}} scope(*this);
   std::vector<int> path;
   if(!terrain_goal_allowed(peer.kit1)||!terrain_access_live(peer,other,remaining,path)||remaining<=0)return false;
   bool vertical=stage_down(peer,0)||downward_project(peer)||(stagedTerrainRecovery&&peer.route[0]>=0?bool(peer.upward&1u):peer.far==neighbors(peer.wall)[5]);
   if(terrain_peer_carve_safe(peer,vertical,remaining)||remaining<=0)return false;
  }
  auto p=pos(origin);
  for(int radius=1;radius<=8&&remaining>0;++radius)for(int dy=-radius;dy<=radius&&remaining>0;++dy)for(int dx=-radius;dx<=radius&&remaining>0;++dx){
   if(std::abs(dx)+std::abs(dy)!=radius)continue;
   --remaining;--budget;++work.expansions;
   int wall=index(p[0]+dx,p[1]+dy,p[2]);if(wall<0||wall==q.wall||!terrain_access_barrier(wall))continue;
   auto ns=neighbors(wall);
   for(int a=0;a<4&&remaining>0;++a)for(int b=0;b<4&&remaining>0;++b){
    --remaining;--budget;++work.expansions;
    if(a==b||ns[a]<0||ns[b]<0||!salvage_open(ns[a])||!walkable(ns[a])||
       !salvage_open(ns[b])||!walkable(ns[b])||!connected(origin,ns[a])||connected(origin,ns[b]))continue;
    TerrainAccessDig candidate;candidate.wall=wall;candidate.face=ns[a];candidate.far=ns[b];
    candidate.kit1=q.kit1;candidate.worker=q.worker;candidate.route[0]=wall;candidate.faces[0]=ns[a];
    if(!terrain_footprints_disjoint(candidate,peer)||!terrain_goal_allowed(candidate.kit1)||
       !terrain_access_record_valid_one(candidate,pinnedTerrainKit,deferredTerrainKit,terrainGoalMisses,deferredTerrainSearches))continue;
    std::vector<int> path;
    if(!terrain_access_live(candidate,origin,remaining,path)||remaining<=0||
       !terrain_peer_carve_safe(candidate,false,remaining))continue;
    // Preserve both sides of the replacement connector, including the
    // remote repair stage or original kit that the carve must make reachable.
    if(!terrain_own_carve_safe(candidate,origin,remaining))continue;
    // No excavation, inventory mutation or peer release here. All fallible
    // checks completed; normal scheduler will walk, progress and recheck.
    terrainAccessDig=candidate;return true;
   }
  }
  return false;
 }
 // Release only interrupted ownership; the persistent original goal survives.
 void reconcile_interrupted_terrain_workers(){
  if(!concurrentDisasterRecovery)return;
  auto interrupted=[&](const TerrainAccessDig& q){return q.worker>0&&(!dwarves[q.worker-1].health||(burial&&burial->buried(uint32_t(q.worker))));};
  if(interrupted(terrainAccessDig))terrainAccessDig={};
  if(interrupted(secondaryTerrainDig))secondaryTerrainDig={};
 }
 bool terrain_access_step(size_t i,int origin){
  if(!concurrentTerrainRecovery)return terrain_access_step_slot(i,origin);
  reconcile_interrupted_terrain_workers();reconcile_terrain_goal();
  const int worker=int(i+1);
  if(terrainAccessDig.worker==worker)return terrain_access_step_slot(i,origin);
  bool useSecond=secondaryTerrainDig.worker==worker||(terrainAccessDig.wall>=0&&secondaryTerrainDig.wall<0);
  if(concurrentTopologyRecovery&&terrainAccessDig.wall<0&&secondaryTerrainDig.wall<0){
   bool first=pinnedTerrainKit>=0||deferredTerrainKit>=0, second=secondaryPinnedKit>=0||secondaryDeferredKit>=0;
   useSecond=second&&(!first||((s.tick/10+i)%2==1));
  }
  if(!useSecond)return terrainAccessDig.wall<0?terrain_access_step_slot(i,origin):false;
  struct SlotScope{DFWorld& w;SlotScope(DFWorld& v):w(v){w.swap_terrain_slots();}~SlotScope(){w.swap_terrain_slots();}} scope(*this);
  return terrain_access_step_slot(i,origin);
 }
 bool terrain_access_step_slot(size_t i,int origin){
  if(!terrainAccessRecovery)return false;
  reconcile_terrain_goal();
  if(terrainAccessDig.worker&&terrainAccessDig.worker!=int(i+1))return false;
  if((!bridge_disaster_pending()&&!strict_nonbridge_recovery_pending())||salvageProject.lower>=0||deliveryKit>=0){terrainAccessDig={};return false;}
  int remaining=std::min(4096,budget);if(remaining<=0)return false;
  auto q=terrainAccessDig;bool fresh=q.wall<0;const bool scheduled=fresh;
  if(fresh){if((s.tick+i)%10!=0)return false;if(fairGoalRecovery&&!concurrentTerrainRecovery&&std::count_if(dwarves.begin(),dwarves.end(),[](const auto& d){return d.health>0;})!=1)return false;try{q=find_terrain_access(i,origin,remaining);}catch(...){if(naturalStairRecovery)reservation_preflight_failed();throw;}if(q.wall<0){terrain_fair_search_result(false);return false;}if(!corridorTerrainRecovery)terrainAccessDig=q;}
  std::vector<int> path;bool live=false;
  try{live=(!concurrentTerrainRecovery||(q.kit2==-1&&terrain_goal_allowed(q.kit1)))&&terrain_access_live(q,origin,remaining,path);}catch(...){if(naturalStairRecovery)reservation_preflight_failed();throw;}
  // A later-stage interruption must not erase the old project before fallible
  // replacement preflight. The same bounded budget covers both attempts.
  if(!live&&dynamicTerrainRecovery&&!fresh&&remaining>0){
   try{auto replacement=find_terrain_access(i,origin,remaining);if(replacement.wall>=0&&(!concurrentTerrainRecovery||(replacement.kit2==-1&&terrain_goal_allowed(replacement.kit1)))&&terrain_access_live(replacement,origin,remaining,path)){q=replacement;live=true;fresh=true;}}
   catch(...){reservation_preflight_failed();throw;}
  }
  if(!live){terrainAccessDig={};if(fresh)terrain_fair_search_result(false);return false;}
  if(fresh&&corridorTerrainRecovery){if(scheduled)terrain_fair_search_result(true);terrainAccessDig=q;if(pinnedGoalRecovery&&q.kit2==-1)pinnedTerrainKit=q.kit1;}
  auto& d=dwarves[i];if(origin!=q.face){if(path.size()<2){terrainAccessDig={};return false;}auto p=pos(path[1]);d.x=p[0];d.y=p[1];d.z=p[2];d.activity=1;return true;}
  if(q.progress<9){++terrainAccessDig.progress;d.activity=1;d.work=clamp(d.work+20);return true;}
  // Use the same removal operation as emergency rescue excavation. A scoped
  // backup protects the authoritative terrain mutation and derived indexes.
  if(globalStairReservations&&!global_stair_capacity_valid())return false;
  if(concurrentTopologyRecovery){bool vertical=stage_down(q,0)||downward_project(q)||(stagedTerrainRecovery&&q.route[0]>=0?bool(q.upward&1u):q.far==neighbors(q.wall)[5]);
   try{
    if(!terrain_peer_carve_safe(q,vertical,remaining)){replan_mutual_terrain(q,origin,remaining);d.activity=1;return true;}
    // Replacement records have the same persisted shape as ordinary
    // original-kit connectors. Revalidate ALL such single-stage horizontal
    // commits instead of adding a transient or noncanonical replacement flag.
    if(!vertical&&q.kit2==-1&&q.route[0]==q.wall&&q.route[1]<0&&
       !terrain_own_carve_safe(q,origin,remaining)){d.activity=1;return true;}
   }catch(...){reservation_preflight_failed();throw;}
  }
  return commit_terrain_carve(i,q);
 }
 // Commit an already preflighted terrain carve. Kept separate from planning
 // so resource qualification can measure the actual rollback + mutation path.
 // Callers must establish live route, footprint, capacity and peer safety.
 bool commit_terrain_carve(size_t i,TerrainAccessDig q){
  DFWorld backup(*this);
  backup.tiles.changedChunks.reserve(tiles.changedChunks.capacity());backup.tiles.accessChangedChunks.reserve(tiles.accessChangedChunks.capacity());backup.tiles.wakeTiles.reserve(tiles.wakeTiles.capacity());backup.structuralFrontier.reserve(structuralFrontier.capacity());backup.structuralEvents.reserve(structuralEvents.capacity());backup.corridorDigs.reserve(corridorDigs.capacity());backup.generalDigs.reserve(generalDigs.capacity());
  try{int a=q.wall;bool vertical=stage_down(q,0)||downward_project(q)||(stagedTerrainRecovery&&q.route[0]>=0?bool(q.upward&1u):q.far==neighbors(a)[5]);int landing=vertical?neighbors(a)[5]:a;int next=-1;if(q.route[0]>=0){next=q.route[1];}else if(corridorTerrainRecovery&&!vertical){int dir=terrain_corridor_direction(q);if(dir>=0)next=neighbors(a)[dir];}if(vertical)naturalStairs.insert(a);excavate_phase_rock(a);auto& t=tiles[a];t.material=t.hardness=t.ore=0;
   if(vertical){t.stairs=2;tiles[landing].stairs=3;tiles.changed(landing);}tiles.changed(a);topology_added(a);if(vertical)topology_added(landing);structural_restart();terrainAccessDig={};if(next>=0&&next!=q.far){q.face=transitTerrainRecovery?q.faces[1]:landing;q.wall=next;q.progress=0;if(q.route[0]>=0){if(mixed_project(q))q.upward=mixedDirectionMarker|((q.upward&15u)>>1)|((((q.upward>>5)&15u)>>1)<<5);else if(!staged_descent(q))q.upward>>=1;for(size_t j=1;j<q.route.size();++j)q.route[j-1]=q.route[j];q.route.back()=-1;if(transitTerrainRecovery){for(size_t j=1;j<q.faces.size();++j)q.faces[j-1]=q.faces[j];q.faces.back()=-1;}}terrainAccessDig=q;}auto& d=dwarves[i];d.activity=1;d.mining=std::min(20,d.mining+1);return true;}catch(...){*this=std::move(backup);throw;}
 }
 // Idle wandering is discretionary, unlike rescue, egress, nutrition and
 // real logistics. A non-owner entering a pending descent's overhead face
 // would invalidate access_barrier_dynamic_safe on the next preflight.
 // Protect only live strict non-span staged descents, not whole footprints
 // or already published stair pairs. No additional authoritative state.
 // Strict non-span deck impact debris may retain an original beneath its
 // destroyed deck after the buried victim dies. Rescue admission correctly
 // excludes dead victims; material recovery must not depend on reviving one.
 // Clear exact shallow or deep vertical impact geometry from a grounded
 // adjacent upper bank. A deep trapped worker may clear from its local
 // component before the return connection exists. No new persistent job,
 // no stair allocation, no live rescue preemption or material substitution.
 bool strict_dead_impact_clearance(size_t i,int origin){
  if(!strictRepairClaims||!concurrentDisasterRecovery||!debrisImpact||!burial||
     !generalizedFrontierRecovery||terrainAccessDig.wall>=0||secondaryTerrainDig.wall>=0||
     salvageProject.lower>=0||deliveryKit>=0||demolition_rescue_reserved(uint32_t(i+1))||
     (s.tick+i)%10!=0||budget<=0)return false;
  int left=std::min(4096,budget);
  auto charge=[&](){if(left<=0)return false;--left;--budget;++work.expansions;return true;};
  for(auto ct:constructionTargets){
   if(!charge())break;
   int target=ct.second,id=strict_repair_original(target);
   auto ws=structuralWorkshops.find(ct.first);
   if(id<0||!strict_nonbridge_target(target)||!terrain_goal_pending(id)||ws==structuralWorkshops.end()||
      ws->second.recipe!=13||!freeStockpiles.count(ct.first)||!construction_terrain_clear(ct.first))continue;
   int deep=strict_deep_impact_endpoint(id),top=deep>=0?deep:target;
   if(deep<0&&!connected(origin,ct.first))continue;
   int a=neighbors(top)[4];const auto& v=items[id];
   if(a<0||v.tile!=a||v.type!=4||v.state!=0||v.worker||materialAvailable[4].count(id)||
      tiles[a].material!=1||tiles[a].hardness!=1||tiles[a].ore||tiles[a].stairs||tiles[a].designation||
      tiles[a].water||unsafe_heat(a)||!salvage_open(top)||tiles[top].stairs||
      itemsByTile.count(top)||installed_natural_footing(a)||naturalStairs.count(a)||
      construction_owned(a)||builtKits.count(a)||columnKits.count(a)||surfaceKits.count(a)||
      structuralStockpiles.count(a)||structuralWorkshops.count(a)||bridge_footprint(a)||bridge_column_site(a)||
      salvage_reserved(a)||salvage_reserved(top)||!natural_stair_footing(a))continue;
   int upper=neighbors(top)[5];if(upper>=0&&solid(upper))continue;
   bool deadBuried=false,safe=true;
   for(const auto& d:dwarves){
    int at=index(d.x,d.y,d.z);
    if(at==a){if(d.health||!burial->buried(d.id)){safe=false;break;}deadBuried=true;}
    if(at==top){safe=false;break;}
   }
   if(!safe||!deadBuried)continue;
   // All neighboring solids keep independent natural foundations. Do not
   // weaken installed structures or allow top to be a walking cut vertex.
   for(int b:neighbors(a))if(b>=0&&solid(b)&&!natural_stair_footing(b)){safe=false;break;}
   if(!safe)continue;
   std::vector<int> banks;auto ns=neighbors(top);
   for(int k=0;k<4;++k){
    int b=ns[k];if(b<0||!edge(top,b,k))continue;
    if(!demolition_face(b)||!natural_stair_footing(b)){safe=false;break;}banks.push_back(b);
   }
   if(!safe||banks.empty())continue;
   for(size_t j=1;j<banks.size()&&safe;++j){
    Route route;begin_route(route,banks[0],banks[j]);
    while(route.path.empty()&&!route.open.empty()&&charge())route_pop(route,true,true,top);
    if(route.path.empty())safe=false;
   }
   if(!safe||left<=0)continue;
   std::vector<int> path;
   for(int bank:banks){
    if(!terrain_access_route(origin,bank,left,path))continue;
    if(origin!=bank){
     if(path.size()<2||path[1]==top)continue;
     auto p=pos(path[1]);auto& d=dwarves[i];d.x=p[0];d.y=p[1];d.z=p[2];d.activity=1;return true;
    }
    // No fallible publication without a complete rollback image.
    DFWorld backup(*this);
    backup.tiles.changedChunks.reserve(tiles.changedChunks.capacity());backup.tiles.accessChangedChunks.reserve(tiles.accessChangedChunks.capacity());backup.tiles.wakeTiles.reserve(tiles.wakeTiles.capacity());backup.structuralFrontier.reserve(structuralFrontier.capacity());backup.structuralEvents.reserve(structuralEvents.capacity());backup.corridorDigs.reserve(corridorDigs.capacity());backup.generalDigs.reserve(generalDigs.capacity());
    try{
     excavate_phase_rock(a);auto& t=tiles[a];t.material=t.hardness=t.ore=0;
     for(auto uid:burial->recover(uint32_t(a),false))structuralOccupancy[a].insert(uid-1);
     tiles.changed(a);topology_added(a);structural_restart();wake_access_on_edit(a);cancel_unsafe_access();
     auto& d=dwarves[i];d.activity=1;d.mining=std::min(20,d.mining+1);
     if(!materialAvailable[4].count(id)||items[id].tile!=a)throw std::logic_error("impact original clearance");
     return true;
    }catch(...){*this=std::move(backup);throw;}
   }
  }
  return false;
 }
 // During deep-impact access planning, idle non-owners on isolated
 // intermediate ledges yield toward a safe side bank farther from the
 // impact column when one exists. No worker is teleported, no live work
 // is interrupted, and the ordinary carve occupancy test stays strict.
 int strict_deep_idle_face_distance(int at,int source,int target)const{
  if(at<0||source<0||target<0)return -1;
  auto p=pos(at),v=pos(source),t=pos(target);int d=std::abs(p[0]-v[0])+std::abs(p[1]-v[1]);
  if(p[2]<=v[2]||p[2]>=t[2]||d>4||!demolition_face(at)||tiles[at].stairs)return -1;
  int wall=neighbors(at)[4];
  if(!access_barrier_terrain(wall,nullptr,true)||!natural_stair_footing(wall))return -1;
  auto ns=neighbors(wall);for(int k=0;k<4;++k)if(demolition_face(ns[k])&&salvage_open(ns[k]))return d;
  return -1;
 }
 bool strict_deep_idle_yield(size_t i,int at){
  if(!strictRepairClaims||!burial||!burial->size()||
     terrainAccessDig.worker==int(i+1)||secondaryTerrainDig.worker==int(i+1)||demolition_rescue_reserved(uint32_t(i+1)))return false;
  for(auto ct:constructionTargets){
   int id=strict_repair_original(ct.second);if(strict_deep_impact_endpoint(id)<0)continue;
   int source=items[id].tile,rank=strict_deep_idle_face_distance(at,source,ct.second);if(rank<0)continue;
   auto ns=neighbors(at);auto v=pos(source);int chosen=-1,best=rank;
   for(int k=0;k<4;++k){int b=ns[k];if(b<0||!edge(at,b,k)||!salvage_open(b)||!demolition_face(b)||terrain_footprint_reserved(b)||
      construction_owned(b)||structuralStockpiles.count(b)||structuralWorkshops.count(b)||evacuation_hazard(b))continue;
    auto q=pos(b);int d=std::abs(q[0]-v[0])+std::abs(q[1]-v[1]);
    if(d>best){chosen=b;best=d;}
   }
   if(chosen>=0){auto q=pos(chosen);auto& d=dwarves[i];d.x=q[0];d.y=q[1];d.z=q[2];return true;}
  }return false;
 }
 bool strict_descent_idle_blocked(size_t i,int next)const{
  if(!strictRepairClaims||!concurrentTerrainRecovery||next<0)return false;
  auto blocked=[&](const TerrainAccessDig& q){
   if(q.wall<0||q.worker==int(i+1)||!staged_descent(q)||q.kit2!=-1||strict_nonbridge_goal_target(q.kit1,true)<0)return false;
   for(unsigned j=0;j<q.route.size()&&q.route[j]>=0;++j)if(next==q.faces[j])return true;
   return false;
  };
  if(blocked(terrainAccessDig)||blocked(secondaryTerrainDig))return true;
  if(burial&&burial->size()&&terrainAccessDig.worker!=int(i+1)&&secondaryTerrainDig.worker!=int(i+1)){
   const auto& d=dwarves[i];int at=index(d.x,d.y,d.z);
   for(auto ct:constructionTargets){int id=strict_repair_original(ct.second);if(strict_deep_impact_endpoint(id)<0)continue;
    int source=items[id].tile,rank=strict_deep_idle_face_distance(next,source,ct.second);if(rank<0)continue;
    auto p=pos(at),v=pos(source);if(std::abs(p[0]-v[0])+std::abs(p[1]-v[1])>rank)return true;
   }
  }return false;
 }
 void update_dwarf(size_t i){if(burial&&burial->buried(uint32_t(i+1))){if(resilientLogistics)drop_haul(i,3);auto& d=dwarves[i];if(burialSurvival&&d.health){auto loss=fortress::BurialLedger::damage(uint32_t(d.health));d.health-=int(loss);burialStats.health_lost+=loss;
 if(coupledStrength&&d.health){int a=index(d.x,d.y,d.z);if(thermal_damage(a)){int before=d.health;environmental_damage(d,a,true);uint64_t extra=uint64_t(before-d.health);buriedThermalLost+=extra;}}
 if(!d.health)++burialStats.deaths;}return;}auto& d=dwarves[i];auto& task=tasks[i];if(!d.health){release_nutrition(i);drop_haul(i,4);release_build(i);release(i);d.activity=0;return;}
  d.food=clamp(d.food-5-(d.activity==1?3:0));d.drink=clamp(d.drink-8-(d.activity==1?5:0));d.sleep=clamp(d.sleep-3);d.social=clamp(d.social-2);d.work=clamp(d.work-1);
  if(d.food<1000)d.health=clamp(d.health-20);else if(d.drink<500)d.health=clamp(d.health-50);else if(std::min({d.food,d.drink,d.sleep,d.social,d.work})>5000)d.health=clamp(d.health+5);
  if(!d.health){release_nutrition(i);drop_haul(i,4);release_build(i);release(i);d.activity=0;return;}
  int mood=0,stress=0;for(int v:{d.food,d.drink,d.sleep,d.social,d.work}){mood+=v<2000?-10:v<4000?-5:v>8000?2:0;stress+=v<3000?2:0;}d.mood=clamp(d.mood+mood);d.stress=clamp(d.stress+stress-(d.mood>7000?1:0));
  d.stamina=clamp(d.stamina+(d.activity==1?-50:100));d.activity=0;
  if(thermalHazards){int at=index(d.x,d.y,d.z),damage=thermal_damage(at);if(damage||(basaltLogistics&&steam[at])||(sharedThermalEgress&&thermal_exposed(at))){if(coupledHeat){cancel_falling_rescue(i);evacuationRoutes.erase(uint32_t(i+1));for(auto& e:demolitionJobs)if(e.second.worker==i+1)reset_demolition(e.second);}environmental_damage(d,at,true);release_nutrition(i);drop_haul(i,strictRepairClaims&&!d.health?4:1);release_build(i);release(i);if(d.health){int b=thermal_escape(at);evacuation_result(b);if(b>=0){auto p=pos(b);d.x=p[0];d.y=p[1];d.z=p[2];}}return;}}
  if(unrestrictedFluid&&std::as_const(tiles)[index(d.x,d.y,d.z)].water==7){environmental_damage(d,index(d.x,d.y,d.z),false);release_nutrition(i);drop_haul(i,strictRepairClaims&&!d.health?4:1);release_build(i);release(i);if(!d.health)return;int escape=escape_step(index(d.x,d.y,d.z));evacuation_result(escape);if(escape>=0){auto p=pos(escape);d.x=p[0];d.y=p[1];d.z=p[2];}return;}
  if(populatedFluid){int at=index(d.x,d.y,d.z);if(std::as_const(tiles)[at].water>=5){int escape=-1;auto ns=neighbors(at);for(int k=0;k<6;++k){int b=ns[k];if(edge(at,b,k)&&std::as_const(tiles)[b].water<std::as_const(tiles)[at].water&&(escape<0||std::as_const(tiles)[b].water<std::as_const(tiles)[escape].water))escape=b;}if(escape<0)escape=escape_step(at);if(escape>=0){release_nutrition(i);drop_haul(i);release_build(i);release(i);auto p=pos(escape);d.x=p[0];d.y=p[1];d.z=p[2];return;}}}
  if(structuralNutrition&&structural_nourish(i))return;
  if(physicalNutrition&&nourish(i))return;
  if(!physicalNutrition&&!structuralNutrition&&d.drink<3000&&s.drink>0){--s.drink;d.drink=10000;d.activity=3;return;}
  if(!physicalNutrition&&!structuralNutrition&&d.food<3000&&(s.meals>0||s.food>0)){if(s.meals>0)--s.meals;else --s.food;d.food=10000;d.activity=2;return;}
  if(d.sleep<3000||d.stamina<1000){d.sleep=clamp(d.sleep+200);d.activity=4;return;}
  int a=index(d.x,d.y,d.z);
  if(d.social<3000){for(auto& other:dwarves)if(other.id!=d.id&&other.health&&other.z==d.z&&std::abs(other.x-d.x)+std::abs(other.y-d.y)<=1){d.social=clamp(d.social+1000);d.activity=5;return;}}
  if(evacuate_demolition_target(i,a))return;
  if(building[i]>=0){construct(i,a);return;}
  if(hauling[i]>=0){haul(i,a);return;}
  if(task.target>=0&&(!solid(task.target)||!std::as_const(tiles)[task.target].designation))release(i);
  // Stagger idle searches; rank spatial buckets, then inspect at most 16 jobs.
  if(task.target<0&&!available.empty()&&(s.tick+d.id)%5==0&&budget>0){
   auto p=pos(a);std::vector<std::pair<int,int>> buckets;
   for(auto& entry:available){int k=entry.first;int cx=k%tiles.nx,cy=(k/tiles.nx)%tiles.ny,cz=k/(tiles.nx*tiles.ny);buckets.emplace_back(std::abs(cx-p[0]/16)+std::abs(cy-p[1]/16)+std::abs(cz-p[2]/16),k);}
   std::sort(buckets.begin(),buckets.end());int remaining=16;
   // Periodically explore other buckets; otherwise retain nearest-first preference.
   uint64_t attempt=uint64_t(s.tick)/5+d.id;
   if(attempt%4==0&&!buckets.empty())std::rotate(buckets.begin(),buckets.begin()+((attempt/4)%buckets.size()),buckets.end());
   for(auto bucket:buckets){auto it=available.find(bucket.second);auto& jobs=it->second;
    auto cursor=jobs.begin();std::advance(cursor,attempt%jobs.size());size_t count=jobs.size();
    while(count--&&remaining>0&&budget>0){int j=*cursor;if(++cursor==jobs.end())cursor=jobs.begin();--remaining;++work.candidates;
     bool reachable=false;for(int b:neighbors(j)){if(pass(b)&&pos(b)[2]==pos(j)[2]&&connected(a,b)){reachable=true;break;}}
     if(reachable){reserve(i,j);break;}
    }if(task.target>=0||remaining<=0||budget<=0)break;
   }
  }
  if(task.target<0){if(strict_dead_impact_clearance(i,a))return;if(terrain_access_step(i,a))return;if(basalt_clearance_work(i,a))return;if(demolition_work(i,a))return;if(construct(i,a))return;if(haul(i,a))return;if(strict_deep_idle_yield(i,a))return;if(s.tick%5==0){auto ns=neighbors(a);int k=int(random()%4);if(edge(a,ns[k],k)&&!unsafe_heat(ns[k])&&(!hazardEvacuation||!evacuation_hazard(ns[k]))&&!strict_descent_idle_blocked(i,ns[k])){auto p=pos(ns[k]);d.x=p[0];d.y=p[1];d.z=p[2];}}return;}
  auto ns=neighbors(task.target);int step=-1;
  for(int k=0;k<4;++k)if(ns[k]==a){d.activity=1;d.work=clamp(d.work+20);if(!stockpiles.empty()&&!item_room())return;if(++task.progress>=std::as_const(tiles)[task.target].hardness*10){auto& t=tiles[task.target];if(!stockpiles.empty()){create_loose(t.ore==2?5:t.ore?2:1,task.target);}else if(t.ore==2)++s.coal;else if(t.ore)++s.iron_ore;else ++s.stone;t.material=t.hardness=t.ore=t.designation=0;tiles.changed(task.target);designated.erase(task.target);topology_added(task.target);d.mining=std::min(20,d.mining+1);release(i);}return;}
  // Keep a selected work face stable across ticks; choose nearest reachable face initially.
  int goal=routes[i].goal;
  if(goal<0){for(int k=0;k<4;++k){int b=ns[k];if(pass(b)&&connected(a,b)&&(goal<0||distance(a,b)<distance(a,goal)))goal=b;}}
  if(goal>=0){step=next(i,a,goal);if(step==-2)return;}

  if(step>=0){auto p=pos(step);d.x=p[0];d.y=p[1];d.z=p[2];d.activity=1;}else release(i);
 }
 void production(){if(orders.empty())return;auto& o=orders.front();int *a=nullptr,*b=nullptr,*out=nullptr,n=1,duration=0;switch(o.recipe){case 0:a=&s.iron_ore;b=&s.coal;out=&s.iron_bar;duration=100;break;case 1:a=&s.iron_bar;out=&s.pickaxe;n=2;duration=150;break;default:a=&s.raw_meat;out=&s.meals;duration=50;}
  if(o.progress==0){if(*a<n||(b&&*b<1))return;*a-=n;if(b)--*b;}if(++o.progress>=duration){++*out;o.progress=0;--s.pending;if(--o.remaining==0)orders.erase(orders.begin());}}
 void grow(){for(auto& entry:farms){auto& f=entry.second;if(f.item<0||unsafe_heat(entry.first)||(unrestrictedFluid&&std::as_const(tiles)[entry.first].water))continue;if(f.remaining>0)--f.remaining;if(f.remaining||!item_room())continue;try{looseItems.insert(f.item);material_insert(9,f.item);create_loose(8,entry.first);}catch(...){looseItems.erase(f.item);material_erase(9,f.item);throw;}auto& crop=items[f.item];crop.type=9;crop.state=0;if(longHorizon)++harvested;f=Farm{};}}
 // Protected populated mode: preserve the existing traversability invariants.
 void refresh_water_protection(){protectedWater.clear();if(!populatedFluid||unrestrictedFluid)return;
  for(auto& d:dwarves)protectedWater.insert(index(d.x,d.y,d.z));
  for(auto& v:items)if(v.state!=4)protectedWater.insert(v.tile);
  protectedWater.insert(stockpiles.begin(),stockpiles.end());protectedWater.insert(workshops.begin(),workshops.end());
  for(auto& e:builds){protectedWater.insert(e.first);if(e.second.face>=0)protectedWater.insert(e.second.face);}
 }
 int water_capacity(int a)const{if(phaseEnabled)return 7-magma[a]-rock[a];return populatedFluid&&!unrestrictedFluid?(farms.count(a)?0:protectedWater.count(a)?6:7):7;}
 // Availability is derived; flooded loose/stored items retain identity and physical state.
 // Structural loose resources remain authoritative even when excluded from inventory.
 void refresh_structural_items(int a){
  if(!structuralEnabled)return;
  auto it=itemsByTile.find(a);if(it==itemsByTile.end())return;
  for(int i:it->second){const auto& v=items[i];if(v.tile!=a||(v.state!=0&&v.state!=3))continue;
   if(pass(a)){material_insert(v.type,int(i));if(v.state==0)looseItems.insert(int(i));}
   else{material_erase(v.type,int(i));looseItems.erase(int(i));}
  }
 }
 void rebuild_accessible_items(){clearanceIndexValid=false;itemsByTile.clear();for(auto& ids:materialAvailable)ids.clear();invalidate_material_index();looseItems.clear();for(size_t i=0;i<items.size();++i){auto& v=items[i];if(structuralEnabled&&v.state!=4&&v.tile>=0)itemsByTile[v.tile].insert(int(i));if((v.state==0||v.state==3)&&pass(v.tile)){material_insert(v.type,int(i));if(v.state==0)looseItems.insert(int(i));}}}
 void invalidate_water_routes(){if(waterChanged){for(auto& r:routes)if(r.goal>=0)r=Route{};waterChanged=false;
 if(unrestrictedFluid)for(size_t i=0;i<dwarves.size();++i){auto& d=dwarves[i];bool sub=!pass(index(d.x,d.y,d.z));
 if(sub||(nutrition[i]>=0&&!pass(items[nutrition[i]].tile)))release_nutrition(i);
 if(sub||(hauling[i]>=0&&(!pass(items[hauling[i]].tile)||!pass(items[hauling[i]].destination))))drop_haul(i);
 if(building[i]>=0){auto& b=builds.at(building[i]);if(sub||!pass(building[i])||!pass(b.face)||!pass(items[b.item].tile)||(b.second>=0&&!pass(items[b.second].tile))||(b.kind==5&&tiles[building[i]].water))release_build(i);}
 if(sub)release(i);
 }if(structuralEnabled&&unrestrictedFluid&&!floodChangedTiles.empty()){for(int a:floodChangedTiles){invalidate_rescue_topology(a);if(!pass(a)){for(size_t i=0;i<dwarves.size();++i){if(hauling[i]>=0&&held_at(items[hauling[i]].destination,a))drop_haul(i);if(index(dwarves[i].x,dwarves[i].y,dwarves[i].z)==a)cancel_falling_rescue(i);}free_destination_erase(a);}else if(structuralStockpiles.count(a)){bool used=false;for(auto& v:items)if((v.tile==a&&(v.state==3||v.storedInput))||((v.state==1||v.state==2)&&v.destination==a))used=true;if(!used)free_destination_insert(a);}}}if(unrestrictedFluid&&!floodChangedTiles.empty()){
  // Only change membership for items on tiles crossing the depth-seven threshold.
  for(size_t i=0;i<items.size();++i){auto& v=items[i];if((v.state!=0&&v.state!=3)||!floodChangedTiles.count(v.tile))continue;if(pass(v.tile)){material_insert(v.type,int(i));if(v.state==0)looseItems.insert(int(i));}else{material_erase(v.type,int(i));looseItems.erase(int(i));}}
  floodChangedTiles.clear();}}}
 bool boundary_water(int a,int delta){
  if(phaseEnabled){uint32_t q=delta>0?293u:uint32_t(temperature(a));
   if(delta>0){if(heat[a]>maxThermalEnergy-q||energyAdded>UINT64_MAX-q-uint64_t(tiles.size())*ambientEnergy)return false;heat[a]+=q;thermalEnergy+=q;energyAdded+=q;}
   else{if(energyRemoved>UINT64_MAX-q)return false;heat[a]-=q;thermalEnergy-=q;energyRemoved+=q;}}
  water_set(a,tiles[a].water+delta);if(delta>0)++waterAdded;else ++waterRemoved;return true;
 }
 void boundary_flow(){for(auto e:hydraulic){int a=e.first;if(!water_cell(a))continue;int depth=tiles[a].water;
  if(e.second==3){int b=neighbors(a)[5];if(depth>0&&water_cell(b)&&tiles[b].water<water_capacity(b))water_move(a,b,1);continue;}
  if(e.second==1&&depth<water_capacity(a)&&waterAdded<UINT64_MAX)boundary_water(a,1);else if(e.second==-1&&depth>0&&waterRemoved<UINT64_MAX)boundary_water(a,-1);}}
 // Internal kinds: +1 source, -1 drain, 2 closed liquid barrier, 3 lift pump.
 bool hydraulic_extended()const{for(auto e:hydraulic)if(e.second>=2)return true;return false;}
 static int hydraulic_kind(int v){return v==-1?2:v==2?3:v==3?4:1;}
 static int hydraulic_value(int v){return v==2?-1:v==3?2:v==4?3:1;}


 static constexpr uint32_t fluidBudget=4096;
 void water_set(int a,int depth){auto& t=tiles[a];int old=t.water;if(old==depth)return;
  if(depth)wet.insert(a);else wet.erase(a);
  if(populatedFluid)waterChanged=true;
  fluidVolume=uint32_t(int64_t(fluidVolume)+depth-old);t.water=depth;tiles.changed(a);if(phaseEnabled)thermal_touch(a);
  if((old==7)!=(depth==7)){if(unrestrictedFluid)floodChangedTiles.insert(a);dirtyChunks.insert(chunk(a));connectivityDirty=true;}
 }
 bool water_cell(int a)const{if(a<0||tiles[a].material!=0)return false;auto it=hydraulic.find(a);return it==hydraulic.end()||it->second!=2;}
 void water_move(int a,int b,int q){if(phaseEnabled){uint32_t e=uint32_t(temperature(a))*q;if(heat[b]>maxThermalEnergy-e)return;heat[a]-=e;heat[b]+=e;}water_set(b,tiles[b].water+q);water_set(a,tiles[a].water-q);}
 void flow(){fluidProbes=0;if(!fluidEnabled)return;if(wet.empty()&&hydraulic.empty())return;refresh_water_protection();boundary_flow();if(wet.empty()){invalidate_water_routes();return;}
  std::vector<int> batch;batch.reserve(std::min<size_t>(wet.size(),fluidBudget));auto it=wet.upper_bound(fluidCursor);
  for(size_t n=std::min<size_t>(wet.size(),fluidBudget);n--;){if(it==wet.end())it=wet.begin();batch.push_back(*it++);}
  fluidCursor=batch.back();
  for(int a:batch){++fluidProbes;if(!tiles[a].water)continue;auto ns=neighbors(a);int b=ns[4];
   if(water_cell(b)&&(!hydraulic.count(b)||hydraulic.at(b)!=3)){int q=std::min(tiles[a].water,water_capacity(b)-tiles[b].water);if(q>0){water_move(a,b,q);}}
   // Rotate horizontal preference deterministically to avoid permanent directional bias.
   for(int k=0;k<4&&tiles[a].water;++k){b=ns[(k+int((s.tick+uint32_t(a))%4))%4];if(!water_cell(b))continue;
    int q=std::min((tiles[a].water-tiles[b].water)/2,water_capacity(b)-tiles[b].water);if(q>0){water_move(a,b,q);}}
  }
  invalidate_water_routes();
 }
 // Heat capacity is constant for the lattice, plus one per magma unit.
 uint32_t latent(int a)const{return phaseEnabled?800u*steam[a]+400u*magma[a]:0u;}
 uint32_t capacity(int a)const{return 8u+magma[a]+(phaseEnabled?tiles[a].water+steam[a]+rock[a]:0);}
 int temperature(int a)const{return int((heat[a]-latent(a))/capacity(a));}
 int magma_capacity(int a)const{return 7-(phaseEnabled?tiles[a].water+rock[a]:0);}
 bool rock_formation_safe(int a)const{
  if(coupledMagma){
   // Do not replace a service, reserved site, infrastructure or physical item.
   if(structuralStockpiles.count(a)||structuralWorkshops.count(a)||construction_owned(a)||builtKits.count(a)||columnKits.count(a)||surfaceKits.count(a)||tiles[a].designation||pendingInfrastructureRepair.count(a)||demolitionJobs.count(a))return false;
   for(const auto& e:constructionTargets)if(e.second==a)return false;
   for(const auto& e:demolitionJobs)if(e.second.face==a)return false;
  }
  if(!populatedThermal&&!coupledMagma)return true;
  if(stockpiles.count(a)||workshops.count(a)||farms.count(a)||builds.count(a)||hydraulic.count(a))return false;
  for(const auto& d:dwarves)if(index(d.x,d.y,d.z)==a)return false;
  for(const auto& v:items)if(v.state!=4&&(v.tile==a||v.destination==a))return false;
  for(const auto& e:builds)if(e.second.face==a)return false;
  return true;
 }
 void phase_step(int a){if(!phaseEnabled||!water_cell(a))return;int t=temperature(a);if(tiles[a].water&&steam[a]<7&&t>=373&&heat[a]-latent(a)>=800u+373u*capacity(a)&&waterRemoved<UINT64_MAX&&evaporated<UINT64_MAX){++steam[a];++waterRemoved;++evaporated;water_set(a,tiles[a].water-1);}else if(steam[a]&&t<350&&tiles[a].water<water_capacity(a)&&waterAdded<UINT64_MAX&&condensed<UINT64_MAX){--steam[a];++waterAdded;++condensed;water_set(a,tiles[a].water+1);}if(magma[a]&&temperature(a)<900&&magmaRemoved<UINT64_MAX){--magma[a];++rock[a];++rockVolume;--magmaVolume;++magmaRemoved;thermal_touch(a);}if(rock[a]==7&&!steam[a]&&!tiles[a].stairs&&rock_formation_safe(a)){auto& tile=tiles[a];tile.material=1;tile.hardness=8;tile.ore=0;tiles.changed(a);topology_removed(a);if(coupledMagma){structural_restart();wake_access_on_edit(a);cancel_unsafe_access();}}}
 void thermal_touch(int a){if(coupledHeat){bool hot=unsafe_heat(a);if(coupledHot[a]!=hot){coupledHot[a]=uint8_t(hot);coupledHeatChanged=true;}}if(heat[a]!=ambientEnergy||magma[a]||(phaseEnabled&&(tiles[a].water||steam[a]||rock[a])))thermalActive.insert(a);else thermalActive.erase(a);tiles.changed(a);}
 // Sensible heat is carried with falling terrain by an equal-capacity cell swap.
 // The falling solid and the displaced fluid/vapor exchange entire cell contents.
 // A solid source contains no liquid or vapor; no phase can remain inside the landing solid.
 void excavate_phase_rock(int a){
  if(!coupledMagma||!rock[a])return;
  const uint32_t q=uint32_t(temperature(a))*rock[a];
  heat[a]-=q;thermalEnergy-=q;energyRemoved+=q;rockVolume-=rock[a];rock[a]=0;thermal_touch(a);
 }
 void coupled_phase_fall(int a,int b){int depth=tiles[b].water;
  // Detach all pages needed by the narrow swap before committing any phase
  // mass or membership changes. Failure here changes storage identity only.
  for(int v:{a,b}){heat.prepare(v);steam.prepare(v);magma.prepare(v);if(coupledMagma)rock.prepare(v);coupledHot.prepare(v);}
  // Preflight allocating memberships before exchanging phase mass. The enclosing
  // structural impact and topology updates are separate transaction boundaries.
  std::array<std::pair<std::set<int>*,int>,7> inserted{};size_t count=0;
  auto prepare=[&](std::set<int>& set,int key){if(set.insert(key).second)inserted[count++]={&set,key};};
  try{if(depth)prepare(wet,a);prepare(thermalActive,a);prepare(thermalActive,b);
   if(depth==7){if(unrestrictedFluid){prepare(floodChangedTiles,a);prepare(floodChangedTiles,b);}prepare(dirtyChunks,chunk(a));prepare(dirtyChunks,chunk(b));}
  }catch(...){while(count){auto e=inserted[--count];e.first->erase(e.second);}throw;}
  // ChunkGrid dirty and wake vectors are already reserved.
  std::swap(heat[a],heat[b]);std::swap(steam[a],steam[b]);if(coupledMagma){std::swap(magma[a],magma[b]);std::swap(rock[a],rock[b]);}water_set(b,0);water_set(a,depth);thermal_touch(a);thermal_touch(b);}
 void coupled_fall_heat(int a,int b){if(coupledHeat){std::swap(heat[a],heat[b]);thermal_touch(a);thermal_touch(b);}}
 // A heat threshold transition invalidates search certificates, not terrain connectivity.
 // Search progress is conservatively discarded, with no loss of physical resources.
 void reconcile_coupled_heat(){
  if(!coupledHeat)return;
  if(coupledHeatChanged){coupledHeatChanged=false;rescueFrontiers.clear();rescueFailures.clear();accessFrontiers.clear();accessCooldown.clear();evictedAccess.clear();clear_access_certificates();clear_access_route_certificates();
   for(auto& r:routes)if(r.start>=0&&(!r.hierarchical||std::any_of(r.path.begin(),r.path.end(),[&](int a){return unsafe_heat(a);}))) {r=Route{};++env.route_invalidations;}
   for(auto it=evacuationRoutes.begin();it!=evacuationRoutes.end();)if(std::any_of(it->second.begin(),it->second.end(),[&](int a){return unsafe_heat(a);}))it=evacuationRoutes.erase(it);else ++it;
  }
  for(size_t i=0;i<dwarves.size();++i){const auto& d=dwarves[i];int a=index(d.x,d.y,d.z);if(!d.health||(burial&&burial->buried(uint32_t(i+1))))continue;
   if(unsafe_heat(a)||(basaltLogistics&&steam[a])){cancel_falling_rescue(i);release_nutrition(i);drop_haul(i);release_build(i);release(i);routes[i]=Route{};evacuationRoutes.erase(uint32_t(i+1));}
   if(hauling[i]>=0){const auto& v=items[hauling[i]];bool hot=unsafe_item(hauling[i])||unsafe_heat(v.tile)||unsafe_heat(v.destination);auto held=smeltHeld.equal_range(v.destination);for(auto h=held.first;h!=held.second;++h)hot|=unsafe_item(h->second)||unsafe_heat(items[h->second].tile);if(hot)drop_haul(i);}
   if(nutrition[i]>=0&&(unsafe_item(nutrition[i])||unsafe_heat(items[nutrition[i]].tile)))release_nutrition(i);
  }
  for(auto& e:demolitionJobs)if(e.second.worker&&(unsafe_heat(e.first)||demolition_kit_hot(e.second.uid)||unsafe_heat(e.second.face)||unsafe_heat(index(dwarves[e.second.worker-1].x,dwarves[e.second.worker-1].y,dwarves[e.second.worker-1].z)))){demolitionWorked.erase(e.second.worker);reset_demolition(e.second);}
  for(auto it=rescueJobs.jobs().begin();it!=rescueJobs.jobs().end();){auto job=(it++)->second;if(unsafe_heat(int(job.tile))){cancel_rescue_job(job.tile);rescueFrontiers.erase(int(job.tile));}}
  cancel_unsafe_access();
 }
 void magma_move(int a,int b,int q){if(q<=0)return;
  uint32_t energy=phaseEnabled?uint32_t(temperature(a)+400)*q:uint32_t(uint64_t(heat[a])*uint32_t(q)/(8u+magma[a]));
  if(heat[b]>maxThermalEnergy-energy)return;
  heat[a]-=energy;heat[b]+=energy;magma[a]-=uint8_t(q);magma[b]+=uint8_t(q);thermal_touch(a);thermal_touch(b);
 }
 void vapor_move(int a,int b,int q){if(q<=0||!water_cell(b))return;uint32_t e=uint32_t(temperature(a)+800)*q;if(e>maxThermalEnergy||heat[b]>maxThermalEnergy-e)return;heat[a]-=e;heat[b]+=e;steam[a]-=uint8_t(q);steam[b]+=uint8_t(q);thermal_touch(a);thermal_touch(b);}
 static constexpr uint32_t maxItemEnthalpy=maxThermalEnergy/8u;
 bool partial_basalt(int id)const{return basaltRecovery&&items[id].basaltUnits>0&&items[id].basaltUnits<7;}
 bool unsafe_item(int id)const{return coupledItemHeat&&id>=0&&(partial_basalt(id)?uint64_t(items[id].enthalpy)*7u>330u*items[id].basaltUnits:items[id].enthalpy>330);}
 // Only cool fragments enter ordinary exclusive stockpile transport. A loose
 // fragment at a designated hub does not occupy its single stored-item slot.
 int basalt_receiver(int a,int exclude)const{
  auto at=itemsByTile.find(a);if(at==itemsByTile.end())return -1;
  for(int id:at->second)if(id!=exclude&&partial_basalt(id)&&items[id].state==0&&!unsafe_item(id))return id;
  return -1;
 }
 bool local_basalt_merge(size_t i,int a){
  if(!basaltProvenance||!basaltLogistics||basaltTransferTotal==UINT64_MAX||!freeStockpiles.count(a)||a==kitchen||structuralWorkshops.count(a)||
     construction_owned(a)||autonomousClearance.count(a)||!demolition_face(a))return false;
  auto at=itemsByTile.find(a);if(at==itemsByTile.end())return false;
  int receiver=-1,donor=-1;
  for(int id:at->second){const auto& v=items[id];
   if(!partial_basalt(id)||v.state!=0||v.worker||v.destination!=-1||v.storedInput||unsafe_item(id)||!looseItems.count(id))continue;
   if(receiver<0)receiver=id;else{donor=id;break;}
  }
  if(donor<0)return false;
  // Reserve the same exclusive stockpile, pick up on the current cell, and
  // execute the existing mass/energy/retirement implementation.
  auto& d=dwarves[i];auto& v=items[donor];
  trace_reservation(donor,a,1,d.id,a);v.state=1;v.worker=d.id;v.destination=a;looseItems.erase(donor);
  free_destination_erase(a);hauling[i]=donor;log_begin(i,donor);
  trace_reservation(donor,a,2,d.id,a);v.state=2;log_phase(i,2);
  d.activity=6;finish_basalt_haul(i,donor,a);return true;
 }
 int reserve_basalt_haul(size_t i,int a){
  if(looseItems.empty()||freeStockpiles.empty())return -1;
  auto& d=dwarves[i];int origin=int((uint64_t(s.tick)+d.id)%items.size());
  auto it=looseItems.lower_bound(origin);if(it==looseItems.end())it=looseItems.begin();
  int source=-1,dest=-1;bool joining=false;
  for(size_t k=0;k<std::min<size_t>(32,looseItems.size());++k){int id=*it;if(++it==looseItems.end())it=looseItems.begin();auto& v=items[id];
   if(!partial_basalt(id)||v.state!=0||unsafe_item(id)||!demolition_face(v.tile)||!connected(a,v.tile))continue;
   auto di=freeStockpiles.lower_bound(int((uint64_t(s.tick)/5+d.id)%tiles.size()));if(di==freeStockpiles.end())di=freeStockpiles.begin();
   for(size_t j=0;j<std::min<size_t>(32,freeStockpiles.size());++j){int b=*di;if(++di==freeStockpiles.end())di=freeStockpiles.begin();
    if((survivableBridgeRecovery&&autonomousClearance.count(b))||b==v.tile||b==kitchen||structuralWorkshops.count(b)||construction_owned(b)||!demolition_face(b)||!connected(v.tile,b))continue;
    bool merge=basalt_receiver(b,id)>=0;
    if(!merge&&structuralStockpiles.count(v.tile))continue;
    if(source<0||(!joining&&merge)){source=id;dest=b;joining=merge;}if(joining)break;
   }if(joining)break;
  }
  if(source<0)return -1;auto& v=items[source];trace_reservation(source,dest,1,d.id,dest);v.state=1;v.worker=d.id;v.destination=dest;free_destination_erase(dest);looseItems.erase(source);hauling[i]=source;return source;
 }
 void finish_basalt_haul(size_t i,int id,int a){
  auto& donor=items[id];int receiver=basalt_receiver(a,id);unsigned moved=receiver<0?0:std::min<unsigned>(donor.basaltUnits,7-items[receiver].basaltUnits);
  uint32_t q=moved?uint32_t(uint64_t(donor.enthalpy)*moved/donor.basaltUnits):0;bool promote=receiver>=0&&items[receiver].basaltUnits+moved==7;
  // Allocate authoritative index nodes before mass/energy changes. Failed
  // preparation leaves the worker's existing reservation intact for retry.
  bool leftover=moved<donor.basaltUnits;
  bool record=basaltProvenance&&moved;
  if(record&&basaltTransferTotal==UINT64_MAX)return;
  const bool observing=record&&productionTraceWorld==this&&productionTrace;
  if(observing&&productionTrace->size()+1+unsigned(continuousReservationTrace)>8192)throw std::length_error("basalt merge trace capacity");
  BasaltTransfer transfer{};
  if(record)transfer={s.tick,uint32_t(public_id(id)),uint32_t(public_id(receiver)),uint32_t(a),moved,q,donor.basaltUnits,items[receiver].basaltUnits};
  try{if(record&&basaltTransfers.size()<basaltTransferLimit&&basaltTransfers.size()==basaltTransfers.capacity())basaltTransfers.reserve(std::min(basaltTransferLimit,std::max<size_t>(1,basaltTransfers.size()*2)));if(leftover)looseItems.insert(id);if(promote)material_insert(1,receiver,a);free_destination_insert(a);}
  catch(...){if(leftover)looseItems.erase(id);if(promote)material_erase(1,receiver);free_destination_erase(a);if(productionTraceWorld==this)throw;return;}
  if(receiver>=0){auto& v=items[receiver];v.basaltUnits+=uint8_t(moved);v.enthalpy+=q;donor.basaltUnits-=uint8_t(moved);donor.enthalpy-=q;}
  trace_reservation(id,a,leftover?0:4,0,-1);donor.state=leftover?0:4;donor.worker=0;donor.destination=-1;donor.storedInput=false;if(!leftover){extendedCrafting=true;spatial_erase(a,id);}
  if(record)append_basalt_transfer(transfer);
  if(observing)productionTrace->push_back({s.tick,uint32_t(productionTrace->size()),9,0,a,int(transfer[1]),1,1,int(transfer[6]),int(transfer[7]),0,0,int(moved),int(q),int(transfer[2])});
  log_phase(i,3);hauling[i]=-1;
 }
 bool demolition_kit_hot(int uid)const{if(!basaltRecovery)return false;for(size_t i=0;i<items.size();++i)if(public_id(int(i))==uid)return unsafe_item(int(i));return true;}
 bool unsafe_item_source(int id)const{return partial_basalt(id)||unsafe_item(id)||(coupledItemHeat&&unsafe_heat(items[id].tile));}
 std::vector<int> item_heat_sites()const{
  std::vector<int> sites(items.size(),-1);
  for(size_t i=0;i<items.size();++i)if(items[i].state!=4)sites[i]=items[i].tile;
  for(const auto& e:builtKits)if(!e.second.destroyed)sites[e.second.item]=e.first;
  for(const auto& e:columnKits)if(!destroyedColumns.count(e.first))sites[e.second]=e.first;
  for(const auto& e:surfaceKits)if(!destroyedSurfaces.count(e.first))sites[e.second]=e.first;
  return sites;
 }
 uint64_t item_energy()const{uint64_t total=0;for(const auto& v:items)total+=v.enthalpy;return total;}
 bool audit_item_heat()const{if(!coupledItemHeat)return true;if(itemEnergyAdded<itemEnergyRemoved||itemEnergyAdded-itemEnergyRemoved!=item_energy())return false;auto sites=item_heat_sites();for(size_t i=0;i<sites.size();++i){const auto& v=items[i];if(v.enthalpy>maxItemEnthalpy||(sites[i]<0&&v.enthalpy)||sites[i]>=int(tiles.size()))return false;if(unsafe_item(int(i))&&(v.state==1||v.state==2||v.state==9||v.state==13))return false;}return audit_basalt();}
 bool audit_basalt_transfers()const{
  if(!basaltProvenance)return basaltTransfers.empty()&&!basaltTransferTotal;
  if(!basaltLogistics||basaltTransfers.size()!=std::min<uint64_t>(basaltTransferLimit,basaltTransferTotal))return false;
  if(basaltTransferHead>=std::max<size_t>(1,basaltTransfers.size())||(basaltTransfers.size()<basaltTransferLimit&&basaltTransferHead))return false;
  uint32_t previous=0;for(size_t i=0;i<basaltTransfers.size();++i){const auto& e=basalt_transfer_at(i);if(e[0]<previous||e[0]>s.tick||!e[1]||!e[2]||e[1]==e[2]||e[1]>=nextUid||e[2]>=nextUid||e[3]>=tiles.size()||!e[4]||!e[6]||e[6]>=7||!e[7]||e[7]>=7||e[4]!=std::min(e[6],7u-e[7])||uint64_t(e[5])*7>330ull*e[4])return false;previous=e[0];}return true;
 }
 bool audit_basalt()const{if(!audit_basalt_transfers())return false;if(!basaltRecovery)return true;if(magmaRemoved<rockVolume||basaltHarvested>magmaRemoved-rockVolume)return false;uint64_t retained=0;for(size_t i=0;i<items.size();++i){const auto& v=items[i];if(!v.basaltUnits)continue;if(v.type!=1||v.basaltUnits>7)return false;retained+=v.basaltUnits;if(partial_basalt(int(i))&&((v.state!=0&&v.state!=1&&v.state!=2&&v.state!=3)||((v.state==1||v.state==2)&&structuralWorkshops.count(v.destination))||materialAvailable[1].count(int(i))||uint64_t(v.enthalpy)*7>uint64_t(maxItemEnthalpy)*v.basaltUnits))return false;}if(basaltImported()>UINT64_MAX-basaltHarvested)return false;uint64_t available=basaltHarvested+basaltImported();return basaltRecycled<=available&&basaltExported()<=available-basaltRecycled&&retained==available-basaltRecycled-basaltExported();}
 // A fragment has capacity units/7 of a normal raw-stone item. All recovered
 // mass is tagged on a physical UID; incomplete batches cannot enter recipes.
 bool basalt_face(int a)const{return a>=0&&demolition_face(a)&&!construction_owned(a)&&!structuralStockpiles.count(a)&&!demolitionJobs.count(a)&&!rock[a]&&!steam[a]&&!magma[a];}
 bool partial_rock_clearable(int a)const{return basaltRecovery&&a>=0&&pass(a)&&rock[a]>0&&!magma[a]&&!steam[a]&&!tiles[a].water&&!tiles[a].stairs&&!unsafe_heat(a)&&!structuralStockpiles.count(a);}
 bool harvest_basalt(int a,int dest){
  if(!basaltRecovery||a<0||dest<0||size_t(a)>=tiles.size()||size_t(dest)>=tiles.size()||!rock[a]||magma[a]||steam[a]||tiles[a].water)return false;
  unsigned units=rock[a];uint32_t q=uint32_t(temperature(a))*units/7u;
  if(basaltHarvested>UINT64_MAX-units||energyRemoved>UINT64_MAX-q||itemEnergyAdded>UINT64_MAX-q||heat[a]<latent(a)+q)return false;
  int merge=-1;unsigned into=0;auto at=itemsByTile.find(dest);if(at!=itemsByTile.end())for(int id:at->second)if(partial_basalt(id)&&items[id].state==0&&!unsafe_item(id)){merge=id;into=std::min(units,7u-items[id].basaltUnits);break;}
  unsigned rest=units-into;uint32_t part=q*into/units;
  if(rest&&!item_room())return false;
  if(merge>=0&&items[merge].enthalpy+part>maxItemEnthalpy)return false;
  // Preflight the allocating material-index promotion before changing mass/energy.
  if(!thermalActive.count(a))return false;
  bool promote=merge>=0&&items[merge].basaltUnits+into==7&&pass(dest);
  const bool observing=productionTraceWorld==this&&productionTrace;
  if(observing&&productionTrace->size()+unsigned(!!into)+unsigned(!!rest)>8192)throw std::length_error("geological trace capacity");
  const unsigned prior=merge>=0?items[merge].basaltUnits:0;
  int fresh=-1;
  try{if(promote)material_insert(1,merge,dest);if(rest)fresh=create_loose(1,dest,q-part,uint8_t(rest));}
  catch(...){if(promote)material_erase(1,merge);throw;}
  if(merge>=0){auto& v=items[merge];v.basaltUnits+=uint8_t(into);v.enthalpy+=part;itemEnergyAdded+=part;}
  heat[a]-=q;thermalEnergy-=q;energyRemoved+=q;rockVolume-=units;rock[a]=0;basaltHarvested+=units;thermal_touch(a);
  // Kind 11: source tile, receiving UID, prior/new tag mass, exact
  // portion mass and event-time enthalpy, delivery tile. No new ABI fields.
  if(observing){
   auto emit=[&](int id,unsigned before,unsigned added,uint32_t energy){
    productionTrace->push_back({s.tick,uint32_t(productionTrace->size()),11,0,a,public_id(id),before?1:0,1,int(before),int(before+added),0,0,int(added),int(energy),dest});
   };
   if(into)emit(merge,prior,into,part);
   if(rest)emit(fresh,0,rest,q-part);
  }
  return true;
 }
 // Idle workers clear cooled phase obstructions at pending explicit sites.
 // Re-evaluate ownership and heat every tick; no unjournaled command or stale reservation.
 bool basalt_clearance_work(size_t i,int at){
  if(!basaltRecovery||constructionTargets.empty()||!budget)return false;
  auto it=constructionTargets.begin();std::advance(it,(uint64_t(s.tick)+i)%constructionTargets.size());
  for(size_t k=0;k<std::min<size_t>(16,constructionTargets.size());++k){if(it==constructionTargets.end())it=constructionTargets.begin();auto ct=*it++;int a=ct.second;auto job=structuralWorkshops.find(ct.first);
   if(job==structuralWorkshops.end()||!job->second.orders||suppressedReconstruction.count(a)||!partial_rock_clearable(a))continue;
   auto ns=neighbors(a);std::vector<int> faces;for(int d=0;d<4;++d)if(basalt_face(ns[d])&&connected(at,ns[d]))faces.push_back(ns[d]);
   std::stable_sort(faces.begin(),faces.end(),[&](int a,int b){return distance(at,a)<distance(at,b);});
   for(int face:faces){if(face==at){if(harvest_basalt(a,face)){dwarves[i].activity=1;return true;}continue;}
    if(budget<=0)return false;DFRouteStats st{};std::vector<int> path;int rc=safe_route(at,face,uint32_t(std::min(512,budget)),path,st,true);budget-=int(st.operations);work.expansions+=st.operations;
    if(!rc&&path.size()>1){auto p=pos(path[1]);auto& d=dwarves[i];d.x=p[0];d.y=p[1];d.z=p[2];d.activity=1;return true;}}
  }return false;
 }
 void retire_item_heat(int id){if(!coupledItemHeat)return;auto& v=items[id];if(itemEnergyRemoved>UINT64_MAX-v.enthalpy)throw std::overflow_error("item energy removal");itemEnergyRemoved+=v.enthalpy;v.enthalpy=0;}
 void reconcile_item_heat(){if(!coupledItemHeat)return;auto sites=item_heat_sites();for(size_t i=0;i<sites.size();++i)if(sites[i]<0&&items[i].enthalpy)retire_item_heat(int(i));}
 // Unit-capacity items exchange heat with their actual physical site. Both
 // ledgers record equal and opposite boundary flows; no energy is created.
 void item_thermal_step(){if(!coupledItemHeat)return;auto sites=item_heat_sites();
  for(size_t i=0;i<sites.size();++i){int a=sites[i];if(a<0){retire_item_heat(int(i));continue;}auto& v=items[i];int delta=(partial_basalt(int(i))?temperature(a)*int(v.basaltUnits)/7:temperature(a))-int(v.enthalpy);uint32_t q=uint32_t(std::abs(delta))/2u;if(!q)continue;
   if(delta>0){q=std::min({q,heat[a]-latent(a),maxItemEnthalpy-v.enthalpy});if(!q||energyRemoved>UINT64_MAX-q||itemEnergyAdded>UINT64_MAX-q)continue;heat[a]-=q;thermalEnergy-=q;energyRemoved+=q;v.enthalpy+=q;itemEnergyAdded+=q;}
   else{q=std::min({q,v.enthalpy,maxThermalEnergy-heat[a]});if(!q||energyAdded>UINT64_MAX-uint64_t(tiles.size())*ambientEnergy-q||itemEnergyRemoved>UINT64_MAX-q)continue;heat[a]+=q;thermalEnergy+=q;energyAdded+=q;v.enthalpy-=q;itemEnergyRemoved+=q;}
   thermal_touch(a);
  }
 }
 // A recipe product has unit capacity. Preserve its mean input temperature;
 // release surplus sensible energy into the workshop before retiring inputs.
 // Preflight the receiving cell and counters before creating the output.
 bool thermal_product(int type,int a,const std::vector<int>& inputs){
  uint32_t sum=0;for(int id:inputs){if(partial_basalt(id)||unsafe_item(id))return false;sum+=items[id].enthalpy;}uint32_t output=sum/uint32_t(inputs.size()), surplus=sum-output;
  if(surplus>maxThermalEnergy-heat[a]||energyAdded>UINT64_MAX-uint64_t(tiles.size())*ambientEnergy-surplus||itemEnergyRemoved>UINT64_MAX-surplus)return false;
  const bool observing=productionTraceWorld==this&&productionTrace;
  // Reserve all trace space before the native completion; overflow rejects
  // the entire staged tick, never silently changes production semantics.
  if(observing&&productionTrace->size()+1+inputs.size()>8192){coupledTraceOverflow=true;return false;}
  bool inserted=surplus&&thermalActive.insert(a).second;int result;
  try{result=create_loose(type,a,0);}catch(...){if(inserted)thermalActive.erase(a);throw;}
  if(observing){
   auto ws=structuralWorkshops.find(a);int recipe=ws==structuralWorkshops.end()?0:ws->second.recipe;
   // Kind 6: fresh output, secondary_uid=input count; kind 7: exact input,
   // secondary_uid=output UID. after_destination carries event-time enthalpy.
   trace_production(result,6,recipe,a,type,0,0,int(output),int(inputs.size()));
   for(int id:inputs)trace_production(id,7,recipe,a,items[id].type,4,0,int(items[id].enthalpy),public_id(result));
  }
  items[result].enthalpy=output;for(int id:inputs)items[id].enthalpy=0;
  if(surplus){heat[a]+=surplus;thermalEnergy+=surplus;energyAdded+=surplus;itemEnergyRemoved+=surplus;thermal_touch(a);}return true;
 }
 void thermal_step(){thermalProbes=0;if(!thermalEnabled||thermalActive.empty())return;
  std::vector<int> batch;auto count=std::min<size_t>(thermalActive.size(),thermalBudget);batch.reserve(count);auto it=thermalActive.upper_bound(thermalCursor);
  for(size_t k=0;k<count;++k){if(it==thermalActive.end())it=thermalActive.begin();batch.push_back(*it++);}thermalCursor=batch.back();
  for(int a:batch){++thermalProbes;auto ns=neighbors(a);if(magma[a]){
   int b=ns[4];if(water_cell(b))magma_move(a,b,std::min(int(magma[a]),magma_capacity(b)-int(magma[b])));
   for(int k=0;k<4&&magma[a];++k){b=ns[(k+int((s.tick+uint32_t(a))%4))%4];if(water_cell(b))magma_move(a,b,std::min(magma_capacity(b)-int(magma[b]),std::max(0,(int(magma[a])-int(magma[b]))/2)));}
  }
  if(vaporTransport&&steam[a]){int b=ns[5];if(water_cell(b))vapor_move(a,b,std::min(int(steam[a]),7-int(steam[b])));for(int k=0;k<4&&steam[a];++k){b=ns[(k+int((s.tick+uint32_t(a))%4))%4];if(water_cell(b))vapor_move(a,b,std::max(0,(int(steam[a])-int(steam[b]))/2));}}
  // Bidirectional exchange includes ambient neighbours of cold active cells.
  for(int b:ns){if(b<0)continue;int difference=temperature(a)-temperature(b);int hot=difference>0?a:b,cold=difference>0?b:a;
   uint32_t q=uint32_t(std::abs(difference))/(tiles[a].material&&tiles[b].material?2u:4u);
   if(!q||heat[cold]>maxThermalEnergy-q||heat[hot]-latent(hot)<q)continue;
   heat[hot]-=q;heat[cold]+=q;thermal_touch(hot);thermal_touch(cold);
  }phase_step(a);}
 }
 bool structural_compatible(bool populated=false,bool combinedLoad=false) const {
  if((fluidEnabled&&!combinedLoad)||thermalEnabled||(!populated&&!dwarves.empty())||!stockpiles.empty()||!items.empty()||!builds.empty()||!workshops.empty()||!farms.empty()||!orders.empty()||!designated.empty())return false;
  for(size_t i=0;i<tiles.size();++i){const auto& t=tiles[i];if((t.water&&!combinedLoad)||(t.stairs&&(!populated||t.material!=0))||t.designation||t.material<0||t.material>2)return false;}return true;
 }
 std::vector<uint8_t> structural_support() const {
  std::vector<uint8_t> seen(tiles.size());std::vector<int> q;q.reserve(tiles.size());
  auto visit=[&](int a){if(a>=0&&!seen[a]&&solid(a)){seen[a]=1;q.push_back(a);}};
  int plane=c.width*c.height;for(int a=0;a<plane;++a)visit(a);
  for(size_t i=0;i<q.size();++i){for(int b:neighbors(q[i]))visit(b);}return seen;
 }
 void structural_incremental_step(){
  structuralOps=0;const uint32_t n=uint32_t(tiles.size()),plane=uint32_t(c.width*c.height);bool moved=false;const bool wasIdle=structuralStage==0;
  auto visit=[&](int a){if(a>=0&&!structuralMarks[a]&&solid(a)){structuralMarks[a]=1;structuralFrontier.push_back(a);}};
  while(structuralStage&&structuralOps<4096){
   if(structuralStage==1){structuralMarks[structuralCursor++]=0;++structuralOps;if(structuralCursor==n){structuralStage=2;structuralCursor=0;}}
   else if(structuralStage==2){visit(int(structuralCursor++));++structuralOps;if(structuralCursor==plane){structuralStage=3;structuralCursor=0;}}
   else if(structuralStage==3){if(structuralHead==structuralFrontier.size()){structuralFrontier.clear();structuralHead=0;structuralStage=4;structuralCursor=plane;continue;}for(int b:neighbors(structuralFrontier[structuralHead++]))visit(b);++structuralOps;}
   else {if(structuralCursor==n){if(structuralBlocked&&!localizedStructural)structural_restart();else{structuralStage=0;structuralCursor=0;structuralBlocked=false;} break;}int a=int(structuralCursor++),b=a-int(plane);++structuralOps;
    if(!solid(a)||structuralMarks[a]||std::as_const(tiles)[b].material!=0||std::as_const(tiles)[b].stairs||(!destructibleStockpiles&&structuralStockpiles.count(b))||structuralMoves==UINT64_MAX)continue;
    if(structuralEvacuation) structural_evacuate(b);
    if(structural_impact(b)){if(localizedStructural)deferredCollapse.insert(a);else structuralBlocked=true;continue;}
    auto& src=tiles[a];auto& dst=tiles[b];if(coupledHeat&&phaseEnabled){coupled_phase_fall(a,b);}else{if(fluidEnabled&&dst.water)water_move(b,a,dst.water);coupled_fall_heat(a,b);}dst.material=src.material;dst.hardness=src.hardness;dst.ore=src.ore;src.material=src.hardness=src.ore=0;if(burial)for(auto id:burial->recover(uint32_t(a),false))structuralOccupancy[a].insert(id-1);
    tiles.changed(a);tiles.changed(b);topology_removed(b);topology_added(a);++structuralMoves;moved=true;
   }
  }
  if(localizedStructural&&wasIdle&&!structuralStage&&!deferredCollapse.empty()&&!moved&&structuralOps<4096){
   auto it=deferredCollapse.upper_bound(retryAfter);if(it==deferredCollapse.end())it=deferredCollapse.begin();int a=*it,b=a-int(plane);retryAfter=a;++structuralOps;
   if(!solid(a)||structuralMarks[a]||std::as_const(tiles)[b].material!=0||std::as_const(tiles)[b].stairs||(!destructibleStockpiles&&structuralStockpiles.count(b))||structuralMoves==UINT64_MAX){structural_restart();return;}
   if(structuralEvacuation)structural_evacuate(b);
   if(!structural_impact(b)){auto& src=tiles[a];auto& dst=tiles[b];if(coupledHeat&&phaseEnabled){coupled_phase_fall(a,b);}else{if(fluidEnabled&&dst.water)water_move(b,a,dst.water);coupled_fall_heat(a,b);}dst.material=src.material;dst.hardness=src.hardness;dst.ore=src.ore;src.material=src.hardness=src.ore=0;if(burial)for(auto id:burial->recover(uint32_t(a),false))structuralOccupancy[a].insert(id-1);tiles.changed(a);tiles.changed(b);topology_removed(b);topology_added(a);++structuralMoves;moved=true;}
  }
  // Never persist a support classification across a tick that displaced terrain.
  if(moved)structural_restart();
 }
 std::map<int,std::set<size_t>> structuralOccupancy;
 void structural_index(){
  // Build the derived occupancy index before publishing it. A failed node
  // allocation must not discard the previous complete index.
  decltype(structuralOccupancy) next;
  for(size_t i=0;i<dwarves.size();++i){if(burial&&burial->buried(uint32_t(i+1)))continue;const auto& d=dwarves[i];next[index(d.x,d.y,d.z)].insert(i);}
  structuralOccupancy.swap(next);
 }
 void structural_evacuate(int b){
  const int plane=c.width*c.height;
  auto entry=structuralOccupancy.find(b);if(entry==structuralOccupancy.end())return;
  for(auto it=entry->second.begin();it!=entry->second.end();){size_t i=*it++;auto& d=dwarves[i];if(!d.health)continue;
   for(int a:neighbors(b)){if(a<0||a/plane!=b/plane||!walkable(a)||(coupledHeat&&unsafe_heat(a)))continue;
    int above=a+plane;if(above<int(tiles.size())&&solid(above)&&!structuralMarks[above])continue;
    // Reserve the destination occupancy before releasing work or moving the
    // dwarf. In particular, a failed set-node allocation cannot leave the
    // worker at a new coordinate but registered at the old coordinate.
    auto dest=structuralOccupancy.try_emplace(a);bool inserted=false;
    try{
     inserted=dest.first->second.insert(i).second;
     release_nutrition(i);drop_haul(i);release_build(i);release(i);
    }catch(...){if(inserted)dest.first->second.erase(i);if(dest.second&&dest.first->second.empty())structuralOccupancy.erase(dest.first);throw;}
    // release() already reset the route; commit without further allocation.
    auto p=pos(a);d.x=p[0];d.y=p[1];d.z=p[2];entry->second.erase(i);++structuralEscapes;break;
   }
  }
 }
 bool structural_impact(int b){
  if(!populatedStructural)return false;auto entry=structuralOccupancy.find(b);if(entry==structuralOccupancy.end()||entry->second.empty())return false;
  // Prepare the complete replacement burial ledger before applying any impact
  // damage or cooldown. Failure during ledger allocation must not injure a
  // worker without committing the burial. Subsequent task cancellation and
  // phase/topology operations remain separate allocation boundaries.
  auto apply_damage=[&](){for(size_t i:entry->second){auto& d=dwarves[i];if(d.health&&(!impactCooldown||!lastImpact[i]||s.tick-lastImpact[i]>=10)){if(impactCooldown)lastImpact[i]=s.tick;int damage=std::min(d.health,1000);d.health-=damage;impact.health_lost+=damage;++impact.hits;if(!d.health)++impact.deaths;}}};
  if(burial){auto next=*burial;for(size_t i:entry->second){if(!next.bury(uint32_t(i+1),uint32_t(b),true))throw std::runtime_error("burial duplicate");}apply_damage();for(size_t i:entry->second){if(debrisImpact)cancel_falling_rescue(i);release_nutrition(i);drop_haul(i,3);release_build(i);release(i);dwarves[i].activity=0;}*burial=std::move(next);structuralOccupancy.erase(entry);return false;}
  apply_damage();
  ++impact.blocked;return true;
 }
 // One deterministic exposure update per installed kit per tick, sorted by site.
 // Only built masonry is weakened; geological rock retains its existing model.
 void thermal_strength_step(){
  if(!coupledStrength)return;
  std::map<int,int> installed;
  for(auto k:builtKits)if(!k.second.destroyed)installed.emplace(k.first,k.second.item);
  for(auto k:columnKits)if(!destroyedColumns.count(k.first))installed.emplace(k.first,k.second);
  for(auto k:surfaceKits)if(!destroyedSurfaces.count(k.first))installed.emplace(k.first,k.second);
  for(auto k:installed){int a=k.first,id=k.second;
   // An earlier failure may have already released this dependent kit.
   if(items[id].state!=4)continue;
   int t=coupledItemHeat?int(items[id].enthalpy):temperature(a);if(t<=600)continue;
   uint32_t dose=uint32_t(1+(t-600)/20);
   auto& damage=thermalWeakening[id];
   if(dose<thermalStrengthLimit-damage){damage+=dose;continue;}
   // Use the ordinary provenance, topology, reservation and salvage machinery.
   // Reset exposure only after the actual installed kit has been released.
   thermalFailedSite=a;
   try{tiles.changed(a);invalidate_structure_chunk(a);queue_structure_work(a);invalidate_surfaces(a);}
   catch(...){thermalFailedSite=-1;throw;}
   thermalFailedSite=-1;
   if(items[id].state==4)throw std::logic_error("thermal structural failure not reconciled");
   thermalWeakening.erase(id);++thermalFailures;structural_restart();
  }
 }
 // Gameplay-scale thermal degradation, not a calibrated rock failure law.
 // Only plain natural immediate stair footings are eligible. Stable scan of
 // at most 16 pairs; one failure per phase, rollback on allocation failure.
 bool geological_footing_eligible(int a) const {
  return a>=0&&solid(a)&&!tiles[a].ore&&!rock[a]&&!tiles[a].designation&&!builtKits.count(a)&&!columnKits.count(a)&&!surfaceKits.count(a)&&!bridge_column_site(a)&&!bridge_footprint(a)&&!construction_owned(a)&&!structuralStockpiles.count(a)&&!structuralWorkshops.count(a)&&!hydraulic.count(a);
 }
 void geological_strength_step(){
  if(!geologicalDegradation||naturalStairs.empty())return;
  bool exposed=false;for(int lower:naturalStairs){int a=neighbors(lower)[4];if(geological_footing_eligible(a)&&temperature(a)>650){exposed=true;break;}}
  if(!exposed)return;
  auto next=geologicalDamage;int failed=-1;
  for(int lower:naturalStairs){int a=neighbors(lower)[4];if(!geological_footing_eligible(a))continue;int t=temperature(a);if(t<=650)continue;
   uint32_t dose=uint32_t(1+(t-650)/50);auto& damage=next[lower];
   if(dose>=geologicalDamageLimit-damage){if(failed<0)failed=a;damage=geologicalDamageLimit-1;}else damage+=dose;
  }
  if(failed<0){geologicalDamage.swap(next);return;}
  DFWorld backup(*this);
  backup.tiles.changedChunks.reserve(tiles.changedChunks.capacity());backup.tiles.accessChangedChunks.reserve(tiles.accessChangedChunks.capacity());backup.tiles.wakeTiles.reserve(tiles.wakeTiles.capacity());backup.structuralFrontier.reserve(structuralFrontier.capacity());backup.structuralEvents.reserve(structuralEvents.capacity());backup.corridorDigs.reserve(corridorDigs.capacity());backup.generalDigs.reserve(generalDigs.capacity());
  static_assert(std::is_nothrow_move_assignable<DFWorld>::value,"geological rollback must not allocate");
  try{geologicalDamage.swap(next);if(!concurrentDisasterRecovery){terrainAccessDig={};if(concurrentTerrainRecovery)secondaryTerrainDig={};}
   auto& t=tiles[failed];t.material=t.hardness=t.ore=0;
   if(burial)for(auto uid:burial->recover(uint32_t(failed),false))structuralOccupancy[failed].insert(uid-1);
   if(concurrentRescue)cancel_rescue_job(uint32_t(failed));tiles.changed(failed);topology_added(failed);structural_restart();wake_access_on_edit(failed);cancel_unsafe_access();
   if(coupledMagma)reconcile_coupled_heat();
   if(concurrentDisasterRecovery){
    reconcile_interrupted_terrain_workers();
    if(!terrain_access_record_valid_one(terrainAccessDig,pinnedTerrainKit,deferredTerrainKit,terrainGoalMisses,deferredTerrainSearches))terrainAccessDig={};
    if(!terrain_access_record_valid_one(secondaryTerrainDig,secondaryPinnedKit,secondaryDeferredKit,secondaryMisses,secondarySearches))secondaryTerrainDig={};
   }
  }catch(...){*this=std::move(backup);throw;}
 }
 // Protect the entire coupled structural phase, including scheduler state,
 // burial, cancellation, geometry, phase exchange and topology. Idle
 // incremental phases cannot collapse and need no rollback image.
 // Only scan phases proven unable to reach a collapse may bypass the
 // deep rollback image. Preflight frontier growth and build the occupancy
 // index before any authoritative scanner mutation. All other phases retain
 // the original whole-phase rollback boundary.
 bool structural_scan_only() const {
  if(!incrementalStructural||!structuralStage)return false;
  const uint32_t n=uint32_t(tiles.size()),plane=uint32_t(c.width*c.height);
  if(structuralStage==1)return n-structuralCursor>=4096;
  if(structuralStage==2)return plane-structuralCursor>=4096;
  if(structuralStage==3)return structuralFrontier.size()-structuralHead>=4096;
  if(structuralStage!=4)return false;
  const uint32_t end=std::min(n,structuralCursor+4096);
  for(uint32_t a=structuralCursor;a<end;++a){int b=int(a-plane);
   if(solid(int(a))&&!structuralMarks[a]&&!tiles[b].material&&!tiles[b].stairs&&(destructibleStockpiles||!structuralStockpiles.count(b))&&structuralMoves!=UINT64_MAX)return false;
  }
  return true;
 }
 void structural_step(){
  if(!structuralEnabled)return;
  if(!coupledHeat||!phaseEnabled||(incrementalStructural&&!structuralStage&&deferredCollapse.empty())){structural_step_unchecked();return;}
  if(structural_scan_only()){
   // Each of at most 4096 visits adds at most six distinct frontier nodes.
   // Capacity changes are not authoritative and do not affect checkpoint bytes.
   if(structuralStage==2||structuralStage==3){
    size_t extra=structuralStage==2?4096:24576;
    size_t needed=std::min(tiles.size(),structuralFrontier.size()+extra);
    if(needed>structuralFrontier.capacity())structuralFrontier.reserve(needed);
   }
   if(populatedStructural)structural_index();
   structural_incremental_step();return;
  }
  structural_step_with_rollback();
 }
 void structural_step_with_rollback(){
  // Tile payloads are shared until first mutable access to each chunk.
  // Thermal and DSU pages also share payloads; other state retains deep rollback.
  DFWorld backup(*this);
  // Preserve capacity contracts relied upon by allocation-free edit hooks.
  backup.tiles.changedChunks.reserve(tiles.changedChunks.capacity());
  backup.tiles.accessChangedChunks.reserve(tiles.accessChangedChunks.capacity());
  backup.tiles.wakeTiles.reserve(tiles.wakeTiles.capacity());
  backup.structuralFrontier.reserve(structuralFrontier.capacity());
  backup.structuralEvents.reserve(structuralEvents.capacity());
  backup.corridorDigs.reserve(corridorDigs.capacity());
  backup.generalDigs.reserve(generalDigs.capacity());
  static_assert(std::is_nothrow_move_assignable<DFWorld>::value,"rollback must not allocate");
  try{structural_step_unchecked();}catch(...){*this=std::move(backup);throw;}
 }
 void structural_step_unchecked(){
  if(!structuralEnabled)return;
  if(populatedStructural&&(!incrementalStructural||structuralStage||!deferredCollapse.empty()))structural_index();
  if(incrementalStructural){structural_incremental_step();return;}
  auto support=structural_support();int plane=c.width*c.height;uint32_t moves=0;
  for(int a=plane;a<int(tiles.size())&&moves<4096;++a){int b=a-plane;if(!solid(a)||support[a]||tiles[b].material!=0||tiles[b].stairs||(!destructibleStockpiles&&structuralStockpiles.count(b)))continue;
   if(structuralMoves==UINT64_MAX)break;
   if(structural_impact(b))continue;
   auto& src=tiles[a];auto& dst=tiles[b];if(coupledHeat&&phaseEnabled){coupled_phase_fall(a,b);}else{if(fluidEnabled&&dst.water)water_move(b,a,dst.water);coupled_fall_heat(a,b);}dst.material=src.material;dst.hardness=src.hardness;dst.ore=src.ore;src.material=src.hardness=src.ore=0;if(burial)for(auto id:burial->recover(uint32_t(a),false))structuralOccupancy[a].insert(id-1);
   tiles.changed(a);tiles.changed(b);topology_removed(b);topology_added(a);++moves;++structuralMoves;
  }
 }
 // Bounded same-level BFS; recomputed from authoritative terrain each tick.
 // Rescue executes before burial damage: completion on the final living tick is valid.
 static bool rescue_deadline_feasible(int hp,int64_t travel,int64_t excavation){return hp>0 && travel+excavation<=(int64_t(hp)+49)/50;}
 // Failure records are authoritative; topology changes conservatively invalidate all.
 static constexpr size_t rescueFailureLimit=4096;
 bool rescue_failure_live(uint32_t v,uint32_t j,const RescueFailure& f) const {
  if(!v||!j||v==j||v>dwarves.size()||j>dwarves.size()||!burial)return false;
  const auto& d=dwarves[v-1];const auto& r=dwarves[j-1];
  return d.health>0&&r.health>0&&burial->buried(v)&&!burial->buried(j)&&
   index(d.x,d.y,d.z)==int(f.target)&&index(r.x,r.y,r.z)==int(f.origin)&&
   uint32_t(s.tick-f.tick)<(f.reason==1?20u:30u);
 }
 void prune_rescue_failures(){for(auto it=rescueFailures.begin();it!=rescueFailures.end();){if(!rescue_failure_live(it->first.first,it->first.second,it->second))it=rescueFailures.erase(it);else ++it;}}
 bool rescue_candidate_blocked(uint32_t v,uint32_t j){auto it=rescueFailures.find({v,j});if(it==rescueFailures.end())return false;if(rescue_failure_live(v,j,it->second))return true;rescueFailures.erase(it);return false;}
 void record_rescue_failure(uint32_t v,uint32_t j,int target,int origin,uint32_t reason){
  if(!adaptiveRescue)return;
  auto key=std::make_pair(v,j);
  if(rescueFailures.size()>=rescueFailureLimit&&!rescueFailures.count(key))rescueFailures.erase(rescueFailures.begin());
  rescueFailures[key]={uint32_t(target),uint32_t(origin),s.tick,reason};
 }
 void rescue_path_step(uint32_t onlyVictim=0,uint32_t onlyWorker=0,uint32_t limit=4096){
  const int plane=c.width*c.height;
  auto safe=[&](int a){return walkable(a)&&(!coupledHeat||!unsafe_heat(a))&&(a+plane>=int(tiles.size())||!solid(a+plane));};
  std::vector<size_t> victims;
  for(size_t i=0;i<dwarves.size();++i)if(dwarves[i].health&&burial->buried(uint32_t(i+1)))victims.push_back(i);
  std::sort(victims.begin(),victims.end(),[&](size_t a,size_t b){return std::make_pair(dwarves[a].health,a)<std::make_pair(dwarves[b].health,b);});
  // Rank discovery only: retain existing assignments and legacy nonpersistent mode.
  const bool ranked=persistentRescue&&!onlyVictim&&!onlyWorker;
  auto eligible=[&](size_t j,size_t i){const auto& r=dwarves[j];return r.health&&!burial->buried(uint32_t(j+1))&&(persistentRescue||r.z==dwarves[i].z)&&!rescueWorked.count(j)&&(!surfaceNavigation||walkable(index(r.x,r.y,r.z)));};
  auto faces=[&](size_t i){std::vector<std::array<int,3>> fs;const auto& d=dwarves[i];auto ns=neighbors(index(d.x,d.y,d.z));for(int k=0;k<4;++k)if(safe(ns[k]))fs.push_back(pos(ns[k]));return fs;};
  auto distance=[&](size_t j,const auto& fs){const auto& r=dwarves[j];int best=INT_MAX;for(const auto& p:fs){best=std::min(best,std::abs(r.x-p[0])+std::abs(r.y-p[1])+std::abs(r.z-p[2]));}return best;};
  std::vector<size_t> eligibleWorkers;
  if(ranked){
#ifdef DF_RESCUE_PROFILE
   RescueTimer timer{rescueProfile.ranking};++rescueProfile.calls;
#endif
   for(size_t j=0;j<dwarves.size();++j)if(eligible(j,0))eligibleWorkers.push_back(j);
   std::vector<std::pair<std::tuple<bool,int64_t,int,size_t>,size_t>> scores;
   for(size_t i:victims){const auto& d=dwarves[i];int target=index(d.x,d.y,d.z);if(!solid(target)||tiles[target].designation||rescueJobs.jobs().count(uint32_t(target)))continue;auto fs=faces(i);if(fs.empty())continue;int best=INT_MAX;for(size_t j:eligibleWorkers)best=std::min(best,distance(j,fs));if(best==INT_MAX)continue;int64_t margin=victim_survival_ticks(d)-int64_t(best)-2LL*std::max(1,tiles[target].hardness);if(adaptiveRescue&&!victim_deadline_feasible(d,best,2LL*std::max(1,tiles[target].hardness)))continue;scores.push_back({{margin<=0,margin>0?margin:-margin,best,i},i});}
   std::sort(scores.begin(),scores.end());victims.clear();for(const auto& e:scores)victims.push_back(e.second);
  }
  for(size_t i:victims){if(onlyVictim&&i+1!=onlyVictim)continue;const auto& d=dwarves[i];int target=index(d.x,d.y,d.z);if(!solid(target)||tiles[target].designation||(coupledHeat&&unsafe_heat(target)))continue; if(concurrentRescue&&!onlyVictim&&rescueJobs.jobs().count(uint32_t(target)))continue;
   auto ns=neighbors(target);auto face=[&](int a){return safe(a)&&std::find(ns.begin(),ns.begin()+4,a)!=ns.begin()+4;};
   std::vector<size_t> workers; if(rescueVictim==i+1&&rescueWorker)workers.push_back(rescueWorker-1);
   for(size_t j=0;j<dwarves.size();++j)if(workers.empty()||j!=workers.front())workers.push_back(j);
   if(ranked){
#ifdef DF_RESCUE_PROFILE
    RescueTimer timer{rescueProfile.ranking};
#endif
    auto fs=faces(i);std::vector<std::pair<int,size_t>> keys;keys.reserve(eligibleWorkers.size());for(size_t j:eligibleWorkers)keys.emplace_back(distance(j,fs),j);std::sort(keys.begin(),keys.end());workers.clear();for(const auto& key:keys)workers.push_back(key.second);}
   for(size_t j:workers){if(onlyWorker&&j+1!=onlyWorker)continue;if(concurrentRescue&&rescueWorked.count(j))continue;const auto& r=dwarves[j];if(!r.health||burial->buried(uint32_t(j+1))||(!persistentRescue&&r.z!=d.z))continue;
    int start=index(r.x,r.y,r.z), next=-1;if((surfaceNavigation&&!walkable(start))||(coupledHeat&&unsafe_heat(start)))continue;bool adjacent=face(start);
    if(adaptiveRescue&&rescue_candidate_blocked(uint32_t(i+1),uint32_t(j+1)))continue;
    if(adaptiveRescue){
     int64_t dig=2LL*std::max(1,tiles[target].hardness);
     if(adjacent&&onlyVictim&&onlyWorker)dig=std::max<int64_t>(1,dig-rescueProgress);
     auto fs=faces(i);int lower=distance(j,fs);
     if(!victim_deadline_feasible(d,lower,dig)){if(onlyVictim&&onlyWorker)rescueFrontiers.erase(target);continue;}
    }
    if(!adjacent&&persistentRescue){
     auto it=rescueFrontiers.try_emplace(target,start).first;
     auto nb=[&](int a){auto n=neighbors(a);for(int k=4;k<6;++k)if(!edge(a,n[k],k))n[k]=-1;return n;};
     auto state=[&](){
#ifdef DF_RESCUE_PROFILE
      RescueTimer timer{rescueProfile.bfs};
#endif
      return it->second.advance(rescueSearchOps,limit,nb,safe,face);
     }();
     if(state==fortress::RescueFrontier::Status::pending){if(ranked){rescueVictim=uint32_t(i+1);rescueWorker=uint32_t(j+1);rescueProgress=0;}rescueBusy=j;release_nutrition(j);drop_haul(j,2);release_build(j);release(j);dwarves[j].activity=0;return;}
     if(state==fortress::RescueFrontier::Status::unreachable){record_rescue_failure(uint32_t(i+1),uint32_t(j+1),target,start,1);rescueFrontiers.erase(it);continue;}
     const auto& path=[&]() -> const std::vector<int>& {
#ifdef DF_RESCUE_PROFILE
      RescueTimer timer{rescueProfile.route};
#endif
      return it->second.cached_route();
     }();auto at=std::find(path.begin(),path.end(),start);
     if(adaptiveRescue){
      int64_t remaining=at!=path.end()?std::distance(at,path.end())-1:int64_t(path.size());
      if(!victim_deadline_feasible(d,remaining,2LL*std::max(1,tiles[target].hardness))){record_rescue_failure(uint32_t(i+1),uint32_t(j+1),target,start,2);rescueFrontiers.erase(it);continue;}
     }
     if(at!=path.end()){++at;if(at!=path.end())next=*at;}
     else if(start==it->second.start()&&!path.empty())next=path.front();
     if(next<0||!safe(next)){rescueFrontiers.erase(it);rescueBusy=j;return;}
    }else if(!adjacent){std::map<int,int> first;std::queue<int> q;first.emplace(start,start);q.push(start);
     while(!q.empty()&&rescueSearchOps<limit){int a=q.front();q.pop();++rescueSearchOps;if(face(a)){next=first.at(a);break;}auto nb=neighbors(a);for(int k=0;k<4;++k){int b=nb[k];if(safe(b)&&first.emplace(b,a==start?b:first.at(a)).second)q.push(b);}}
     if(next<0){if(onlyVictim&&onlyWorker&&!q.empty()){rescueBusy=j;return;}continue;}
    }
    if(rescueVictim!=i+1||rescueWorker!=j+1||!adjacent)rescueProgress=0;
    rescueVictim=uint32_t(i+1);rescueWorker=uint32_t(j+1);rescueBusy=j;
    release_nutrition(j);drop_haul(j,2);release_build(j);release(j);auto& w=dwarves[j];w.activity=0;
    if(!adjacent){auto p=pos(next);w.x=p[0];w.y=p[1];w.z=p[2];return;}
    if(++rescueProgress<uint32_t(std::max(1,tiles[target].hardness))*2)return;
    if(basaltRecovery&&rock[target]&&!harvest_basalt(target,target)){--rescueProgress;return;}
    excavate_phase_rock(target);auto& t=tiles[target];t.material=t.hardness=t.ore=0;
    for(auto id:burial->recover(uint32_t(target),false))if(dwarves[id-1].health)++rescueRecovered;
    tiles.changed(target);topology_added(target);structural_restart();rescueVictim=rescueWorker=rescueProgress=0;return;
   }
  }
  rescueVictim=rescueWorker=rescueProgress=0;
 }
 // Each existing reservation advances at most once per tick; shared BFS budget.
 void adapt_rescue_capacity(){
  if(!adaptiveRescue)return;
  uint32_t victims=0,workers=0;
  for(size_t i=0;i<dwarves.size();++i)if(dwarves[i].health){if(burial->buried(uint32_t(i+1)))++victims;else ++workers;}
  uint32_t demand=std::max(uint32_t(rescueJobs.size()),std::min(victims,workers));
  uint32_t desired=demand<=8?8:demand<=16?16:demand<=32?32:64;
  if(desired>rescueCapacity){rescueCapacity=desired;rescueQuietTicks=0;}
  else if(desired<rescueCapacity && demand<=rescueCapacity/4){
   if(++rescueQuietTicks>=30){rescueCapacity=std::max(desired,rescueCapacity/2);rescueQuietTicks=0;}
  }else rescueQuietTicks=0;
 }
 void concurrent_rescue_step(){
  prune_rescue_failures();
  adapt_rescue_capacity();
  rescueWorked.clear();
  auto old=rescueJobs; rescueJobs=fortress::RescueReservations{};
  auto run=[&](uint32_t v,uint32_t j,uint32_t progress,uint32_t limit=4096,const fortress::RescueReservation* prior=nullptr){
   rescueVictim=v;rescueWorker=j;rescueProgress=progress;rescueBusy=SIZE_MAX;
   rescue_path_step(v,j,limit);
   if(rescueBusy!=SIZE_MAX)rescueWorked.insert(rescueBusy);
   if(rescueVictim&&rescueWorker){
    auto& d=dwarves[rescueVictim-1];fortress::RescueReservation next{rescueVictim,rescueWorker,uint32_t(index(d.x,d.y,d.z)),rescueProgress};
    if(rescueJobs.reserve(next)){trace_rescue_change(prior,&next);return;}
   }
   if(prior)trace_rescue_change(prior,nullptr,!burial->buried(prior->victim));
  };
  std::vector<fortress::RescueReservation> ordered;for(const auto& e:old.jobs())ordered.push_back(e.second);
  if(!ordered.empty())std::rotate(ordered.begin(),ordered.begin()+s.tick%ordered.size(),ordered.end());
  size_t remaining=ordered.size();
  const uint32_t existingBudget=(rescueCapacity>8&&ordered.size()<rescueCapacity)?3584:4096;
  for(const auto& r:ordered){
   const uint32_t limit=rescueSearchOps+(existingBudget-rescueSearchOps)/uint32_t(remaining--);
   if(r.victim>dwarves.size()||r.worker>dwarves.size()){trace_rescue_change(&r,nullptr);continue;}
   const auto& d=dwarves[r.victim-1];
   if(!d.health||!burial->buried(r.victim)||uint32_t(index(d.x,d.y,d.z))!=r.tile){trace_rescue_change(&r,nullptr,!burial->buried(r.victim));continue;}
   run(r.victim,r.worker,r.progress,limit,&r);
  }
  for(auto it=rescueFrontiers.begin();it!=rescueFrontiers.end();){if(!rescueJobs.jobs().count(uint32_t(it->first)))it=rescueFrontiers.erase(it);else ++it;}
  // Cap new assignments per tick; each successful search consumes one worker.
  for(unsigned k=0;k<rescueCapacity&&rescueJobs.size()<rescueCapacity&&(rescueSearchOps<4096||rescueCapacity>8);++k){
   auto before=rescueWorked.size();run(0,0,0,rescueCapacity>8?std::min(4096u,rescueSearchOps+512):4096u);if(rescueWorked.size()==before)break;
  }
  rescueVictim=rescueWorker=rescueProgress=0;rescueBusy=SIZE_MAX;
 }
 // Conservative first-stage access: remove one unprovenanced wall between
 // a victim and a rescuer. Every remaining solid neighbor must have its own
 // vertical foundation, so removing the wall cannot disconnect the solid graph.
 bool access_barrier_terrain(int a,std::set<int>* deps=nullptr,bool soil=false) const {
  auto note=[&](int q){if(deps&&q>=0)deps->insert(chunk(q));};
  note(a);if(a<0||!solid(a)||!((tiles[a].material==1&&tiles[a].hardness==5)||(soil&&tiles[a].material==2&&tiles[a].hardness==2))||tiles[a].ore||tiles[a].designation||tiles[a].stairs||tiles[a].water)return false;
  auto ns=neighbors(a);note(ns[4]);if(ns[4]<0||!solid(ns[4]))return false;
  note(ns[5]);if(ns[5]>=0&&(solid(ns[5])||tiles[ns[5]].stairs||tiles[ns[5]].water))return false;
  for(int b:ns){note(b);if(b<0||!solid(b))continue;for(int q=b;;q=neighbors(q)[4]){note(q);if(q<0||!solid(q)||destroyedColumns.count(q))return false;if(pos(q)[2]==0)break;}}
  return true;
 }
 void clear_access_certificates() const {accessSafetyCache.clear();accessSafetyDependents.clear();}
 void clear_access_route_certificates() const {accessRouteSafetyCache.clear();accessRouteSafetyDependents.clear();}
 void erase_access_route_certificate(const std::vector<int>& path) const {
  auto it=accessRouteSafetyCache.find(path);if(it==accessRouteSafetyCache.end())return;
  for(int k:it->second.chunks){auto d=accessRouteSafetyDependents.find(k);if(d!=accessRouteSafetyDependents.end()){d->second.erase(path);if(d->second.empty())accessRouteSafetyDependents.erase(d);}}
  accessRouteSafetyCache.erase(it);++accessRouteInvalidations;
 }
 void erase_access_certificate(int a) const {
  auto it=accessSafetyCache.find(a);if(it==accessSafetyCache.end())return;
  for(int k:it->second.chunks){auto d=accessSafetyDependents.find(k);if(d!=accessSafetyDependents.end()){d->second.erase(a);if(d->second.empty())accessSafetyDependents.erase(d);}}
  accessSafetyCache.erase(it);++accessCertificateInvalidations;
 }
 void synchronize_access_certificates() const {
  // Destruction markers are append-only in an active world. Loading creates
  // a cold cache. Their membership can change without a tile edit.
  if(accessSafetyDeadColumns!=destroyedColumns.size()){accessCertificateInvalidations+=accessSafetyCache.size();clear_access_certificates();accessRouteInvalidations+=accessRouteSafetyCache.size();clear_access_route_certificates();accessSafetyDeadColumns=destroyedColumns.size();}
  if(accessSafetyRevision==tiles.mutationRevision)return;
  std::set<int> affected;
  std::set<std::vector<int>> affectedRoutes;
  // Independent dirty queue: the structural worklist may consume its own queue
  // before an emergency safety query. Each chunk is admitted at most once.
  for(int k:tiles.accessChangedChunks){
   ++accessCertificateChunkChecks;++accessRouteChunkChecks;
   auto b=accessSafetyDependents.find(k);if(b!=accessSafetyDependents.end())affected.insert(b->second.begin(),b->second.end());
   auto q=accessRouteSafetyDependents.find(k);if(q!=accessRouteSafetyDependents.end())affectedRoutes.insert(q->second.begin(),q->second.end());
  }
  for(int a:affected)erase_access_certificate(a);
  for(const auto& path:affectedRoutes)erase_access_route_certificate(path);
  tiles.clear_access_changed_chunks();accessSafetyRevision=tiles.mutationRevision;
 }
 bool access_barrier_terrain_cached(int a) const {
  if(!dynamicAccess||a<0)return access_barrier_terrain(a);
  try{
   synchronize_access_certificates();auto it=accessSafetyCache.find(a);if(it!=accessSafetyCache.end()){++accessCertificateHits;return it->second.safe;}
   if(accessSafetyCache.size()>=accessSafetyLimit){accessCertificateInvalidations+=accessSafetyCache.size();clear_access_certificates();}
   AccessSafetyCert cert;cert.safe=access_barrier_terrain(a,&cert.chunks);bool result=cert.safe;
   for(int k:cert.chunks)accessSafetyDependents[k].insert(a);accessSafetyCache.emplace(a,std::move(cert));++accessCertificateBuilds;return result;
  }catch(...){clear_access_certificates();clear_access_route_certificates();accessSafetyRevision=0;return access_barrier_terrain(a);}
 }
 bool access_route_terrain(const std::vector<int>& path,std::set<int>* deps=nullptr) const {
  for(int a:path){if(a<0||size_t(a)>=tiles.size())return false;if(deps)deps->insert(chunk(a));if(solid(a)&&!access_barrier_terrain(a,deps))return false;}return true;
 }
 bool access_route_terrain_cached(const std::vector<int>& path) const {
  if(!fairAccess||path.empty()||path.size()>generalSteps)return access_route_terrain(path);
  try{
   synchronize_access_certificates();auto it=accessRouteSafetyCache.find(path);if(it!=accessRouteSafetyCache.end()){++accessRouteHits;return it->second.safe;}
   if(accessRouteSafetyCache.size()>=accessRouteSafetyLimit){accessRouteInvalidations+=accessRouteSafetyCache.size();clear_access_route_certificates();}
   AccessSafetyCert cert;cert.safe=access_route_terrain(path,&cert.chunks);bool result=cert.safe;
   for(int k:cert.chunks)accessRouteSafetyDependents[k].insert(path);accessRouteSafetyCache.emplace(path,std::move(cert));++accessRouteBuilds;return result;
  }catch(...){clear_access_certificates();clear_access_route_certificates();accessSafetyRevision=0;return access_route_terrain(path);}
 }
 bool access_barrier_safe(int a) const {return access_barrier_terrain_cached(a)&&access_barrier_dynamic_safe(a);}
 bool access_barrier_dynamic_safe(int a,int upperWorker=-1) const {
  if(coupledHeat&&unsafe_heat(a))return false;
  auto ns=neighbors(a);
  if(ns[5]>=0&&(constructed_surface(ns[5])||itemsByTile.count(ns[5])))return false;
  if(builtKits.count(a)||columnKits.count(a)||surfaceKits.count(a)||structuralStockpiles.count(a)||structuralWorkshops.count(a)||itemsByTile.count(a))return false;
  for(auto e:constructionTargets)if(e.second==a||e.second==ns[5])return false;
  for(size_t i=0;i<dwarves.size();++i){const auto& d=dwarves[i];int at=index(d.x,d.y,d.z);if(at==a||(ns[5]>=0&&at==ns[5]&&int(i)!=upperWorker))return false;}
  return true;
 }
 bool access_record_valid(const AccessDig& r) const {
  if(!r.victim||!r.worker||r.victim==r.worker||r.victim>dwarves.size()||r.worker>dwarves.size()||r.tile>=tiles.size())return false;
  const auto& v=dwarves[r.victim-1];const auto& w=dwarves[r.worker-1];
  if(!v.health||!w.health||!burial->buried(r.victim)||burial->buried(r.worker))return false;
  int target=index(v.x,v.y,v.z),origin=index(w.x,w.y,w.z);auto n=neighbors(int(r.tile));
  for(const auto& e:rescueJobs.jobs())if(e.second.worker==r.worker)return false;
  if(rescueJobs.jobs().count(uint32_t(target))||!solid(int(r.tile))||std::find(n.begin(),n.begin()+4,target)==n.begin()+4||std::find(n.begin(),n.begin()+4,origin)==n.begin()+4)return false;
  return true;
 }
 bool access_pair_live(const AccessDig& r) const {
  if(!access_record_valid(r)||rescueWorked.count(r.worker-1))return false;
  const auto& v=dwarves[r.victim-1];const auto& w=dwarves[r.worker-1];int target=index(v.x,v.y,v.z),origin=index(w.x,w.y,w.z);
  int above=neighbors(origin)[5];if(!walkable(origin)||(above>=0&&solid(above)))return false;
  return victim_deadline_feasible(v,1,10-r.progress+2LL*std::max(1,tiles[target].hardness))&&access_barrier_safe(int(r.tile));
 }
 void emergency_access_step(){
  accessSearchOps=0;
  if(!access_pair_live(accessDig))accessDig={};
  if(!accessDig.victim){
   std::vector<size_t> victims;for(size_t i=0;i<dwarves.size();++i)if(dwarves[i].health&&burial->buried(uint32_t(i+1)))victims.push_back(i);
   std::sort(victims.begin(),victims.end(),[&](size_t a,size_t b){return std::make_pair(dwarves[a].health,a)<std::make_pair(dwarves[b].health,b);});
   for(size_t i:victims){int target=index(dwarves[i].x,dwarves[i].y,dwarves[i].z);if(rescueJobs.jobs().count(uint32_t(target)))continue;
    auto ns=neighbors(target);for(int k=0;k<4&&!accessDig.victim;++k){int a=ns[k];if(++accessSearchOps>4096){accessSearchOps=4096;return;}if(!access_barrier_safe(a))continue;
     for(size_t j=0;j<dwarves.size();++j){if(accessSearchOps==4096)return;++accessSearchOps;AccessDig candidate{uint32_t(i+1),uint32_t(j+1),uint32_t(a),0};if(access_pair_live(candidate)){accessDig=candidate;break;}}
    }if(accessDig.victim)break;
   }
  }
  if(!accessDig.victim)return;
  size_t j=accessDig.worker-1;rescueWorked.insert(j);release_nutrition(j);drop_haul(j,2);release_build(j);release(j);dwarves[j].activity=0;
  if(++accessDig.progress<10)return;
  int a=int(accessDig.tile);accessDig={};excavate_phase_rock(a);auto& t=tiles[a];t.material=t.hardness=t.ore=0;tiles.changed(a);topology_added(a);structural_restart();
 }
 // Straight, same-level emergency corridor. Derive every remaining wall
 // from the serialized victim, worker and first-wall geometry, not a cached path.
 unsigned corridor_geometry(const AccessDig& r,std::array<int,corridorWalls>& walls,int approach=-1) const {
  if(!r.victim||!r.worker||r.victim==r.worker||r.victim>dwarves.size()||r.worker>dwarves.size()||r.tile>=tiles.size()||r.progress>=10)return 0;
  const auto& v=dwarves[r.victim-1];const auto& w=dwarves[r.worker-1];
  if(!v.health||!w.health||!burial->buried(r.victim)||burial->buried(r.worker)||v.z!=w.z)return 0;
  auto o=approach>=0?pos(approach):pos(index(w.x,w.y,w.z));if(o[2]!=v.z)return 0;
  int dx=v.x-o[0],dy=v.y-o[1],dist=std::abs(dx)+std::abs(dy);if((dx&&dy)||dist<2||dist>int(corridorWalls)+1)return 0;
  dx=(dx>0)-(dx<0);dy=(dy>0)-(dy<0);
  int target=index(v.x,v.y,v.z);if(!solid(target)||rescueJobs.jobs().count(uint32_t(target)))return 0;
  for(const auto& e:rescueJobs.jobs())if(e.second.worker==r.worker)return 0;
  for(int k=1;k<dist;++k){int a=index(o[0]+dx*k,o[1]+dy*k,o[2]);if(a<0||!solid(a))return 0;walls[k-1]=a;}
  return walls[0]==int(r.tile)?unsigned(dist-1):0;
 }
 bool corridor_conflict(const AccessDig& r,const std::array<int,corridorWalls>& walls,unsigned count) const {
  const auto& v=dwarves[r.victim-1];int target=index(v.x,v.y,v.z);
  for(const auto& e:corridorDigs){if(e.worker==r.worker||e.victim==r.victim)return true;const auto& ev=dwarves[e.victim-1];if(index(ev.x,ev.y,ev.z)==target)return true;
   std::array<int,corridorWalls> other{};unsigned n=corridor_geometry(e,other);for(unsigned i=0;i<count;++i)for(unsigned j=0;j<n;++j)if(walls[i]==other[j])return true;
  }return false;
 }
 bool corridor_pair_live(const AccessDig& r,std::array<int,corridorWalls>& walls,unsigned& count,int approach=-1) const {
  count=corridor_geometry(r,walls,approach);if(!count||rescueWorked.count(r.worker-1)||corridor_conflict(r,walls,count))return false;
  const auto& v=dwarves[r.victim-1];const auto& w=dwarves[r.worker-1];int target=index(v.x,v.y,v.z),origin=approach>=0?approach:index(w.x,w.y,w.z),above=neighbors(origin)[5];
  if(!walkable(origin)||(above>=0&&solid(above)))return false;
  if(!victim_deadline_feasible(v,1,10LL*count-r.progress+2LL*std::max(1,tiles[target].hardness)+(approach>=0?1:0)))return false;
  for(unsigned i=0;i<count;++i)if(!access_barrier_safe(walls[i]))return false;
  return true;
 }
 bool audit_corridor_access() const {
  if(generalAccess)return corridorAccess&&emergencyAccess&&!accessDig.victim&&corridorDigs.empty()&&audit_general_access();
  if(!corridorAccess)return corridorDigs.empty()&&generalDigs.empty();
  if(!emergencyAccess||accessDig.victim||corridorDigs.size()>corridorLimit)return false;
  std::set<uint32_t> workers;std::set<int> targets,barriers;uint32_t last=0;
  for(const auto& r:corridorDigs){std::array<int,corridorWalls> walls{};unsigned count=corridor_geometry(r,walls);if(!count||r.victim<=last||!workers.insert(r.worker).second)return false;last=r.victim;
   size_t j=r.worker-1;if(hauling[j]>=0||building[j]>=0||nutrition[j]>=0||tasks[j].target>=0)return false;
   const auto& v=dwarves[r.victim-1];if(!targets.insert(index(v.x,v.y,v.z)).second)return false;
   for(unsigned i=0;i<count;++i)if(!barriers.insert(walls[i]).second)return false;
  }return true;
 }
 void prune_corridor_access(){if(generalAccess){generalDigs.erase(std::remove_if(generalDigs.begin(),generalDigs.end(),[&](const GeneralDig& r){return !general_geometry(r);}),generalDigs.end());return;}corridorDigs.erase(std::remove_if(corridorDigs.begin(),corridorDigs.end(),[&](const AccessDig& r){std::array<int,corridorWalls> walls{};return !corridor_geometry(r,walls);}),corridorDigs.end());}
 void corridor_access_step(){
  accessSearchOps=0;
  auto previous=corridorDigs;corridorDigs.clear();std::set<int> advancedTargets;
  auto advance=[&](AccessDig r){
   std::array<int,corridorWalls> walls{};unsigned count=0;if(!corridor_pair_live(r,walls,count))return false;
   const auto& v=dwarves[r.victim-1];int target=index(v.x,v.y,v.z);if(advancedTargets.count(target))return false;
   advancedTargets.insert(target);size_t j=r.worker-1;rescueWorked.insert(j);release_nutrition(j);drop_haul(j,2);release_build(j);release(j);dwarves[j].activity=0;
   if(++r.progress<10){corridorDigs.push_back(r);return true;}
   int a=walls[0];excavate_phase_rock(a);auto& t=tiles[a];t.material=t.hardness=t.ore=0;tiles.changed(a);topology_added(a);structural_restart();
   // Intermediate step: enter the newly excavated, still walkable face.
   // The next wall and zero progress persist; revalidate on the next tick.
   if(count>1&&walkable(a)){auto p=pos(a);auto& w=dwarves[j];w.x=p[0];w.y=p[1];w.z=p[2];r.tile=uint32_t(walls[1]);r.progress=0;std::array<int,corridorWalls> remaining{};if(corridor_geometry(r,remaining))corridorDigs.push_back(r);}
   return true;
  };
  auto approach_worker=[&](AccessDig r,int destination){
   const auto& d=dwarves[r.worker-1];int origin=index(d.x,d.y,d.z);auto ns=neighbors(origin);auto it=std::find(ns.begin(),ns.begin()+4,destination);
   if(it==ns.begin()+4||!edge(origin,destination,int(it-ns.begin())))return false;
   std::array<int,corridorWalls> walls{};unsigned count=0;if(!corridor_pair_live(r,walls,count,destination))return false;
   const auto& v=dwarves[r.victim-1];int target=index(v.x,v.y,v.z);if(advancedTargets.count(target))return false;
   advancedTargets.insert(target);size_t j=r.worker-1;rescueWorked.insert(j);release_nutrition(j);drop_haul(j,2);release_build(j);release(j);auto p=pos(destination);auto& w=dwarves[j];w.x=p[0];w.y=p[1];w.z=p[2];w.activity=0;corridorDigs.push_back(r);return true;
  };
  for(auto r:previous)advance(r);
  // Spatial worker grouping avoids rescanning the whole population for every
  // victim/axis/length. Worker IDs are inserted in ascending order.
  if(corridorDigs.size()<corridorLimit){
   std::vector<size_t> victims;std::map<int,std::vector<size_t>> workers;
   for(size_t i=0;i<dwarves.size();++i){const auto& d=dwarves[i];if(!d.health)continue;if(burial->buried(uint32_t(i+1)))victims.push_back(i);else if(!rescueWorked.count(i))workers[index(d.x,d.y,d.z)].push_back(i);}
   std::sort(victims.begin(),victims.end(),[&](size_t a,size_t b){return std::make_pair(dwarves[a].health,a)<std::make_pair(dwarves[b].health,b);});
   const int dx[]={-1,1,0,0},dy[]={0,0,-1,1};
   for(size_t i:victims){if(corridorDigs.size()>=corridorLimit||accessSearchOps>=4096)break;const auto& v=dwarves[i];int target=index(v.x,v.y,v.z);if(advancedTargets.count(target)||rescueJobs.jobs().count(uint32_t(target)))continue;
    bool done=false;for(unsigned length=1;length<=corridorWalls&&!done&&accessSearchOps<4096;++length)for(int k=0;k<4&&!done&&accessSearchOps<4096;++k){++accessSearchOps;
     int origin=index(v.x+dx[k]*int(length+1),v.y+dy[k]*int(length+1),v.z),face=index(v.x+dx[k]*int(length),v.y+dy[k]*int(length),v.z);if(face<0||origin<0||!walkable(origin))continue;
     auto it=workers.find(origin);if(it!=workers.end())for(size_t j:it->second){if(accessSearchOps>=4096)break;++accessSearchOps;if(advance({uint32_t(i+1),uint32_t(j+1),uint32_t(face),0})){done=true;break;}}
     if(!done){auto ns=neighbors(origin);for(int m=0;m<4&&!done&&accessSearchOps<4096;++m){++accessSearchOps;auto near=workers.find(ns[m]);if(near==workers.end())continue;for(size_t j:near->second){if(accessSearchOps>=4096)break;++accessSearchOps;if(approach_worker({uint32_t(i+1),uint32_t(j+1),uint32_t(face),0},origin)){done=true;break;}}}}
    }
   }
  }
  std::sort(corridorDigs.begin(),corridorDigs.end(),[](const AccessDig& a,const AccessDig& b){return a.victim<b.victim;});
 }
 // General same-level approach: persist a bounded, ordered route, not a
 // derived search cache. Geometry and ownership are audited on load; safety
 // is revalidated before every movement or excavation tick.
 bool general_open_safe(int a) const {return a>=0&&walkable(a)&&(!coupledHeat||!unsafe_heat(a))&&(neighbors(a)[5]<0||!solid(neighbors(a)[5]));}
 bool access_vertical_edge(int a,int b) const {
  if(a<0||b<0||!general_open_safe(a)||!general_open_safe(b)||tiles[a].water||tiles[b].water)return false;
  auto ns=neighbors(a);for(int k=4;k<6;++k)if(ns[k]==b&&vertical_edge(a,b,k))return true;return false;
 }
 int access_vertical_reach() const {return stackedAccess?3:int(verticalAccess);}
 // A monotonic prefix visits each tile at most once. Every reachable XY
 // coordinate must satisfy both its horizontal limit and the complete route's
 // Manhattan lower bound (including the final adjacent victim). Multiply by
 // the number of off-victim planes and six neighbor probes per expansion.
 unsigned access_prefix_probe_bound(int start,int target) const {
  auto a=pos(start),b=pos(target);unsigned dz=unsigned(std::abs(a[2]-b[2])),cells=0;
  for(int y=-4;y<=4;++y)for(int x=-4;x<=4;++x){unsigned h=unsigned(std::abs(x)+std::abs(y));if(h>4||index(a[0]+x,a[1]+y,a[2])<0)continue;
   if(h+dz+unsigned(std::abs(a[0]+x-b[0])+std::abs(a[1]+y-b[1]))<=generalSteps+1)++cells;}
  return 6*dz*cells;
 }
 bool access_stair_prefix(int origin,int level,std::vector<int>& path) const {
  if(origin<0||size_t(origin)>=tiles.size())return false;
  auto p=pos(origin);int distance=std::abs(p[2]-level);if(distance>access_vertical_reach())return false;
  int direction=level>p[2]?1:-1;
  for(int i=0;i<distance;++i){int next=index(p[0],p[1],p[2]+direction*(i+1));if(!access_vertical_edge(origin,next))return false;path.push_back(next);origin=next;}
  return true;
 }
 bool stacked_route(const GeneralDig& r) const {return stackedAccess&&dwarves[r.victim-1].z!=dwarves[r.worker-1].z;}
 bool general_geometry(const GeneralDig& r,bool approach=false) const {
  if(!r.victim||!r.worker||r.victim==r.worker||r.victim>dwarves.size()||r.worker>dwarves.size()||r.path.empty()||r.path.size()>generalSteps||r.progress>=10)return false;
  const auto& v=dwarves[r.victim-1];const auto& w=dwarves[r.worker-1];if(!v.health||!w.health||!burial->buried(r.victim)||burial->buried(r.worker)||(v.z!=w.z&&!((stackedAccess||(verticalAccess&&approach))&&std::abs(v.z-w.z)<=access_vertical_reach()&&!r.progress)))return false;
  int target=index(v.x,v.y,v.z),a=index(w.x,w.y,w.z);if(!solid(target)||rescueJobs.jobs().count(uint32_t(target)))return false;
  for(const auto& e:rescueJobs.jobs())if(e.second.worker==r.worker)return false;
  std::set<int> seen{a,target};unsigned walls=0,offLevelMoves=0;
  for(int b:r.path){if(b<0||size_t(b)>=tiles.size()||!seen.insert(b).second)return false;auto ns=neighbors(a);if(std::find(ns.begin(),ns.begin()+4,b)==ns.begin()+4){if(stackedAccess){auto ap=pos(a),bp=pos(b);if((!mixedLevelAccess&&(ap[0]!=w.x||ap[1]!=w.y))||std::abs(bp[2]-v.z)>=std::abs(ap[2]-v.z)||!access_vertical_edge(a,b))return false;}else if(!(verticalAccess&&approach&&a==index(w.x,w.y,w.z)&&pos(b)[2]==v.z&&access_vertical_edge(a,b)))return false;}else if(stackedAccess&&pos(a)[2]!=v.z){if(!mixedLevelAccess||++offLevelMoves>(extendedApproach?4u:2u)||!general_open_safe(a)||!general_open_safe(b)||tiles[a].water||tiles[b].water||!edge(a,b,int(std::find(ns.begin(),ns.begin()+4,b)-ns.begin())))return false;}walls+=solid(b);a=b;}
  auto ns=neighbors(a);return walls<=corridorWalls&&(!r.progress||solid(r.path.front()))&&std::find(ns.begin(),ns.begin()+4,target)!=ns.begin()+4;
 }
 bool general_conflict(const GeneralDig& r) const {
  const auto& v=dwarves[r.victim-1];int target=index(v.x,v.y,v.z);
  for(const auto& e:generalDigs){const auto& ev=dwarves[e.victim-1];if(e.worker==r.worker||e.victim==r.victim||index(ev.x,ev.y,ev.z)==target)return true;for(int a:r.path)if(std::find(e.path.begin(),e.path.end(),a)!=e.path.end())return true;}return false;
 }
 bool general_route_safe(const GeneralDig& r,bool approach=false) const {
  if(!general_geometry(r,approach))return false;
  const auto& v=dwarves[r.victim-1];if(coupledHeat&&unsafe_heat(index(v.x,v.y,v.z)))return false;const auto& w=dwarves[r.worker-1];if(!general_open_safe(index(w.x,w.y,w.z)))return false;
  if(fairAccess&&!access_route_terrain_cached(r.path))return false;
  unsigned walls=0;for(int a:r.path){if(solid(a)){++walls;if(!(fairAccess?access_barrier_dynamic_safe(a):access_barrier_safe(a)))return false;}else if(!general_open_safe(a))return false;}
  return victim_deadline_feasible(v,int64_t(r.path.size())+1,10LL*walls-r.progress+2LL*std::max(1,tiles[index(v.x,v.y,v.z)].hardness));
 }
 bool general_live(const GeneralDig& r) const {return general_route_safe(r,true)&&!rescueWorked.count(r.worker-1)&&!general_conflict(r);}
 // Public terrain commands call this after completing the mutation.
 void cancel_unsafe_access(){if(!immediateAccess)return;generalDigs.erase(std::remove_if(generalDigs.begin(),generalDigs.end(),[&](const GeneralDig& d){return !general_route_safe(d);}),generalDigs.end());}
 bool audit_general_access() const {
  if(!audit_access_frontiers()||!audit_managed_access())return false;if(!generalAccess)return generalDigs.empty()&&!costAwareAccess&&!accessAdmissionCursor;if(generalDigs.size()>corridorLimit||accessAdmissionCursor>dwarves.size()||(!costAwareAccess&&accessAdmissionCursor))return false;
  std::set<uint32_t> workers;std::set<int> targets,path;uint32_t last=0;
  for(const auto& r:generalDigs){if(!general_geometry(r)||r.victim<=last||!workers.insert(r.worker).second)return false;last=r.victim;const auto& v=dwarves[r.victim-1];if(!targets.insert(index(v.x,v.y,v.z)).second)return false;size_t j=r.worker-1;if(hauling[j]>=0||building[j]>=0||nutrition[j]>=0||tasks[j].target>=0)return false;for(int a:r.path)if(!path.insert(a).second)return false;}return true;
 }
 // Radius nine covers all possible eight-step routes and their worker face.
 int access_mask_bit(int target,int a) const {
  auto t=pos(target),p=pos(a);int x=p[0]-t[0],y=p[1]-t[1];
  return p[2]==t[2]&&std::abs(x)+std::abs(y)<=int(generalSteps+1)?(y+9)*19+x+9:-1;
 }
 std::array<uint32_t,accessMaskWords> access_mask(int target) const {
  std::array<uint32_t,accessMaskWords> mask{};auto t=pos(target);
  for(int y=-9;y<=9;++y)for(int x=-9;x<=9;++x){if(std::abs(x)+std::abs(y)>9)continue;int a=index(t[0]+x,t[1]+y,t[2]);int bit=(y+9)*19+x+9;if(a>=0&&solid(a))mask[bit/32]|=uint32_t(1)<<(bit%32);}
  return mask;
 }
 // A same-level radius-nine diamond is contained by this chunk rectangle.
 // A cold restored frontier must compare the actual geometry before reuse.
 std::array<uint32_t,accessMaskWords> current_access_mask(int target,const AccessFrontier& f){
  if(durableAccess&&f.target==target&&f.maskCheckedRevision){
   bool dirty=false;
   if(f.maskCheckedRevision!=tiles.mutationRevision){auto p=pos(target);int cz=p[2]/16;
    for(int y=std::max(0,p[1]-9)/16;y<=std::min(int(c.height)-1,p[1]+9)/16&&!dirty;++y)
     for(int x=std::max(0,p[0]-9)/16;x<=std::min(int(c.width)-1,p[0]+9)/16;++x){++accessMaskChunkChecks;int k=(cz*tiles.ny+y)*tiles.nx+x;if(tiles.lastMutation[k]>f.maskCheckedRevision){dirty=true;break;}}
   }
   if(!dirty){++accessMaskHits;return f.mask;}
  }
  ++accessMaskBuilds;return access_mask(target);
 }
 void index_access_origins(AccessFrontier& f){
  // Each settled node is examined exactly once. A bit mask deduplicates the
  // tile while retaining the first canonical parent route, as in feature 123.
  for(;f.indexedSettled<f.settled.size();++f.indexedSettled){++accessOriginIndexVisits;size_t head=f.settled[f.indexedSettled];const auto& n=f.nodes[head];if(n.depth<2||!n.walls||access_mask_solid(f,n.tile))continue;
   int bit=access_mask_bit(f.target,n.tile);if(bit<0)continue;auto flag=uint32_t(1)<<(bit%32);
   if(indexedPrefixAccess&&(f.indexedOrigins[bit/32]&flag))f.alternateOrigins[n.tile].push_back(static_cast<AccessOrdinal>(head));
   if(f.indexedOrigins[bit/32]&flag)continue;
   f.candidateOrigins.push_back(head);f.indexedOrigins[bit/32]|=flag;
  }
 }
 void compact_exhausted_access(AccessFrontier& f){
  if(!durableAccess||!f.pending.empty()||f.seen.empty())return;
  accessExhaustedSeenReleased+=f.seen.size();f.seen.clear();decltype(f.pending) empty;f.pending.swap(empty);
 }
 bool access_mask_valid(const AccessFrontier& f) const {
  if(f.target<0||size_t(f.target)>=tiles.size()||!(f.mask[180/32]&(uint32_t(1)<<(180%32))))return false;
  auto t=pos(f.target);for(int bit=0;bit<int(accessMaskWords*32);++bit)if(f.mask[bit/32]&(uint32_t(1)<<(bit%32))){int x=bit%19-9,y=bit/19-9;if(bit>=361||std::abs(x)+std::abs(y)>9||index(t[0]+x,t[1]+y,t[2])<0)return false;}return true;
 }
 bool access_mask_solid(const AccessFrontier& f,int a) const {int bit=access_mask_bit(f.target,a);return bit>=0&&(f.mask[bit/32]&(uint32_t(1)<<(bit%32)));}
 void access_frontier_init(AccessFrontier& f,int target,const std::array<uint32_t,accessMaskWords>& mask){f=AccessFrontier{};f.target=target;f.mask=mask;f.nodes.push_back({target,-1,0,0});f.seen.insert(access_mask_bit(target,target),0);f.pending.push({0,0});}
 // Exactly one complete node expansion; immutable geometry makes replay of
 // popped node count a canonical reconstruction of all parents and heap entries.
 void access_frontier_pop(AccessFrontier& f){
  size_t head=f.pending.top().second;f.pending.pop();++f.popped;f.settled.push_back(head);auto n=f.nodes[head];if(n.depth>=generalSteps+1)return;
  auto ns=neighbors(n.tile);for(int k=0;k<4;++k){int a=ns[k];if(a<0||a==f.target)continue;int bit=access_mask_bit(f.target,a);if(bit<0)continue;unsigned walls=n.walls+unsigned(access_mask_solid(f,a));if(walls>corridorWalls||f.seen.count(bit,walls))continue;
   bool repeated=false;for(int j=int(head);j>=0;j=f.nodes[j].parent)if(f.nodes[j].tile==a){repeated=true;break;}if(repeated)continue;
   f.seen.insert(bit,walls);f.nodes.push_back({a,int(head),unsigned(n.depth)+1,walls});f.pending.push({static_cast<uint16_t>(n.depth+1+9*walls),static_cast<AccessOrdinal>(f.nodes.size()-1)});
  }
 }
 bool audit_access_frontiers() const {
  if(!persistentAccess)return accessFrontiers.empty()&&!dynamicAccess&&!fairAccess&&!durableAccess;if(!costAwareAccess||accessFrontiers.size()>dwarves.size()||(fairAccess&&!dynamicAccess)||(durableAccess&&!fairAccess)||(immediateAccess&&!durableAccess))return false;
  for(const auto& e:accessFrontiers){const auto& f=e.second;if(!e.first||e.first>dwarves.size()||!access_mask_valid(f)||!f.popped||f.popped>accessMaxNodes||f.nodes.size()>accessMaxNodes||(f.pending.empty()&&(!durableAccess||f.popped<2))||f.popped+f.pending.size()!=f.nodes.size()||f.settled.size()!=f.popped)return false;if(bool(f.recheckNode)!=bool(f.recheckWorker)||f.recheckNode>f.settled.size()||f.recheckWorker>dwarves.size()||(!fairAccess&&f.recheckNode)||(!durableAccess&&f.durableWorker)||(durableAccess&&f.recheckNode)||f.durableWorker>dwarves.size()||f.durableWorker==e.first)return false;
   if(f.recheckNode){const auto& n=f.nodes[f.settled[f.recheckNode-1]];if(n.depth<2||!n.walls||access_mask_solid(f,n.tile)||f.recheckWorker==e.first)return false;}
   const auto& d=dwarves[e.first-1];if(!d.health||!burial->buried(e.first)||index(d.x,d.y,d.z)!=f.target||rescueJobs.jobs().count(uint32_t(f.target))||std::any_of(generalDigs.begin(),generalDigs.end(),[&](const GeneralDig& g){return g.victim==e.first;}))return false;}return true;
 }
 void prune_access_frontiers(){for(auto it=accessFrontiers.begin();it!=accessFrontiers.end();){auto id=it->first;const auto& d=dwarves[id-1];if(!d.health||!burial->buried(id)||index(d.x,d.y,d.z)!=it->second.target||rescueJobs.jobs().count(uint32_t(it->second.target))||std::any_of(generalDigs.begin(),generalDigs.end(),[&](const GeneralDig& g){return g.victim==id;}))it=accessFrontiers.erase(it);else ++it;}if(managedAccess)prune_evicted_access();if(cooledAccess)prune_access_cooldown();}
 // A canonical geometry route may be unsafe despite having the same solid mask.
 // Search a live, safety-filtered alternative to this particular worker. The
 // caller shares a 256-probe allowance across alternatives for one victim.
 bool access_alternative(uint32_t victim,uint32_t worker,unsigned& allowance,GeneralDig& out,const std::vector<int>* mixedPrefix=nullptr){
  // One root and at most one appended node per budgeted probe. The queue
  // drains without inserting after budget exhaustion, even in complete-prefix mode.
  constexpr unsigned alternativeProbeBudget=4096;
  static_assert(alternativeProbeBudget<=std::numeric_limits<AccessOrdinal>::max(),"alternative ordinal bound");
  static_assert(generalSteps+1+9*corridorWalls<=std::numeric_limits<uint16_t>::max(),"alternative cost bound");
  if(rescueWorked.count(worker-1))return false;
  const auto& v=dwarves[victim-1];const auto& w=dwarves[worker-1];int target=index(v.x,v.y,v.z),origin=index(w.x,w.y,w.z);
  if(!general_open_safe(origin))return false;
  std::vector<int> prefix;if(mixedPrefix)prefix=*mixedPrefix;else if(!access_stair_prefix(origin,v.z,prefix))return false;unsigned vertical=unsigned(prefix.size());if(vertical)origin=prefix.back();
  std::vector<AccessNode> nodes{{target,-1,0,0}};
  std::set<std::tuple<int,unsigned,unsigned>> seen{{target,0,0}};
  std::priority_queue<AccessEntry,std::vector<AccessEntry>,std::greater<AccessEntry>> pending;pending.push({0,0});
  std::map<int,bool> safe;
  while(!pending.empty()&&(completePrefixAccess||(allowance&&accessSearchOps<alternativeProbeBudget))){
   auto head=pending.top().second;pending.pop();auto n=nodes[head];
   if(n.tile==origin&&n.depth>=2&&n.walls&&n.depth+vertical<=generalSteps+1){GeneralDig r{victim,worker,0,{}};r.path=prefix;for(int k=n.parent;k>0;k=nodes[k].parent)r.path.push_back(nodes[k].tile);if(general_live(r)){out=std::move(r);return true;}}
   if(n.depth>=generalSteps+1-unsigned(vertical)||!allowance||accessSearchOps>=alternativeProbeBudget)continue;
   auto ns=neighbors(n.tile);for(int k=0;k<4&&allowance&&accessSearchOps<alternativeProbeBudget;++k){--allowance;++accessSearchOps;++accessAlternativeProbes;int a=ns[k];if(a<0||a==target)continue;
    unsigned walls=n.walls+unsigned(solid(a)),depth=n.depth+1;if(walls>corridorWalls||seen.count({a,walls,depth}))continue;
    auto ap=pos(a),op=pos(origin);if(depth+unsigned(std::abs(ap[0]-op[0])+std::abs(ap[1]-op[1]))>generalSteps+1-unsigned(vertical))continue;
    bool repeated=false;for(int j=int(head);j>=0;j=nodes[j].parent)if(nodes[j].tile==a){repeated=true;break;}if(repeated)continue;
    auto it=safe.find(a);if(it==safe.end()){bool ok=solid(a)?access_barrier_safe(a):general_open_safe(a);for(const auto& e:generalDigs)if(std::find(e.path.begin(),e.path.end(),a)!=e.path.end())ok=false;it=safe.emplace(a,ok).first;++accessSafetyChecks;}else ++accessSafetyHits;
    if(!it->second)continue;seen.insert({a,walls,depth});nodes.push_back({a,int(head),depth,walls});pending.push({static_cast<uint16_t>(depth+9*walls),static_cast<AccessOrdinal>(nodes.size()-1)});
   }
  }return false;
 }
 void general_access_step(){
  accessSearchOps=accessCachedAlternativeChecks=accessCachedAlternativeAdmissions=accessIneligibleSkips=accessSafetyChecks=accessSafetyHits=accessFrontierResumes=accessFrontierRestarts=accessFrontierPops=0;accessRecheckVisits=accessRecheckAttempts=accessRecheckAdmissions=accessAlternativeProbes=accessAlternativeAdmissions=0;auto previous=std::move(generalDigs);generalDigs.clear();std::set<int> advancedTargets;
  auto advance=[&](GeneralDig r){
   if(!general_live(r))return false;const auto& v=dwarves[r.victim-1];int target=index(v.x,v.y,v.z);if(!advancedTargets.insert(target).second)return false;
   size_t j=r.worker-1;rescueWorked.insert(j);release_nutrition(j);drop_haul(j,2);release_build(j);release(j);dwarves[j].activity=0;
   int a=r.path.front();if(solid(a)){if(++r.progress<10){generalDigs.push_back(std::move(r));return true;}excavate_phase_rock(a);auto& t=tiles[a];t.material=t.hardness=t.ore=0;tiles.changed(a);topology_added(a);structural_restart();r.progress=0;}
   // Movement is one actual horizontal step, including the newly opened face.
   if(general_open_safe(a)){auto p=pos(a);auto& w=dwarves[j];if(w.z!=p[2])++accessVerticalAdmissions;w.x=p[0];w.y=p[1];w.z=p[2];r.path.erase(r.path.begin());if(!r.path.empty()&&general_geometry(r))generalDigs.push_back(std::move(r));}return true;
  };
  for(auto& r:previous)advance(std::move(r));
  if(persistentAccess)prune_access_frontiers();
  if(generalDigs.size()<corridorLimit){
   std::vector<size_t> victims;std::map<int,std::vector<size_t>> workers;
   for(size_t i=0;i<dwarves.size();++i){const auto& d=dwarves[i];if(!d.health)continue;if(burial->buried(uint32_t(i+1)))victims.push_back(i);else if(!rescueWorked.count(i))workers[index(d.x,d.y,d.z)].push_back(i);}
   std::sort(victims.begin(),victims.end(),[&](size_t a,size_t b){return std::make_pair(dwarves[a].health,a)<std::make_pair(dwarves[b].health,b);});
   // Rotate after the last attempted victim, not after the last successful
   // admission. A budget-exhausting victim cannot monopolize consecutive ticks.
   if(costAwareAccess&&accessAdmissionCursor){auto it=std::find(victims.begin(),victims.end(),size_t(accessAdmissionCursor-1));if(it!=victims.end())std::rotate(victims.begin(),it+1,victims.end());}
   for(size_t i:victims){if(generalDigs.size()>=corridorLimit||accessSearchOps>=4096)break;const auto& v=dwarves[i];int target=index(v.x,v.y,v.z);if(advancedTargets.count(target)||rescueJobs.jobs().count(uint32_t(target)))continue;
    if(costAwareAccess)accessAdmissionCursor=uint32_t(i+1);
    if(persistentAccess){
     if(!solid(target))continue;uint32_t id=uint32_t(i+1);
     if(access_cooling(id)){++accessCooldownDeferrals;continue;}
     if(managedAccess&&!accessFrontiers.count(id)&&(4096-accessSearchOps<4||!make_access_room(id)))continue;
     auto& f=accessFrontiers[id];auto mask=current_access_mask(target,f);
     if(f.target!=target||f.mask!=mask){
      if(durableAccess&&4096-accessSearchOps<4){if(!f.popped)accessFrontiers.erase(id);continue;}
      uint32_t cursor=durableAccess&&f.target==target?f.durableWorker:0;
      if(managedAccess){auto saved=evictedAccess.find(id);if(saved!=evictedAccess.end()){if(saved->second.first==target)cursor=saved->second.second;evictedAccess.erase(saved);}}
      access_frontier_init(f,target,mask);f.durableWorker=cursor;++accessFrontierRestarts;
     }else ++accessFrontierResumes;
     if(durableAccess)f.maskCheckedRevision=tiles.mutationRevision;
     bool done=false;unsigned alternativeAllowance=256;std::set<size_t> alternativeTried;
     auto try_node=[&](const AccessNode& n,size_t j,const std::vector<int>* mixedPrefix=nullptr){
      GeneralDig r{id,uint32_t(j+1),0,{}};
      if(mixedPrefix)r.path=*mixedPrefix;else if(verticalAccess&&dwarves[j].z!=v.z){const auto& w=dwarves[j];if(!access_stair_prefix(index(w.x,w.y,w.z),v.z,r.path))return false;}
      for(int k=n.parent;k>0;k=f.nodes[k].parent)r.path.push_back(f.nodes[k].tile);
      if(advance(std::move(r)))return true;
      // Retained reverse states can offer a safe different excavation path.
      // Charge each live attempt to the same bounded alternative allowance;
      // never cache dynamic safety, ownership or deadline decisions.
      if(indexedPrefixAccess){auto candidates=f.alternateOrigins.find(n.tile);
       if(candidates!=f.alternateOrigins.end())for(auto head:candidates->second){
        if(!alternativeAllowance||accessSearchOps>=4096)break;
        const auto& node=f.nodes[head];if(&node==&n)continue;
        --alternativeAllowance;++accessSearchOps;++accessCachedAlternativeChecks;
        GeneralDig alt{id,uint32_t(j+1),0,{}};if(mixedPrefix)alt.path=*mixedPrefix;
        for(int k=node.parent;k>0;k=f.nodes[k].parent)alt.path.push_back(f.nodes[k].tile);
        if(advance(std::move(alt))){++accessCachedAlternativeAdmissions;return true;}
       }
      }
      if(dynamicAccess&&alternativeAllowance&&(mixedPrefix||alternativeTried.insert(j).second)){GeneralDig alt;if(access_alternative(id,uint32_t(j+1),alternativeAllowance,alt,mixedPrefix)&&advance(std::move(alt))){++accessAlternativeAdmissions;return true;}}
      return false;
     };
     // Previously expanded candidates can become usable after worker movement
     // or non-solid safety changes. Recheck them in canonical pop order. Only
     // actual worker attempts consume the discovery budget; node visits are
     // separately counted and bounded by accessMaxNodes per victim.
     unsigned durableAttempts=0;
     auto durable_try=[&](const std::vector<std::pair<size_t,size_t>>& candidates,bool recheck){
      auto visit=[&](auto first,auto last){for(auto it=first;it!=last&&!done&&durableAttempts<128&&accessSearchOps<4096;++it){
       size_t j=it->first;
       ++durableAttempts;++accessSearchOps;f.durableWorker=uint32_t(j+1);
       if(recheck)++accessRecheckAttempts;
       if(try_node(f.nodes[it->second],j)){done=true;if(recheck)++accessRecheckAdmissions;}
      }};
      auto split=std::lower_bound(candidates.begin(),candidates.end(),std::make_pair(size_t(f.durableWorker),size_t(0)));visit(split,candidates.end());visit(candidates.begin(),split);
     };
     if(!durableAccess&&fairAccess){
      // A stable lexicographic cursor over (settled ordinal, worker ID) survives
      // changing worker groups. Visit the suffix, then wrap to the old cursor.
      const uint32_t oldNode=f.recheckNode,oldWorker=f.recheckWorker;unsigned attempts=0;
      auto visit=[&](size_t ord,bool suffix,bool prefix){
       if(done||attempts>=128||accessSearchOps>=4096)return;
       ++accessRecheckVisits;const auto& n=f.nodes[f.settled[ord]];
       if(n.depth<2||!n.walls||solid(n.tile))return;auto wi=workers.find(n.tile);if(wi==workers.end())return;
       for(size_t j:wi->second){uint32_t wid=uint32_t(j+1);if(suffix&&wid<=oldWorker)continue;if(prefix&&wid>oldWorker)break;
        if(attempts>=128||accessSearchOps>=4096||done)break;
        ++attempts;++accessSearchOps;++accessRecheckAttempts;f.recheckNode=uint32_t(ord+1);f.recheckWorker=wid;
        if(try_node(n,j)){done=true;++accessRecheckAdmissions;break;}
       }
      };
      size_t start=oldNode?oldNode-1:0;
      for(size_t ord=start;ord<f.settled.size()&&!done&&attempts<128&&accessSearchOps<4096;++ord)visit(ord,oldNode&&ord==start,false);
      if(oldNode)for(size_t ord=0;ord<=start&&!done&&attempts<128&&accessSearchOps<4096;++ord)visit(ord,false,ord==start);
     }else if(!durableAccess&&dynamicAccess){unsigned attempts=0;for(auto head:f.settled){if(done||attempts>=128||accessSearchOps>=4096)break;++accessRecheckVisits;const auto& n=f.nodes[head];if(n.depth<2||!n.walls||solid(n.tile))continue;auto wi=workers.find(n.tile);if(wi==workers.end())continue;
      for(size_t j:wi->second){if(attempts>=128||accessSearchOps>=4096)break;++attempts;++accessSearchOps;++accessRecheckAttempts;if(try_node(n,j)){done=true;++accessRecheckAdmissions;break;}}
     }}
     for(unsigned slice=0;slice<accessSlice&&!done&&!f.pending.empty();++slice){
      auto head=f.pending.top().second;auto n=f.nodes[head];auto wi=workers.find(n.tile);
      bool candidate=n.depth>=2&&n.walls&&!solid(n.tile)&&wi!=workers.end();
      unsigned cost=(n.depth<generalSteps+1?4u:1u)+(candidate&&!fairAccess?unsigned(wi->second.size()):0u);
      if(cost>4096-accessSearchOps)break;accessSearchOps+=cost;
      if(candidate&&!durableAccess){unsigned attempts=0;for(size_t j:wi->second){if(fairAccess){if(attempts>=128||accessSearchOps>=4096)break;++attempts;++accessSearchOps;}if(try_node(n,j)){done=true;break;}}}
      if(!done){access_frontier_pop(f);++accessFrontierPops;}
     }
     if(durableAccess&&mixedLevelAccess){
      index_access_origins(f);compact_exhausted_access(f);
      std::map<int,size_t> origins;
      for(auto head:f.candidateOrigins){++accessRecheckVisits;const auto& node=f.nodes[head];if(!solid(node.tile))origins.emplace(node.tile,head);}
      // Rotate by stable worker ID, including after blocked prefixes.
      std::vector<size_t> eligible;
      if(!origins.empty())for(const auto& group:workers){auto p=pos(group.first);int dz=std::abs(p[2]-v.z);if(dz<=access_vertical_reach()&&std::abs(p[0]-v.x)+std::abs(p[1]-v.y)+dz<=int(generalSteps+1))eligible.insert(eligible.end(),group.second.begin(),group.second.end());}
      std::sort(eligible.begin(),eligible.end());
      auto split=std::lower_bound(eligible.begin(),eligible.end(),size_t(f.durableWorker));
      bool prefixDeferred=false;
      auto visit=[&](auto first,auto last){for(auto it=first;it!=last&&!done&&!prefixDeferred&&durableAttempts<128&&accessSearchOps<4096;++it){
       size_t j=*it;const auto& w=dwarves[j];int start=index(w.x,w.y,w.z);
       // The worker index is a tick-local snapshot; a prior victim may have
       // already recruited this worker. Do not spend a prefix allowance on it.
       if(indexedPrefixAccess&&(rescueWorked.count(j)||!general_open_safe(start)||(w.z!=v.z&&tiles[start].water))){++accessIneligibleSkips;continue;}
       const unsigned prefixLimit=completePrefixAccess&&w.z!=v.z?access_prefix_probe_bound(start,target):extendedApproach?512u:256u;
       // Do not advance the durable cursor past an incomplete global-budget attempt.
       if(extendedApproach&&w.z!=v.z&&4096-accessSearchOps<1+prefixLimit+(completePrefixAccess?alternativeAllowance:256u)){prefixDeferred=true;break;}++durableAttempts;++accessSearchOps;++accessRecheckAttempts;f.durableWorker=uint32_t(j+1);
       if(!general_open_safe(start))continue;
       if(w.z==v.z){auto o=origins.find(start);if(o!=origins.end()&&try_node(f.nodes[o->second],j)){done=true;++accessRecheckAdmissions;}continue;}
       if(tiles[start].water)continue;
       struct PrefixNode{int tile;std::vector<int> path;unsigned horizontal;};
       std::vector<PrefixNode> q{{start,{},0}};std::set<int> seen{start};unsigned probes=0;
       for(size_t h=0;h<q.size()&&!done&&(completePrefixAccess||(probes<prefixLimit&&accessSearchOps<4096));++h){auto node=q[h];auto p=pos(node.tile);
        if(p[2]==v.z){auto o=origins.find(node.tile);if(o!=origins.end()&&node.path.size()+f.nodes[o->second].depth<=generalSteps+1&&try_node(f.nodes[o->second],j,&node.path)){done=true;++accessRecheckAdmissions;}continue;}
        if(extendedApproach&&node.path.size()+unsigned(std::abs(p[2]-v.z))>=generalSteps)continue;
        if(probes>=prefixLimit||accessSearchOps>=4096)continue;
        auto ns=neighbors(node.tile);
        for(int k=0;k<6&&probes<prefixLimit&&accessSearchOps<4096;++k){++probes;++accessSearchOps;int a=ns[k];if(a<0||seen.count(a))continue;
         if(k<4){if(node.horizontal>=(extendedApproach?4u:2u)||!general_open_safe(a)||tiles[a].water||!edge(node.tile,a,k))continue;}
         else if(std::abs(pos(a)[2]-v.z)>=std::abs(p[2]-v.z)||!access_vertical_edge(node.tile,a))continue;
         bool reserved=false;for(const auto& r:generalDigs)if(std::find(r.path.begin(),r.path.end(),a)!=r.path.end()){reserved=true;break;}if(reserved)continue;
         if(extendedApproach){auto ap=pos(a);if(node.path.size()+1+unsigned(std::abs(ap[0]-v.x)+std::abs(ap[1]-v.y)+std::abs(ap[2]-v.z))>generalSteps+1)continue;}
         auto path=node.path;path.push_back(a);seen.insert(a);q.push_back({a,std::move(path),node.horizontal+unsigned(k<4)});
        }
       }
      }};
      visit(split,eligible.end());visit(eligible.begin(),split);
     }else if(durableAccess){
      // Worker identities, unlike pop ordinals, are stable after a geometry reset.
      // Deduplicate by worker and retain the earliest canonical candidate node.
      index_access_origins(f);compact_exhausted_access(f);
      std::vector<std::pair<size_t,size_t>> candidates;
      for(auto head:f.candidateOrigins){++accessRecheckVisits;const auto& n=f.nodes[head];if(solid(n.tile))continue;
       auto add=[&](int a){auto wi=workers.find(a);if(wi!=workers.end())for(size_t j:wi->second)candidates.emplace_back(j,head);};
       add(n.tile);
       if(verticalAccess&&n.depth<=generalSteps){for(int k=4;k<6;++k){int a=n.tile;for(unsigned step=1;step<=unsigned(access_vertical_reach())&&n.depth+step<=generalSteps+1;++step){int b=neighbors(a)[k];if(!access_vertical_edge(b,a))break;add(b);a=b;}}}}
      // Each worker belongs to one tile group; candidateOrigins contains
      // each tile once. Sorting reproduces the old map traversal exactly.
      std::sort(candidates.begin(),candidates.end());
      durable_try(candidates,true);
     }
     if(done||(!durableAccess&&f.pending.empty())||!f.popped)accessFrontiers.erase(id);
     continue;
    }
    struct Node{int tile,parent;unsigned depth,walls;};std::vector<Node> q{{target,-1,0,0}};std::set<std::pair<int,unsigned>> seen{{target,0}};bool done=false;
    // Each open step costs one tick; each wall costs ten, including entry.
    // Queue insertion order is the tie-breaker, independent of heap layout.
    using Entry=std::pair<unsigned,size_t>;std::priority_queue<Entry,std::vector<Entry>,std::greater<Entry>> pending;
    if(costAwareAccess)pending.push({0,0});
    // Terrain, worker positions and reservations cannot change during this
    // individual search until advance succeeds and terminates it. Cache only
    // the discovery predicate, never the authoritative live route validation.
    std::map<int,bool> safety;
    auto safe=[&](int a){if(costAwareAccess){auto it=safety.find(a);if(it!=safety.end()){++accessSafetyHits;return it->second;}}++accessSafetyChecks;bool ok=solid(a)?access_barrier_safe(a):general_open_safe(a);if(costAwareAccess)safety.emplace(a,ok);return ok;};
    for(size_t fifo=0;!done&&accessSearchOps<4096&&(costAwareAccess?!pending.empty():fifo<q.size());){size_t head;if(costAwareAccess){head=pending.top().second;pending.pop();}else head=fifo++;Node n=q[head];
     if(n.depth>=2&&n.walls&&!solid(n.tile)){auto it=workers.find(n.tile);if(it!=workers.end())for(size_t j:it->second){if(accessSearchOps>=4096)break;++accessSearchOps;GeneralDig r{uint32_t(i+1),uint32_t(j+1),0,{}};for(int k=n.parent;k>0;k=q[k].parent)r.path.push_back(q[k].tile);if(advance(std::move(r))){done=true;break;}}}
     if(done||n.depth>=generalSteps+1)continue;auto ns=neighbors(n.tile);for(int k=0;k<4&&accessSearchOps<4096;++k){++accessSearchOps;int a=ns[k];if(a<0||a==target)continue;unsigned walls=n.walls+unsigned(solid(a));if(walls>corridorWalls||seen.count({a,walls}))continue;bool repeated=false;for(int j=int(head);j>=0;j=q[j].parent)if(q[j].tile==a){repeated=true;break;}if(repeated)continue;
      bool reserved=false;for(const auto& e:generalDigs)if(std::find(e.path.begin(),e.path.end(),a)!=e.path.end()){reserved=true;break;}if(reserved)continue;
      if(!safe(a))continue;seen.insert({a,walls});q.push_back({a,int(head),n.depth+1,walls});if(costAwareAccess)pending.push({n.depth+1+9*walls,q.size()-1});
     }
    }
   }
  }
  std::sort(generalDigs.begin(),generalDigs.end(),[](const GeneralDig& a,const GeneralDig& b){return a.victim<b.victim;});
 }
 // One deterministic adjacent-face rescue reservation.
 void rescue_step(){
  rescueBusy=SIZE_MAX;rescueSearchOps=0;if(!rescueEnabled)return;
  if(concurrentRescue){concurrent_rescue_step();if(generalAccess)general_access_step();else if(corridorAccess)corridor_access_step();else if(emergencyAccess)emergency_access_step();return;}
  if(rescuePathfinding){rescue_path_step();return;}
  uint32_t victim=0,worker=0;int target=-1;
  const int plane=c.width*c.height;
  for(size_t i=0;i<dwarves.size();++i){const auto& d=dwarves[i];if(!d.health||!burial->buried(uint32_t(i+1)))continue;
   int a=index(d.x,d.y,d.z);if(!solid(a)||tiles[a].designation||(coupledHeat&&unsafe_heat(a)))continue;
   if(victim&&d.health>=dwarves[victim-1].health)continue;
   for(size_t j=0;j<dwarves.size();++j){const auto& r=dwarves[j];if(!r.health||burial->buried(uint32_t(j+1))||r.z!=d.z||std::abs(r.x-d.x)+std::abs(r.y-d.y)!=1)continue;
    int face=index(r.x,r.y,r.z);if(!walkable(face)||(coupledHeat&&unsafe_heat(face))||(face+plane<int(tiles.size())&&solid(face+plane)))continue;
    victim=uint32_t(i+1);worker=uint32_t(j+1);target=a;break;
   }
  }
  if(!victim){rescueVictim=rescueWorker=rescueProgress=0;return;}
  if(victim!=rescueVictim||worker!=rescueWorker)rescueProgress=0;
  rescueVictim=victim;rescueWorker=worker;rescueBusy=worker-1;
  release_nutrition(rescueBusy);drop_haul(rescueBusy,2);release_build(rescueBusy);release(rescueBusy);dwarves[rescueBusy].activity=0;
  if(++rescueProgress<uint32_t(std::max(1,tiles[target].hardness))*2)return;
  excavate_phase_rock(target);auto& t=tiles[target];t.material=t.hardness=t.ore=0;
  for(auto id:burial->recover(uint32_t(target),false))if(dwarves[id-1].health)++rescueRecovered;
  tiles.changed(target);topology_added(target);structural_restart();rescueVictim=rescueWorker=rescueProgress=0;
 }
 // Fixed reverse topological order of the registered recipes. Validate every
 // dependency before generating orders; unsupported/cyclic registries fail closed.
 static bool industrial_graph_valid(){
  constexpr int order[]={5,6,4,3,1,2};std::array<int,12> rank{};rank.fill(-1);
  for(int i=0;i<6;++i){auto r=structural_recipe(order[i]);if(!r.ticks||r.output<1||r.output>11||rank[r.output]>=0)return false;rank[r.output]=i;}
  for(int i=0;i<6;++i){auto r=structural_recipe(order[i]);for(int t:{r.input,r.second})if(t&&(t<1||t>11|| (rank[t]>=0&&rank[t]<=i)))return false;}return true;
 }
 void industrial_plan(){
  if(!industrialPlanning||!industrial_graph_valid())return;
  std::array<int64_t,12> projected{};
  for(int t=1;t<=11;++t)projected[t]=materialAvailable[t].size();
  // Available indexes omit reservations. Count accessible hauling and held
  // materials once, then debit full outstanding recipe commitments below.
  for(int id:hauling)if(id>=0){const auto& v=items[id];if(pass(v.tile))++projected[v.type];}
  for(auto h:smeltHeld){const auto& v=items[h.second];if(pass(v.tile))++projected[v.type];}
  auto account=[&](StructuralRecipe r,int64_t n){projected[r.output]+=n;projected[r.input]-=n*r.primaryQty;if(r.second)projected[r.second]-=n*r.secondaryQty;};
  for(auto& e:structuralWorkshops)account(structural_recipe(e.second.recipe),e.second.orders-(industrialReconciliation?e.second.automatic-uint32_t(e.second.activeAuto):0));
  if(kitchen>=0)account(structural_recipe(1),kitchenOrders);
  // At most 6*workshop_limit() workshop probes and 64 new orders per planning interval.
  uint32_t remaining=64;
  if(industrialReconciliation){
   // Reconcile only unstarted automatic orders. Manual and active orders are fixed.
   for(int recipe:{5,6,4,3,1,2}){
    auto r=structural_recipe(recipe);int64_t deficit=std::max<int64_t>(0,int64_t(industrialTargets[r.output])-projected[r.output]);
    struct Candidate{StructuralWorkshop* job;int tile;uint32_t base,old,desired;bool accessible;};
    std::vector<Candidate> candidates;uint32_t oldTotal=0;
    for(auto& e:structuralWorkshops)if(e.second.recipe==recipe){auto& j=e.second;uint32_t pending=j.automatic-uint32_t(j.activeAuto);candidates.push_back({&j,e.first,j.orders-pending,pending,0,pass(e.first)});oldTotal+=pending;}
    uint32_t capacity=0;for(auto& c:candidates)if(c.accessible)capacity+=10000-c.base;
    uint32_t wanted=uint32_t(std::min<int64_t>({deficit,capacity,int64_t(oldTotal)+remaining}));
    // Water-fill by total queue length; ties follow deterministic tile order.
    uint32_t lo=0,hi=10000;while(lo<hi){uint32_t mid=(lo+hi+1)/2,sum=0;for(auto& c:candidates)if(c.accessible&&mid>c.base)sum+=mid-c.base;if(sum<=wanted)lo=mid;else hi=mid-1;}
    uint32_t assigned=0;for(auto& c:candidates)if(c.accessible&&lo>c.base){c.desired=lo-c.base;assigned+=c.desired;}
    for(auto& c:candidates)if(assigned<wanted&&c.accessible&&c.base<=lo&&c.base+c.desired<10000){++c.desired;++assigned;}
    for(auto& c:candidates){uint32_t keep=std::min(c.old,c.desired);uint32_t add=std::min(remaining,c.desired-keep);remaining-=add;uint32_t pending=keep+add;if(bool(c.job->orders)!=bool(c.base+pending))pending_membership_changed(c.tile);c.job->orders=c.base+pending;c.job->automatic=uint32_t(c.job->activeAuto)+pending;account(r,pending);}
   }
   return;
  }
  for(int recipe:{5,6,4,3,1,2}){auto r=structural_recipe(recipe);int64_t deficit=int64_t(industrialTargets[r.output])-projected[r.output];
   for(auto& e:structuralWorkshops){if(deficit<=0||!remaining)break;if(e.second.recipe!=recipe||!pass(e.first))continue;
    uint32_t n=uint32_t(std::min<int64_t>({deficit,remaining,10000-e.second.orders}));if(n&&!e.second.orders)pending_membership_changed(e.first);e.second.orders+=n;account(r,n);remaining-=n;deficit-=n;
   }
  }
 }
 // Reassign only explicit pending construction staging. Clearance hauls use
 // ordinary stockpiles and remain independent of staging ownership.
 // Reopen completed physical stairs (and opt-in explicit walls) with destroyed kit records.
 // The existing construction transaction owns material acquisition, clearance and completion.
 int reconstruction_stage(int target)const{
  for(const auto& e:constructionTargets)if(e.second==target){auto ws=structuralWorkshops.find(e.first);if(ws==structuralWorkshops.end())continue;int r=ws->second.recipe;
   if(r>=7&&r<=10&&builtKits.count(target))return e.first;
   if(generalReconstruction&&r>=11&&r<=14&&(pendingInfrastructureRepair.count(target)||(r==14?columnKits.count(target):surfaceKits.count(target))))return e.first;}
  return -1;
 }
 bool audit_pending_infrastructure()const{
  if(!generalReconstruction)return pendingInfrastructureRepair.empty();
  if(!reconstructionPolicy||pendingInfrastructureRepair.size()>constructionTargets.size())return false;
  for(auto e:pendingInfrastructureRepair){int stage=reconstruction_stage(e.first);if(stage<0||e.second<0||e.second>=int(items.size())||items[e.second].type!=4||suppressedReconstruction.count(e.first)||columnKits.count(e.first)||surfaceKits.count(e.first)||destroyedColumns.count(e.first)||destroyedSurfaces.count(e.first)||builtKits.count(e.first))return false;
   auto& job=structuralWorkshops.at(stage);if(job.recipe<11||job.recipe>14||job.orders!=1)return false;}
  return true;
 }
 // Move destroyed completed provenance to the pending ledger. The inner legacy
 // format then represents a pending construction without pretending it is complete.
 bool begin_infrastructure_repair(int target,int recipe){
  if(!generalReconstruction||recipe<11||recipe>14)return false;
  auto& kits=recipe==14?columnKits:surfaceKits;auto& dead=recipe==14?destroyedColumns:destroyedSurfaces;
  auto k=kits.find(target);if(k==kits.end()||!dead.count(target))return false;
  if(hardenedDeckRecovery&&pendingInfrastructureRepair.count(target))return false;
  pendingInfrastructureRepair.emplace(target,k->second);kits.erase(k);dead.erase(target);return true;
 }
 // Only reconstruction of an existing physical record can be cancelled. Preserve the
 // designation, staging ownership and salvage record, but release active kit hauling.
 void suppress_reconstruction(int target,int stage){
  suppressedReconstruction.insert(target);
  // Suppression is an authoritative edit, not a later scheduler hint.
  // Retain material provenance but immediately retire its access objective
  // within the same rollback boundary, including an unpinned connector.
  if(strictRepairClaims)reconcile_terrain_goal();
  auto& job=structuralWorkshops.at(stage);
  if(!job.orders)return;
  for(size_t i=0;i<hauling.size();++i)if(hauling[i]>=0&&items[hauling[i]].destination==stage)drop_haul(i);
  job.orders=0;job.progress=0;job.automatic=0;job.activeAuto=false;
  auto pending=pendingInfrastructureRepair.find(target);if(pending!=pendingInfrastructureRepair.end()){
   auto& kits=job.recipe==14?columnKits:surfaceKits;auto& dead=job.recipe==14?destroyedColumns:destroyedSurfaces;
   kits.emplace(target,pending->second);dead.insert(target);pendingInfrastructureRepair.erase(pending);
  }
  pending_membership_changed(stage);update_pending_free(stage,false);
 }
 // A deck stage is a physical bank or an intact supported deck, not merely
 // an existing workshop designation on an air tile.
 bool deck_stage_reachable(int target,int stage){
  auto span=bridge_span(target);if(span.first<0||!bridge_stage(target,stage)||!walkable(stage)||!salvage_open(stage)||tiles[stage].stairs)return false;
  if(stage==span.first||stage==span.second){if(!bridge_bank(stage))return false;}
  else if(!bridge_deck_stage(target,stage)||!bridge_segment_supported(stage))return false;
  for(const auto& d:dwarves){if(!d.health||(burial&&burial->buried(d.id)))continue;int a=index(d.x,d.y,d.z);if(!connected(a,stage))continue;std::vector<int> path;DFRouteStats st{};if(!safe_route(a,stage,4096,path,st,true))return true;}
  return false;
 }
 bool deck_repair_frontier_ready(int target,int stage){
  if(!destroyedSurfaces.count(target)||!surfaceKits.count(target)||!freeStockpiles.count(stage)||!deck_stage_reachable(target,stage))return false;
  int id=surfaceKits.at(target);if(!materialAvailable[4].count(id)||unsafe_item_source(id))return false;
  const auto& v=items[id];if((v.state!=0&&v.state!=3)||v.worker)return false;
  for(const auto& d:dwarves){if(!d.health||(burial&&burial->buried(d.id)))continue;int a=index(d.x,d.y,d.z);if(!connected(a,v.tile)||!connected(v.tile,stage))continue;std::vector<int> path;DFRouteStats first{},second{};if(!safe_route(a,v.tile,4096,path,first,true)&&!safe_route(v.tile,stage,4096,path,second,true))return true;}
  return false;
 }
 // A reachable stage alone does not imply that its original repair can progress.
 bool pending_deck_progress_possible(int target,int stage){
  if(!deck_stage_reachable(target,stage)||!construction_terrain_clear(stage))return false;
  auto claim=pendingInfrastructureRepair.find(target);
  if(claim==pendingInfrastructureRepair.end())return true;
  int id=claim->second;const auto& v=items[id];
  if((v.state==1||v.state==2)&&v.destination==stage&&v.worker>0&&v.worker<=int(dwarves.size())&&dwarves[v.worker-1].health)return true;
  if(v.state==3&&v.tile==stage)return true;
  if(!freeStockpiles.count(stage)||!materialAvailable[4].count(id)||unsafe_item_source(id)||v.worker||(v.state!=0&&v.state!=3))return false;
  for(const auto& d:dwarves){if(!d.health||(burial&&burial->buried(d.id)))continue;int a=index(d.x,d.y,d.z);if(!connected(a,v.tile)||!connected(v.tile,stage))continue;std::vector<int> path;DFRouteStats first{},second{};if(!safe_route(a,v.tile,4096,path,first,true)&&!safe_route(v.tile,stage,4096,path,second,true))return true;}
  return false;
 }
 // One authoritative publication per invocation. Fallible route/support checks
 // precede the map insertion; order writes and cache invalidation cannot throw.
 bool reopen_deck_frontier_transaction(){
  if(!hardenedDeckRecovery||!stairReconstruction)return false;
  try{for(auto& e:structuralWorkshops){auto& job=e.second;
   if(job.recipe!=13||job.orders||!constructionTargets.count(e.first))continue;
   int target=construction_target(e.first);auto span=bridge_span(target);
   if(span.first<0||bridge_intent(span.first)!=0||std::as_const(tiles)[target].stairs||solid(target)||suppressedReconstruction.count(target)||!bridge_segment_supported(target)||!deck_repair_frontier_ready(target,e.first))continue;
   bool pending=false;for(const auto& ct:constructionTargets){if(bridge_span(ct.second)!=span)continue;auto p=structuralWorkshops.find(ct.first);if(p!=structuralWorkshops.end()&&p->second.orders&&pending_deck_progress_possible(ct.second,ct.first)){pending=true;break;}}
   if(pending)continue;
   if(!begin_infrastructure_repair(target,job.recipe))continue;
   job.orders=1;job.progress=0;job.automatic=0;job.activeAuto=false;pending_membership_changed(e.first);return true;
  }}catch(...){reservation_preflight_failed();throw;}return false;
 }
 void reopen_destroyed_stairs(){
  if(!stairReconstruction)return;
  if(hardenedDeckRecovery)reopen_deck_frontier_transaction();
  for(auto& e:structuralWorkshops){auto& job=e.second;
   if(job.recipe<(reconstructionPolicy?7:8)||job.recipe>(generalReconstruction?14:10)||job.orders||!constructionTargets.count(e.first))continue;
   int target=construction_target(e.first);auto k=builtKits.find(target);
   auto span=bridge_span(target);if(bridge_intent(span.first)!=0)continue;
   if(automaticBridgeSpans&&span.first>=0){
    if(hardenedDeckRecovery)continue; // handled by the scoped frontier transaction
    if(!bridge_segment_supported(target))continue;
    if(!dependencyDeckRecovery){if(bridge_pending(span.first,span.second))continue;}
    else {
     // A pending repair on a destroyed deck cannot block its own prerequisites.
     // Admit a single reachable frontier repair, never an unsupported stage.
     if(job.recipe!=13||!deck_repair_frontier_ready(target,e.first))continue;
     bool reachablePending=false;
     for(const auto& ct:constructionTargets){if(bridge_span(ct.second)!=span)continue;auto p=structuralWorkshops.find(ct.first);
      if(p!=structuralWorkshops.end()&&p->second.orders&&deck_stage_reachable(ct.second,ct.first)){reachablePending=true;break;}}
     if(reachablePending)continue;
    }
   }
   if(std::as_const(tiles)[target].stairs||(reconstructionPolicy&&(suppressedReconstruction.count(target)||solid(target))))continue;
   if(job.recipe>=11){if(!begin_infrastructure_repair(target,job.recipe))continue;}
   else if(k==builtKits.end()||!k->second.destroyed)continue;
   job.orders=1;job.progress=0;job.automatic=0;job.activeAuto=false;pending_membership_changed(e.first);
  }
 }
 void recover_construction_staging(){
  if(!dynamicConstructionStaging||constructionTargets.empty())return;
  std::vector<int> stages;for(auto e:constructionTargets)stages.push_back(e.first);
  auto distance_to_worker=[&](int tile){int best=INT_MAX;for(const auto& d:dwarves){if(d.health<=0)continue;int a=index(d.x,d.y,d.z);if(connected(a,tile))best=std::min(best,distance(a,tile));}return best;};
  for(int old:stages){auto ws=structuralWorkshops.find(old);if(ws==structuralWorkshops.end()||!ws->second.orders||!construction_terrain_clear(old))continue;
   if(walkable(old)&&!std::as_const(tiles)[old].stairs&&distance_to_worker(old)!=INT_MAX)continue;
   int target=constructionTargets.at(old),best=-1,score=INT_MAX;if((sharedStaging&&sharedStaging->lease(uint32_t(old)))||shared_completed_target(target))continue;if(salvage_ledge_geometry(target,old,ws->second.recipe)||(managedSalvageProjects&&salvageProject.lower>=0&&old==salvageProject.second&&target==neighbors(salvageProject.lower)[5]))continue;auto ns=neighbors(target);
   for(int k=0;k<4;++k){int a=ns[k];if(a<0||a==old||shared_footprint(a)||terrain_footprint_reserved(a)||!walkable(a)||std::as_const(tiles)[a].stairs||structuralStockpiles.count(a)||(construction_owned(a)&&!bridge_deck_stage(target,a))||(bridge_span(target).first>=0&&!bridge_stage(target,a))||(bridge_span(a).first>=0&&!bridge_deck_stage(target,a)))continue;int d=distance_to_worker(a);if(d<score||(d==score&&d!=INT_MAX&&(best<0||a<best))){best=a;score=d;}}
   // Release any active kit first, even when no alternative exists.
   for(size_t i=0;i<hauling.size();++i)if(hauling[i]>=0&&items[hauling[i]].destination==old)drop_haul(i);
   if(best<0)continue;
   // Preallocate the only potentially new set node before moving ownership.
   free_destination_insert(best);free_destination_erase(old);
   auto stock=structuralStockpiles.extract(old);stock.value()=best;structuralStockpiles.insert(std::move(stock));
   auto job=structuralWorkshops.extract(old);job.key()=best;job.mapped().progress=0;job.mapped().activeAuto=false;structuralWorkshops.insert(std::move(job));pending_membership_changed(old);pending_membership_changed(best);destinationIndexValid=false;
   auto mapping=constructionTargets.extract(old);mapping.key()=best;constructionTargets.insert(std::move(mapping));
  }
 }
 // Advance the first-service cohort by 4096/256 workers per tick under
 // thermal contention. Keep legacy replay ordering unless explicitly activated.
 size_t worker_start() const {
  if(dwarves.empty())return 0;
  size_t stride=1;
  if(fairThermalEgress){size_t exposed=0;for(size_t i=0;i<dwarves.size();++i){const auto& d=dwarves[i];if(!d.health||(burial&&burial->buried(uint32_t(i+1))))continue;int a=index(d.x,d.y,d.z);if(unsafe_heat(a)||steam[a]||(sharedThermalEgress&&thermal_exposed(a)))if(++exposed>16){stride=16;break;}}}
  return size_t((uint64_t(s.tick)*stride)%dwarves.size());
 }
 void tick(){FE_TICK_PHASE(1);++s.tick;work={};portalWork={};budget=20000;escapeBudget=4096;demolitionWorked.clear();demolitionPreviews=0;
  uint64_t accessPhaseRevision=tiles.mutationRevision;std::vector<int> accessWorkerOrigins;
  if(preciseAccess)tiles.begin_wake_tracking();
  if(reactiveAccess)accessWorkerOrigins=reactive_worker_origins();
  auto accessBoundary=[&](){internal_access_boundary();reactive_terrain_boundary(accessPhaseRevision);};
  if(exclusiveTerrainRecovery&&terrainAccessDig.worker>0&&!dwarves[terrainAccessDig.worker-1].health)terrainAccessDig={};
  if(concurrentTerrainRecovery){auto interrupted=[&](const TerrainAccessDig& q){return q.worker>0&&(!dwarves[q.worker-1].health||(burial&&burial->buried(uint32_t(q.worker))));};if(interrupted(terrainAccessDig))terrainAccessDig={};if(interrupted(secondaryTerrainDig))secondaryTerrainDig={};}
  FE_TICK_PHASE(2);structural_step();prune_natural_stairs();resolve_surface_gravity();reconcile_hauling();reconcile_coupled_heat();accessBoundary();FE_TICK_PHASE(3);rescue_step();if(reactiveAccess)reactive_terrain_boundary(accessPhaseRevision);FE_TICK_PHASE(4);flow();accessBoundary();FE_TICK_PHASE(5);thermal_step();item_thermal_step();thermal_strength_step();prune_natural_stairs();geological_strength_step();resolve_surface_gravity();reconcile_hauling();reconcile_coupled_heat();accessBoundary();if(populatedThermal||(coupledHeat&&phaseEnabled))invalidate_water_routes();FE_TICK_PHASE(6);grow();reopen_destroyed_stairs();if(s.tick%10==1){recover_construction_staging();if(automaticBridgeSpans)schedule_bridge_spans(this);industrial_plan();}
  // Replenish explicitly configured orders, without external commands or free inputs.
  if(s.tick%10==1){size_t alive=0;for(auto& d:dwarves)alive+=d.health>0;
  for(auto e:automation){if(longHorizon){if(!alive)continue;if(e.second==5&&materialAvailable[9].size()>=8*alive)continue;if(e.second==6&&materialAvailable[10].size()>=2*alive)continue;if(e.second==7&&materialAvailable[11].size()>=2*alive)continue;}if(builds.count(e.first))continue;if(e.second==5&&farms.at(e.first).item>=0)continue;Build b{};b.kind=e.second;builds.emplace(e.first,b);}}

  FE_TICK_PHASE(7);
  // Derived each tick from authoritative state, no persistence fields needed.
  drinkDeficit=false;brewCandidates.clear();
  if(physicalNutrition&&c.dwarves>32&&!automation.empty()){
   size_t alive=0;for(auto& d:dwarves)alive+=d.health>0;
   drinkDeficit=materialAvailable[11].size()<alive;
   if(drinkDeficit&&!materialAvailable[9].empty())for(auto& e:builds)if(e.second.kind==7&&!e.second.worker)brewCandidates.push_back(e.first);
  }
  reconcile_interrupted_terrain_workers();
  if(hazardEvacuation)collect_demolition_hazards(this);
  // Rotating start makes fixed global navigation budget fair; tick determines order.
  const size_t workerStart=worker_start();
  auto eligible=[&](size_t j){return j!=rescueBusy&&(!concurrentRescue||!rescueWorked.count(j));};
  FE_TICK_PHASE(8);if(sharedThermalEgress){
   std::array<bool,1000> serviced{};thermalEgressField.clear();thermalFieldPrepared=false;thermalDiscoveryResult=ThermalDiscoveryResult::Idle;thermalDiscoveryOrigin=-1;
   // Process exposed workers together while the phase geometry is fixed.
   for(size_t i=0;i<dwarves.size();++i){size_t j=(i+workerStart)%dwarves.size();const auto& d=dwarves[j];if(eligible(j)&&d.health&&(!burial||!burial->buried(uint32_t(j+1)))&&thermal_exposed(index(d.x,d.y,d.z))){update_dwarf(j);serviced[j]=true;}}
   thermalEgressField.clear();
   for(size_t i=0;i<dwarves.size();++i){size_t j=(i+workerStart)%dwarves.size();if(!serviced[j]&&eligible(j)){update_dwarf(j);thermalEgressField.clear();thermalFieldPrepared=false;}}
  }else for(size_t i=0;i<dwarves.size();++i){auto j=(i+workerStart)%dwarves.size();if(eligible(j))update_dwarf(j);}
  FE_TICK_PHASE(9);production();resolve_surface_gravity();reconcile_item_heat();reconcile_coupled_heat();accessBoundary();if(preciseAccess)tiles.end_wake_tracking();reactive_worker_boundary(accessWorkerOrigins);prune_rescue_failures();if(accessDig.victim&&!access_record_valid(accessDig))accessDig={};if(corridorAccess)prune_corridor_access();if(persistentAccess)prune_access_frontiers();reconcile_demolition();reconcile_evacuation();reconcile_interrupted_terrain_workers();reconcile_terrain_goal();FE_TICK_PHASE(0);}
};
namespace {
bool valid_config(const DFConfig& c){return c.width>=4&&c.width<=256&&c.height>=4&&c.height<=256&&c.levels>=3&&c.levels<=64&&c.dwarves>=0&&c.dwarves<=1000;}
// Explicit little-endian words; never serialize padding or pointers.
struct Writer {std::vector<uint8_t> b; size_t limit=std::numeric_limits<size_t>::max(); void u(uint32_t v){if(b.size()>limit||limit-b.size()<4)throw std::length_error("save writer bound");for(int i=0;i<4;++i)b.push_back(uint8_t(v>>(8*i)));} template<class T> void words(const T& t){static_assert(sizeof(T)%4==0);for(size_t i=0;i<sizeof(T);i+=4){uint32_t v;std::memcpy(&v,reinterpret_cast<const uint8_t*>(&t)+i,4);u(v);}}};
struct Reader {const uint8_t* p;size_t n,at=0;uint32_t u(){if(n-at<4)throw std::runtime_error("truncated");uint32_t v=0;for(int i=0;i<4;++i)v|=uint32_t(p[at++])<<(8*i);return v;} template<class T> void words(T& t){for(size_t i=0;i<sizeof(T);i+=4){uint32_t v=u();std::memcpy(reinterpret_cast<uint8_t*>(&t)+i,&v,4);}}};
uint32_t checksum(const uint8_t* p,size_t n){uint32_t v=2166136261u;for(size_t i=0;i<n;++i)v=(v^p[i])*16777619u;return v;}
// The complete checkpoint has one private reserved image. Each nested
// envelope owns a checked byte span; only its own bytes enter its checksum.
// Base prefixes are metadata-only and are inserted within the current span.
size_t begin_save_region(const Writer& image,size_t size){
 const size_t start=image.b.size();
 if(start>image.limit||size>image.limit-start||image.b.capacity()<image.limit)
  throw std::length_error("save region bound");
 return start;
}
void prepend_save_envelope(Writer& image,const Writer& prefix,size_t start,size_t bound){
 if(&image==&prefix||start>image.b.size()||start>image.limit||bound>image.limit-start||bound<4
    ||image.b.size()-start>bound-4||prefix.b.size()>bound-4-(image.b.size()-start)
    ||image.b.capacity()<image.limit)
  throw std::length_error("save envelope size");
 image.b.insert(image.b.begin()+start,prefix.b.begin(),prefix.b.end());
 image.u(checksum(image.b.data()+start,image.b.size()-start));
}
template<class Inner>
int32_t append_outer_save(Writer& image,size_t start,uint32_t size,uint32_t inner,const DFWorld* w,Inner write_inner){
 if(start>image.b.size()||size<4||inner>size-4||image.b.size()-start!=size-inner-4)return -3;
 int rc=write_inner(w,image,inner);if(rc)return rc;
 if(image.b.size()-start!=size-4)return -3;
 image.u(checksum(image.b.data()+start,size-4));
 return 0;
}
int save_version(const DFWorld& w){if(w.stockpiles.empty())return 3;if(w.longHorizon)return 11;if(!w.automation.empty())return 10;if(w.physicalNutrition||std::any_of(w.items.begin(),w.items.end(),[](auto& v){return v.type>=10;})||std::any_of(w.builds.begin(),w.builds.end(),[](auto& e){return e.second.kind>=6;}))return 9;if(!w.farms.empty()||std::any_of(w.items.begin(),w.items.end(),[](auto& v){return v.type>=8;}))return 8;bool v7=false;for(size_t i=0;i<w.tiles.size();++i)if(w.tiles[i].ore==2){v7=true;break;}v7=v7||std::any_of(w.builds.begin(),w.builds.end(),[](auto& e){return e.second.kind>2;})||std::any_of(w.items.begin(),w.items.end(),[](auto& v){return v.type>4;});bool v6=v7||std::any_of(w.builds.begin(),w.builds.end(),[](auto& e){return e.second.kind==2;})||std::any_of(w.items.begin(),w.items.end(),[](auto& v){return v.type==4;});bool v5=v7||!w.builds.empty()||!w.workshops.empty()||std::any_of(w.items.begin(),w.items.end(),[](auto& v){return v.state>=4;});return v7?7:v6?6:v5?5:4;}
void encode(const DFWorld& w,Writer& a){const size_t start=a.b.size();a.u(0x46534644);int version=save_version(w);bool v5=version>=5,v6=version>=6;a.u(version);a.words(w.c);a.u(w.rng);a.words(w.s);for(size_t i=0;i<w.tiles.size();++i)a.words(w.tiles[i]);for(auto& d:w.dwarves)a.words(d);for(auto& t:w.tasks){a.u(t.target<0?UINT32_MAX:uint32_t(t.target));a.u(t.progress);}a.u(uint32_t(w.orders.size()));for(auto& o:w.orders){a.u(o.recipe);a.u(o.remaining);a.u(o.progress);}for(auto& r:w.routes){a.u(uint32_t(r.start));a.u(uint32_t(r.goal));a.u(r.hierarchical?UINT32_MAX:r.pops);if(r.hierarchical){a.u(uint32_t(r.path.size()));for(int v:r.path)a.u(uint32_t(v));}}if(!w.stockpiles.empty()){a.u(uint32_t(w.stockpiles.size()));for(int v:w.stockpiles)a.u(v);a.u(uint32_t(w.items.size()));for(auto& item:w.items){a.u(item.type);a.u(item.tile);a.u(item.state);a.u(item.worker);a.u(uint32_t(item.destination));}if(v5){a.u(uint32_t(w.builds.size()));for(auto& e:w.builds){a.u(e.first);a.u(e.second.worker);a.u(uint32_t(e.second.item));a.u(uint32_t(e.second.face));a.u(e.second.progress);a.u(e.second.kind);if(v6)a.u(uint32_t(e.second.second));}a.u(uint32_t(w.workshops.size()));for(int t:w.workshops)a.u(t);}}if(version>=8){a.u(uint32_t(w.farms.size()));for(auto& e:w.farms){a.u(e.first);a.u(uint32_t(e.second.item));a.u(e.second.remaining);}}if(version>=9)a.u(w.physicalNutrition?1:0);if(version>=10){a.u(uint32_t(w.automation.size()));for(auto e:w.automation){a.u(e.first);a.u(e.second);}}if(version>=11){a.u(w.nextUid);a.u(w.reused);a.u(w.harvested);a.u(w.foodConsumed);a.u(w.drinkConsumed);for(auto v:w.completed)a.u(v);for(size_t i=0;i<w.items.size();++i)a.u(w.public_id(int(i)));}a.u(checksum(a.b.data()+start,a.b.size()-start));}
void require(bool ok){if(!ok)throw std::runtime_error("invalid save");}
}
extern "C" {
// Internal salvage cancellation retains its own existing outer transaction.
static int32_t abandon_construction_unchecked(DFWorld*,int32_t,int32_t,int32_t);
static int32_t abandon_group_unchecked(DFWorld* w,const int* targets,size_t count){
 for(size_t i=0;i<count;++i){auto p=w->pos(targets[i]);int rc=abandon_construction_unchecked(w,p[0],p[1],p[2]);if(rc)return rc;}
 return 0;
}
// Shared rollback image for lifecycle transactions. Preserve reserved
// capacity contracts before allowing the first authoritative mutation.
static void prepare_lifecycle_rollback(DFWorld& backup,const DFWorld* w,bool retainLiveHistoryReserve=false){
 // Construct the rollback image directly in the caller. Do not rely on
 // optional named-return elision: an STL move constructor can allocate
 // (notably MSVC node-container sentinels) during fault injection.
 backup.tiles.changedChunks.reserve(w->tiles.changedChunks.capacity());
 backup.tiles.accessChangedChunks.reserve(w->tiles.accessChangedChunks.capacity());
 backup.tiles.wakeTiles.reserve(w->tiles.wakeTiles.capacity());
 backup.structuralFrontier.reserve(w->structuralFrontier.capacity());
 // Only due-tick backups opt into restoring actual history records into
 // the still-reserved live ledger. All other lifecycle backups retain the
 // original independent reserve and can be used as mutable staged worlds.
 if(!retainLiveHistoryReserve)backup.structuralEvents.reserve(w->structuralEvents.capacity());
 backup.corridorDigs.reserve(w->corridorDigs.capacity());
 backup.generalDigs.reserve(w->generalDigs.capacity());
 static_assert(std::is_nothrow_move_assignable<DFWorld>::value,"lifecycle rollback must not allocate");
}
int32_t DF_CALL df_enable_structural_hauling(DFWorld* w){if(w)w->schedulerGeneration.invalidate();if(!w)return -1;if(w->structuralHauling)return 0;if(!w->structuralEnabled)return -2;try{auto free=w->structuralStockpiles;if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,70,0,0,0});}w->freeStockpiles=std::move(free);w->structuralHauling=true;return 0;}catch(...){return -3;}}
int32_t DF_CALL df_designate_structural_kitchen(DFWorld* w,int32_t x,int32_t y,int32_t z){if(w)w->schedulerGeneration.invalidate();if(!w)return -1;int a=w->index(x,y,z);if(a<0)return -1;if(w->terrain_footprint_reserved(a))return -2;if(w->kitchen==a)return 0;if(w->bridge_span(a).first>=0||w->construction_owned(a)||w->kitchen>=0||!w->structuralNutrition||w->structuralStockpiles.count(a)||!w->pass(a)||w->tiles[a].stairs)return -2;try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.reserve(w->journal.size()+1);}w->structuralStockpiles.insert(a);try{w->free_destination_insert(a);}catch(...){w->structuralStockpiles.erase(a);throw;}w->kitchen=a;w->structural_restart();if(w->recording)w->journal.push_back({w->s.tick,74,x,y,z});return 0;}catch(...){return -3;}}
int32_t DF_CALL df_designate_structural_workshop(DFWorld* w,int32_t recipe,int32_t x,int32_t y,int32_t z){if(w)w->schedulerGeneration.invalidate();if(!w||recipe>7||!DFWorld::structural_recipe(recipe).ticks)return -1;int a=w->index(x,y,z);if(a<0)return -1;if(w->strictRepairClaims&&DFWorld::is_construction(recipe))return -2;if(w->terrain_footprint_reserved(a))return -2;auto it=w->structuralWorkshops.find(a);if(it!=w->structuralWorkshops.end())return it->second.recipe==recipe?0:-2;if(w->bridge_span(a).first>=0||(recipe==7&&w->bridge_span(w->construction_target(a)).first>=0)||(recipe==7&&(!w->construction_clear(a)||w->construction_owned(w->construction_target(a))))||w->construction_owned(a)||!w->structuralNutrition||w->structuralWorkshops.size()>=w->workshop_limit()||w->structuralStockpiles.count(a)||!w->pass(a)||w->tiles[a].stairs)return -2;try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.reserve(w->journal.size()+1);}w->structuralWorkshops.emplace(a,DFWorld::StructuralWorkshop{recipe});try{w->structuralStockpiles.insert(a);w->free_destination_insert(a);}catch(...){w->structuralWorkshops.erase(a);w->structuralStockpiles.erase(a);w->free_destination_erase(a);throw;}if(recipe>=3)w->extendedCrafting=true;if(DFWorld::structural_recipe(recipe).second)w->multiCrafting=true;if(recipe==6)w->quantityCrafting=true;w->structural_restart();if(w->recording)w->journal.push_back({w->s.tick,76,recipe,a,0});return 0;}catch(...){return -3;}}
// Explicit global and legacy support calls avoid the mixed allocating
// dispatcher that terminated under optimized MSVC in Stage593.
// Internal proof slots used only by the guarded resumable preflight.
// -1 means not evaluated, 0/1 are completed negative/positive proofs.
// -6/-7 request a proof from its continuation; never exposed by manual calls.
struct GlobalPairProofs {int stage=-1,target=-1;};
static FE_GLOBAL_SHARED_NOINLINE int construction_pair_preflight(const DFWorld* w,int target,int staging,int recipe,bool ledge,bool reclaim,bool directProof=false,DFWorld::GlobalSupportBudget* budget=nullptr,const GlobalPairProofs* proofs=nullptr){
 if(!DFWorld::global_charge(budget))return -4;
 FE_GLOBAL_SHARED_SITE("preflight_bounds");
 if(!w||!DFWorld::is_construction(recipe)||target<0||staging<0||target>=int(w->tiles.size())||staging>=int(w->tiles.size()))return -1;
 // Never overwrite a competing explicit worksite even if its derived
 // free-destination index is stale. Reclaim applies only to clearance stock.
 FE_GLOBAL_SHARED_SITE("preflight_ownership");
 if(w->constructionTargets.count(staging)||w->structuralWorkshops.count(staging)||w->explicit_construction_stage(target)>=0)return -2;
 FE_GLOBAL_SHARED_SITE("preflight_reservations");
 if(w->terrain_footprint_reserved(target)||w->terrain_footprint_reserved(staging))return -2;
 FE_GLOBAL_SHARED_SITE("preflight_geometry");
 auto t=w->pos(target),a=w->pos(staging);if((recipe==8||recipe==10)&&t[2]+1>=w->c.levels)return -2;if((recipe==9||recipe==10)&&t[2]==0)return -2;if((t[2]!=a[2]||std::abs(t[0]-a[0])+std::abs(t[1]-a[1])!=1)&&!(ledge&&w->salvage_ledge_geometry(target,staging,recipe)&&w->salvage_ledge_safe(target,staging)))return -2;
 FE_GLOBAL_SHARED_SITE("preflight_bridge");
 auto span=w->bridge_span(target);bool planned=span.first>=0;
 if(planned&&(w->bridge_intent(span.first)!=0||recipe!=13||!w->bridge_stage(target,staging)))return -2;
 if(w->bridge_span(staging).first>=0&&(!planned||!w->bridge_deck_stage(target,staging)))return -2;
 FE_GLOBAL_SHARED_SITE("preflight_clearance_and_staging");
 if(!w->structuralNutrition||w->structuralWorkshops.size()>=w->workshop_limit()||(w->structuralStockpiles.count(staging)&&!(reclaim&&w->autonomousClearance.count(staging)))||(w->construction_owned(staging)&&!w->bridge_deck_stage(target,staging))||w->construction_owned(target))return -2;
 bool failed=false;
 if(proofs&&proofs->stage<0)return -6;
 const bool stageWalkable=proofs?proofs->stage!=0:directProof?w->global_walkable(staging,&failed,budget):w->walkable(staging);
 if(failed)return -3;
 if(budget&&budget->deferred)return -4;
 if(!stageWalkable||w->tiles[staging].stairs||!w->pass(target)||w->tiles[target].stairs||w->tiles[target].water||(w->structuralStockpiles.count(target)&&!(reclaim&&w->autonomousClearance.count(target))&&!(planned&&w->bridge_stage_site(target))))return -2;
 if(recipe>=11){
  if(proofs){if(proofs->target<0)return -7;if(!proofs->target)return -2;}
  else if(directProof){
   FE_GLOBAL_SHARED_SITE("preflight_global_infrastructure");
   const bool supported=w->global_infrastructure_supported(target,recipe,&failed,budget);
   if(failed)return -3;
   if(budget&&budget->deferred)return -4;
   if(!supported)return -2;
  }else{
   FE_GLOBAL_SHARED_SITE("preflight_legacy_infrastructure");
   if(!w->infrastructure_supported(target,recipe))return -2;
  }
 }else if(w->staircaseSupport&&recipe>=8&&recipe<=10){
  if(proofs){if(proofs->target<0)return -7;if(!proofs->target)return -2;}
  else if(directProof){
   FE_GLOBAL_SHARED_SITE("preflight_global_staircase");
   const bool supported=w->global_staircase_supported(target,&failed,budget);
   if(failed)return -3;
   if(budget&&budget->deferred)return -4;
   if(!supported)return -2;
  }else{
   FE_GLOBAL_SHARED_SITE("preflight_legacy_staircase");
   if(!w->staircase_supported(target))return -2;
  }
 }

 FE_GLOBAL_SHARED_SITE("preflight_complete");
 return 0;
}
// Global scratch exhaustion is returned at source; retain a protective
// exception boundary for other unexpected failures. -3 is operational.
static FE_GLOBAL_SHARED_NOINLINE int global_pair_preflight(const DFWorld* w,int target,int staging,int recipe,bool ledge=false,DFWorld::GlobalSupportBudget* budget=nullptr)noexcept{
 FE_GLOBAL_SHARED_SITE("physical_preflight");
 try{return construction_pair_preflight(w,target,staging,recipe,ledge,false,true,budget);}
 catch(...){FE_GLOBAL_SHARED_SITE("physical_preflight_caught");return -3;}
}
// Private ordinary (non-salvage/non-reclaim) pair continuation. Cheap
// authoritative guards are rerun at every resume, including terminal reuse.
// Expensive proofs are reused only under an exact live topology guard.
// Same-world serialized access and discard-before-rollback/load contract.
struct GlobalPairContinuation {
 using Result=DFWorld::GlobalGroundingResult;
 const DFWorld* owner=nullptr;
 int target=-1,stage=-1,recipe=0;
 bool started=false,terminal=false,surface=false,stairs=false;
 bool stairRootCaptured=false;
 int stairRoot=-2,result=-4;
 GlobalPairProofs proofs;
 DFWorld::GlobalInfrastructureContinuation topology,infra;
 DFWorld::GlobalGroundingContinuation ground;
 size_t scratch_bytes()const noexcept{return infra.scratch_bytes()+ground.scratch_bytes();}
 int finish(int rc)noexcept{infra.ground.links.reset();ground.links.reset();terminal=true;result=rc;return rc;}
};
// Bounded vertical scan (at most 64 levels). -1 is a supported base,
// -2 is a broken physical staircase, otherwise a geological root.
// Revalidate on every resume, including completed results, because built
// kit destruction can change independently of terrain revisions.
static int global_pair_stair_root(const DFWorld* w,int a){
 if(a<0||a>=int(w->tiles.size()))return -2;
 while(w->pos(a)[2]>0){
  int b=w->neighbors(a)[4];if(w->solid(b))return b;
  auto k=w->builtKits.find(b);
  if(k==w->builtKits.end()||k->second.destroyed||w->tiles[b].stairs<2)return -2;
  a=b;
 }
 return -1;
}
static FE_GLOBAL_SHARED_NOINLINE int resume_global_pair_preflight(const DFWorld* w,GlobalPairContinuation& st,int target,int staging,int recipe,DFWorld::GlobalSupportBudget& budget){
 using Result=DFWorld::GlobalGroundingResult;
 if(!w)return st.finish(-1);
 if(st.started){
  if(st.owner!=w||st.target!=target||st.stage!=staging||st.recipe!=recipe||
     st.surface!=w->surfaceNavigation||st.stairs!=w->staircaseSupport||
     !w->infrastructure_continuation_topology(st.topology,false)||
     (st.stairRootCaptured&&st.stairRoot!=global_pair_stair_root(w,target)))return st.finish(-5);
 }else{
  if(!budget.charge())return -4;
  st.started=true;st.owner=w;st.target=target;st.stage=staging;st.recipe=recipe;
  st.surface=w->surfaceNavigation;st.stairs=w->staircaseSupport;
  if(!w->infrastructure_continuation_topology(st.topology,true))return st.finish(-5);
 }
 // Failed/invalidated states are terminal; other outcomes are re-screened
 // against live reservations, stockpiles, ownership and bridge intent.
 if(st.terminal&&(st.result==-3||st.result==-5))return st.result;
 for(;;){
  const int rc=construction_pair_preflight(w,target,staging,recipe,false,false,true,nullptr,&st.proofs);
  if(rc!=-6&&rc!=-7)return st.finish(st.terminal&&rc!=st.result?-5:rc);
  // A rejected cheap guard may later disappear. Never turn a terminal
  // rejection into an accepted proof; the caller must start fresh.
  if(st.terminal)return st.finish(-5);
  Result res=Result::unsupported;
  if(rc==-6){
   if(!w->pass(staging)){
    if(!budget.charge())return -4;
   }else if(!w->surfaceNavigation||w->tiles[staging].stairs||w->pos(staging)[2]==0||w->solid(w->neighbors(staging)[4])){
    if(!budget.charge())return -4;
    res=Result::supported;
   }else{
    int r=w->constructed_surface(staging);
    if(!r||w->destroyedSurfaces.count(staging)){if(!budget.charge())return -4;}
    else res=w->resume_global_infrastructure(st.infra,staging,r,budget);
   }
  }else if(recipe>=11)res=w->resume_global_infrastructure(st.infra,target,recipe,budget);
  else{
   if(!st.stairRootCaptured){
    if(!budget.charge())return -4;
    st.stairRoot=global_pair_stair_root(w,target);st.stairRootCaptured=true;
   }
   if(st.stairRoot<0)res=st.stairRoot==-1?Result::supported:Result::unsupported;
   else res=w->resume_global_grounding(st.ground,st.stairRoot,budget);
  }
  if(res==Result::deferred)return -4;
  if(res==Result::failed)return st.finish(-3);
  if(res==Result::invalidated)return st.finish(-5);
  if(rc==-6)st.proofs.stage=res==Result::supported;
  else st.proofs.target=res==Result::supported;
  st.infra=DFWorld::GlobalInfrastructureContinuation{};
  st.ground=DFWorld::GlobalGroundingContinuation{};
 }
}
static int designate_construction_pair(DFWorld* w,int target,int staging,int recipe=7,bool ledge=false,bool sharedAdmission=false,bool directProof=false,DFWorld::GlobalSupportBudget* budget=nullptr,const GlobalPairProofs* receiptProofs=nullptr){
 if(w&&!sharedAdmission&&(w->shared_footprint(target)||w->shared_footprint(staging)))return -2;
 // Only the private validated receipt publication path supplies proofs.
 // Live cheap preflight remains authoritative; legacy callers unchanged.
 if(receiptProofs&&(!sharedAdmission||!directProof||ledge||budget))return -1;
 if(int rc=receiptProofs?construction_pair_preflight(w,target,staging,recipe,false,false,true,nullptr,receiptProofs):directProof?global_pair_preflight(w,target,staging,recipe,ledge,budget):construction_pair_preflight(w,target,staging,recipe,ledge,false))return rc;
 // Explicit wall designations may await physical clearance.
 try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.reserve(w->journal.size()+1);}
 w->constructionTargets.emplace(staging,target);try{w->structuralWorkshops.emplace(staging,DFWorld::StructuralWorkshop{recipe,1});w->structuralStockpiles.insert(staging);w->free_destination_insert(staging);}catch(...){w->constructionTargets.erase(staging);w->structuralWorkshops.erase(staging);w->structuralStockpiles.erase(staging);w->free_destination_erase(staging);throw;}
 w->pending_membership_changed(staging);w->extendedCrafting=true;w->structural_restart();w->history_event(1,target,recipe,0);if(w->recording)w->journal.push_back({w->s.tick,recipe==7?80:recipe<=10?84:85,target,staging,recipe==7?0:recipe});return 0;}catch(...){return -3;}
}
static int designate_construction(DFWorld* w,int32_t x,int32_t y,int32_t z,int32_t direction,int recipe){
 if(!w||direction<0||direction>4)return -1;int target=w->index(x,y,z);if(target<0)return -1;
 const int dx[4]={-1,1,0,0},dy[4]={0,0,-1,1};int best=-1,dist=INT_MAX;
 for(int k=0;k<4;++k){if(direction&&direction!=k+1)continue;int a=w->index(x+dx[k],y+dy[k],z);if(a<0||w->terrain_footprint_reserved(a)||!w->walkable(a)||w->tiles[a].stairs||w->structuralStockpiles.count(a)||(w->construction_owned(a)&&!w->bridge_deck_stage(target,a))||(w->bridge_span(target).first>=0&&!w->bridge_stage(target,a)))continue;for(const auto& d:w->dwarves){int b=w->index(d.x,d.y,d.z);if(d.health<=0||!w->connected(b,a))continue;int n=w->distance(b,a);if(n<dist||(n==dist&&(best<0||a<best))){best=a;dist=n;}}}
 return best<0?-2:designate_construction_pair(w,target,best,recipe);
}
static int designate_bridge_span(DFWorld* w,int lo,int hi){
 if(!w)return -1;try{if(lo>hi)std::swap(lo,hi);int stride=0,length=0;
 if(!w->bridge_geometry(lo,hi,stride,length))return -1;
 if(!w->graphSupport||!w->surfaceDebris||!w->dynamicConstructionStaging||!w->structuralNutrition)return -2;
 auto old=w->bridgePlans.find(lo);if(old!=w->bridgePlans.end()&&old->second==hi)return 0;
 if(w->bridgePlans.size()>=DFWorld::bridgePlanLimit||!w->bridge_bank(lo)||!w->bridge_bank(hi))return -2;
 for(int a=lo;a<=hi;a+=stride){
  for(auto e:w->bridgePlans){int d=0,n=0;w->bridge_geometry(e.first,e.second,d,n);if(a>=e.first&&a<=e.second&&(a-e.first)%d==0)return -2;}
  if(w->autonomousClearance.count(a)||w->terrain_footprint_reserved(a)||w->terrain_footprint_reserved(w->neighbors(a)[4]))return -2;
  if(a==lo||a==hi)continue;
  if(!w->pass(a)||w->tiles[a].stairs||w->tiles[a].water||(w->solid(w->neighbors(a)[4])&&!w->bridge_pier(a))||w->construction_owned(a)||w->structuralStockpiles.count(a)||w->structuralWorkshops.count(a))return -2;
 }
 if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.reserve(w->journal.size()+1);}
  w->bridgePlans.emplace(lo,hi);if(w->recording)w->journal.push_back({w->s.tick,156,lo,hi,0});return 0;
 }catch(...){return -3;}
}
int32_t DF_CALL df_designate_bridge_span(DFWorld* w,int32_t x1,int32_t y1,int32_t x2,int32_t y2,int32_t z){if(w)w->schedulerGeneration.invalidate();
 if(!w)return -1;return designate_bridge_span(w,w->index(x1,y1,z),w->index(x2,y2,z));
}
int32_t DF_CALL df_enable_automatic_bridge_spans(DFWorld* w){if(w)w->schedulerGeneration.invalidate();
 if(!w)return -1;if(w->automaticBridgeSpans)return 0;
 if(!w->graphSupport||!w->surfaceDebris||!w->dynamicConstructionStaging||!w->structuralNutrition)return -2;
 try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,157,0,0,0});}w->automaticBridgeSpans=true;return 0;}catch(...){return -3;}
}
int32_t DF_CALL df_enable_automatic_salvage_access(DFWorld* w){if(w)w->schedulerGeneration.invalidate();
 if(!w)return -1;if(w->automaticSalvageAccess)return 0;
 if(!w->automaticBridgeSpans||!w->generalReconstruction||!w->staircaseSupport)return -2;
 try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,160,0,0,0});}w->automaticSalvageAccess=true;return 0;}catch(...){return -3;}
}
int32_t DF_CALL df_enable_managed_salvage_projects(DFWorld* w){if(w)w->schedulerGeneration.invalidate();
 if(!w)return -1;if(w->managedSalvageProjects)return 0;if(!w->automaticSalvageAccess)return -2;
 for(auto e:w->constructionTargets){const auto& j=w->structuralWorkshops.at(e.first);if(j.orders&&w->salvage_ledge_geometry(e.second,e.first,j.recipe))return -2;}
 try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,161,0,0,0});}w->managedSalvageProjects=true;return 0;}catch(...){return -3;}
}
int32_t DF_CALL df_enable_resilient_salvage_projects(DFWorld* w){if(w)w->schedulerGeneration.invalidate();
 if(!w)return -1;if(w->resilientSalvageProjects)return 0;if(!w->managedSalvageProjects)return -2;
 // A legacy world may contain a stale but historically accepted reservation.
 // Do not publish an activation that makes its current checkpoint invalid.
 w->resilientSalvageProjects=true;bool valid=w->salvage_project_valid();w->resilientSalvageProjects=false;if(!valid)return -2;
 try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,162,0,0,0});}w->resilientSalvageProjects=true;return 0;}catch(...){return -3;}
}
int32_t DF_CALL df_enable_transactional_support_salvage(DFWorld* w){if(w)w->schedulerGeneration.invalidate();
 if(!w)return -1;if(w->transactionalSupportSalvage)return 0;if(!w->resilientSalvageProjects)return -2;
 try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,163,0,0,0});}w->transactionalSupportSalvage=true;return 0;}catch(...){return -3;}
}
int32_t DF_CALL df_enable_cascading_bridge_recovery(DFWorld* w){if(w)w->schedulerGeneration.invalidate();
 if(!w)return -1;if(w->cascadingBridgeRecovery)return 0;if(!w->transactionalSupportSalvage)return -2;
 try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,164,0,0,0});}w->cascadingBridgeRecovery=true;return 0;}catch(...){return -3;}
}
int32_t DF_CALL df_enable_clearance_aware_recovery(DFWorld* w){if(w)w->schedulerGeneration.invalidate();
 if(!w)return -1;if(w->clearanceAwareRecovery)return 0;if(!w->cascadingBridgeRecovery)return -2;
 try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,165,0,0,0});}w->clearanceAwareRecovery=true;return 0;}catch(...){return -3;}
}
int32_t DF_CALL df_enable_access_reassignment(DFWorld* w){if(w)w->schedulerGeneration.invalidate();
 if(!w)return -1;if(w->accessReassignment)return 0;if(!w->clearanceAwareRecovery)return -2;
 try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,166,0,0,0});}w->accessReassignment=true;return 0;}catch(...){return -3;}
}
int32_t DF_CALL df_enable_clearance_lifecycle(DFWorld* w){if(w)w->schedulerGeneration.invalidate();
 if(!w)return -1;if(w->clearanceLifecycle)return 0;if(!w->accessReassignment)return -2;
 try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,167,0,0,0});}w->clearanceLifecycle=true;return 0;}catch(...){return -3;}
}
int32_t DF_CALL df_enable_project_clearance(DFWorld* w){if(w)w->schedulerGeneration.invalidate();
 if(!w)return -1;if(w->perProjectClearance)return 0;if(!w->clearanceLifecycle)return -2;
 try{std::map<int,int> owners;for(int a:w->autonomousClearance)owners.emplace(a,-1);
  if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,168,0,0,0});}
  w->clearanceOwners.swap(owners);w->perProjectClearance=true;return 0;
 }catch(...){return -3;}
}
int32_t DF_CALL df_enable_exhaustion_recovery(DFWorld* w){if(w)w->schedulerGeneration.invalidate();
 if(!w)return -1;if(w->exhaustionRecovery)return 0;if(!w->perProjectClearance)return -2;
 try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,169,0,0,0});}w->exhaustionRecovery=true;return 0;}catch(...){return -3;}
}
int32_t DF_CALL df_enable_fair_clearance_recovery(DFWorld* w){if(w)w->schedulerGeneration.invalidate();
 if(!w)return -1;if(w->fairClearanceRecovery)return 0;if(!w->exhaustionRecovery)return -2;
 try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,170,0,0,0});}w->fairClearanceRecovery=true;return 0;}catch(...){return -3;}
}
int32_t DF_CALL df_enable_survivable_bridge_recovery(DFWorld* w){if(w)w->schedulerGeneration.invalidate();
 if(!w)return -1;if(w->survivableBridgeRecovery)return 0;if(!w->fairClearanceRecovery||!w->structuralNutritionReservations)return -2;
 try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,171,0,0,0});}w->survivableBridgeRecovery=true;return 0;}catch(...){return -3;}
}

int32_t DF_CALL df_enable_component_bridge_recovery(DFWorld* w){if(w)w->schedulerGeneration.invalidate();
 if(!w)return -1;if(w->componentBridgeRecovery)return 0;if(!w->survivableBridgeRecovery)return -2;
 try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,172,0,0,0});}w->componentBridgeRecovery=true;return 0;}catch(...){return -3;}
}

int32_t DF_CALL df_enable_cross_claim_recovery(DFWorld* w){if(w)w->schedulerGeneration.invalidate();
 if(!w)return -1;if(w->crossClaimRecovery)return 0;if(!w->componentBridgeRecovery)return -2;
 try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,173,0,0,0});}w->crossClaimRecovery=true;return 0;}catch(...){return -3;}
}
int32_t DF_CALL df_enable_bottom_up_recovery(DFWorld* w){if(w)w->schedulerGeneration.invalidate();
 if(!w)return -1;if(w->bottomUpRecovery)return 0;if(!w->crossClaimRecovery)return -2;
 try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,174,0,0,0});}w->bottomUpRecovery=true;return 0;}catch(...){return -3;}
}

int32_t DF_CALL df_enable_gravity_material_delivery(DFWorld* w){if(w)w->schedulerGeneration.invalidate();
 if(!w)return -1;if(w->gravityMaterialDelivery)return 0;if(!w->bottomUpRecovery||!w->surfaceGravity)return -2;
 try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,175,0,0,0});}w->gravityMaterialDelivery=true;return 0;}catch(...){return -3;}
}

int32_t DF_CALL df_enable_saturated_stair_recovery(DFWorld* w){if(w)w->schedulerGeneration.invalidate();
 if(!w)return -1;if(w->saturatedStairRecovery)return 0;if(!w->gravityMaterialDelivery)return -2;
 try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,176,0,0,0});}w->saturatedStairRecovery=true;return 0;}catch(...){return -3;}
}

int32_t DF_CALL df_enable_dependency_deck_recovery(DFWorld* w){if(w)w->schedulerGeneration.invalidate();
 if(!w)return -1;if(w->dependencyDeckRecovery)return 0;if(!w->saturatedStairRecovery)return -2;
 try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,177,0,0,0});}w->dependencyDeckRecovery=true;return 0;}catch(...){return -3;}
}

int32_t DF_CALL df_enable_hardened_deck_recovery(DFWorld* w){if(w)w->schedulerGeneration.invalidate();
 if(!w)return -1;if(w->hardenedDeckRecovery)return 0;if(!w->dependencyDeckRecovery)return -2;
 try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,178,0,0,0});}w->hardenedDeckRecovery=true;return 0;}catch(...){return -3;}
}

int32_t DF_CALL df_enable_terrain_access_recovery(DFWorld* w){if(w)w->schedulerGeneration.invalidate();
 if(!w)return -1;if(w->terrainAccessRecovery)return 0;if(!w->hardenedDeckRecovery)return -2;
 try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,179,0,0,0});}w->terrainAccessRecovery=true;return 0;}catch(...){return -3;}
}

int32_t DF_CALL df_enable_natural_stair_recovery(DFWorld* w){if(w)w->schedulerGeneration.invalidate();
 if(!w)return -1;if(w->naturalStairRecovery)return 0;if(w->automaticOverload||!w->terrainAccessRecovery)return -2;
 try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,180,0,0,0});}w->naturalStairRecovery=true;return 0;}catch(...){return -3;}
}

int32_t DF_CALL df_enable_corridor_terrain_recovery(DFWorld* w){if(w)w->schedulerGeneration.invalidate();
 if(!w)return -1;if(w->corridorTerrainRecovery)return 0;if(!w->naturalStairRecovery)return -2;
 try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,181,0,0,0});}w->corridorTerrainRecovery=true;return 0;}catch(...){return -3;}
}

int32_t DF_CALL df_enable_turning_terrain_recovery(DFWorld* w){if(w)w->schedulerGeneration.invalidate();
 if(!w)return -1;if(w->turningTerrainRecovery)return 0;if(!w->corridorTerrainRecovery)return -2;
 try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,182,0,0,0});}w->turningTerrainRecovery=true;return 0;}catch(...){return -3;}
}

int32_t DF_CALL df_enable_exclusive_terrain_recovery(DFWorld* w){if(w)w->schedulerGeneration.invalidate();
 if(!w)return -1;if(w->exclusiveTerrainRecovery)return 0;if(!w->turningTerrainRecovery||!w->terrain_footprint_clear(w->terrainAccessDig))return -2;
 try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,183,0,0,0});}w->exclusiveTerrainRecovery=true;return 0;}catch(...){return -3;}
}
int32_t DF_CALL df_enable_staged_terrain_recovery(DFWorld* w){if(w)w->schedulerGeneration.invalidate();
 if(!w)return -1;if(w->stagedTerrainRecovery)return 0;if(!w->exclusiveTerrainRecovery||w->terrainAccessDig.wall>=0)return -2;
 try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,185,0,0,0});}w->stagedTerrainRecovery=true;return 0;}catch(...){return -3;}
}
int32_t DF_CALL df_enable_dynamic_terrain_recovery(DFWorld* w){if(w)w->schedulerGeneration.invalidate();
 if(!w)return -1;if(w->dynamicTerrainRecovery)return 0;if(!w->stagedTerrainRecovery||w->terrainAccessDig.wall>=0)return -2;
 try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,186,0,0,0});}w->dynamicTerrainRecovery=true;return 0;}catch(...){return -3;}
}
int32_t DF_CALL df_enable_transit_terrain_recovery(DFWorld* w){if(w)w->schedulerGeneration.invalidate();
 if(!w)return -1;if(w->transitTerrainRecovery)return 0;if(!w->dynamicTerrainRecovery||w->terrainAccessDig.wall>=0)return -2;
 try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,187,0,0,0});}w->transitTerrainRecovery=true;return 0;}catch(...){return -3;}
}
int32_t DF_CALL df_enable_frontier_terrain_recovery(DFWorld* w){if(w)w->schedulerGeneration.invalidate();
 if(!w)return -1;if(w->frontierTerrainRecovery)return 0;if(!w->transitTerrainRecovery||w->terrainAccessDig.wall>=0)return -2;
 try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,188,0,0,0});}w->frontierTerrainRecovery=true;return 0;}catch(...){return -3;}
}
int32_t DF_CALL df_enable_generalized_frontier_recovery(DFWorld* w){if(w)w->schedulerGeneration.invalidate();
 if(!w)return -1;if(w->generalizedFrontierRecovery)return 0;if(!w->frontierTerrainRecovery||w->terrainAccessDig.wall>=0)return -2;
 try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,189,0,0,0});}w->generalizedFrontierRecovery=true;return 0;}catch(...){return -3;}
}
int32_t DF_CALL df_enable_recovery_liveness(DFWorld* w){if(w)w->schedulerGeneration.invalidate();
 if(!w)return -1;if(w->recoveryLiveness)return 0;if(!w->crossLevelRecovery)return -2;
 try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,205,0,0,0});}w->recoveryLiveness=true;return 0;}catch(...){return -3;}
}
int32_t DF_CALL df_enable_cross_level_recovery(DFWorld* w){if(w)w->schedulerGeneration.invalidate();
 if(!w)return -1;if(w->crossLevelRecovery)return 0;if(!w->concurrentDisasterRecovery)return -2;
 try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,204,0,0,0});}w->crossLevelRecovery=true;return 0;}catch(...){return -3;}
}
int32_t DF_CALL df_enable_concurrent_disaster_recovery(DFWorld* w){if(w)w->schedulerGeneration.invalidate();
 if(!w)return -1;if(w->concurrentDisasterRecovery)return 0;if(!w->concurrentTopologyRecovery)return -2;
 try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,203,0,0,0});}w->concurrentDisasterRecovery=true;return 0;}catch(...){return -3;}
}
int32_t DF_CALL df_enable_concurrent_topology_recovery(DFWorld* w){if(w)w->schedulerGeneration.invalidate();
 if(!w)return -1;if(w->concurrentTopologyRecovery)return 0;if(!w->concurrentTerrainRecovery)return -2;
 try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,202,0,0,0});}w->concurrentTopologyRecovery=true;return 0;}catch(...){return -3;}
}
int32_t DF_CALL df_enable_concurrent_terrain_recovery(DFWorld* w){if(w)w->schedulerGeneration.invalidate();
 if(!w)return -1;if(w->concurrentTerrainRecovery)return 0;if(!w->globalStairReservations||w->terrainAccessDig.wall>=0)return -2;
 try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,201,0,0,0});}w->concurrentTerrainRecovery=true;return 0;}catch(...){return -3;}
}
int32_t DF_CALL df_enable_global_stair_reservations(DFWorld* w){if(w)w->schedulerGeneration.invalidate();
 if(!w)return -1;if(w->globalStairReservations)return 0;if(!w->fairGoalRecovery||w->terrainAccessDig.wall>=0)return -2;
 try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,199,0,0,0});}w->globalStairReservations=true;return 0;}catch(...){return -3;}
}
int32_t DF_CALL df_set_natural_stair_reservation(DFWorld* w,int32_t owner,int32_t pairs){if(w)w->schedulerGeneration.invalidate();
 if(!w||owner<1||owner>int32_t(DFWorld::naturalStairLimit)||pairs<0||pairs>4)return -1;
 if(!w->globalStairReservations)return -2;
 auto& slot=w->stairClaims[size_t(owner-1)];if(slot==uint32_t(pairs))return 0;
 if(w->natural_stair_occupied()-slot+size_t(pairs)+w->terrain_stair_required(w->terrainAccessDig)>DFWorld::naturalStairLimit)return -2;
 try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,200,owner,pairs,0});}slot=uint32_t(pairs);return 0;}catch(...){return -3;}
}
int32_t DF_CALL df_get_natural_stair_available(const DFWorld* w){
 if(!w)return -1;if(!w->globalStairReservations)return -2;
 if(!w->global_stair_capacity_valid())return -3;
 return int32_t(DFWorld::naturalStairLimit-w->natural_stair_occupied()-w->terrain_stair_required(w->terrainAccessDig));
}
int32_t DF_CALL df_enable_fair_goal_recovery(DFWorld* w){if(w)w->schedulerGeneration.invalidate();
 if(!w)return -1;if(w->fairGoalRecovery)return 0;if(!w->deepDescentRecovery||w->terrainAccessDig.wall>=0)return -2;
 try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,198,0,0,0});}w->fairGoalRecovery=true;return 0;}catch(...){return -3;}
}
int32_t DF_CALL df_enable_deep_descent_recovery(DFWorld* w){if(w)w->schedulerGeneration.invalidate();
 if(!w)return -1;if(w->deepDescentRecovery)return 0;if(!w->pinnedGoalRecovery||w->terrainAccessDig.wall>=0)return -2;
 try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,197,0,0,0});}w->deepDescentRecovery=true;return 0;}catch(...){return -3;}
}
int32_t DF_CALL df_enable_pinned_goal_recovery(DFWorld* w){if(w)w->schedulerGeneration.invalidate();
 if(!w)return -1;if(w->pinnedGoalRecovery)return 0;if(!w->mixedDirectionRecovery||w->terrainAccessDig.wall>=0)return -2;
 try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,196,0,0,0});}w->pinnedGoalRecovery=true;return 0;}catch(...){return -3;}
}
int32_t DF_CALL df_enable_mixed_direction_recovery(DFWorld* w){if(w)w->schedulerGeneration.invalidate();
 if(!w)return -1;if(w->mixedDirectionRecovery)return 0;if(!w->saturatedHorizontalRecovery||w->terrainAccessDig.wall>=0)return -2;
 try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,195,0,0,0});}w->mixedDirectionRecovery=true;return 0;}catch(...){return -3;}
}
int32_t DF_CALL df_enable_saturated_horizontal_recovery(DFWorld* w){if(w)w->schedulerGeneration.invalidate();
 if(!w)return -1;if(w->saturatedHorizontalRecovery)return 0;if(!w->multistageDownwardRecovery||w->terrainAccessDig.wall>=0)return -2;
 try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,194,0,0,0});}w->saturatedHorizontalRecovery=true;return 0;}catch(...){return -3;}
}
int32_t DF_CALL df_enable_multistage_downward_recovery(DFWorld* w){if(w)w->schedulerGeneration.invalidate();
 if(!w)return -1;if(w->multistageDownwardRecovery)return 0;if(!w->capacityAwareTerrainRecovery||w->terrainAccessDig.wall>=0)return -2;
 try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,193,0,0,0});}w->multistageDownwardRecovery=true;return 0;}catch(...){return -3;}
}
int32_t DF_CALL df_enable_capacity_aware_terrain_recovery(DFWorld* w){if(w)w->schedulerGeneration.invalidate();
 if(!w)return -1;if(w->capacityAwareTerrainRecovery)return 0;if(!w->downwardTerrainRecovery||w->terrainAccessDig.wall>=0)return -2;
 try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,192,0,0,0});}w->capacityAwareTerrainRecovery=true;return 0;}catch(...){return -3;}
}
int32_t DF_CALL df_enable_downward_terrain_recovery(DFWorld* w){if(w)w->schedulerGeneration.invalidate();
 if(!w)return -1;if(w->downwardTerrainRecovery)return 0;if(!w->geologicalDegradation||w->terrainAccessDig.wall>=0)return -2;
 try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,191,0,0,0});}w->downwardTerrainRecovery=true;return 0;}catch(...){return -3;}
}
int32_t DF_CALL df_enable_geological_degradation(DFWorld* w){if(w)w->schedulerGeneration.invalidate();
 if(!w)return -1;if(w->geologicalDegradation)return 0;if(!w->generalizedFrontierRecovery||!w->coupledHeat||!w->phaseEnabled)return -2;
 try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,190,0,0,0});}w->geologicalDegradation=true;return 0;}catch(...){return -3;}
}
int32_t DF_CALL df_cancel_terrain_access_project(DFWorld* w){if(w)w->schedulerGeneration.invalidate();
 if(!w)return -1;if(!w->exclusiveTerrainRecovery)return -2;if(w->terrainAccessDig.wall<0&&w->pinnedTerrainKit<0&&w->deferredTerrainKit<0&&w->secondaryTerrainDig.wall<0&&w->secondaryPinnedKit<0&&w->secondaryDeferredKit<0)return 0;
 try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,184,0,0,0});}w->terrainAccessDig={};w->pinnedTerrainKit=w->deferredTerrainKit=-1;w->terrainGoalMisses=w->deferredTerrainSearches=0;w->secondaryTerrainDig={};w->secondaryPinnedKit=w->secondaryDeferredKit=-1;w->secondaryMisses=w->secondarySearches=0;return 0;}catch(...){return -3;}
}

extern "C++" {
// Conservative retirement: a recovery demand anywhere in the registered spans
// keeps temporary destinations alive. Never remove an occupied or reserved cell.
// This commit is non-allocating; derived indexes are invalidated, not rebuilt.
static bool retire_clearance(DFWorld* w){
 if(!w->clearanceLifecycle||w->autonomousClearance.empty()||(!w->perProjectClearance&&w->salvageProject.lower>=0))return false;
 if(!w->perProjectClearance)for(auto e:w->bridgePlans){int stride=0,length=0;if(!w->bridge_geometry(e.first,e.second,stride,length))return false;
  for(int a=e.first;a<=e.second;a+=stride){int below=w->neighbors(a)[4];
   if((a!=e.first&&a!=e.second&&(w->constructed_surface(a)!=13||w->destroyedSurfaces.count(a)))||w->destroyedColumns.count(below)||w->pendingInfrastructureRepair.count(a)||w->pendingInfrastructureRepair.count(below))return false;
  }
 }
 for(int a:w->autonomousClearance){
  if(w->perProjectClearance&&!w->clearance_complete(a))continue;
  if(!w->structuralStockpiles.count(a)||a==w->kitchen||w->structuralWorkshops.count(a)||w->construction_owned(a)||w->salvage_reserved(a)||w->itemsByTile.count(a))continue;
  bool busy=false;for(const auto& d:w->dwarves)if(d.health&&w->index(d.x,d.y,d.z)==a)busy=true;
  // Source reservations and multi-input held resources may not be represented by freeStockpiles.
  for(const auto& v:w->items)if((v.state==1||v.state==2||v.state==9||v.state==13)&&(v.tile==a||v.destination==a))busy=true;
  if(busy)continue;
  w->freeStockpiles.erase(a);w->structuralStockpiles.erase(a);w->autonomousClearance.erase(a);w->clearanceOwners.erase(a);
  w->destinationIndexValid=false;w->clearanceIndexValid=false;w->structural_restart();return true;
 }
 return false;
}
static bool provision_clearance(DFWorld* w,int target,int span){
 auto safe=[&](int a,int b){std::vector<int> path;DFRouteStats stats{};return !w->safe_route(a,b,4096,path,stats,true);};
 auto stage_ok=[&](int a){return w->salvage_open(a)&&!w->tiles[a].stairs&&!w->construction_owned(a)&&!w->structuralStockpiles.count(a)&&!w->structuralWorkshops.count(a)&&!w->builtKits.count(a)&&!w->constructed_surface(a)&&!w->bridge_footprint(a)&&!w->itemsByTile.count(a)&&!w->salvage_reserved(a)&&w->walkable(a)&&w->staircase_supported(a);};
  auto blockers=w->itemsByTile.find(target);if(blockers==w->itemsByTile.end())return false;
  bool loose=false;for(int id:blockers->second)if(w->items[id].state==0&&!w->unsafe_item_source(id)){loose=true;break;}
  if(!loose)return false; // Existing clearance haul already owns all movable blockers.
  for(int dest:w->freeStockpiles)if(!w->clearance_complete(dest)&&dest!=w->kitchen&&!w->structuralWorkshops.count(dest)&&!w->construction_owned(dest)&&w->walkable(dest)&&w->salvage_open(dest)&&safe(target,dest))return false;
  int recycle=-1;
  if(w->clearanceLifecycle&&w->autonomousClearance.size()>=DFWorld::clearancePileLimit){
   if(!w->exhaustionRecovery)return false;
   // Exchange only an idle, unreachable cell owned by a different span.
   for(auto owner:w->clearanceOwners){if(owner.second<0||owner.second==span||!w->clearance_idle(owner.first)||!w->freeStockpiles.count(owner.first)||safe(target,owner.first))continue;
    // Never exchange capacity that can serve a currently published clearance job.
    // This prevents two disconnected spans from repeatedly stealing useful cells.
    if(w->fairClearanceRecovery){bool useful=false;for(auto ct:w->constructionTargets){
     auto job=w->structuralWorkshops.find(ct.first);if(job==w->structuralWorkshops.end()||!job->second.orders||!w->construction_terrain_clear(ct.first))continue;
     auto at=w->itemsByTile.find(ct.second);if(at==w->itemsByTile.end())continue;
     for(int id:at->second)if(w->items[id].state==0&&!w->unsafe_item_source(id)&&safe(ct.second,owner.first)){useful=true;break;}
     if(useful)break;
    }if(useful)continue;}
    recycle=owner.first;break;}
   if(recycle<0)return false;
  }
  auto q=w->pos(target);
  bool crossBlocker=false;
  if(w->crossClaimRecovery&&w->bridge_column_site(target)){int stage=w->reconstruction_stage(target);for(int id:blockers->second)if(w->items[id].state==0&&w->items[id].type==4&&w->bridge_provenance_kit_blocked(id,stage)){crossBlocker=true;break;}}
  // Prefer non-structural ground. Only in the new mode, if it is exhausted,
  // borrow unused prospective support ground of another span. Never use an
  // actual column, repair claim, published staging site or construction target.
  for(int tier=0;tier<(crossBlocker?2:1);++tier)
  for(int radius=1;radius<=(w->crossClaimRecovery?16:4);++radius)for(int dy=-radius;dy<=radius;++dy)for(int dx=-radius;dx<=radius;++dx){
   if(std::abs(dx)+std::abs(dy)!=radius)continue;
   int dest=w->index(q[0]+dx,q[1]+dy,q[2]);
   if(!stage_ok(dest))continue;
   bool prospective=w->bridge_column_site(dest);
   if(prospective!=bool(tier))continue;
   if(prospective){
    if(w->columnKits.count(dest)||w->destroyedColumns.count(dest)||w->pendingInfrastructureRepair.count(dest)||w->completed_column(dest))continue;
    int upper=w->neighbors(dest)[5],stride=0,length=0;
    if(w->bridge_geometry(span,w->bridgePlans.at(span),stride,length)&&upper>=span&&upper<=w->bridgePlans.at(span)&&(upper-span)%stride==0)continue;
   }
   if(!safe(target,dest))continue;
   auto inserted=w->structuralStockpiles.insert(dest);if(!inserted.second)continue;
   try{if(w->clearanceLifecycle)w->autonomousClearance.insert(dest);if(w->perProjectClearance)w->clearanceOwners.emplace(dest,span);w->free_destination_insert(dest);}catch(...){w->autonomousClearance.erase(dest);w->clearanceOwners.erase(dest);w->structuralStockpiles.erase(inserted.first);throw;}
   if(recycle>=0){w->freeStockpiles.erase(recycle);w->structuralStockpiles.erase(recycle);w->autonomousClearance.erase(recycle);w->clearanceOwners.erase(recycle);w->destinationIndexValid=false;w->clearanceIndexValid=false;}
   w->structural_restart();return true;
  }
  return false;
 }
// Only idle autonomous cells or cells containing a single unreserved stored
// ore item are eligible. Never repurpose user storage or industrial inputs.
static bool stair_reclaimable(const DFWorld* w,int a){
 if(!w->autonomousClearance.count(a)||!w->structuralStockpiles.count(a)||a==w->kitchen||w->structuralWorkshops.count(a)||w->construction_owned(a)||w->salvage_reserved(a)||w->bridge_column_site(a))return false;
 for(const auto& d:w->dwarves)if(d.health&&w->index(d.x,d.y,d.z)==a)return false;
 for(const auto& v:w->items)if((v.state==1||v.state==2||v.state==9||v.state==13)&&(v.tile==a||v.destination==a))return false;
 auto at=w->itemsByTile.find(a);if(at==w->itemsByTile.end())return w->clearance_idle(a);
 if(at->second.size()!=1)return false;int id=*at->second.begin();const auto& v=w->items[id];
 // Ore is never a bridge kit; the generic predicate at staging -1 only
 // additionally screens exclusive terrain-project ownership for type 2.
 return v.type==2&&v.state==3&&!v.worker&&w->materialAvailable[2].count(id)&&!w->unsafe_item_source(id)&&!w->terrain_project_kit(id);
}
static void erase_stair_clearance(DFWorld* w,int a){
 w->freeStockpiles.erase(a);w->structuralStockpiles.erase(a);w->autonomousClearance.erase(a);w->clearanceOwners.erase(a);
 w->destinationIndexValid=false;w->clearanceIndexValid=false;w->pendingFreeValid=false;w->workshopComponentValid=false;
}
// Scoped publication / reservation rollback, not whole-tick rollback.
struct StairOrePlan {int worker=-1,dest=-1,recycle=-1;bool create=false;};
// All potentially allocating route/support preparation precedes publication.
// Only derived topology/support caches can change during this search.
static bool plan_stair_ore(DFWorld* w,const std::array<int,3>& cells,int source,int span,StairOrePlan& plan){
 auto in_footprint=[&](int a){return std::find(cells.begin(),cells.end(),a)!=cells.end();};
 auto safe=[&](int a,int b){std::vector<int> path;DFRouteStats stats{};return !w->safe_route(a,b,4096,path,stats,true);};
 auto& [worker,dest,recycle,create]=plan;
 {
  for(size_t i=0;i<w->dwarves.size();++i){auto& d=w->dwarves[i];if(!d.health||w->hauling[i]>=0||w->tasks[i].target>=0||w->building[i]>=0||w->nutrition[i]>=0||(w->burial&&w->burial->buried(d.id))||w->demolition_rescue_reserved(d.id))continue;if(safe(w->index(d.x,d.y,d.z),source)){worker=int(i);break;}}
  if(worker<0)return false;
  for(int a:w->freeStockpiles){if(in_footprint(a)||a==w->kitchen||w->structuralWorkshops.count(a)||w->construction_owned(a)||w->itemsByTile.count(a)||!w->walkable(a)||!w->salvage_open(a)||w->salvage_reserved(a)||w->clearance_complete(a)||!safe(source,a))continue;dest=a;break;}
  if(dest<0){
   auto p=w->pos(source);for(int tier=0;tier<2&&dest<0;++tier)for(int radius=1;radius<=16&&dest<0;++radius)for(int dy=-radius;dy<=radius&&dest<0;++dy)for(int dx=-radius;dx<=radius;++dx){if(std::abs(dx)+std::abs(dy)!=radius)continue;int a=w->index(p[0]+dx,p[1]+dy,p[2]);
    if(a<0||in_footprint(a)||!w->salvage_open(a)||!w->walkable(a)||!w->staircase_supported(a)||w->tiles[a].stairs||w->structuralStockpiles.count(a)||w->structuralWorkshops.count(a)||w->construction_owned(a)||w->itemsByTile.count(a)||w->builtKits.count(a)||w->constructed_surface(a)||w->bridge_footprint(a)||w->salvage_reserved(a)||w->bridge_column_site(a)!=bool(tier))continue;
    if(tier&&(w->columnKits.count(a)||w->destroyedColumns.count(a)||w->pendingInfrastructureRepair.count(a)||w->completed_column(a)))continue;
    if(!safe(source,a))continue;dest=a;break;
   }
   if(dest<0)return false;create=true;
   if(w->autonomousClearance.size()>=DFWorld::clearancePileLimit){
    for(int a:cells)if(w->autonomousClearance.count(a)&&w->clearance_idle(a)){recycle=a;break;}
    if(recycle<0)for(auto o:w->clearanceOwners){int a=o.first;if(o.second<0||o.second==span||in_footprint(a)||!w->clearance_idle(a)||safe(source,a))continue;bool useful=false;for(auto ct:w->constructionTargets){if(!w->construction_items_clear(ct.first)&&w->construction_terrain_clear(ct.first)&&safe(ct.second,a)){useful=true;break;}}if(!useful){recycle=a;break;}}
    if(recycle<0)return false;
   }
  }
 }
 return true;
}
// Preallocate at most three authoritative nodes in same-allocator containers.
// The destination is immediately reserved; it never needs a free-pile node.
// Ordinary reservation invalidates the derived free/material/workshop indexes.
static void publish_stair_ore(DFWorld* w,int material,const StairOrePlan& p,std::set<int>& stock,std::set<int>& clearance,std::map<int,int>& owners) noexcept {
 if(p.create){
  if(p.recycle>=0)erase_stair_clearance(w,p.recycle);
  w->structuralStockpiles.insert(stock.extract(p.dest));
  w->autonomousClearance.insert(clearance.extract(p.dest));
  w->clearanceOwners.insert(owners.extract(p.dest));
 }
 w->commit_single_reservation(size_t(p.worker),material,p.dest);
 w->structural_restart();
}
static bool reclaim_stair_footprint_candidate(DFWorld* w,int lower,int first,int second,std::array<int,2> kits,int span){
 std::array<int,3> cells{lower,first,second};
 int source=-1,material=-1;bool any=false;
 for(int a:cells)if(w->structuralStockpiles.count(a)){if(!stair_reclaimable(w,a))return false;any=true;auto at=w->itemsByTile.find(a);if(at!=w->itemsByTile.end()&&source<0){source=a;material=*at->second.begin();}}
 if(!any)return false;
 if(source>=0){
  StairOrePlan p;if(!plan_stair_ore(w,cells,source,span,p))return false;
  if(p.create){if(p.recycle>=0)erase_stair_clearance(w,p.recycle);w->structuralStockpiles.insert(p.dest);w->autonomousClearance.insert(p.dest);w->clearanceOwners.emplace(p.dest,span);w->free_destination_insert(p.dest);}
  w->commit_single_reservation(size_t(p.worker),material,p.dest);w->structural_restart();return true;
 }
  for(int a:cells)if(w->autonomousClearance.count(a))erase_stair_clearance(w,a);
  int rc=designate_construction_pair(w,lower,first,8);if(rc==-3)throw std::bad_alloc();if(rc)return false;
  w->salvageProject={lower,first,second,kits[0],kits[1],span};w->salvageCursor=span;return true;
}
// The empty footprint has already passed the complete ownership screen.
// Validate as though its autonomous stockpiles were removed, without removing
// anything before every authoritative publication record has been allocated.
static bool publish_empty_stair(DFWorld* w,const std::array<int,3>& cells,std::array<int,2> kits,int span){
 const int lower=cells[0],first=cells[1],second=cells[2];
 std::map<int,int> targets;
 std::map<int,DFWorld::StructuralWorkshop> jobs;
 std::set<int> stock,free;
 try{
  if(construction_pair_preflight(w,lower,first,8,false,true))return false;
  if(w->constructionTargets.count(first)||w->structuralWorkshops.count(first))return false;
  if(w->recording&&w->journal.size()>=1000000)return false;
  targets.emplace(first,lower);jobs.emplace(first,DFWorld::StructuralWorkshop{8,1});
  stock.insert(first);free.insert(first);
  if(w->recording)w->journal.reserve(w->journal.size()+1);
  // Normal activation/load already reserves the full history capacity.
  // Preserve the no-allocation guarantee even for a reduced-capacity world.
  if(w->structuralHistory&&w->structuralEvents.size()<DFWorld::historyLimit&&w->structuralEvents.capacity()<DFWorld::historyLimit)
   w->structuralEvents.reserve(DFWorld::historyLimit);
 }catch(...){w->reservation_preflight_failed();throw;}
 // Commit boundary: integer-key node transfers, erasures, fixed records
 // and pre-reserved vector appends only. No derived cache inserts.
 for(int a:cells)if(w->autonomousClearance.count(a))erase_stair_clearance(w,a);
 w->constructionTargets.insert(targets.extract(first));
 w->structuralWorkshops.insert(jobs.extract(first));
 w->structuralStockpiles.insert(stock.extract(first));
 w->freeStockpiles.insert(free.extract(first));
 // Retain the frozen within-tick ordinal snapshot. Force authoritative
 // membership reconstruction at the next scheduling boundary.
 w->pendingMembershipFull=true;
 w->pending_membership_changed(first);
 w->extendedCrafting=true;w->structural_restart();
 w->history_event(1,lower,8,0);
 if(w->recording)w->journal.push_back({w->s.tick,84,lower,first,8});
 w->salvageProject={lower,first,second,kits[0],kits[1],span};w->salvageCursor=span;
 return true;
}
// Both occupied and empty footprint reclamation now use preallocated publication.
static bool reclaim_stair_footprint(DFWorld* w,int lower,int first,int second,std::array<int,2> kits,int span){
 // Reject empty footprints and player-owned stockpiles without allocating a
 // rollback image. Ownership is authoritative and cannot change between this
 // read-only screen and the isolated candidate in this single-threaded tick.
 bool occupied=false;int source=-1,material=-1;
 const std::array<int,3> cells{lower,first,second};
 for(int a:cells)if(w->structuralStockpiles.count(a)){
  // All eligibility checks here are read-only and allocation-free. Keep
  // candidate validation as a defensive second screen.
  if(!stair_reclaimable(w,a))return false;
  occupied=true;
  auto at=w->itemsByTile.find(a);if(source<0&&at!=w->itemsByTile.end()){source=a;material=*at->second.begin();}
 }
 if(!occupied)return false;
 if(source>=0){
  StairOrePlan p;
  std::set<int> stock,clearance;std::map<int,int> owners;
  try{
   if(!plan_stair_ore(w,cells,source,span,p))return false;
   if(p.create){stock.insert(p.dest);clearance.insert(p.dest);owners.emplace(p.dest,span);}
  }catch(...){w->reservation_preflight_failed();throw;}
  publish_stair_ore(w,material,p,stock,clearance,owners);
  return true;
 }
 return publish_empty_stair(w,cells,kits,span);
}
// One-level access through existing open shafts. Ordinary construction owns kits.
static void schedule_salvage_access(DFWorld* w){
 if(!w->automaticSalvageAccess)return;
 if(!w->managedSalvageProjects)for(auto e:w->constructionTargets){const auto& job=w->structuralWorkshops.at(e.first);
  if(!job.orders)continue;
  if(w->salvage_ledge_geometry(e.second,e.first,job.recipe))return;
  if(job.recipe==9){int below=w->neighbors(e.second)[4];for(auto lower:w->constructionTargets)if(lower.second==below&&w->salvage_ledge_geometry(below,lower.first,w->structuralWorkshops.at(lower.first).recipe))return;}
 }
 auto free_site=[&](int a){return w->salvage_open(a)&&!w->tiles[a].stairs&&!w->construction_owned(a)&&
  !w->structuralStockpiles.count(a)&&!w->structuralWorkshops.count(a)&&!w->builtKits.count(a)&&
  !w->constructed_surface(a)&&!w->bridge_footprint(a)&&!w->itemsByTile.count(a)&&!w->salvage_reserved(a);};
 auto stage_ok=[&](int a){return free_site(a)&&w->walkable(a)&&w->staircase_supported(a);};
 auto safe=[&](int a,int b){std::vector<int> path;DFRouteStats stats{};return !w->safe_route(a,b,4096,path,stats,true);};
 auto spare=[&](int stage){unsigned found=0;for(int id:w->materialAvailable[4]){
  if(!w->bridge_kit_for_other_job(id,stage)&&!w->unsafe_item_source(id)&&safe(w->items[id].tile,stage))if(++found==2)break;
 }return found;};
 auto select=[&](int stage,int other){std::array<int,2> kits{-1,-1};int count=0;
  for(int id:w->materialAvailable[4])if(!w->bridge_kit_for_other_job(id,stage)&&!w->unsafe_item_source(id)&&safe(w->items[id].tile,stage)&&(other<0||safe(w->items[id].tile,other))){kits[count++]=id;if(count==2)break;}return kits;};
 auto reachable=[&](int stage){for(const auto& d:w->dwarves){if(!d.health||(w->burial&&w->burial->buried(d.id)))continue;
  int a=w->index(d.x,d.y,d.z);if(!w->demolition_rescue_reserved(d.id)&&safe(a,stage))return true;}return false;};
 if(w->managedSalvageProjects&&w->salvageProject.lower>=0){
  auto p=w->salvageProject;int upper=w->neighbors(p.lower)[5];bool bottom=w->bottomUpRecovery&&w->pos(p.second)[2]==w->pos(p.lower)[2];
  auto live=[&](int a,int recipe){auto k=w->builtKits.find(a);return k!=w->builtKits.end()&&!k->second.destroyed&&w->tiles[a].stairs==recipe-6;};
  auto pending=[&](int stage,int target,int recipe){auto e=w->constructionTargets.find(stage);auto j=w->structuralWorkshops.find(stage);return e!=w->constructionTargets.end()&&e->second==target&&j!=w->structuralWorkshops.end()&&j->second.recipe==recipe&&j->second.orders;};
  auto usable=[&](int stage,int id){if(id<0)return false;const auto& v=w->items[id];return v.state!=4&&!w->unsafe_item_source(id)&&reachable(stage)&&safe(v.tile,stage);};
  auto cancel_unchecked=[&](){
    if(w->accessReassignment){for(int slot=0;slot<2;++slot){int id=slot?p.kit2:p.kit1,stage=slot?p.second:p.first;if(id<0)continue;const auto& v=w->items[id];if((v.state==1||v.state==2)&&v.destination==stage&&v.worker>0)w->cancelledAccessHauls[slot]={id,v.worker,w->s.tick};}}
    // Modern managed salvage cancels its published members as a group
    // inside the existing outer transaction. Preserve legacy per-member
    // discovery for historical worlds without transactional salvage.
    if(w->transactionalSupportSalvage){
     int targets[2];size_t count=0;
     for(auto a:{std::make_tuple(p.first,p.lower,8),std::make_tuple(p.second,upper,9)})
      if(pending(std::get<0>(a),std::get<1>(a),std::get<2>(a)))targets[count++]=std::get<1>(a);
     int rc=abandon_group_unchecked(w,targets,count);if(rc==-3)throw std::bad_alloc();if(rc)return;
    }else for(auto a:{std::make_tuple(p.first,p.lower,8),std::make_tuple(p.second,upper,9)}){
     if(!pending(std::get<0>(a),std::get<1>(a),std::get<2>(a)))continue;auto q=w->pos(std::get<1>(a));int rc=abandon_construction_unchecked(w,q[0],q[1],q[2]);if(rc==-3)throw std::bad_alloc();if(rc)return;
    }
    w->salvageProject={};};
  auto cancel=[&](){
   if(!w->transactionalSupportSalvage){cancel_unchecked();return;}
   DFWorld backup(*w);prepare_lifecycle_rollback(backup,w);
   try{cancel_unchecked();if(w->salvageProject.lower>=0)*w=std::move(backup);}
   catch(...){*w=std::move(backup);throw;}
  };
  if(live(p.lower,8)&&live(upper,9)){w->salvageProject={};return;}
  if(w->bridge_intent(p.span)!=0||!w->salvage_open(p.lower)||!w->staircase_supported(p.lower)){cancel();return;}
  // Retarget an unpublished upper ledge without abandoning the lower job.
  // Route checks precede the non-allocating field commit.
  if(!bottom&&w->resilientSalvageProjects&&(live(p.lower,8)||(pending(p.first,p.lower,8)&&w->salvage_ledge_safe(p.lower,p.first)&&usable(p.first,p.kit1)))&&!pending(p.second,upper,9)&&
      (!stage_ok(p.second)||!usable(p.second,p.kit2))){
   auto ns=w->neighbors(upper);int replacement=-1;
   for(int k=0;k<4;++k){int a=ns[k];if(a==p.first||a==p.second||!stage_ok(a)||!usable(a,p.kit2))continue;
    if(!live(p.lower,8)&&!w->connected(p.first,a))continue;
    auto span=w->bridgePlans.at(p.span);if(!w->connected(a,p.span)&&!w->connected(a,span))continue;
    replacement=a;break;}
   if(replacement>=0){w->salvageProject.second=replacement;return;}
  }
  if(!live(p.lower,8)){
   if(!pending(p.first,p.lower,8)||!w->salvage_ledge_safe(p.lower,p.first)||!stage_ok(p.second)||!usable(p.first,p.kit1)||!usable(p.second,p.kit2)){cancel();return;}
   return;
  }
  if(pending(p.second,upper,9)){
   // Move the published job and its exclusive reservation together.
   if(!bottom&&w->accessReassignment&&(!w->salvage_open(p.second)||!w->walkable(p.second)||!w->staircase_supported(p.second)||!usable(p.second,p.kit2))&&w->construction_terrain_clear(p.second)){
    auto& item=w->items[p.kit2];int owner=-1;for(size_t i=0;i<w->hauling.size();++i)if(w->hauling[i]==p.kit2&&item.destination==p.second)owner=int(i);
    for(int a:w->neighbors(upper)){if(a<0||a==p.second||a==p.first||w->pos(a)[2]!=w->pos(upper)[2]||!stage_ok(a)||!usable(a,p.kit2))continue;
     if(owner>=0){const auto& d=w->dwarves[owner];if(!safe(w->index(d.x,d.y,d.z),item.state==1?item.tile:a)||(w->exhaustionRecovery&&item.state==1&&!safe(item.tile,a)))continue;}
     else if(!w->freeStockpiles.count(p.second))continue;
     // Preallocate before transferring the authoritative map/set nodes.
     if(owner<0)w->free_destination_insert(a);
     w->free_destination_erase(p.second);
     auto stock=w->structuralStockpiles.extract(p.second);stock.value()=a;w->structuralStockpiles.insert(std::move(stock));
     auto job=w->structuralWorkshops.extract(p.second);job.key()=a;job.mapped().progress=0;w->structuralWorkshops.insert(std::move(job));
     auto mapping=w->constructionTargets.extract(p.second);mapping.key()=a;w->constructionTargets.insert(std::move(mapping));
     if(owner>=0){item.destination=a;w->logistics[owner].destination=a;w->logistics[owner].updated=w->s.tick;w->routes[owner].reset();}
     w->salvageProject.second=a;w->pending_membership_changed(p.second);w->pending_membership_changed(a);w->pendingSupport.erase(p.second);w->destinationIndexValid=false;w->clearanceIndexValid=false;return;
    }
   }
   if(!w->salvage_open(p.second)||!w->walkable(p.second)||!w->staircase_supported(p.second)||!w->construction_terrain_clear(p.second)||!usable(p.second,p.kit2)){cancel();return;}
   return;
  }
  if(!free_site(upper)||!stage_ok(p.second)||!usable(p.second,p.kit2)){cancel();return;}
  int rc=designate_construction_pair(w,upper,p.second,9,bottom);if(rc==-3)throw std::bad_alloc();if(rc)cancel();return;
 }
 // Clearance capacity is not a connectivity failure. Publish a grounded,
 // empty ordinary stockpile through the authoritative destination indexes.

 auto start=w->managedSalvageProjects?w->bridgePlans.upper_bound(w->salvageCursor):w->bridgePlans.begin();
 if(start==w->bridgePlans.end())start=w->bridgePlans.begin();
 auto it=start;for(size_t ordinal=0;ordinal<w->bridgePlans.size();++ordinal){auto span=*it;if(++it==w->bridgePlans.end())it=w->bridgePlans.begin();if(w->bridge_intent(span.first)!=0)continue;int stride=0,length=0;if(!w->bridge_geometry(span.first,span.second,stride,length))continue;
  std::vector<int> demands;for(int site=span.first+stride;site<span.second;site+=stride)demands.push_back(site);
  if(w->managedSalvageProjects)for(int deck=span.first;deck<=span.second;deck+=stride){int site=w->neighbors(deck)[4];if(site>=0&&(w->destroyedColumns.count(site)||(w->transactionalSupportSalvage&&w->pendingInfrastructureRepair.count(site)&&w->reconstruction_stage(site)>=0&&w->structuralWorkshops.at(w->reconstruction_stage(site)).recipe==14)))demands.push_back(site);}
  // In a cascade, support repair can be the prerequisite for every deck job.
  // Keep deterministic span order, but consider its support demands first.
  if(w->cascadingBridgeRecovery)std::rotate(demands.begin(),demands.begin()+length-1,demands.end());
  // A blocked support can require clearance even when its own original kit
  // is stranded elsewhere. Clear prerequisites independently of kit access.
  if(w->componentBridgeRecovery)for(int site:demands){
   int stage=w->reconstruction_stage(site);if(stage<0||w->construction_items_clear(stage)||!w->construction_terrain_clear(stage))continue;
   if(!reachable(site))continue;
   if(provision_clearance(w,site,span.first)){w->salvageCursor=span.first;return;}
  }
  for(int site:demands){int id=-1;
   auto pending=w->pendingInfrastructureRepair.find(site);if(pending!=w->pendingInfrastructureRepair.end())id=pending->second;
   else if(w->destroyedSurfaces.count(site)){auto k=w->surfaceKits.find(site);if(k!=w->surfaceKits.end())id=k->second;}
   else if(w->managedSalvageProjects&&w->destroyedColumns.count(site)){auto k=w->columnKits.find(site);if(k!=w->columnKits.end())id=k->second;}
   if(id<0)continue;const auto& item=w->items[id];if((item.state!=0&&item.state!=3)||w->unsafe_item_source(id))continue;
   auto p=w->pos(item.tile),deck=w->pos(span.first);if(p[2]+1!=deck[2]||!w->salvage_open(item.tile))continue;
   bool support=w->transactionalSupportSalvage&&w->bridge_column_site(site)&&(w->destroyedColumns.count(site)||(w->reconstruction_stage(site)>=0&&w->structuralWorkshops.at(w->reconstruction_stage(site)).recipe==14));
   int repairStage=support?w->reconstruction_stage(site):-1;
   bool served=false;for(const auto& d:w->dwarves){if(!d.health||(w->burial&&w->burial->buried(d.id)))continue;int a=w->index(d.x,d.y,d.z);
    if(w->connected(a,item.tile)&&(support?(repairStage>=0&&w->connected(a,repairStage)):((w->bottomUpRecovery&&w->reconstruction_stage(site)>=0)?w->connected(a,w->reconstruction_stage(site)):(w->connected(a,span.first)||w->connected(a,span.second)))))served=true;}
   // An isolated worker below a collapsed span may reach the kit and repair
   // stage but cannot clear a blocked target without a reachable stockpile.
   if(served&&w->clearanceAwareRecovery){
    // A reachable worker and kit do not need another staircase merely because
    // clearance destinations are busy. Provision at most one cell per pass.
    int stage=w->reconstruction_stage(site);
    if(stage>=0&&!w->construction_items_clear(stage)&&w->construction_terrain_clear(stage)){
     if(provision_clearance(w,site,span.first)){if(w->fairClearanceRecovery)w->salvageCursor=span.first;return;}
    }
   }else if(served&&w->cascadingBridgeRecovery&&support&&repairStage>=0&&!w->construction_items_clear(repairStage)){
    served=false;
    for(int dest:w->structuralStockpiles){if(w->structuralWorkshops.count(dest)||w->construction_owned(dest)||!w->freeStockpiles.count(dest)||!w->walkable(dest)||w->unsafe_heat(dest))continue;
     if(safe(site,dest)){served=true;break;}}
   }
   if(served)continue;
   struct ReclaimCandidate{int cost,lower,first,second;std::array<int,2> kits;};std::vector<ReclaimCandidate> reclaim;
   auto potential=[&](int a){if(free_site(a))return true;return w->saturatedStairRecovery&&w->salvage_open(a)&&!w->tiles[a].stairs&&!w->builtKits.count(a)&&!w->constructed_surface(a)&&!w->bridge_footprint(a)&&stair_reclaimable(w,a);};
   for(int dy=-4;dy<=4;++dy)for(int dx=-4;dx<=4;++dx){if(std::abs(dx)+std::abs(dy)>4)continue;
    int lower=w->index(p[0]+dx,p[1]+dy,p[2]);if(lower<0||!w->salvage_open(lower)||!safe(lower,item.tile)||!w->staircase_supported(lower)||(support&&repairStage>=0&&!safe(lower,repairStage)))continue;
    int upper=w->neighbors(lower)[5];if(!free_site(upper))continue;
    auto ns=w->neighbors(upper);auto kit=w->builtKits.find(lower);
    if(w->bottomUpRecovery&&free_site(lower)){
     int repair=w->reconstruction_stage(site);bool exit=false;
     for(int a:ns)if(a>=0&&w->pos(a)[2]==deck[2]&&w->walkable(a)&&w->salvage_open(a)&&
       (repair>=0?safe(a,repair):(safe(a,span.first)||safe(a,span.second)))){exit=true;break;}
     if(exit){auto low=w->neighbors(lower);for(int k=0;k<4;++k){int a=low[k];if(!stage_ok(a)||!reachable(a)||!safe(a,lower))continue;
      for(int j=0;j<4;++j){int b=low[j];if(j==k||!stage_ok(b)||!safe(a,b))continue;auto kits=select(a,b);if(kits[1]<0)continue;
       int rc=designate_construction_pair(w,lower,a,8);if(rc==-3)throw std::bad_alloc();if(!rc){w->salvageProject={lower,a,b,kits[0],kits[1],span.first};w->salvageCursor=span.first;return;}}
     }}
    }
    if(w->saturatedStairRecovery&&potential(lower)){
     int repair=w->reconstruction_stage(site);bool exit=false;for(int a:ns)if(a>=0&&w->pos(a)[2]==deck[2]&&w->walkable(a)&&w->salvage_open(a)&&(repair>=0?safe(a,repair):(safe(a,span.first)||safe(a,span.second)))){exit=true;break;}
     if(exit){auto low=w->neighbors(lower);for(int k=0;k<4;++k){int a=low[k];if(!potential(a)||!w->walkable(a)||!w->staircase_supported(a)||!reachable(a)||!safe(a,lower))continue;
      for(int j=0;j<4;++j){int b=low[j];if(j==k||!potential(b)||!w->walkable(b)||!w->staircase_supported(b)||!safe(a,b))continue;auto kits=select(a,b);if(kits[1]<0)continue;
       int cost=0,owned=0;for(int t:{lower,a,b})if(w->autonomousClearance.count(t)){++owned;cost+=w->itemsByTile.count(t)?10:1;}if(owned)reclaim.push_back({cost,lower,a,b,kits});
      }
     }}
    }
    if(kit!=w->builtKits.end()&&!kit->second.destroyed&&DFWorld::stair_up(w->tiles[lower].stairs)){
     for(int k=0;k<4;++k){int a=ns[k];if(stage_ok(a)&&reachable(a)&&spare(a)&&
        (support||w->connected(a,span.first)||w->connected(a,span.second))){auto kits=w->managedSalvageProjects?select(a,-1):std::array<int,2>{-1,-1};if(w->managedSalvageProjects&&kits[0]<0)continue;
         int rc=designate_construction_pair(w,upper,a,9);if(rc==-3)throw std::bad_alloc();if(!rc){if(w->managedSalvageProjects){w->salvageProject={lower,-1,a,-1,kits[0],span.first};w->salvageCursor=span.first;}return;}}}
    }else if(free_site(lower)){
     for(int k=0;k<4;++k){int a=ns[k];if(!stage_ok(a)||!reachable(a)||spare(a)<2||!w->salvage_ledge_safe(lower,a)||
        (!support&&((w->bottomUpRecovery&&w->reconstruction_stage(site)>=0)?!safe(a,w->reconstruction_stage(site)):(!w->connected(a,span.first)&&!w->connected(a,span.second)))))continue;
      int second=-1;std::array<int,2> kits{-1,-1};for(int j=0;j<4;++j)if(j!=k&&stage_ok(ns[j])&&w->connected(a,ns[j])){
       if(w->managedSalvageProjects){kits=select(a,ns[j]);if(kits[1]<0)continue;}second=ns[j];if(w->managedSalvageProjects)break;}
      if(second<0)continue;int rc=designate_construction_pair(w,lower,a,8,true);if(rc==-3)throw std::bad_alloc();if(!rc){if(w->managedSalvageProjects){w->salvageProject={lower,a,second,kits[0],kits[1],span.first};w->salvageCursor=span.first;}return;}
     }
    }
   }
   if(w->saturatedStairRecovery){std::sort(reclaim.begin(),reclaim.end(),[](const auto& a,const auto& b){return std::tie(a.cost,a.lower,a.first,a.second)<std::tie(b.cost,b.lower,b.first,b.second);});for(auto c:reclaim)if(reclaim_stair_footprint(w,c.lower,c.first,c.second,c.kits,span.first))return;}
  }
 }
}
// One pending segment per span; derived scheduling emits no external command.
static void schedule_bridge_spans(DFWorld* w){
 struct Guard{DFWorld* w;bool old;explicit Guard(DFWorld* p):w(p),old(p->recording){w->recording=false;}~Guard(){w->recording=old;}} guard(w);
 try{schedule_salvage_access(w);for(auto e:w->bridgePlans){int stride=0,length=0;if(w->bridge_intent(e.first)!=0||!w->bridge_geometry(e.first,e.second,stride,length)||w->bridge_pending(e.first,e.second))continue;
  int bestTarget=-1,bestStage=-1,bestDistance=INT_MAX;
  for(int target=e.first+stride;target<e.second;target+=stride){
   if(w->construction_owned(target)||!w->pass(target)||w->tiles[target].stairs||w->tiles[target].water||w->unsafe_heat(target)||!w->infrastructure_supported(target,13))continue;
   for(int stage:{target-stride,target+stride}){
    if(!w->walkable(stage)||w->tiles[stage].stairs||w->structuralStockpiles.count(stage)||w->unsafe_heat(stage))continue;
    if(stage==e.first||stage==e.second){if(!w->bridge_bank(stage)||w->construction_owned(stage))continue;}else if(!w->bridge_deck_stage(target,stage)||!w->bridge_segment_supported(stage))continue;
    for(const auto& d:w->dwarves){if(d.health<=0)continue;int a=w->index(d.x,d.y,d.z);if(!w->connected(a,stage))continue;int distance=w->distance(a,stage);
     if(std::make_tuple(distance,target,stage)<std::make_tuple(bestDistance,bestTarget,bestStage)){bestTarget=target;bestStage=stage;bestDistance=distance;}}
   }
  }
  if(bestTarget>=0){int rc=designate_construction_pair(w,bestTarget,bestStage,13);if(rc==-3)throw std::bad_alloc();}
 }
 retire_clearance(w);
 }catch(...){
  // Connectivity construction can have allocated only part of its derived lattice.
  // Drop that partial cache without allocating; a later retry rebuilds from authority.
  w->portalCandidates.clear();w->local.clear();w->components.clear();w->boundary.clear();w->regions.clear();w->dirtyChunks.clear();w->connectivityDirty=true;
  w->groundCache.clear();w->groundDependents.clear();w->pendingSupport.clear();
  w->destinationIndexValid=false;w->workshopComponentValid=false;w->invalidate_material_index();throw;
 }
}
}
// State 0 active, 1 pause (existing work drains), 2 retire (idle only).
static int set_bridge_intent(DFWorld* w,int lo,int state){
 if(!w||state<0||state>2)return -1;
 auto plan=w->bridgePlans.find(lo);if(!w->automaticBridgeSpans||plan==w->bridgePlans.end())return -2;
 if(w->bridge_intent(lo)==state)return 0;
 if(state==2&&w->bridge_pending(lo,plan->second))return -2;
 try{
  if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.reserve(w->journal.size()+1);}
  if(state)w->bridgeIntent.insert_or_assign(lo,state);else w->bridgeIntent.erase(lo);
  if(w->recording)w->journal.push_back({w->s.tick,158,lo,state,0});return 0;
 }catch(...){return -3;}
}
int32_t DF_CALL df_set_bridge_span_intent(DFWorld* w,int32_t x,int32_t y,int32_t z,int32_t state){if(w)w->schedulerGeneration.invalidate();
 if(!w||state<0||state>2)return -1;int a=w->index(x,y,z);if(a<0)return -1;
 return set_bridge_intent(w,w->bridge_span(a).first,state);
}
int32_t DF_CALL df_get_bridge_span_intent(const DFWorld* w,int32_t x,int32_t y,int32_t z,int32_t* state){
 if(!w||!state)return -1;int a=w->index(x,y,z);if(a<0)return -1;auto e=w->bridge_span(a);if(e.first<0)return 0;*state=w->bridge_intent(e.first);return 1;
}
int32_t DF_CALL df_get_bridge_span(const DFWorld* w,int32_t x,int32_t y,int32_t z,DFPoint* first,DFPoint* last){
 if(!w||!first||!last)return -1;int a=w->index(x,y,z);if(a<0)return -1;auto e=w->bridge_span(a);if(e.first<0)return 0;
 auto p=w->pos(e.first),q=w->pos(e.second);*first={p[0],p[1],p[2]};*last={q[0],q[1],q[2]};return 1;
}
int32_t DF_CALL df_designate_structural_wall(DFWorld* w,int32_t x,int32_t y,int32_t z,int32_t direction){if(w)w->schedulerGeneration.invalidate();return designate_construction(w,x,y,z,direction,7);}
int32_t DF_CALL df_designate_structural_stair(DFWorld* w,int32_t x,int32_t y,int32_t z,int32_t direction,int32_t kind){if(w)w->schedulerGeneration.invalidate();if(kind<1||kind>3)return -1;return designate_construction(w,x,y,z,direction,7+kind);}
int32_t DF_CALL df_designate_structural_infrastructure(DFWorld* w,int32_t x,int32_t y,int32_t z,int32_t direction,int32_t kind){if(w)w->schedulerGeneration.invalidate();if(kind<1||kind>4)return -1;return designate_construction(w,x,y,z,direction,10+kind);}
// Status: 0 absent, 1 pending, 2 completed and locally supported, 3 completed but obstructed/unsupported.
int32_t DF_CALL df_get_structural_infrastructure(const DFWorld* w,int32_t x,int32_t y,int32_t z,int32_t* kind){if(!w||!kind)return -1;int a=w->index(x,y,z);if(a<0)return -1;*kind=0;for(const auto& e:w->constructionTargets){auto ws=w->structuralWorkshops.find(e.first);if(e.second!=a||ws==w->structuralWorkshops.end()||ws->second.recipe<11)continue;int recipe=ws->second.recipe;*kind=recipe-10;if(ws->second.orders)return 1;if(w->surfaceNavigation&&(w->destroyedSurfaces.count(a)||w->destroyedColumns.count(a)))return 3;return w->infrastructure_supported(a,recipe)&&(recipe==14?w->solid(a):w->pass(a))?2:3;}return 0;}
int32_t DF_CALL df_enable_surface_navigation(DFWorld* w){if(w)w->schedulerGeneration.invalidate();if(!w)return -1;if(w->surfaceNavigation)return 0;if(!w->logisticsAudit||w->s.tick!=0)return -2;try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,86,0,0,0});}w->surfaceNavigation=true;w->invalidate_surfaces();return 0;}catch(...){return -3;}}
int32_t DF_CALL df_enable_foundation_support(DFWorld* w){if(w)w->schedulerGeneration.invalidate();if(!w)return -1;if(w->foundationSupport)return 0;if(!w->surfaceGravity||w->s.tick)return -2;try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,88,0,0,0});}w->foundationSupport=true;w->invalidate_surfaces();return 0;}catch(...){return -3;}}
int32_t DF_CALL df_enable_support_graph(DFWorld* w){if(w)w->schedulerGeneration.invalidate();if(!w)return -1;if(w->graphSupport)return 0;if(!w->foundationSupport||w->s.tick)return -2;try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,89,0,0,0});}w->graphSupport=true;w->invalidate_surfaces();return 0;}catch(...){return -3;}}
// Nominal kit-equivalents represented by completed column records (one kit per recipe 14).
// Not an inventory or lifetime salvage ledger: consumed item UIDs are not linked to columns.
int32_t DF_CALL df_enable_structural_debris(DFWorld* w){if(w)w->schedulerGeneration.invalidate();if(!w)return -1;if(w->debrisEnabled)return 0;if(!w->graphSupport||w->s.tick)return -2;try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,90,0,0,0});}w->debrisEnabled=true;return 0;}catch(...){return -3;}}
int32_t DF_CALL df_enable_surface_debris(DFWorld* w){if(w)w->schedulerGeneration.invalidate();if(!w)return -1;if(w->surfaceDebris)return 0;if(!w->debrisEnabled||w->s.tick)return -2;try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,91,0,0,0});}w->surfaceDebris=true;return 0;}catch(...){return -3;}}
int32_t DF_CALL df_enable_debris_impact(DFWorld* w){if(w)w->schedulerGeneration.invalidate();if(!w)return -1;if(w->debrisImpact)return 0;if(!w->surfaceDebris||!w->burialSurvival||!w->rescuePathfinding||w->s.tick)return -2;try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,92,0,0,0});}w->debrisImpact=true;return 0;}catch(...){return -3;}}
int32_t DF_CALL df_enable_flooded_debris_impact(DFWorld* w){if(w)w->schedulerGeneration.invalidate();if(!w)return -1;if(w->floodedDebrisImpact)return 0;if(!w->debrisImpact||!w->unrestrictedFluid||w->s.tick)return -2;try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,93,0,0,0});}w->floodedDebrisImpact=true;return 0;}catch(...){return -3;}}
int32_t DF_CALL df_enable_built_kit_provenance(DFWorld* w){if(w)w->schedulerGeneration.invalidate();if(!w)return -1;if(w->builtKitProvenance)return 0;if(!w->surfaceDebris||w->s.tick)return -2;try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,94,0,0,0});}w->builtKitProvenance=true;return 0;}catch(...){return -3;}}
// 0 absent, 1 embedded, 2 released. UID refers to the original physical item.
int32_t DF_CALL df_enable_staircase_support(DFWorld* w){if(w)w->schedulerGeneration.invalidate();if(!w)return -1;if(w->staircaseSupport)return 0;if(!w->builtKitProvenance||w->s.tick)return -2;try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,95,0,0,0});}w->groundCache.clear();w->groundDependents.clear();w->staircaseSupport=true;return 0;}catch(...){return -3;}}
int32_t DF_CALL df_enable_fair_construction_scheduling(DFWorld* w){if(w)w->schedulerGeneration.invalidate();if(!w)return -1;if(w->fairConstructionScheduling)return 0;if(!w->staircaseSupport||w->s.tick)return -2;try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,96,0,0,0});}w->fairConstructionScheduling=true;return 0;}catch(...){return -3;}}
int32_t DF_CALL df_enable_component_material_scheduling(DFWorld* w){if(w)w->schedulerGeneration.invalidate();if(!w)return -1;if(w->componentMaterialScheduling)return 0;if(!w->fairConstructionScheduling||w->s.tick)return -2;try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,97,0,0,0});}w->componentMaterialScheduling=true;return 0;}catch(...){return -3;}}
int32_t DF_CALL df_enable_indexed_material_scheduling(DFWorld* w){if(w)w->schedulerGeneration.invalidate();if(!w)return -1;if(w->indexedMaterialScheduling)return 0;if(!w->componentMaterialScheduling||w->s.tick)return -2;try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,98,0,0,0});}w->indexedMaterialScheduling=true;return 0;}catch(...){return -3;}}
int32_t DF_CALL df_enable_hydraulic_debris_burial(DFWorld* w){if(w)w->schedulerGeneration.invalidate();if(!w)return -1;if(w->hydraulicDebrisBurial)return 0;if(!w->floodedDebrisImpact||w->thermalEnabled||w->s.tick)return -2;try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,101,0,0,0});}w->hydraulicDebrisBurial=true;return 0;}catch(...){return -3;}}
int32_t DF_CALL df_enable_corridor_access(DFWorld* w){if(w)w->schedulerGeneration.invalidate();if(!w)return -1;if(w->corridorAccess)return 0;if(!w->emergencyAccess||w->s.tick)return -2;try{w->corridorDigs.reserve(DFWorld::corridorLimit);if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,104,0,0,0});}w->corridorAccess=true;return 0;}catch(...){return -3;}}
int32_t DF_CALL df_enable_cooled_access(DFWorld* w){if(w)w->schedulerGeneration.invalidate();if(!w)return -1;if(w->cooledAccess)return 0;if(!w->managedAccess||w->s.tick)return -2;try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,113,0,0,0});}w->cooledAccess=true;return 0;}catch(...){return -3;}}
int32_t DF_CALL df_enable_reactive_access(DFWorld* w){if(w)w->schedulerGeneration.invalidate();if(!w)return -1;if(w->reactiveAccess)return 0;if(!w->adaptiveAccess||w->s.tick)return -2;try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,115,0,0,0});}w->reactiveAccess=true;return 0;}catch(...){return -3;}}
int32_t DF_CALL df_enable_precise_access(DFWorld* w){if(w)w->schedulerGeneration.invalidate();if(!w)return -1;if(w->preciseAccess)return 0;if(!w->reactiveAccess||w->s.tick)return -2;try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,116,0,0,0});}w->preciseAccess=true;return 0;}catch(...){return -3;}}
int32_t DF_CALL df_enable_vertical_access(DFWorld* w){if(w)w->schedulerGeneration.invalidate();if(!w)return -1;if(w->verticalAccess)return 0;if(!w->preciseAccess||w->s.tick)return -2;try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,117,0,0,0});}w->verticalAccess=true;return 0;}catch(...){return -3;}}
int32_t DF_CALL df_enable_stair_reconstruction(DFWorld* w){if(w)w->schedulerGeneration.invalidate();if(!w)return -1;if(w->stairReconstruction)return 0;if(!w->indexedPrefixAccess||w->s.tick)return -2;try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,123,0,0,0});}w->stairReconstruction=true;return 0;}catch(...){return -3;}}
int32_t DF_CALL df_enable_reconstruction_policy(DFWorld* w){if(w)w->schedulerGeneration.invalidate();if(!w)return -1;if(w->reconstructionPolicy)return 0;if(!w->stairReconstruction||w->s.tick)return -2;try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,124,0,0,0});}w->reconstructionPolicy=true;return 0;}catch(...){return -3;}}
int32_t DF_CALL df_enable_general_reconstruction(DFWorld* w){if(w)w->schedulerGeneration.invalidate();if(!w)return -1;if(w->generalReconstruction)return 0;if(!w->reconstructionPolicy||w->s.tick)return -2;try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,126,0,0,0});}w->generalReconstruction=true;return 0;}catch(...){return -3;}}
int32_t DF_CALL df_enable_strict_repair_claims(DFWorld* w){if(w)w->schedulerGeneration.invalidate();
 if(!w)return -1;if(w->strictRepairClaims)return 0;
 // Initial activation only: historical worlds may contain consumed or aliased
 // original kits; no implicit migration or retroactive ownership seizure.
 if(!w->generalReconstruction||!w->builtKitProvenance||!w->logisticsAudit||w->s.tick||!w->constructionTargets.empty())return -2;
 for(const auto& job:w->structuralWorkshops)if(DFWorld::is_construction(job.second.recipe))return -2;
 try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,210,0,0,0});}
  w->strictRepairClaims=true;return 0;
 }catch(...){return -3;}
}
int32_t DF_CALL df_get_strict_repair_claims(const DFWorld* w){return w?int32_t(w->strictRepairClaims):-1;}
int32_t DF_CALL df_get_strict_repair_claim(const DFWorld* w,int32_t x,int32_t y,int32_t z,int32_t* uid){
 if(!w||!uid)return -1;int target=w->index(x,y,z);if(target<0)return -1;if(!w->strictRepairClaims)return -2;
 int id=w->strict_repair_original(target);*uid=id<0?0:w->public_id(id);return id<0?0:1;
}
int32_t DF_CALL df_set_reconstruction_enabled(DFWorld* w,int32_t x,int32_t y,int32_t z,int32_t enabled){if(w)w->schedulerGeneration.invalidate();
 if(!w||(enabled!=0&&enabled!=1))return -1;int target=w->index(x,y,z);if(target<0)return -1;
 if(!w->reconstructionPolicy)return -2;int stage=w->reconstruction_stage(target);if(stage<0)return -2;
 if(w->recording&&w->journal.size()>=1000000)return -2;
 try{
  // Enabling is allocation-free after journal reservation. Suppression may
  // release a carried kit and transfer pending repair provenance to a
  // destroyed record; all those changes must share one rollback boundary.
  if(enabled){if(w->recording)w->journal.reserve(w->journal.size()+1);
   w->suppressedReconstruction.erase(target);
   if(w->recording)w->journal.push_back({w->s.tick,125,target,enabled,0});return 0;
  }
  DFWorld backup(*w);prepare_lifecycle_rollback(backup,w);
  try{
   if(w->recording)w->journal.reserve(w->journal.size()+1);
   w->suppress_reconstruction(target,stage);
   if(w->recording)w->journal.push_back({w->s.tick,125,target,enabled,0});return 0;
  }catch(...){*w=std::move(backup);return -3;}
 }catch(...){return -3;}
}
int32_t DF_CALL df_get_reconstruction_enabled(const DFWorld* w,int32_t x,int32_t y,int32_t z,int32_t* enabled){
 if(!w||!enabled)return -1;int target=w->index(x,y,z);if(target<0)return -1;if(!w->reconstructionPolicy||w->reconstruction_stage(target)<0)return -2;
 *enabled=w->suppressedReconstruction.count(target)?0:1;return 0;
}
int32_t DF_CALL df_enable_indexed_prefix_access(DFWorld* w){if(w)w->schedulerGeneration.invalidate();if(!w)return -1;if(w->indexedPrefixAccess)return 0;if(!w->completePrefixAccess||w->s.tick)return -2;try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,122,0,0,0});}w->indexedPrefixAccess=true;return 0;}catch(...){return -3;}}
int32_t DF_CALL df_enable_complete_prefix_access(DFWorld* w){if(w)w->schedulerGeneration.invalidate();if(!w)return -1;if(w->completePrefixAccess)return 0;if(!w->extendedApproach||w->s.tick)return -2;try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,121,0,0,0});}w->completePrefixAccess=true;return 0;}catch(...){return -3;}}
int32_t DF_CALL df_enable_extended_approach(DFWorld* w){if(w)w->schedulerGeneration.invalidate();if(!w)return -1;if(w->extendedApproach)return 0;if(!w->mixedLevelAccess||w->s.tick)return -2;try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,120,0,0,0});}w->extendedApproach=true;return 0;}catch(...){return -3;}}
int32_t DF_CALL df_enable_mixed_level_access(DFWorld* w){if(w)w->schedulerGeneration.invalidate();if(!w)return -1;if(w->mixedLevelAccess)return 0;if(!w->stackedAccess||w->s.tick)return -2;try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,119,0,0,0});}w->mixedLevelAccess=true;return 0;}catch(...){return -3;}}
int32_t DF_CALL df_enable_stacked_access(DFWorld* w){if(w)w->schedulerGeneration.invalidate();if(!w)return -1;if(w->stackedAccess)return 0;if(!w->verticalAccess||w->s.tick)return -2;try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,118,0,0,0});}w->stackedAccess=true;return 0;}catch(...){return -3;}}
int32_t DF_CALL df_enable_adaptive_access(DFWorld* w){if(w)w->schedulerGeneration.invalidate();if(!w)return -1;if(w->adaptiveAccess)return 0;if(!w->cooledAccess||w->s.tick)return -2;try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,114,0,0,0});}w->adaptiveAccess=true;return 0;}catch(...){return -3;}}
int32_t DF_CALL df_enable_managed_access(DFWorld* w){if(w)w->schedulerGeneration.invalidate();if(!w)return -1;if(w->managedAccess)return 0;if(!w->immediateAccess||w->s.tick)return -2;try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,112,0,0,0});}w->managedAccess=true;return 0;}catch(...){return -3;}}
int32_t DF_CALL df_enable_immediate_access(DFWorld* w){if(w)w->schedulerGeneration.invalidate();if(!w)return -1;if(w->immediateAccess)return 0;if(!w->durableAccess||w->s.tick)return -2;try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,111,0,0,0});}w->immediateAccess=true;return 0;}catch(...){return -3;}}
int32_t DF_CALL df_enable_durable_access(DFWorld* w){if(w)w->schedulerGeneration.invalidate();if(!w)return -1;if(w->durableAccess)return 0;if(!w->fairAccess||w->s.tick)return -2;try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,110,0,0,0});}w->durableAccess=true;return 0;}catch(...){return -3;}}
int32_t DF_CALL df_enable_fair_access(DFWorld* w){if(w)w->schedulerGeneration.invalidate();if(!w)return -1;if(w->fairAccess)return 0;if(!w->dynamicAccess||w->s.tick)return -2;try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,109,0,0,0});}w->fairAccess=true;return 0;}catch(...){return -3;}}
int32_t DF_CALL df_enable_dynamic_access(DFWorld* w){if(w)w->schedulerGeneration.invalidate();if(!w)return -1;if(w->dynamicAccess)return 0;if(!w->persistentAccess||w->s.tick)return -2;try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,108,0,0,0});}w->dynamicAccess=true;return 0;}catch(...){return -3;}}
int32_t DF_CALL df_enable_persistent_access(DFWorld* w){if(w)w->schedulerGeneration.invalidate();if(!w)return -1;if(w->persistentAccess)return 0;if(!w->costAwareAccess||w->s.tick)return -2;try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,107,0,0,0});}w->persistentAccess=true;return 0;}catch(...){return -3;}}
int32_t DF_CALL df_enable_cost_aware_access(DFWorld* w){if(w)w->schedulerGeneration.invalidate();if(!w)return -1;if(w->costAwareAccess)return 0;if(!w->generalAccess||w->s.tick)return -2;try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,106,0,0,0});}w->costAwareAccess=true;return 0;}catch(...){return -3;}}
int32_t DF_CALL df_enable_general_access(DFWorld* w){if(w)w->schedulerGeneration.invalidate();if(!w)return -1;if(w->generalAccess)return 0;if(!w->corridorAccess||w->s.tick)return -2;try{w->generalDigs.reserve(DFWorld::corridorLimit);if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,105,0,0,0});}w->generalAccess=true;return 0;}catch(...){return -3;}}
int32_t DF_CALL df_enable_emergency_access(DFWorld* w){if(w)w->schedulerGeneration.invalidate();if(!w)return -1;if(w->emergencyAccess)return 0;if(!w->extendedHydraulicDisplacement||!w->adaptiveRescue||!w->builtKitProvenance||!w->staircaseSupport||w->s.tick)return -2;try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,103,0,0,0});}w->emergencyAccess=true;return 0;}catch(...){return -3;}}
int32_t DF_CALL df_enable_extended_hydraulic_displacement(DFWorld* w){if(w)w->schedulerGeneration.invalidate();if(!w)return -1;if(w->extendedHydraulicDisplacement)return 0;if(!w->hydraulicDebrisBurial||w->thermalEnabled||w->s.tick)return -2;try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,102,0,0,0});}w->extendedHydraulicDisplacement=true;return 0;}catch(...){return -3;}}
int32_t DF_CALL df_enable_component_readiness_scheduling(DFWorld* w){if(w)w->schedulerGeneration.invalidate();if(!w)return -1;if(w->componentReadinessScheduling)return 0;if(!w->scalableWorkshopScheduling||!w->structuralNutritionReservations||w->s.tick)return -2;try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,100,0,0,0});}w->componentReadinessScheduling=true;return 0;}catch(...){return -3;}}
int32_t DF_CALL df_enable_scalable_workshop_scheduling(DFWorld* w){if(w)w->schedulerGeneration.invalidate();if(!w)return -1;if(w->scalableWorkshopScheduling)return 0;if(!w->indexedMaterialScheduling||w->s.tick)return -2;try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,99,0,0,0});}w->scalableWorkshopScheduling=true;return 0;}catch(...){return -3;}}
int32_t DF_CALL df_get_built_kit(const DFWorld* w,int32_t x,int32_t y,int32_t z,uint32_t* uid,int32_t* state){if(!w||!uid||!state||!w->builtKitProvenance)return -1;int a=w->index(x,y,z);if(a<0)return -1;auto k=w->builtKits.find(a);*uid=0;*state=0;if(k!=w->builtKits.end()){*uid=w->items[k->second.item].uid;*state=k->second.destroyed?2:1;}return 0;}
int32_t DF_CALL df_get_column_kit_accounting(const DFWorld* w,uint32_t* completed,uint32_t* destroyed){if(!w||!completed||!destroyed||completed==destroyed||!w->graphSupport)return -1;uint32_t c=0,d=0;for(auto e:w->constructionTargets)if(w->completed_column(e.second)){++c;if(w->destroyedColumns.count(e.second))++d;}*completed=c;*destroyed=d;return 0;}
int32_t DF_CALL df_get_foundation_support(const DFWorld* w,int32_t x,int32_t y,int32_t z){if(!w||!w->foundationSupport)return -1;int a=w->index(x,y,z);if(a<0)return -1;return w->foundation_connected(a)?1:0;}
int32_t DF_CALL df_enable_surface_gravity(DFWorld* w){if(w)w->schedulerGeneration.invalidate();if(!w)return -1;if(w->surfaceGravity)return 0;if(!w->surfaceNavigation||w->s.tick!=0)return -2;try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,87,0,0,0});}w->surfaceGravity=true;return 0;}catch(...){return -3;}}
int32_t DF_CALL df_get_surface(const DFWorld* w,int32_t x,int32_t y,int32_t z,int32_t* type,int32_t* state){if(!w||!type||!state||!w->surfaceNavigation)return -1;int a=w->index(x,y,z);if(a<0)return -1;int recipe=w->constructed_surface(a);*type=recipe?recipe-9:(w->walkable(a)?1:0);*state=w->destroyedSurfaces.count(a)?3:w->walkable(a)?1:0;return 0;}
int32_t DF_CALL df_enable_logistics_audit(DFWorld* w){if(w)w->schedulerGeneration.invalidate();if(!w)return -1;if(w->logisticsAudit)return 0;if(!w->resilientLogistics)return -2;try{if(w->recording&&w->journal.size()>=1000000)return -2;std::vector<DFWorld::LogisticsRecord> records(w->dwarves.size());if(w->recording)w->journal.push_back({w->s.tick,83,0,0,0});w->logistics=std::move(records);w->logisticsAudit=true;for(size_t i=0;i<w->hauling.size();++i)if(w->hauling[i]>=0)w->log_begin(i,w->hauling[i]);return 0;}catch(...){return -3;}}
int32_t DF_CALL df_audit_logistics(const DFWorld* w){if(!w||!w->logisticsAudit)return -1;try{return w->audit_logistics()&&w->audit_corridor_access()&&w->audit_item_heat()?0:-2;}catch(...){return -3;}}
int32_t DF_CALL df_enable_resilient_logistics(DFWorld* w){if(w)w->schedulerGeneration.invalidate();if(!w)return -1;if(w->resilientLogistics)return 0;if(!w->dynamicConstructionStaging)return -2;try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,82,0,0,0});}w->resilientLogistics=true;return 0;}catch(...){return -3;}}
int32_t DF_CALL df_enable_dynamic_construction_staging(DFWorld* w){if(w)w->schedulerGeneration.invalidate();if(!w)return -1;if(w->dynamicConstructionStaging)return 0;if(!w->structuralNutrition||!w->destructibleStockpiles)return -2;try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,81,0,0,0});}w->dynamicConstructionStaging=true;return 0;}catch(...){return -3;}}
int32_t DF_CALL df_enable_industrial_reconciliation(DFWorld* w){if(w)w->schedulerGeneration.invalidate();if(!w)return -1;if(w->industrialReconciliation)return 0;if(!w->industrialPlanning)return -2;try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,79,0,0,0});}w->industrialReconciliation=true;return 0;}catch(...){return -3;}}
int32_t DF_CALL df_set_structural_inventory_target(DFWorld* w,int32_t type,int32_t count){if(w)w->schedulerGeneration.invalidate();if(!w||type<1||type>11||count<0||count>10000)return -1;if(!w->structuralNutrition||!DFWorld::industrial_graph_valid())return -2;try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,78,type,count,0});}w->industrialTargets[type]=uint32_t(count);w->industrialPlanning=true;return 0;}catch(...){return -3;}}
int32_t DF_CALL df_queue_structural_recipe(DFWorld* w,int32_t x,int32_t y,int32_t z,int32_t count){if(w)w->schedulerGeneration.invalidate();if(!w||count<=0)return -1;int a=w->index(x,y,z);auto it=w->structuralWorkshops.find(a);if(it==w->structuralWorkshops.end()||w->bridge_intent(w->bridge_span(w->construction_target(a)).first)!=0||(w->generalReconstruction&&it->second.recipe>=11&&it->second.recipe<=14&&w->reconstruction_stage(w->construction_target(a))>=0&&!w->destroyedColumns.count(w->construction_target(a))&&!w->destroyedSurfaces.count(w->construction_target(a)))||(DFWorld::is_construction(it->second.recipe)&&(count!=1||it->second.orders||(w->reconstructionPolicy&&w->suppressedReconstruction.count(w->construction_target(a)))||!w->construction_clear(a)))||uint32_t(count)>10000-it->second.orders)return -2;try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,77,a,count,0});}if(!it->second.orders){if(w->generalReconstruction&&it->second.recipe>=11&&it->second.recipe<=14)w->begin_infrastructure_repair(w->construction_target(a),it->second.recipe);w->pending_membership_changed(a);}it->second.orders+=uint32_t(count);return 0;}catch(...){return -3;}}
int32_t DF_CALL df_queue_structural_meals(DFWorld* w,int32_t count){if(w)w->schedulerGeneration.invalidate();if(!w||count<=0)return -1;if(w->kitchen<0||uint32_t(count)>10000-w->kitchenOrders)return -2;try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,75,count,0,0});}w->kitchenOrders+=uint32_t(count);return 0;}catch(...){return -3;}}
int32_t DF_CALL df_enable_structural_nutrition_reservations(DFWorld* w){if(w)w->schedulerGeneration.invalidate();if(!w)return -1;if(w->structuralNutritionReservations)return 0;if(!w->structuralNutrition)return -2;try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,73,0,0,0});}w->structuralNutritionReservations=true;return 0;}catch(...){return -3;}}
int32_t DF_CALL df_enable_structural_nutrition(DFWorld* w){if(w)w->schedulerGeneration.invalidate();if(!w)return -1;if(w->structuralNutrition)return 0;if(!w->structuralHauling)return -2;try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,72,0,0,0});}w->structuralNutrition=true;return 0;}catch(...){return -3;}}
int32_t DF_CALL df_enable_destructible_stockpiles(DFWorld* w){if(w)w->schedulerGeneration.invalidate();if(!w)return -1;if(w->destructibleStockpiles)return 0;if(!w->structuralHauling)return -2;try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,71,0,0,0});}w->destructibleStockpiles=true;w->structural_restart();return 0;}catch(...){return -3;}}
int32_t DF_CALL df_designate_structural_stockpile(DFWorld* w,int32_t x,int32_t y,int32_t z){if(w)w->schedulerGeneration.invalidate();if(!w)return -1;int a=w->index(x,y,z);if(a<0)return -1;if(w->terrain_footprint_reserved(a))return -2;if(!w->structuralEnabled||!w->pass(a)||w->tiles[a].stairs||w->construction_owned(a)||w->bridge_span(a).first>=0)return -2;if(w->structuralStockpiles.count(a)){if(w->gravityMaterialDelivery&&w->deliveryTemporaryStage==a){try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,68,x,y,z});}w->deliveryTemporaryStage=-1;return 0;}catch(...){return -3;}}if(!w->autonomousClearance.count(a))return 0;try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,68,x,y,z});}w->autonomousClearance.erase(a);w->clearanceOwners.erase(a);return 0;}catch(...){return -3;}}try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.reserve(w->journal.size()+1);}w->structuralStockpiles.insert(a);if(w->structuralHauling)w->free_destination_insert(a);w->structural_restart();if(w->recording)w->journal.push_back({w->s.tick,68,x,y,z});return 0;}catch(...){return -3;}}
static void remove_structural_stockpile_unjournaled(DFWorld* w,int a){w->autonomousClearance.erase(a);w->clearanceOwners.erase(a);w->structuralStockpiles.erase(a);if(w->structuralHauling){for(size_t i=0;i<w->hauling.size();++i)if(w->hauling[i]>=0){if(w->held_at(w->items[w->hauling[i]].destination,a,true))w->drop_haul(i);}for(size_t j=0;j<w->hauling.size();++j)if(w->hauling[j]>=0&&w->items[w->hauling[j]].storedInput&&w->items[w->hauling[j]].tile==a)w->drop_haul(j);for(size_t j=0;j<w->nutrition.size();++j)if(w->nutrition[j]>=0&&w->items[w->nutrition[j]].destination==a)w->release_nutrition(j);for(size_t j=0;j<w->hauling.size();++j)if(w->hauling[j]>=0&&w->items[w->hauling[j]].destination==a)w->drop_haul(j);auto it=w->itemsByTile.find(a);if(it!=w->itemsByTile.end())for(int id:it->second)if(w->items[id].state==3){w->items[id].state=0;if(w->pass(a))w->looseItems.insert(id);}w->free_destination_erase(a);}w->structural_restart();}
int32_t DF_CALL df_remove_structural_stockpile(DFWorld* w,int32_t x,int32_t y,int32_t z){if(w)w->schedulerGeneration.invalidate();if(!w)return -1;int a=w->index(x,y,z);if(a<0)return -1;if(!w->structuralEnabled)return -2;if(a==w->kitchen||w->structuralWorkshops.count(a))return -2;if(!w->structuralStockpiles.count(a))return 0;try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.reserve(w->journal.size()+1);}remove_structural_stockpile_unjournaled(w,a);if(w->recording)w->journal.push_back({w->s.tick,69,x,y,z});return 0;}catch(...){return -3;}}
// Explicit construction lifecycle inspection: the kit is provenance, not a reservation.
// 0 absent, 1 initial pending, 2 completed live, 3 destroyed, 4 pending repair.
int32_t DF_CALL df_get_construction_provenance(const DFWorld* w,int32_t x,int32_t y,int32_t z,int32_t* recipe,int32_t* uid){
 if(!w||!recipe||!uid||recipe==uid)return -1;int target=w->index(x,y,z);if(target<0)return -1;
 if(!w->generalReconstruction)return -2;*recipe=0;*uid=0;
 int stage=w->explicit_construction_stage(target);
 if(stage>=0){auto it=w->structuralWorkshops.find(stage);if(it==w->structuralWorkshops.end()||!DFWorld::is_construction(it->second.recipe))return -2;const auto& job=it->second;*recipe=job.recipe;
  auto b=w->builtKits.find(target);if(b!=w->builtKits.end()){*uid=w->public_id(b->second.item);return b->second.destroyed?(job.orders?4:3):2;}
  auto p=w->pendingInfrastructureRepair.find(target);if(p!=w->pendingInfrastructureRepair.end()){*uid=w->public_id(p->second);return 4;}
  const auto& kits=job.recipe==14?w->columnKits:w->surfaceKits;auto k=kits.find(target);
  if(k!=kits.end()){*uid=w->public_id(k->second);return (job.recipe==14?w->destroyedColumns:w->destroyedSurfaces).count(target)?3:2;}
  return job.orders?1:-2;
 }return 0;
}
// Permanently abandon an unfinished or already-destroyed explicit construction.
// Live structures require physical destruction first; no implicit terrain edits.
static int32_t abandon_construction_unchecked(DFWorld* w,int32_t x,int32_t y,int32_t z){
 if(!w)return -1;int target=w->index(x,y,z);if(target<0)return -1;if(w->project_owns_target(target))return -2;
 int recipe=0,uid=0,status=df_get_construction_provenance(w,x,y,z,&recipe,&uid);
 if(status<0)return status;if(status==0)return 0;if(status==2)return -2;
 int stage=w->explicit_construction_stage(target);
 if(stage<0)return -2;
 try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.reserve(w->journal.size()+1);}
  // Release active input ownership before removing the workshop and stockpile.
  for(size_t i=0;i<w->hauling.size();++i)if(w->hauling[i]>=0&&w->items[w->hauling[i]].destination==stage)w->drop_haul(i);
  w->update_pending_free(stage,false);w->pending_membership_changed(stage);
  w->structuralWorkshops.erase(stage);w->constructionTargets.erase(stage);
  w->pendingInfrastructureRepair.erase(target);w->suppressedReconstruction.erase(target);
  w->builtKits.erase(target);w->columnKits.erase(target);w->surfaceKits.erase(target);
  w->destroyedColumns.erase(target);w->destroyedSurfaces.erase(target);w->reconcile_terrain_goal();
  w->retire_structure_work(target);w->erase_structure_certificate(target);w->pendingSupport.erase(stage);
  remove_structural_stockpile_unjournaled(w,stage);
  w->clearanceIndexValid=false;w->destinationIndexValid=false;w->pendingFreeValid=false;w->workshopComponentValid=false;
  w->demolitionJobs.erase(target);w->history_event(5,target,recipe,uid);if(w->recording)w->journal.push_back({w->s.tick,127,target,0,0});return 0;
 }catch(...){return -3;}
}
// Immediate explicit physical deconstruction. Selected site is permanently
// released; dependent failures retain normal disaster reconstruction policy.
static int32_t deconstruct_construction_unchecked(DFWorld* w,int32_t x,int32_t y,int32_t z){
 if(!w)return -1;int target=w->index(x,y,z);if(target<0)return -1;if(w->terrain_footprint_reserved(target))return -2;
 int recipe=0,uid=0;int status=df_get_construction_provenance(w,x,y,z,&recipe,&uid);
 if(status<0)return status;if(status!=2||recipe<7||recipe>14||uid<=0)return -2;
 if(w->basaltRecovery&&(w->unsafe_heat(target)||w->demolition_kit_hot(uid)))return -2;
 // Directly occupied sites are protected; indirect collapse uses normal gravity.
 for(const auto& d:w->dwarves)if(d.health>0&&w->index(d.x,d.y,d.z)==target)return -2;
 try{
  if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.reserve(w->journal.size()+1);}
  // Record one composite command, not its internal public destruction calls.
  struct RecordGuard{DFWorld* w;bool old;explicit RecordGuard(DFWorld* q):w(q),old(q->recording){w->recording=false;}~RecordGuard(){w->recording=old;}};
  {
   RecordGuard guard(w);struct HistoryGuard{DFWorld* w;int old;HistoryGuard(DFWorld* q,int t):w(q),old(q->historyDemolitionTarget){q->historyDemolitionTarget=t;}~HistoryGuard(){w->historyDemolitionTarget=old;}} historyGuard(w,target);int rc=0;
   if(recipe==7||recipe==14)rc=df_fluid_excavate(w,x,y,z);
   else if(recipe<=10)rc=df_remove_stairs(w,x,y,z);
   else {
    // Supported surfaces are not solid terrain: explicitly retire the surface
    // and release its kit through the existing physical salvage path.
    if(!w->surfaceKits.count(target)||w->destroyedSurfaces.count(target))return -2;
    w->destroyedSurfaces.insert(target);w->retire_structure_work(target);
    w->erase_structure_certificate(target);w->release_surface_kit(target);
    w->tiles.changed(target);w->dirty_surface_neighborhood(target);
    w->topology_removed(target);w->structural_restart();w->wake_access_on_edit(target);w->cancel_unsafe_access();
   }
   if(rc)return rc;
   rc=abandon_construction_unchecked(w,x,y,z);if(rc)return rc;
   w->cancel_unsafe_access();
  }
  if(w->recording)w->journal.push_back({w->s.tick,128,target,0,0});return 0;
 }catch(...){return -3;}
}
// Explicit lifecycle edits have one authoritative transaction boundary. A
// successful edit retains the existing in-place execution (including callers
// inside a simulation tick). The independent COW rollback image is prepared
// before any mutation. Preserve capacity contracts required by noexcept
// history publication and subsequent structural/rescue work after rollback.
static int32_t construction_lifecycle_transaction(DFWorld* w,int32_t x,int32_t y,int32_t z,bool deconstruct){
 if(!w)return -1;int target=w->index(x,y,z);if(target<0)return -1;
 if(w->project_owns_target(target)||(deconstruct&&w->terrain_footprint_reserved(target)))return -2;
 int recipe=0,uid=0,status=df_get_construction_provenance(w,x,y,z,&recipe,&uid);
 if(status<0)return status;
 if(deconstruct){
  if(status!=2||recipe<7||recipe>14||uid<=0)return -2;
  if(w->basaltRecovery&&(w->unsafe_heat(target)||w->demolition_kit_hot(uid)))return -2;
  for(const auto& d:w->dwarves)if(d.health>0&&w->index(d.x,d.y,d.z)==target)return -2;
 }else{if(status==0)return 0;if(status==2)return -2;}
 if(w->recording&&w->journal.size()>=1000000)return -2;
 try{
  DFWorld backup(*w);prepare_lifecycle_rollback(backup,w);
  try{
   int rc=deconstruct?deconstruct_construction_unchecked(w,x,y,z):abandon_construction_unchecked(w,x,y,z);
   if(rc)*w=std::move(backup);
   return rc;
  }catch(...){*w=std::move(backup);return -3;}
 }catch(...){return -3;}
}
// Internal bounded group transaction. Order is caller order, recorded as
// ordinary command127 entries at one tick. Public single-site semantics
// (including absent-site no-op) are retained; no new public batch ABI yet.
static int32_t abandon_construction_group(DFWorld* w,const int* targets,size_t count){
 if(!w||!targets||!count||count>32)return -1;
 if(count==1){int a=targets[0];if(a<0||size_t(a)>=w->tiles.size())return -1;
  auto p=w->pos(a);return construction_lifecycle_transaction(w,p[0],p[1],p[2],false);}
 size_t edits=0;
 for(size_t i=0;i<count;++i){
  int a=targets[i];if(a<0||size_t(a)>=w->tiles.size())return -1;
  for(size_t j=0;j<i;++j)if(targets[j]==a)return -1;
  auto p=w->pos(a);int r=0,u=0,status=df_get_construction_provenance(w,p[0],p[1],p[2],&r,&u);
  if(status<0)return status;if(status==2||(!status&&count>1))return -2;
  if(status)++edits;
 }
 if(!edits)return 0;
 if(w->recording&&(w->journal.size()>1000000||edits>1000000-w->journal.size()))return -2;
 try{
  DFWorld backup(*w);prepare_lifecycle_rollback(backup,w);
  try{
   if(w->recording)w->journal.reserve(w->journal.size()+edits);
   int rc=abandon_group_unchecked(w,targets,count);if(rc)*w=std::move(backup);return rc;
  }catch(...){*w=std::move(backup);return -3;}
 }catch(...){return -3;}
}
// Public frame: command208 count followed by exactly count command209
// members (tile indices), all at the same tick. No persistent world state.
static int32_t abandon_framed_group(DFWorld* w,const int* targets,size_t count){
 if(!w||!targets||!count||count>32)return -1;
 for(size_t i=0;i<count;++i){
  int a=targets[i];if(a<0||size_t(a)>=w->tiles.size())return -1;
  for(size_t k=0;k<i;++k)if(targets[k]==a)return -1;
  auto p=w->pos(a);int r=0,u=0,status=df_get_construction_provenance(w,p[0],p[1],p[2],&r,&u);
  if(status<0)return status;if(status==0||status==2)return -2;
 }
 const bool record=w->recording;
 if(record&&(w->journal.size()>1000000||count+1>1000000-w->journal.size()))return -2;
 try{
  if(record)w->journal.reserve(w->journal.size()+count+1);
  // Suppress legacy member publication; existing core owns physical rollback.
  // The pre-reserved complete frame can be appended without allocation.
  struct RecordingScope{DFWorld* w;bool old;~RecordingScope(){w->recording=old;}};
  int rc=0;
  {RecordingScope scope{w,record};w->recording=false;rc=abandon_construction_group(w,targets,count);}
  if(rc)return rc;
  if(record){
   w->journal.push_back({w->s.tick,208,int32_t(count),0,0});
   for(size_t i=0;i<count;++i)w->journal.push_back({w->s.tick,209,targets[i],0,0});
  }
  return 0;
 }catch(...){return -3;}
}
int32_t DF_CALL df_abandon_structural_construction_group(DFWorld* w,const DFPoint* sites,int32_t count){if(w)w->schedulerGeneration.invalidate();
 if(!w||!sites||count<1||count>32)return -1;
 int targets[32];
 for(int i=0;i<count;++i){targets[i]=w->index(sites[i].x,sites[i].y,sites[i].z);if(targets[i]<0)return -1;}
 return abandon_framed_group(w,targets,size_t(count));
}
int32_t DF_CALL df_abandon_structural_construction(DFWorld* w,int32_t x,int32_t y,int32_t z){if(w)w->schedulerGeneration.invalidate();
 // Keep the qualified single-site path independent of group pre-reservation.
 return construction_lifecycle_transaction(w,x,y,z,false);
}
int32_t DF_CALL df_deconstruct_structural_construction(DFWorld* w,int32_t x,int32_t y,int32_t z){if(w)w->schedulerGeneration.invalidate();
 return construction_lifecycle_transaction(w,x,y,z,true);
}
// Internal transaction and replay implementation for public feature226.
// Journal 211 enable, 212 create frame, 213 target, 214 dependency,
// 215 activate, 216 complete, 217 cancel. All successful commands are atomic.
static int32_t enable_construction_projects(DFWorld* w){
 if(!w)return -1;if(w->constructionProjects)return 0;
 if(!w->strictRepairClaims||!w->generalReconstruction||!w->logisticsAudit||w->s.tick)return -2;
 try{
  if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.reserve(w->journal.size()+1);}
  w->constructionProjects=std::make_unique<fortress::ConstructionProjects>(uint32_t(w->tiles.size()));
  if(w->recording)w->journal.push_back({w->s.tick,211,0,0,0});return 0;
 }catch(...){return -3;}
}
// Attach existing pristine explicit wall sites. The 32-site admission cap
// matches the qualified atomic abandonment group. No new site is designated.
static int32_t create_construction_project(DFWorld* w,uint32_t priority,std::vector<uint32_t> targets,std::vector<uint32_t> deps,uint32_t* id){
 if(!w||!id||targets.empty()||targets.size()>32||deps.size()>64||priority>255)return -1;
 if(!w->constructionProjects||w->sharedStaging)return -2;
 try{
  std::sort(targets.begin(),targets.end());std::sort(deps.begin(),deps.end());
  std::vector<uint32_t> recipes;recipes.reserve(targets.size());
  for(auto t:targets){
   if(t>=w->tiles.size())return -1;int stage=w->explicit_construction_stage(int(t));
   if(stage<0||w->bridge_footprint(int(t))||w->terrain_footprint_reserved(int(t)))return -2;
   const auto& j=w->structuralWorkshops.at(stage);
   if(!DFWorld::is_construction(j.recipe)||j.orders!=1||j.progress||w->builtKits.count(int(t))||w->surfaceKits.count(int(t))||w->columnKits.count(int(t))||w->pendingInfrastructureRepair.count(int(t))||!w->freeStockpiles.count(stage))return -2;
   recipes.push_back(uint32_t(j.recipe));
   for(int item:w->hauling)if(item>=0&&w->items[item].destination==stage)return -2;
  }
  if(w->recording){size_t n=1+targets.size()+deps.size();if(w->journal.size()>1000000||n>1000000-w->journal.size())return -2;w->journal.reserve(w->journal.size()+n);}
  auto created=w->constructionProjects->create(priority,targets,deps,std::move(recipes));if(!created)return -2;
  if(w->recording){w->journal.push_back({w->s.tick,212,int32_t(priority),int32_t(targets.size()),int32_t(deps.size())});
   for(size_t i=0;i<targets.size();++i){auto r=w->constructionProjects->find(created)->recipe_at(i);w->journal.push_back({w->s.tick,213,int32_t(targets[i]),r==7?0:int32_t(r),0});}
   for(auto d:deps)w->journal.push_back({w->s.tick,214,int32_t(d),0,0});}
  *id=created;return 0;
 }catch(...){return -3;}
}
static int32_t change_construction_project(DFWorld* w,uint32_t id,int kind){
 if(!w||!id||kind<215||kind>217)return -1;
 if(!w->constructionProjects)return -2;
 const auto* p=w->constructionProjects->find(id);if(!p)return -2;
 using State=fortress::ConstructionProjects::State;
 try{
  if(kind==215){if(w->next_project_ready()!=id)return -2;}
  else if(kind==216){
   if(p->state!=State::active)return -2;
   for(size_t i=0;i<p->targets.size();++i){auto pos=w->pos(int(p->targets[i]));int r=0,u=0;if(df_get_construction_provenance(w,pos[0],pos[1],pos[2],&r,&u)!=2||uint32_t(r)!=p->recipe_at(i)||u<=0)return -2;}
  }else{
   if(w->shared_project(id)||!fortress::ConstructionProjects::owns(p->state))return -2;
   // Partial physical completion is not silently demolished. Cancel only
   // when every member is pending or destroyed; preserve existing kits.
   for(auto t:p->targets){auto pos=w->pos(int(t));int r=0,u=0;int status=df_get_construction_provenance(w,pos[0],pos[1],pos[2],&r,&u);if(status<=0||status==2)return -2;}
  }
  if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.reserve(w->journal.size()+1);}
  if(kind==217){
   DFWorld backup(*w);prepare_lifecycle_rollback(backup,w);
   std::array<int,32> targets{};size_t count=p->targets.size();if(count>targets.size())return -2;
   for(size_t i=0;i<count;++i)targets[i]=int(p->targets[i]);
   const bool record=w->recording;
   try{
    w->constructionProjects->cancel(id);w->recording=false;
    int rc=abandon_group_unchecked(w,targets.data(),count);w->recording=record;
    if(rc){*w=std::move(backup);return rc;}
   }catch(...){*w=std::move(backup);return -3;}
  }else if(kind==215){if(!w->constructionProjects->activate(id))return -2;}
  else if(!w->constructionProjects->complete(id))return -2;
  if(w->recording)w->journal.push_back({w->s.tick,kind,int32_t(id),0,0});
  return 0;
 }catch(...){return -3;}
}
// One atomic blueprint admission transaction. Explicit typed targets and
// staging faces are canonicalized together, so caller order cannot alter
// project identity, site allocation, history or journal bytes. All physical
// publication uses the existing designation command and registry attach path.
// The journal is a same-tick sequence of existing commands.
static int32_t designate_construction_blueprint(DFWorld* w,uint32_t priority,
 const std::pair<int,int>* sites,size_t count,const uint32_t* dependencies,size_t depCount,uint32_t* id,const int* recipes=nullptr){
 if(!w||!sites||!id||!count||count>32||depCount>64||(depCount&&!dependencies)||priority>255)return -1;
 if(!w->constructionProjects||w->sharedStaging)return -2;
 try{
  struct Site{int target,stage,recipe;};std::vector<Site> pairs;pairs.reserve(count);
  for(size_t i=0;i<count;++i)pairs.push_back({sites[i].first,sites[i].second,recipes?recipes[i]:7});
  std::sort(pairs.begin(),pairs.end(),[](const Site& a,const Site& b){return std::tie(a.target,a.stage,a.recipe)<std::tie(b.target,b.stage,b.recipe);});
  std::vector<uint32_t> targets,deps;targets.reserve(count);deps.reserve(depCount);
  if(depCount)deps.assign(dependencies,dependencies+depCount);
  std::sort(deps.begin(),deps.end());
  if(std::adjacent_find(deps.begin(),deps.end())!=deps.end())return -1;
  for(auto d:deps){auto q=w->constructionProjects->find(d);if(!q||q->state==fortress::ConstructionProjects::State::cancelled)return -2;}
  // Reject overlapping footprints, including a target reused as another
  // worksite. Adjacent independent walls remain possible with distinct faces.
  for(size_t i=0;i<count;++i){
   auto [target,stage,recipe]=pairs[i];
   if(!DFWorld::is_construction(recipe))return -1;
   if(target<0||stage<0||size_t(target)>=w->tiles.size()||size_t(stage)>=w->tiles.size()||target==stage)return -1;
   for(size_t j=0;j<i;++j)if(target==pairs[j].target||target==pairs[j].stage||stage==pairs[j].target||stage==pairs[j].stage)return -1;
   if(w->project_owns_target(target)||w->bridge_footprint(target))return -2;
   if(int rc=construction_pair_preflight(w,target,stage,recipe,false,false))return rc;
   targets.push_back(uint32_t(target));
  }
  if(count>w->workshop_limit()-w->structuralWorkshops.size())return -2;
  if(w->recording){
   const size_t entries=2*count+depCount+1;
   if(w->journal.size()>1000000||entries>1000000-w->journal.size())return -2;
   w->journal.reserve(w->journal.size()+entries);
  }
  // Every operation below is covered by one outer rollback image; a
  // rejection or exception after any earlier member restores all members,
  // physical state, journal and the monotonically allocated project ID.
  DFWorld backup(*w);prepare_lifecycle_rollback(backup,w);
  try{
   for(auto [target,stage,recipe]:pairs){int rc=designate_construction_pair(w,target,stage,recipe);if(rc){*w=std::move(backup);return rc;}}
   uint32_t created=0;int rc=create_construction_project(w,priority,std::move(targets),std::move(deps),&created);
   if(rc){*w=std::move(backup);return rc;}
   if(!w->project_members_valid()||w->audit_logistics()==false){*w=std::move(backup);return -3;}
   *id=created;return 0;
  }catch(...){*w=std::move(backup);return -3;}
 }catch(...){return -3;}
}
// Experimental shared-stage world path: one wall member per project,
// no mixing with the legacy blueprint admission path. No public exports.
static int32_t enable_shared_staging(DFWorld* w){if(w)w->schedulerGeneration.invalidate();
 if(!w)return -1;if(w->sharedStaging)return 0;
 if(!w->constructionProjects||!w->constructionProjects->records().empty()||w->s.tick)return -2;
 try{
  if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.reserve(w->journal.size()+1);}
  w->sharedStaging=std::make_unique<fortress::SharedStagingRequests>(uint32_t(w->tiles.size()));
  if(w->recording)w->journal.push_back({w->s.tick,218,0,0,0});return 0;
 }catch(...){return -3;}
}
static int32_t enqueue_shared_staging(DFWorld* w,uint32_t priority,int target,int stage,uint32_t dependency,uint32_t* id){if(w)w->schedulerGeneration.invalidate();
 if(!w||!id||priority>255||target<0||stage<0||size_t(target)>=w->tiles.size()||size_t(stage)>=w->tiles.size()||target==stage)return -1;
 if(!w->sharedStaging||w->sharedStaging->next_id()!=w->constructionProjects->next_id())return -2;
 auto t=w->pos(target),a=w->pos(stage);
 if(t[2]!=a[2]||std::abs(t[0]-a[0])+std::abs(t[1]-a[1])!=1)return -2;
 if(w->bridge_footprint(target)||w->bridge_footprint(stage)||w->terrain_footprint_reserved(target)||w->terrain_footprint_reserved(stage)||w->explicit_construction_stage(target)>=0||!w->pass(target)||w->tiles[target].stairs||w->tiles[target].water||w->structuralStockpiles.count(target))return -2;
 if(!w->sharedStaging->lease(uint32_t(stage))&&construction_pair_preflight(w,target,stage,7,false,false))return -2;
 try{
  if(w->recording){if(w->journal.size()>999998)return -2;w->journal.reserve(w->journal.size()+2);}
  DFWorld backup(*w);prepare_lifecycle_rollback(backup,w);
  try{
   std::vector<uint32_t> deps;if(dependency)deps.push_back(dependency);
   auto created=w->constructionProjects->create(priority,{uint32_t(target)},std::move(deps));
   if(!created){*w=std::move(backup);return -2;}
   auto request=w->sharedStaging->enqueue(created,uint32_t(target),uint32_t(stage),7,priority);
   if(!request||request!=created){*w=std::move(backup);return -2;}
   if(!w->audit_logistics()){*w=std::move(backup);return -3;}
   if(w->recording){w->journal.push_back({w->s.tick,219,int32_t(priority),target,stage});w->journal.push_back({w->s.tick,220,int32_t(dependency),0,0});}
   *id=created;return 0;
  }catch(...){*w=std::move(backup);return -3;}
 }catch(...){return -3;}
}
static int32_t acquire_shared_staging(DFWorld* w,uint32_t id){if(w)w->schedulerGeneration.invalidate();
 if(!w||!id)return -1;if(!w->sharedStaging)return -2;
 const auto* q=w->sharedStaging->find(id);
 if(!q||!w->constructionProjects->find(q->project)||w->constructionProjects->find(q->project)->targets.size()!=1||w->sharedStaging->next_ready(q->stage)!=id||!w->constructionProjects->ready(q->project))return -2;
 const int target=int(q->target),stage=int(q->stage);
 if(int rc=construction_pair_preflight(w,target,stage,7,false,false))return rc;
 try{
  if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.reserve(w->journal.size()+1);}
  DFWorld backup(*w);prepare_lifecycle_rollback(backup,w);
  try{
   const bool record=w->recording;w->recording=false;
   int rc=designate_construction_pair(w,target,stage,7,false,true);w->recording=record;
   if(rc||!w->sharedStaging->acquire(id)||!w->audit_logistics()){*w=std::move(backup);return rc?rc:-3;}
   if(record)w->journal.push_back({w->s.tick,221,int32_t(id),0,0});return 0;
  }catch(...){*w=std::move(backup);return -3;}
 }catch(...){return -3;}
}
static int32_t cancel_shared_staging(DFWorld* w,uint32_t id){if(w)w->schedulerGeneration.invalidate();
 if(!w||!id)return -1;if(!w->sharedStaging)return -2;
 using SS=fortress::SharedStagingRequests::State;
 const auto* q=w->sharedStaging->find(id);if(!q||!w->constructionProjects->find(q->project)||w->constructionProjects->find(q->project)->targets.size()!=1||!fortress::SharedStagingRequests::live(q->state))return -2;
 const bool leased=q->state==SS::leased;const int target=int(q->target);
 auto p=w->pos(target);
 if(leased){int recipe=0,uid=0;int status=df_get_construction_provenance(w,p[0],p[1],p[2],&recipe,&uid);if(status!=1)return -2;} // unfinished pristine claims only
 try{
  if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.reserve(w->journal.size()+1);}
  DFWorld backup(*w);prepare_lifecycle_rollback(backup,w);
  try{
   const bool record=w->recording;w->recording=false;
   if(!w->constructionProjects->cancel(q->project)||!(leased?w->sharedStaging->release(id,SS::cancelled):w->sharedStaging->cancel(id))){*w=std::move(backup);return -2;}
   int rc=leased?abandon_construction_unchecked(w,p[0],p[1],p[2]):0;w->recording=record;
   if(rc||!w->audit_logistics()){*w=std::move(backup);return rc?rc:-3;}
   if(record)w->journal.push_back({w->s.tick,222,int32_t(id),0,0});return 0;
  }catch(...){*w=std::move(backup);return -3;}
 }catch(...){return -3;}
}
// Retain target-keyed built, surface or column kit and completed workshop.
// Move only the physical repair workface; later reconstruction uses the original UID.
// The caller selects an alternate adjacent tile; no hidden search or preemption.
static int32_t migrate_completed_shared_staging(DFWorld* w,uint32_t id,int replacement){if(w)w->schedulerGeneration.invalidate();
 if(!w||!id||replacement<0||size_t(replacement)>=w->tiles.size())return -1;
 if(!w->sharedStaging)return -2;
 using SS=fortress::SharedStagingRequests::State;using PS=fortress::ConstructionProjects::State;
 try{
  const auto* q=w->sharedStaging->find(id);
  if(!q||q->state!=SS::leased)return -2;
  const auto* project=w->constructionProjects->find(q->project);
  if(!project||project->state!=PS::completed)return -2;
  const int target=int(q->target),old=int(q->stage);
  if(old==replacement||w->explicit_construction_stage(target)!=old)return -2;
  auto t=w->pos(target),a=w->pos(replacement);
  if(t[2]!=a[2]||std::abs(t[0]-a[0])+std::abs(t[1]-a[1])!=1)return -2;
  int recipe=0,uid=0;
  if(df_get_construction_provenance(w,t[0],t[1],t[2],&recipe,&uid)!=2||uint32_t(recipe)!=q->recipe||recipe<7||recipe>14||uid<=0)return -2;
  // Registered bridge spans have additional geometric staging contracts.
  // This path admits only standalone construction, never a span segment.
  if(w->bridge_footprint(target)||w->bridge_footprint(old))return -2;
  auto j=w->structuralWorkshops.find(old);
  if(j==w->structuralWorkshops.end()||j->second.recipe!=recipe||j->second.orders||j->second.progress||j->second.automatic||j->second.activeAuto||!w->structuralStockpiles.count(old)||!w->freeStockpiles.count(old))return -2;
  if(w->shared_footprint(replacement)||w->terrain_footprint_reserved(replacement)||w->bridge_footprint(replacement)||w->construction_owned(replacement)||w->constructionTargets.count(replacement)||w->structuralWorkshops.count(replacement)||w->structuralStockpiles.count(replacement)||w->freeStockpiles.count(replacement)||!w->walkable(replacement)||std::as_const(w->tiles)[replacement].stairs||w->unsafe_heat(replacement))return -2;
  auto occupied=[&](int cell){auto at=w->itemsByTile.find(cell);return at!=w->itemsByTile.end()&&!at->second.empty();};
  if(occupied(old)||occupied(replacement)||w->smeltHeld.count(old)||w->smeltHeld.count(replacement))return -2;
  for(const auto& v:w->items)if(v.destination==old||v.destination==replacement)return -2;
  if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.reserve(w->journal.size()+1);}
  DFWorld backup(*w);prepare_lifecycle_rollback(backup,w);
  try{
   // Allocate destination index first; extracted nodes retain their payload.
   w->free_destination_insert(replacement);w->free_destination_erase(old);
   auto stock=w->structuralStockpiles.extract(old);stock.value()=replacement;w->structuralStockpiles.insert(std::move(stock));
   auto job=w->structuralWorkshops.extract(old);job.key()=replacement;w->structuralWorkshops.insert(std::move(job));
   auto mapping=w->constructionTargets.extract(old);mapping.key()=replacement;w->constructionTargets.insert(std::move(mapping));
   w->pending_membership_changed(old);w->pending_membership_changed(replacement);
   w->pendingSupport.erase(old);w->pendingSupport.erase(replacement);w->destinationIndexValid=false;w->clearanceIndexValid=false;w->pendingFreeValid=false;w->workshopComponentValid=false;
   // Phases 1/2 use staging-keyed worklist entries, unlike wall/stair
   // phase 0. Remove the old pending key before publishing the new one.
   // A cold restored world will rebuild the same keys at synchronization.
   if(recipe>=11){
    w->retire_structure_work(target);
    w->erase_structure_certificate(target);
    w->register_structure_work(target,recipe,replacement);
   }
   int afterRecipe=0,afterUid=0;
   if(!w->sharedStaging->release(id,SS::completed)||df_get_construction_provenance(w,t[0],t[1],t[2],&afterRecipe,&afterUid)!=2||afterRecipe!=recipe||afterUid!=uid||!w->audit_logistics()){*w=std::move(backup);return -3;}
   if(w->recording)w->journal.push_back({w->s.tick,223,int32_t(id),replacement,0});return 0;
  }catch(...){*w=std::move(backup);return -3;}
 }catch(...){return -3;}
}
// Typed group intent. Every member uses a distinct staging tile inside its
// group; stages may be shared between groups. No partial lease acquisition.
struct SharedGroupSite {int target,stage,recipe;};
static int32_t enqueue_shared_group(DFWorld* w,uint32_t priority,const SharedGroupSite* input,size_t count,const uint32_t* dependencies,size_t depCount,uint32_t* id){if(w)w->schedulerGeneration.invalidate();
 if(!w||!id||!input||!count||count>32||priority>255||depCount>64||(depCount&&!dependencies))return -1;
 if(!w->sharedStaging)return -2;
 try{
  std::vector<SharedGroupSite> sites(input,input+count);
  std::sort(sites.begin(),sites.end(),[](const SharedGroupSite& x,const SharedGroupSite& y){return x.target<y.target;});
  std::vector<uint32_t> targets,recipes,deps;if(depCount)deps.assign(dependencies,dependencies+depCount);
  std::sort(deps.begin(),deps.end());if(std::adjacent_find(deps.begin(),deps.end())!=deps.end())return -1;
  for(size_t i=0;i<count;++i){
   auto [target,stage,recipe]=sites[i];
   if(target<0||stage<0||size_t(target)>=w->tiles.size()||size_t(stage)>=w->tiles.size()||target==stage||recipe<7||recipe>14)return -1;
   for(size_t j=0;j<i;++j)if(target==sites[j].target||target==sites[j].stage||stage==sites[j].target||stage==sites[j].stage)return -1;
   auto t=w->pos(target),a=w->pos(stage);
   if(t[2]!=a[2]||std::abs(t[0]-a[0])+std::abs(t[1]-a[1])!=1)return -2;
   if(w->project_owns_target(target)||w->bridge_footprint(target)||w->bridge_footprint(stage)||w->terrain_footprint_reserved(target)||w->terrain_footprint_reserved(stage)||w->explicit_construction_stage(target)>=0||!w->pass(target)||w->tiles[target].stairs||w->tiles[target].water||w->structuralStockpiles.count(target))return -2;
   if((recipe==8||recipe==10)&&t[2]+1>=w->c.levels)return -2;
   if((recipe==9||recipe==10)&&t[2]==0)return -2;
   if((recipe>=11&&!w->infrastructure_supported(target,recipe))||(recipe>=8&&recipe<=10&&!w->staircase_supported(target)))return -2;
   if(!w->sharedStaging->lease(uint32_t(stage))&&construction_pair_preflight(w,target,stage,recipe,false,false))return -2;
   targets.push_back(uint32_t(target));recipes.push_back(uint32_t(recipe));
  }
  if(w->recording){size_t entries=1+count+depCount;if(entries>1000000-w->journal.size())return -2;w->journal.reserve(w->journal.size()+entries);}
  DFWorld backup(*w);prepare_lifecycle_rollback(backup,w);
  try{
   const auto project=w->constructionProjects->create(priority,std::move(targets),deps,std::move(recipes));
   if(!project){*w=std::move(backup);return -2;}
   for(auto q:sites)if(!w->sharedStaging->enqueue(project,uint32_t(q.target),uint32_t(q.stage),uint32_t(q.recipe),priority)){*w=std::move(backup);return -2;}
   if(!w->audit_logistics()){*w=std::move(backup);return -3;}
   if(w->recording){
    w->journal.push_back({w->s.tick,224,int32_t(priority),int32_t(count),int32_t(depCount)});
    for(auto q:sites)w->journal.push_back({w->s.tick,225,q.target,q.stage,q.recipe});
    for(auto d:deps)w->journal.push_back({w->s.tick,226,int32_t(d),0,0});
   }
   *id=project;return 0;
  }catch(...){*w=std::move(backup);return -3;}
 }catch(...){return -3;}
}
// Global arbitration considers complete physical groups, not individual
// per-stage winners. Age is measured in later successful project admissions,
// so the existing canonical project sequence is sufficient for replay.
struct SharedSelectionStats {size_t historyVisits=0,projectVisits=0,physicalChecks=0,leasedStages=0;};
// Internal selection result: 0 means no eligible project, 1..record_limit
// is a project ID, and the reserved sentinel means operational failure.
// The optional flag mirrors the sentinel; no caller needs to reconstruct
// an exception or mistake allocation exhaustion for an idle scheduler.
static constexpr uint32_t global_shared_selection_failed=std::numeric_limits<uint32_t>::max();
static constexpr uint32_t global_shared_selection_deferred=global_shared_selection_failed-1;
static_assert(global_shared_selection_deferred>fortress::ConstructionProjects::record_limit,"selection status must not alias a project ID");
static FE_GLOBAL_SHARED_NOINLINE uint32_t next_global_shared_group(const DFWorld* w,SharedSelectionStats* stats=nullptr,bool* failed=nullptr,DFWorld::GlobalSupportBudget* budget=nullptr){
 FE_GLOBAL_SHARED_SITE("selection_entry");
 if(failed)*failed=false;
 if(stats)*stats={};
 if(!DFWorld::global_charge(budget))return global_shared_selection_deferred;
 if(!w||!w->sharedStaging||!w->constructionProjects)return 0;
 using SS=fortress::SharedStagingRequests::State;
 constexpr size_t slots=fortress::ConstructionProjects::record_limit+1;
 std::array<uint32_t,slots> counts{};
 std::array<bool,slots> possible{};
 const size_t used=w->structuralWorkshops.size(),limit=w->workshop_limit();
 if(used>=limit)return 0;
 FE_GLOBAL_SHARED_SITE("project_readiness");
 for(const auto& e:w->constructionProjects->records()){
  if(!DFWorld::global_charge(budget))return global_shared_selection_deferred;
  if(stats)++stats->projectVisits;
  if(!e.first||e.first>=slots)return 0;
  possible[e.first]=w->constructionProjects->ready(e.first)&&e.second.targets.size()<=limit-used;
 }
 // Collect once instead of an O(history) lease scan per candidate.
 FE_GLOBAL_SHARED_SITE("lease_collection");
 std::array<uint32_t,fortress::SharedStagingRequests::record_limit> leases;size_t leaseCount=0;
 for(const auto& e:w->sharedStaging->records()){
  if(!DFWorld::global_charge(budget))return global_shared_selection_deferred;
  if(stats)++stats->historyVisits;
  if(e.second.state==SS::leased){if(leaseCount==leases.size())return 0;leases[leaseCount++]=e.second.stage;}
 }
 FE_GLOBAL_SHARED_SITE("lease_sort");
 // Charge a conservative deterministic sort allowance before sorting.
 if(!DFWorld::global_charge(budget,leaseCount*16))return global_shared_selection_deferred;
 std::sort(leases.begin(),leases.begin()+leaseCount);if(stats)stats->leasedStages=leaseCount;
 FE_GLOBAL_SHARED_SITE("request_screening");
 for(const auto& e:w->sharedStaging->records()){
  if(!DFWorld::global_charge(budget))return global_shared_selection_deferred;
  if(stats)++stats->historyVisits;
  const auto& q=e.second;if(!q.project||q.project>=slots)return 0;if(!possible[q.project])continue;
  if(q.state!=SS::queued||std::binary_search(leases.begin(),leases.begin()+leaseCount,q.stage)){
   possible[q.project]=false;continue;
  }
  if(stats)++stats->physicalChecks;
  const int rc=global_pair_preflight(w,int(q.target),int(q.stage),int(q.recipe),false,budget);
  if(rc==-4){FE_GLOBAL_SHARED_SITE("selection_budget_deferred");return global_shared_selection_deferred;}
  if(rc==-3){
   FE_GLOBAL_SHARED_SITE("selection_operational_failure");
   if(failed)*failed=true;
   return global_shared_selection_failed;
  }
  FE_GLOBAL_SHARED_SITE("request_screening");
  if(rc){possible[q.project]=false;continue;}
  ++counts[q.project];
 }
 FE_GLOBAL_SHARED_SITE("winner_scoring");
 uint32_t best=0,score=0;
 for(const auto& e:w->constructionProjects->records()){
  if(!DFWorld::global_charge(budget))return global_shared_selection_deferred;
  if(stats)++stats->projectVisits;
  const auto& p=e.second;
  if(!possible[p.id]||!counts[p.id]||counts[p.id]!=p.targets.size())continue;
  const uint32_t age=w->constructionProjects->next_id()-1-p.id;
  const uint32_t effective=std::min(255u,p.priority+age);
  if(!best||effective>score){best=p.id;score=effective;}
 }
 FE_GLOBAL_SHARED_SITE("selection_complete");
 return best;
}
// Private read-only selection continuation. The caller supplies a mutation
// generation, advances it on any world mutation, and discards state before
// rollback, load or replacement. This is not yet a tick-owned generation.
static constexpr uint32_t global_shared_selection_invalidated=global_shared_selection_deferred-1;
static_assert(global_shared_selection_invalidated>fortress::ConstructionProjects::record_limit,"selection status collision");
struct GlobalSelectionContinuation {
 using Projects=fortress::ConstructionProjects;
 using Requests=fortress::SharedStagingRequests;
 enum class Phase {fresh,readiness,leases,sort,screen,score,terminal};
 struct ProjectRecord {uint32_t id=0,priority=0,state=0;size_t members=0,deps=0;};
 struct Check {bool seen=false;int cheap=0,stairRoot=-3,stageProof=-3;bool accepted=false;};
 Phase phase=Phase::fresh;
 const DFWorld* owner=nullptr;
 uint64_t generation=0;
 uint32_t tick=0,projectNext=0,requestNext=0,result=global_shared_selection_deferred,best=0,score=0;
 size_t journalSize=0,usedSites=0,limit=0,projectCount=0,requestCount=0,memberCount=0,dependencyCount=0,cursor=0,leaseCount=0,sortRemaining=0;
 bool surface=false,stairs=false,nutrition=false,checking=false,allowTickAdvance=false,allowLocalizedTerrain=false;
 SelectionTerrainReads terrainReads;
 size_t terrainRebases=0;
 // Separate resumable admission cursor over the already selected group.
 // Reserve bounded member publication units without repeating geology.
 size_t admissionCursor=0,admissionCount=0,admissionReserved=0;
 std::array<size_t,32> admissionIndices{};
 std::array<ProjectRecord,Projects::record_limit> projects{};
 std::array<uint32_t,Projects::total_member_limit> targets{},recipes{};
 std::array<uint32_t,Projects::record_limit*Projects::dependency_limit> dependencies{};
 std::array<Requests::Request,Requests::record_limit> requests{};
 std::array<Check,Requests::record_limit> checks{};
 std::array<uint32_t,Projects::record_limit+1> counts{};
 std::array<bool,Projects::record_limit+1> possible{};
 std::array<uint32_t,Requests::record_limit> leases{};
 DFWorld::GlobalInfrastructureContinuation topology;
 GlobalPairContinuation pair;
 SharedSelectionStats stats;
 size_t scratch_bytes()const noexcept{return pair.scratch_bytes();}
 uint32_t finish(uint32_t value)noexcept{pair.finish(-5);phase=Phase::terminal;result=value;return value;}
};
// Fixed-capacity exact registry receipts. This scans bounded metadata on
// every resume; these validation scans are not part of the slice meter.
// A stage proof depends on more than the final cheap preflight status:
 // distinguish direct, obstructed and constructed-surface staging even
 // when the assumed-positive cheap result is unchanged.
static int global_selection_stage_proof(const DFWorld* w,int a){
 if(a<0||a>=int(w->tiles.size())||!w->pass(a))return 0;
 if(!w->surfaceNavigation||w->tiles[a].stairs||w->pos(a)[2]==0||w->solid(w->neighbors(a)[4]))return 1;
 return w->destroyedSurfaces.count(a)?0:w->constructed_surface(a);
}
// Only the outer receipt may rebase inner revision guards. Rebase is
// allowed after every previously observed chunk has been validated
// against the last validated global revision. Unread chunks can change
// freely until they are first observed. All nonterrain guards stay exact.
static bool global_selection_rebase_terrain(const DFWorld* w,GlobalSelectionContinuation& st){
 const auto& grid=w->tiles;
 if(st.terrainReads.overflow||grid.lastMutation.size()>SelectionTerrainReads::capacity||
    grid.mutationRevision<st.topology.revision)return false;
 if(grid.mutationRevision==st.topology.revision)return true;
 for(size_t k=0;k<grid.lastMutation.size();++k)
  if(st.terrainReads.contains(k)&&grid.lastMutation[k]>st.topology.revision)return false;
 const auto revision=grid.mutationRevision;
 st.topology.revision=revision;
 if(st.pair.started){
  st.pair.topology.revision=revision;
  if(st.pair.infra.started){
   st.pair.infra.revision=revision;
   if(st.pair.infra.ground.phase!=DFWorld::GlobalGroundingContinuation::Phase::fresh)st.pair.infra.ground.revision=revision;
  }
  if(st.pair.ground.phase!=DFWorld::GlobalGroundingContinuation::Phase::fresh)st.pair.ground.revision=revision;
 }
 ++st.terrainRebases;return true;
}
static bool global_selection_snapshot(const DFWorld* w,GlobalSelectionContinuation& st,bool capture,uint64_t generation,bool allowTickAdvance=false,bool allowLocalizedTerrain=false){
 using State=GlobalSelectionContinuation;
 if(!w||!w->constructionProjects||!w->sharedStaging||
    w->constructionProjects->records().size()>st.projects.size()||w->sharedStaging->records().size()>st.requests.size())return false;
 if(!capture&&(st.owner!=w||st.generation!=generation||st.allowTickAdvance!=allowTickAdvance||st.allowLocalizedTerrain!=allowLocalizedTerrain||
    (allowTickAdvance?w->s.tick<st.tick:w->s.tick!=st.tick)||st.journalSize!=w->journal.size()||
    st.usedSites!=w->structuralWorkshops.size()||st.limit!=w->workshop_limit()||
    st.surface!=w->surfaceNavigation||st.stairs!=w->staircaseSupport||st.nutrition!=w->structuralNutrition||
    st.projectNext!=w->constructionProjects->next_id()||st.requestNext!=w->sharedStaging->next_id()||
    st.projectCount!=w->constructionProjects->records().size()||st.requestCount!=w->sharedStaging->records().size()))return false;
 if(allowLocalizedTerrain){
  if(!allowTickAdvance||w->tiles.lastMutation.size()>SelectionTerrainReads::capacity)return false;
  if(!capture&&!global_selection_rebase_terrain(w,st))return false;
 }
 if(!w->infrastructure_continuation_topology(st.topology,capture))return false;
 size_t pi=0,mi=0,di=0,qi=0;
 for(const auto& e:w->constructionProjects->records()){
  const auto& p=e.second;
  if(!p.id||p.id!=e.first||p.id>=st.counts.size()||p.targets.size()>st.targets.size()-mi||p.dependencies.size()>st.dependencies.size()-di)return false;
  auto& snap=st.projects[pi++];
  if(capture)snap={p.id,p.priority,uint32_t(p.state),p.targets.size(),p.dependencies.size()};
  else if(snap.id!=p.id||snap.priority!=p.priority||snap.state!=uint32_t(p.state)||snap.members!=p.targets.size()||snap.deps!=p.dependencies.size())return false;
  for(size_t i=0;i<p.targets.size();++i,++mi){
   if(capture){st.targets[mi]=p.targets[i];st.recipes[mi]=p.recipe_at(i);}
   else if(st.targets[mi]!=p.targets[i]||st.recipes[mi]!=p.recipe_at(i))return false;
  }
  for(auto d:p.dependencies){if(capture)st.dependencies[di]=d;else if(st.dependencies[di]!=d)return false;++di;}
 }
 for(const auto& e:w->sharedStaging->records()){
  const auto& q=e.second;
  if(q.id!=e.first||!q.project||q.project>=st.counts.size())return false;
  auto& old=st.requests[qi];
  if(capture)old=q;
  else {
   if(old.id!=q.id||old.project!=q.project||old.target!=q.target||old.stage!=q.stage||old.recipe!=q.recipe||old.priority!=q.priority||old.state!=q.state)return false;
   // Revalidate every already screened cheap restriction, including a
   // negative rejection that might become eligible without a terrain edit.
   const auto& checked=st.checks[qi];
   if(checked.seen){
    const GlobalPairProofs assumed{1,1};
    if(construction_pair_preflight(w,int(q.target),int(q.stage),int(q.recipe),false,false,true,nullptr,&assumed)!=checked.cheap)return false;
    if(checked.stairRoot!=-3&&global_pair_stair_root(w,int(q.target))!=checked.stairRoot)return false;
    if(checked.stageProof!=-3&&global_selection_stage_proof(w,int(q.stage))!=checked.stageProof)return false;
   }
  }
  ++qi;
 }
 if(capture){
  st.owner=w;st.generation=generation;st.tick=w->s.tick;st.journalSize=w->journal.size();st.allowTickAdvance=allowTickAdvance;st.allowLocalizedTerrain=allowLocalizedTerrain;
  st.usedSites=w->structuralWorkshops.size();st.limit=w->workshop_limit();
  st.surface=w->surfaceNavigation;st.stairs=w->staircaseSupport;st.nutrition=w->structuralNutrition;
  st.projectNext=w->constructionProjects->next_id();st.requestNext=w->sharedStaging->next_id();
  st.projectCount=pi;st.requestCount=qi;st.memberCount=mi;st.dependencyCount=di;
 }else {
  if(mi!=st.memberCount||di!=st.dependencyCount)return false;
  // Update the last validated tick only after every exact guard passed.
  st.tick=w->s.tick;
 }
 return true;
}
static FE_GLOBAL_SHARED_NOINLINE uint32_t resume_global_shared_group(const DFWorld* w,GlobalSelectionContinuation& st,uint64_t generation,DFWorld::GlobalSupportBudget& budget,bool allowTickAdvance=false,bool allowLocalizedTerrain=false){
 // Scope covers snapshot guards and every nested const terrain read.
 // Validate prior bits before reading terrain in the new slice.
 SelectionTerrainReadScope readScope(w?&w->tiles:nullptr,allowLocalizedTerrain?&st.terrainReads:nullptr);
 using Phase=GlobalSelectionContinuation::Phase;
 using SS=fortress::SharedStagingRequests::State;
 if(st.phase==Phase::fresh){
  if(!budget.charge())return global_shared_selection_deferred;
  if(!global_selection_snapshot(w,st,true,generation,allowTickAdvance,allowLocalizedTerrain))return st.finish(global_shared_selection_invalidated);
  if(st.usedSites>=st.limit)return st.finish(0);
  st.phase=Phase::readiness;
 }else{
  if(st.phase==Phase::terminal&&(st.result==global_shared_selection_failed||st.result==global_shared_selection_invalidated))return st.result;
  if(!global_selection_snapshot(w,st,false,generation,allowTickAdvance,allowLocalizedTerrain))return st.finish(global_shared_selection_invalidated);
  if(st.phase==Phase::terminal)return st.result;
 }
 if(st.phase==Phase::readiness){
  while(st.cursor<st.projectCount){
   if(!budget.charge())return global_shared_selection_deferred;
   const auto& p=st.projects[st.cursor++];
   ++st.stats.projectVisits;
   st.possible[p.id]=w->constructionProjects->ready(p.id)&&p.members<=st.limit-st.usedSites;
  }
  st.cursor=0;st.phase=Phase::leases;
 }
 if(st.phase==Phase::leases){
  while(st.cursor<st.requestCount){
   if(!budget.charge())return global_shared_selection_deferred;
   const auto& q=st.requests[st.cursor++];++st.stats.historyVisits;
   if(q.state==SS::leased)st.leases[st.leaseCount++]=q.stage;
  }
  st.sortRemaining=st.leaseCount*16;st.phase=Phase::sort;
 }
 if(st.phase==Phase::sort){
  // Accumulate the deterministic sort allowance across even one-unit
  // slices. The final bounded sort itself is not interruptible.
  const size_t amount=std::min(st.sortRemaining,budget.remaining);
  if(!budget.charge(amount))return global_shared_selection_deferred;
  st.sortRemaining-=amount;
  if(st.sortRemaining){budget.charge();return global_shared_selection_deferred;}
  std::sort(st.leases.begin(),st.leases.begin()+st.leaseCount);
  st.stats.leasedStages=st.leaseCount;st.cursor=0;st.phase=Phase::screen;
 }
 if(st.phase==Phase::screen){
  while(st.cursor<st.requestCount){
   const auto& q=st.requests[st.cursor];
   if(!st.checking){
    if(!budget.charge())return global_shared_selection_deferred;
    ++st.stats.historyVisits;
    if(!st.possible[q.project]){++st.cursor;continue;}
    if(q.state!=SS::queued||std::binary_search(st.leases.begin(),st.leases.begin()+st.leaseCount,q.stage)){
     st.possible[q.project]=false;++st.cursor;continue;
    }
    ++st.stats.physicalChecks;
    const GlobalPairProofs assumed{1,1};
    const int cheap=construction_pair_preflight(w,int(q.target),int(q.stage),int(q.recipe),false,false,true,nullptr,&assumed);
    st.checks[st.cursor]={true,cheap,cheap==0&&w->staircaseSupport&&q.recipe>=8&&q.recipe<=10?global_pair_stair_root(w,int(q.target)):-3,global_selection_stage_proof(w,int(q.stage))};
    st.checking=true;
   }
   const int rc=resume_global_pair_preflight(w,st.pair,int(q.target),int(q.stage),int(q.recipe),budget);
   if(rc==-4)return global_shared_selection_deferred;
   if(rc==-3)return st.finish(global_shared_selection_failed);
   if(rc==-5)return st.finish(global_shared_selection_invalidated);
   if(rc)st.possible[q.project]=false;
   else {++st.counts[q.project];st.checks[st.cursor].accepted=true;}
   st.pair=GlobalPairContinuation{};st.checking=false;++st.cursor;
  }
  st.cursor=0;st.phase=Phase::score;
 }
 while(st.cursor<st.projectCount){
  if(!budget.charge())return global_shared_selection_deferred;
  const auto& p=st.projects[st.cursor++];++st.stats.projectVisits;
  if(!st.possible[p.id]||!st.counts[p.id]||st.counts[p.id]!=p.members)continue;
  const uint32_t effective=std::min(255u,p.priority+st.projectNext-1-p.id);
  if(!st.best||effective>st.score){st.best=p.id;st.score=effective;}
 }
 return st.finish(st.best);
}
// Engine-managed receipt entry. All non-step mutable API entries and
// rollback invalidate the lifetime stamp. A separate opt-in policy admits
// successful forward tick progress only after exact support guards pass.
// This remains caller-driven, not automatic tick scheduling.
static uint32_t resume_owned_global_selection(const DFWorld* w,GlobalSelectionContinuation& st,DFWorld::GlobalSupportBudget& budget,bool allowTickAdvance=false,bool allowLocalizedTerrain=false){
 if(!w||!w->schedulerGeneration.value)return st.finish(global_shared_selection_invalidated);
 return resume_global_shared_group(w,st,w->schedulerGeneration.value,budget,allowTickAdvance,allowLocalizedTerrain);
}
// Guarded receipt acquisition may omit the redundant observation pass:
// the full synchronous global selector has just accepted every member,
// and designate_construction_pair still performs the authoritative live
// preflight immediately before each publication inside the rollback image.
// Manual callers and framed journal replay retain the original path.
static int32_t acquire_shared_group(DFWorld* w,uint32_t id,bool global=false,bool omitDuplicatePreflight=false,DFWorld::GlobalSupportBudget* budget=nullptr){if(w)w->schedulerGeneration.invalidate();
 if(!w||!id)return -1;if(!w->sharedStaging||!w->constructionProjects->ready(id))return -2;
 using SS=fortress::SharedStagingRequests::State;
 try{
  if(budget&&!global)return -1;
  if(global){const auto winner=next_global_shared_group(w,nullptr,nullptr,budget);if(winner==global_shared_selection_failed)return -3;if(winner==global_shared_selection_deferred)return -4;if(winner!=id)return -2;}
  auto eligible=[&](const fortress::SharedStagingRequests::Request& q)noexcept{return global?q.project==id:w->constructionProjects->ready(q.project);};
  std::array<uint32_t,32> requests{};size_t count=0;
  for(const auto& e:w->sharedStaging->records())if(e.second.project==id){
   auto q=e.second;if(count>=requests.size()||q.state!=SS::queued||w->sharedStaging->next_eligible(q.stage,eligible)!=q.id)return -2;
   if(!(global&&omitDuplicatePreflight)){
    if(int rc=global?global_pair_preflight(w,int(q.target),int(q.stage),int(q.recipe),false,budget):construction_pair_preflight(w,int(q.target),int(q.stage),int(q.recipe),false,false))return rc;
   }
   requests[count++]=q.id;
  }
  if(!count||count!=w->constructionProjects->find(id)->targets.size()||count>w->workshop_limit()-w->structuralWorkshops.size())return -2;
  // With a finite allowance, measure each still-unpublished member's
  // synchronous preflight once, then reserve the exact same work for its
  // live publication preflight. Cheap inter-member checks still run live.
  // No rollback image or worksite is created when this admission defers.
  size_t publicationWork=0;
  if(budget){
   for(size_t i=0;i<count;++i){
    const auto& q=*w->sharedStaging->find(requests[i]);
    size_t before=budget->used;
    int rc=global_pair_preflight(w,int(q.target),int(q.stage),int(q.recipe),false,budget);
    if(rc)return rc;
    publicationWork+=budget->used-before;
   }
   if(!budget->charge(publicationWork))return -4;
  }
  DFWorld::GlobalSupportBudget publicationBudget(publicationWork);
  if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.reserve(w->journal.size()+1);}
  DFWorld backup(*w);prepare_lifecycle_rollback(backup,w);
  try{
   const bool record=w->recording;w->recording=false;
   for(size_t i=0;i<count;++i){
    auto q=*w->sharedStaging->find(requests[i]);
    int rc=designate_construction_pair(w,int(q.target),int(q.stage),int(q.recipe),false,true,global,budget?&publicationBudget:nullptr);
    if(rc||!w->sharedStaging->acquire_eligible(q.id,eligible)){*w=std::move(backup);return rc?rc:-3;}
   }
   w->recording=record;
   if(!w->audit_logistics()){*w=std::move(backup);return -3;}
   if(record)w->journal.push_back({w->s.tick,global?229:227,int32_t(id),0,0});return 0;
  }catch(...){*w=std::move(backup);return -3;}
 }catch(...){return -3;}
}
// The receipt is an admission guard, not permission to skip the existing
// synchronous winner selection or atomic physical publication. Consume
// the receipt before the transaction, even if the transaction rejects.
static int32_t acquire_owned_global_selection(DFWorld* w,GlobalSelectionContinuation& st,uint32_t id,DFWorld::GlobalSupportBudget* budget=nullptr){
 if(!w||!id||id>fortress::ConstructionProjects::record_limit)return -1;
 if(st.phase!=GlobalSelectionContinuation::Phase::terminal||st.result!=id)return -2;
 DFWorld::GlobalSupportBudget zero(0);
 if(resume_owned_global_selection(w,st,zero,st.allowTickAdvance,st.allowLocalizedTerrain)!=id)return -5;
 st.finish(global_shared_selection_invalidated);
 return acquire_shared_group(w,id,true,true,budget);
}
// Private caller-driven world-owned selector. Lazy allocation is not
// canonical; no automatic tick invocation or save-envelope change.
// A stale or failed receipt is discarded, never silently reused.
static uint32_t advance_world_scheduler(DFWorld* w,DFWorld::GlobalSupportBudget& budget){
 if(!w||!w->sharedStaging||!w->constructionProjects)return 0;
 auto& slot=w->schedulerStorage.selection;
 if(!slot){
  if(!budget.remaining){budget.charge();return global_shared_selection_deferred;}
  try{slot=std::make_shared<GlobalSelectionContinuation>();}
  catch(const std::bad_alloc&){return global_shared_selection_failed;}
 }
 auto result=resume_owned_global_selection(w,*slot,budget,true,true);
 if(result==global_shared_selection_failed||result==global_shared_selection_invalidated)slot.reset();
 return result;
}
static int32_t acquire_world_scheduler(DFWorld* w,uint32_t id,DFWorld::GlobalSupportBudget& budget){
 if(!w||!id)return -1;
 if(!w->schedulerStorage.selection)return -2;
 // Detach before mutation: rollback may clear the world's storage.
 auto receipt=std::move(w->schedulerStorage.selection);
 return acquire_owned_global_selection(w,*receipt,id,&budget);
}
// Experimental receipt authority: keep a completed, fully revalidated
// global selection through incremental admission. No new geological query
// is necessary if all its exact dependency receipts are still valid.
// Publication is atomic and synchronous; units meter record screening and
// member admission, not backup, lease scan, audit or allocator latency.
static int32_t resume_world_scheduler_acquisition(DFWorld* w,uint32_t id,DFWorld::GlobalSupportBudget& budget,bool dueTickRollbackOwned=false){
 if(!w||!id||id>fortress::ConstructionProjects::record_limit)return -1;
 auto receipt=w->schedulerStorage.selection; // lifetime pin across rollback
 if(!receipt||receipt->phase!=GlobalSelectionContinuation::Phase::terminal||receipt->result!=id)return -2;
 auto& st=*receipt;
 auto discard=[&](int rc){st.finish(global_shared_selection_invalidated);w->schedulerStorage.selection.reset();return rc;};
 DFWorld::GlobalSupportBudget zero(0);
 if(resume_owned_global_selection(w,st,zero,st.allowTickAdvance,st.allowLocalizedTerrain)!=id)return discard(-5);
 if(!st.possible[id]||!st.counts[id]||st.counts[id]>st.admissionIndices.size())return discard(-2);
 using SS=fortress::SharedStagingRequests::State;
 while(st.admissionCursor<st.requestCount){
  if(!budget.charge())return -4;
  const size_t index=st.admissionCursor++;
  const auto& q=st.requests[index];if(q.project!=id)continue;
  const auto& proof=st.checks[index];
  if(q.state!=SS::queued||!proof.seen||!proof.accepted||proof.cheap||proof.stageProof<=0||st.admissionCount==st.admissionIndices.size())return discard(-2);
  // Public admission already enforces disjointness. Recheck here rather
  // than rely on malformed or synthetic registry records for authority.
  for(size_t i=0;i<st.admissionCount;++i){
   const auto& p=st.requests[st.admissionIndices[i]];
   if(q.target==p.target||q.target==p.stage||q.stage==p.target||q.stage==p.stage)return discard(-2);
  }
  st.admissionIndices[st.admissionCount++]=index;
 }
 if(st.admissionCount!=st.counts[id]||!w->constructionProjects->ready(id)||
    st.admissionCount!=w->constructionProjects->find(id)->targets.size()||
    w->structuralWorkshops.size()>w->workshop_limit()||
    st.admissionCount>w->workshop_limit()-w->structuralWorkshops.size())return discard(-2);
 while(st.admissionReserved<st.admissionCount){
  if(!budget.charge())return -4;
  ++st.admissionReserved;
 }
 // No mutation between validation and publication, under serialized
 // engine access. Recheck lease authority and support class for every
 // member immediately before publication. Adding an incomplete worksite
 // does not change completed surfaces or geological support.
 auto eligible=[&](const fortress::SharedStagingRequests::Request& q)noexcept{return q.project==id;};
 const GlobalPairProofs supported{1,1};
 auto topologyValid=[&](){return st.surface==w->surfaceNavigation&&st.stairs==w->staircaseSupport&&st.nutrition==w->structuralNutrition&&w->infrastructure_continuation_topology(st.topology,false);};
 w->schedulerStorage.selection.reset();
 st.finish(global_shared_selection_invalidated);
 w->schedulerGeneration.invalidate();
 // Automatic due ticks already own a complete prepared rollback
 // image from before ordinary simulation. On that path, any publication
 // error is propagated to df_step, which restores the entire tick.
 auto publish=[&](){
  struct PublicationRecording {
   DFWorld* world;bool old;
   explicit PublicationRecording(DFWorld* p):world(p),old(p->recording){p->recording=false;}
   ~PublicationRecording(){world->recording=old;}
  } recording(w);
  for(size_t i=0;i<st.admissionCount;++i){
   const size_t index=st.admissionIndices[i];const auto& q=st.requests[index];const auto& proof=st.checks[index];
   if(!topologyValid()||global_selection_stage_proof(w,int(q.stage))!=proof.stageProof||
      (proof.stairRoot!=-3&&global_pair_stair_root(w,int(q.target))!=proof.stairRoot)||
      w->sharedStaging->next_eligible(q.stage,eligible)!=q.id)return -5;
   int rc=designate_construction_pair(w,int(q.target),int(q.stage),int(q.recipe),false,true,true,nullptr,&supported);
   if(rc||!w->sharedStaging->acquire_eligible(q.id,eligible))return rc?rc:-3;
  }
  if(!topologyValid()||!w->audit_logistics())return -3;
  if(recording.old)w->journal.push_back({w->s.tick,229,int32_t(id),0,0});
  return 0;
 };
 try{
  if(dueTickRollbackOwned){
   // No direct caller may use this path with journal recording enabled.
   if(w->recording)return -3;
   return publish();
  }
  if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.reserve(w->journal.size()+1);}
  DFWorld backup(*w);prepare_lifecycle_rollback(backup,w);
#ifdef FE_GLOBAL_SHARED_FAULT_TRACE
  if(global_shared_receipt_backup_probe)global_shared_receipt_backup_probe();
#endif
  try{int rc=publish();if(rc)*w=std::move(backup);return rc;}
  catch(...){*w=std::move(backup);return -3;}
 }catch(...){return -3;}
}
// Private opt-in command; recorded once as canonical configuration.
// Disable with three zero arguments. An identical configuration is
// idempotent and retains its current epoch/credit.
static int32_t configure_automatic_shared_scheduler(DFWorld* w,uint32_t period,uint32_t initial,uint32_t ceiling){
 if(!w)return -1;
 AutomaticSharedScheduler next;
 if(period){next={w->s.tick,period,initial,ceiling,initial,w->automaticSharedScheduler.lifecycle};}
 else if(initial||ceiling)return -1;
 if(!next.valid(w->s.tick))return -1;
 if(period&&(!w->sharedStaging||!w->constructionProjects||!w->graphSupport||!w->foundationSupport))return -2;
 const auto& old=w->automaticSharedScheduler;
 if(old.period==period&&old.initial==initial&&old.ceiling==ceiling)return 0;
 try{
  if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.reserve(w->journal.size()+1);}
  w->schedulerGeneration.invalidate();w->schedulerStorage.selection.reset();w->schedulerStorage.clear_automatic();
  w->automaticSharedScheduler=next;
  if(w->recording)w->journal.push_back({w->s.tick,230,int32_t(period),int32_t(initial),int32_t(ceiling)});
  return 0;
 }catch(...){return -3;}
}
// Independently opt in to automatic project activation and completion.
// No change to the acquisition-only envelope175 behaviour.
static int32_t configure_automatic_shared_lifecycle(DFWorld* w,bool enabled){
 if(!w)return -1;
 if(enabled&&!w->automaticSharedScheduler.period)return -2;
 if(w->automaticSharedScheduler.lifecycle==enabled)return 0;
 try{
  if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.reserve(w->journal.size()+1);}
  w->schedulerGeneration.invalidate();w->schedulerStorage.selection.reset();w->schedulerStorage.clear_automatic();
  w->automaticSharedScheduler.lifecycle=enabled;
  if(w->recording)w->journal.push_back({w->s.tick,231,enabled?1:0,0,0});
  return 0;
 }catch(...){return -3;}
}
// Completion is certified by the same original-kit provenance contract
// as the public project-completion operation, in ascending project ID.
static int32_t automatic_shared_complete_ready(DFWorld* w){
 using PS=fortress::ConstructionProjects::State;
 for(const auto& e:w->constructionProjects->records()){
  const auto& p=e.second;if(p.state!=PS::active)continue;
  bool ready=true;
  for(size_t i=0;i<p.targets.size();++i){
   auto pos=w->pos(int(p.targets[i]));int recipe=0,uid=0;
   if(df_get_construction_provenance(w,pos[0],pos[1],pos[2],&recipe,&uid)!=2||uint32_t(recipe)!=p.recipe_at(i)||uid<=0){ready=false;break;}
  }
  if(ready&&change_construction_project(w,p.id,216))return -3;
 }
 return 0;
}
// Activate at most one acquired draft each epoch, using the existing
// authoritative activation ordering and dependency/lease guards.
static int32_t automatic_shared_activate_ready(DFWorld* w){
 const auto id=w->next_project_ready();
 return id?change_construction_project(w,id,215):0;
}
// This boundary is called only from a rollback-protected due tick.
// Ignore caller-owned receipts. A deferred automatic prefix is only a
// derived acceleration: debit its full logical work again at each epoch.
// Cold load, replay and warm execution therefore get the same allowance.
// Rebase only across unread terrain chunks; lifetime and journal changes
// still invalidate automatic work. All nonterrain guards remain exact.
// Auto publication is a deterministic tick effect, not a journal229
// command. Explicit manual/receipt acquisitions still record normally.
static int32_t automatic_shared_scheduler_boundary(DFWorld* w){
 auto& policy=w->automaticSharedScheduler;
 if(!policy.due(w->s.tick))return 0;
 if(!policy.valid(w->s.tick)||!w->sharedStaging||!w->constructionProjects)return -3;
 struct RecordGuard {
  DFWorld* world;bool old;
  explicit RecordGuard(DFWorld* p):world(p),old(p->recording){p->recording=false;}
  ~RecordGuard(){world->recording=old;}
 } record(w);
 auto& storage=w->schedulerStorage;
 storage.selection.reset();
 if(policy.lifecycle&&automatic_shared_complete_ready(w))return -3;
 DFWorld::GlobalSupportBudget budget(policy.credit);
 size_t reused=0;
 auto finish=[&](bool deferred){
  storage.clear_automatic();
  if(deferred&&storage.selection&&budget.used){
   storage.automatic=std::move(storage.selection);
   storage.automaticWork=budget.used;
  }
  storage.selection.reset();
  if(deferred)policy.deferred();else policy.completed();
  if(policy.lifecycle&&automatic_shared_activate_ready(w))return -3;
#ifdef FE_GLOBAL_SHARED_FAULT_TRACE
  if(global_shared_auto_work_probe)global_shared_auto_work_probe(reused,budget.used,deferred);
#endif
  return 0;
 };
 // In lifecycle mode, no queued request means no acquisition can occur.
 // Avoid allocating selector metadata and rescanning geological support
 // merely to rediscover idle while existing active projects are building.
 if(policy.lifecycle){
  bool queued=false;
  for(const auto& e:w->sharedStaging->records())if(e.second.state==fortress::SharedStagingRequests::State::queued){queued=true;break;}
  if(!queued)return finish(false);
 }
 // The old prefix is never authoritative on its own. Exact registry,
 // topology and screened cheap guards are checked before charging credit.
 // Reuse the existing localized dependency receipt: every previously
 // read chunk (including negative frontier reads) must be unchanged.
 // The snapshot validates before rebasing nested revision guards. A
 // public mutation still changes generation and cannot use this path.
 if(storage.automatic&&storage.automaticWork&&storage.automaticWork<=budget.remaining){
  auto& cached=*storage.automatic;
  if(cached.generation==w->schedulerGeneration.value){
   SelectionTerrainReadScope reads(&w->tiles,&cached.terrainReads);
   if(global_selection_snapshot(w,cached,false,w->schedulerGeneration.value,true,true)){
    reused=storage.automaticWork;
    budget.charge(reused);
    storage.selection=std::move(storage.automatic);
   }
  }
 }
 storage.clear_automatic();
 uint32_t winner=advance_world_scheduler(w,budget);
 // A nested proof may discover an additional invalidation. Retry once
 // from scratch with the original logical allowance, before publication.
 if(reused&&winner==global_shared_selection_invalidated){
  storage.selection.reset();budget=DFWorld::GlobalSupportBudget(policy.credit);reused=0;
  winner=advance_world_scheduler(w,budget);
 }
 if(winner==global_shared_selection_deferred)return finish(true);
 if(winner==global_shared_selection_failed||winner==global_shared_selection_invalidated){w->schedulerStorage.selection.reset();return -3;}
 if(!winner)return finish(false);
 const int rc=resume_world_scheduler_acquisition(w,winner,budget,true);
 if(rc==-4)return finish(true);
 if(rc)return -3;
 return finish(false);
}
static int32_t cancel_shared_group(DFWorld* w,uint32_t id){if(w)w->schedulerGeneration.invalidate();
 if(!w||!id)return -1;if(!w->sharedStaging)return -2;
 using SS=fortress::SharedStagingRequests::State;
 try{
  auto p=w->constructionProjects->find(id);
  if(!p||!fortress::ConstructionProjects::owns(p->state))return -2;
  std::array<uint32_t,32> requests{};size_t count=0;
  for(const auto& e:w->sharedStaging->records())if(e.second.project==id){
   auto q=e.second;if(count>=requests.size()||!fortress::SharedStagingRequests::live(q.state))return -2;
   if(q.state==SS::leased){auto t=w->pos(int(q.target));int recipe=0,uid=0;if(df_get_construction_provenance(w,t[0],t[1],t[2],&recipe,&uid)!=1)return -2;}
   requests[count++]=q.id;
  }
  if(!count||count!=p->targets.size())return -2;
  if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.reserve(w->journal.size()+1);}
  DFWorld backup(*w);prepare_lifecycle_rollback(backup,w);
  try{
   const bool record=w->recording;w->recording=false;
   if(!w->constructionProjects->cancel(id)){*w=std::move(backup);return -2;}
   for(size_t i=0;i<count;++i){
    auto q=*w->sharedStaging->find(requests[i]);bool leased=q.state==SS::leased;
    if(!(leased?w->sharedStaging->release(q.id,SS::cancelled):w->sharedStaging->cancel(q.id))){*w=std::move(backup);return -3;}
    if(leased){auto t=w->pos(int(q.target));int rc=abandon_construction_unchecked(w,t[0],t[1],t[2]);if(rc){*w=std::move(backup);return rc;}}
   }
   w->recording=record;
   if(!w->audit_logistics()){*w=std::move(backup);return -3;}
   if(record)w->journal.push_back({w->s.tick,228,int32_t(id),0,0});return 0;
  }catch(...){*w=std::move(backup);return -3;}
 }catch(...){return -3;}
}
// Public feature226 wrappers retain the internal transaction and framed replay.
int32_t DF_CALL df_enable_construction_projects(DFWorld* w){if(w)w->schedulerGeneration.invalidate();return enable_construction_projects(w);}
int32_t DF_CALL df_get_construction_projects_enabled(const DFWorld* w){return w?int32_t(bool(w->constructionProjects)):-1;}
int32_t DF_CALL df_designate_construction_blueprint(DFWorld* w,uint32_t priority,const uint32_t* targets,const uint32_t* staging,int32_t count,const uint32_t* deps,int32_t depCount,uint32_t* id){if(w)w->schedulerGeneration.invalidate();
 if(!w||!targets||!staging||!id||count<1||count>32||depCount<0||depCount>64||(depCount&&!deps)||priority>255)return -1;
 std::array<std::pair<int,int>,32> pairs{};
 for(int i=0;i<count;++i){if(targets[i]>=w->tiles.size()||staging[i]>=w->tiles.size())return -1;pairs[i]={int(targets[i]),int(staging[i])};}
 return designate_construction_blueprint(w,priority,pairs.data(),size_t(count),deps,size_t(depCount),id);
}
int32_t DF_CALL df_activate_construction_project(DFWorld* w,uint32_t id){if(w)w->schedulerGeneration.invalidate();return change_construction_project(w,id,215);}
int32_t DF_CALL df_complete_construction_project(DFWorld* w,uint32_t id){if(w)w->schedulerGeneration.invalidate();return change_construction_project(w,id,216);}
int32_t DF_CALL df_cancel_construction_project(DFWorld* w,uint32_t id){if(w)w->schedulerGeneration.invalidate();return change_construction_project(w,id,217);}
int32_t DF_CALL df_copy_construction_projects(const DFWorld* w,uint32_t* out,int32_t cap){
 if(!w||cap<0||(!out&&cap))return -1;if(!w->constructionProjects)return -2;
 int n=int(w->constructionProjects->records().size());if(!out)return n;if(cap<n)return -1;
 for(const auto& e:w->constructionProjects->records())*out++=e.first;return n;
}
int32_t DF_CALL df_copy_construction_project_info(const DFWorld* w,uint32_t id,uint32_t* out,int32_t cap){
 if(!w||!id||cap<0||(!out&&cap))return -1;if(!w->constructionProjects)return -2;
 auto p=w->constructionProjects->find(id);if(!p)return -2;if(!out)return 7;if(cap<7)return -1;
 using State=fortress::ConstructionProjects::State;uint32_t live=0;
 if(p->state==State::completed)live=uint32_t(p->targets.size());
 else if(p->state==State::active||p->state==State::draft)for(size_t i=0;i<p->targets.size();++i){
  auto q=w->pos(int(p->targets[i]));int r=0,u=0;if(df_get_construction_provenance(w,q[0],q[1],q[2],&r,&u)==2&&uint32_t(r)==p->recipe_at(i)&&u>0)++live;
 }
 std::array<uint32_t,7> words{id,p->priority,uint32_t(p->state),uint32_t(p->targets.size()),live,uint32_t(p->dependencies.size()),uint32_t(w->project_ready_for_activation(id))};
 std::copy(words.begin(),words.end(),out);return 7;
}
int32_t DF_CALL df_copy_construction_project_members(const DFWorld* w,uint32_t id,int32_t kind,uint32_t* out,int32_t cap){
 if(!w||!id||kind<0||kind>1||cap<0||(!out&&cap))return -1;if(!w->constructionProjects)return -2;
 auto p=w->constructionProjects->find(id);if(!p)return -2;
 const auto& members=kind?p->dependencies:p->targets;int n=int(members.size());if(!out)return n;if(cap<n)return -1;
 std::copy(members.begin(),members.end(),out);return n;
}
// Feature227 publishes the qualified internal typed transaction.
int32_t DF_CALL df_designate_typed_construction_blueprint(DFWorld* w,uint32_t priority,const uint32_t* targets,const uint32_t* staging,const uint32_t* recipes,int32_t count,const uint32_t* deps,int32_t depCount,uint32_t* id){if(w)w->schedulerGeneration.invalidate();
 if(!w||!targets||!staging||!recipes||!id||count<1||count>32||depCount<0||depCount>64||(depCount&&!deps)||priority>255)return -1;
 std::array<std::pair<int,int>,32> pairs{};std::array<int,32> kinds{};
 for(int i=0;i<count;++i){
  if(targets[i]>=w->tiles.size()||staging[i]>=w->tiles.size()||recipes[i]<7||recipes[i]>14)return -1;
  pairs[i]={int(targets[i]),int(staging[i])};kinds[i]=int(recipes[i]);
 }
 return designate_construction_blueprint(w,priority,pairs.data(),size_t(count),deps,size_t(depCount),id,kinds.data());
}
int32_t DF_CALL df_copy_construction_project_recipes(const DFWorld* w,uint32_t id,uint32_t* out,int32_t cap){
 if(!w||!id||cap<0||(!out&&cap))return -1;if(!w->constructionProjects)return -2;
 auto p=w->constructionProjects->find(id);if(!p)return -2;
 int n=int(p->targets.size());if(!out)return n;if(cap<n)return -1;
 for(int i=0;i<n;++i)out[i]=p->recipe_at(size_t(i));return n;
}
int32_t DF_CALL df_copy_construction_project_estimate(const DFWorld* w,uint32_t id,uint32_t* out,int32_t cap){
 if(!w||!id||cap<0||(!out&&cap))return -1;if(!w->constructionProjects)return -2;
 auto p=w->constructionProjects->find(id);if(!p)return -2;if(!out)return 2;if(cap<2)return -1;
 uint32_t kits=0,ticks=0;
 for(size_t i=0;i<p->targets.size();++i){const auto recipe=DFWorld::structural_recipe(int(p->recipe_at(i)));kits+=recipe.primaryQty;ticks+=recipe.ticks;}
 out[0]=kits;out[1]=ticks;return 2;
}
// Feature228 publishes the qualified shared transactions and canonical
// scheduler configuration. Keep the private replay command implementations
// as the single mutation authority.
int32_t DF_CALL df_enable_shared_staging(DFWorld* w){return enable_shared_staging(w);}
int32_t DF_CALL df_enqueue_shared_group(DFWorld* w,uint32_t priority,const uint32_t* targets,const uint32_t* stages,const uint32_t* recipes,int32_t count,const uint32_t* deps,int32_t depCount,uint32_t* id){
 if(!w||!targets||!stages||!recipes||!id||count<1||count>32||depCount<0||depCount>64||(depCount&&!deps)||priority>255)return -1;
 std::array<SharedGroupSite,32> sites{};
 for(int i=0;i<count;++i){
  if(targets[i]>=w->tiles.size()||stages[i]>=w->tiles.size()||recipes[i]<7||recipes[i]>14)return -1;
  sites[i]={int(targets[i]),int(stages[i]),int(recipes[i])};
 }
 return enqueue_shared_group(w,priority,sites.data(),size_t(count),deps,size_t(depCount),id);
}
int32_t DF_CALL df_cancel_shared_group(DFWorld* w,uint32_t id){return cancel_shared_group(w,id);}
int32_t DF_CALL df_migrate_completed_shared_staging(DFWorld* w,uint32_t request,uint32_t replacement){
 if(!w||replacement>=w->tiles.size())return -1;
 return migrate_completed_shared_staging(w,request,int(replacement));
}
int32_t DF_CALL df_configure_automatic_shared_scheduler(DFWorld* w,uint32_t period,uint32_t initial,uint32_t ceiling){
 return configure_automatic_shared_scheduler(w,period,initial,ceiling);
}
int32_t DF_CALL df_configure_automatic_shared_lifecycle(DFWorld* w,uint32_t enabled){
 if(enabled>1)return -1;
 return configure_automatic_shared_lifecycle(w,enabled!=0);
}
int32_t DF_CALL df_copy_automatic_shared_policy(const DFWorld* w,uint32_t* out,int32_t cap){
 if(!w||cap<0||(!out&&cap))return -1;if(!out)return 8;if(cap<8)return -1;
 const auto& p=w->automaticSharedScheduler;
 const std::array<uint32_t,8> words{uint32_t(bool(w->sharedStaging)),p.epoch,p.period,p.initial,p.ceiling,p.credit,uint32_t(p.lifecycle),w->s.tick};
 std::copy(words.begin(),words.end(),out);return 8;
}
int32_t DF_CALL df_copy_shared_requests(const DFWorld* w,uint32_t project,uint32_t* out,int32_t cap){
 if(!w||cap<0||(!out&&cap))return -1;if(!w->sharedStaging)return -2;
 if(project&&!w->constructionProjects->find(project))return -2;
 int32_t n=0;for(const auto& e:w->sharedStaging->records())if(!project||e.second.project==project)++n;
 if(!out)return n;if(cap<n)return -1;
 for(const auto& e:w->sharedStaging->records())if(!project||e.second.project==project)*out++=e.first;
 return n;
}
int32_t DF_CALL df_copy_shared_request_info(const DFWorld* w,uint32_t id,uint32_t* out,int32_t cap){
 if(!w||!id||cap<0||(!out&&cap))return -1;if(!w->sharedStaging)return -2;
 const auto* q=w->sharedStaging->find(id);if(!q)return -2;if(!out)return 7;if(cap<7)return -1;
 const std::array<uint32_t,7> words{q->id,q->project,q->target,q->stage,q->recipe,q->priority,uint32_t(q->state)};
 std::copy(words.begin(),words.end(),out);return 7;
}
// Explicit salvage retains the physical construction record and its original kit.
// Legacy command 128 continues to permanently abandon a deconstructed site.
int32_t DF_CALL df_salvage_bridge_segment(DFWorld* w,int32_t x,int32_t y,int32_t z){if(w)w->schedulerGeneration.invalidate();
 if(!w)return -1;int target=w->index(x,y,z);if(target<0)return -1;
 if(!w->automaticBridgeSpans||!w->generalReconstruction||w->bridge_span(target).first<0)return -2;
 int recipe=0,uid=0;if(df_get_construction_provenance(w,x,y,z,&recipe,&uid)!=2||recipe!=13||uid<=0)return -2;
 if(w->basaltRecovery&&(w->unsafe_heat(target)||w->demolition_kit_hot(uid)))return -2;
 for(const auto& d:w->dwarves)if(d.health>0&&w->index(d.x,d.y,d.z)==target)return -2;
 if(w->recording&&w->journal.size()>=1000000)return -2;
 try{
  DFWorld backup(*w);
  backup.tiles.changedChunks.reserve(w->tiles.changedChunks.capacity());
  backup.tiles.accessChangedChunks.reserve(w->tiles.accessChangedChunks.capacity());
  backup.tiles.wakeTiles.reserve(w->tiles.wakeTiles.capacity());
  backup.structuralFrontier.reserve(w->structuralFrontier.capacity());
  backup.structuralEvents.reserve(w->structuralEvents.capacity());
  backup.corridorDigs.reserve(w->corridorDigs.capacity());
  backup.generalDigs.reserve(w->generalDigs.capacity());
  static_assert(std::is_nothrow_move_assignable<DFWorld>::value,"salvage rollback must not allocate");
  try{
   if(w->recording)w->journal.reserve(w->journal.size()+1);
   int old=w->historyDemolitionTarget;w->historyDemolitionTarget=target;
   w->destroyedSurfaces.insert(target);w->retire_structure_work(target);
   w->erase_structure_certificate(target);w->release_surface_kit(target);
   w->tiles.changed(target);w->dirty_surface_neighborhood(target);
   w->topology_removed(target);w->structural_restart();w->wake_access_on_edit(target);w->cancel_unsafe_access();
   w->demolitionJobs.erase(target);w->historyDemolitionTarget=old;
   if(w->recording)w->journal.push_back({w->s.tick,159,target,0,0});
   return 0;
  }catch(...){*w=std::move(backup);throw;}
 }catch(...){return -3;}
}
// Load failure is explicitly requested, not a new automatic tick phase.
// The initial scope excludes coupled thermal/natural-stair recovery and
// protects directly occupied solid members; deck occupants use normal gravity.
static bool overload_mode(const DFWorld* w) noexcept {
 return w->generalReconstruction&&w->surfaceGravity&&w->graphSupport&&w->logisticsAudit&&!w->thermalEnabled&&!w->naturalStairRecovery;
}
int32_t DF_CALL df_get_automatic_overload(const DFWorld* w){return w?int32_t(w->automaticOverload):-1;}
int32_t DF_CALL df_set_automatic_overload(DFWorld* w,int32_t enabled){if(w)w->schedulerGeneration.invalidate();
 if(!w||(enabled!=0&&enabled!=1))return -1;
 if(w->automaticOverload==bool(enabled))return 0;
 if(enabled&&!overload_mode(w))return -2;
 try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,207,enabled,0,0});}
  w->automaticOverload=bool(enabled);w->loadNegativeCertificate.reset();w->solidLoadTopology.reset();w->dynamicLoadCache.reset();return 0;
 }catch(...){return -3;}
}
static int get_structural_overload_impl(const DFWorld* w,int32_t* tile,int32_t* uid,uint64_t* excess,bool reuseSolidTopology){
 if(!w||!tile||!uid||!excess||tile==uid)return -1;
 if(!overload_mode(w))return -2;
 fortress::load::OverloadCandidate selected;
 int rc=0;
 if(reuseSolidTopology)rc=w->inspect_world_loads_incremental_impl(nullptr,&selected,nullptr);
 else{fortress::load::WorldSnapshot s;rc=w->inspect_world_loads(s);if(!rc)selected=s.selected;}
 if(rc)return rc;
 int32_t id=0;
 if(selected.tile>=0){
  auto p=w->pos(selected.tile);int32_t recipe=0;
  // Read provenance directly from the live record. The public status query
  // does not mutate support certificates.
  if(df_get_construction_provenance(w,p[0],p[1],p[2],&recipe,&id)!=2||id<=0)return -2;
  if(recipe!=7&&(recipe<11||recipe>14))return -2;
 }
 *tile=selected.tile;*uid=id;*excess=selected.excess;return 0;
}
int32_t DF_CALL df_get_structural_overload(const DFWorld* w,int32_t* tile,int32_t* uid,uint64_t* excess){
 return get_structural_overload_impl(w,tile,uid,excess,false);
}
// Internal callers supply a candidate from the immediately preceding read-only query.
static int apply_overload_selected(DFWorld* w,int tile,int uid,bool external){
 if(w->terrain_footprint_reserved(tile))return -2;
 if(external&&w->recording&&w->journal.size()>=1000000)return -2;
 int rc=0;
 auto p=w->pos(tile);int32_t recipe=0,live=0;
 if(df_get_construction_provenance(w,p[0],p[1],p[2],&recipe,&live)!=2||live!=uid)return -2;
 if(recipe==7||recipe==14)for(const auto& d:w->dwarves)if(d.health&&w->index(d.x,d.y,d.z)==tile)return -2;
 try{
  // All fallible work occurs on an independent COW image, including
  // topology invalidation, kit release, gravity, reservation reconciliation,
  // audit and journal publication. Reject without touching the original.
  DFWorld staged(*w);
  staged.tiles.changedChunks.reserve(w->tiles.changedChunks.capacity());
  staged.tiles.accessChangedChunks.reserve(w->tiles.accessChangedChunks.capacity());
  staged.tiles.wakeTiles.reserve(w->tiles.wakeTiles.capacity());
  // Restart clears this queue. Reuse the authoritative reservation at the
  // final nonthrowing publication boundary rather than reserving a duplicate.
  staged.structuralEvents.reserve(w->structuralEvents.capacity());
  staged.corridorDigs.reserve(w->corridorDigs.capacity());
  staged.generalDigs.reserve(w->generalDigs.capacity());
  const bool recording=staged.recording;staged.recording=false;
  if(recipe==7||recipe==14){
   rc=df_fluid_excavate(&staged,p[0],p[1],p[2]);if(rc)return rc;
  }else{
   if(!staged.surfaceKits.count(tile)||staged.destroyedSurfaces.count(tile))return -2;
   staged.destroyedSurfaces.insert(tile);staged.retire_structure_work(tile);
   staged.erase_structure_certificate(tile);staged.release_surface_kit(tile);
   staged.tiles.changed(tile);staged.dirty_surface_neighborhood(tile);
   staged.topology_removed(tile);staged.structural_restart();staged.wake_access_on_edit(tile);
   staged.cancel_unsafe_access();
  }
  staged.demolitionJobs.erase(tile);
  staged.resolve_surface_gravity();staged.reconcile_hauling();staged.cancel_unsafe_access();
  int32_t destroyedRecipe=0,destroyedUid=0;
  if(df_get_construction_provenance(&staged,p[0],p[1],p[2],&destroyedRecipe,&destroyedUid)!=3||
     destroyedRecipe!=recipe||destroyedUid!=uid)return -3;
  if(df_audit_logistics(&staged))return -3;
  fortress::load::WorldSnapshot after;if(staged.inspect_world_loads(after))return -3;
  staged.recording=recording;
  if(recording&&external)staged.journal.push_back({staged.s.tick,206,tile,uid,0});
  static_assert(std::is_nothrow_move_assignable<DFWorld>::value,"overload publication must not allocate");
  if(staged.structuralFrontier.empty()&&staged.incrementalStructural&&staged.structuralStage==1&&
     !staged.structuralHead&&!staged.structuralCursor){
   w->structuralFrontier.clear();staged.structuralFrontier.swap(w->structuralFrontier);
  }else staged.structuralFrontier.reserve(w->structuralFrontier.capacity());
  *w=std::move(staged);return 0;
 }catch(...){return -3;}
}

int32_t DF_CALL df_apply_structural_overload(DFWorld* w,int32_t expected_tile,int32_t expected_uid){if(w)w->schedulerGeneration.invalidate();
 if(!w||expected_tile<0||size_t(expected_tile)>=w->tiles.size()||expected_uid<=0)return -1;
 int32_t tile=-1,uid=0;uint64_t excess=0;
 int rc=df_get_structural_overload(w,&tile,&uid,&excess);if(rc)return rc;
 if(tile!=expected_tile||uid!=expected_uid||!excess)return -2;
 return apply_overload_selected(w,tile,uid,true);
}
// Shared classification with the dense reference graph. An allocation-free
// negative admission check avoids building a world graph for pending-only or
// destroyed-only construction inventories. Positive admission still uses the
// complete graph, including remote load transfer and canonical tie breaking.
static void classify_load_construction(const DFWorld* w,int a,int recipe,fortress::load::WorldNode& node){
 using namespace fortress::load;
 if(recipe==14&&node.support_node())node.kind=Column;
 else if(recipe==7&&node.support_node()){auto k=w->builtKits.find(a);if(k==w->builtKits.end()||!k->second.destroyed)node.kind=Wall;}
 else if(recipe>=11&&recipe<=13&&node.kind==Empty&&!w->destroyedSurfaces.count(a)){node.kind=Surface;node.recipe=uint8_t(recipe);}
}
static bool has_load_construction(const DFWorld* w){
 using namespace fortress::load;
 for(const auto& e:w->constructionTargets){
  const int a=e.second;auto it=w->structuralWorkshops.find(e.first);
  if(a<0||size_t(a)>=w->tiles.size()||it==w->structuralWorkshops.end()||it->second.orders)continue;
  WorldNode node;const auto& t=w->tiles[a];
  node.kind=t.material==1?Stone:t.material==2?Soil:Empty;
  node.blocked=w->destroyedColumns.count(a)!=0;
  classify_load_construction(w,a,it->second.recipe,node);
  if(!node.blocked&&(node.kind==Wall||node.kind==Column||node.kind==Surface))return true;
 }
 return false;
}
// One selected root failure per due boundary; existing dependent topology
// failures may cascade inside that transaction. No generated journal entry:
// replay derives the same boundary from the persisted flag and absolute tick.
// While anyone is buried or assigned rescue/access work, defer conservatively.
static int automatic_overload_boundary(DFWorld* w){
 if(!w->automaticOverload||w->constructionTargets.empty())return 0;
 if(w->tiles.size()>65536&&w->s.tick%10!=0)return 0;
 if(!overload_mode(w))return -2;
 if((w->burial&&w->burial->size())||w->rescueWorker||!w->rescueJobs.jobs().empty()||
    w->accessDig.worker||!w->corridorDigs.empty()||!w->generalDigs.empty()||
    w->terrainAccessDig.worker||w->secondaryTerrainDig.worker)return 0;
 if(!has_load_construction(w)){w->loadNegativeCertificate.reset();w->solidLoadTopology.reset();w->dynamicLoadCache.reset();return 0;}
 bool terrainMismatch=false;
 if(w->load_negative_matches(&terrainMismatch))return 0;
 // If both certificates reference the identical immutable terrain bytes,
 // a proven negative-certificate terrain mismatch also invalidates the
 // dynamic solution. Do not compare those same bytes a second time.
 if(terrainMismatch&&w->dynamicLoadCache&&w->loadNegativeCertificate&&
    w->loadNegativeCertificate->sharedTerrain.get()==&w->dynamicLoadCache->topology->terrain)
  w->dynamicLoadCache.reset();
 w->loadNegativeCertificate.reset();
 int32_t tile=-1,uid=0;uint64_t excess=0;
 int rc=get_structural_overload_impl(w,&tile,&uid,&excess,true);
 if(rc==-2)return 0;if(rc)return rc;
 if(tile<0){w->remember_load_negative();return 0;}
 rc=apply_overload_selected(w,tile,uid,false);
 return rc==-2?0:rc;
}

// Evaluate the exact removal path on an independent canonical checkpoint.
// Include immediate surface gravity without advancing worker AI, time or RNG.
// Capture authoritative reservation identities, not just aggregate counts.
// All rescue subjects are victim IDs; haul subjects are physical item IDs.
// Private C++ helpers must not inherit the public C ABI linkage (MSVC C2526).
extern "C++" {
static std::vector<DFDeconstructionReservationLoss> demolition_reservations(const DFWorld* w){
 std::vector<DFDeconstructionReservationLoss> rows;
 auto add=[&](uint32_t kind,uint32_t worker,uint32_t subject,int tile,uint32_t progress){auto p=w->pos(tile);rows.push_back({kind,worker,subject,p[0],p[1],p[2],progress});};
 auto rescue=[&](uint32_t kind,uint32_t worker,uint32_t victim,uint32_t progress){if(worker&&victim){const auto& d=w->dwarves.at(victim-1);add(kind,worker,victim,w->index(d.x,d.y,d.z),progress);}};
 if(!w->concurrentRescue)rescue(1,w->rescueWorker,w->rescueVictim,w->rescueProgress);
 for(const auto& e:w->rescueJobs.jobs())rescue(2,e.second.worker,e.second.victim,e.second.progress);
 rescue(3,w->accessDig.worker,w->accessDig.victim,w->accessDig.progress);
 for(const auto& e:w->corridorDigs)rescue(4,e.worker,e.victim,e.progress);
 for(const auto& e:w->generalDigs)rescue(5,e.worker,e.victim,e.progress);
 for(size_t i=0;i<w->hauling.size();++i)if(w->hauling[i]>=0){int slot=w->hauling[i];const auto& v=w->items[slot];add(6,uint32_t(i+1),uint32_t(w->public_id(slot)),v.destination,uint32_t(v.state));}
 for(size_t i=0;i<w->nutrition.size();++i)if(w->nutrition[i]>=0){int slot=w->nutrition[i];const auto& v=w->items[slot];add(7,uint32_t(i+1),uint32_t(w->public_id(slot)),v.tile,uint32_t(v.state));}
 if(w->productionDemolition){
  // Include every exclusively held physical input, not only the carrier's
  // current item. A cancelled multi-input transaction releases all of them.
  for(size_t i=0;i<w->hauling.size();++i)if(w->hauling[i]>=0){const auto& v=w->items[w->hauling[i]];auto range=w->smeltHeld.equal_range(v.destination);for(auto h=range.first;h!=range.second;++h)add(8,uint32_t(i+1),uint32_t(w->public_id(h->second)),v.destination,13);}
  for(size_t i=0;i<w->hauling.size();++i)if(w->hauling[i]>=0){const auto& v=w->items[w->hauling[i]];auto ws=w->structuralWorkshops.find(v.destination);if(ws!=w->structuralWorkshops.end()&&DFWorld::is_construction(ws->second.recipe))add(9,uint32_t(i+1),uint32_t(w->public_id(w->hauling[i])),w->construction_target(v.destination),ws->second.progress);}
 }
 auto key=[](const auto& r){return std::make_tuple(r.kind,r.worker,r.subject);};
 std::sort(rows.begin(),rows.end(),[&](const auto& a,const auto& b){return key(a)<key(b);});return rows;
}
// Component labels are local to each snapshot; never compare numeric roots
// across worlds. A split is a partition of an original worker component.
struct DemolitionAccessSnapshot {
 std::vector<int> workerRoots;
 std::map<int,int> stockpiles, workshops;
};
// Construct the map-bearing snapshot in the caller. Optional named-return
// elision is not a resource guarantee: MSVC node-container moves may allocate
// sentinel nodes. Do not move a partially constructed snapshot during unwind.
static void demolition_access(DFWorld* q,DemolitionAccessSnapshot& a){
 q->ensure_connectivity();a.workerRoots.assign(q->dwarves.size(),-1);
 // In coupled mode, ordinary connectivity is insufficient: a geometrically
 // redundant route may cross a hot cell. Label only heat-safe components.
 std::vector<int> safeRoots;if(q->coupledHeat)safeRoots.assign(q->tiles.size(),-1);
 auto root=[&](int t){if(!q->walkable(t))return -1;if(!q->coupledHeat)return q->root(t);if(q->unsafe_heat(t))return -1;if(safeRoots[t]>=0)return safeRoots[t];
  std::vector<int> queue{t};safeRoots[t]=t;for(size_t h=0;h<queue.size();++h){int at=queue[h];auto ns=q->neighbors(at);for(int k=0;k<6;++k){int b=ns[k];if(b<0||safeRoots[b]>=0||q->unsafe_heat(b)||!q->edge(at,b,k))continue;safeRoots[b]=t;queue.push_back(b);}}return t;};
 for(size_t i=0;i<q->dwarves.size();++i){const auto& d=q->dwarves[i];int t=q->index(d.x,d.y,d.z);if(d.health&&(!q->burial||!q->burial->buried(uint32_t(i+1))))a.workerRoots[i]=root(t);}
 auto add=[&](auto& map,int tile){int r=root(tile);if(r>=0){auto it=map.find(r);if(it==map.end()||tile<it->second)map[r]=tile;}};
 for(int t:q->structuralStockpiles)if(!q->structuralWorkshops.count(t)&&t!=q->kitchen)add(a.stockpiles,t);
 for(const auto& e:q->structuralWorkshops)if(!DFWorld::is_construction(e.second.recipe))add(a.workshops,e.first);
}
static void demolition_access_losses(const DFWorld* w,const DemolitionAccessSnapshot& before,const DemolitionAccessSnapshot& after,std::vector<DFDeconstructionReservationLoss>& losses){
 // Group by old component, then new component. Lowest worker ID in each
 // partition is a deterministic witness, with O(workers log workers) cost.
 std::map<int,std::map<int,size_t>> partitions;
 for(size_t i=0;i<before.workerRoots.size();++i)if(before.workerRoots[i]>=0&&after.workerRoots[i]>=0)partitions[before.workerRoots[i]].emplace(after.workerRoots[i],i);
 auto add=[&](uint32_t kind,size_t i,uint32_t subject,int tile){auto p=w->pos(tile);losses.push_back({kind,uint32_t(i+1),subject,p[0],p[1],p[2],0});};
 // Precompute two smallest witnesses so each worker needs only one lookup.
 std::map<int,std::pair<size_t,size_t>> witnesses;
 for(const auto& g:partitions){size_t first=SIZE_MAX,second=SIZE_MAX;for(const auto& p:g.second){size_t i=p.second;if(i<first){second=first;first=i;}else if(i<second)second=i;}witnesses.emplace(g.first,std::make_pair(first,second));}
 for(size_t i=0;i<before.workerRoots.size();++i){int a=before.workerRoots[i],b=after.workerRoots[i];if(a<0||b<0)continue;
  auto pair=witnesses.at(a);size_t peer=after.workerRoots[pair.first]==b?pair.second:pair.first;
  if(peer!=SIZE_MAX){const auto& d=w->dwarves[peer];add(10,i,uint32_t(peer+1),w->index(d.x,d.y,d.z));}
  auto service=[&](uint32_t kind,const auto& old,const auto& now){auto it=old.find(a);if(it!=old.end()&&!now.count(b))add(kind,i,uint32_t(it->second)+1,it->second);};
  service(11,before.stockpiles,after.stockpiles);service(12,before.workshops,after.workshops);
 }
}
static int32_t preview_deconstruction(const DFWorld* w,int32_t x,int32_t y,int32_t z,DFDeconstructionImpact* out,std::vector<DFDeconstructionDetail>* details,std::vector<DFDeconstructionReservationLoss>* losses=nullptr,std::vector<uint8_t>* sharedCheckpoint=nullptr,unsigned* snapshots=nullptr){
 if(!w||!out)return -1;*out={};int target=w->index(x,y,z);if(target<0)return -1;
 if(!w->generalReconstruction)return -2;
 try{
  int recipe=0,uid=0;int status=df_get_construction_provenance(w,x,y,z,&recipe,&uid);
  if(status<0)return status;if(status!=2||recipe<7||recipe>14||uid<=0)return -2;
  for(const auto& d:w->dwarves)if(d.health>0&&w->index(d.x,d.y,d.z)==target)return -2;
  auto detail=[&](uint32_t kind,int id,int from,int to){if(!details)return;auto a=w->pos(from),b=w->pos(to);details->push_back({kind,id,a[0],a[1],a[2],b[0],b[1],b[2]});};
  // Hazard discovery evaluates an unchanged source world for each target. Only
  // that batch may reuse serialized bytes; every candidate still gets a fresh clone.
  FE_DEMOLITION_SITE("preview_save");
  std::vector<uint8_t> local;auto& bytes=sharedCheckpoint?*sharedCheckpoint:local;
  if(bytes.empty()){uint32_t size=0;if(df_save_size(w,&size))return -3;std::vector<uint8_t> fresh(size);if(df_save(w,fresh.data(),size))return -3;bytes.swap(fresh);if(snapshots)++*snapshots;}
  FE_DEMOLITION_SITE("preview_load");
  std::unique_ptr<DFWorld> probe(df_load(bytes.data(),uint32_t(bytes.size())));if(!probe)return -3;
  FE_DEMOLITION_SITE("preview_reservations_before");
  std::vector<DFDeconstructionReservationLoss> old;
  std::vector<size_t> supportedConstruction;
  if(losses){old=demolition_reservations(w);if(w->productionDemolition){
   for(const auto& r:old)if(r.kind==9){size_t i=r.worker-1;int stage=probe->items[probe->hauling[i]].destination;if(probe->construction_terrain_clear(stage))supportedConstruction.push_back(i);}
  }}
  FE_DEMOLITION_SITE("preview_access_before");
  DemolitionAccessSnapshot priorAccess;if(losses&&w->egressDemolition)demolition_access(probe.get(),priorAccess);
  // Preview already owns a disposable world; no nested rollback image.
  FE_DEMOLITION_SITE("preview_deconstruct");
  int rc=deconstruct_construction_unchecked(probe.get(),x,y,z);if(rc)return rc;
  FE_DEMOLITION_SITE("preview_gravity");
  std::vector<int> beforeTiles;beforeTiles.reserve(probe->items.size());
  for(const auto& item:probe->items)beforeTiles.push_back(item.tile);
  probe->resolve_surface_gravity();
  DFDeconstructionImpact result{};
  auto isLive=[](const DFWorld* q,int a,int stage){auto b=q->builtKits.find(a);if(b!=q->builtKits.end())return !b->second.destroyed;auto job=q->structuralWorkshops.find(stage);if(job==q->structuralWorkshops.end())return false;return job->second.recipe==14?q->columnKits.count(a)&&!q->destroyedColumns.count(a):q->surfaceKits.count(a)&&!q->destroyedSurfaces.count(a);};
  for(const auto& entry:w->constructionTargets){int a=entry.second;if(a!=target&&isLive(w,a,entry.first)&&!isLive(probe.get(),a,entry.first)){++result.dependent_losses;if(details){auto p=w->pos(a);int r=0,u=0;df_get_construction_provenance(w,p[0],p[1],p[2],&r,&u);detail(1,u,a,a);}}}
  for(size_t i=0;i<w->dwarves.size();++i){const auto& old=w->dwarves[i];const auto& now=probe->dwarves[i];if(!old.health)continue;
   bool newlyBuried=probe->burial&&probe->burial->buried(uint32_t(i+1))&&(!w->burial||!w->burial->buried(uint32_t(i+1)));
   if(now.health<old.health||now.x!=old.x||now.y!=old.y||now.z!=old.z||newlyBuried){++result.workers_affected;detail(2,old.id,w->index(old.x,old.y,old.z),w->index(now.x,now.y,now.z));}
  }
  // No assignments are admitted during this preview, so losses are monotonic.
  auto active=[](const DFWorld* q){return q->generalDigs.size()+q->corridorDigs.size()+q->rescueJobs.size()+size_t(q->accessDig.worker!=0)+size_t(!q->concurrentRescue&&q->rescueWorker!=0);};
  auto prior=active(w),after=active(probe.get());if(prior>after)result.rescue_assignments_lost=uint32_t(prior-after);
  for(size_t i=0;i<beforeTiles.size();++i)if(probe->items[i].tile!=beforeTiles[i]){++result.falling_items;detail(3,w->public_id(int(i)),beforeTiles[i],probe->items[i].tile);}
  if(losses){
   // This additional reconciliation is isolated and does not change the legacy
   // aggregate preview or the authoritative world's time, RNG or reservations.
   FE_DEMOLITION_SITE("preview_reconcile");probe->reconcile_hauling();
   // A pending construction may lose its support without any live dependent
   // structure collapsing or its staging tile becoming disconnected. Mirror
   // haul()'s terrain check for newly unsupported reservations on the clone.
   for(size_t i:supportedConstruction)if(probe->hauling[i]>=0){int stage=probe->items[probe->hauling[i]].destination;if(!probe->construction_terrain_clear(stage))probe->drop_haul(i);}
   // Inspect nutrition connectivity on the clone only. A reservation that
   // survives immediate gravity may otherwise be lost on its next service tick.
   for(size_t i=0;i<probe->nutrition.size();++i)if(probe->nutrition[i]>=0){
    const auto& d=probe->dwarves[i];int a=probe->index(d.x,d.y,d.z),b=probe->items[probe->nutrition[i]].tile;
    if(!d.health||(probe->burial&&probe->burial->buried(uint32_t(i+1)))||!probe->pass(a)||!probe->pass(b)||!probe->connected(a,b))probe->release_nutrition(i);
   }
   FE_DEMOLITION_SITE("preview_reservations_after");auto now=demolition_reservations(probe.get());
   auto less=[](const auto& a,const auto& b){return std::tie(a.kind,a.worker,a.subject)<std::tie(b.kind,b.worker,b.subject);};
   std::set_difference(old.begin(),old.end(),now.begin(),now.end(),std::back_inserter(*losses),less);
   if(std::count_if(losses->begin(),losses->end(),[](const auto& r){return r.kind<=5;})!=result.rescue_assignments_lost)return -3;
   if(w->egressDemolition){FE_DEMOLITION_SITE("preview_access_after");DemolitionAccessSnapshot afterAccess;demolition_access(probe.get(),afterAccess);FE_DEMOLITION_SITE("preview_access_losses");demolition_access_losses(w,priorAccess,afterAccess,*losses);std::sort(losses->begin(),losses->end(),less);}
  }
  FE_DEMOLITION_SITE("preview_destroy");*out=result;return 0;
 }catch(...){return -3;}
}
// Bounded, rotating dependent-region discovery. Direct targets always remain
// hazards; commit safety is still evaluated by the authoritative guard.
static void collect_demolition_hazards(DFWorld* w){
 w->evacuationHazards.clear();w->hazardPreviewAttempts=w->hazardPreviewSnapshots=0;if(w->demolitionJobs.empty())return;
 try{
  std::vector<uint8_t> shared;int last=w->hazardScanCursor;
  auto it=w->demolitionJobs.begin();
  if(w->schedulingClosure)it=w->demolitionJobs.upper_bound(last);
  else std::advance(it,(uint64_t(w->s.tick)*8)%w->demolitionJobs.size());
  for(size_t n=0;n<w->demolitionJobs.size()&&w->hazardPreviewAttempts<8;++n){
   if(it==w->demolitionJobs.end())it=w->demolitionJobs.begin();int a=(it++)->first;last=a;auto p=w->pos(a);DFDeconstructionImpact impact{};std::vector<DFDeconstructionDetail> details;++w->hazardPreviewAttempts;
   int rc=preview_deconstruction(w,p[0],p[1],p[2],&impact,&details,nullptr,w->schedulingClosure?&shared:nullptr,&w->hazardPreviewSnapshots);
   if(rc==-3&&w->strict_demolition_tick_atomicity())throw std::bad_alloc();
   if(rc)continue;
   for(const auto& d:details)if(d.kind==1||d.kind==2)w->evacuationHazards.insert(w->index(d.x,d.y,d.z));
  }
  if(w->schedulingClosure)w->hazardScanCursor=last;
 }catch(...){w->evacuationHazards.clear();if(w->strict_demolition_tick_atomicity())throw;}
}
} // extern "C++"
int32_t DF_CALL df_preview_structural_deconstruction(const DFWorld* w,int32_t x,int32_t y,int32_t z,DFDeconstructionImpact* out){return preview_deconstruction(w,x,y,z,out,nullptr);}
int32_t DF_CALL df_preview_structural_deconstruction_details(const DFWorld* w,int32_t x,int32_t y,int32_t z,DFDeconstructionImpact* out,DFDeconstructionDetail* records,int32_t capacity){
 if(!out||capacity<0||(!records&&capacity))return -1;
 std::vector<DFDeconstructionDetail> details;
 int rc=preview_deconstruction(w,x,y,z,out,records?&details:nullptr);if(rc)return rc;
 uint64_t count=uint64_t(out->dependent_losses)+out->workers_affected+out->falling_items;if(count>INT32_MAX)return -3;
 if(!records)return int32_t(count);if(uint64_t(capacity)<count)return -1;
 std::copy(details.begin(),details.end(),records);return int32_t(count);
}
int32_t DF_CALL df_preview_structural_reservation_losses(const DFWorld* w,int32_t x,int32_t y,int32_t z,DFDeconstructionImpact* out,DFDeconstructionReservationLoss* records,int32_t capacity){
 if(!out||capacity<0||(!records&&capacity))return -1;
 std::vector<DFDeconstructionReservationLoss> losses;int rc=preview_deconstruction(w,x,y,z,out,nullptr,&losses);if(rc)return rc;
 if(losses.size()>INT32_MAX)return -3;if(!records)return int32_t(losses.size());if(size_t(capacity)<losses.size())return -1;
 std::copy(losses.begin(),losses.end(),records);return int32_t(losses.size());
}
int32_t DF_CALL df_operational_guarded_deconstruction(DFWorld* w,int32_t x,int32_t y,int32_t z){if(w)w->schedulerGeneration.invalidate();
 if(w&&w->coupledHeat&&w->unsafe_heat(w->index(x,y,z)))return -2;
 DFDeconstructionImpact impact{};int rc=df_preview_structural_reservation_losses(w,x,y,z,&impact,nullptr,0);if(rc<0)return rc;
 if(rc||impact.dependent_losses||impact.workers_affected||impact.rescue_assignments_lost)return -2;
 return df_deconstruct_structural_construction(w,x,y,z);
}
int32_t DF_CALL df_guarded_structural_deconstruction(DFWorld* w,int32_t x,int32_t y,int32_t z){if(w)w->schedulerGeneration.invalidate();
 if(w&&w->coupledHeat&&w->unsafe_heat(w->index(x,y,z)))return -2;
 DFDeconstructionImpact impact{};int rc=df_preview_structural_deconstruction(w,x,y,z,&impact);if(rc)return rc;
 if(impact.dependent_losses||impact.workers_affected||impact.rescue_assignments_lost)return -2;
 // Accepted operations are exactly the existing command 128, preserving its
 // historical replay semantics; the guard itself never changes state.
 return df_deconstruct_structural_construction(w,x,y,z);
}
int32_t DF_CALL df_enable_structural_history(DFWorld* w){if(w)w->schedulerGeneration.invalidate();
 if(!w)return -1;if(w->structuralHistory)return 0;
 if(!w->generalReconstruction||w->s.tick||!w->constructionTargets.empty())return -2;
 try{w->structuralEvents.reserve(DFWorld::historyLimit);if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,129,0,0,0});}w->structuralHistory=true;return 0;}catch(...){return -3;}
}
int32_t DF_CALL df_enable_structural_history_causes(DFWorld* w){if(w)w->schedulerGeneration.invalidate();
 if(!w)return -1;if(w->structuralHistoryCauses)return 0;if(!w->structuralHistory)return -2;
 try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,136,0,0,0});}w->structuralHistoryCauses=true;return 0;}catch(...){return -3;}
}
int32_t DF_CALL df_copy_structural_history(const DFWorld* w,DFStructuralHistoryEvent* out,int32_t cap,uint32_t* omitted){
 if(!w||!omitted||cap<0)return -1;if(!w->structuralHistory)return -2;
 int n=int(w->structuralEvents.size());*omitted=w->historyOmitted;if(!out)return n;if(cap<n)return -1;
 std::copy(w->structuralEvents.begin(),w->structuralEvents.end(),out);return n;
}
int32_t DF_CALL df_enable_scheduled_demolition(DFWorld* w){if(w)w->schedulerGeneration.invalidate();
 if(!w)return -1;if(w->scheduledDemolition)return 0;if(!w->structuralHistory)return -2;
 try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,130,0,0,0});}w->scheduledDemolition=true;return 0;}catch(...){return -3;}
}
int32_t DF_CALL df_enable_resilient_demolition(DFWorld* w){if(w)w->schedulerGeneration.invalidate();
 if(!w)return -1;if(w->resilientDemolition)return 0;if(!w->scheduledDemolition)return -2;
 try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,133,0,0,0});}w->resilientDemolition=true;return 0;}catch(...){return -3;}
}
int32_t DF_CALL df_enable_demolition_evacuation(DFWorld* w){if(w)w->schedulerGeneration.invalidate();
 if(!w)return -1;if(w->evacuationDemolition)return 0;if(!w->resilientDemolition)return -2;
 try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,134,0,0,0});}w->evacuationDemolition=true;return 0;}catch(...){return -3;}
}
int32_t DF_CALL df_enable_region_evacuation(DFWorld* w){if(w)w->schedulerGeneration.invalidate();
 if(!w)return -1;if(w->regionEvacuation)return 0;if(!w->evacuationDemolition)return -2;
 try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,135,0,0,0});}w->regionEvacuation=true;return 0;}catch(...){return -3;}
}
int32_t DF_CALL df_enable_operational_demolition(DFWorld* w){if(w)w->schedulerGeneration.invalidate();
 if(!w)return -1;if(w->operationalDemolition)return 0;if(!w->regionEvacuation)return -2;
 try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,137,0,0,0});}w->operationalDemolition=true;return 0;}catch(...){return -3;}
}
int32_t DF_CALL df_enable_production_demolition(DFWorld* w){if(w)w->schedulerGeneration.invalidate();
 if(!w)return -1;if(w->productionDemolition)return 0;if(!w->operationalDemolition)return -2;
 try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,138,0,0,0});}w->productionDemolition=true;return 0;}catch(...){return -3;}
}
int32_t DF_CALL df_enable_egress_demolition(DFWorld* w){if(w)w->schedulerGeneration.invalidate();
 if(!w)return -1;if(w->egressDemolition)return 0;if(!w->productionDemolition)return -2;
 try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,139,0,0,0});}w->egressDemolition=true;return 0;}catch(...){return -3;}
}

// Compatibility-gated correction: a dead worker's retained coordinates are
// historical, not a living occupancy reservation or a simulated corpse item.
int32_t DF_CALL df_enable_structural_thermal(DFWorld* w){if(w)w->schedulerGeneration.invalidate();
 if(!w)return -1;if(w->coupledHeat)return 0;if(w->automaticOverload||!w->schedulingClosure||!w->populatedStructural||!w->unrestrictedFluid||w->thermalEnabled)return -2;
 try{RollbackPages<uint32_t> heat(w->tiles.size(),DFWorld::ambientEnergy);RollbackPages<uint8_t> magma(w->tiles.size()),steam(w->tiles.size()),hot(w->tiles.size());if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.reserve(w->journal.size()+1);}
  w->heat.swap(heat);w->magma.swap(magma);w->steam.swap(steam);w->coupledHot.swap(hot);w->thermalEnergy=uint64_t(w->tiles.size())*DFWorld::ambientEnergy;w->coupledHeat=w->thermalEnabled=w->thermalHazards=w->safeThermalRoutes=w->telemetry=true;
  for(auto& r:w->routes)if(!r.hierarchical)r=DFWorld::Route{};if(w->recording)w->journal.push_back({w->s.tick,144,0,0,0});return 0;}catch(...){return -3;}
}
int32_t DF_CALL df_enable_structural_phases(DFWorld* w){if(w)w->schedulerGeneration.invalidate();
 if(!w)return -1;if(!w->coupledHeat)return -2;if(w->phaseEnabled)return 0;
 if(w->fluidVolume||!w->wet.empty()||w->magmaVolume)return -2;
 try{RollbackPages<uint8_t> rock(w->tiles.size());if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.reserve(w->journal.size()+1);}
  w->rock.swap(rock);w->phaseEnabled=w->vaporTransport=true;
  if(w->recording)w->journal.push_back({w->s.tick,145,0,0,0});return 0;}catch(...){return -3;}
}
int32_t DF_CALL df_enable_structural_magma(DFWorld* w){if(w)w->schedulerGeneration.invalidate();
 if(!w)return -1;if(!w->coupledHeat||!w->phaseEnabled)return -2;if(w->coupledMagma)return 0;
 try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,146,0,0,0});}w->coupledMagma=true;return 0;}catch(...){return -3;}
}
int32_t DF_CALL df_enable_structural_strength(DFWorld* w){if(w)w->schedulerGeneration.invalidate();
 if(!w)return -1;if(!w->coupledMagma)return -2;if(w->coupledStrength)return 0;
 try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,147,0,0,0});}w->coupledStrength=true;return 0;}catch(...){return -3;}
}
int32_t DF_CALL df_enable_item_enthalpy(DFWorld* w){if(w)w->schedulerGeneration.invalidate();
 if(!w)return -1;if(!w->coupledStrength)return -2;if(w->coupledItemHeat)return 0;
 try{auto sites=w->item_heat_sites();if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,148,0,0,0});}w->coupledItemHeat=true;for(size_t i=0;i<sites.size();++i)if(sites[i]>=0){w->items[i].enthalpy=293;w->itemEnergyAdded+=293;}return 0;}catch(...){return -3;}
}
int32_t DF_CALL df_enable_basalt_recovery(DFWorld* w){if(w)w->schedulerGeneration.invalidate();
 if(!w)return -1;if(!w->coupledItemHeat)return -2;if(w->basaltRecovery)return 0;
 try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,149,0,0,0});}w->basaltRecovery=true;return 0;}catch(...){return -3;}
}
int32_t DF_CALL df_enable_basalt_logistics(DFWorld* w){if(w)w->schedulerGeneration.invalidate();
 if(!w)return -1;if(!w->basaltRecovery||!w->structuralHauling)return -2;if(w->basaltLogistics)return 0;
 try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,151,0,0,0});}w->basaltLogistics=true;return 0;}catch(...){return -3;}
}
int32_t DF_CALL df_enable_basalt_provenance(DFWorld* w){if(w)w->schedulerGeneration.invalidate();
 if(!w)return -1;if(!w->basaltLogistics)return -2;if(w->basaltProvenance)return 0;
 try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,152,0,0,0});}w->basaltProvenance=true;return 0;}catch(...){return -3;}
}
int32_t DF_CALL df_enable_fair_thermal_egress(DFWorld* w){if(w)w->schedulerGeneration.invalidate();
 if(!w)return -1;if(!w->basaltProvenance)return -2;if(w->fairThermalEgress)return 0;
 try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,153,0,0,0});}w->fairThermalEgress=true;return 0;}catch(...){return -3;}
}
int32_t DF_CALL df_enable_resumable_thermal_egress(DFWorld* w){if(w)w->schedulerGeneration.invalidate();
 if(!w)return -1;if(!w->sharedThermalEgress)return -2;if(w->resumableThermalEgress)return 0;
 try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,155,0,0,0});}w->resumableThermalEgress=true;return 0;}catch(...){return -3;}
}
int32_t DF_CALL df_enable_shared_thermal_egress(DFWorld* w){if(w)w->schedulerGeneration.invalidate();
 if(!w)return -1;if(!w->fairThermalEgress)return -2;if(w->sharedThermalEgress)return 0;
 try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,154,0,0,0});}w->sharedThermalEgress=true;return 0;}catch(...){return -3;}
}
int32_t DF_CALL df_copy_basalt_transfers(const DFWorld* w,uint32_t* out,int32_t cap,uint64_t* total){
 if(!w||!total||cap<0)return -1;if(!w->basaltProvenance)return -2;int32_t n=int32_t(w->basaltTransfers.size());if(out&&cap<n*8)return -1;*total=w->basaltTransferTotal;if(out)for(size_t i=0;i<w->basaltTransfers.size();++i){const auto& e=w->basalt_transfer_at(i);std::copy(e.begin(),e.end(),out);out+=8;}return n;
}
int32_t DF_CALL df_harvest_partial_basalt(DFWorld* w,int32_t x,int32_t y,int32_t z){if(w)w->schedulerGeneration.invalidate();
 if(!w)return -1;int a=w->index(x,y,z);if(a<0)return -1;if(!w->partial_rock_clearable(a))return -2;
 try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.reserve(w->journal.size()+1);}auto ns=w->neighbors(a);for(int k=0;k<4;++k)if(w->basalt_face(ns[k])&&w->harvest_basalt(a,ns[k])){if(w->recording)w->journal.push_back({w->s.tick,150,x,y,z});return 0;}return -2;}catch(...){return -3;}
}
int32_t DF_CALL df_get_basalt_units(const DFWorld* w,int32_t uid,uint32_t* out){
 if(!w||!out||uid<=0)return -1;if(!w->basaltRecovery)return -2;
 // Normal monotonic slots can be resolved without a full inventory scan.
 // Always verify the public UID: recycled long-horizon slots may differ.
 const size_t hint=size_t(uid-1);
 if(hint<w->items.size()&&w->public_id(int(hint))==uid){*out=w->items[hint].basaltUnits;return 0;}
 for(size_t i=0;i<w->items.size();++i)if(w->public_id(int(i))==uid){*out=w->items[i].basaltUnits;return 0;}return -2;
}
int32_t DF_CALL df_get_basalt_recovery_stats(const DFWorld* w,uint64_t* harvested,uint64_t* active){
 if(!w||!harvested||!active)return -1;if(!w->basaltRecovery)return -2;*harvested=w->basaltHarvested;*active=0;for(const auto& v:w->items)if(v.state!=4)*active+=v.basaltUnits;return 0;
}
int32_t DF_CALL df_get_item_enthalpy(const DFWorld* w,int32_t uid,uint32_t* out){
 if(!w||!out||uid<=0)return -1;if(!w->coupledItemHeat)return -2;try{auto sites=w->item_heat_sites();for(size_t i=0;i<sites.size();++i)if(sites[i]>=0&&w->public_id(int(i))==uid){*out=w->items[i].enthalpy;return 0;}return -2;}catch(...){return -3;}
}
int32_t DF_CALL df_get_item_energy_stats(const DFWorld* w,uint64_t* energy,uint64_t* added,uint64_t* removed){
 if(!w||!energy||!added||!removed)return -1;if(!w->coupledItemHeat)return -2;*energy=w->item_energy();*added=w->itemEnergyAdded;*removed=w->itemEnergyRemoved;return 0;
}
int32_t DF_CALL df_get_structural_strength_stats(const DFWorld* w,uint64_t* failures,uint64_t* buriedHeatLost,uint64_t* weakenedKits){
 if(!w||!failures||!buriedHeatLost||!weakenedKits)return -1;if(!w->coupledStrength)return -2;
 *failures=w->thermalFailures;*buriedHeatLost=w->buriedThermalLost;*weakenedKits=w->thermalWeakening.size();return 0;
}
int32_t DF_CALL df_enable_scheduling_closure(DFWorld* w){if(w)w->schedulerGeneration.invalidate();
 if(!w)return -1;if(w->schedulingClosure)return 0;if(!w->impactRecovery)return -2;
 try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,143,0,0,0});}w->schedulingClosure=true;return 0;}catch(...){return -3;}
}
int32_t DF_CALL df_enable_impact_recovery(DFWorld* w){if(w)w->schedulerGeneration.invalidate();
 if(!w)return -1;if(w->impactRecovery)return 0;if(!w->hazardEvacuation||!w->fatalRecovery)return -2;
 try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,142,0,0,0});}w->impactRecovery=true;return 0;}catch(...){return -3;}
}
int32_t DF_CALL df_enable_hazard_evacuation(DFWorld* w){if(w)w->schedulerGeneration.invalidate();
 if(!w)return -1;if(w->hazardEvacuation)return 0;if(!w->egressDemolition)return -2;
 try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,141,0,0,0});}w->hazardEvacuation=true;return 0;}catch(...){return -3;}
}
int32_t DF_CALL df_copy_evacuation_route(const DFWorld* w,uint32_t worker,DFPoint* out,int32_t cap){
 if(!w||!worker||worker>w->dwarves.size()||cap<0||(!out&&cap))return -1;if(!w->hazardEvacuation)return -2;auto it=w->evacuationRoutes.find(worker);if(it==w->evacuationRoutes.end())return 0;int n=int(it->second.size());if(!out)return n;if(cap<n)return -1;for(int i=0;i<n;++i){auto p=w->pos(it->second[i]);out[i]={p[0],p[1],p[2]};}return n;
}
int32_t DF_CALL df_enable_fatal_recovery(DFWorld* w){if(w)w->schedulerGeneration.invalidate();
 if(!w)return -1;if(w->fatalRecovery)return 0;if(!w->generalReconstruction)return -2;
 try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,140,0,0,0});}w->fatalRecovery=true;return 0;}catch(...){return -3;}
}
int32_t DF_CALL df_queue_structural_demolition(DFWorld* w,int32_t x,int32_t y,int32_t z){if(w)w->schedulerGeneration.invalidate();
 if(!w)return -1;int a=w->index(x,y,z);if(a<0)return -1;if(!w->scheduledDemolition)return -2;
 int recipe=0,uid=0;if(df_get_construction_provenance(w,x,y,z,&recipe,&uid)!=2)return -2;
 if(w->demolitionJobs.count(a))return 0;if(w->demolitionJobs.size()>=DFWorld::demolitionLimit)return -2;
 try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.reserve(w->journal.size()+1);}w->demolitionJobs.emplace(a,DFWorld::DemolitionJob{recipe,uid});if(w->recording)w->journal.push_back({w->s.tick,131,a,0,0});return 0;}catch(...){return -3;}
}
int32_t DF_CALL df_cancel_structural_demolition(DFWorld* w,int32_t x,int32_t y,int32_t z){if(w)w->schedulerGeneration.invalidate();
 if(!w)return -1;int a=w->index(x,y,z);if(a<0)return -1;if(!w->scheduledDemolition)return -2;if(!w->demolitionJobs.count(a))return 0;
 try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.reserve(w->journal.size()+1);}w->demolitionJobs.erase(a);if(w->recording)w->journal.push_back({w->s.tick,132,a,0,0});return 0;}catch(...){return -3;}
}
int32_t DF_CALL df_copy_demolition_jobs(const DFWorld* w,DFDemolitionJob* out,int32_t cap){
 if(!w||cap<0)return -1;if(!w->scheduledDemolition)return -2;int n=int(w->demolitionJobs.size());if(!out)return n;if(cap<n)return -1;int i=0;for(const auto& e:w->demolitionJobs){auto p=w->pos(e.first);const auto& j=e.second;out[i++]={p[0],p[1],p[2],j.recipe,j.uid,j.worker,j.progress};}return n;
}
int32_t DF_CALL df_copy_structural_site_history(const DFWorld* w,int32_t x,int32_t y,int32_t z,DFStructuralHistoryEvent* out,int32_t cap,uint32_t* omitted){
 if(!w||!omitted||cap<0||w->index(x,y,z)<0)return -1;if(!w->structuralHistory)return -2;*omitted=w->historyOmitted;
 if(w->ensure_history_index()){
  auto it=w->historySiteIndex.find(w->index(x,y,z));int n=it==w->historySiteIndex.end()?0:int(it->second.size());if(!out)return n;if(cap<n)return -1;
  if(n)for(int i=0;i<n;++i)out[i]=w->structuralEvents[it->second[i]];return n;
 }
 auto match=[&](const DFStructuralHistoryEvent& e){return e.x==x&&e.y==y&&e.z==z;};int n=int(std::count_if(w->structuralEvents.begin(),w->structuralEvents.end(),match));if(!out)return n;if(cap<n)return -1;std::copy_if(w->structuralEvents.begin(),w->structuralEvents.end(),out,match);return n;
}
// Cursor is the next global ledger index, not an offset into matching events.
int32_t DF_CALL df_page_structural_site_history(const DFWorld* w,int32_t x,int32_t y,int32_t z,uint32_t cursor,DFStructuralHistoryEvent* out,int32_t cap,uint32_t* next,uint32_t* omitted){
 if(!w||!out||!next||!omitted||cap<1||w->index(x,y,z)<0)return -1;if(!w->structuralHistory)return -2;
 if(cursor>w->structuralEvents.size())return -1;int copied=0;size_t i=cursor;
 if(w->ensure_history_index()){
  auto it=w->historySiteIndex.find(w->index(x,y,z));if(it!=w->historySiteIndex.end()){
   auto p=std::lower_bound(it->second.begin(),it->second.end(),cursor);
   while(p!=it->second.end()&&copied<cap){i=size_t(*p)+1;out[copied++]=w->structuralEvents[*p++];}
  }
  // Preserve the exact old scan cursor, including a full last page.
  *next=uint32_t(copied==cap?i:w->structuralEvents.size());*omitted=w->historyOmitted;return copied;
 }
 for(;i<w->structuralEvents.size()&&copied<cap;++i){const auto& e=w->structuralEvents[i];if(e.x==x&&e.y==y&&e.z==z)out[copied++]=e;}
 *next=uint32_t(i);*omitted=w->historyOmitted;return copied;
}
int32_t DF_CALL df_designate_stockpile(DFWorld* w,int32_t x,int32_t y,int32_t z){if(w)w->schedulerGeneration.invalidate();if(!w)return -1;if(w->structuralEnabled)return -2;if(w->fluidEnabled&&!w->populatedFluid)return -2;int a=w->index(x,y,z);if(a<0)return -1;if(!w->pass(a)||w->builds.count(a)||w->workshops.count(a)||w->farms.count(a))return -2;if(w->stockpiles.count(a))return 0;try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.reserve(w->journal.size()+1);}w->stockpiles.insert(a);w->free_destination_insert(a);if(w->recording)w->journal.push_back({w->s.tick,7,x,y,z});return 0;}catch(...){return -3;}}
// Structural loose objects are isolated from the economy until its compatibility stage.
int32_t DF_CALL df_supply_structural_item(DFWorld* w,int32_t type,int32_t x,int32_t y,int32_t z){if(w)w->schedulerGeneration.invalidate();
 if(!w||type<1||type>11)return -1;int a=w->index(x,y,z);if(a<0)return -1;if(w->terrain_footprint_reserved(a))return -2;
 if(!w->structuralEnabled||!w->pass(a)||!w->item_room())return -2;
 try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.reserve(w->journal.size()+1);}
 w->create_loose(type,a);
 if(w->recording)w->journal.push_back({w->s.tick,67,type,a,0});return 0;}catch(...){return -3;}
}
// FE-005 scoped v11 exchange. Use the public canonical serialization
// boundary rather than guessing which optional feature graph owns an item.
// Active native journals deliberately reject (the adapter records the receipt).
static bool exchange_material_type(int32_t type,bool extended) noexcept {
 return type==1||type==2||type==3||type==5||type==6||type==7||(extended&&type==4);
}
// Keep allocation failure conversion at the allocation origin, outside
// optimized callers (FE-012 Windows recovery candidate).
static FE_GLOBAL_SHARED_NOINLINE bool exchange_resize(std::vector<uint8_t>& b,size_t n) noexcept {
 try{b.resize(n);return true;}catch(...){return false;}
}
static FE_GLOBAL_SHARED_NOINLINE int32_t exchange_image(const DFWorld* w,std::vector<uint8_t>& b,bool extended=false,bool coupled=false){
 if(!w||w->recording||(coupled?(!w->coupledItemHeat||!w->extendedCrafting||w->longHorizon):!w->longHorizon))return -2;
 uint32_t n=0;if(df_save_size(w,&n))return -3;
 if(n<8||n>8u*1024u*1024u)return -2;
 if(!exchange_resize(b,n)||df_save(w,b.data(),n))return -3;
 if(coupled?!fortress::coordinator::coupled_material_envelope(b):!fortress::coordinator::material_envelope(b,extended))return -2;
 return 0;
}
static FE_GLOBAL_SHARED_NOINLINE int32_t exchange_candidate(const DFWorld* w,std::unique_ptr<DFWorld>& candidate,bool extended=false,bool coupled=false) try{
 std::vector<uint8_t> before,roundtrip;
 int rc=exchange_image(w,before,extended,coupled);if(rc)return rc;
 candidate.reset(df_load(before.data(),uint32_t(before.size())));
 if(!candidate||exchange_image(candidate.get(),roundtrip,extended,coupled)||roundtrip!=before)return -3;
 return 0;
}catch(...){return -3;}
static FE_GLOBAL_SHARED_NOINLINE int32_t exchange_publish(DFWorld* w,const DFWorld* staged,bool extended=false,bool coupled=false) try{
 std::vector<uint8_t> after,roundtrip;
 if(exchange_image(staged,after,extended,coupled))return -3;
 std::unique_ptr<DFWorld> verified(df_load(after.data(),uint32_t(after.size())));
 if(!verified||exchange_image(verified.get(),roundtrip,extended,coupled)||roundtrip!=after)return -3;
 static_assert(std::is_nothrow_move_assignable<DFWorld>::value,"exchange publication must not allocate");
 *w=std::move(*verified);return 0;
}catch(...){return -3;}
static bool exchange_ambient(const DFWorld& w,int a){
 return !w.thermalEnabled||(w.heat[a]==DFWorld::ambientEnergy&&!w.magma[a]&&(!w.phaseEnabled||(!w.steam[a]&&!w.rock[a])));
}
static int loose_material_slot(DFWorld& c,int32_t uid,int32_t type){
 for(size_t i=0;i<c.items.size();++i){
  const auto& v=c.items[i];if(v.uid!=uid)continue;
  if(v.type!=type||v.state!=0||v.worker||v.destination!=-1||v.storedInput||v.enthalpy||v.basaltUnits||
     !c.pass(v.tile)||std::as_const(c.tiles)[v.tile].water||!exchange_ambient(c,v.tile)||
     !c.looseItems.count(int(i))||!c.materialAvailable[type].count(int(i)))return -1;
  return int(i);
 }
 return -1;
}
static void consume_loose(DFWorld& c,int slot){
 c.looseItems.erase(slot);c.material_erase(c.items[slot].type,slot);c.retire(slot);
}
static bool import_site(DFWorld& c,int a){
 return c.pass(a)&&!std::as_const(c.tiles)[a].water&&exchange_ambient(c,a)&&c.item_room()&&
        !c.workshops.count(a)&&!c.farms.count(a)&&!c.builds.count(a);
}
static int32_t extract_material(DFWorld* w,int32_t uid,int32_t type,bool extended){
 if(!w||uid<=0||!exchange_material_type(type,extended))return -1;
 try{
  std::unique_ptr<DFWorld> c;int rc=exchange_candidate(w,c,extended);if(rc)return rc;
  int slot=loose_material_slot(*c,uid,type);if(slot<0)return -2;
  consume_loose(*c,slot);return exchange_publish(w,c.get(),extended);
 }catch(...){return -3;}
}
static int32_t import_material(DFWorld* w,int32_t type,int32_t x,int32_t y,int32_t z,int32_t* uid,bool extended){
 if(!w||!uid||!exchange_material_type(type,extended))return -1;
 try{
  std::unique_ptr<DFWorld> c;int rc=exchange_candidate(w,c,extended);if(rc)return rc;
  int a=c->index(x,y,z);if(a<0)return -1;
  if(!import_site(*c,a))return -2;
  int slot=c->create_loose(type,a);int32_t next=c->public_id(slot);
  rc=exchange_publish(w,c.get(),extended);if(rc)return rc;*uid=next;return 0;
 }catch(...){return -3;}
}
int32_t DF_CALL df_extract_loose_material(DFWorld* w,int32_t uid,int32_t type){return extract_material(w,uid,type,false);}
int32_t DF_CALL df_import_loose_material(DFWorld* w,int32_t type,int32_t x,int32_t y,int32_t z,int32_t* uid){return import_material(w,type,x,y,z,uid,false);}
int32_t DF_CALL df_extract_profile_material(DFWorld* w,int32_t uid,int32_t type){return extract_material(w,uid,type,true);}
int32_t DF_CALL df_import_profile_material(DFWorld* w,int32_t type,int32_t x,int32_t y,int32_t z,int32_t* uid){return import_material(w,type,x,y,z,uid,true);}
// FE-015: only loose, unclaimed, stable structural units; no basalt provenance.
static bool coupled_exchange_site(DFWorld& w,int a){
 return a>=0&&w.pass(a)&&!std::as_const(w.tiles)[a].water&&!std::as_const(w.tiles)[a].stairs&&
        !w.magma[a]&&!w.steam[a]&&!w.rock[a]&&!w.unsafe_heat(a)&&w.gravity_landing(a)==a&&
        !w.structuralStockpiles.count(a)&&!w.structuralWorkshops.count(a)&&!w.construction_owned(a)&&
        !w.terrain_footprint_reserved(a)&&w.bridge_span(a).first<0;
}
int32_t DF_CALL df_extract_enthalpy_material(DFWorld* w,int32_t uid,int32_t type,uint32_t* enthalpy){
 if(!w||!enthalpy||uid<=0||!exchange_material_type(type,true))return -1;
 try{
  std::unique_ptr<DFWorld> c;int rc=exchange_candidate(w,c,true,true);if(rc)return rc;
  for(size_t j=0;j<c->items.size();++j){
   const auto& v=c->items[j];if(c->public_id(int(j))!=uid)continue;int slot=int(j);
   if(v.type!=type||v.state!=0||v.worker||v.destination!=-1||v.storedInput||v.basaltUnits||
      !coupled_exchange_site(*c,v.tile)||c->terrain_project_kit(slot)||!c->looseItems.count(slot)||
      !c->materialAvailable[type].count(slot))return -2;
   uint32_t q=v.enthalpy;c->spatial_erase(v.tile,slot);c->looseItems.erase(slot);c->material_erase(type,slot);
   // Structural tombstones retain the historical tile (unlike v11).
   c->retire_item_heat(slot);c->thermalWeakening.erase(slot);c->items[slot].state=4;
   rc=exchange_publish(w,c.get(),true,true);if(rc)return rc;*enthalpy=q;return 0;
  }
  return -2;
 }catch(...){return -3;}
}
int32_t DF_CALL df_import_enthalpy_material(DFWorld* w,int32_t type,int32_t x,int32_t y,int32_t z,uint32_t enthalpy,int32_t* uid){
 static_assert(DFWorld::maxItemEnthalpy==fortress::coordinator::coupled_enthalpy_max,"enthalpy ceiling");
 if(!w||!uid||!exchange_material_type(type,true)||enthalpy>DFWorld::maxItemEnthalpy)return -1;
 try{
  std::unique_ptr<DFWorld> c;int rc=exchange_candidate(w,c,true,true);if(rc)return rc;
  int a=c->index(x,y,z);if(a<0)return -1;
  if(!coupled_exchange_site(*c,a)||!c->item_room())return -2;
  int slot=c->create_loose(type,a,enthalpy);int32_t next=c->public_id(slot);
  rc=exchange_publish(w,c.get(),true,true);if(rc)return rc;*uid=next;return 0;
 }catch(...){return -3;}
}
// FE-019: transfer basalt mass without rewriting geological harvest history.
int32_t DF_CALL df_get_basalt_custody_stats(const DFWorld* w,uint64_t* imported,uint64_t* exported){
 if(!w||!imported||!exported)return -1;if(!w->basaltRecovery)return -2;*imported=w->basaltImported();*exported=w->basaltExported();return 0;
}
int32_t DF_CALL df_extract_basalt_material(DFWorld* w,int32_t uid,uint32_t* units,uint32_t* enthalpy){
 if(!w||uid<=0||!units||!enthalpy)return -1;
 try{
  std::unique_ptr<DFWorld> c;int rc=exchange_candidate(w,c,true,true);if(rc)return rc;
  if(!c->basaltRecovery)return -2;
  for(size_t j=0;j<c->items.size();++j){
   auto& v=c->items[j];int slot=int(j);if(c->public_id(slot)!=uid)continue;
   uint32_t mass=v.basaltUnits,q=v.enthalpy;
   if(v.type!=1||!mass||mass>7||v.state!=0||v.worker||v.destination!=-1||v.storedInput||!c->looseItems.count(slot)||
      !coupled_exchange_site(*c,v.tile)||c->unsafe_item(slot)||c->basaltExported()>UINT64_MAX-mass)return -2;
   c->spatial_erase(v.tile,slot);c->looseItems.erase(slot);c->material_erase(1,slot);c->retire_item_heat(slot);
   c->items[slot].basaltUnits=0;c->items[slot].state=4;c->basaltTransfers.set_custody(c->basaltImported(),c->basaltExported()+mass);
   if(df_audit_logistics(c.get()))return -3;
   rc=exchange_publish(w,c.get(),true,true);if(rc)return rc;*units=mass;*enthalpy=q;return 0;
  }
  return -2;
 }catch(...){return -3;}
}
int32_t DF_CALL df_import_basalt_material(DFWorld* w,int32_t x,int32_t y,int32_t z,uint32_t units,uint32_t enthalpy,int32_t* uid){
 if(!w||!uid||units<1||units>7||uint64_t(enthalpy)*7>uint64_t(330)*units)return -1;
 try{
  std::unique_ptr<DFWorld> c;int rc=exchange_candidate(w,c,true,true);if(rc)return rc;
  int a=c->index(x,y,z);if(a<0)return -1;
  if(!c->basaltRecovery||!coupled_exchange_site(*c,a)||!c->item_room()||c->basaltImported()>UINT64_MAX-units)return -2;
  c->basaltTransfers.set_custody(c->basaltImported()+units,c->basaltExported());int slot=c->create_loose(1,a,enthalpy,uint8_t(units));int32_t next=c->public_id(slot);
  if(df_audit_logistics(c.get()))return -3;
  rc=exchange_publish(w,c.get(),true,true);if(rc)return rc;*uid=next;return 0;
 }catch(...){return -3;}
}
// FE-017: compare the native reservation tuple before releasing its entire haul.
int32_t DF_CALL df_cancel_coupled_reservation(DFWorld* w,int32_t uid,int32_t worker,int32_t destination){
 if(!w||uid<=0||worker<=0||destination<0)return -1;
 try{
  std::unique_ptr<DFWorld> c;int rc=exchange_candidate(w,c,true,true);if(rc)return rc;
  size_t i=size_t(worker-1);if(i>=c->hauling.size()||c->hauling[i]<0)return -2;
  int slot=c->hauling[i];const auto& v=c->items[slot];
  if(c->public_id(slot)!=uid||v.worker!=worker||v.destination!=destination||(v.state!=1&&v.state!=2))return -2;
  c->drop_haul(i);if(df_audit_logistics(c.get()))return -3;
  return exchange_publish(w,c.get(),true,true);
 }catch(...){return -3;}
}
int32_t DF_CALL df_convert_material_batch(DFWorld* w,const DFMaterialConversion* units,int32_t count,int32_t* outputs,int32_t capacity){
 if(!w||!units||!outputs||count<1||count>64||capacity<count)return -1;
 try{
  std::unique_ptr<DFWorld> c;int rc=exchange_candidate(w,c,true);if(rc)return rc;
  std::set<int32_t> used;std::vector<int> addresses,firsts,seconds;
  // Validate every input against the pre-command inventory, never an output
  // minted earlier in the same batch.
  for(int i=0;i<count;++i){
   const auto& u=units[i];if(u.recipe!=1&&u.recipe!=2&&u.recipe!=3&&u.recipe!=4)return -1;
   const auto& r=recipes[u.recipe];
   if(u.first_uid<=0||(r.second?u.second_uid<=0:u.second_uid!=0)||!used.insert(u.first_uid).second||
      (r.second&&!used.insert(u.second_uid).second))return -1;
   int a=c->index(u.x,u.y,u.z);if(a<0)return -1;
   int f=loose_material_slot(*c,u.first_uid,r.first),g=r.second?loose_material_slot(*c,u.second_uid,r.second):-1;
   if(f<0||(r.second&&g<0)||!import_site(*c,a))return -2;
   addresses.push_back(a);firsts.push_back(f);seconds.push_back(g);
  }
  // Retire all selected slots before minting so reuse cannot alias an input.
  for(int i=0;i<count;++i){consume_loose(*c,firsts[i]);if(seconds[i]>=0)consume_loose(*c,seconds[i]);}
  std::vector<int32_t> minted;minted.reserve(size_t(count));
  for(int i=0;i<count;++i){if(!c->item_room())return -2;minted.push_back(c->public_id(c->create_loose(recipes[units[i].recipe].output,addresses[i])));}
  rc=exchange_publish(w,c.get(),true);if(rc)return rc;
  std::copy(minted.begin(),minted.end(),outputs);return 0;
 }catch(...){return -3;}
}
static int32_t trace_transaction(DFWorld* w,DFNativeProductionEvent* events,int32_t capacity,int32_t* written,bool cancel,int recipe,int x,int y,int z,bool coupled=false,bool continuous=false,bool local=false,bool nutrition=false,bool rescue=false){
 if(!w||!written||capacity<0||capacity>8192||(!events&&capacity))return -1;
 try{
  std::unique_ptr<DFWorld> c;int rc=exchange_candidate(w,c,true,coupled);if(rc)return rc;
  if((local||nutrition||rescue)&&(!c->basaltProvenance||!c->basaltLogistics))return -2;
  if(rescue&&!c->concurrentRescue)return -2;
  std::vector<DFNativeProductionEvent> rows;rows.reserve(coupled?8192u:size_t(capacity));
  if(DFWorld::productionTraceWorld)return -3;
  struct TraceScope{
   TraceScope(const DFWorld* w,std::vector<DFNativeProductionEvent>* r,bool continuous,bool local,bool nutrition,bool rescue){DFWorld::rescueTrace=rescue;DFWorld::nutritionTrace=nutrition;DFWorld::productionTraceWorld=w;DFWorld::productionTrace=r;DFWorld::coupledTraceOverflow=false;DFWorld::continuousReservationTrace=continuous;DFWorld::localConsolidationTrace=local;}
   ~TraceScope(){DFWorld::productionTraceWorld=nullptr;DFWorld::productionTrace=nullptr;DFWorld::coupledTraceOverflow=false;DFWorld::continuousReservationTrace=false;DFWorld::localConsolidationTrace=false;DFWorld::nutritionTrace=false;DFWorld::rescueTrace=false;}
  } observer(c.get(),&rows,continuous,local,nutrition,rescue);
  if(cancel){
   int a=c->index(x,y,z);if(a<0)return -1;
   auto it=c->builds.find(a);if(it==c->builds.end()||it->second.kind!=recipe)return -2;
   rc=df_cancel_wall(c.get(),x,y,z);
  }else rc=df_step(c.get(),1);
  if(rc)return rc;
  if(DFWorld::coupledTraceOverflow||rows.size()>size_t(capacity))return -2;
  rc=exchange_publish(w,c.get(),true,coupled);if(rc)return rc;
  if(!rows.empty())std::copy(rows.begin(),rows.end(),events);
  *written=int32_t(rows.size());return 0;
 }catch(...){return -3;}
}
int32_t DF_CALL df_step_production_trace(DFWorld* w,DFNativeProductionEvent* e,int32_t n,int32_t* written){return trace_transaction(w,e,n,written,false,0,0,0,0);}
int32_t DF_CALL df_step_coupled_production_trace(DFWorld* w,DFNativeProductionEvent* e,int32_t n,int32_t* written){return trace_transaction(w,e,n,written,false,0,0,0,0,true);}
int32_t DF_CALL df_step_continuous_production_trace(DFWorld* w,DFNativeProductionEvent* e,int32_t n,int32_t* written){return trace_transaction(w,e,n,written,false,0,0,0,0,true,true);}
int32_t DF_CALL df_step_consolidation_production_trace(DFWorld* w,DFNativeProductionEvent* e,int32_t n,int32_t* written){return trace_transaction(w,e,n,written,false,0,0,0,0,true,true,true);}
int32_t DF_CALL df_step_nutrition_production_trace(DFWorld* w,DFNativeProductionEvent* e,int32_t n,int32_t* written){return trace_transaction(w,e,n,written,false,0,0,0,0,true,true,false,true);}
int32_t DF_CALL df_step_rescue_production_trace(DFWorld* w,DFNativeProductionEvent* e,int32_t n,int32_t* written){return trace_transaction(w,e,n,written,false,0,0,0,0,true,true,false,true,true);}
int32_t DF_CALL df_cancel_production_trace(DFWorld* w,int32_t recipe,int32_t x,int32_t y,int32_t z,DFNativeProductionEvent* e,int32_t n,int32_t* written){return trace_transaction(w,e,n,written,true,recipe,x,y,z);}
int32_t DF_CALL df_copy_items(const DFWorld* w,DFItem* out,int32_t cap){if(!w||cap<0)return -1;int n=0;for(auto& v:w->items)if(v.state!=4)++n;if(!out)return n;if(cap<n)return -1;int j=0;for(size_t i=0;i<w->items.size();++i){auto& v=w->items[i];if(v.state==4)continue;auto p=w->pos(v.tile);out[j++]={w->public_id(int(i)),v.type,1,p[0],p[1],p[2],(w->structuralEnabled&&w->solid(v.tile))?10:v.state,v.worker,v.destination};}return n;}
int32_t DF_CALL df_designate_wall(DFWorld* w,int32_t x,int32_t y,int32_t z){if(w)w->schedulerGeneration.invalidate();if(!w)return -1;int a=w->index(x,y,z);if(a<0)return -1;if(w->stockpiles.empty()||!w->buildable(a))return -2;try{if(w->builds.count(a))return 0;if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.reserve(w->journal.size()+1);}w->builds.emplace(a,DFWorld::Build{});if(w->recording)w->journal.push_back({w->s.tick,8,x,y,z});return 0;}catch(...){return -3;}}
int32_t DF_CALL df_cancel_wall(DFWorld* w,int32_t x,int32_t y,int32_t z){if(w)w->schedulerGeneration.invalidate();if(!w)return -1;int a=w->index(x,y,z);if(a<0)return -1;auto it=w->builds.find(a);if(it==w->builds.end())return -2;try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.reserve(w->journal.size()+1);}if(it->second.worker)w->release_build(it->second.worker-1);w->builds.erase(it);if(w->recording)w->journal.push_back({w->s.tick,9,x,y,z});return 0;}catch(...){return -3;}}
int32_t DF_CALL df_copy_construction(const DFWorld* w,DFConstruction* out,int32_t cap){if(!w||cap<0)return -1;int n=int(w->builds.size());if(!out)return n;if(cap<n)return -1;int j=0;for(auto& e:w->builds){auto p=w->pos(e.first);auto& b=e.second;out[j++]={e.first,p[0],p[1],p[2],b.worker,w->public_id(b.item),b.progress,recipes[b.kind].ticks,b.kind};}return n;}

int32_t DF_CALL df_designate_stonework(DFWorld* w,int32_t x,int32_t y,int32_t z){if(w)w->schedulerGeneration.invalidate();if(!w)return -1;if(w->structuralEnabled)return -2;int a=w->index(x,y,z);if(a<0)return -1;if(w->workshops.count(a))return 0;if(w->stockpiles.empty()||!w->buildable(a)||w->builds.count(a))return -2;try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.reserve(w->journal.size()+1);}w->workshops.insert(a);if(w->recording)w->journal.push_back({w->s.tick,10,x,y,z});return 0;}catch(...){return -3;}}
int32_t DF_CALL df_queue_stone_block(DFWorld* w,int32_t x,int32_t y,int32_t z){if(w)w->schedulerGeneration.invalidate();if(!w)return -1;int a=w->index(x,y,z);if(a<0)return -1;if(!w->workshops.count(a)||w->builds.count(a))return -2;try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.reserve(w->journal.size()+1);}DFWorld::Build b{};b.kind=1;w->builds.emplace(a,b);if(w->recording)w->journal.push_back({w->s.tick,11,x,y,z});return 0;}catch(...){return -3;}}
int32_t DF_CALL df_queue_masonry_kit(DFWorld* w,int32_t x,int32_t y,int32_t z){if(w)w->schedulerGeneration.invalidate();if(!w)return -1;int a=w->index(x,y,z);if(a<0)return -1;if(!w->workshops.count(a)||w->builds.count(a))return -2;try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.reserve(w->journal.size()+1);}DFWorld::Build b{};b.kind=2;w->builds.emplace(a,b);if(w->recording)w->journal.push_back({w->s.tick,12,x,y,z});return 0;}catch(...){return -3;}}
int32_t DF_CALL df_get_recipe(int32_t kind, DFRecipe* out){if(!out||kind<1||kind==5||kind>7)return -1;auto r=recipes[kind];*out={kind,r.first,r.second,r.output,r.ticks};return 0;}
static int queue_metal(DFWorld* w,int x,int y,int z,int kind){if(!w)return -1;int a=w->index(x,y,z);if(a<0)return -1;if(!w->workshops.count(a)||w->builds.count(a))return -2;try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.reserve(w->journal.size()+1);}DFWorld::Build b{};b.kind=kind;w->builds.emplace(a,b);if(w->recording)w->journal.push_back({w->s.tick,kind>=6?kind+14:kind+10,x,y,z});return 0;}catch(...){return -3;}}
int32_t DF_CALL df_queue_smelting(DFWorld* w,int32_t x,int32_t y,int32_t z){if(w)w->schedulerGeneration.invalidate();return queue_metal(w,x,y,z,3);}
int32_t DF_CALL df_queue_forging(DFWorld* w,int32_t x,int32_t y,int32_t z){if(w)w->schedulerGeneration.invalidate();return queue_metal(w,x,y,z,4);}
// World editor: provision a coal deposit on a solid, undesignated tile in physical mode.
int32_t DF_CALL df_set_coal_deposit(DFWorld* w,int32_t x,int32_t y,int32_t z){if(w)w->schedulerGeneration.invalidate();if(!w)return -1;int a=w->index(x,y,z);if(a<0)return -1;if(w->stockpiles.empty()||!w->solid(a)||w->tiles[a].designation)return -2;try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.reserve(w->journal.size()+1);}w->tiles[a].ore=2;w->tiles.changed(a);if(w->recording)w->journal.push_back({w->s.tick,15,x,y,z});return 0;}catch(...){return -3;}}
const char* DF_CALL df_material_name(int32_t id){static constexpr const char* names[]={nullptr,"Raw stone","Iron ore","Stone block","Masonry kit","Coal","Iron bar","Pickaxe","Crop seed","Crop","Prepared meal","Brewed drink"};return id>=1&&id<=11?names[id]:nullptr;}
int32_t DF_CALL df_queue_recipe(DFWorld* w,int32_t kind,int32_t x,int32_t y,int32_t z){if(w)w->schedulerGeneration.invalidate();switch(kind){case 1:return df_queue_stone_block(w,x,y,z);case 2:return df_queue_masonry_kit(w,x,y,z);case 3:return df_queue_smelting(w,x,y,z);case 4:return df_queue_forging(w,x,y,z);case 6:case 7:return queue_metal(w,x,y,z,kind);default:return -1;}}
int32_t DF_CALL df_enable_physical_nutrition(DFWorld* w){if(w)w->schedulerGeneration.invalidate();if(!w)return -1;if(w->stockpiles.empty())return -2;if(w->physicalNutrition)return 0;try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.reserve(w->journal.size()+1);}w->physicalNutrition=true;if(w->recording)w->journal.push_back({w->s.tick,19,0,0,0});return 0;}catch(...){return -3;}}
int32_t DF_CALL df_get_nutrition_stats(const DFWorld* w,DFNutritionStats* out){if(!w||!out)return -1;*out={};for(auto& d:w->dwarves)if(d.health){++out->alive;out->hungry+=d.food<3000;out->thirsty+=d.drink<3000;out->critical_food+=d.food<1000;out->critical_drink+=d.drink<500;}out->crops=int(w->materialAvailable[9].size());out->meals=int(w->materialAvailable[10].size());out->drinks=int(w->materialAvailable[11].size());for(int id:w->nutrition)out->nutrition_reserved+=id>=0;for(auto& e:w->builds){out->planting_orders+=e.second.kind==5;out->cooking_orders+=e.second.kind==6;out->brewing_orders+=e.second.kind==7;}return 0;}
int32_t DF_CALL df_supply_provision(DFWorld* w,int32_t type,int32_t x,int32_t y,int32_t z){if(w)w->schedulerGeneration.invalidate();if(!w||type<10||type>11)return -1;int a=w->index(x,y,z);if(a<0)return -1;if(w->s.tick||w->stockpiles.empty()||!w->pass(a)||!w->item_room())return -2;try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.reserve(w->journal.size()+1);}w->create_loose(type,a);if(w->recording)w->journal.push_back({w->s.tick,type+12,x,y,z});return 0;}catch(...){return -3;}}
int32_t DF_CALL df_set_auto_production(DFWorld* w,int32_t kind,int32_t x,int32_t y,int32_t z){if(w)w->schedulerGeneration.invalidate();if(!w||kind<0||(kind!=0&&(kind<5||kind>7)))return -1;int a=w->index(x,y,z);if(a<0)return -1;if(kind&&!w->station(a,kind))return -2;try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.reserve(w->journal.size()+1);}if(kind)w->automation[a]=kind;else w->automation.erase(a);if(w->recording)w->journal.push_back({w->s.tick,kind?kind+20:24,x,y,z});return 0;}catch(...){return -3;}}
int32_t DF_CALL df_enable_long_horizon(DFWorld* w){if(w)w->schedulerGeneration.invalidate();if(!w)return -1;if(!w->physicalNutrition)return -2;if(w->longHorizon)return 0;try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.reserve(w->journal.size()+1);}w->longHorizon=true;if(w->recording)w->journal.push_back({w->s.tick,28,0,0,0});return 0;}catch(...){return -3;}}
int32_t DF_CALL df_get_economy_stats(const DFWorld* w,DFEconomyStats* out){if(!w||!out)return -1;*out={};out->enabled=w->longHorizon;out->allocated=uint32_t(w->items.size());out->retired=uint32_t(w->retired.size());out->live=out->allocated-out->retired;out->last_id=w->nextUid-1;out->reused=w->reused;out->harvested=w->harvested;out->food_consumed=w->foodConsumed;out->drink_consumed=w->drinkConsumed;for(int i=0;i<8;++i)out->completed[i]=w->completed[i];return 0;}
int32_t DF_CALL df_physical_nutrition(const DFWorld* w){return w?int(w->physicalNutrition):-1;}
// Farming: seed provisioning is an explicit scenario/editor input.
int32_t DF_CALL df_designate_farm(DFWorld* w,int32_t x,int32_t y,int32_t z){if(w)w->schedulerGeneration.invalidate();if(!w)return -1;if(w->structuralEnabled)return -2;int a=w->index(x,y,z);if(a<0)return -1;if(w->farms.count(a))return 0;if(w->stockpiles.empty()||!w->buildable(a)||w->builds.count(a))return -2;try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.reserve(w->journal.size()+1);}w->farms.emplace(a,DFWorld::Farm{});if(w->recording)w->journal.push_back({w->s.tick,16,x,y,z});return 0;}catch(...){return -3;}}
int32_t DF_CALL df_supply_seed(DFWorld* w,int32_t x,int32_t y,int32_t z){if(w)w->schedulerGeneration.invalidate();if(!w)return -1;int a=w->index(x,y,z);if(a<0)return -1;if(w->stockpiles.empty()||!w->pass(a)||!w->item_room())return -2;try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.reserve(w->journal.size()+1);}w->create_loose(8,a);if(w->recording)w->journal.push_back({w->s.tick,17,x,y,z});return 0;}catch(...){return -3;}}
int32_t DF_CALL df_queue_plant(DFWorld* w,int32_t x,int32_t y,int32_t z){if(w)w->schedulerGeneration.invalidate();if(!w)return -1;int a=w->index(x,y,z);if(a<0)return -1;auto f=w->farms.find(a);if(f==w->farms.end()||f->second.item>=0||w->builds.count(a))return -2;try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.reserve(w->journal.size()+1);}DFWorld::Build b{};b.kind=5;w->builds.emplace(a,b);if(w->recording)w->journal.push_back({w->s.tick,18,x,y,z});return 0;}catch(...){return -3;}}
int32_t DF_CALL df_get_crop(int32_t kind,DFCrop* out){if(kind!=1||!out)return -1;*out={1,8,9,recipes[5].ticks,DFWorld::growthTicks,1,1};return 0;}
int32_t DF_CALL df_copy_farms(const DFWorld* w,DFFarm* out,int32_t cap){if(!w||cap<0)return -1;int n=int(w->farms.size());if(!out)return n;if(cap<n)return -1;int j=0;for(auto& e:w->farms){auto p=w->pos(e.first);out[j++]={e.first,p[0],p[1],p[2],e.second.item>=0?2:w->builds.count(e.first)?1:0,e.second.remaining,w->public_id(e.second.item)};}return n;}
int32_t DF_CALL df_copy_workshops(const DFWorld* w,DFPoint* out,int32_t cap){if(!w||cap<0)return -1;int n=int(w->workshops.size());if(!out)return n;if(cap<n)return -1;int j=0;for(int a:w->workshops){auto p=w->pos(a);out[j++]={p[0],p[1],p[2]};}return n;}

int32_t DF_CALL df_copy_stockpiles(const DFWorld* w,DFStockpile* out,int32_t cap){if(!w||cap<0)return -1;const auto& destinations=w->structuralEnabled?w->structuralStockpiles:w->stockpiles;int n=int(destinations.size());if(!out)return n;if(cap<n)return -1;int i=0;for(int a:destinations){auto p=w->pos(a);out[i++]={a,p[0],p[1],p[2],((w->structuralEnabled&&!w->structuralHauling)||w->freeStockpiles.count(a))?0:1};}return n;}

int32_t DF_CALL df_get_graph_stats(DFWorld* w,DFGraphStats* out){if(!w||!out)return -1;try{w->ensure_connectivity();*out=w->graph;return 0;}catch(...){return -3;}}
int32_t DF_CALL df_get_nav_stats(const DFWorld* w,DFNavStats* out){if(!w||!out)return -1;*out=w->nav;return 0;}
int32_t DF_CALL df_plan_route(DFWorld* w,DFPoint a,DFPoint b,uint32_t limit,DFPoint* out,int32_t cap,DFRouteStats* stats){
 if(!w||!stats||cap<0||(!out&&cap)||limit==0||limit>1000000)return -1;
 *stats={};int start=w->index(a.x,a.y,a.z),goal=w->index(b.x,b.y,b.z);if(start<0||goal<0)return -1;
 try{std::vector<int> path;int rc=w->safeThermalRoutes?w->safe_route(start,goal,limit,path,*stats):w->portal_route(start,goal,limit,path,*stats);if(rc)return rc;
 int n=int(path.size());stats->required=n;if(!out)return n;if(cap<n)return -1;
 for(int i=0;i<n;++i){auto p=w->pos(path[i]);out[i]={p[0],p[1],p[2]};}return n;
 }catch(...){return -3;}}
int32_t DF_CALL df_connected(DFWorld* w,int32_t ax,int32_t ay,int32_t az,int32_t bx,int32_t by,int32_t bz){if(!w)return -1;int a=w->index(ax,ay,az),b=w->index(bx,by,bz);if(a<0||b<0)return -1;try{return w->connected(a,b)?1:0;}catch(...){return -3;}}
int32_t DF_CALL df_cancel_mine(DFWorld* w,int32_t x,int32_t y,int32_t z){if(w)w->schedulerGeneration.invalidate();if(!w)return -1;int a=w->index(x,y,z);if(a<0)return -1;if(!w->designated.count(a))return -2;try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.reserve(w->journal.size()+1);}w->designated.erase(a);auto it=w->owners.find(a);if(it!=w->owners.end())w->release(it->second);w->remove_offer(a);w->tiles[a].designation=0;w->tiles.changed(a);if(w->recording)w->journal.push_back({w->s.tick,4,x,y,z});return 0;}catch(...){return -3;}}
int32_t DF_CALL df_copy_job_details(const DFWorld* w,DFJobDetail* out,int32_t cap){if(!w||cap<0)return -1;int n=int(w->designated.size()+w->orders.size());if(!out)return n;if(cap<n)return -1;int i=0;for(int a:w->designated){auto p=w->pos(a);auto it=w->owners.find(a);int worker=0,progress=0;if(it!=w->owners.end()){worker=w->dwarves[it->second].id;progress=w->tasks[it->second].progress;}out[i++]={1,a,worker?(progress?2:1):0,worker,p[0],p[1],p[2],progress,w->tiles[a].hardness*10,1,-1};}int ordinal=0;for(auto& o:w->orders){out[i++]={2,ordinal++,o.progress?2:0,0,-1,-1,-1,o.progress,o.recipe==0?100:o.recipe==1?150:50,o.remaining,o.recipe};}return n;}
int32_t DF_CALL df_get_work_stats(const DFWorld* w,DFWorkStats* out){if(!w||!out)return -1;*out=w->work;return 0;}
int32_t DF_CALL df_copy_jobs(const DFWorld* w,DFJob* out,int32_t cap){if(!w||cap<0)return -1;if(!out)return int(w->designated.size());if(cap<int(w->designated.size()))return -1;int n=0;for(int a:w->designated){auto p=w->pos(a);auto it=w->owners.find(a);int worker=0,progress=0;if(it!=w->owners.end()){worker=w->dwarves[it->second].id;progress=w->tasks[it->second].progress;}out[n++]={a,p[0],p[1],p[2],worker,progress,w->tiles[a].hardness*10};}return n;}
int32_t DF_CALL df_get_portal_work_stats(const DFWorld* w,DFPortalWorkStats* out){if(!w||!out)return -1;*out=w->portalWork;return 0;}
bool DFWorld::inspect_vertical_loads(int x,int y,fortress::load::ColumnSnapshot& out) const noexcept {
 using namespace fortress::load;
 if(x<0||x>=c.width||y<0||y>=c.height||!structuralEnabled)return false;
 ColumnSnapshot result{};result.levels=c.levels;
 const int plane=c.width*c.height,base=index(x,y,0);
 auto in_column=[&](int a){return a>=0&&a<int(tiles.size())&&a%plane==base;};
 for(int z=0;z<c.levels;++z){
  auto& row=result.cells[z];const auto& t=tiles[base+z*plane];
  row.kind=t.material==1?Stone:t.material==2?Soil:Empty;
 }
 // Completed construction ownership overrides natural material only when
 // the corresponding physical structure still exists. Built kits are
 // represented in self-weight and not counted again as active resources.
 for(const auto& e:constructionTargets){
  if(!in_column(e.second))continue;
  auto it=structuralWorkshops.find(e.first);
  if(it==structuralWorkshops.end()||it->second.orders)continue;
  auto& row=result.cells[e.second/plane];int recipe=it->second.recipe;
  if(recipe==14&&solid(e.second)&&!destroyedColumns.count(e.second))row.kind=Column;
  else if(recipe==7&&solid(e.second)){auto k=builtKits.find(e.second);if(k==builtKits.end()||!k->second.destroyed)row.kind=Wall;}
  else if(recipe>=11&&recipe<=13&&row.kind==Empty&&!destroyedSurfaces.count(e.second))row.kind=Surface;
 }
 // Each living worker and each nonconsumed physical item contributes once
 // at its current tile, not its reserved destination or staging target.
 for(const auto& d:dwarves)if(d.health&&d.x==x&&d.y==y&&d.z>=0&&d.z<c.levels)
  result.cells[d.z].worker+=worker_weight;
 for(const auto& v:items)if(v.state!=4&&in_column(v.tile))
  result.cells[v.tile/plane].resource+=resource_weight(v.type,v.basaltUnits);
 resolve(result);out=result;return true;
}

// Combined ledger for one canonical physical bridge span. No cache mutation:
// only continuous vertical foundations get credit; lateral geological paths
// remain unresolved until a conservative general load graph is implemented.
bool DFWorld::inspect_bridge_loads(int bank,fortress::load::SpanSnapshot& out) const noexcept {
 using namespace fortress::load;
 auto plan=bridgePlans.find(bank);int stride=0,length=0;
 if(!structuralEnabled||plan==bridgePlans.end()||!bridge_geometry(bank,plan->second,stride,length)||length+1>max_span_nodes)return false;
 SpanSnapshot result{};result.count=length+1;
 std::array<ColumnSnapshot,max_span_nodes> columns{};
 const int z=pos(bank)[2],plane=c.width*c.height;
 for(int i=0;i<result.count;++i){
  int a=bank+i*stride;auto p=pos(a);auto& n=result.nodes[i];auto& col=columns[i];n.tile=a;
  if(!inspect_vertical_loads(p[0],p[1],col))return false;
  result.input+=col.input;
  n.deck=i>0&&i<length&&!solid(a)&&!destroyedSurfaces.count(a)&&constructed_surface(a)==13;
  bool grounded=!solid(a)&&!tiles[a].stairs;
  for(int below=a-plane;grounded&&below>=0;below-=plane)
   grounded=solid(below)&&!destroyedColumns.count(below);
  n.anchor=grounded&&(i==0||i==length||(n.deck&&automaticBridgeSpans&&completed_column(a-plane)));
  if(n.deck){
   auto& cell=col.cells[z];n.load=cell.total;n.deckRating=cell.rating;
   // Remove deck self/payload from the local ledger once; put it back
   // through anchor reactions or explicit unresolved load.
   cell.kind=Empty;cell.worker=cell.resource=cell.horizontal=0;
  }
 }
 distribute(result);result.unresolved=result.deckUnresolved;
 for(int i=0;i<result.count;++i){
  auto& col=columns[i];auto& n=result.nodes[i];
  col.cells[z-1].horizontal+=n.reaction;resolve(col);
  result.foundation+=col.foundation;result.unresolved+=col.unresolved;
  if(n.anchor){const auto& footing=col.cells[z-1];n.footingTotal=footing.total;n.footingCapacity=footing.capacity;n.footingRating=footing.rating;}
 }
 out=result;return true;
}

// v5.3 read-only global load ledger. Phase order forms an acyclic graph:
// open payload -> floor/platform -> bridge -> solid -> foundation.
// Geological and general-surface edges strictly decrease a BFS rank.
// Planned bridges retain their v5.2 distance-weighted split.
int DFWorld::inspect_world_loads(fortress::load::WorldSnapshot& out) const noexcept {
 return inspect_world_loads_impl(out,false);
}
int DFWorld::inspect_world_loads_impl(fortress::load::WorldSnapshot& out,bool reuseSolidTopology) const noexcept {
 using namespace fortress::load;
 if(!structuralEnabled)return -2;
 try{
  WorldSnapshot r;const int n=int(tiles.size()),plane=c.width*c.height;
  r.cells.resize(n);auto& v=r.cells;
  // Read chunk-local storage without per-tile chunk-index divisions.
  // Clip partial edge chunks; output remains in canonical global tile order.
  for(int cz=0;cz<tiles.nz;++cz)for(int cy=0;cy<tiles.ny;++cy)for(int cx=0;cx<tiles.nx;++cx){
   const auto& block=*tiles.chunks[(cz*tiles.ny+cy)*tiles.nx+cx];
   const int x0=cx*16,y0=cy*16,z0=cz*16;
   const int dx=std::min(16,c.width-x0),dy=std::min(16,c.height-y0),dz=std::min(16,c.levels-z0);
   for(int z=0;z<dz;++z)for(int y=0;y<dy;++y){
    const int base=((z0+z)*c.height+y0+y)*c.width+x0,local=(z*16+y)*16;
    for(int x=0;x<dx;++x){const auto& t=block[local+x];v[base+x].kind=t.material==1?Stone:t.material==2?Soil:Empty;}
   }
  }
  for(int a:destroyedColumns)if(a>=0&&a<n)v[a].blocked=true;
  for(const auto& e:constructionTargets){
   const int a=e.second;auto it=structuralWorkshops.find(e.first);
   if(a<0||a>=n||it==structuralWorkshops.end()||it->second.orders)continue;
   auto& node=v[a];const int recipe=it->second.recipe;
   classify_load_construction(this,a,recipe,node);
  }
  for(const auto& d:dwarves)if(d.health){int a=index(d.x,d.y,d.z);if(a>=0)v[a].worker+=worker_weight;}
  for(const auto& item:items)if(item.state!=4&&item.tile>=0&&item.tile<n)v[item.tile].resource+=resource_weight(item.type,item.basaltUnits);
  std::vector<int> surfaceIds;surfaceIds.reserve(constructionTargets.size());
  size_t supportCount=0;
  // Enumerate surfaces in canonical order and account for open payloads once.
  // Incoming is not a source, so this may precede the grounding search.
  for(int a=0;a<n;++a){
   auto& node=v[a];node.self=self_weight(node.kind);const uint64_t w=node.source();r.input+=w;
   if(node.kind==Surface)surfaceIds.push_back(a);
   else if(node.support_node())++supportCount;
   else if(node.kind==Empty&&w){
    if(a<plane)r.foundation+=w;
    else if(v[a-plane].support_node())v[a-plane].incoming+=w;
    else r.unresolved+=w;
   }
  }
  // Grounding depends only on solid material, blocked columns and graph
  // mode. Completed wall/column classification preserves support_node(),
  // and surfaces can only replace Empty. Exact keys avoid relying on edit hooks.
  const bool warm=reuseSolidTopology&&solid_load_topology_matches();
  std::vector<int> coldGeology;
  if(!warm)coldGeology.reserve(supportCount);
  const auto& geology=warm?solidLoadTopology->order:coldGeology;
  auto solid_visit=[&](int a,int rank){if(a>=0&&v[a].support_node()&&v[a].rank<0){v[a].rank=rank;coldGeology.push_back(a);}};
  // Canonical upward, west, east, north, south admission order is
  // unchanged. Avoid coordinate conversion for vertical-only traversal;
  // graph traversal needs only the in-plane coordinate.
  auto lateral_neighbors=[&](int a){
   const int local=a%plane,x=local%c.width;
   return std::array<int,4>{x>0?a-1:-1,x+1<c.width?a+1:-1,
     local>=c.width?a-c.width:-1,local<plane-c.width?a+c.width:-1};
  };
  if(warm){
   for(size_t i=0;i<geology.size();++i)v[geology[i]].rank=solidLoadTopology->ranks[i];
  }else{
   for(int a=0;a<plane;++a)solid_visit(a,0);
   for(size_t i=0;i<geology.size();++i){
    int a=geology[i],rank=v[a].rank+1;
    if(a<n-plane)solid_visit(a+plane,rank);
    if(graphSupport)for(int b:lateral_neighbors(a))solid_visit(b,rank);
   }
  }
  r.groundedSolids=uint32_t(geology.size());
  auto grounded=[&](int a){return a>=0&&v[a].support_node()&&v[a].rank>=0;};
  auto bank=[&](int a){return a>=plane&&a<n&&!solid(a)&&!tiles[a].stairs&&grounded(a-plane);};
  auto direct=[&](int a){return a<plane||grounded(a-plane);};
  std::vector<int> floorQueue;floorQueue.reserve(surfaceIds.size());
  auto seed_surface=[&](int a){if(v[a].rank<0){v[a].rank=0;floorQueue.push_back(a);}};
  // Register planned spans before general surfaces. Only live deck cells
  // participate; an incomplete gap is never treated as a support edge.
  r.spans.reserve(bridgePlans.size());
  for(auto e:bridgePlans){
   int stride=0,length=0;if(!bridge_geometry(e.first,e.second,stride,length)||length+1>max_span_nodes)return -2;
   SpanSnapshot s;s.count=length+1;
   for(int i=0;i<s.count;++i){
    int a=e.first+i*stride;auto& node=s.nodes[i];node.tile=a;
    node.deck=i>0&&i<length&&v[a].kind==Surface&&v[a].recipe==13;
    if(node.deck){v[a].planned=true;node.load=1;}
    node.anchor=bank(a)&&(i==0||i==length||(node.deck&&automaticBridgeSpans&&v[a-plane].kind==Column));
   }
   distribute(s);
   for(int i=1;i<length;++i)if(s.nodes[i].deck&&(s.nodes[i].left>=0||s.nodes[i].right>=0))seed_surface(s.nodes[i].tile);
   r.spans.push_back(s);
  }
  // Legacy single-cell bridges have opposing-bank support. Prefer X over Y
  // for a deterministic choice when both pairs qualify. They are terminal
  // anchors for connected floors, not paths back into floors.
  auto legacy_pair=[&](int a){
   auto ns=neighbors(a);for(int k:{0,2})if(bank(ns[k])&&bank(ns[k+1]))return std::array<int,2>{ns[k],ns[k+1]};
   return std::array<int,2>{-1,-1};
  };
  for(int a:surfaceIds)if(!v[a].planned){
   if(v[a].recipe==13){if(legacy_pair(a)[0]>=0)seed_surface(a);}
   else if(direct(a))seed_surface(a);
  }
  if(graphSupport)for(size_t i=0;i<floorQueue.size();++i){
   int a=floorQueue[i];auto ns=neighbors(a);
   for(int k=0;k<4;++k){int b=ns[k];if(b>=0&&v[b].kind==Surface&&!v[b].planned&&v[b].recipe!=13&&v[b].rank<0){v[b].rank=v[a].rank+1;floorQueue.push_back(b);}}
  }
  r.groundedSurfaces=uint32_t(floorQueue.size());
  // Route general surfaces from largest rank toward a terminal. Transfer
  // equal shares to all shortest-path peers, lower tile ID owns remainder.
  auto split_to=[&](uint64_t weight,std::array<int,4>& ids,int count){
   std::sort(ids.begin(),ids.begin()+count);uint64_t shares[4]{};
   split_equal(weight,count,shares);for(int i=0;i<count;++i)v[ids[i]].incoming+=shares[i];
  };
  for(auto it=floorQueue.rbegin();it!=floorQueue.rend();++it){
   int a=*it;auto& node=v[a];if(node.planned||node.recipe==13)continue;
   uint64_t w=node.total();
   if(node.rank==0){if(a<plane)r.foundation+=w;else v[a-plane].incoming+=w;}
   else{
    auto ns=neighbors(a);std::array<int,4> ids{};int count=0;
    for(int k=0;k<4;++k){int b=ns[k];if(b>=0&&v[b].kind==Surface&&v[b].rank==node.rank-1)ids[count++]=b;}
    if(!count)return -3;
    split_to(w,ids,count);r.surfaceLateral+=w;
   }
  }
  for(int a:surfaceIds)if(!v[a].planned){
   auto& node=v[a];uint64_t w=node.total();
   if(node.rank<0)r.unresolved+=w;
   else if(node.recipe==13){auto pair=legacy_pair(a);if(pair[0]<0)return -3;
    v[pair[0]-plane].incoming+=w-w/2;v[pair[1]-plane].incoming+=w/2;
    r.bridgeInput+=w;r.bridgeReactions+=w;
   }
  }
  // One global span ledger, not a sum of independent column snapshots:
  // every deck source and incoming surface share enters exactly one span.
  for(auto& s:r.spans){
   for(int i=1;i<s.count-1;++i){auto& node=s.nodes[i];if(node.deck){node.load=v[node.tile].total();node.deckRating=v[node.tile].rating();}}
   distribute(s);r.bridgeInput+=s.deckInput;r.bridgeReactions+=s.reactions;r.bridgeUnresolved+=s.deckUnresolved;r.unresolved+=s.deckUnresolved;
   for(int i=0;i<s.count;++i){auto& node=s.nodes[i];if(node.anchor)v[node.tile-plane].incoming+=node.reaction;}
  }
  // Transfer solids in reverse BFS order. Prefer a directly lower ranked
  // footing; otherwise divide among shortest horizontal paths. No upward
  // transfer, no cycles, no duplicate source terms.
  for(auto it=geology.rbegin();it!=geology.rend();++it){
   int a=*it;const auto& node=v[a];uint64_t w=node.total();
   if(a<plane){r.foundation+=w;continue;}
   if(grounded(a-plane)&&v[a-plane].rank==node.rank-1){v[a-plane].incoming+=w;continue;}
   std::array<int,4> ids{};int count=0;
   if(graphSupport)for(int b:lateral_neighbors(a)){if(grounded(b)&&v[b].rank==node.rank-1)ids[count++]=b;}
   if(!count)return -3;
   split_to(w,ids,count);r.geologicalLateral+=w;
  }
  // All transfers are now final. Fuse candidate selection into the existing
  // conservation/rating pass, avoiding a second dense traversal. Keep the
  // standalone selector as an independent differential reference.
  for(int a=0;a<n;++a){
   const auto& node=v[a];
   if(node.solid_node()&&node.rank<0)r.unresolved+=node.total();
   if(node.rating()!=Overloaded)continue;
   ++r.overloaded;
   if(node.blocked||node.rank<0||(node.kind!=Wall&&node.kind!=Column&&node.kind!=Surface))continue;
   const uint64_t excess=node.total()-fortress::load::capacity(node.kind);
   if(excess>r.selected.excess)r.selected={a,excess}; // ascending tile, stable tie
  }
  for(auto& s:r.spans)for(int i=0;i<s.count;++i){auto& node=s.nodes[i];if(node.anchor){auto& f=v[node.tile-plane];node.footingTotal=f.total();node.footingCapacity=fortress::load::capacity(f.kind);node.footingRating=f.rating();}}
  if(r.input!=r.foundation+r.unresolved||r.bridgeInput!=r.bridgeReactions+r.bridgeUnresolved)return -3;
  if(reuseSolidTopology&&!warm)remember_solid_load_topology(coldGeology,r);
  out=std::move(r);return 0;
 }catch(...){return -3;}
}

// Incremental phased floor, bridge and solid transfer. Dense reference unchanged.
// Every changed incoming edge replaces its previous integer share with the
// newly rounded share, not a rounded delta. Higher ranks always settle first.
int DFWorld::inspect_world_loads_incremental(fortress::load::WorldSnapshot& out,size_t* propagated) const noexcept {
 return inspect_world_loads_incremental_impl(&out,nullptr,propagated);
}
int DFWorld::inspect_world_loads_incremental_impl(fortress::load::WorldSnapshot* out,fortress::load::OverloadCandidate* selected,size_t* propagated,size_t publicationBudget,size_t scratchBudget,size_t pageLimitOverride,bool sourcePreflight) const noexcept {
 using namespace fortress::load;
 if(!structuralEnabled)return -2;
 if(!dynamic_load_matches()){
  dynamicLoadCache.reset();
  WorldSnapshot dense;int rc=inspect_world_loads_impl(dense,true);
  if(!rc){remember_dynamic_load(dense,{},publicationBudget);if(selected)*selected=dense.selected;
   if(out)*out=std::move(dense);if(propagated)*propagated=0;}
  return rc;
 }
 // Only explicit policy stops may retry using the dense solver.
 DynamicLoadWork attempt;
 auto charge=[&](size_t count,size_t unit){
  if(unit&&count>(scratchBudget-attempt.scratchBytes)/unit)
   throw LoadAdaptiveStop{LoadFallback::ScratchBudget};
  attempt.scratchBytes+=count*unit;
 };
 try{
  const auto prior=dynamicLoadCache;const auto& old=prior->snapshot;
  const size_t pages=(old.cells.size()+dynamicLoadPageSize-1)/dynamicLoadPageSize;
  const size_t spanPages=(old.spans.size()+dynamicSpanPageSize-1)/dynamicSpanPageSize;
  const size_t summaryPages=(prior->candidates.tree.size()+63)/64;
  // Preserve Stage529's 3,399-page maximum-world sparse fixture.
  const size_t pageLimit=pageLimitOverride?pageLimitOverride:std::max<size_t>(64,pages/4);
  const int n=int(old.cells.size()),plane=c.width*c.height;
  charge(dwarves.size(),64);charge(items.size(),64);
  struct SourceLoad {int tile;uint64_t worker,resource;};
  std::vector<SourceLoad> live;
  for(const auto& d:dwarves)if(d.health){int a=index(d.x,d.y,d.z);if(a>=0)live.push_back({a,worker_weight,0});}
  for(const auto& item:items)if(item.state!=4&&item.tile>=0&&item.tile<n){
   const auto weight=resource_weight(item.type,item.basaltUnits);if(weight)live.push_back({item.tile,0,weight});
  }
  std::sort(live.begin(),live.end(),[](const SourceLoad& a,const SourceLoad& b){return a.tile<b.tile;});
  // Large source redistributions often touch far more pages than their
  // surface footprint. Compare actual aggregated old/new loads before
  // detaching any page. This is a deterministic heuristic, not a proof
  // of closure size; the exact dense path preserves the same result.
  const size_t sourceLimit=std::max<size_t>(2048,size_t(n)/192);
  if(sourcePreflight&&prior->sources.size()+live.size()>=sourceLimit){
   // Coalesce in place only on the large-source path. The unique-tile
   // upper bound can rule out preflight for concentrated stockpiles.
   size_t unique=0;
   for(size_t i=0;i<live.size();++i){
    const auto entry=live[i];
    if(unique&&live[unique-1].tile==entry.tile){
     live[unique-1].worker+=entry.worker;live[unique-1].resource+=entry.resource;
    }else live[unique++]=entry;
   }
   live.resize(unique);
  }
  if(sourcePreflight&&prior->sources.size()+live.size()>=sourceLimit){
   size_t p=0,q=0;
   while(p<prior->sources.size()||q<live.size()){
    int a=std::min(p<prior->sources.size()?prior->sources[p]:n,q<live.size()?live[q].tile:n);
    if(p<prior->sources.size()&&prior->sources[p]==a)++p;
    uint64_t worker=0,resource=0;
    while(q<live.size()&&live[q].tile==a){worker+=live[q].worker;resource+=live[q].resource;++q;}
    const auto& prev=old.cells[a];
    if(prev.worker!=worker||prev.resource!=resource)
     if(++attempt.changedSources>=sourceLimit)throw LoadAdaptiveStop{LoadFallback::SourceCoverage};
   }
  }
  // Do not allocate or copy the paged generation on a source-policy stop.
  charge(1,sizeof(DynamicLoadCache)+4096);
  charge(pages+spanPages+summaryPages,2*sizeof(std::shared_ptr<void>));
  charge(prior->sources.size(),2*sizeof(int));
  auto next=std::make_shared<DynamicLoadCache>(*prior);auto& r=next->snapshot;
  next->work={};next->work.warm=true;
  // All reads use the const view; only real writes detach 256-cell pages.
  const auto& v=std::as_const(r.cells);
  const auto& spanView=std::as_const(r.spans);
  const auto& dependencies=*prior->bridgeDependencies;
  auto write_span=[&](size_t i)->SpanSnapshot&{
   if(spanView.page_identity(i)==old.spans.page_identity(i)){
    charge(1,dynamicSpanPageSize*sizeof(SpanSnapshot)+64);++next->work.detachedSpanPages;
   }
   return r.spans[i];
  };
  // Allocate marker storage only for visited pages. Bounded by the number
  // of admitted load pages; no n-cell zero fill on localized changes.
  struct DirtyPage {std::array<uint64_t,4> touched{},queued{};bool detached=false;};
  std::map<size_t,DirtyPage> marks;std::vector<int> changed;
  auto mark_bit=[](std::array<uint64_t,4>& bits,size_t offset){
   uint64_t bit=uint64_t(1)<<(offset%64);auto& word=bits[offset/64];
   bool fresh=!(word&bit);word|=bit;return fresh;
  };
  auto marker=[&](int a)->DirtyPage&{
   size_t page=size_t(a)/dynamicLoadPageSize;auto it=marks.find(page);
   if(it!=marks.end())return it->second;
   charge(1,sizeof(DirtyPage)+96);return marks.try_emplace(page).first->second;
  };
  auto write=[&](int a)->WorldNode&{
   auto& page=marker(a);
   if(!page.detached){
    if(attempt.abandonedPages>=pageLimit)throw LoadAdaptiveStop{LoadFallback::PageCoverage};
    charge(1,dynamicLoadPageSize*sizeof(WorldNode)+64);
    page.detached=true;++next->work.detachedPages;++attempt.abandonedPages;
   }
   if(mark_bit(page.touched,size_t(a)%dynamicLoadPageSize)){charge(1,2*sizeof(int));changed.push_back(a);}
   return r.cells[a];
  };
  // Floor ranks and solid ranks belong to different DAGs. All floor
  // changes settle first, then span reactions, then geological transfers.
  std::priority_queue<std::pair<int,int>> dirty,floors;
  std::set<size_t> dirtySpans;
  auto enqueue=[&](int a){
   if(v[a].kind==Surface&&v[a].planned){
    size_t span=dependencies.deckOwner.at(a);
    if(!dirtySpans.count(span)){charge(1,64);dirtySpans.insert(span);}return;
   }
   auto& page=marker(a);
   if(mark_bit(page.queued,size_t(a)%dynamicLoadPageSize)){
    charge(1,2*sizeof(std::pair<int,int>));
    if(v[a].kind==Surface)floors.emplace(v[a].rank,a);else dirty.emplace(v[a].rank,a);
   }
  };
  auto replace_weight=[](uint64_t& value,uint64_t before,uint64_t after){
   if(value<before||UINT64_MAX-(value-before)<after)throw std::logic_error("load ledger delta");
   value=value-before+after;
  };
  auto incoming=[&](int a,uint64_t before,uint64_t after){
   if(before==after)return;
   replace_weight(write(a).incoming,before,after);
   if(v[a].rank<0&&!v[a].planned)replace_weight(r.unresolved,before,after);else enqueue(a);
  };
  auto apply_source=[&](int a,uint64_t worker,uint64_t resource){
   const auto& prev=old.cells[a];if(prev.worker==worker&&prev.resource==resource)return;
   const uint64_t before=prev.source();auto& node=write(a);node.worker=worker;node.resource=resource;
   const uint64_t after=node.source();if(before==after)return;
   replace_weight(r.input,before,after);
   if(node.kind==Empty){
    if(a<plane)replace_weight(r.foundation,before,after);
    else if(v[a-plane].support_node())incoming(a-plane,before,after);
    else replace_weight(r.unresolved,before,after);
   }else if(node.rank<0&&!node.planned)replace_weight(r.unresolved,before,after);
   else enqueue(a);
  };
  // Merge sorted old occupied tiles with newly aggregated physical loads.
  // Stationary workers and materials do not detach any storage.
  next->sources.clear();size_t p=0,q=0;
  while(p<prior->sources.size()||q<live.size()){
   int a=std::min(p<prior->sources.size()?prior->sources[p]:n,q<live.size()?live[q].tile:n);
   if(p<prior->sources.size()&&prior->sources[p]==a)++p;
   uint64_t worker=0,resource=0;
   while(q<live.size()&&live[q].tile==a){worker+=live[q].worker;resource+=live[q].resource;++q;}
   if(worker||resource)next->sources.push_back(a);
   apply_source(a,worker,resource);
  }
  size_t visited=0;
  auto grounded=[&](int a){return a>=0&&v[a].support_node()&&v[a].rank>=0;};
  auto bank=[&](int a){return a>=plane&&a<n&&!solid(a)&&!tiles[a].stairs&&grounded(a-plane);};
  while(!floors.empty()){
   int a=floors.top().second;floors.pop();++visited;++next->work.floors;
   const auto& node=v[a];uint64_t before=old.cells[a].total(),after=node.total();
   if(before==after)continue;
   if(node.recipe==13){
    // Legacy bridges use the same X-first opposing bank selection.
    auto ns=neighbors(a);int left=-1,right=-1;
    for(int k:{0,2})if(bank(ns[k])&&bank(ns[k+1])){left=ns[k];right=ns[k+1];break;}
    if(left<0)return -3;
    incoming(left-plane,before-before/2,after-after/2);
    incoming(right-plane,before/2,after/2);
    replace_weight(r.bridgeInput,before,after);replace_weight(r.bridgeReactions,before,after);
   }else if(node.rank==0){
    if(a<plane)replace_weight(r.foundation,before,after);else incoming(a-plane,before,after);
   }else{
    auto ns=neighbors(a);std::array<int,4> ids{};int count=0;
    for(int k=0;k<4;++k){int b=ns[k];if(b>=0&&v[b].kind==Surface&&v[b].rank==node.rank-1)ids[count++]=b;}
    if(!count)return -3;
    std::sort(ids.begin(),ids.begin()+count);
    uint64_t oldShares[4]{},newShares[4]{};split_equal(before,count,oldShares);split_equal(after,count,newShares);
    for(int i=0;i<count;++i)incoming(ids[i],oldShares[i],newShares[i]);
    replace_weight(r.surfaceLateral,before,after);
   }
  }
  for(size_t i:dirtySpans){
   auto& span=write_span(i);const auto& prev=old.spans[i];++visited;++next->work.spans;
   for(int j=1;j<span.count-1;++j){auto& node=span.nodes[j];if(node.deck){
    node.load=v[node.tile].total();node.deckRating=v[node.tile].rating();
   }}
   // Redistribute the complete affected span: distance-weighted integer
   // shares, disconnected gaps, internal pier reactions and rounding.
   distribute(span);
   replace_weight(r.bridgeInput,prev.deckInput,span.deckInput);
   replace_weight(r.bridgeReactions,prev.reactions,span.reactions);
   replace_weight(r.bridgeUnresolved,prev.deckUnresolved,span.deckUnresolved);
   replace_weight(r.unresolved,prev.deckUnresolved,span.deckUnresolved);
   for(int j=0;j<span.count;++j)if(span.nodes[j].anchor)
    incoming(span.nodes[j].tile-plane,prev.nodes[j].reaction,span.nodes[j].reaction);
  }
  while(!dirty.empty()){
   const int a=dirty.top().second;dirty.pop();++visited;++next->work.solids;
   const auto& node=v[a];const uint64_t before=old.cells[a].total(),after=node.total();
   if(before==after)continue;
   if(a<plane){replace_weight(r.foundation,before,after);continue;}
   if(v[a-plane].support_node()&&v[a-plane].rank==node.rank-1){incoming(a-plane,before,after);continue;}
   std::array<int,4> ids{};int count=0;
   if(graphSupport){const auto ns=neighbors(a);for(int k=0;k<4;++k){
    int b=ns[k];if(b>=0&&v[b].support_node()&&v[b].rank==node.rank-1)ids[count++]=b;
   }}
   if(!count)return -3;
   std::sort(ids.begin(),ids.begin()+count);
   uint64_t oldShares[4]{},newShares[4]{};split_equal(before,count,oldShares);split_equal(after,count,newShares);
   for(int i=0;i<count;++i)incoming(ids[i],oldShares[i],newShares[i]);
   replace_weight(r.geologicalLateral,before,after);
  }
  // Only candidate pages with changed eligible excess need rebuilding.
  // Natural overloads contribute to the count but never enter the index.
  std::set<size_t> candidatePages;
  for(int a:changed){
   const auto& before=old.cells[a];const auto& after=v[a];
   const bool was=before.rating()==Overloaded,is=after.rating()==Overloaded;
   if(was&&!is){if(!r.overloaded)return -3;--r.overloaded;}
   else if(!was&&is)++r.overloaded;
   const uint64_t oldExcess=load_candidate_excess(before),newExcess=load_candidate_excess(after);
   if(oldExcess!=newExcess){
    size_t page=size_t(a)/dynamicLoadPageSize;
    if(!candidatePages.count(page)){charge(1,64);candidatePages.insert(page);}
   }
  }
  for(size_t page:candidatePages){
   LoadCandidateIndex::Summary summary;
   const size_t begin=page*dynamicLoadPageSize,end=std::min(begin+dynamicLoadPageSize,v.size());
   for(size_t a=begin;a<end;++a){
    const uint64_t excess=load_candidate_excess(v[a]);if(excess)
     summary=LoadCandidateIndex::combine(summary,{{int(a),excess},1});
   }
   size_t depth=1;for(size_t p=next->candidates.leaves;p>1;p/=2)++depth;
   charge(depth,64*sizeof(LoadCandidateIndex::Summary)+64);
   next->candidates.replace_page(page,summary,next->work.candidateTreeWrites);
   next->work.candidateScannedCells+=end-begin;
  }
  r.selected=next->candidates.best();
  next->work.candidatePages=candidatePages.size();
  next->work.ratedCells=changed.size();next->work.scratchPages=marks.size();
  // Exact topology keeps footing kind/capacity fixed. Only changed
  // final totals need refresh, including consumers on untouched decks.
  for(int a:changed){
   const auto& f=v[a];if(f.total()==old.cells[a].total())continue;
   auto found=dependencies.footingConsumers.find(a);if(found==dependencies.footingConsumers.end())continue;
   for(const auto& anchor:found->second){
    auto& node=write_span(anchor.span).nodes[anchor.node];
    node.footingTotal=f.total();node.footingCapacity=fortress::load::capacity(f.kind);
    node.footingRating=f.rating();++next->work.footingRefreshes;
   }
  }
  if(r.input!=r.foundation+r.unresolved||r.bridgeInput!=r.bridgeReactions+r.bridgeUnresolved)return -3;
  // Diagnostic callers still receive the complete original vector format.
  // The automatic scheduler requests only the selected candidate: no
  // full cell materialization and no dense ratings pass on a warm hit.
  if(out){
   WorldSnapshot dense;static_cast<WorldLoadLedger&>(dense)=static_cast<const WorldLoadLedger&>(r);
   dense.spans.resize(spanView.size());for(size_t i=0;i<spanView.size();++i)dense.spans[i]=spanView[i];
   dense.cells.resize(v.size());
   for(size_t a=0;a<v.size();++a)dense.cells[a]=v[a];
   *out=std::move(dense);
  }
  next->work.scratchBytes=attempt.scratchBytes;next->work.changedSources=attempt.changedSources;
  if(selected)*selected=r.selected;
  dynamicLoadCache=std::move(next);
  if(propagated)*propagated=visited;return 0;
 }catch(const LoadAdaptiveStop& stop){
  // Partial COW image and queues have unwound. Keep the old immutable
  // publication until the authoritative dense retry succeeds.
  attempt.fallback=stop.reason;
  WorldSnapshot dense;int rc=inspect_world_loads_impl(dense,true);
  if(rc)return rc;
  dynamicLoadCache.reset();
  remember_dynamic_load(dense,{},publicationBudget,&attempt);
  if(selected)*selected=dense.selected;
  if(out)*out=std::move(dense);if(propagated)*propagated=0;return 0;
 }catch(...){return -3;}
}

uint32_t DF_CALL df_abi_version(){return 1;}
uint32_t DF_CALL df_feature_version(){return 241;}
int32_t DF_CALL df_get_config(const DFWorld* w,DFConfig* out){if(!w||!out)return -1;*out=w->c;return 0;}
static int32_t save_size_base(const DFWorld* w,uint32_t* out){if(!w||!out)return -1;int version=save_version(*w);size_t n=84+w->tiles.size()*28+w->dwarves.size()*88+w->orders.size()*12;for(auto& r:w->routes)if(r.hierarchical)n+=4+4*r.path.size();if(version>=4)n+=8+4*w->stockpiles.size()+20*w->items.size();if(version>=5)n+=8+(version>=6?28:24)*w->builds.size()+4*w->workshops.size();if(version>=8)n+=4+12*w->farms.size();if(version>=9)n+=4;if(version>=10)n+=4+8*w->automation.size();if(version>=11)n+=52+4*w->items.size();if(w->fluidEnabled)n+=40+((w->populatedFluid||!w->hydraulic.empty())?8+8*w->hydraulic.size():0);else if(w->generationProfile)n+=20;if(w->thermalEnabled&&!w->coupledHeat)n+=60+4*w->tiles.size();if(w->phaseEnabled&&!w->coupledHeat)n+=16+4*w->tiles.size();if(w->telemetry&&!w->coupledHeat)n+=128;if(w->nutritionRecovery)n+=16;if(w->structuralEnabled)n+=24;if(w->populatedStructural)n+=32;if(w->incrementalStructural)n+=40+(w->populatedStructural?4:0)+w->structuralMarks.size()+4*w->structuralFrontier.size();if(w->localizedStructural)n+=8+4*w->deferredCollapse.size();if(w->structuralEvacuation)n+=24;if(w->impactCooldown)n+=16+4*w->lastImpact.size();if(w->burial)n+=32+8*w->burial->size();if(w->burialSurvival)n+=32;if(w->rescueEnabled)n+=36;if(w->concurrentRescue)n+=24+16*w->rescueJobs.size();if(w->persistentRescue){n+=20+(w->adaptiveRescue?8:w->rescueCapacity!=8?4:0);for(const auto& f:w->rescueFrontiers)n+=8+4*f.second.encode().size();}if(!w->rescueFailures.empty())n+=20+24*w->rescueFailures.size();if(w->structuralEnabled&&!w->items.empty())n+=20+8*w->items.size();if(!w->structuralStockpiles.empty())n+=20+4*w->structuralStockpiles.size();if(w->structuralHauling)n+=20+12*w->items.size();if(w->destructibleStockpiles)n+=16;if(w->structuralNutrition)n+=16;if(w->structuralNutritionReservations)n+=16;if(w->kitchen>=0)n+=28;if(!w->structuralWorkshops.empty())n+=20+16*w->structuralWorkshops.size();if(w->extendedCrafting)n+=16;if(w->multiCrafting)n+=20+8*w->smeltHeld.size();if(w->industrialPlanning)n+=60;if(w->industrialReconciliation)n+=20+12*w->structuralWorkshops.size();if(!w->constructionTargets.empty())n+=20+8*w->constructionTargets.size();if(w->dynamicConstructionStaging)n+=16;if(w->resilientLogistics)n+=16;if(w->logisticsAudit)n+=20+36*w->logistics.size();if(w->surfaceNavigation)n+=20+4*w->destroyedSurfaces.size();if(w->surfaceGravity)n+=16;if(w->structuralEnabled&&w->unrestrictedFluid)n+=16;if(w->foundationSupport)n+=16;if(w->graphSupport)n+=20+4*w->destroyedColumns.size();if(w->debrisEnabled)n+=20+8*w->columnKits.size();if(w->surfaceDebris)n+=20+8*w->surfaceKits.size();if(w->debrisImpact)n+=16;if(w->floodedDebrisImpact)n+=16;if(w->builtKitProvenance)n+=20+12*w->builtKits.size();if(w->staircaseSupport)n+=16;if(w->fairConstructionScheduling)n+=16;if(w->componentMaterialScheduling)n+=16;if(w->indexedMaterialScheduling)n+=16;if(w->scalableWorkshopScheduling)n+=16;if(w->componentReadinessScheduling)n+=16;if(w->hydraulicDebrisBurial)n+=16;if(w->extendedHydraulicDisplacement)n+=16;if(w->emergencyAccess)n+=32;if(w->corridorAccess)n+=20+16*w->corridorDigs.size();if(w->generalAccess){n+=20;for(const auto& r:w->generalDigs)n+=16+4*r.path.size();}if(w->costAwareAccess)n+=20;if(w->persistentAccess)n+=20+(12+4*DFWorld::accessMaskWords)*w->accessFrontiers.size();if(w->dynamicAccess)n+=16;if(w->fairAccess){n+=20;for(const auto& e:w->accessFrontiers)if(e.second.recheckNode)n+=12;}if(w->durableAccess){n+=20;for(const auto& e:w->accessFrontiers)if(e.second.durableWorker||e.second.pending.empty())n+=12;}if(w->immediateAccess)n+=16;if(w->managedAccess)n+=20+12*w->evictedAccess.size();if(w->cooledAccess)n+=20+8*w->accessCooldown.size();if(w->adaptiveAccess)n+=16;if(w->reactiveAccess)n+=16;if(w->preciseAccess)n+=16;if(w->verticalAccess)n+=16;if(w->stackedAccess)n+=20;if(w->reconstructionPolicy)n+=20+4*w->suppressedReconstruction.size();if(w->generalReconstruction)n+=4+8*w->pendingInfrastructureRepair.size();if(n>UINT32_MAX)return -3;*out=uint32_t(n);return 0;}
static int32_t save_base(const DFWorld* w,Writer& a,uint32_t cap){if(!w)return -1;try{uint32_t n=0;int rc=save_size_base(w,&n);if(rc)return rc;if(cap!=n)return -3;const size_t start=begin_save_region(a,n);encode(*w,a);if(a.b.size()-start>n)return -3;Writer prefix;prefix.limit=n;if(w->fluidEnabled){Writer& e=prefix;e.b.clear();e.u(0x46534644);bool extended=w->populatedFluid||!w->hydraulic.empty();e.u(w->unrestrictedFluid?16:w->hydraulic_extended()?15:extended?14:13);e.u(w->generationProfile);e.u(uint32_t(a.b.size()-start));e.u(uint32_t(w->fluidCursor));e.u(uint32_t(w->waterAdded));e.u(uint32_t(w->waterAdded>>32));e.u(uint32_t(w->waterRemoved));e.u(uint32_t(w->waterRemoved>>32));if(extended){e.u(w->unrestrictedFluid?2:w->populatedFluid?1:0);e.u(uint32_t(w->hydraulic.size()));for(auto v:w->hydraulic){e.u(uint32_t(v.first));e.u(DFWorld::hydraulic_kind(v.second));}}prepend_save_envelope(a,e,start,n);}else if(w->generationProfile){Writer& envelope=prefix;envelope.b.clear();envelope.u(0x46534644);envelope.u(12);envelope.u(w->generationProfile);envelope.u(uint32_t(a.b.size()-start));prepend_save_envelope(a,envelope,start,n);}if(w->thermalEnabled&&!w->coupledHeat){Writer& e=prefix;e.b.clear();e.u(0x46534644);e.u(w->safeThermalRoutes?23:w->thermalHazards?22:w->populatedThermal?21:w->vaporTransport?(std::any_of(w->hydraulic.begin(),w->hydraulic.end(),[](const auto& h){return h.second!=2;})?20:19):w->phaseEnabled?18:17);e.u(uint32_t(a.b.size()-start));e.u(uint32_t(w->thermalCursor));e.u(uint32_t(w->tiles.size()));for(uint64_t v:{w->energyAdded,w->energyRemoved,w->magmaAdded,w->magmaRemoved}){e.u(uint32_t(v));e.u(uint32_t(v>>32));}e.u(0);if(w->phaseEnabled){for(uint64_t v:{w->evaporated,w->condensed}){e.u(uint32_t(v));e.u(uint32_t(v>>32));}}for(size_t i=0;i<w->tiles.size();++i){e.u((w->heat[i]<<3)|w->magma[i]);if(w->phaseEnabled)e.u(w->steam[i]|(uint32_t(w->rock[i])<<3));}prepend_save_envelope(a,e,start,n);}if(w->telemetry&&!w->coupledHeat){Writer& e=prefix;e.b.clear();e.u(0x46534644);e.u(24);e.u(uint32_t(a.b.size()-start));for(uint64_t v:{w->env.temperature_damage,w->env.magma_damage,w->env.steam_damage,w->env.drowning_damage,w->env.actual_health_lost,w->env.thermal_deaths,w->env.magma_deaths,w->env.steam_deaths,w->env.drowning_deaths,w->env.mixed_deaths,w->env.evacuation_attempts,w->env.evacuation_steps,w->env.evacuation_failures,w->env.route_invalidations}){e.u(uint32_t(v));e.u(uint32_t(v>>32));}prepend_save_envelope(a,e,start,n);}if(w->nutritionRecovery){Writer& e=prefix;e.b.clear();e.u(0x46534644);e.u(25);e.u(uint32_t(a.b.size()-start));prepend_save_envelope(a,e,start,n);}if(w->structuralEnabled){Writer& e=prefix;e.b.clear();e.u(0x46534644);e.u(w->populatedStructural?28:26);e.u(uint32_t(a.b.size()-start));e.u(uint32_t(w->structuralMoves));e.u(uint32_t(w->structuralMoves>>32));if(w->populatedStructural)for(uint64_t v:{w->impact.hits,w->impact.health_lost,w->impact.deaths,w->impact.blocked}){e.u(uint32_t(v));e.u(uint32_t(v>>32));}prepend_save_envelope(a,e,start,n);}if(w->incrementalStructural){Writer& e=prefix;e.b.clear();e.u(0x46534644);e.u(w->localizedStructural?31:w->populatedStructural?29:27);e.u(uint32_t(a.b.size()-start));e.u(uint32_t(w->structuralMarks.size()));e.u(w->structuralStage);e.u(w->structuralCursor);e.u(w->structuralHead);e.u(uint32_t(w->structuralFrontier.size()));e.u(w->structuralOps);if(w->populatedStructural)e.u(w->structuralBlocked?1:0);if(w->localizedStructural){e.u(uint32_t(w->deferredCollapse.size()));e.u(uint32_t(w->retryAfter+1));for(int a:w->deferredCollapse)e.u(uint32_t(a));}e.b.insert(e.b.end(),w->structuralMarks.begin(),w->structuralMarks.end());for(int v:w->structuralFrontier)e.u(uint32_t(v));prepend_save_envelope(a,e,start,n);}if(w->structuralEvacuation){Writer& e=prefix;e.b.clear();e.u(0x46534644);e.u(30);e.u(uint32_t(a.b.size()-start));e.u(uint32_t(w->structuralEscapes));e.u(uint32_t(w->structuralEscapes>>32));prepend_save_envelope(a,e,start,n);}if(w->impactCooldown){Writer& e=prefix;e.b.clear();e.u(0x46534644);e.u(32);e.u(uint32_t(a.b.size()-start));for(auto t:w->lastImpact)e.u(t);prepend_save_envelope(a,e,start,n);}if(w->burial){Writer& e=prefix;e.b.clear();e.u(0x46534644);e.u(33);e.u(uint32_t(a.b.size()-start));for(auto v:w->burial->encode())e.u(v);prepend_save_envelope(a,e,start,n);}if(w->burialSurvival){Writer& e=prefix;e.b.clear();e.u(0x46534644);e.u(34);e.u(uint32_t(a.b.size()-start));for(uint64_t v:{w->burialStats.health_lost,w->burialStats.deaths}){e.u(uint32_t(v));e.u(uint32_t(v>>32));}prepend_save_envelope(a,e,start,n);}if(w->rescueEnabled){Writer& e=prefix;e.b.clear();e.u(0x46534644);e.u(w->rescuePathfinding?36:35);e.u(uint32_t(a.b.size()-start));e.u(w->rescueVictim);e.u(w->rescueWorker);e.u(w->rescueProgress);e.u(uint32_t(w->rescueRecovered));e.u(uint32_t(w->rescueRecovered>>32));prepend_save_envelope(a,e,start,n);}if(w->concurrentRescue){Writer& e=prefix;e.b.clear();e.u(0x46534644);e.u(37);e.u(uint32_t(a.b.size()-start));for(auto v:w->rescueJobs.encode())e.u(v);prepend_save_envelope(a,e,start,n);}if(w->persistentRescue){Writer& e=prefix;e.b.clear();e.u(0x46534644);e.u(w->adaptiveRescue?40:w->rescueCapacity==8?38:39);e.u(uint32_t(a.b.size()-start));if(w->adaptiveRescue||w->rescueCapacity!=8)e.u(w->rescueCapacity);if(w->adaptiveRescue)e.u(w->rescueQuietTicks);e.u(uint32_t(w->rescueFrontiers.size()));for(const auto& f:w->rescueFrontiers){auto words=f.second.encode();e.u(uint32_t(f.first));e.u(uint32_t(words.size()));for(int v:words)e.u(uint32_t(v));}prepend_save_envelope(a,e,start,n);}if(!w->rescueFailures.empty()){Writer& e=prefix;e.b.clear();e.u(0x46534644);e.u(41);e.u(uint32_t(a.b.size()-start));e.u(uint32_t(w->rescueFailures.size()));for(const auto& x:w->rescueFailures){e.u(x.first.first);e.u(x.first.second);e.u(x.second.target);e.u(x.second.origin);e.u(x.second.tick);e.u(x.second.reason);}prepend_save_envelope(a,e,start,n);}if(w->structuralEnabled&&!w->items.empty()){Writer& e=prefix;e.b.clear();e.u(0x46534644);e.u(42);e.u(uint32_t(a.b.size()-start));e.u(uint32_t(w->items.size()));for(const auto& v:w->items){e.u(uint32_t(v.type));e.u(uint32_t(v.tile));}prepend_save_envelope(a,e,start,n);}if(!w->structuralStockpiles.empty()){Writer& e=prefix;e.b.clear();e.u(0x46534644);e.u(43);e.u(uint32_t(a.b.size()-start));e.u(uint32_t(w->structuralStockpiles.size()));for(int v:w->structuralStockpiles)e.u(uint32_t(v));prepend_save_envelope(a,e,start,n);}if(w->structuralHauling){Writer& e=prefix;e.b.clear();e.u(0x46534644);e.u(44);e.u(uint32_t(a.b.size()-start));e.u(uint32_t(w->items.size()));for(const auto& v:w->items){e.u(v.state==13?(v.storedInput?3:0):v.storedInput?12:v.state);e.u(v.worker);e.u(uint32_t(v.destination));}prepend_save_envelope(a,e,start,n);}if(w->destructibleStockpiles){Writer& e=prefix;e.b.clear();e.u(0x46534644);e.u(45);e.u(uint32_t(a.b.size()-start));prepend_save_envelope(a,e,start,n);}if(w->structuralNutrition){Writer& e=prefix;e.b.clear();e.u(0x46534644);e.u(46);e.u(uint32_t(a.b.size()-start));prepend_save_envelope(a,e,start,n);}if(w->structuralNutritionReservations){Writer& e=prefix;e.b.clear();e.u(0x46534644);e.u(47);e.u(uint32_t(a.b.size()-start));prepend_save_envelope(a,e,start,n);}if(w->kitchen>=0){Writer& e=prefix;e.b.clear();e.u(0x46534644);e.u(48);e.u(uint32_t(a.b.size()-start));e.u(uint32_t(w->kitchen));e.u(w->kitchenOrders);e.u(w->kitchenProgress);prepend_save_envelope(a,e,start,n);}if(!w->structuralWorkshops.empty()){Writer& e=prefix;e.b.clear();e.u(0x46534644);e.u(49);e.u(uint32_t(a.b.size()-start));e.u(uint32_t(w->structuralWorkshops.size()));for(auto& ws:w->structuralWorkshops){e.u(uint32_t(ws.first));e.u(ws.second.recipe);e.u(ws.second.orders);e.u(ws.second.progress);}prepend_save_envelope(a,e,start,n);}if(w->extendedCrafting){Writer& e=prefix;e.b.clear();e.u(0x46534644);e.u(50);e.u(uint32_t(a.b.size()-start));prepend_save_envelope(a,e,start,n);}if(w->multiCrafting){Writer& e=prefix;e.b.clear();e.u(0x46534644);e.u(w->quantityCrafting?52:51);e.u(uint32_t(a.b.size()-start));e.u(uint32_t(w->smeltHeld.size()));for(auto h:w->smeltHeld){e.u(h.first);e.u(h.second);}prepend_save_envelope(a,e,start,n);}if(w->industrialPlanning){Writer& e=prefix;e.b.clear();e.u(0x46534644);e.u(53);e.u(uint32_t(a.b.size()-start));for(int t=1;t<=11;++t)e.u(w->industrialTargets[t]);prepend_save_envelope(a,e,start,n);}if(w->industrialReconciliation){Writer& e=prefix;e.b.clear();e.u(0x46534644);e.u(54);e.u(uint32_t(a.b.size()-start));e.u(uint32_t(w->structuralWorkshops.size()));for(auto& v:w->structuralWorkshops){e.u(v.first);e.u(v.second.automatic);e.u(v.second.activeAuto?1:0);}prepend_save_envelope(a,e,start,n);}if(!w->constructionTargets.empty()){Writer& e=prefix;e.b.clear();e.u(0x46534644);e.u(55);e.u(uint32_t(a.b.size()-start));e.u(uint32_t(w->constructionTargets.size()));for(auto v:w->constructionTargets){e.u(v.first);e.u(v.second);}prepend_save_envelope(a,e,start,n);}if(w->dynamicConstructionStaging){Writer& e=prefix;e.b.clear();e.u(0x46534644);e.u(56);e.u(uint32_t(a.b.size()-start));prepend_save_envelope(a,e,start,n);}if(w->resilientLogistics){Writer& e=prefix;e.b.clear();e.u(0x46534644);e.u(57);e.u(uint32_t(a.b.size()-start));prepend_save_envelope(a,e,start,n);}if(w->logisticsAudit){Writer& e=prefix;e.b.clear();e.u(0x46534644);e.u(58);e.u(uint32_t(a.b.size()-start));e.u(uint32_t(w->logistics.size()));for(auto l:w->logistics){e.u(l.uid);e.u(l.worker);e.u(l.start);e.u(l.updated);e.u(l.source);e.u(l.destination);e.u(l.target);e.u(l.phase);e.u(l.reason);}prepend_save_envelope(a,e,start,n);}if(w->surfaceNavigation){Writer& e=prefix;e.b.clear();e.u(0x46534644);e.u(59);e.u(uint32_t(a.b.size()-start));e.u(uint32_t(w->destroyedSurfaces.size()));for(int t:w->destroyedSurfaces)e.u(t);prepend_save_envelope(a,e,start,n);}if(w->surfaceGravity){Writer& e=prefix;e.b.clear();e.u(0x46534644);e.u(60);e.u(uint32_t(a.b.size()-start));prepend_save_envelope(a,e,start,n);}if(w->structuralEnabled&&w->unrestrictedFluid){Writer& e=prefix;e.b.clear();e.u(0x46534644);e.u(61);e.u(uint32_t(a.b.size()-start));prepend_save_envelope(a,e,start,n);}if(w->foundationSupport){Writer& e=prefix;e.b.clear();e.u(0x46534644);e.u(62);e.u(uint32_t(a.b.size()-start));prepend_save_envelope(a,e,start,n);}if(w->graphSupport){Writer& e=prefix;e.b.clear();e.u(0x46534644);e.u(63);e.u(uint32_t(a.b.size()-start));e.u(uint32_t(w->destroyedColumns.size()));for(int v:w->destroyedColumns)e.u(v);prepend_save_envelope(a,e,start,n);}if(w->debrisEnabled){Writer& e=prefix;e.b.clear();e.u(0x46534644);e.u(64);e.u(uint32_t(a.b.size()-start));e.u(uint32_t(w->columnKits.size()));for(auto k:w->columnKits){e.u(k.first);e.u(k.second);}prepend_save_envelope(a,e,start,n);}if(w->surfaceDebris){Writer& e=prefix;e.b.clear();e.u(0x46534644);e.u(65);e.u(uint32_t(a.b.size()-start));e.u(uint32_t(w->surfaceKits.size()));for(auto k:w->surfaceKits){e.u(k.first);e.u(k.second);}prepend_save_envelope(a,e,start,n);}if(w->debrisImpact){Writer& e=prefix;e.b.clear();e.u(0x46534644);e.u(66);e.u(uint32_t(a.b.size()-start));prepend_save_envelope(a,e,start,n);}if(w->floodedDebrisImpact){Writer& e=prefix;e.b.clear();e.u(0x46534644);e.u(67);e.u(uint32_t(a.b.size()-start));prepend_save_envelope(a,e,start,n);}if(w->builtKitProvenance){Writer& e=prefix;e.b.clear();e.u(0x46534644);e.u(68);e.u(uint32_t(a.b.size()-start));e.u(uint32_t(w->builtKits.size()));for(auto k:w->builtKits){e.u(k.first);e.u(k.second.item);e.u(k.second.destroyed?1:0);}prepend_save_envelope(a,e,start,n);}if(w->staircaseSupport){Writer& e=prefix;e.b.clear();e.u(0x46534644);e.u(69);e.u(uint32_t(a.b.size()-start));prepend_save_envelope(a,e,start,n);}if(w->fairConstructionScheduling){Writer& e=prefix;e.b.clear();e.u(0x46534644);e.u(70);e.u(uint32_t(a.b.size()-start));prepend_save_envelope(a,e,start,n);}if(w->componentMaterialScheduling){Writer& e=prefix;e.b.clear();e.u(0x46534644);e.u(71);e.u(uint32_t(a.b.size()-start));prepend_save_envelope(a,e,start,n);}if(w->indexedMaterialScheduling){Writer& e=prefix;e.b.clear();e.u(0x46534644);e.u(72);e.u(uint32_t(a.b.size()-start));prepend_save_envelope(a,e,start,n);}if(w->scalableWorkshopScheduling){Writer& e=prefix;e.b.clear();e.u(0x46534644);e.u(73);e.u(uint32_t(a.b.size()-start));prepend_save_envelope(a,e,start,n);}if(w->componentReadinessScheduling){Writer& e=prefix;e.b.clear();e.u(0x46534644);e.u(74);e.u(uint32_t(a.b.size()-start));prepend_save_envelope(a,e,start,n);}if(w->hydraulicDebrisBurial){Writer& e=prefix;e.b.clear();e.u(0x46534644);e.u(75);e.u(uint32_t(a.b.size()-start));prepend_save_envelope(a,e,start,n);}if(w->extendedHydraulicDisplacement){Writer& e=prefix;e.b.clear();e.u(0x46534644);e.u(76);e.u(uint32_t(a.b.size()-start));prepend_save_envelope(a,e,start,n);}if(w->emergencyAccess){Writer& e=prefix;e.b.clear();e.u(0x46534644);e.u(77);e.u(uint32_t(a.b.size()-start));e.u(w->accessDig.victim);e.u(w->accessDig.worker);e.u(w->accessDig.tile);e.u(w->accessDig.progress);prepend_save_envelope(a,e,start,n);}if(w->corridorAccess){Writer& e=prefix;e.b.clear();e.u(0x46534644);e.u(78);e.u(uint32_t(a.b.size()-start));e.u(uint32_t(w->corridorDigs.size()));for(const auto& r:w->corridorDigs){e.u(r.victim);e.u(r.worker);e.u(r.tile);e.u(r.progress);}prepend_save_envelope(a,e,start,n);}if(w->generalAccess){Writer& e=prefix;e.b.clear();e.u(0x46534644);e.u(79);e.u(uint32_t(a.b.size()-start));e.u(uint32_t(std::count_if(w->generalDigs.begin(),w->generalDigs.end(),[&](const auto& r){return !w->stacked_route(r);})));for(const auto& r:w->generalDigs){if(w->stacked_route(r))continue;e.u(r.victim);e.u(r.worker);e.u(r.progress);e.u(uint32_t(r.path.size()));for(int a:r.path)e.u(uint32_t(a));}prepend_save_envelope(a,e,start,n);}if(w->costAwareAccess){Writer& e=prefix;e.b.clear();e.u(0x46534644);e.u(80);e.u(uint32_t(a.b.size()-start));e.u(w->accessAdmissionCursor);prepend_save_envelope(a,e,start,n);}if(w->persistentAccess){Writer& e=prefix;e.b.clear();e.u(0x46534644);e.u(81);e.u(uint32_t(a.b.size()-start));e.u(uint32_t(w->accessFrontiers.size()));for(const auto& x:w->accessFrontiers){e.u(x.first);e.u(uint32_t(x.second.target));e.u(x.second.popped-unsigned(w->durableAccess&&x.second.pending.empty()));for(auto m:x.second.mask)e.u(m);}prepend_save_envelope(a,e,start,n);}if(w->dynamicAccess){Writer& e=prefix;e.b.clear();e.u(0x46534644);e.u(82);e.u(uint32_t(a.b.size()-start));prepend_save_envelope(a,e,start,n);}if(w->fairAccess){Writer& e=prefix;e.b.clear();e.u(0x46534644);e.u(83);e.u(uint32_t(a.b.size()-start));uint32_t count=0;for(const auto& f:w->accessFrontiers)if(f.second.recheckNode)++count;e.u(count);for(const auto& f:w->accessFrontiers)if(f.second.recheckNode){e.u(f.first);e.u(f.second.recheckNode);e.u(f.second.recheckWorker);}prepend_save_envelope(a,e,start,n);}if(w->durableAccess){Writer& e=prefix;e.b.clear();e.u(0x46534644);e.u(84);e.u(uint32_t(a.b.size()-start));uint32_t count=0;for(const auto& f:w->accessFrontiers)if(f.second.durableWorker||f.second.pending.empty())++count;e.u(count);for(const auto& f:w->accessFrontiers)if(f.second.durableWorker||f.second.pending.empty()){e.u(f.first);e.u(f.second.durableWorker);e.u(f.second.pending.empty()?1u:0u);}prepend_save_envelope(a,e,start,n);}if(w->immediateAccess){Writer& e=prefix;e.b.clear();e.u(0x46534644);e.u(85);e.u(uint32_t(a.b.size()-start));prepend_save_envelope(a,e,start,n);}if(w->managedAccess){Writer& e=prefix;e.b.clear();e.u(0x46534644);e.u(86);e.u(uint32_t(a.b.size()-start));e.u(uint32_t(w->evictedAccess.size()));for(const auto& entry:w->evictedAccess){e.u(entry.first);e.u(uint32_t(entry.second.first));e.u(entry.second.second);}prepend_save_envelope(a,e,start,n);}if(w->cooledAccess){Writer& e=prefix;e.b.clear();e.u(0x46534644);e.u(87);e.u(uint32_t(a.b.size()-start));e.u(uint32_t(w->accessCooldown.size()));for(const auto& entry:w->accessCooldown){e.u(entry.first);e.u(entry.second);}prepend_save_envelope(a,e,start,n);}if(w->adaptiveAccess){Writer& e=prefix;e.b.clear();e.u(0x46534644);e.u(88);e.u(uint32_t(a.b.size()-start));prepend_save_envelope(a,e,start,n);}if(w->reactiveAccess){Writer& e=prefix;e.b.clear();e.u(0x46534644);e.u(89);e.u(uint32_t(a.b.size()-start));prepend_save_envelope(a,e,start,n);}if(w->preciseAccess){Writer& e=prefix;e.b.clear();e.u(0x46534644);e.u(90);e.u(uint32_t(a.b.size()-start));prepend_save_envelope(a,e,start,n);}if(w->verticalAccess){Writer& e=prefix;e.b.clear();e.u(0x46534644);e.u(91);e.u(uint32_t(a.b.size()-start));prepend_save_envelope(a,e,start,n);}if(w->stackedAccess){Writer& e=prefix;e.b.clear();e.u(0x46534644);e.u(w->stairReconstruction?97:w->indexedPrefixAccess?96:w->completePrefixAccess?95:w->extendedApproach?94:w->mixedLevelAccess?93:92);e.u(uint32_t(a.b.size()-start));e.u(uint32_t(std::count_if(w->generalDigs.begin(),w->generalDigs.end(),[&](const auto& r){return w->stacked_route(r);})));for(const auto& r:w->generalDigs){if(!w->stacked_route(r))continue;e.u(r.victim);e.u(r.worker);e.u(r.progress);e.u(uint32_t(r.path.size()));for(int a:r.path)e.u(uint32_t(a));}prepend_save_envelope(a,e,start,n);}if(w->reconstructionPolicy){Writer& e=prefix;e.b.clear();e.u(0x46534644);e.u(w->generalReconstruction?99:98);e.u(uint32_t(a.b.size()-start));e.u(uint32_t(w->suppressedReconstruction.size()));if(w->generalReconstruction)e.u(uint32_t(w->pendingInfrastructureRepair.size()));for(int target:w->suppressedReconstruction)e.u(uint32_t(target));if(w->generalReconstruction)for(auto k:w->pendingInfrastructureRepair){e.u(uint32_t(k.first));e.u(uint32_t(k.second));}prepend_save_envelope(a,e,start,n);}return a.b.size()-start==n?0:-3;}catch(...){return -3;}}
static DFWorld* load_payload(const uint8_t* data,uint32_t len,bool geology,bool unrestricted=false,const std::vector<uint32_t>* buried=nullptr,bool structuralHaulLoad=false){if(!data||len<84||len>160000000)return nullptr;try{
 Reader r{data,len};require(r.u()==0x46534644);auto version=r.u();require(version>=1&&version<=11);DFConfig c{};r.words(c);require(valid_config(c));require(uint64_t(len)>=84+uint64_t(c.width)*c.height*c.levels*28+uint64_t(c.dwarves)*76);
 Reader tail{data+len-4,4};require(tail.u()==checksum(data,len-4));auto w=std::make_unique<DFWorld>(c);if(bridgeLoadPlans){w->bridgePlans=*bridgeLoadPlans;w->automaticBridgeSpans=bridgeLoadAutomatic;w->automaticSalvageAccess=bridgeLoadAccess;w->bottomUpRecovery=bridgeLoadBottom;require(w->bridge_plan_geometry_valid());}w->rng=r.u();r.words(w->s);
 for(int v:{w->s.food,w->s.drink,w->s.stone,w->s.iron_ore,w->s.coal,w->s.iron_bar,w->s.pickaxe,w->s.raw_meat,w->s.meals}) {require(v>=0&&v<=100000000);}require(w->s.pending>=0&&w->s.pending<=10000);
 for(size_t i=0;i<w->tiles.size();++i){auto& t=w->tiles[i];r.words(t);require(t.material>=0&&t.material<=4&&t.hardness>=0&&t.hardness<=1000&&t.water>=0&&t.water<=7&&t.ore>=0&&t.ore<=(version>=7||geology?2:1)&&t.designation>=0&&t.designation<=1&&t.stairs>=0&&t.stairs<=4);if(t.designation){require(w->solid(int(i)));w->designated.insert(int(i));}}
 auto occupiable=[&](int a){return a>=0&&(unrestricted?w->tiles[a].material==0:w->pass(a));};
 for(size_t i=0;i<w->dwarves.size();++i){auto& d=w->dwarves[i];r.words(d);require(d.id==int(i)+1);int at=w->index(d.x,d.y,d.z);require(occupiable(at)||(buried&&at>=0&&w->solid(at)));for(int v:{d.food,d.drink,d.sleep,d.social,d.work,d.health,d.stamina,d.mood,d.stress})require(v>=0&&v<=10000);require(d.mining>=0&&d.mining<=20&&d.activity>=0&&d.activity<=(version>=5?7:version>=4||structuralHaulLoad?6:5));}
 std::set<int> reserved;for(auto& t:w->tasks){auto v=r.u(),p=r.u();require(p<=10000);t.progress=int(p);if(v==UINT32_MAX){require(p==0);t.target=-1;}else{require(v<w->tiles.size()&&w->designated.count(int(v))&&reserved.insert(int(v)).second);t.target=int(v);}}
 auto n=r.u();require(n<=10000);int pending=0;for(uint32_t i=0;i<n;++i){auto a=r.u(),b=r.u(),p=r.u();require(a<=2&&b>=1&&b<=1000&&p<(a==0?100u:a==1?150u:50u)&&(i==0||p==0));pending+=int(b);w->orders.push_back({int(a),int(b),int(p)});}require(pending==w->s.pending);w->rebuild_jobs();w->ensure_connectivity();
 if(version>=2){for(size_t i=0;i<w->routes.size();++i){auto a=r.u(),b=r.u(),p=r.u();if(a==UINT32_MAX){require(b==UINT32_MAX&&p==0);continue;}require(a<w->tiles.size()&&b<w->tiles.size()&&(p<=DFWorld::maxRoutePops||(version>=3&&p==UINT32_MAX))&&(version>=4||w->tasks[i].target>=0));require(w->pass(int(a))&&w->pass(int(b))&&w->connected(int(a),int(b)));if(w->tasks[i].target>=0){auto ns=w->neighbors(w->tasks[i].target);require(std::find(ns.begin(),ns.begin()+4,int(b))!=ns.begin()+4);}auto& route=w->routes[i];if(p==UINT32_MAX){route.start=int(a);route.goal=int(b);route.hierarchical=true;auto count=r.u();require(count>=2&&count<=4096);std::set<int> unique;for(uint32_t j=0;j<count;++j){auto v=r.u();require(v<w->tiles.size()&&w->pass(int(v))&&unique.insert(int(v)).second);if(j){int prev=route.path.back();auto ns=w->neighbors(prev);auto it=std::find(ns.begin(),ns.end(),int(v));require(it!=ns.end()&&w->edge(prev,int(v),int(it-ns.begin())));}route.path.push_back(int(v));}require(route.path.front()==int(a)&&route.path.back()==int(b));}else{w->begin_route(route,int(a),int(b));while(route.pops<p){require(route.path.empty()&&!route.open.empty());w->route_pop(route);}}auto& d=w->dwarves[i];int at=w->index(d.x,d.y,d.z);require(route.path.empty()?at==int(a):std::find(route.path.begin(),route.path.end(),at)!=route.path.end());}}
 if(version>=4){auto count=r.u();require(count>0&&count<=w->tiles.size());for(uint32_t j=0;j<count;++j){auto a=r.u();require(a<w->tiles.size()&&occupiable(int(a))&&w->stockpiles.insert(int(a)).second);}w->freeStockpiles=w->stockpiles;
  auto ni=r.u();require(ni<=DFWorld::maxItems);for(uint32_t j=0;j<ni;++j){auto type=r.u(),tile=r.u(),state=r.u(),worker=r.u(),dest=r.u();require((type==1||type==2||(version>=5&&type==3)||(version>=6&&type==4)||(version>=7&&type>=5&&type<=7)||(version>=8&&type>=8&&type<=9)||(version>=9&&type>=10&&type<=11))&&state<=(version>=9?9u:version>=8?8u:version>=6?7u:version>=5?6u:3u));if(state==4){require(tile==UINT32_MAX&&worker==0&&dest==UINT32_MAX);}else require(tile<w->tiles.size()&&occupiable(int(tile)));
   if(state==0){require(worker==0&&dest==UINT32_MAX);w->looseItems.insert(int(j));}
   if(state==3){require(worker==0&&dest==UINT32_MAX&&w->free_destination_erase(int(tile))==1);}
   if(state==1||state==2){require(worker>=1&&worker<=w->dwarves.size()&&dest<w->tiles.size()&&w->free_destination_erase(int(dest))==1);size_t i=worker-1;auto& d=w->dwarves[i];require(d.health>0&&w->hauling[i]<0&&w->tasks[i].target<0&&w->nutrition[i]<0);w->hauling[i]=int(j);if(state==2)require(int(tile)==w->index(d.x,d.y,d.z));if(w->routes[i].goal>=0)require(w->routes[i].goal==int(state==1?tile:dest));}
   if(state==9){require(version>=9&&type>=9&&type<=11&&worker>=1&&worker<=w->dwarves.size()&&dest==UINT32_MAX);size_t i=worker-1;require(w->dwarves[i].health&&w->nutrition[i]<0&&w->tasks[i].target<0&&w->hauling[i]<0);w->nutrition[i]=int(j);require(w->routes[i].goal<0||w->routes[i].goal==int(tile));}
   w->items.push_back({int(type),tile==UINT32_MAX?-1:int(tile),int(state),int(worker),dest==UINT32_MAX?-1:int(dest)});if(state==0||state==3)w->material_insert(type,int(j));if(state==4)w->retired.insert(int(j));
  }
  if(version>=5){auto count=r.u();require(count<=w->tiles.size());std::set<int> used;
   for(uint32_t j=0;j<count;++j){auto t=r.u(),worker=r.u(),item=r.u(),face=r.u(),progress=r.u(),kind=r.u();auto second=version>=6?r.u():UINT32_MAX;require(kind<=(version>=9?7u:version>=8?5u:version>=7?4u:version>=6?2u:1u));require(t<w->tiles.size()&&occupiable(int(t))&&progress<uint32_t(recipes[kind].ticks)&&worker<=w->dwarves.size());
    DFWorld::Build b{};b.kind=int(kind);if(worker){require(item<w->items.size()&&face<w->tiles.size()&&w->pass(int(face))&&used.insert(int(item)).second);auto ns=w->neighbors(int(t));require(std::find(ns.begin(),ns.begin()+4,int(face))!=ns.begin()+4);auto& v=w->items[item];size_t i=worker-1;auto& d=w->dwarves[i];require(d.health&&w->building[i]<0&&w->hauling[i]<0&&w->nutrition[i]<0&&w->tasks[i].target<0);
     require(v.worker==int(worker)&&v.destination==int(face));
     int active=int(item);if(recipes[kind].second){require(second<w->items.size()&&used.insert(int(second)).second&&accepts(int(kind),0,v.type));auto& u=w->items[second];require(accepts(int(kind),1,u.type)&&u.worker==int(worker)&&u.destination==int(face)&&(u.state==5||u.state==6));require(v.state==5||v.state==6||v.state==7);if(v.state==7){require(v.tile==int(face));active=int(second);}else require(u.state==5&&progress==0);}
     else {require(second==UINT32_MAX&&accepts(int(kind),0,v.type)&&(v.state==5||v.state==6));}
     auto& q=w->items[active];if(q.state==6)require(q.tile==w->index(d.x,d.y,d.z));else require(progress==0);if(progress)require(q.tile==int(face));if(w->routes[i].goal>=0)require(w->routes[i].goal==(q.state==5?q.tile:int(face)));b={int(worker),int(item),int(face),int(progress),int(kind),second==UINT32_MAX?-1:int(second)};w->building[i]=int(t);}
    else {require(item==UINT32_MAX&&face==UINT32_MAX&&progress==0&&second==UINT32_MAX);}
    require(w->builds.emplace(int(t),b).second);
   }auto nw=r.u();require(nw<=w->tiles.size());for(uint32_t j=0;j<nw;++j){auto t=r.u();require(t<w->tiles.size()&&occupiable(int(t))&&!w->stockpiles.count(int(t))&&w->workshops.insert(int(t)).second);}for(auto& e:w->builds)if(e.second.kind!=5)require(bool(w->workshops.count(e.first))==(e.second.kind!=0));
   for(size_t j=0;j<w->items.size();++j)if(w->items[j].state>=5&&w->items[j].state<=7)require(used.count(int(j))==1);
  }
  for(size_t i=0;i<w->routes.size();++i)require(w->routes[i].goal<0||w->tasks[i].target>=0||w->hauling[i]>=0||w->building[i]>=0||w->nutrition[i]>=0);
 }
 if(version>=8){auto nf=r.u();require(nf<=w->tiles.size());std::set<int> planted;for(uint32_t j=0;j<nf;++j){auto t=r.u(),id=r.u(),rem=r.u();require(t<w->tiles.size()&&occupiable(int(t))&&!w->tiles[t].stairs&&(unrestricted||!w->tiles[t].water)&&!w->stockpiles.count(int(t))&&!w->workshops.count(int(t))&&rem<=DFWorld::growthTicks);if(id==UINT32_MAX)require(rem==0);else{require(id<w->items.size()&&planted.insert(int(id)).second&&!w->builds.count(int(t)));auto& v=w->items[id];require(v.state==8&&v.type==8&&v.tile==int(t)&&v.worker==0&&v.destination==-1);}require(w->farms.emplace(int(t),DFWorld::Farm{id==UINT32_MAX?-1:int(id),int(rem)}).second);}for(size_t j=0;j<w->items.size();++j)if(w->items[j].state==8)require(planted.count(int(j))==1);for(auto& e:w->builds)require(bool(w->farms.count(e.first))==(e.second.kind==5));}
 if(version>=9){auto mode=r.u();require(mode<=1);w->physicalNutrition=mode!=0;for(int id:w->nutrition)require(id<0||w->physicalNutrition);}
 if(version>=10){auto n=r.u();require(n<=w->tiles.size());for(uint32_t j=0;j<n;++j){auto t=r.u(),k=r.u();require(t<w->tiles.size()&&k>=5&&k<=7&&w->station(int(t),int(k))&&w->automation.emplace(int(t),int(k)).second);}}
 w->nextUid=uint32_t(w->items.size()+1);
 if(version>=11){w->longHorizon=true;w->nextUid=r.u();w->reused=r.u();w->harvested=r.u();w->foodConsumed=r.u();w->drinkConsumed=r.u();for(auto& v:w->completed)v=r.u();require(w->physicalNutrition&&w->nextUid<=uint32_t(INT32_MAX)+1u&&uint64_t(w->items.size())+w->reused+1==w->nextUid);std::set<uint32_t> ids;for(auto& v:w->items){auto id=r.u();require(id>0&&id<w->nextUid&&ids.insert(id).second);v.uid=int(id);}}
 require(r.at==len-4);return w.release();
 }catch(...){return nullptr;}}
static DFWorld* load_world(const uint8_t* data,uint32_t len,const std::vector<uint32_t>* buried,uint32_t rescueCap=8,const std::set<int>* protectedTiles=nullptr,bool structuralHaulLoad=false,bool destructibleLoad=false,bool nutritionLoad=false,bool reservationLoad=false,bool craftingLoad=false,bool multiLoad=false,bool graphLoad=false,uint32_t workshopLimit=64){
 if(!data||len<84||len>160000000)return nullptr;
 try{Reader r{data,len};require(r.u()==0x46534644);auto version=r.u();
  if(version==87){require(workshopLimit==64&&!graphLoad&&!buried&&!protectedTiles&&!multiLoad&&!craftingLoad&&!nutritionLoad&&!reservationLoad&&!structuralHaulLoad&&!destructibleLoad);auto inner=r.u(),count=r.u();require(count<=1000&&inner>=84&&uint64_t(inner)+20+uint64_t(count)*8==len);Reader tail{data+len-4,4};require(tail.u()==checksum(data,len-4));size_t start=r.at;r.at+=count*8;Reader nested{data+r.at,inner};require(nested.u()==0x46534644&&nested.u()==86);std::unique_ptr<DFWorld> w(df_load(data+r.at,inner));require(w&&w->managedAccess);w->cooledAccess=true;r.at=start;uint32_t last=0;for(unsigned k=0;k<count;++k){auto id=r.u(),tick=r.u();require(id>last);w->accessCooldown.emplace(id,tick);last=id;}require(w->audit_managed_access());return w.release();}
  if(version==86){require(workshopLimit==64&&!graphLoad&&!buried&&!protectedTiles&&!multiLoad&&!craftingLoad&&!nutritionLoad&&!reservationLoad&&!structuralHaulLoad&&!destructibleLoad);auto inner=r.u(),count=r.u();require(count<=1000&&inner>=84&&uint64_t(inner)+20+uint64_t(count)*12==len);Reader tail{data+len-4,4};require(tail.u()==checksum(data,len-4));size_t start=r.at;r.at+=count*12;Reader nested{data+r.at,inner};require(nested.u()==0x46534644&&nested.u()==85);std::unique_ptr<DFWorld> w(df_load(data+r.at,inner));require(w&&w->immediateAccess);w->managedAccess=true;r.at=start;uint32_t last=0;for(unsigned k=0;k<count;++k){auto id=r.u(),target=r.u(),worker=r.u();require(id>last&&target<w->tiles.size());w->evictedAccess.emplace(id,std::make_pair(int(target),worker));last=id;}require(w->audit_managed_access());return w.release();}
  if(version==88){require(workshopLimit==64&&!graphLoad&&!buried&&!protectedTiles&&!multiLoad&&!craftingLoad&&!nutritionLoad&&!reservationLoad&&!structuralHaulLoad&&!destructibleLoad);auto inner=r.u();require(inner>=84&&uint64_t(inner)+16==len);Reader tail{data+len-4,4};require(tail.u()==checksum(data,len-4));Reader nested{data+r.at,inner};require(nested.u()==0x46534644&&nested.u()==87);std::unique_ptr<DFWorld> w(df_load(data+r.at,inner));require(w&&w->cooledAccess);w->adaptiveAccess=true;return w.release();}
  if(version==89){require(workshopLimit==64&&!graphLoad&&!buried&&!protectedTiles&&!multiLoad&&!craftingLoad&&!nutritionLoad&&!reservationLoad&&!structuralHaulLoad&&!destructibleLoad);auto inner=r.u();require(inner>=84&&uint64_t(inner)+16==len);Reader tail{data+len-4,4};require(tail.u()==checksum(data,len-4));Reader nested{data+r.at,inner};require(nested.u()==0x46534644&&nested.u()==88);std::unique_ptr<DFWorld> w(df_load(data+r.at,inner));require(w&&w->adaptiveAccess);w->reactiveAccess=true;return w.release();}
  if(version==90){require(workshopLimit==64&&!graphLoad&&!buried&&!protectedTiles&&!multiLoad&&!craftingLoad&&!nutritionLoad&&!reservationLoad&&!structuralHaulLoad&&!destructibleLoad);auto inner=r.u();require(inner>=84&&uint64_t(inner)+16==len);Reader tail{data+len-4,4};require(tail.u()==checksum(data,len-4));Reader nested{data+r.at,inner};require(nested.u()==0x46534644&&nested.u()==89);std::unique_ptr<DFWorld> w(df_load(data+r.at,inner));require(w&&w->reactiveAccess);w->preciseAccess=true;return w.release();}
  if(version==99){require(workshopLimit==64&&!graphLoad&&!buried&&!protectedTiles&&!multiLoad&&!craftingLoad&&!nutritionLoad&&!reservationLoad&&!structuralHaulLoad&&!destructibleLoad);auto inner=r.u(),count=r.u(),pending=r.u();require(count<=256&&pending<=256&&inner>=84&&uint64_t(inner)+24+uint64_t(count)*4+uint64_t(pending)*8==len);Reader tail{data+len-4,4};require(tail.u()==checksum(data,len-4));size_t start=r.at;r.at+=count*4+pending*8;Reader nested{data+r.at,inner};require(nested.u()==0x46534644&&nested.u()==97);std::unique_ptr<DFWorld> w(df_load(data+r.at,inner));require(w&&w->stairReconstruction);w->reconstructionPolicy=w->generalReconstruction=true;r.at=start;int last=-1;for(unsigned j=0;j<count;++j){auto target=r.u();require(target<w->tiles.size()&&int(target)>last);last=int(target);int stage=w->reconstruction_stage(last);require(stage>=0&&!w->structuralWorkshops.at(stage).orders);w->suppressedReconstruction.insert(last);}last=-1;for(unsigned j=0;j<pending;++j){auto target=r.u(),id=r.u();require(target<w->tiles.size()&&int(target)>last&&id<w->items.size());last=int(target);w->pendingInfrastructureRepair.emplace(last,int(id));}require(w->audit_pending_infrastructure()&&w->audit_logistics());return w.release();}
  if(version==98){require(workshopLimit==64&&!graphLoad&&!buried&&!protectedTiles&&!multiLoad&&!craftingLoad&&!nutritionLoad&&!reservationLoad&&!structuralHaulLoad&&!destructibleLoad);auto inner=r.u(),count=r.u();require(count<=256&&inner>=84&&uint64_t(inner)+20+uint64_t(count)*4==len);Reader tail{data+len-4,4};require(tail.u()==checksum(data,len-4));size_t start=r.at;r.at+=count*4;Reader nested{data+r.at,inner};require(nested.u()==0x46534644&&nested.u()==97);std::unique_ptr<DFWorld> w(df_load(data+r.at,inner));require(w&&w->stairReconstruction);w->reconstructionPolicy=true;r.at=start;int last=-1;for(unsigned j=0;j<count;++j){auto target=r.u();require(target<w->tiles.size()&&int(target)>last);last=int(target);int stage=w->reconstruction_stage(last);require(stage>=0&&!w->structuralWorkshops.at(stage).orders);w->suppressedReconstruction.insert(last);}return w.release();}
  if(version==92||version==93||version==94||version==95||version==96||version==97){require(workshopLimit==64&&!graphLoad&&!buried&&!protectedTiles&&!multiLoad&&!craftingLoad&&!nutritionLoad&&!reservationLoad&&!structuralHaulLoad&&!destructibleLoad);auto inner=r.u(),count=r.u();require(count<=DFWorld::corridorLimit&&inner>=84);std::vector<DFWorld::GeneralDig> digs;uint32_t last=0;for(unsigned k=0;k<count;++k){DFWorld::GeneralDig d{r.u(),r.u(),r.u(),{}};auto n=r.u();require(d.victim>last&&n&&n<=DFWorld::generalSteps);last=d.victim;for(unsigned j=0;j<n;++j){auto a=r.u();require(a<=INT_MAX);d.path.push_back(int(a));}digs.push_back(std::move(d));}require(uint64_t(r.at)+inner+4==len);Reader tail{data+len-4,4};require(tail.u()==checksum(data,len-4));Reader nested{data+r.at,inner};require(nested.u()==0x46534644&&nested.u()==91);std::unique_ptr<DFWorld> w(df_load(data+r.at,inner));require(w&&w->verticalAccess);w->stackedAccess=true;w->mixedLevelAccess=version>=93;w->extendedApproach=version>=94;w->completePrefixAccess=version>=95;w->indexedPrefixAccess=version>=96;w->stairReconstruction=version==97;for(auto& d:digs){require(d.victim<=w->dwarves.size()&&d.worker&&d.worker<=w->dwarves.size()&&w->stacked_route(d)&&w->general_route_safe(d));w->generalDigs.push_back(std::move(d));}std::sort(w->generalDigs.begin(),w->generalDigs.end(),[](const auto& a,const auto& b){return a.victim<b.victim;});require(w->audit_general_access());return w.release();}
  if(version==91){require(workshopLimit==64&&!graphLoad&&!buried&&!protectedTiles&&!multiLoad&&!craftingLoad&&!nutritionLoad&&!reservationLoad&&!structuralHaulLoad&&!destructibleLoad);auto inner=r.u();require(inner>=84&&uint64_t(inner)+16==len);Reader tail{data+len-4,4};require(tail.u()==checksum(data,len-4));Reader nested{data+r.at,inner};require(nested.u()==0x46534644&&nested.u()==90);std::unique_ptr<DFWorld> w(df_load(data+r.at,inner));require(w&&w->preciseAccess);w->verticalAccess=true;return w.release();}
  if(version==85){require(workshopLimit==64&&!graphLoad&&!buried&&!protectedTiles&&!multiLoad&&!craftingLoad&&!nutritionLoad&&!reservationLoad&&!structuralHaulLoad&&!destructibleLoad);auto inner=r.u();require(inner>=84&&uint64_t(inner)+16==len);Reader tail{data+len-4,4};require(tail.u()==checksum(data,len-4));Reader nested{data+r.at,inner};require(nested.u()==0x46534644&&nested.u()==84);std::unique_ptr<DFWorld> w(df_load(data+r.at,inner));require(w&&w->durableAccess);w->immediateAccess=true;return w.release();}
  if(version==84){require(workshopLimit==64&&!graphLoad&&!buried&&!protectedTiles&&!multiLoad&&!craftingLoad&&!nutritionLoad&&!reservationLoad&&!structuralHaulLoad&&!destructibleLoad);auto inner=r.u(),count=r.u();require(count<=1000&&inner>=84&&uint64_t(inner)+20+uint64_t(count)*12==len);Reader tail{data+len-4,4};require(tail.u()==checksum(data,len-4));size_t start=r.at;r.at+=count*12;Reader nested{data+r.at,inner};require(nested.u()==0x46534644&&nested.u()==83);std::unique_ptr<DFWorld> w(df_load(data+r.at,inner));require(w&&w->fairAccess&&count<=w->accessFrontiers.size());w->durableAccess=true;r.at=start;uint32_t last=0;for(unsigned k=0;k<count;++k){auto id=r.u(),worker=r.u(),exhausted=r.u();require(id>last&&(worker||exhausted)&&exhausted<=1&&w->accessFrontiers.count(id));auto& f=w->accessFrontiers.at(id);f.durableWorker=worker;if(exhausted){require(!f.pending.empty());w->access_frontier_pop(f);require(f.pending.empty());w->compact_exhausted_access(f);}last=id;}require(w->audit_access_frontiers());return w.release();}
  if(version==83){require(workshopLimit==64&&!graphLoad&&!buried&&!protectedTiles&&!multiLoad&&!craftingLoad&&!nutritionLoad&&!reservationLoad&&!structuralHaulLoad&&!destructibleLoad);auto inner=r.u(),count=r.u();require(count<=1000&&inner>=84&&uint64_t(inner)+20+uint64_t(count)*12==len);Reader tail{data+len-4,4};require(tail.u()==checksum(data,len-4));size_t start=r.at;r.at+=count*12;Reader nested{data+r.at,inner};require(nested.u()==0x46534644&&nested.u()==82);std::unique_ptr<DFWorld> w(df_load(data+r.at,inner));require(w&&w->dynamicAccess&&count<=w->accessFrontiers.size());w->fairAccess=true;r.at=start;uint32_t last=0;for(unsigned k=0;k<count;++k){auto id=r.u(),node=r.u(),worker=r.u();require(id>last&&node&&worker&&w->accessFrontiers.count(id));auto& f=w->accessFrontiers.at(id);f.recheckNode=node;f.recheckWorker=worker;last=id;}require(w->audit_access_frontiers());return w.release();}
  if(version==82){require(workshopLimit==64&&!graphLoad&&!buried&&!protectedTiles&&!multiLoad&&!craftingLoad&&!nutritionLoad&&!reservationLoad&&!structuralHaulLoad&&!destructibleLoad);auto inner=r.u();require(inner>=84&&uint64_t(inner)+16==len);Reader tail{data+len-4,4};require(tail.u()==checksum(data,len-4));Reader nested{data+r.at,inner};require(nested.u()==0x46534644&&nested.u()==81);std::unique_ptr<DFWorld> w(df_load(data+r.at,inner));require(w&&w->persistentAccess);w->dynamicAccess=true;require(w->audit_access_frontiers());return w.release();}
  if(version==81){require(workshopLimit==64&&!graphLoad&&!buried&&!protectedTiles&&!multiLoad&&!craftingLoad&&!nutritionLoad&&!reservationLoad&&!structuralHaulLoad&&!destructibleLoad);auto inner=r.u(),count=r.u();require(count<=1000&&inner>=84&&uint64_t(inner)+20+uint64_t(count)*(12+4*DFWorld::accessMaskWords)==len);Reader tail{data+len-4,4};require(tail.u()==checksum(data,len-4));size_t start=r.at;r.at+=count*(12+4*DFWorld::accessMaskWords);Reader nested{data+r.at,inner};require(nested.u()==0x46534644&&nested.u()==80);std::unique_ptr<DFWorld> w(df_load(data+r.at,inner));require(w&&w->costAwareAccess&&count<=w->dwarves.size());w->persistentAccess=true;r.at=start;uint32_t last=0;for(unsigned k=0;k<count;++k){auto id=r.u(),target=r.u(),pops=r.u();require(id>last&&id<=w->dwarves.size()&&target<w->tiles.size()&&pops&&pops<=DFWorld::accessMaxNodes);std::array<uint32_t,DFWorld::accessMaskWords> mask{};for(auto& m:mask)m=r.u();DFWorld::AccessFrontier f;w->access_frontier_init(f,int(target),mask);require(w->access_mask_valid(f));for(unsigned j=0;j<pops;++j){require(!f.pending.empty());w->access_frontier_pop(f);}require(!f.pending.empty());w->accessFrontiers.emplace(id,std::move(f));last=id;}require(w->audit_access_frontiers());return w.release();}
  if(version==80){require(workshopLimit==64&&!graphLoad&&!buried&&!protectedTiles&&!multiLoad&&!craftingLoad&&!nutritionLoad&&!reservationLoad&&!structuralHaulLoad&&!destructibleLoad);auto inner=r.u(),cursor=r.u();require(inner>=84&&uint64_t(inner)+20==len);Reader tail{data+len-4,4};require(tail.u()==checksum(data,len-4));Reader nested{data+r.at,inner};require(nested.u()==0x46534644&&nested.u()==79);std::unique_ptr<DFWorld> w(df_load(data+r.at,inner));require(w&&w->generalAccess&&cursor<=w->dwarves.size());w->costAwareAccess=true;w->accessAdmissionCursor=cursor;require(w->audit_general_access());return w.release();}
  if(version==79){require(workshopLimit==64&&!graphLoad&&!buried&&!protectedTiles&&!multiLoad&&!craftingLoad&&!nutritionLoad&&!reservationLoad&&!structuralHaulLoad&&!destructibleLoad);auto inner=r.u(),count=r.u();require(count<=DFWorld::corridorLimit&&inner>=84);std::vector<DFWorld::GeneralDig> digs;for(unsigned k=0;k<count;++k){DFWorld::GeneralDig d{r.u(),r.u(),r.u(),{}};auto n=r.u();require(n&&n<=DFWorld::generalSteps);for(unsigned j=0;j<n;++j){auto a=r.u();require(a<=INT_MAX);d.path.push_back(int(a));}digs.push_back(std::move(d));}require(uint64_t(r.at)+inner+4==len);Reader tail{data+len-4,4};require(tail.u()==checksum(data,len-4));Reader nested{data+r.at,inner};require(nested.u()==0x46534644&&nested.u()==78);std::unique_ptr<DFWorld> w(df_load(data+r.at,inner));require(w&&w->corridorAccess&&w->corridorDigs.empty());w->generalAccess=true;w->generalDigs=std::move(digs);require(w->audit_corridor_access());return w.release();}
  if(version==78){require(workshopLimit==64&&!graphLoad&&!buried&&!protectedTiles&&!multiLoad&&!craftingLoad&&!nutritionLoad&&!reservationLoad&&!structuralHaulLoad&&!destructibleLoad);auto inner=r.u(),count=r.u();require(count<=DFWorld::corridorLimit&&inner>=84&&uint64_t(inner)+20+16*count==len);std::vector<DFWorld::AccessDig> digs;for(unsigned k=0;k<count;++k)digs.push_back({r.u(),r.u(),r.u(),r.u()});Reader tail{data+len-4,4};require(tail.u()==checksum(data,len-4));Reader nested{data+r.at,inner};require(nested.u()==0x46534644&&nested.u()==77);std::unique_ptr<DFWorld> w(df_load(data+r.at,inner));require(w&&w->emergencyAccess&&!w->accessDig.victim);w->corridorAccess=true;w->corridorDigs.reserve(DFWorld::corridorLimit);uint32_t last=0;for(auto d:digs){std::array<int,DFWorld::corridorWalls> walls{};auto n=w->corridor_geometry(d,walls);require(d.victim>last&&n&&!w->corridor_conflict(d,walls,n));w->corridorDigs.push_back(d);last=d.victim;}require(w->audit_corridor_access());return w.release();}
 if(version==77){require(workshopLimit==64&&!graphLoad&&!buried&&!protectedTiles&&!multiLoad&&!craftingLoad&&!nutritionLoad&&!reservationLoad&&!structuralHaulLoad&&!destructibleLoad);auto inner=r.u();DFWorld::AccessDig dig{r.u(),r.u(),r.u(),r.u()};require(inner>=84&&uint64_t(inner)+32==len);Reader tail{data+len-4,4};require(tail.u()==checksum(data,len-4));Reader nested{data+r.at,inner};require(nested.u()==0x46534644&&nested.u()==76);std::unique_ptr<DFWorld> w(df_load(data+r.at,inner));require(w&&w->extendedHydraulicDisplacement&&w->adaptiveRescue&&w->builtKitProvenance&&w->staircaseSupport);require((!dig.victim&&!dig.worker&&!dig.tile&&!dig.progress)||(dig.victim&&dig.worker&&dig.victim!=dig.worker&&dig.victim<=w->dwarves.size()&&dig.worker<=w->dwarves.size()&&dig.tile<w->tiles.size()&&dig.progress>=1&&dig.progress<10));require(!dig.victim||w->access_record_valid(dig));w->emergencyAccess=true;w->accessDig=dig;return w.release();}
  if(version==76){require(workshopLimit==64&&!graphLoad&&!buried&&!protectedTiles&&!multiLoad&&!craftingLoad&&!nutritionLoad&&!reservationLoad&&!structuralHaulLoad&&!destructibleLoad);auto inner=r.u();require(inner>=84&&uint64_t(inner)+16==len);Reader tail{data+len-4,4};require(tail.u()==checksum(data,len-4));Reader nested{data+r.at,inner};require(nested.u()==0x46534644);auto v=nested.u();require(v==75);std::unique_ptr<DFWorld> w(df_load(data+r.at,inner));require(w&&w->hydraulicDebrisBurial&&!w->thermalEnabled);w->extendedHydraulicDisplacement=true;return w.release();}
  if(version==75){require(workshopLimit==64&&!graphLoad&&!buried&&!protectedTiles&&!multiLoad&&!craftingLoad&&!nutritionLoad&&!reservationLoad&&!structuralHaulLoad&&!destructibleLoad);auto inner=r.u();require(inner>=84&&uint64_t(inner)+16==len);Reader tail{data+len-4,4};require(tail.u()==checksum(data,len-4));Reader nested{data+r.at,inner};require(nested.u()==0x46534644);auto v=nested.u();require(v>=67&&v<=74);std::unique_ptr<DFWorld> w(df_load(data+r.at,inner));require(w&&w->floodedDebrisImpact&&!w->thermalEnabled);w->hydraulicDebrisBurial=true;return w.release();}
  if(version==74){require(workshopLimit==64&&!graphLoad&&!buried&&!protectedTiles&&!multiLoad&&!craftingLoad&&!nutritionLoad&&!reservationLoad&&!structuralHaulLoad&&!destructibleLoad);auto inner=r.u();require(inner>=84&&uint64_t(inner)+16==len);Reader tail{data+len-4,4};require(tail.u()==checksum(data,len-4));Reader nested{data+r.at,inner};require(nested.u()==0x46534644&&nested.u()==73);std::unique_ptr<DFWorld> w(load_world(data+r.at,inner,nullptr));require(w&&w->scalableWorkshopScheduling&&w->structuralNutritionReservations);w->componentReadinessScheduling=true;return w.release();}
  if(version==73){require(workshopLimit==64&&!graphLoad&&!buried&&!protectedTiles&&!multiLoad&&!craftingLoad&&!nutritionLoad&&!reservationLoad&&!structuralHaulLoad&&!destructibleLoad);auto inner=r.u();require(inner>=84&&uint64_t(inner)+16==len);Reader tail{data+len-4,4};require(tail.u()==checksum(data,len-4));Reader nested{data+r.at,inner};require(nested.u()==0x46534644&&nested.u()==72);std::unique_ptr<DFWorld> w(load_world(data+r.at,inner,nullptr,8,nullptr,false,false,false,false,false,false,false,256));require(w&&w->indexedMaterialScheduling);w->scalableWorkshopScheduling=true;return w.release();}
  if(version==72){require(!graphLoad&&!buried&&!protectedTiles&&!multiLoad&&!craftingLoad&&!nutritionLoad&&!reservationLoad&&!structuralHaulLoad&&!destructibleLoad);auto inner=r.u();require(inner>=84&&uint64_t(inner)+16==len);Reader tail{data+len-4,4};require(tail.u()==checksum(data,len-4));Reader nested{data+r.at,inner};require(nested.u()==0x46534644&&nested.u()==71);std::unique_ptr<DFWorld> w(load_world(data+r.at,inner,nullptr,8,nullptr,false,false,false,false,false,false,false,workshopLimit));require(w&&w->componentMaterialScheduling);w->indexedMaterialScheduling=true;return w.release();}
  if(version==71){require(!graphLoad&&!buried&&!protectedTiles&&!multiLoad&&!craftingLoad&&!nutritionLoad&&!reservationLoad&&!structuralHaulLoad&&!destructibleLoad);auto inner=r.u();require(inner>=84&&uint64_t(inner)+16==len);Reader tail{data+len-4,4};require(tail.u()==checksum(data,len-4));Reader nested{data+r.at,inner};require(nested.u()==0x46534644&&nested.u()==70);std::unique_ptr<DFWorld> w(load_world(data+r.at,inner,nullptr,8,nullptr,false,false,false,false,false,false,false,workshopLimit));require(w&&w->fairConstructionScheduling);w->componentMaterialScheduling=true;return w.release();}
  if(version==70){require(!graphLoad&&!buried&&!protectedTiles&&!multiLoad&&!craftingLoad&&!nutritionLoad&&!reservationLoad&&!structuralHaulLoad&&!destructibleLoad);auto inner=r.u();require(inner>=84&&uint64_t(inner)+16==len);Reader tail{data+len-4,4};require(tail.u()==checksum(data,len-4));Reader nested{data+r.at,inner};require(nested.u()==0x46534644&&nested.u()==69);std::unique_ptr<DFWorld> w(load_world(data+r.at,inner,nullptr,8,nullptr,false,false,false,false,false,false,false,workshopLimit));require(w&&w->staircaseSupport);w->fairConstructionScheduling=true;return w.release();}
  if(version==69){require(!graphLoad&&!buried&&!protectedTiles&&!multiLoad&&!craftingLoad&&!nutritionLoad&&!reservationLoad&&!structuralHaulLoad&&!destructibleLoad);auto inner=r.u();require(inner>=84&&uint64_t(inner)+16==len);Reader tail{data+len-4,4};require(tail.u()==checksum(data,len-4));Reader nested{data+r.at,inner};require(nested.u()==0x46534644&&nested.u()==68);std::unique_ptr<DFWorld> w(load_world(data+r.at,inner,nullptr,8,nullptr,false,false,false,false,false,false,false,workshopLimit));require(w&&w->builtKitProvenance);w->groundCache.clear();w->groundDependents.clear();w->staircaseSupport=true;for(auto k:w->builtKits)if(!k.second.destroyed&&w->completed_built_recipe(k.first)>=8)require(w->staircase_supported(k.first));return w.release();}
  if(version==68){require(!graphLoad&&!buried&&!protectedTiles&&!multiLoad&&!craftingLoad&&!nutritionLoad&&!reservationLoad&&!structuralHaulLoad&&!destructibleLoad);auto inner=r.u(),count=r.u();require(count<=workshopLimit&&inner>=84&&uint64_t(inner)+20+12ull*count==len);std::map<int,DFWorld::BuiltKit> records;for(uint32_t i=0;i<count;++i){auto a=r.u(),id=r.u(),destroyed=r.u();require(a<4194304&&id<DFWorld::maxItems&&destroyed<=1&&records.emplace(int(a),DFWorld::BuiltKit{int(id),destroyed!=0}).second);}Reader tail{data+len-4,4};require(tail.u()==checksum(data,len-4));Reader nested{data+r.at,inner};require(nested.u()==0x46534644);auto nv=nested.u();require(nv>=65&&nv<=67);std::unique_ptr<DFWorld> w(load_world(data+r.at,inner,nullptr,8,nullptr,false,false,false,false,false,false,false,workshopLimit));require(w&&w->surfaceDebris);w->builtKits=std::move(records);w->builtKitProvenance=true;require(w->audit_built_kits());return w.release();}
  if(version==67){require(!graphLoad&&!buried&&!protectedTiles&&!multiLoad&&!craftingLoad&&!nutritionLoad&&!reservationLoad&&!structuralHaulLoad&&!destructibleLoad);auto inner=r.u();require(inner>=84&&uint64_t(inner)+16==len);Reader tail{data+len-4,4};require(tail.u()==checksum(data,len-4));Reader nested{data+r.at,inner};require(nested.u()==0x46534644&&nested.u()==66);std::unique_ptr<DFWorld> w(load_world(data+r.at,inner,nullptr,8,nullptr,false,false,false,false,false,false,false,workshopLimit));require(w&&w->debrisImpact&&w->unrestrictedFluid);w->floodedDebrisImpact=true;return w.release();}
  if(version==66){require(!graphLoad&&!buried&&!protectedTiles&&!multiLoad&&!craftingLoad&&!nutritionLoad&&!reservationLoad&&!structuralHaulLoad&&!destructibleLoad);auto inner=r.u();require(inner>=84&&uint64_t(inner)+16==len);Reader tail{data+len-4,4};require(tail.u()==checksum(data,len-4));Reader nested{data+r.at,inner};require(nested.u()==0x46534644&&nested.u()==65);std::unique_ptr<DFWorld> w(load_world(data+r.at,inner,nullptr,8,nullptr,false,false,false,false,false,false,false,workshopLimit));require(w&&w->surfaceDebris&&w->burialSurvival&&w->rescuePathfinding);w->debrisImpact=true;return w.release();}
  if(version==65){require(!graphLoad&&!buried&&!protectedTiles&&!multiLoad&&!craftingLoad&&!nutritionLoad&&!reservationLoad&&!structuralHaulLoad&&!destructibleLoad);auto inner=r.u(),count=r.u();require(count<=workshopLimit&&inner>=84&&uint64_t(inner)+20+8ull*count==len);std::map<int,int> kits;for(uint32_t i=0;i<count;++i){auto a=r.u(),id=r.u();require(a<4194304&&id<DFWorld::maxItems&&kits.emplace(int(a),int(id)).second);}Reader tail{data+len-4,4};require(tail.u()==checksum(data,len-4));Reader nested{data+r.at,inner};require(nested.u()==0x46534644&&nested.u()==64);std::unique_ptr<DFWorld> w(load_world(data+r.at,inner,nullptr,8,nullptr,false,false,false,false,false,false,false,workshopLimit));require(w&&w->debrisEnabled);w->surfaceKits=std::move(kits);w->surfaceDebris=true;require(w->audit_column_kits());return w.release();}
  if(version==64){require(!graphLoad&&!buried&&!protectedTiles&&!multiLoad&&!craftingLoad&&!nutritionLoad&&!reservationLoad&&!structuralHaulLoad&&!destructibleLoad);auto inner=r.u(),count=r.u();require(count<=workshopLimit&&inner>=84&&uint64_t(inner)+20+8ull*count==len);std::map<int,int> kits;for(uint32_t i=0;i<count;++i){auto a=r.u(),id=r.u();require(a<4194304&&id<DFWorld::maxItems&&kits.emplace(int(a),int(id)).second);}Reader tail{data+len-4,4};require(tail.u()==checksum(data,len-4));Reader nested{data+r.at,inner};require(nested.u()==0x46534644&&nested.u()==63);std::unique_ptr<DFWorld> w(load_world(data+r.at,inner,nullptr,8,nullptr,false,false,false,false,false,false,false,workshopLimit));require(w&&w->graphSupport);std::set<int> active;for(auto k:kits){require(k.first<int(w->tiles.size())&&w->completed_column(k.first)&&k.second<int(w->items.size())&&w->items[k.second].type==4);if(!w->destroyedColumns.count(k.first))require(w->items[k.second].state==4&&active.insert(k.second).second);}for(auto e:w->constructionTargets)if(w->completed_column(e.second))require(kits.count(e.second));w->columnKits=std::move(kits);w->debrisEnabled=true;require(w->audit_column_kits());return w.release();}
  if(version==63){require(!graphLoad&&!buried&&!protectedTiles&&!multiLoad&&!craftingLoad&&!nutritionLoad&&!reservationLoad&&!structuralHaulLoad&&!destructibleLoad);auto inner=r.u(),count=r.u();require(count<=workshopLimit&&inner>=84&&uint64_t(inner)+20+4ull*count==len);std::set<int> dead;for(uint32_t i=0;i<count;++i){auto a=r.u();require(a<4194304&&dead.insert(int(a)).second);}Reader tail{data+len-4,4};require(tail.u()==checksum(data,len-4));Reader nested{data+r.at,inner};require(nested.u()==0x46534644&&nested.u()==62);std::unique_ptr<DFWorld> w(load_world(data+r.at,inner,nullptr,8,nullptr,false,false,false,false,false,false,true,workshopLimit));require(w&&w->foundationSupport);w->graphSupport=true;w->destroyedColumns=std::move(dead);for(int a:w->destroyedColumns)require(a<int(w->tiles.size())&&w->completed_column(a));for(auto e:w->constructionTargets){int a=e.second,recipe=w->constructed_surface(a);require(!recipe||w->destroyedSurfaces.count(a)||((w->fluidEnabled?!w->solid(a):w->pass(a))&&w->infrastructure_supported(a,recipe)));require(!w->completed_column(a)||w->destroyedColumns.count(a)||w->graph_grounded(a));}w->local.clear();w->connectivityDirty=true;return w.release();}
  if(version==62){require(!buried&&!protectedTiles&&!multiLoad&&!craftingLoad&&!nutritionLoad&&!reservationLoad&&!structuralHaulLoad&&!destructibleLoad);auto inner=r.u();require(inner>=84&&uint64_t(inner)+16==len);Reader tail{data+len-4,4};require(tail.u()==checksum(data,len-4));Reader nested{data+r.at,inner};require(nested.u()==0x46534644);auto nv=nested.u();require(nv==60||nv==61);std::unique_ptr<DFWorld> w(load_world(data+r.at,inner,nullptr,8,nullptr,false,false,false,false,false,false,graphLoad,workshopLimit));require(w&&w->surfaceGravity);w->foundationSupport=true;if(!graphLoad)for(auto e:w->constructionTargets){int a=e.second,recipe=w->constructed_surface(a);require(!recipe||w->destroyedSurfaces.count(a)||w->infrastructure_supported(a,recipe));}w->local.clear();w->connectivityDirty=true;return w.release();}
  if(version==61){require(!buried&&!protectedTiles&&!structuralHaulLoad);auto inner=r.u();require(inner>=84&&uint64_t(inner)+16==len);Reader tail{data+len-4,4};require(tail.u()==checksum(data,len-4));Reader nested{data+r.at,inner};require(nested.u()==0x46534644&&nested.u()==60);std::unique_ptr<DFWorld> w(load_world(data+r.at,inner,nullptr,8,nullptr,false,false,false,false,false,false,graphLoad,workshopLimit));require(w&&w->surfaceGravity&&w->populatedStructural&&w->unrestrictedFluid&&!w->thermalEnabled&&w->hydraulic.empty());return w.release();}
  if(version==60){require(!buried&&!protectedTiles&&!multiLoad&&!craftingLoad&&!nutritionLoad&&!reservationLoad&&!structuralHaulLoad&&!destructibleLoad);auto inner=r.u();require(inner>=84&&uint64_t(inner)+16==len);Reader tail{data+len-4,4};require(tail.u()==checksum(data,len-4));Reader nested{data+r.at,inner};require(nested.u()==0x46534644&&nested.u()==59);std::unique_ptr<DFWorld> w(load_world(data+r.at,inner,nullptr,8,nullptr,false,false,false,false,false,false,graphLoad,workshopLimit));require(w&&w->surfaceNavigation);w->surfaceGravity=true;return w.release();}
  if(version==59){require(!buried&&!protectedTiles&&!multiLoad&&!craftingLoad&&!nutritionLoad&&!reservationLoad&&!structuralHaulLoad&&!destructibleLoad);auto inner=r.u(),count=r.u();require(count<=workshopLimit&&inner>=84&&uint64_t(inner)+20+4ull*count==len);std::set<int> destroyed;for(uint32_t i=0;i<count;++i){auto a=r.u();require(a<4194304&&destroyed.insert(int(a)).second);}Reader tail{data+len-4,4};require(tail.u()==checksum(data,len-4));Reader nested{data+r.at,inner};require(nested.u()==0x46534644&&nested.u()==58);std::unique_ptr<DFWorld> w(load_world(data+r.at,inner,nullptr,8,nullptr,false,false,false,false,false,false,false,workshopLimit));require(w&&w->logisticsAudit);for(int a:destroyed)require(a<int(w->tiles.size())&&w->constructed_surface(a));w->surfaceNavigation=true;w->destroyedSurfaces=std::move(destroyed);if(!graphLoad)for(auto e:w->constructionTargets){int a=e.second,recipe=w->constructed_surface(a);require(!recipe||w->destroyedSurfaces.count(a)||((w->fluidEnabled?!w->solid(a):w->pass(a))&&w->infrastructure_supported(a,recipe)));}w->local.clear();w->connectivityDirty=true;return w.release();}
  if(version==58){require(!buried&&!protectedTiles&&!multiLoad&&!craftingLoad&&!nutritionLoad&&!reservationLoad&&!structuralHaulLoad&&!destructibleLoad);auto inner=r.u(),count=r.u();require(count<=1000&&inner>=84&&uint64_t(inner)+20+36ull*count==len);std::vector<DFWorld::LogisticsRecord> records;for(uint32_t i=0;i<count;++i){DFWorld::LogisticsRecord l;l.uid=r.u();l.worker=r.u();l.start=r.u();l.updated=r.u();l.source=int32_t(r.u());l.destination=int32_t(r.u());l.target=int32_t(r.u());l.phase=r.u();l.reason=r.u();records.push_back(l);}Reader tail{data+len-4,4};require(tail.u()==checksum(data,len-4));Reader nested{data+r.at,inner};require(nested.u()==0x46534644&&nested.u()==57);std::unique_ptr<DFWorld> w(load_world(data+r.at,inner,nullptr,8,nullptr,false,false,false,false,false,false,false,workshopLimit));require(w&&w->resilientLogistics&&w->dwarves.size()==count);w->logistics=std::move(records);w->logisticsAudit=true;require(w->audit_logistics());return w.release();}
  if(version==57){require(!buried&&!protectedTiles&&!multiLoad&&!craftingLoad&&!nutritionLoad&&!reservationLoad&&!structuralHaulLoad&&!destructibleLoad);auto inner=r.u();require(inner>=84&&uint64_t(inner)+16==len);Reader tail{data+len-4,4};require(tail.u()==checksum(data,len-4));Reader nested{data+r.at,inner};require(nested.u()==0x46534644&&nested.u()==56);std::unique_ptr<DFWorld> w(load_world(data+r.at,inner,nullptr,8,nullptr,false,false,false,false,false,false,false,workshopLimit));require(w&&w->dynamicConstructionStaging&&!w->resilientLogistics);w->resilientLogistics=true;return w.release();}
  if(version==56){require(!buried&&!protectedTiles&&!multiLoad&&!craftingLoad&&!nutritionLoad&&!reservationLoad&&!structuralHaulLoad&&!destructibleLoad);auto inner=r.u();require(inner>=84&&uint64_t(inner)+16==len);Reader tail{data+len-4,4};require(tail.u()==checksum(data,len-4));Reader nested{data+r.at,inner};require(nested.u()==0x46534644);auto nv=nested.u();require(nv>=46&&nv<=55);std::unique_ptr<DFWorld> w(load_world(data+r.at,inner,nullptr,8,nullptr,false,false,false,false,false,false,false,workshopLimit));require(w&&w->structuralNutrition&&w->destructibleStockpiles&&!w->dynamicConstructionStaging);w->dynamicConstructionStaging=true;return w.release();}
  if(version==55){require(!buried&&!protectedTiles&&!multiLoad&&!craftingLoad&&!nutritionLoad&&!reservationLoad&&!structuralHaulLoad&&!destructibleLoad);auto inner=r.u(),count=r.u();require(count>0&&count<=workshopLimit&&inner>=84&&uint64_t(inner)+20+8ull*count==len);std::map<int,int> records;for(uint32_t j=0;j<count;++j){auto a=r.u(),b=r.u();require(a<4194304&&b<4194304&&records.emplace(int(a),int(b)).second);}Reader tail{data+len-4,4};require(tail.u()==checksum(data,len-4));Reader nested{data+r.at,inner};require(nested.u()==0x46534644);auto nv=nested.u();require(nv>=50&&nv<=54);std::unique_ptr<DFWorld> w(load_world(data+r.at,inner,nullptr,8,nullptr,false,false,false,false,false,false,false,workshopLimit));require(w&&w->constructionTargets.empty());for(auto e:records){require(e.first<int(w->tiles.size())&&e.second<int(w->tiles.size())&&w->structuralWorkshops.count(e.first)&&DFWorld::is_construction(w->structuralWorkshops.at(e.first).recipe)&&(!w->structuralStockpiles.count(e.second)||(w->bridge_span(e.second).first>=0&&w->structuralWorkshops.at(e.first).recipe==13&&records.count(e.second)&&w->structuralWorkshops.count(e.second)&&w->structuralWorkshops.at(e.second).recipe==13&&w->bridge_stage(records.at(e.second),e.second))));auto a=w->pos(e.first),b=w->pos(e.second);require((a[2]==b[2]&&std::abs(a[0]-b[0])+std::abs(a[1]-b[1])==1)||w->salvage_ledge_geometry(e.second,e.first,w->structuralWorkshops.at(e.first).recipe));}w->constructionTargets=std::move(records);return w.release();}
  if(version==54){require(!buried&&!protectedTiles&&!multiLoad&&!craftingLoad&&!nutritionLoad&&!reservationLoad&&!structuralHaulLoad&&!destructibleLoad);auto inner=r.u(),count=r.u();require(count<=workshopLimit&&inner>=84&&uint64_t(inner)+20+12ull*count==len);std::map<int,std::pair<uint32_t,uint32_t>> records;for(uint32_t j=0;j<count;++j){auto tile=r.u(),automatic=r.u(),active=r.u();require(tile<4194304&&automatic<=10000&&active<=1&&active<=automatic&&records.emplace(int(tile),std::make_pair(automatic,active)).second);}Reader tail{data+len-4,4};require(tail.u()==checksum(data,len-4));Reader nested{data+r.at,inner};require(nested.u()==0x46534644&&nested.u()==53);std::unique_ptr<DFWorld> w(load_world(data+r.at,inner,nullptr,8,nullptr,false,false,false,false,false,false,false,workshopLimit));require(w&&w->industrialPlanning&&w->structuralWorkshops.size()==count);for(auto& rec:records){auto it=w->structuralWorkshops.find(rec.first);require(it!=w->structuralWorkshops.end()&&rec.second.first<=it->second.orders);bool active=false;for(int id:w->hauling)if(id>=0&&w->items[id].destination==rec.first)active=true;require(!rec.second.second||active);require(!active||rec.second.second||rec.second.first<it->second.orders);it->second.automatic=rec.second.first;it->second.activeAuto=rec.second.second!=0;}w->industrialReconciliation=true;return w.release();}
  if(version==53){require(!buried&&!protectedTiles&&!multiLoad&&!craftingLoad&&!nutritionLoad&&!reservationLoad&&!structuralHaulLoad&&!destructibleLoad);auto inner=r.u();require(inner>=84&&uint64_t(inner)+60==len);std::array<uint32_t,12> targets{};for(int t=1;t<=11;++t){targets[t]=r.u();require(targets[t]<=10000);}Reader tail{data+len-4,4};require(tail.u()==checksum(data,len-4));Reader nested{data+r.at,inner};require(nested.u()==0x46534644);auto nv=nested.u();require(nv>=46&&nv<=52);std::unique_ptr<DFWorld> w(load_world(data+r.at,inner,nullptr,8,nullptr,false,false,false,false,false,false,false,workshopLimit));require(w&&w->structuralNutrition&&!w->industrialPlanning&&DFWorld::industrial_graph_valid());w->industrialTargets=targets;w->industrialPlanning=true;return w.release();}
  if(version==51||version==52){require(!multiLoad&&!craftingLoad&&!buried&&!protectedTiles);auto inner=r.u(),count=r.u();require(count<=(version==51?workshopLimit:7u*workshopLimit)&&inner>=84&&uint64_t(inner)+20+8ull*count==len);Reader tail{data+len-4,4};require(tail.u()==checksum(data,len-4));std::multimap<int,int> held;std::set<int> unique;for(uint32_t j=0;j<count;++j){auto b=r.u(),id=r.u();require(b<4194304&&id<DFWorld::maxItems&&unique.insert(int(id)).second);if(version==51)require(!held.count(int(b)));held.emplace(int(b),int(id));}Reader nested{data+r.at,inner};require(nested.u()==0x46534644&&nested.u()==50);std::unique_ptr<DFWorld> w(load_world(data+r.at,inner,nullptr,8,nullptr,false,false,false,false,false,true,false,workshopLimit));require(w&&w->extendedCrafting);bool found=false,quantity=false;for(auto& ws:w->structuralWorkshops){auto def=DFWorld::structural_recipe(ws.second.recipe);if(!def.second)continue;found=true;quantity|=ws.second.recipe==6;int active=-1;for(int id:w->hauling)if(id>=0&&w->items[id].destination==ws.first)active=id;auto range=held.equal_range(ws.first);require(held.count(ws.first)==(active>=0?def.primaryQty+def.secondaryQty-1:0));if(active<0){require(!ws.second.progress);continue;}auto& a=w->items[active];std::map<int,uint32_t> counts; ++counts[a.type];for(auto h=range.first;h!=range.second;++h){require(h->second<int(w->items.size()));auto& v=w->items[h->second];require((v.state==0||v.state==3)&&w->pass(v.tile));++counts[v.type];if(ws.second.progress)require(v.tile==ws.first&&v.state==0);v.storedInput=v.state==3;v.state=13;w->smeltHeld.emplace(*h);}require(counts.size()==2&&counts[def.input]==def.primaryQty&&counts[def.second]==def.secondaryQty);if(ws.second.progress)require(a.state==2&&a.tile==ws.first);if(version==51){auto& v=w->items[range.first->second];require((a.type==def.input&&v.type==def.second&&!ws.second.progress)||(a.type==def.second&&v.type==def.input&&v.tile==ws.first&&!v.storedInput));}}require(found&&quantity==(version==52)&&w->smeltHeld.size()==held.size());w->multiCrafting=true;w->quantityCrafting=quantity;w->rebuild_accessible_items();return w.release();}
  if(version==50){require(!craftingLoad&&!buried&&!protectedTiles);auto inner=r.u();require(uint64_t(inner)+16==len&&inner>=84);Reader tail{data+len-4,4};require(tail.u()==checksum(data,len-4));Reader nested{data+r.at,inner};require(nested.u()==0x46534644);auto nv=nested.u();require(nv>=46&&nv<=49);std::unique_ptr<DFWorld> w(load_world(data+r.at,inner,nullptr,8,nullptr,false,false,false,false,true,multiLoad,false,workshopLimit));require(w&&w->structuralNutrition);w->extendedCrafting=true;return w.release();}
  if(version==49){require(!buried&&!protectedTiles&&!nutritionLoad&&!reservationLoad);auto inner=r.u(),count=r.u();require(count>0&&count<=workshopLimit&&inner>=84&&uint64_t(inner)+20+16ull*count==len);Reader tail{data+len-4,4};require(tail.u()==checksum(data,len-4));std::map<int,DFWorld::StructuralWorkshop> records;for(uint32_t j=0;j<count;++j){auto a=r.u(),recipe=r.u(),orders=r.u(),progress=r.u();auto def=DFWorld::structural_recipe(int(recipe));require(a<4194304&&def.ticks&&(!DFWorld::is_construction(recipe)|| (craftingLoad&&orders<=1))&&(recipe!=3||craftingLoad)&&(!def.second||multiLoad)&&orders<=10000&&progress<def.ticks&&records.emplace(int(a),DFWorld::StructuralWorkshop{int(recipe),orders,progress}).second);}Reader nested{data+r.at,inner};require(nested.u()==0x46534644);auto nv=nested.u();require(nv>=46&&nv<=48);std::unique_ptr<DFWorld> w(load_world(data+r.at,inner,nullptr,8,nullptr,false,false,false,false,craftingLoad,false,false,workshopLimit));require(w&&w->structuralNutrition);std::set<int> active;for(auto& ws:records)require(ws.first!=w->kitchen&&w->structuralStockpiles.count(ws.first));for(auto& v:w->items){if(v.storedInput)require((records.count(v.destination)||(bridgeLoadDrain&&v.destination!=w->kitchen&&w->structuralStockpiles.count(v.destination)))&&!records.count(v.tile)&&v.tile!=w->kitchen);require(v.state!=3||!records.count(v.tile));require(v.state!=9||!records.count(v.destination));if(v.state==1||v.state==2){auto ws=records.find(v.destination);if(ws!=records.end()){require(ws->second.orders&&(v.type==DFWorld::structural_recipe(ws->second.recipe).input||(multiLoad&&v.type==DFWorld::structural_recipe(ws->second.recipe).second)));if(v.state==2&&v.tile==v.destination)active.insert(v.destination);}}}for(auto& ws:records)require(!ws.second.progress||active.count(ws.first));w->structuralWorkshops=std::move(records);return w.release();}
  if(version==48){require(!buried&&!protectedTiles&&!nutritionLoad&&!reservationLoad);auto inner=r.u(),a=r.u(),orders=r.u(),progress=r.u();require(inner>=84&&uint64_t(inner)+28==len&&orders<=10000&&progress<=9);Reader tail{data+len-4,4};require(tail.u()==checksum(data,len-4));Reader nested{data+r.at,inner};require(nested.u()==0x46534644);auto nv=nested.u();require(nv==46||nv==47);std::unique_ptr<DFWorld> w(load_world(data+r.at,inner,nullptr,8,nullptr,false,false,false,false,craftingLoad,false,false,workshopLimit));require(w&&w->structuralNutrition&&a<w->tiles.size()&&w->structuralStockpiles.count(int(a)));bool active=false;for(auto& v:w->items){if((v.state==1||v.state==2)&&v.destination==int(a)){require(v.type==9&&orders);if(v.state==2&&v.tile==int(a))active=true;}require(v.state!=3||v.tile!=int(a));require(v.state!=9||v.destination!=int(a));}require(!progress||active);w->kitchen=int(a);w->kitchenOrders=orders;w->kitchenProgress=progress;return w.release();}
  if(version==47){require(!buried&&!protectedTiles&&!nutritionLoad&&!reservationLoad);auto inner=r.u();require(inner>=84&&uint64_t(inner)+16==len);Reader tail{data+len-4,4};require(tail.u()==checksum(data,len-4));Reader nested{data+r.at,inner};require(nested.u()==0x46534644&&nested.u()==46);std::unique_ptr<DFWorld> w(load_world(data+r.at,inner,nullptr,8,nullptr,false,false,false,true,craftingLoad,false,false,workshopLimit));require(w&&w->structuralNutrition);w->structuralNutritionReservations=true;return w.release();}
  if(version==46){require(!buried&&!protectedTiles&&!destructibleLoad&&!nutritionLoad);auto inner=r.u();require(inner>=84&&uint64_t(inner)+16==len);Reader tail{data+len-4,4};require(tail.u()==checksum(data,len-4));Reader nested{data+r.at,inner};require(nested.u()==0x46534644);auto nv=nested.u();require(nv==44||nv==45);std::unique_ptr<DFWorld> w(load_world(data+r.at,inner,nullptr,8,nullptr,false,false,true,reservationLoad,craftingLoad,false,false,workshopLimit));require(w&&w->structuralHauling);w->structuralNutrition=true;return w.release();}
  if(version==45){require(!buried&&!protectedTiles&&!destructibleLoad);auto inner=r.u();require(inner>=84&&uint64_t(inner)+16==len);Reader tail{data+len-4,4};require(tail.u()==checksum(data,len-4));Reader nested{data+r.at,inner};require(nested.u()==0x46534644&&nested.u()==44);std::unique_ptr<DFWorld> w(load_world(data+r.at,inner,nullptr,8,nullptr,false,true,nutritionLoad,reservationLoad,craftingLoad,false,false,workshopLimit));require(w&&w->structuralHauling);w->destructibleStockpiles=true;return w.release();}
  if(version==44){require(!buried&&!protectedTiles);auto inner=r.u(),count=r.u();require(count<=DFWorld::maxItems&&inner>=84&&uint64_t(inner)+20+12ull*count==len);Reader tail{data+len-4,4};require(tail.u()==checksum(data,len-4));std::vector<std::array<uint32_t,3>> records;for(uint32_t j=0;j<count;++j)records.push_back({r.u(),r.u(),r.u()});Reader nested{data+r.at,inner};require(nested.u()==0x46534644);auto nv=nested.u();require(nv>=26&&nv<=43);std::unique_ptr<DFWorld> w(load_world(data+r.at,inner,nullptr,8,nullptr,true,destructibleLoad,false,false,false,false,false,workshopLimit));require(w&&w->structuralEnabled&&w->items.size()==count);w->structuralHauling=true;w->freeStockpiles=w->structuralStockpiles;for(size_t j=0;j<count;++j){auto rec=records[j];auto& v=w->items[j];require(rec[0]<=3||(craftingLoad&&rec[0]==12)||(nutritionLoad&&rec[0]==4&&(craftingLoad||v.type>=9)&&v.type<=11)||(reservationLoad&&nutritionLoad&&rec[0]==9&&v.type>=9&&v.type<=11));v.storedInput=rec[0]==12;v.state=v.storedInput?1:int(rec[0]);if(v.storedInput)require(v.tile!=int(rec[2])&&w->free_destination_erase(v.tile)==1);if(v.state==4){require(rec[1]==0&&rec[2]==UINT32_MAX);continue;}if(v.state==9){require(rec[1]>0&&rec[1]<=w->dwarves.size()&&w->pass(v.tile));size_t i=rec[1]-1;require(w->dwarves[i].health&&(!w->burial||!w->burial->buried(rec[1]))&&w->nutrition[i]<0&&w->hauling[i]<0&&w->tasks[i].target<0);require(rec[2]==UINT32_MAX||rec[2]==uint32_t(v.tile));if(rec[2]!=UINT32_MAX)require(w->free_destination_erase(v.tile)==1);require(w->rescueWorker!=rec[1]);for(auto job:w->rescueJobs.jobs())require(job.second.worker!=rec[1]);v.worker=int(rec[1]);v.destination=int32_t(rec[2]);w->nutrition[i]=int(j);continue;}if(v.state==0||v.state==3){require(rec[1]==0&&rec[2]==UINT32_MAX);if(v.state==3)require(w->free_destination_erase(v.tile)==1);}else{require(rec[1]>0&&rec[1]<=w->dwarves.size()&&rec[2]<w->tiles.size()&&w->pass(v.tile)&&w->pass(int(rec[2])));auto i=rec[1]-1;auto& d=w->dwarves[i];require(d.health&&(!w->burial||!w->burial->buried(rec[1]))&&w->hauling[i]<0&&w->nutrition[i]<0&&w->tasks[i].target<0&&w->free_destination_erase(int(rec[2]))==1);if(v.state==2)require(v.tile==w->index(d.x,d.y,d.z));v.worker=int(rec[1]);v.destination=int(rec[2]);w->hauling[i]=int(j);}}if(destructibleLoad)for(int a:w->structuralStockpiles)if(!w->pass(a))w->free_destination_erase(a);w->rebuild_accessible_items();return w.release();}
  if(version==43){require(!buried&&!protectedTiles);auto inner=r.u(),count=r.u();require(count>0&&count<=4194304&&inner>=84&&uint64_t(inner)+20+4ull*count==len);Reader tail{data+len-4,4};require(tail.u()==checksum(data,len-4));std::set<int> destinations;for(uint32_t j=0;j<count;++j){auto a=r.u();require(a<4194304&&destinations.insert(int(a)).second);}Reader nested{data+r.at,inner};require(nested.u()==0x46534644);auto nv=nested.u();require(nv>=26&&nv<=42);std::unique_ptr<DFWorld> w(load_world(data+r.at,inner,nullptr,8,destructibleLoad?nullptr:&destinations,structuralHaulLoad,false,false,false,false,false,false,workshopLimit));require(w&&w->structuralEnabled);for(int a:destinations)require(size_t(a)<w->tiles.size()&&(w->pass(a)||(destructibleLoad&&(w->solid(a)||w->unrestrictedFluid)))&&!w->tiles[a].stairs);w->structuralStockpiles=std::move(destinations);return w.release();}
  if(version==42){require(!buried);auto inner=r.u(),count=r.u();require(count>0&&count<=DFWorld::maxItems&&inner>=84&&uint64_t(inner)+20+8ull*count==len);Reader tail{data+len-4,4};require(tail.u()==checksum(data,len-4));std::vector<std::pair<uint32_t,uint32_t>> entries;for(uint32_t j=0;j<count;++j){auto type=r.u(),tile=r.u();require(type>=1&&type<=11);entries.emplace_back(type,tile);}Reader nested{data+r.at,inner};require(nested.u()==0x46534644);auto nv=nested.u();require(nv>=26&&nv<=41);std::unique_ptr<DFWorld> w(load_world(data+r.at,inner,nullptr,8,protectedTiles,structuralHaulLoad,false,false,false,false,false,false,workshopLimit));require(w&&w->structuralEnabled&&w->items.empty()&&w->stockpiles.empty());for(auto v:entries){require(v.second<w->tiles.size()&&(w->solid(int(v.second))||w->pass(int(v.second))||w->unrestrictedFluid));w->items.push_back({int(v.first),int(v.second),0,0,-1,int(w->nextUid)});++w->nextUid;}w->rebuild_accessible_items();return w.release();}
  if(version==41){require(!buried);auto inner=r.u(),count=r.u();require(count>0&&count<=DFWorld::rescueFailureLimit&&inner>=84&&uint64_t(inner)+20+24ull*count==len);Reader tail{data+len-4,4};require(tail.u()==checksum(data,len-4));std::map<std::pair<uint32_t,uint32_t>,DFWorld::RescueFailure> failures;for(uint32_t k=0;k<count;++k){auto v=r.u(),j=r.u();DFWorld::RescueFailure f{r.u(),r.u(),r.u(),r.u()};require(f.reason==1||f.reason==2);require(failures.emplace(std::make_pair(v,j),f).second);}Reader nested{data+r.at,inner};require(nested.u()==0x46534644&&nested.u()==40);std::unique_ptr<DFWorld> w(load_world(data+r.at,inner,nullptr,8,protectedTiles,structuralHaulLoad,false,false,false,false,false,false,workshopLimit));require(w&&w->adaptiveRescue);for(const auto& x:failures){require(x.second.target<w->tiles.size()&&x.second.origin<w->tiles.size()&&w->rescue_failure_live(x.first.first,x.first.second,x.second));}w->rescueFailures=std::move(failures);return w.release();}
  if(version==38||version==39||version==40){require(!buried);auto inner=r.u();auto capacity=version>=39?r.u():8u;auto quiet=version==40?r.u():0u;require(capacity==8||capacity==16||capacity==32||capacity==64);require(version!=39||capacity!=8);require(quiet<30&&(capacity!=8||quiet==0));auto count=r.u();require(inner>=84&&uint64_t(inner)+20<=len&&count<=capacity);Reader tail{data+len-4,4};require(tail.u()==checksum(data,len-4));std::map<int,std::vector<int>> records;for(uint32_t k=0;k<count;++k){require(r.at+8ull+inner+4<=len);auto target=r.u(),words=r.u();require(target<=INT32_MAX&&words>=7&&uint64_t(words)*4+r.at+inner+4<=len);std::vector<int> v;v.reserve(words);for(uint32_t i=0;i<words;++i)v.push_back(int32_t(r.u()));require(records.emplace(int(target),std::move(v)).second);}require(r.at+uint64_t(inner)+4==len);Reader nested{data+r.at,inner};require(nested.u()==0x46534644&&nested.u()==37);std::unique_ptr<DFWorld> w(load_world(data+r.at,inner,nullptr,capacity,protectedTiles,structuralHaulLoad,false,false,false,false,false,false,workshopLimit));require(w&&w->concurrentRescue);w->persistentRescue=true;w->rescueCapacity=capacity;w->adaptiveRescue=version==40;w->rescueQuietTicks=quiet;for(const auto& e:records)require(w->rescueJobs.jobs().count(uint32_t(e.first))==1);w->rescueFrontierLoad=std::move(records);return w.release();}
  if(version==37){require(!buried);auto inner=r.u();require(inner>=84&&uint64_t(inner)+24<=len);auto count=(len-inner-16)/4;require(uint64_t(inner)+16+4ull*count==len&&count>=2&&count<=2+4*rescueCap);std::vector<uint32_t> words;for(uint32_t k=0;k<count;++k)words.push_back(r.u());Reader tail{data+len-4,4};require(tail.u()==checksum(data,len-4));Reader nested{data+r.at,inner};require(nested.u()==0x46534644&&nested.u()==36);std::unique_ptr<DFWorld> w(load_world(data+r.at,inner,nullptr,8,protectedTiles,structuralHaulLoad,false,false,false,false,false,false,workshopLimit));require(w&&w->rescuePathfinding&&!w->rescueVictim);w->rescueJobs=fortress::RescueReservations::decode(words,[&](auto j){if(j.victim>w->dwarves.size()||j.worker>w->dwarves.size()||!j.victim||!j.worker||j.tile>=w->tiles.size())return false;const auto& d=w->dwarves[j.victim-1];return w->burial->buried(j.victim)&&!w->burial->buried(j.worker)&&w->solid(j.tile)&&uint32_t(w->index(d.x,d.y,d.z))==j.tile&&j.progress<=20;});w->concurrentRescue=true;return w.release();}
  if(version==35||version==36){require(!buried);auto inner=r.u();require(inner>=84&&uint64_t(inner)+36==len);auto v=r.u(),j=r.u(),p=r.u();uint64_t recovered=r.u();recovered|=uint64_t(r.u())<<32;Reader tail{data+len-4,4};require(tail.u()==checksum(data,len-4));Reader nested{data+r.at,inner};require(nested.u()==0x46534644&&nested.u()==34);std::unique_ptr<DFWorld> w(load_world(data+r.at,inner,nullptr,8,protectedTiles,structuralHaulLoad,false,false,false,false,false,false,workshopLimit));require(w&&w->burialSurvival);require(v<=w->dwarves.size()&&j<=w->dwarves.size()&&((!v&&!j&&!p)||(v&&j&&v!=j&&(p||version==36)&&p<=20))&&recovered<=uint64_t(w->s.tick)*w->dwarves.size());w->rescueEnabled=true;w->rescuePathfinding=version==36;w->rescueVictim=v;w->rescueWorker=j;w->rescueProgress=p;w->rescueRecovered=recovered;return w.release();}
  if(version==34){require(!buried);auto inner=r.u();require(inner>=84&&uint64_t(inner)+32==len);auto read64=[&](){uint64_t v=r.u();return v|(uint64_t(r.u())<<32);};DFBurialStats stats{};stats.health_lost=read64();stats.deaths=read64();Reader tail{data+len-4,4};require(tail.u()==checksum(data,len-4));Reader nested{data+r.at,inner};require(nested.u()==0x46534644&&nested.u()==33);std::unique_ptr<DFWorld> w(load_world(data+r.at,inner,nullptr,8,protectedTiles,structuralHaulLoad,false,false,false,false,false,false,workshopLimit));require(w&&w->burial);uint64_t dead=0;for(auto& d:w->dwarves)dead+=!d.health;require(stats.deaths<=dead&&stats.deaths<=stats.health_lost&&stats.health_lost<=uint64_t(w->s.tick)*w->dwarves.size()*50);w->burialSurvival=true;w->burialStats=stats;return w.release();}
  if(version==33){require(!buried);auto inner=r.u();require(inner>=84&&uint64_t(inner)+32<=len&&(len-inner-16)%4==0);auto words=(len-inner-16)/4;require(words<=2004);std::vector<uint32_t> records;for(uint32_t i=0;i<words;++i)records.push_back(r.u());Reader tail{data+len-4,4};require(tail.u()==checksum(data,len-4));Reader nested{data+r.at,inner};require(nested.u()==0x46534644&&nested.u()==32);std::unique_ptr<DFWorld> w(load_world(data+r.at,inner,&records,8,protectedTiles,structuralHaulLoad,false,false,false,false,false,false,workshopLimit));require(w&&w->impactCooldown);auto ledger=fortress::BurialLedger::decode_world(records,uint32_t(w->dwarves.size()),uint32_t(w->tiles.size()),[&](uint32_t a){return w->solid(int(a));},[&](uint32_t id){auto& d=w->dwarves[id-1];return uint32_t(w->index(d.x,d.y,d.z));},[&](uint32_t id){auto i=id-1;return w->tasks[i].target>=0||w->routes[i].goal>=0||w->hauling[i]>=0||w->nutrition[i]>=0||w->building[i]>=0||w->dwarves[i].activity!=0;});w->burial=std::make_unique<fortress::BurialLedger>(std::move(ledger));return w.release();}
  if(version==32){auto inner=r.u();require(inner>=84&&uint64_t(inner)+16<=len&&(len-inner-16)%4==0);auto count=(len-inner-16)/4;require(count<=1000);std::vector<uint32_t> times;for(uint32_t i=0;i<count;++i)times.push_back(r.u());Reader tail{data+len-4,4};require(tail.u()==checksum(data,len-4));Reader nested{data+r.at,inner};require(nested.u()==0x46534644);auto nv=nested.u();require(nv==30||nv==31);std::unique_ptr<DFWorld> w(load_world(data+r.at,inner,buried,8,protectedTiles,structuralHaulLoad,false,false,false,false,false,false,workshopLimit));require(w&&w->localizedStructural&&count==w->dwarves.size());for(auto t:times)require(t<=w->s.tick);w->impactCooldown=true;w->lastImpact=std::move(times);return w.release();}
  if(version==30){auto inner=r.u();uint64_t escapes=r.u();escapes|=uint64_t(r.u())<<32;require(uint64_t(inner)+24==len&&inner>=108);Reader tail{data+len-4,4};require(tail.u()==checksum(data,len-4));Reader nested{data+r.at,inner};require(nested.u()==0x46534644);auto nv=nested.u();require(nv==29||nv==31);std::unique_ptr<DFWorld> w(load_world(data+r.at,inner,buried,8,protectedTiles,structuralHaulLoad,false,false,false,false,false,false,workshopLimit));require(w&&w->populatedStructural&&w->incrementalStructural);w->structuralEvacuation=true;w->structuralEscapes=escapes;return w.release();}
  if(version==27||version==29||version==31){auto inner=r.u(),n=r.u(),stage=r.u(),cursor=r.u(),head=r.u(),qn=r.u(),ops=r.u();auto blocked=version!=27?r.u():0u;uint32_t dn=0,after=0;std::set<int> deferred;if(version==31){dn=r.u();after=r.u();require(n<=4194304&&dn<=n&&after<=n&&!blocked&&uint64_t(inner)+52+n+uint64_t(qn+uint64_t(dn))*4==len);for(uint32_t i=0;i<dn;++i){auto a=r.u();require(a<n&&deferred.insert(int(a)).second);}}require(blocked<=1&&(!blocked||stage==4)&&n<=4194304&&qn<=n&&stage<=4&&ops<=4096&&uint64_t(inner)+40+(version!=27?4:0)+(version==31?8+uint64_t(dn)*4:0)+n+uint64_t(qn)*4==len&&inner>=108);Reader tail{data+len-4,4};require(tail.u()==checksum(data,len-4));std::vector<uint8_t> marks(data+r.at,data+r.at+n);r.at+=n;for(auto v:marks)require(v<=1);std::vector<int> q;q.reserve(n);for(uint32_t i=0;i<qn;++i){auto v=r.u();require(v<n);q.push_back(int(v));}Reader nested{data+r.at,inner};require(nested.u()==0x46534644&&nested.u()==(version!=27?28:26));std::unique_ptr<DFWorld> w(load_world(data+r.at,inner,buried,8,protectedTiles,structuralHaulLoad,false,false,false,false,false,false,workshopLimit));require(w&&w->tiles.size()==n);uint32_t plane=w->c.width*w->c.height;
   if(stage==1){require(cursor<n&&!head&&!qn);for(uint32_t i=0;i<cursor;++i)require(!marks[i]);}
   else if(stage==2||stage==3){require(stage==2?(cursor<plane&&!head):(!cursor&&head<=qn));std::vector<uint8_t> expected(n);std::vector<int> queue;auto visit=[&](int a){if(a>=0&&!expected[a]&&w->solid(a)){expected[a]=1;queue.push_back(a);}};for(uint32_t i=0;i<(stage==2?cursor:plane);++i)visit(int(i));for(uint32_t i=0;i<head;++i){require(i<queue.size());for(int b:w->neighbors(queue[i]))visit(b);}require(queue==q&&expected==marks);}
   else {require(!head&&!qn&&(stage==0?cursor==0:(cursor>=plane&&cursor<=n)));require(w->structural_support()==marks);bool skipped=false;for(uint32_t a=plane;a<(stage==0?n:cursor);++a)if(w->solid(int(a))&&!marks[a]&&w->tiles[a-plane].material==0&&!w->tiles[a-plane].stairs&&(!protectedTiles||!protectedTiles->count(int(a-plane)))&&w->structuralMoves!=UINT64_MAX)skipped=true;if(version==31){std::set<int> expected;for(uint32_t a=plane;a<(stage==0?n:cursor);++a)if(w->solid(int(a))&&!marks[a]&&w->tiles[a-plane].material==0&&!w->tiles[a-plane].stairs&&(!protectedTiles||!protectedTiles->count(int(a-plane)))&&w->structuralMoves!=UINT64_MAX)expected.insert(int(a));require(expected==deferred);}else require(skipped==bool(blocked));}if(version==31){require((stage>=4||stage==0||deferred.empty())&&(!after||(stage==0&&deferred.count(int(after-1)))));w->localizedStructural=true;w->deferredCollapse=std::move(deferred);w->retryAfter=int(after)-1;}
   w->incrementalStructural=true;w->structuralBlocked=blocked!=0;w->structuralStage=stage;w->structuralCursor=cursor;w->structuralHead=head;w->structuralOps=ops;w->structuralMarks=std::move(marks);w->structuralFrontier=std::move(q);return w.release();}
  if(version==26||version==28){auto inner=r.u();uint64_t moves=r.u();moves|=uint64_t(r.u())<<32;DFStructuralImpact impact{};if(version==28){auto read64=[&](){uint64_t v=r.u();return v|(uint64_t(r.u())<<32);};impact.hits=read64();impact.health_lost=read64();impact.deaths=read64();impact.blocked=read64();}require(uint64_t(inner)+(version==28?56:24)==len&&inner>=84);Reader tail{data+len-4,4};require(tail.u()==checksum(data,len-4));Reader nested{data+r.at,inner};require(nested.u()==0x46534644);auto nv=nested.u();require((nv>=1&&nv<=12)||(nv==16&&version==28));std::unique_ptr<DFWorld> w(load_world(data+r.at,inner,buried,8,protectedTiles,structuralHaulLoad,false,false,false,false,false,false,workshopLimit));require(w&&w->structural_compatible(version==28,nv==16)&&moves<=uint64_t(w->s.tick)*4096);if(version==28){require(!w->dwarves.empty()&&impact.deaths<=w->dwarves.size()&&impact.deaths<=impact.hits&&impact.health_lost>=impact.hits&&impact.hits<=uint64_t(w->s.tick)*w->dwarves.size()&&impact.health_lost<=impact.hits*1000&&impact.blocked<=uint64_t(w->s.tick)*w->dwarves.size());w->populatedStructural=true;w->impact=impact;}w->structuralEnabled=true;w->structuralMoves=moves;return w.release();}
  if(version==25){auto inner=r.u();require(uint64_t(inner)+16==len&&inner>=84);Reader tail{data+len-4,4};require(tail.u()==checksum(data,len-4));Reader nested{data+r.at,inner};require(nested.u()==0x46534644);auto nv=nested.u();require(nv==23||nv==24);std::unique_ptr<DFWorld> w(load_world(data+r.at,inner,buried,8,protectedTiles,structuralHaulLoad,false,false,false,false,false,false,workshopLimit));require(w&&w->safeThermalRoutes&&w->physicalNutrition);w->nutritionRecovery=true;return w.release();}
  if(version==24){auto inner=r.u();require(uint64_t(inner)+128==len&&inner>=84);DFEnvironmentalStats stats{};auto read64=[&](){uint64_t v=r.u();return v|(uint64_t(r.u())<<32);};stats.temperature_damage=read64();stats.magma_damage=read64();stats.steam_damage=read64();stats.drowning_damage=read64();stats.actual_health_lost=read64();stats.thermal_deaths=read64();stats.magma_deaths=read64();stats.steam_deaths=read64();stats.drowning_deaths=read64();stats.mixed_deaths=read64();stats.evacuation_attempts=read64();stats.evacuation_steps=read64();stats.evacuation_failures=read64();stats.route_invalidations=read64();Reader tail{data+len-4,4};require(tail.u()==checksum(data,len-4));Reader nested{data+r.at,inner};require(nested.u()==0x46534644);auto nv=nested.u();require(nv==22||nv==23);std::unique_ptr<DFWorld> w(load_world(data+r.at,inner,buried,8,protectedTiles,structuralHaulLoad,false,false,false,false,false,false,workshopLimit));require(w&&w->thermalHazards);require(stats.evacuation_steps<=stats.evacuation_attempts&&stats.evacuation_failures==stats.evacuation_attempts-stats.evacuation_steps);w->telemetry=true;w->env=stats;return w.release();}
  if(version==17||version==18||version==19||version==20||version==21||version==22||version==23){bool phase=version>=18;auto inner=r.u(),cursor=r.u(),count=r.u();uint64_t counters[4];for(auto& v:counters){v=r.u();v|=uint64_t(r.u())<<32;}require(r.u()==0&&count<=4194304&&uint64_t(inner)+60+uint64_t(count)*4+(phase?16+uint64_t(count)*4:0)==len&&inner>=124);Reader tail{data+len-4,4};require(tail.u()==checksum(data,len-4));
   uint64_t ev=0,co=0;if(phase){ev=r.u();ev|=uint64_t(r.u())<<32;co=r.u();co|=uint64_t(r.u())<<32;}
   // Reject nested thermal envelopes before recursive load.
   Reader nested{data+r.at+(phase?8:4)*count,inner};require(nested.u()==0x46534644);auto nv=nested.u();require(version>=21?nv==16:(nv>=13&&nv<=15));
   std::unique_ptr<DFWorld> w(load_world(data+r.at+(phase?8:4)*count,inner,buried,8,nullptr,false,false,false,false,false,false,false,workshopLimit));require(w&&w->fluidEnabled&&(version>=21?w->unrestrictedFluid:(!w->populatedFluid&&w->dwarves.empty()&&w->stockpiles.empty()))&&(phase||w->wet.empty())&&w->tiles.size()==count&&(cursor==UINT32_MAX||cursor<count));for(auto h:w->hydraulic)require(version>=20||h.second==2);if(version==20)require(std::any_of(w->hydraulic.begin(),w->hydraulic.end(),[](const auto& h){return h.second!=2;}));
   w->heat.resize(count);w->magma.resize(count);w->phaseEnabled=phase;w->vaporTransport=version>=19;if(phase){w->steam.resize(count);w->rock.resize(count);w->evaporated=ev;w->condensed=co;}uint64_t vapor=0,solid=0;w->thermalCursor=cursor==UINT32_MAX?-1:int(cursor);w->energyAdded=counters[0];w->energyRemoved=counters[1];w->magmaAdded=counters[2];w->magmaRemoved=counters[3];
   for(uint32_t i=0;i<count;++i){auto v=r.u();auto e=v>>3,m=v&7;require(e<=DFWorld::maxThermalEnergy&&(!m||w->water_cell(int(i))));w->heat[i]=e;w->magma[i]=uint8_t(m);w->thermalEnergy+=e;w->magmaVolume+=m;if(phase){auto ph=r.u();require(ph<=63);w->steam[i]=ph&7;w->rock[i]=ph>>3;vapor+=w->steam[i];solid+=w->rock[i];require(m+w->rock[i]+w->tiles[i].water<=7&&e>=w->latent(int(i))&&(!(ph||w->tiles[i].water)||w->water_cell(int(i))||(w->rock[i]==7&&!w->steam[i]&&!m&&!w->tiles[i].water&&w->tiles[i].material==1&&w->tiles[i].hardness==8&&!w->tiles[i].ore&&!w->tiles[i].stairs)));}if(e!=DFWorld::ambientEnergy||m||(phase&&(w->tiles[i].water||w->steam[i]||w->rock[i])))w->thermalActive.insert(int(i));}
   uint64_t base=uint64_t(count)*DFWorld::ambientEnergy;require(w->energyAdded<=UINT64_MAX-base&&base+w->energyAdded>=w->energyRemoved&&base+w->energyAdded-w->energyRemoved==w->thermalEnergy&&w->magmaAdded>=w->magmaRemoved&&w->magmaAdded-w->magmaRemoved==w->magmaVolume);if(phase){require(ev>=co&&ev-co==vapor&&w->waterAdded>=co&&w->waterRemoved>=ev&&w->magmaRemoved>=solid);w->rockVolume=uint32_t(solid);}w->thermalEnabled=true;w->populatedThermal=version>=21;w->thermalHazards=version>=22;w->safeThermalRoutes=version==23;if(w->safeThermalRoutes)for(auto& route:w->routes)require(route.goal<0||route.hierarchical);return w.release();}
  if(version==13||version==14||version==15||version==16){require(len>=124);auto profile=r.u(),inner=r.u(),cursor=r.u();uint64_t added=r.u();added|=uint64_t(r.u())<<32;uint64_t removed=r.u();removed|=uint64_t(r.u())<<32;uint32_t mode=0;std::map<int,int> boundaries;if(version>=14){mode=r.u();auto count=r.u();require((version==16?mode==2:mode<=1)&&count<=4096&&(mode||count));require(uint64_t(inner)+48+uint64_t(count)*8==len);for(uint32_t i=0;i<count;++i){auto a=r.u(),kind=r.u();require(a<=INT32_MAX&&kind>=1&&kind<=(version>=15?4u:2u)&&boundaries.emplace(int(a),DFWorld::hydraulic_value(kind)).second);}}else require(inner==len-40);require(profile<=1);Reader tail{data+len-4,4};require(tail.u()==checksum(data,len-4));std::unique_ptr<DFWorld> w(load_payload(data+r.at,inner,profile==1,mode==2,buried,structuralHaulLoad));require(w&&(mode||(w->dwarves.empty()&&w->stockpiles.empty()))&&(cursor==UINT32_MAX||cursor<w->tiles.size()));w->populatedFluid=mode!=0;w->unrestrictedFluid=mode==2;for(auto e:boundaries){require(size_t(e.first)<w->tiles.size());if(e.second==2)require(!w->tiles[e.first].water);if(e.second==3)require(w->neighbors(e.first)[5]>=0);}w->hydraulic=std::move(boundaries);require(!profile||(w->c.width>=16&&w->c.height>=16&&w->c.levels>=8));w->generationProfile=profile;w->fluidEnabled=true;w->fluidCursor=cursor==UINT32_MAX?-1:int(cursor);w->waterAdded=added;w->waterRemoved=removed;for(size_t i=0;i<w->tiles.size();++i)if(w->tiles[i].water){require(w->tiles[i].material==0);w->wet.insert(int(i));w->fluidVolume+=w->tiles[i].water;}require(added>=removed&&added-removed==w->fluidVolume);
  if(w->unrestrictedFluid){
   for(size_t i=0;i<w->dwarves.size();++i){auto& d=w->dwarves[i];
    if(!w->pass(w->index(d.x,d.y,d.z)))require(w->tasks[i].target<0&&w->building[i]<0&&w->hauling[i]<0&&w->nutrition[i]<0&&w->routes[i].goal<0);
    if(w->hauling[i]>=0){auto& v=w->items[w->hauling[i]];require(w->pass(v.tile)&&w->pass(v.destination));}
    if(w->nutrition[i]>=0)require(w->pass(w->items[w->nutrition[i]].tile));
    if(w->building[i]>=0){auto& b=w->builds.at(w->building[i]);require(w->pass(w->building[i])&&w->pass(b.face)&&w->pass(w->items[b.item].tile)&&(b.second<0||w->pass(w->items[b.second].tile))&&(b.kind!=5||!w->tiles[w->building[i]].water));}
   }w->rebuild_accessible_items();
  }return w.release();}
  if(version!=12)return load_payload(data,len,false,false,buried,structuralHaulLoad);
  auto profile=r.u(),inner=r.u();require(profile==1&&inner==len-20&&inner>=84);
  Reader tail{data+len-4,4};require(tail.u()==checksum(data,len-4));
  std::unique_ptr<DFWorld> w(load_payload(data+16,inner,true,false,buried,structuralHaulLoad));
  require(w&&w->c.width>=16&&w->c.height>=16&&w->c.levels>=8);w->generationProfile=profile;return w.release();
 }catch(...){return nullptr;}
}
// Base-envelope validation must not unwind across the owning loader frame.
// In particular MSVC allocates sentinel nodes even for empty std::sets.
// Separate the fallible validation from unique_ptr ownership and use compact
// sorted vectors for the bounded construction/stair registration sets.
#if defined(_MSC_VER)
__declspec(noinline)
#endif
static bool validate_base_navigation(const DFWorld* w,const uint8_t* data,uint32_t len) noexcept {
 try{
  if(w->structuralEnabled&&w->fluidEnabled){Reader r{data,len};if(r.u()!=0x46534644||r.u()!=(w->generalReconstruction?99:w->reconstructionPolicy?98:w->stairReconstruction?97:w->indexedPrefixAccess?96:w->completePrefixAccess?95:w->extendedApproach?94u:w->mixedLevelAccess?93u:w->stackedAccess?92u:w->verticalAccess?91u:w->preciseAccess?90u:w->reactiveAccess?89u:w->adaptiveAccess?88u:w->cooledAccess?87u:w->managedAccess?86u:w->immediateAccess?85u:w->durableAccess?84u:w->fairAccess?83u:w->dynamicAccess?82u:w->persistentAccess?81u:w->costAwareAccess?80u:w->generalAccess?79u:w->corridorAccess?78u:w->emergencyAccess?77u:w->extendedHydraulicDisplacement?76u:w->hydraulicDebrisBurial?75u:w->componentReadinessScheduling?74u:w->scalableWorkshopScheduling?73u:w->indexedMaterialScheduling?72u:w->componentMaterialScheduling?71u:w->fairConstructionScheduling?70u:w->staircaseSupport?69u:w->builtKitProvenance?68u:w->floodedDebrisImpact?67u:w->debrisImpact?66u:w->surfaceDebris?65u:w->debrisEnabled?64u:w->graphSupport?63u:w->foundationSupport?62u:61u))return false;}
  std::vector<int> targets,directedStairs;
  for(const auto& e:w->structuralWorkshops)if(DFWorld::is_construction(e.second.recipe)){
   int a=w->construction_target(e.first);if(a<0)return false;targets.push_back(a);
   if(e.second.recipe>7&&!w->constructionTargets.count(e.first))return false;
   if(e.second.recipe>7&&e.second.recipe<=10){
    auto p=w->pos(a);
    if(((e.second.recipe==8||e.second.recipe==10)&&p[2]+1>=w->c.levels)||((e.second.recipe==9||e.second.recipe==10)&&p[2]==0))return false;
    if(w->tiles[a].stairs&&(e.second.orders||w->tiles[a].stairs!=e.second.recipe-6))return false;
    if(w->tiles[a].stairs)directedStairs.push_back(a);
   }
  }
  std::sort(targets.begin(),targets.end());
  if(std::adjacent_find(targets.begin(),targets.end())!=targets.end())return false;
  if(naturalStairLoadPairs)for(int a:*naturalStairLoadPairs){
   if(!w->natural_pair_valid(a))return false;int b=w->neighbors(a)[5];
   if(std::binary_search(targets.begin(),targets.end(),a)||std::binary_search(targets.begin(),targets.end(),b))return false;
   directedStairs.push_back(a);directedStairs.push_back(b);
  }
  std::sort(directedStairs.begin(),directedStairs.end());
  if(std::adjacent_find(directedStairs.begin(),directedStairs.end())!=directedStairs.end())return false;
  for(size_t a=0;a<w->tiles.size();++a)if(w->tiles[a].stairs>1&&
   ((!w->pass(int(a))&&w->tiles[a].material!=0)||!std::binary_search(directedStairs.begin(),directedStairs.end(),int(a))))return false;
  return true;
 }catch(...){return false;}
}
#if defined(_MSC_VER)
__declspec(noinline)
#endif
static bool restore_base_rescue_frontiers(DFWorld* w) noexcept {
 try{const int plane=w->c.width*w->c.height;
  auto safe=[&](int a){return w->walkable(a)&&(a+plane>=int(w->tiles.size())||!w->solid(a+plane));};
  auto nb=[&](int a){auto n=w->neighbors(a);for(int k=4;k<6;++k)if(!w->edge(a,n[k],k))n[k]=-1;return n;};
  for(const auto& e:w->rescueFrontierLoad){auto j=w->rescueJobs.jobs().find(uint32_t(e.first));require(j!=w->rescueJobs.jobs().end());auto ns=w->neighbors(e.first);
   auto face=[&](int a){return safe(a)&&std::find(ns.begin(),ns.begin()+4,a)!=ns.begin()+4;};
   auto f=fortress::RescueFrontier::decode(e.second,int(w->tiles.size()),nb,safe,face);auto& d=w->dwarves[j->second.worker-1];int start=w->index(d.x,d.y,d.z);auto path=f.route();require(start==f.start()||std::find(path.begin(),path.end(),start)!=path.end());w->rescueFrontiers.emplace(e.first,std::move(f));
  }w->rescueFrontierLoad.clear();

  return true;
 }catch(...){return false;}
}
static DFWorld* load_base(const uint8_t* data,uint32_t len){
 std::unique_ptr<DFWorld> w(load_world(data,len,nullptr));if(!w)return nullptr;
 // Keep the same restore and validation order; both helpers contain their
 // own failures before this frame destroys or releases its sole owner.
 if(!restore_base_rescue_frontiers(w.get())||!validate_base_navigation(w.get(),data,len))return nullptr;
 return w.release();
}
// Envelope 100: header, fixed-width ordered event records, exact envelope 99,
// checksum. Legacy modes continue to use their original byte representation.
static_assert(sizeof(DFStructuralHistoryEvent)==28);
static int32_t history_save_size(const DFWorld* w,uint32_t* out){
 int rc=save_size_base(w,out);if(rc||!w->structuralHistory)return rc;
 uint64_t n=uint64_t(*out)+24+28ull*w->structuralEvents.size();if(n>UINT32_MAX)return -3;*out=uint32_t(n);return 0;
}
static int32_t history_save(const DFWorld* w,Writer& e,uint32_t cap){
 if(!w)return -1;if(!w->structuralHistory)return save_base(w,e,cap);
 uint32_t size=0,inner=0;if(history_save_size(w,&size)||save_size_base(w,&inner))return -3;if(cap!=size)return -3;
 try{const size_t start=begin_save_region(e,size);e.u(0x46534644);e.u(w->structuralHistoryCauses?105:100);e.u(inner);e.u(uint32_t(w->structuralEvents.size()));e.u(w->historyOmitted);
 for(const auto& v:w->structuralEvents)e.words(v);return append_outer_save(e,start,size,inner,w,save_base);}catch(...){return -3;}
}
static DFWorld* history_load(const uint8_t* data,uint32_t len){
 if(!data||len<8)return nullptr;
 try{Reader r{data,len};if(r.u()!=0x46534644)return nullptr;auto version=r.u();if(version!=100&&version!=105)return load_base(data,len);
 auto inner=r.u(),count=r.u(),omitted=r.u();require(count<=DFWorld::historyLimit&&(!omitted||count==DFWorld::historyLimit)&&inner>=84&&24ull+28ull*count+inner==len);
 Reader tail{data+len-4,4};require(tail.u()==checksum(data,len-4));Reader nested{data+20+28ull*count,inner};require(nested.u()==0x46534644&&nested.u()==99);
 std::unique_ptr<DFWorld> w(load_base(nested.p,inner));require(w&&w->generalReconstruction);
 w->structuralEvents.reserve(DFWorld::historyLimit);
 // Validate event chronology and per-site state machine, plus current state for
 // a complete ledger. Historical UIDs need not remain the currently held kit.
 struct State{int recipe,uid,status;};std::map<int,State> sites;std::set<int> historicalLiveUids;uint32_t tick=0;
 std::set<int> known;for(size_t j=0;j<w->items.size();++j)if(w->items[j].type==4)known.insert(w->public_id(int(j)));
 for(uint32_t i=0;i<count;++i){DFStructuralHistoryEvent v{};r.words(v);int a=w->index(v.x,v.y,v.z);require(a>=0&&v.tick>=tick&&v.tick<=w->s.tick&&v.recipe>=7&&v.recipe<=14);tick=v.tick;
  auto it=sites.find(a);if(v.kind==1){require(it==sites.end()&&v.uid==0);sites.emplace(a,State{v.recipe,0,1});}
  else{require(it!=sites.end()&&it->second.recipe==v.recipe);auto& q=it->second;
   if(v.kind==2||v.kind==4){require(q.status==(v.kind==2?1:3)&&v.uid>0&&known.count(v.uid)&&historicalLiveUids.insert(v.uid).second);q.uid=v.uid;q.status=2;}
   else if(v.kind==3||v.kind==6||(version==105&&v.kind>=7&&v.kind<=9)){require((v.kind!=7||v.recipe==7||v.recipe==14)&&(v.kind!=8||(v.recipe>=8&&v.recipe<=10)));require(q.status==2&&q.uid==v.uid&&historicalLiveUids.erase(v.uid)==1);q.status=3;}
   else if(v.kind==5){require(q.status!=2&&q.uid==v.uid);sites.erase(it);}
   else require(false);
  }w->structuralEvents.push_back(v);
 }
 if(!omitted){require(sites.size()==w->constructionTargets.size());for(auto e:sites){auto p=w->pos(e.first);int recipe=0,uid=0;int status=df_get_construction_provenance(w.get(),p[0],p[1],p[2],&recipe,&uid);require(recipe==e.second.recipe&&uid==e.second.uid&&(status==e.second.status||(status==4&&e.second.status==3)));}}
 w->historyOmitted=omitted;w->structuralHistory=true;w->structuralHistoryCauses=version==105;return w.release();}catch(...){return nullptr;}
}
// Envelope 101: pending demolition reservations over exact envelope 100.
static int32_t demolition_save_size(const DFWorld* w,uint32_t* out){
 int rc=history_save_size(w,out);if(rc||!w->scheduledDemolition)return rc;uint64_t n=uint64_t(*out)+20+24ull*w->demolitionJobs.size();if(n>UINT32_MAX)return -3;*out=uint32_t(n);return 0;
}
static int32_t demolition_save(const DFWorld* w,Writer& e,uint32_t cap){
 if(!w)return -1;if(!w->scheduledDemolition)return history_save(w,e,cap);
 uint32_t size=0,inner=0;if(demolition_save_size(w,&size)||history_save_size(w,&inner))return -3;if(cap!=size)return -3;
 try{const size_t start=begin_save_region(e,size);e.u(0x46534644);e.u(w->egressDemolition?108:w->productionDemolition?107:w->operationalDemolition?106:w->regionEvacuation?104:w->evacuationDemolition?103:w->resilientDemolition?102:101);e.u(inner);e.u(uint32_t(w->demolitionJobs.size()));for(const auto& v:w->demolitionJobs){e.u(v.first);e.u(v.second.recipe);e.u(v.second.uid);e.u(v.second.worker);e.u(v.second.progress);e.u(uint32_t(v.second.face));}return append_outer_save(e,start,size,inner,w,history_save);}catch(...){return -3;}
}
static DFWorld* demolition_load(const uint8_t* data,uint32_t len){
 if(!data||len<8)return nullptr;try{Reader r{data,len};if(r.u()!=0x46534644)return nullptr;auto version=r.u();if(version!=101&&version!=102&&version!=103&&version!=104&&version!=106&&version!=107&&version!=108)return history_load(data,len);
 auto inner=r.u(),count=r.u();require(count<=DFWorld::demolitionLimit&&inner>=84&&20ull+24ull*count+inner==len);Reader tail{data+len-4,4};require(tail.u()==checksum(data,len-4));Reader nested{data+16+24ull*count,inner};require(nested.u()==0x46534644);auto historyVersion=nested.u();require(historyVersion==100||historyVersion==105);
 std::unique_ptr<DFWorld> w(history_load(nested.p,inner));require(w&&w->structuralHistory);int prev=-1;std::set<uint32_t> workers;
 for(uint32_t i=0;i<count;++i){auto a=r.u(),recipe=r.u(),uid=r.u(),worker=r.u(),progress=r.u(),face=r.u();require(a<w->tiles.size()&&int(a)>prev&&recipe>=7&&recipe<=14&&uid>0&&uid<=INT_MAX&&worker<=w->dwarves.size()&&progress<DFWorld::demolitionTicks);prev=int(a);DFWorld::DemolitionJob j{int(recipe),int(uid),worker,progress,face==UINT32_MAX?-1:int(face)};require(w->demolition_identity(int(a),j));
 if(!worker)require(!progress&&face==UINT32_MAX);else{require(face<w->tiles.size()&&workers.insert(worker).second);auto ns=w->neighbors(int(a));require(std::find(ns.begin(),ns.begin()+4,int(face))!=ns.begin()+4);}
 w->demolitionJobs.emplace(int(a),j);}
 w->scheduledDemolition=true;w->resilientDemolition=version>=102;w->evacuationDemolition=version>=103;w->regionEvacuation=version==104||version==106||version==107||version==108;w->operationalDemolition=version>=106;w->productionDemolition=version>=107;w->egressDemolition=version==108;return w.release();}catch(...){return nullptr;}
}
// Envelope 109 wraps the exact previously supported canonical checkpoint.
static int32_t fatal_save_size(const DFWorld* w,uint32_t* out){
 int rc=demolition_save_size(w,out);if(rc||!w->fatalRecovery)return rc;
 if(*out>UINT32_MAX-16)return -3;*out+=16;return 0;
}
static int32_t fatal_save(const DFWorld* w,Writer& e,uint32_t cap){
 if(!w)return -1;if(!w->fatalRecovery)return demolition_save(w,e,cap);
 uint32_t size=0;if(fatal_save_size(w,&size))return -3;if(cap!=size)return -3;
 try{const size_t start=begin_save_region(e,size);e.u(0x46534644);e.u(109);e.u(size-16);return append_outer_save(e,start,size,size-16,w,demolition_save);}catch(...){return -3;}
}
static DFWorld* fatal_load(const uint8_t* data,uint32_t len){
 if(!data||len<8)return nullptr;try{Reader r{data,len};if(r.u()!=0x46534644)return nullptr;auto version=r.u();if(version!=109)return demolition_load(data,len);
 auto inner=r.u();require(inner>=84&&uint64_t(inner)+16==len);Reader tail{data+len-4,4};require(tail.u()==checksum(data,len-4));Reader nested{data+12,inner};require(nested.u()==0x46534644);auto v=nested.u();require(v>=99&&v<=108);
 std::unique_ptr<DFWorld> w(demolition_load(data+12,inner));require(w&&w->generalReconstruction&&!w->fatalRecovery);w->fatalRecovery=true;return w.release();}catch(...){return nullptr;}
}
// Envelope 110: sorted worker IDs and remaining route tiles, then canonical inner save.
static int32_t hazard_save_size(const DFWorld* w,uint32_t* out){
 int rc=fatal_save_size(w,out);if(rc||!w->hazardEvacuation)return rc;uint64_t n=uint64_t(*out)+20+(w->schedulingClosure?4:0);for(const auto& e:w->evacuationRoutes)n+=8+4ull*e.second.size();if(n>UINT32_MAX)return -3;*out=uint32_t(n);return 0;
}
static int32_t hazard_save(const DFWorld* w,Writer& e,uint32_t cap){
 if(!w)return -1;if(!w->hazardEvacuation)return fatal_save(w,e,cap);uint32_t size=0,inner=0;if(hazard_save_size(w,&size)||fatal_save_size(w,&inner))return -3;if(cap!=size)return -3;
 try{const size_t start=begin_save_region(e,size);e.u(0x46534644);e.u(w->schedulingClosure?112:w->impactRecovery?111:110);e.u(inner);e.u(uint32_t(w->evacuationRoutes.size()));if(w->schedulingClosure)e.u(uint32_t(w->hazardScanCursor));for(const auto& a:w->evacuationRoutes){e.u(a.first);e.u(uint32_t(a.second.size()));for(int t:a.second)e.u(uint32_t(t));}return append_outer_save(e,start,size,inner,w,fatal_save);}catch(...){return -3;}
}
static DFWorld* hazard_load(const uint8_t* data,uint32_t len){
 if(!data||len<8)return nullptr;try{Reader r{data,len};if(r.u()!=0x46534644)return nullptr;auto version=r.u();if(version!=110&&version!=111&&version!=112)return fatal_load(data,len);auto inner=r.u(),count=r.u();require(inner>=84&&count<=1000&&uint64_t(inner)+20+(version==112?4:0)<=len);auto cursor=version==112?r.u():UINT32_MAX;Reader tail{data+len-4,4};require(tail.u()==checksum(data,len-4));size_t offset=len-4-inner;Reader nested{data+offset,inner};require(nested.u()==0x46534644);auto v=nested.u();require(v==108||v==109);std::unique_ptr<DFWorld> w(fatal_load(data+offset,inner));require(w&&w->egressDemolition&&count<=w->dwarves.size()&&(version==110||w->fatalRecovery)&&(cursor==UINT32_MAX||cursor<w->tiles.size()));r.n=offset;uint32_t previous=0;
 for(uint32_t i=0;i<count;++i){auto id=r.u(),n=r.u();require(id>previous&&id<=w->dwarves.size()&&n>=2&&n<=DFWorld::evacuationRouteLimit);previous=id;std::vector<int> path;std::set<int> seen;for(uint32_t j=0;j<n;++j){auto t=r.u();require(t<w->tiles.size()&&seen.insert(int(t)).second);if(j){auto ns=w->neighbors(path.back());require(std::find(ns.begin(),ns.end(),int(t))!=ns.end());}path.push_back(int(t));}w->evacuationRoutes.emplace(id,std::move(path));}require(r.at==offset);w->hazardEvacuation=true;w->impactRecovery=version>=111;w->schedulingClosure=version==112;w->hazardScanCursor=cursor==UINT32_MAX?-1:int(cursor);return w.release();}catch(...){return nullptr;}
}
// Envelope 113: canonical structural envelope 112 plus a fixed-capacity energy
// lattice and environmental counters. No phases or magma are representable.
static int32_t bridge_inner_save_size(const DFWorld* w,uint32_t* out){
 int rc=hazard_save_size(w,out);if(rc||!w->coupledHeat)return rc;uint64_t size=uint64_t(*out)+152+4ull*w->tiles.size()+(w->phaseEnabled?16+4ull*w->tiles.size():0)+(w->coupledMagma?16:0)+(w->coupledStrength?20+8ull*w->thermalWeakening.size():0)+(w->coupledItemHeat?20+4ull*w->items.size():0)+(w->basaltRecovery?16+4ull*w->items.size():0)+((w->basaltImported()||w->basaltExported())?16:0)+(w->basaltProvenance?12+32ull*w->basaltTransfers.size():0)+(w->resumableThermalEgress?16+4ull*(w->thermalSeeds.size()+w->thermalPathHint.size())+8ull*w->thermalDiscovery.size():0);if(size>UINT32_MAX)return -3;*out=uint32_t(size);return 0;
}
static int32_t bridge_inner_save(const DFWorld* w,Writer& e,uint32_t cap){
 if(!w)return -1;if(!w->coupledHeat)return hazard_save(w,e,cap);uint32_t size=0,inner=0;if(bridge_inner_save_size(w,&size)||hazard_save_size(w,&inner))return -3;if(cap!=size)return -3;
 try{const size_t start=begin_save_region(e,size);e.u(0x46534644);e.u((w->basaltCustody())?(w->resumableThermalEgress?182:w->sharedThermalEgress?181:w->fairThermalEgress?180:w->basaltProvenance?179:w->basaltLogistics?178:177):w->resumableThermalEgress?123:w->sharedThermalEgress?122:w->fairThermalEgress?121:w->basaltProvenance?120:w->basaltLogistics?119:w->basaltRecovery?118:w->coupledItemHeat?117:w->coupledStrength?116:w->coupledMagma?115:w->phaseEnabled?114:113);e.u(inner);e.u(uint32_t(w->tiles.size()));e.u(uint32_t(w->thermalCursor));auto put64=[&](uint64_t v){e.u(uint32_t(v));e.u(uint32_t(v>>32));};put64(w->energyAdded);put64(w->energyRemoved);
 for(uint64_t v:{w->env.temperature_damage,w->env.magma_damage,w->env.steam_damage,w->env.drowning_damage,w->env.actual_health_lost,w->env.thermal_deaths,w->env.magma_deaths,w->env.steam_deaths,w->env.drowning_deaths,w->env.mixed_deaths,w->env.evacuation_attempts,w->env.evacuation_steps,w->env.evacuation_failures,w->env.route_invalidations})put64(v);
 if(w->phaseEnabled){put64(w->evaporated);put64(w->condensed);}if(w->coupledMagma){put64(w->magmaAdded);put64(w->magmaRemoved);}
 if(w->coupledStrength){put64(w->thermalFailures);put64(w->buriedThermalLost);e.u(uint32_t(w->thermalWeakening.size()));for(auto k:w->thermalWeakening){e.u(uint32_t(k.first));e.u(k.second);}}
 if(w->coupledItemHeat){put64(w->itemEnergyAdded);put64(w->itemEnergyRemoved);e.u(uint32_t(w->items.size()));for(const auto& v:w->items)e.u(v.enthalpy);}
 if(w->basaltRecovery){put64(w->basaltHarvested);put64(w->basaltRecycled);for(const auto& v:w->items)e.u(v.basaltUnits);if(w->basaltImported()||w->basaltExported()){put64(w->basaltImported());put64(w->basaltExported());}}
 if(w->basaltProvenance){put64(w->basaltTransferTotal);e.u(uint32_t(w->basaltTransfers.size()));for(size_t i=0;i<w->basaltTransfers.size();++i)for(uint32_t v:w->basalt_transfer_at(i))e.u(v);}
 if(w->resumableThermalEgress){e.u(uint32_t(w->thermalSeeds.size()));e.u(uint32_t(w->thermalDiscovery.size()));e.u(uint32_t(w->thermalDiscoveryHead));e.u(uint32_t(w->thermalPathHint.size()));for(int a:w->thermalSeeds)e.u(uint32_t(a));for(size_t i=0;i<w->thermalDiscovery.size();++i){e.u(uint32_t(w->thermalDiscovery[i]));e.u(uint32_t(w->thermalDiscoveryParents[i]));}for(int a:w->thermalPathHint)e.u(uint32_t(a));}
 for(size_t a=0;a<w->heat.size();++a)e.u(w->heat[a]);if(w->phaseEnabled)for(size_t a=0;a<w->steam.size();++a)e.u(w->steam[a]|(w->coupledMagma?(uint32_t(w->magma[a])<<3)|(uint32_t(w->rock[a])<<6):0));return append_outer_save(e,start,size,inner,w,hazard_save);}catch(...){return -3;}
}
static int32_t overload_inner_save_size(const DFWorld* w,uint32_t* out){
 int rc=bridge_inner_save_size(w,out);if(rc||(w->bridgePlans.empty()&&!w->automaticBridgeSpans))return rc;
 uint64_t n=uint64_t(*out)+20+(w->concurrentTerrainRecovery?80ull:0ull)+(w->globalStairReservations?64ull:0ull)+(w->fairGoalRecovery?12ull:0ull)+(w->pinnedGoalRecovery?4ull:0ull)+(w->geologicalDegradation?4ull+8ull*w->geologicalDamage.size():0ull)+(w->transitTerrainRecovery?16ull:0ull)+(w->stagedTerrainRecovery?4ull:0ull)+(w->turningTerrainRecovery?16ull:0ull)+(w->naturalStairRecovery?4ull+4ull*w->naturalStairs.size():0ull)+(w->terrainAccessRecovery?28ull:0ull)+(w->gravityMaterialDelivery?12ull:0ull)+(w->managedSalvageProjects?28ull:0ull)+(w->accessReassignment?24ull:0ull)+(w->clearanceLifecycle?4ull+(w->perProjectClearance?8ull:4ull)*w->autonomousClearance.size():0ull)+(w->bridgeIntent.empty()&&!w->automaticSalvageAccess?8ull:12ull)*w->bridgePlans.size();if(n>UINT32_MAX)return -3;*out=uint32_t(n);return 0;
}
static int32_t overload_inner_save(const DFWorld* w,Writer& e,uint32_t cap){
 if(!w)return -1;if(w->bridgePlans.empty()&&!w->automaticBridgeSpans)return bridge_inner_save(w,e,cap);
 uint32_t size=0,inner=0;if(overload_inner_save_size(w,&size)||bridge_inner_save_size(w,&inner))return -3;if(cap!=size)return -3;
 try{const size_t start=begin_save_region(e,size);e.u(0x46534644);e.u(w->recoveryLiveness?170:w->crossLevelRecovery?169:w->concurrentDisasterRecovery?168:w->concurrentTopologyRecovery?167:w->concurrentTerrainRecovery?166:w->globalStairReservations?165:w->fairGoalRecovery?164:w->deepDescentRecovery?163:w->pinnedGoalRecovery?162:w->mixedDirectionRecovery?161:w->saturatedHorizontalRecovery?160:w->multistageDownwardRecovery?159:w->capacityAwareTerrainRecovery?158:w->downwardTerrainRecovery?157:w->geologicalDegradation?156:w->generalizedFrontierRecovery?155:w->frontierTerrainRecovery?154:w->transitTerrainRecovery?153:w->dynamicTerrainRecovery?152:w->stagedTerrainRecovery?151:w->exclusiveTerrainRecovery?150:w->turningTerrainRecovery?149:w->corridorTerrainRecovery?148:w->naturalStairRecovery?147:w->terrainAccessRecovery?146:w->hardenedDeckRecovery?145:w->dependencyDeckRecovery?144:w->saturatedStairRecovery?143:w->gravityMaterialDelivery?142:w->bottomUpRecovery?141:w->crossClaimRecovery?140:w->componentBridgeRecovery?139:w->survivableBridgeRecovery?138:w->fairClearanceRecovery?137:w->exhaustionRecovery?136:w->perProjectClearance?135:w->clearanceLifecycle?134:w->accessReassignment?133:w->clearanceAwareRecovery?132:w->cascadingBridgeRecovery?131:w->transactionalSupportSalvage?130:w->resilientSalvageProjects?129:w->managedSalvageProjects?128:w->automaticSalvageAccess?127:!w->bridgeIntent.empty()?126:w->automaticBridgeSpans?125:124);e.u(inner);e.u(uint32_t(w->bridgePlans.size()));for(auto p:w->bridgePlans){e.u(uint32_t(p.first));e.u(uint32_t(p.second));if(!w->bridgeIntent.empty()||w->automaticSalvageAccess)e.u(uint32_t(w->bridge_intent(p.first)));}
  if(w->managedSalvageProjects){const auto& p=w->salvageProject;for(int v:{p.lower,p.first,p.second,p.kit1,p.kit2,p.span,w->salvageCursor})e.u(uint32_t(v));}
  if(w->accessReassignment)for(auto h:w->cancelledAccessHauls){e.u(uint32_t(h.kit));e.u(uint32_t(h.worker));e.u(h.tick);}
  if(w->clearanceLifecycle){e.u(uint32_t(w->autonomousClearance.size()));for(int a:w->autonomousClearance){e.u(uint32_t(a));if(w->perProjectClearance)e.u(uint32_t(w->clearanceOwners.at(a)));}}
  if(w->gravityMaterialDelivery){e.u(uint32_t(w->deliveryKit));e.u(uint32_t(w->deliveryShaft));e.u(uint32_t(w->deliveryTemporaryStage));}
  if(w->terrainAccessRecovery){const auto& q=w->terrainAccessDig;for(int v:{q.wall,q.face,q.far,q.kit1,q.kit2,q.worker,q.progress})e.u(uint32_t(v));}
  if(w->turningTerrainRecovery)for(int a:w->terrainAccessDig.route)e.u(uint32_t(a));
  if(w->stagedTerrainRecovery)e.u(w->terrainAccessDig.upward);
  if(w->transitTerrainRecovery)for(int a:w->terrainAccessDig.faces)e.u(uint32_t(a));
  if(w->pinnedGoalRecovery)e.u(uint32_t(w->pinnedTerrainKit));
  if(w->fairGoalRecovery){e.u(uint32_t(w->deferredTerrainKit));e.u(w->terrainGoalMisses);e.u(w->deferredTerrainSearches);}
  if(w->globalStairReservations)for(auto n:w->stairClaims)e.u(n);
  if(w->concurrentTerrainRecovery){const auto& q=w->secondaryTerrainDig;for(int v:{q.wall,q.face,q.far,q.kit1,q.kit2,q.worker,q.progress})e.u(uint32_t(v));for(int v:q.route)e.u(uint32_t(v));e.u(q.upward);for(int v:q.faces)e.u(uint32_t(v));e.u(uint32_t(w->secondaryPinnedKit));e.u(uint32_t(w->secondaryDeferredKit));e.u(w->secondaryMisses);e.u(w->secondarySearches);}
 if(w->naturalStairRecovery){e.u(uint32_t(w->naturalStairs.size()));for(int a:w->naturalStairs)e.u(uint32_t(a));}
  if(w->geologicalDegradation){e.u(uint32_t(w->geologicalDamage.size()));for(auto d:w->geologicalDamage){e.u(uint32_t(d.first));e.u(d.second);}}
  return append_outer_save(e,start,size,inner,w,bridge_inner_save);
 }catch(...){return -3;}
}
// Optional wrappers are canonical: 172 outside 171, never the reverse.
// Disabled worlds retain the exact legacy byte representation.
static int32_t automatic_overload_save_size(const DFWorld* w,uint32_t* out){
 int rc=overload_inner_save_size(w,out);if(rc||!w->automaticOverload)return rc;
 if(*out>UINT32_MAX-16u)return -3;*out+=16;return 0;
}
static int32_t automatic_overload_save(const DFWorld* w,Writer& e,uint32_t cap){
 if(!w)return -1;if(!w->automaticOverload)return overload_inner_save(w,e,cap);
 uint32_t size=0;if(automatic_overload_save_size(w,&size))return -3;if(cap!=size)return -3;
 try{const size_t start=begin_save_region(e,size);e.u(0x46534644);e.u(171);e.u(size-16);
  return append_outer_save(e,start,size,size-16,w,overload_inner_save);
 }catch(...){return -3;}
}
static int32_t strict_repair_save_size(const DFWorld* w,uint32_t* out){
 int rc=automatic_overload_save_size(w,out);if(rc||!w->strictRepairClaims)return rc;
 if(*out>UINT32_MAX-16u)return -3;*out+=16;return 0;
}
int32_t DF_CALL df_save_size(const DFWorld* w,uint32_t* out){
 int rc=strict_repair_save_size(w,out);if(rc||!w->constructionProjects)return rc;
 uint64_t n=uint64_t(*out)+20+4ull*w->constructionProjects->encoded_words();
 if(w->sharedStaging)n+=4+4ull*w->sharedStaging->encoded_words();
 if(w->automaticSharedScheduler.period){
  if(!w->sharedStaging||!w->automaticSharedScheduler.valid(w->s.tick))return -3;
  n+=20;
 }
 if(n>UINT32_MAX)return -3;*out=uint32_t(n);return 0;
}
static int32_t strict_repair_save(const DFWorld* w,Writer& e,uint32_t cap){
 if(!w)return -1;if(!w->strictRepairClaims)return automatic_overload_save(w,e,cap);
 uint32_t size=0;if(strict_repair_save_size(w,&size))return -3;if(cap!=size)return -3;
 try{const size_t start=begin_save_region(e,size);e.u(0x46534644);e.u(172);e.u(size-16);
  return append_outer_save(e,start,size,size-16,w,automatic_overload_save);
 }catch(...){return -3;}
}
int32_t DF_CALL df_save(const DFWorld* w,uint8_t* out,uint32_t cap){
 if(!w||!out)return -1;
 uint32_t size=0,inner=0;if(df_save_size(w,&size))return -3;if(cap<size)return -1;
 try{
  Writer e;e.b.reserve(size);e.limit=size;int rc=0;
  if(!w->constructionProjects)rc=strict_repair_save(w,e,size);
  else{
  if(strict_repair_save_size(w,&inner))return -3;
  auto words=w->constructionProjects->encode();
  const auto& policy=w->automaticSharedScheduler;
  e.u(0x46534644);e.u(policy.period?(policy.lifecycle?176:175):w->sharedStaging?174:173);e.u(inner);e.u(uint32_t(words.size()));
  std::vector<uint32_t> shared;if(w->sharedStaging){shared=w->sharedStaging->encode();e.u(uint32_t(shared.size()));}
  if(policy.period){e.u(policy.epoch);e.u(policy.period);e.u(policy.initial);e.u(policy.ceiling);e.u(policy.credit);}
  for(auto v:words)e.u(v);for(auto v:shared)e.u(v);
  rc=append_outer_save(e,0,size,inner,w,strict_repair_save);
  }
  if(rc)return rc;if(e.b.size()!=size)return -3;
  std::copy(e.b.begin(),e.b.end(),out);return 0;
 }catch(...){return -3;}
}
DFWorld* DF_CALL df_load(const uint8_t* data,uint32_t len){
 if(!data||len<8)return nullptr;try{Reader r{data,len};require(r.u()==0x46534644);auto version=r.u();
 if(version==174||version==175||version==176){
  require(!bridgeLoadPlans&&!strictTerrainLoad);auto inner=r.u(),count=r.u(),sharedCount=r.u();
  require(inner>=84&&count>=4&&count<=4+256*5+2*4096+256*64&&sharedCount>=4&&sharedCount<=4+7*4096&&uint64_t(inner)+(version>=175?44:24)+4ull*(count+sharedCount)==len);
  Reader tail{data+len-4,4};require(tail.u()==checksum(data,len-4));
  AutomaticSharedScheduler policy;
  if(version>=175){
   policy.epoch=r.u();policy.period=r.u();policy.initial=r.u();policy.ceiling=r.u();policy.credit=r.u();
   policy.lifecycle=version==176;
   require(policy.period&&policy.valid(UINT32_MAX));
  }
  std::vector<uint32_t> words,shared;words.reserve(count);shared.reserve(sharedCount);
  for(uint32_t i=0;i<count;++i)words.push_back(r.u());for(uint32_t i=0;i<sharedCount;++i)shared.push_back(r.u());
  Reader nested{data+r.at,inner};require(nested.u()==0x46534644&&nested.u()==172);
  std::unique_ptr<DFWorld> w(df_load(data+r.at,inner));require(w&&w->strictRepairClaims&&!w->constructionProjects&&!w->sharedStaging);
  auto projects=fortress::ConstructionProjects::decode(words,uint32_t(w->tiles.size()));
  auto requests=fortress::SharedStagingRequests::decode(shared,uint32_t(w->tiles.size()));
  w->constructionProjects=std::make_unique<fortress::ConstructionProjects>(std::move(projects));
  w->sharedStaging=std::make_unique<fortress::SharedStagingRequests>(std::move(requests));
  require(policy.valid(w->s.tick)&&(!policy.period||(w->graphSupport&&w->foundationSupport)));
  w->automaticSharedScheduler=policy;
  require(w->project_members_valid()&&w->audit_logistics());return w.release();
 }
 if(version==173){
  require(!bridgeLoadPlans&&!strictTerrainLoad);auto inner=r.u(),count=r.u();
  require(inner>=84&&count>=4&&count<=4+256*5+2*4096+256*64&&uint64_t(inner)+20+4ull*count==len);
  Reader tail{data+len-4,4};require(tail.u()==checksum(data,len-4));
  std::vector<uint32_t> words;words.reserve(count);for(uint32_t i=0;i<count;++i)words.push_back(r.u());
  Reader nested{data+r.at,inner};require(nested.u()==0x46534644&&nested.u()==172);
  std::unique_ptr<DFWorld> w(df_load(data+r.at,inner));require(w&&w->strictRepairClaims&&!w->constructionProjects);
  auto registry=fortress::ConstructionProjects::decode(words,uint32_t(w->tiles.size()));
  for(const auto& e:registry.records())require(e.second.targets.size()<=32);
  w->constructionProjects=std::make_unique<fortress::ConstructionProjects>(std::move(registry));
  require(w->project_members_valid()&&w->audit_logistics());return w.release();
 }
 if(version==172){
  require(!bridgeLoadPlans);auto inner=r.u();require(inner>=84&&uint64_t(inner)+16==len);
  Reader tail{data+len-4,4};require(tail.u()==checksum(data,len-4));
  Reader nested{data+r.at,inner};require(nested.u()==0x46534644&&nested.u()<172);
  // Inner envelope validates terrain records before the outer flag is set.
  // Scope authorization to this decode only; legacy envelopes cannot opt in.
  require(!strictTerrainLoad);struct StrictLoadScope{StrictLoadScope(){strictTerrainLoad=true;}~StrictLoadScope(){strictTerrainLoad=false;}} strictScope;
  std::unique_ptr<DFWorld> w(df_load(data+r.at,inner));require(w&&!w->strictRepairClaims);
  w->strictRepairClaims=true;require(w->strict_repair_claims_valid()&&w->audit_logistics());return w.release();
 }
 if(version==171){
  require(!bridgeLoadPlans);auto inner=r.u();require(inner>=84&&uint64_t(inner)+16==len);
  Reader tail{data+len-4,4};require(tail.u()==checksum(data,len-4));
  Reader nested{data+r.at,inner};require(nested.u()==0x46534644&&nested.u()<171);
  std::unique_ptr<DFWorld> w(df_load(data+r.at,inner));require(w&&!w->automaticOverload&&!w->strictRepairClaims&&overload_mode(w.get()));
  w->automaticOverload=true;return w.release();
 }
 if(version==124||version==125||version==126||version==127||version==128||version==129||version==130||version==131||version==132||version==133||version==134||version==135||version==136||version==137||version==138||version==139||version==140||version==141||version==142||version==143||version==144||version==145||version==146||version==147||version==148||version==149||version==150||version==151||version==152||version==153||version==154||version==155||version==156||version==157||version==158||version==159||version==160||version==161||version==162||version==163||version==164||version==165||version==166||version==167||version==168||version==169||version==170){require(!bridgeLoadPlans);auto inner=r.u(),count=r.u();require((version==125||version>=127||count>0)&&count<=DFWorld::bridgePlanLimit&&inner>=84&&uint64_t(inner)+20+(version>=128?28ull:0ull)+(version>=133?24ull:0ull)+(version>=126?12ull:8ull)*count+(version>=134?4ull:0ull)+(version>=142?12ull:0ull)+(version>=146?28ull:0ull)<=len);Reader tail{data+len-4,4};require(tail.u()==checksum(data,len-4));
  std::map<int,int> plans,intents;int prev=-1;for(uint32_t i=0;i<count;++i){auto a=r.u(),b=r.u();require(a<=INT_MAX&&b<=INT_MAX&&int(a)>prev&&a<b);prev=int(a);plans.emplace(int(a),int(b));if(version>=126){auto state=r.u();require(state<=2);if(state)intents.emplace(int(a),int(state));}}
  DFWorld::SalvageProject project;int cursor=-1;if(version>=128){for(int* v:{&project.lower,&project.first,&project.second,&project.kit1,&project.kit2,&project.span,&cursor}){auto n=r.u();require(n==UINT32_MAX||n<=INT_MAX);*v=n==UINT32_MAX?-1:int(n);}}
  std::array<DFWorld::CancelledAccessHaul,2> hints{};if(version>=133)for(auto& h:hints){auto k=r.u(),v=r.u();require((k==UINT32_MAX||k<=INT_MAX)&&v<=INT_MAX);h={k==UINT32_MAX?-1:int(k),int(v),r.u()};}
  std::set<int> clearance;std::map<int,int> owners;if(version>=134){auto n=r.u();require(n<=DFWorld::clearancePileLimit);uint64_t minimum=uint64_t(r.at)+(version>=135?8ull:4ull)*n+inner+4+(version>=142?12ull:0ull)+(version>=146?28ull:0ull);require(version>=147?minimum+4<=len:minimum==len);int previous=-1;for(uint32_t i=0;i<n;++i){auto a=r.u();require(a<=INT_MAX&&int(a)>previous);previous=int(a);clearance.insert(previous);if(version>=135){auto owner=r.u();require(owner==UINT32_MAX||owner<=INT_MAX);owners.emplace(previous,owner==UINT32_MAX?-1:int(owner));}}}
  int deliveryKit=-1,deliveryShaft=-1,deliveryTemporaryStage=-1;if(version>=142)for(int* v:{&deliveryKit,&deliveryShaft,&deliveryTemporaryStage}){auto n=r.u();require(n==UINT32_MAX||n<=INT_MAX);*v=n==UINT32_MAX?-1:int(n);}
  DFWorld::TerrainAccessDig terrainDig;if(version>=146)for(int* v:{&terrainDig.wall,&terrainDig.face,&terrainDig.far,&terrainDig.kit1,&terrainDig.kit2,&terrainDig.worker,&terrainDig.progress}){auto n=r.u();require(n==UINT32_MAX||n<=INT_MAX);*v=n==UINT32_MAX?-1:int(n);}
  if(version>=149)for(int& a:terrainDig.route){auto n=r.u();require(n==UINT32_MAX||n<=INT_MAX);a=n==UINT32_MAX?-1:int(n);}
  if(version>=151){terrainDig.upward=r.u();require(terrainDig.upward<=(version>=161?1007u:version>=159?16u:15u));}
  if(version>=153)for(int& a:terrainDig.faces){auto n=r.u();require(n==UINT32_MAX||n<=INT_MAX);a=n==UINT32_MAX?-1:int(n);}
  int pinnedKit=-1;if(version>=162){auto n=r.u();require(n==UINT32_MAX||n<=INT_MAX);pinnedKit=n==UINT32_MAX?-1:int(n);}
  int deferredKit=-1;unsigned goalMisses=0,deferredSearches=0;if(version>=164){auto n=r.u();require(n==UINT32_MAX||n<=INT_MAX);deferredKit=n==UINT32_MAX?-1:int(n);goalMisses=r.u();deferredSearches=r.u();}
  std::array<uint32_t,DFWorld::naturalStairLimit> claims{};if(version>=165)for(auto& n:claims){n=r.u();require(n<=4);}
  DFWorld::TerrainAccessDig secondary;int secondaryPin=-1,secondaryDeferred=-1;unsigned secondaryMisses=0,secondarySearches=0;
  if(version>=166){auto word=[&](){auto n=r.u();require(n==UINT32_MAX||n<=INT_MAX);return n==UINT32_MAX?-1:int(n);};for(int* v:{&secondary.wall,&secondary.face,&secondary.far,&secondary.kit1,&secondary.kit2,&secondary.worker,&secondary.progress})*v=word();for(int& v:secondary.route)v=word();secondary.upward=r.u();require(secondary.upward<=1007u);for(int& v:secondary.faces)v=word();secondaryPin=word();secondaryDeferred=word();secondaryMisses=r.u();secondarySearches=r.u();}
  std::set<int> natural;if(version>=147){auto n=r.u();require(n<=DFWorld::naturalStairLimit&&uint64_t(r.at)+4ull*n+inner+4+(version>=156?4ull:0ull)<=len);int prev=-1;for(uint32_t j=0;j<n;++j){auto a=r.u();require(a<=INT_MAX&&int(a)>prev);prev=int(a);natural.insert(prev);}}
  std::map<int,uint32_t> geo;if(version>=156){auto n=r.u();require(n<=natural.size()&&uint64_t(r.at)+8ull*n+inner+4==len);int prev=-1;for(uint32_t j=0;j<n;++j){auto a=r.u(),d=r.u();require(a<=INT_MAX&&int(a)>prev&&natural.count(int(a))&&d>0&&d<DFWorld::geologicalDamageLimit);prev=int(a);geo.emplace(prev,d);}}
  require(uint64_t(r.at)+inner+4==len);require(version!=126||!intents.empty());BridgeLoadScope scope(&plans,version>=125,version>=127,version>=135,version>=141,version>=147?&natural:nullptr);std::unique_ptr<DFWorld> w(df_load(data+r.at,inner));require(w&&w->bridgePlans==plans&&w->graphSupport&&w->surfaceDebris&&w->dynamicConstructionStaging&&w->structuralNutrition);
  for(auto e:w->constructionTargets){auto j=w->structuralWorkshops.find(e.first);require(j!=w->structuralWorkshops.end());if(w->bridge_span(e.second).first>=0)require(j->second.recipe==13&&w->bridge_stage(e.second,e.first));if(w->bridge_span(e.first).first>=0)require(j->second.recipe==13&&w->bridge_stage(e.second,e.first)&&w->bridge_span(e.second).first>=0);}
  for(int a:w->structuralStockpiles)if(w->bridge_span(a).first>=0)require(w->constructionTargets.count(a)&&w->structuralWorkshops.at(a).recipe==13);
  if(version>=127)require(w->generalReconstruction&&w->staircaseSupport);w->managedSalvageProjects=version>=128;w->resilientSalvageProjects=version>=129;w->transactionalSupportSalvage=version>=130;w->cascadingBridgeRecovery=version>=131;w->clearanceAwareRecovery=version>=132;w->accessReassignment=version>=133;w->cancelledAccessHauls=hints;for(auto h:hints)require(h.kit<0?(h.worker==0&&h.tick==0):(h.kit<int(w->items.size())&&w->items[h.kit].type==4&&h.worker>0&&h.worker<=int(w->dwarves.size())&&h.tick<=w->s.tick));w->salvageProject=project;w->salvageCursor=cursor;require(w->salvage_project_valid());for(auto i:intents)if(i.second==2)require(!w->bridge_pending(i.first,plans.at(i.first)));w->bridgeIntent=std::move(intents);w->clearanceLifecycle=version>=134;w->autonomousClearance=std::move(clearance);w->perProjectClearance=version>=135;w->exhaustionRecovery=version>=136;w->fairClearanceRecovery=version>=137;w->survivableBridgeRecovery=version>=138;w->componentBridgeRecovery=version>=139;w->crossClaimRecovery=version>=140;w->bottomUpRecovery=version>=141;w->gravityMaterialDelivery=version>=142;w->saturatedStairRecovery=version>=143;w->dependencyDeckRecovery=version>=144;w->hardenedDeckRecovery=version>=145;w->terrainAccessRecovery=version>=146;w->naturalStairRecovery=version>=147;w->corridorTerrainRecovery=version>=148;w->turningTerrainRecovery=version>=149;w->exclusiveTerrainRecovery=version>=150;w->stagedTerrainRecovery=version>=151;w->dynamicTerrainRecovery=version>=152;w->transitTerrainRecovery=version>=153;w->frontierTerrainRecovery=version>=154;w->generalizedFrontierRecovery=version>=155;w->geologicalDegradation=version>=156;w->downwardTerrainRecovery=version>=157;w->capacityAwareTerrainRecovery=version>=158;w->multistageDownwardRecovery=version>=159;w->saturatedHorizontalRecovery=version>=160;w->mixedDirectionRecovery=version>=161;w->pinnedGoalRecovery=version>=162;w->deepDescentRecovery=version>=163;w->fairGoalRecovery=version>=164;w->globalStairReservations=version>=165;w->concurrentTerrainRecovery=version>=166;w->concurrentTopologyRecovery=version>=167;w->concurrentDisasterRecovery=version>=168;w->crossLevelRecovery=version>=169;w->recoveryLiveness=version>=170;w->secondaryTerrainDig=secondary;w->secondaryPinnedKit=secondaryPin;w->secondaryDeferredKit=secondaryDeferred;w->secondaryMisses=secondaryMisses;w->secondarySearches=secondarySearches;w->stairClaims=claims;w->pinnedTerrainKit=pinnedKit;w->deferredTerrainKit=deferredKit;w->terrainGoalMisses=goalMisses;w->deferredTerrainSearches=deferredSearches;require(!w->geologicalDegradation||(w->coupledHeat&&w->phaseEnabled));w->geologicalDamage=std::move(geo);w->naturalStairs=std::move(natural);require(w->natural_stairs_valid());w->terrainAccessDig=terrainDig;w->strictRepairClaims=strictTerrainLoad;require(w->terrain_access_record_valid());w->strictRepairClaims=false;w->deliveryKit=deliveryKit;w->deliveryShaft=deliveryShaft;w->deliveryTemporaryStage=deliveryTemporaryStage;require(w->gravity_delivery_valid()&&(!w->gravityMaterialDelivery||w->surfaceGravity));require(!w->survivableBridgeRecovery||w->structuralNutritionReservations);w->clearanceOwners=std::move(owners);require(w->clearance_ownership_valid()&&w->gravity_delivery_valid());
  return w.release();
 }
 if(version!=113&&version!=114&&version!=115&&version!=116&&version!=117&&version!=118&&version!=119&&version!=120&&version!=121&&version!=122&&version!=123&&(version<177||version>182))return hazard_load(data,len);bool custody=version>=177;if(custody)version-=59;bool basalt=version>=118,itemHeat=version>=117,strength=version>=116,melt=version>=115,phase=version>=114;auto inner=r.u(),count=r.u(),cursor=r.u();require(count<=4194304&&inner>=84&&uint64_t(inner)+152+4ull*count+(phase?16+4ull*count:0)+(melt?16:0)<=len&&(cursor==UINT32_MAX||cursor<count));Reader tail{data+len-4,4};require(tail.u()==checksum(data,len-4));auto read64=[&](){uint64_t v=r.u();return v|(uint64_t(r.u())<<32);};auto added=read64(),removed=read64();DFEnvironmentalStats env{};
 for(uint64_t* v:{&env.temperature_damage,&env.magma_damage,&env.steam_damage,&env.drowning_damage,&env.actual_health_lost,&env.thermal_deaths,&env.magma_deaths,&env.steam_deaths,&env.drowning_deaths,&env.mixed_deaths,&env.evacuation_attempts,&env.evacuation_steps,&env.evacuation_failures,&env.route_invalidations})*v=read64();
 require((melt||(!env.magma_damage&&!env.magma_deaths))&&(phase||(!env.steam_damage&&!env.steam_deaths))&&env.evacuation_steps<=env.evacuation_attempts&&env.evacuation_failures==env.evacuation_attempts-env.evacuation_steps);
 uint64_t evaporated=0,condensed=0;if(phase){evaporated=read64();condensed=read64();require(evaporated>=condensed);}
 uint64_t magmaAdded=0,magmaRemoved=0;if(melt){magmaAdded=read64();magmaRemoved=read64();require(magmaAdded>=magmaRemoved);}
 uint64_t failures=0,buriedHeatLost=0;std::map<int,uint32_t> weakening;
 if(strength){failures=read64();buriedHeatLost=read64();auto n=r.u();require(n<=DFWorld::maxItems&&uint64_t(r.at)+8ull*n+(phase?8ull:4ull)*count+inner+4<=len);int previous=-1;
 for(uint32_t i=0;i<n;++i){auto slot=r.u(),dose=r.u();require(slot<=INT_MAX&&int(slot)>previous&&dose>0&&dose<DFWorld::thermalStrengthLimit);previous=int(slot);weakening.emplace(previous,dose);}}
 uint64_t itemAdded=0,itemRemoved=0;std::vector<uint32_t> enthalpies;
 if(itemHeat){itemAdded=read64();itemRemoved=read64();auto n=r.u();require(n<=DFWorld::maxItems&&uint64_t(r.at)+4ull*n+(basalt?16+4ull*n:0)+(phase?8ull:4ull)*count+inner+4+(custody?16:0)+(version>=120?12:0)<=len);enthalpies.reserve(n);uint64_t total=0;for(uint32_t i=0;i<n;++i){auto e=r.u();require(e<=DFWorld::maxItemEnthalpy);enthalpies.push_back(e);total+=e;}require(itemAdded>=itemRemoved&&itemAdded-itemRemoved==total);}
 uint64_t recoveredRock=0,recycledRock=0,importedRock=0,exportedRock=0;std::vector<uint8_t> rockUnits;if(basalt){recoveredRock=read64();recycledRock=read64();for(size_t i=0;i<enthalpies.size();++i){auto u=r.u();require(u<=7);rockUnits.push_back(uint8_t(u));}if(custody){importedRock=read64();exportedRock=read64();require(importedRock||exportedRock);}}
 uint64_t transferTotal=0;std::vector<DFWorld::BasaltTransfer> transfers;if(version>=120&&version<=123){transferTotal=read64();auto n=r.u();require(n==std::min<uint64_t>(DFWorld::basaltTransferLimit,transferTotal)&&uint64_t(r.at)+32ull*n+(phase?8ull:4ull)*count+inner+4<=len);transfers.resize(n);for(auto& e:transfers)for(auto& v:e)v=r.u();}
 std::vector<int> thermalSeeds,thermalDiscovery,thermalParents,thermalHint;std::set<int> thermalSeen;uint32_t thermalHead=0;
 if(version==123){auto ns=r.u(),nd=r.u();thermalHead=r.u();auto np=r.u();require(ns<=DFWorld::thermalSeedLimit&&nd<=DFWorld::thermalDiscoveryLimit&&np<=DFWorld::thermalDiscoveryLimit&&(nd?thermalHead<nd:thermalHead==0)&&uint64_t(r.at)+4ull*(ns+np)+8ull*nd+(phase?8ull:4ull)*count+inner+4==len);
  std::set<int> seeds;for(uint32_t i=0;i<ns;++i){auto a=r.u();require(a<count&&seeds.insert(int(a)).second);thermalSeeds.push_back(int(a));}
  for(uint32_t i=0;i<nd;++i){auto a=r.u(),p=r.u();require(a<count&&thermalSeen.insert(int(a)).second&&(i?p<i&&p<=thermalHead:p==UINT32_MAX));thermalDiscovery.push_back(int(a));thermalParents.push_back(i?int(p):-1);}
  std::set<int> hintSeen;for(uint32_t i=0;i<np;++i){auto a=r.u();require(a<count&&hintSeen.insert(int(a)).second);thermalHint.push_back(int(a));}
 }
 size_t offset=r.at+(phase?8ull:4ull)*count;require(uint64_t(offset)+inner+4==len);Reader nested{data+offset,inner};require(nested.u()==0x46534644&&nested.u()==112);std::unique_ptr<DFWorld> w(hazard_load(data+offset,inner));require(w&&w->schedulingClosure&&w->populatedStructural&&w->unrestrictedFluid&&!w->thermalEnabled&&w->tiles.size()==count);
 w->heat.resize(count);w->magma.assign(count,0);w->steam.assign(count,0);w->coupledHot.resize(count);w->coupledMagma=melt;w->coupledStrength=strength;w->coupledItemHeat=itemHeat;if(itemHeat){require(enthalpies.size()==w->items.size());auto sites=w->item_heat_sites();for(size_t i=0;i<sites.size();++i){require(sites[i]>=0||!enthalpies[i]);w->items[i].enthalpy=enthalpies[i];}w->itemEnergyAdded=itemAdded;w->itemEnergyRemoved=itemRemoved;}if(basalt){w->basaltLogistics=version>=119&&version<=123;w->basaltProvenance=version>=120&&version<=123;w->fairThermalEgress=version>=121&&version<=123;w->sharedThermalEgress=version>=122&&version<=123;w->resumableThermalEgress=version==123;w->thermalSeeds=std::move(thermalSeeds);w->thermalDiscovery=std::move(thermalDiscovery);w->thermalDiscoveryParents=std::move(thermalParents);w->thermalPathHint=std::move(thermalHint);for(size_t i=1;i<w->thermalDiscovery.size();++i){auto ns=w->neighbors(w->thermalDiscovery[i]);require(std::find(ns.begin(),ns.end(),w->thermalDiscovery[size_t(w->thermalDiscoveryParents[i])])!=ns.end());}for(size_t i=1;i<w->thermalPathHint.size();++i){auto ns=w->neighbors(w->thermalPathHint[i]);require(std::find(ns.begin(),ns.end(),w->thermalPathHint[i-1])!=ns.end());}w->thermalDiscoverySeen=std::move(thermalSeen);w->thermalDiscoveryHead=thermalHead;w->basaltTransferTotal=transferTotal;w->basaltTransfers.restore(std::move(transfers),importedRock,exportedRock);w->basaltRecovery=true;w->basaltHarvested=recoveredRock;w->basaltRecycled=recycledRock;for(size_t i=0;i<rockUnits.size();++i)w->items[i].basaltUnits=rockUnits[i];w->rebuild_accessible_items();}w->thermalFailures=failures;w->buriedThermalLost=buriedHeatLost;
 require(buriedHeatLost<=env.actual_health_lost&&buriedHeatLost<=uint64_t(w->s.tick)*w->dwarves.size()*10000&&failures<=uint64_t(w->s.tick)*w->items.size());for(auto k:weakening)require(size_t(k.first)<w->items.size()&&w->items[k.first].type==4);w->thermalWeakening=std::move(weakening);w->magmaAdded=magmaAdded;w->magmaRemoved=magmaRemoved;w->coupledHeat=w->thermalEnabled=w->thermalHazards=w->safeThermalRoutes=w->telemetry=true;w->thermalCursor=cursor==UINT32_MAX?-1:int(cursor);w->energyAdded=added;w->energyRemoved=removed;w->env=env;
 for(uint32_t a=0;a<count;++a){auto v=r.u();require(v<=DFWorld::maxThermalEnergy);w->heat[a]=v;w->thermalEnergy+=v;}
 if(phase){w->rock.assign(count,0);w->phaseEnabled=w->vaporTransport=true;w->evaporated=evaporated;w->condensed=condensed;uint64_t vapor=0;for(uint32_t a=0;a<count;++a){auto v=r.u();require(v<=(melt?511u:7u));auto st=v&7u,ma=(v>>3)&7u,ro=v>>6;const auto& tile=w->tiles[a];
  require(ma+ro+uint32_t(tile.water)<=7&&w->heat[a]>=800u*st+400u*ma);
  require((!st&&!ma)||w->water_cell(int(a)));require(!ro||w->water_cell(int(a))||(ro==7&&!st&&!ma&&!tile.water&&tile.material==1&&tile.hardness==8&&!tile.ore&&!tile.stairs));
  w->steam[a]=uint8_t(st);w->magma[a]=uint8_t(ma);w->rock[a]=uint8_t(ro);vapor+=st;w->magmaVolume+=ma;w->rockVolume+=ro;}
  require(vapor==evaporated-condensed&&w->waterAdded>=condensed&&w->waterRemoved>=evaporated);require(magmaAdded-magmaRemoved==w->magmaVolume&&magmaRemoved>=w->rockVolume);}
 require(r.at==offset);for(uint32_t a=0;a<count;++a){if(w->heat[a]!=DFWorld::ambientEnergy||(phase&&(w->tiles[a].water||w->steam[a]||w->magma[a]||w->rock[a])))w->thermalActive.insert(int(a));w->coupledHot[a]=uint8_t(w->unsafe_heat(int(a)));}
 uint64_t base=uint64_t(count)*DFWorld::ambientEnergy;require(added<=UINT64_MAX-base&&base+added>=removed&&base+added-removed==w->thermalEnergy&&w->audit_item_heat());return w.release();}catch(...){return nullptr;}
}
int32_t DF_CALL df_copy_chunk(const DFWorld* w,int32_t cx,int32_t cy,int32_t cz,DFTile* out,int32_t cap){if(!w||!out||cx<0||cy<0||cz<0||cx>=w->tiles.nx||cy>=w->tiles.ny||cz>=w->tiles.nz||cap<4096)return -1;const auto& chunk=*w->tiles.chunks[(cz*w->tiles.ny+cy)*w->tiles.nx+cx];std::copy(chunk.begin(),chunk.end(),out);return 4096;}

DFWorld* DF_CALL df_create(const DFConfig* c){if(!c||c->width<4||c->height<4||c->levels<3||c->width>256||c->height>256||c->levels>64||c->dwarves<0||c->dwarves>1000)return nullptr;try{auto w=std::make_unique<DFWorld>(*c);w->ensure_connectivity();return w.release();}catch(...){return nullptr;}}
DFWorld* DF_CALL df_create_profile(const DFConfig* c,uint32_t profile){
 if(profile==0)return df_create(c);
 if(profile!=1||!c||!valid_config(*c)||c->width<16||c->height<16||c->levels<8)return nullptr;
 try{auto w=std::make_unique<DFWorld>(*c);w->generate_geology();w->ensure_connectivity();return w.release();}catch(...){return nullptr;}
}
int32_t DF_CALL df_get_generation_profile(const DFWorld* w,uint32_t* out){if(!w||!out)return -1;*out=w->generationProfile;return 0;}
void DF_CALL df_destroy(DFWorld* w){delete w;}
int32_t DF_CALL df_step(DFWorld* w,uint32_t n){
 // Successful tick-only progress does not replace the world lifetime.
 // Failed/invalid/partially committed steps conservatively invalidate.
 // Rollback assignment and any nested mutable API entry still refresh
 // the stamp independently. Strict receipts still compare tick identity.
 struct StepLifetimeGuard {
  DFWorld* world;bool success=false;
  ~StepLifetimeGuard(){if(world&&!success){world->schedulerGeneration.invalidate();world->schedulerStorage.clear_automatic();}}
 } lifetime{w};
 if(!w||n>10000||n>UINT32_MAX-w->s.tick)return -1;
 try{while(n--){
  const bool schedulerBoundary=w->automaticSharedScheduler.due(w->s.tick+1);
  auto advance=[&](){
   if(w->automaticOverload){int rc=automatic_overload_boundary(w);if(rc)return rc;}
   w->tick();
   if(!schedulerBoundary)return 0;
#ifdef FE_GLOBAL_SHARED_FAULT_TRACE
   if(global_shared_due_probe)global_shared_due_probe();
#endif
   return automatic_shared_scheduler_boundary(w);
  };
  // A strict burial-recovery tick may clear impact debris late in worker
  // scheduling, after earlier phases already changed authoritative state.
  // The local clearance rollback alone cannot restore the public tick.
  // Protect existing burial recovery, already unsupported loose masonry,
  // and entry structural phases that cannot prove absence of collapse.
  // Stable ordinary ticks and legacy modes retain their fast path.
  // Also protect admitted scheduled demolition, thermal strength and
  // geological exposure risks at entry. This conservative admission is
  // not a proof of all later-phase or arbitrary first-burial mechanisms.
  // Multi-tick calls retain their successfully committed prefix.
  FE_DEMOLITION_SITE("tick_admission");
  if(schedulerBoundary||(w->strictRepairClaims&&w->concurrentDisasterRecovery&&w->debrisImpact&&
     w->generalizedFrontierRecovery&&w->burial&&
     (w->burial->size()||w->strict_falling_impact_pending()||w->strict_structural_impact_pending()||w->strict_late_structural_impact_pending()))){
   FE_DEMOLITION_SITE("tick_backup");DFWorld backup(*w);prepare_lifecycle_rollback(backup,w,schedulerBoundary);
#ifdef FE_GLOBAL_SHARED_FAULT_TRACE
   if(schedulerBoundary&&global_shared_due_backup_probe)global_shared_due_backup_probe();
#endif
   FE_DEMOLITION_SITE("tick_advance");try{int rc=advance();if(rc){*w=std::move(backup);return rc;}}
   catch(...){*w=std::move(backup);throw;}
  }else{int rc=advance();if(rc)return rc;}
 }lifetime.success=true;return 0;}catch(...){return -3;}
}
int32_t DF_CALL df_get_tile(const DFWorld* w,int32_t x,int32_t y,int32_t z,DFTile* out){if(!w||!out)return -1;int i=w->index(x,y,z);if(i<0)return -1;*out=w->tiles[i];return 0;}
int32_t DF_CALL df_copy_layer(const DFWorld* w,int32_t z,DFTile* out,int32_t cap){if(!w||!out||z<0||z>=w->c.levels||cap<w->c.width*w->c.height)return -1;int n=w->c.width*w->c.height;for(int i=0;i<n;++i)out[i]=w->tiles[z*n+i];return n;}
int32_t DF_CALL df_copy_dwarves(const DFWorld* w,DFDwarf* out,int32_t cap){if(!w||cap<int(w->dwarves.size())||(!out&&!w->dwarves.empty()))return -1;if(!w->dwarves.empty())std::copy(w->dwarves.begin(),w->dwarves.end(),out);return int(w->dwarves.size());}
int32_t DF_CALL df_get_stats(const DFWorld* w,DFStats* out){if(!w||!out)return -1;*out=w->s;return 0;}
int32_t DF_CALL df_designate_mine(DFWorld* w,int32_t x,int32_t y,int32_t z){if(w)w->schedulerGeneration.invalidate();if(!w)return -1;if(w->structuralEnabled)return -2;int i=w->index(x,y,z);if(i<0)return -1;if(!w->solid(i)||(w->phaseEnabled&&w->rock[i]))return -2;try{if(w->recording&&w->journal.size()>=1000000)return -2;if(w->recording)w->journal.reserve(w->journal.size()==w->journal.capacity()?std::max<size_t>(16,w->journal.size()*2):w->journal.capacity());w->designated.insert(i);w->offer(i);if(!w->tiles[i].designation){w->tiles[i].designation=1;w->tiles.changed(i);}if(w->recording)w->journal.push_back({w->s.tick,1,x,y,z});return 0;}catch(...){return -3;}}
int32_t DF_CALL df_set_stairs(DFWorld* w,int32_t x,int32_t y,int32_t z){if(w)w->schedulerGeneration.invalidate();if(!w)return -1;if(w->structuralEnabled&&!w->persistentRescue)return -2;int i=w->index(x,y,z);if(i<0)return -1;if(w->terrain_footprint_reserved(i))return -2;if(!w->pass(i)||w->construction_owned(i)||w->structuralStockpiles.count(i)||w->builds.count(i)||w->workshops.count(i)||w->farms.count(i))return -2;try{if(w->recording&&w->journal.size()>=1000000)return -2;if(w->recording)w->journal.reserve(w->journal.size()==w->journal.capacity()?std::max<size_t>(16,w->journal.size()*2):w->journal.capacity());if(!w->tiles[i].stairs){w->tiles[i].stairs=1;w->tiles.changed(i);w->topology_added(i);if(w->structuralEnabled)w->structural_restart();w->wake_access_on_edit(i);}w->cancel_unsafe_access();if(w->recording)w->journal.push_back({w->s.tick,2,x,y,z});return 0;}catch(...){return -3;}}
// Terrain editing primitives: no resource cost; not autonomous construction.
static int32_t remove_stairs_unchecked(DFWorld* w,int32_t x,int32_t y,int32_t z){
 if(!w)return -1;
 int a=w->index(x,y,z);if(a<0)return -1;if(w->terrain_footprint_reserved(a))return -2;if(!w->pass(a))return -2;
 try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.reserve(w->journal.size()+1);}
 DFWorld::HistoryEditScope historyEdit(w,a,8);
 if(w->tiles[a].stairs){if(w->reconstructionPolicy){int stage=w->reconstruction_stage(a);if(stage>=0)w->suppress_reconstruction(a,stage);}w->tiles[a].stairs=0;w->tiles.changed(a);w->topology_removed(a);if(w->structuralEnabled)w->structural_restart();w->wake_access_on_edit(a);}
 w->cancel_unsafe_access();if(w->recording)w->journal.push_back({w->s.tick,5,x,y,z});
 return 0;}catch(...){return -3;}}
// Natural geometry removal may recursively prune both directional halves.
// Keep terrain, topology and journal publication inside one rollback boundary.
int32_t DF_CALL df_remove_stairs(DFWorld* w,int32_t x,int32_t y,int32_t z){if(w)w->schedulerGeneration.invalidate();
 if(!w||!w->stagedTerrainRecovery||w->naturalStairs.empty())return remove_stairs_unchecked(w,x,y,z);
 int a=w->index(x,y,z);if(a<0||w->terrain_footprint_reserved(a)||(!w->naturalStairs.count(a)&&!w->naturalStairs.count(w->neighbors(a)[4])))return remove_stairs_unchecked(w,x,y,z);
 try{DFWorld backup(*w);
  backup.tiles.changedChunks.reserve(w->tiles.changedChunks.capacity());backup.tiles.accessChangedChunks.reserve(w->tiles.accessChangedChunks.capacity());backup.tiles.wakeTiles.reserve(w->tiles.wakeTiles.capacity());backup.structuralFrontier.reserve(w->structuralFrontier.capacity());backup.structuralEvents.reserve(w->structuralEvents.capacity());backup.corridorDigs.reserve(w->corridorDigs.capacity());backup.generalDigs.reserve(w->generalDigs.capacity());
  static_assert(std::is_nothrow_move_assignable<DFWorld>::value,"natural stair geometry rollback must not allocate");
  int rc=remove_stairs_unchecked(w,x,y,z);if(rc)*w=std::move(backup);return rc;
 }catch(...){return -3;}
}
int32_t DF_CALL df_place_wall(DFWorld* w,int32_t x,int32_t y,int32_t z){if(w)w->schedulerGeneration.invalidate();
 if(!w)return -1;
 int a=w->index(x,y,z);if(a<0)return -1;if(w->terrain_footprint_reserved(a))return -2;
 if(!w->pass(a)||(w->thermalEnabled&&(w->magma[a]||(w->phaseEnabled&&(w->steam[a]||w->rock[a]))))||w->tiles[a].stairs||w->tiles[a].water||w->stockpiles.count(a)||w->structuralStockpiles.count(a)||w->builds.count(a)||w->workshops.count(a)||w->farms.count(a))return -2;
 for(auto& item:w->items)if(item.tile==a)return -2;
 for(auto& e:w->builds)if(e.second.face==a)return -2;
 for(const auto& d:w->dwarves)if(w->index(d.x,d.y,d.z)==a)return -2;
 try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.reserve(w->journal.size()+1);}
 auto& t=w->tiles[a];t.material=1;t.hardness=5;t.ore=0;w->tiles.changed(a);w->topology_removed(a);w->structural_restart();
 w->wake_access_on_edit(a);w->cancel_unsafe_access();if(w->recording)w->journal.push_back({w->s.tick,6,x,y,z});
 return 0;}catch(...){return -3;}}
int32_t DF_CALL df_queue_production(DFWorld* w,int32_t r,int32_t q){if(w)w->schedulerGeneration.invalidate();if(!w||r<0||r>2||q<1||q>1000)return -1;if(w->structuralEnabled)return -2;if(w->s.pending>10000-q)return -2;try{if(w->recording&&w->journal.size()>=1000000)return -2;if(w->recording)w->journal.reserve(w->journal.size()==w->journal.capacity()?std::max<size_t>(16,w->journal.size()*2):w->journal.capacity());w->orders.push_back({r,q,0});w->s.pending+=q;if(w->recording)w->journal.push_back({w->s.tick,3,r,q,0});return 0;}catch(...){return -3;}}
int32_t DF_CALL df_chunk_revisions(const DFWorld* w,uint64_t* out,int32_t cap){if(!w||!out||cap<int(w->tiles.revisions.size()))return -1;std::copy(w->tiles.revisions.begin(),w->tiles.revisions.end(),out);return int(w->tiles.revisions.size());}
int32_t DF_CALL df_journal_begin(DFWorld* w){if(w)w->schedulerGeneration.invalidate();if(!w)return -1;w->journal.clear();w->recording=true;return 0;}
int32_t DF_CALL df_journal_count(const DFWorld* w){return !w?-1:int(w->journal.size());}
int32_t DF_CALL df_journal_copy(const DFWorld* w,DFCommand* out,int32_t cap){if(!w||cap<int(w->journal.size())||(!out&&!w->journal.empty()))return -1;if(!w->journal.empty())std::copy(w->journal.begin(),w->journal.end(),out);return int(w->journal.size());}
int32_t DF_CALL df_enable_hydrology(DFWorld* w){if(w)w->schedulerGeneration.invalidate();if(!w)return -1;if(w->structuralEnabled)return -2;if(w->fluidEnabled)return 0;if(!w->dwarves.empty()||!w->stockpiles.empty())return -2;try{for(size_t i=0;i<w->tiles.size();++i)if(w->tiles[i].water)return -2;if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.reserve(w->journal.size()+1);}w->fluidEnabled=true;if(w->recording)w->journal.push_back({w->s.tick,29,0,0,0});return 0;}catch(...){return -3;}}
int32_t DF_CALL df_enable_populated_hydrology(DFWorld* w){if(w)w->schedulerGeneration.invalidate();if(!w)return -1;if(w->structuralEnabled)return -2;if(w->populatedFluid)return 0;if(w->fluidEnabled)return -2;try{for(size_t i=0;i<w->tiles.size();++i)if(w->tiles[i].water)return -2;if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.reserve(w->journal.size()+1);}w->populatedFluid=w->fluidEnabled=true;if(w->recording)w->journal.push_back({w->s.tick,33,0,0,0});return 0;}catch(...){return -3;}}
int32_t DF_CALL df_enable_unrestricted_hydrology(DFWorld* w){if(w)w->schedulerGeneration.invalidate();if(!w)return -1;if(w->unrestrictedFluid)return 0;if(w->structuralEnabled&&(!w->surfaceGravity||w->s.tick))return -2;if(w->fluidEnabled&&!w->populatedFluid)return -2;try{if(!w->fluidEnabled)for(size_t i=0;i<w->tiles.size();++i)if(w->tiles[i].water)return -2;if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.reserve(w->journal.size()+1);}w->unrestrictedFluid=w->populatedFluid=w->fluidEnabled=true;w->protectedWater.clear();if(w->recording)w->journal.push_back({w->s.tick,40,0,0,0});return 0;}catch(...){return -3;}}
int32_t DF_CALL df_get_flood_stats(const DFWorld* w,DFFloodStats* out){if(!w||!out)return -1;*out={};out->enabled=w->unrestrictedFluid;for(auto& d:w->dwarves)if(d.health){int depth=w->tiles[w->index(d.x,d.y,d.z)].water;out->endangered+=depth>=5;out->submerged+=depth==7;}for(auto& v:w->items)if(v.state!=4&&w->tiles[v.tile].water==7)++out->submerged_items;for(auto& f:w->farms)out->wet_farms+=w->tiles[f.first].water>0;for(auto t:w->workshops)out->flooded_workshops+=w->tiles[t].water==7;for(auto t:w->stockpiles)out->flooded_stockpiles+=w->tiles[t].water==7;return 0;}
int32_t DF_CALL df_set_hydraulic_boundary(DFWorld* w,int32_t kind,int32_t x,int32_t y,int32_t z){if(w)w->schedulerGeneration.invalidate();if(!w||kind<0||kind>4)return -1;int a=w->index(x,y,z);if(a<0)return -1;if(w->terrain_footprint_reserved(a))return -2;if(!w->fluidEnabled||(w->structuralEnabled&&kind)||(w->thermalEnabled&&((kind!=0&&kind!=3&&!w->vaporTransport)||(kind==3&&(w->magma[a]||(w->phaseEnabled&&(w->steam[a]||w->rock[a]))))))||(kind&&w->tiles[a].material!=0)||(kind&&!w->hydraulic.count(a)&&w->hydraulic.size()>=4096)||(kind==3&&w->tiles[a].water)||(kind==4&&w->neighbors(a)[5]<0))return -2;try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.reserve(w->journal.size()+1);}if(kind)w->hydraulic[a]=DFWorld::hydraulic_value(kind);else w->hydraulic.erase(a);if(w->recording)w->journal.push_back({w->s.tick,34+kind,x,y,z});return 0;}catch(...){return -3;}}
int32_t DF_CALL df_seed_geological_reservoirs(DFWorld* w){if(w)w->schedulerGeneration.invalidate();
 if(!w)return -1;
 if(w->thermalEnabled||w->generationProfile!=1||!w->fluidEnabled||w->unrestrictedFluid||w->s.tick||w->waterAdded||w->waterRemoved||!w->wet.empty()||!w->hydraulic.empty())return -2;
 try{w->refresh_water_protection();std::vector<uint8_t> seen(w->tiles.size());std::vector<int> q,fill;const size_t limit=16384;
  for(size_t i=0;i<w->tiles.size()&&fill.size()<limit;++i){if(seen[i]||w->tiles[i].material)continue;seen[i]=1;q.clear();q.push_back(int(i));bool sealed=true;int bottom=w->c.levels;
   for(size_t j=0;j<q.size();++j){int a=q[j];auto p=w->pos(a);bottom=std::min(bottom,p[2]);if(w->tiles[a].stairs||w->water_capacity(a)!=7)sealed=false;
    for(int b:w->neighbors(a)){if(b<0){sealed=false;continue;}if(!seen[b]&&!w->tiles[b].material){seen[b]=1;q.push_back(b);}}
   }
   if(sealed)for(int a:q){if(w->pos(a)[2]==bottom&&fill.size()<limit)fill.push_back(a);}
  }
  if(fill.empty())return -2;
  if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.reserve(w->journal.size()+1);}
  for(int a:fill){w->water_set(a,7);w->waterAdded+=7;}w->invalidate_water_routes();
  if(w->recording)w->journal.push_back({w->s.tick,39,0,0,0});
  return 0;
 }catch(...){return -3;}
}
int32_t DF_CALL df_get_hydraulic_boundary(const DFWorld* w,int32_t x,int32_t y,int32_t z){if(!w)return -1;int a=w->index(x,y,z);if(a<0)return -1;auto it=w->hydraulic.find(a);return it==w->hydraulic.end()?0:DFWorld::hydraulic_kind(it->second);}
static int water_command(DFWorld* w,int x,int y,int z,int delta){if(!w)return -1;int a=w->index(x,y,z);if(a<0)return -1;if((w->thermalEnabled&&!w->phaseEnabled&&!w->coupledHeat)||!w->fluidEnabled||!w->water_cell(a)||w->tiles[a].water+delta<0||w->tiles[a].water+delta>7||(delta>0&&w->waterAdded==UINT64_MAX)||(delta<0&&w->waterRemoved==UINT64_MAX))return -2;try{w->refresh_water_protection();if(delta>0&&w->tiles[a].water>=w->water_capacity(a))return -2;if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.reserve(w->journal.size()+1);}if(!w->boundary_water(a,delta))return -2;w->invalidate_water_routes();if(w->coupledHeat&&w->phaseEnabled)w->reconcile_coupled_heat();w->wake_access_on_edit(a);w->cancel_unsafe_access();if(w->recording)w->journal.push_back({w->s.tick,delta>0?30:31,x,y,z});return 0;}catch(...){return -3;}}
int32_t DF_CALL df_add_water(DFWorld* w,int32_t x,int32_t y,int32_t z){if(w)w->schedulerGeneration.invalidate();return water_command(w,x,y,z,1);}
int32_t DF_CALL df_drain_water(DFWorld* w,int32_t x,int32_t y,int32_t z){if(w)w->schedulerGeneration.invalidate();return water_command(w,x,y,z,-1);}
static int32_t fluid_excavate_unchecked(DFWorld* w,int32_t x,int32_t y,int32_t z){if(!w)return -1;int a=w->index(x,y,z);if(a<0)return -1;if(w->terrain_footprint_reserved(a))return -2;if((!w->fluidEnabled&&!w->structuralEnabled)||!w->solid(a)||w->tiles[a].designation||(w->phaseEnabled&&w->rock[a]&&!w->coupledMagma))return -2;try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.reserve(w->journal.size()+1);}// In item-enthalpy mode an explicit full-basalt excavation harvests one
 // raw-stone resource per solid voxel. Transfer its unit-capacity enthalpy
 // into the new item; the other six units of sensible capacity equilibrate
 // with the remaining cell energy. Automated rescue excavation keeps its
 // existing external phase-removal convention.
 if(w->basaltRecovery&&w->rock[a]==7){if(!w->harvest_basalt(a,a))return -2;}
 else if(w->coupledItemHeat&&w->rock[a]==7){if(!w->item_room())return -2;uint32_t q=uint32_t(w->temperature(a));if(w->energyRemoved>UINT64_MAX-q||w->itemEnergyAdded>UINT64_MAX-q)return -2;w->create_loose(1,a,q);w->heat[a]-=q;w->thermalEnergy-=q;w->energyRemoved+=q;w->rockVolume-=7;w->rock[a]=0;w->thermal_touch(a);}
 DFWorld::HistoryEditScope historyEdit(w,a,7);w->excavate_phase_rock(a);auto& t=w->tiles[a];t.material=t.hardness=t.ore=0;if(w->burial)w->burial->recover(uint32_t(a),false);if(w->concurrentRescue)w->cancel_rescue_job(uint32_t(a));w->tiles.changed(a);w->topology_added(a);w->structural_restart();w->wake_access_on_edit(a);w->cancel_unsafe_access();if(w->coupledMagma)w->reconcile_coupled_heat();if(w->recording)w->journal.push_back({w->s.tick,32,x,y,z});return 0;}catch(...){return -3;}}
// A deliberate edit to the foundation of a natural stair can recursively
// invalidate navigation, release hauling and mutate structural indexes.
// Keep the edit and all induced pruning in one rollback boundary.
// Empty, ordinary legacy hydrology has no worker, structural or thermal
// side effects. Stage its fallible incremental graph publication before
// publishing terrain revisions and the journal. Other modes retain the
// full rollback image and existing command path.
static int32_t excavate_empty_legacy_boundary(DFWorld* w,int a,int x,int y,int z){
 if(std::as_const(w->tiles)[a].designation)return -2;
 if(w->recording&&w->journal.size()>=1000000)return -2;
 try{
  const int k=w->chunk(a);
  auto local=w->local,components=w->components;
  auto boundary=w->boundary[k],regions=w->regions[k];
  auto candidates=w->portalCandidates[k];
  const auto nav=w->nav;const auto graph=w->graph;
  // add_edges invalidates these derived indices before fallible DSU work.
  // Their contents are untouched, so restore validity on rejection.
  std::array<bool,12> materialValid{};
  for(size_t i=0;i<materialValid.size();++i)materialValid[i]=w->componentIndex[i].valid;
  const bool destinationValid=w->destinationIndexValid,workshopValid=w->workshopComponentValid;
  // Reserve all publication storage before touching the terrain.
  if(w->recording)w->journal.reserve(w->journal.size()+1);
  w->tiles.changedChunks.reserve(w->tiles.chunks.size());
  w->tiles.accessChangedChunks.reserve(w->tiles.chunks.size());
  if(w->tiles.trackWake)w->tiles.wakeTiles.reserve(w->tiles.wakeLimit);
  auto& tile=w->tiles[a];const DFTile prior=tile;
  tile.material=tile.hardness=tile.ore=0;
  try{w->add_edges(a);}
  catch(...){
   tile=prior;w->local.swap(local);w->components.swap(components);
   w->boundary[k].swap(boundary);w->regions[k].swap(regions);
   w->portalCandidates[k]=std::move(candidates);
   w->nav=nav;w->graph=graph;
   for(size_t i=0;i<materialValid.size();++i)w->componentIndex[i].valid=materialValid[i];
   w->destinationIndexValid=destinationValid;w->workshopComponentValid=workshopValid;
   return -3;
  }
  // This scope has no active rescue, structural, thermal or worker state.
  w->invalidate_rescue_topology(a);
  w->tiles.changed(a);w->structural_restart();
  if(w->recording)w->journal.push_back({w->s.tick,32,x,y,z});
  return 0;
 }catch(...){return -3;}
}
// A missing, stale or incomplete positive support proof cannot exclude
// a remote collapse. Read only authoritative live targets and existing
// certificates here: transaction selection must not populate caches or
// allocate before the rollback boundary. A disjoint current proof for
// every live target permits the ordinary (not failure-atomic) edit path.
static bool remote_support_edit_requires_rollback(const DFWorld& w,int cell){
 const int chunk=w.chunk(cell);
 auto affected=[&](int a,int recipe){
  if(!w.use_structure_worklist()||!w.structureWorkReady||
     w.structureSeenMutation!=w.tiles.mutationRevision)return true;
  auto cert=w.structureCertificates.find(a);
  if(cert==w.structureCertificates.end()||cert->second.recipe!=recipe||
     cert->second.dependencies.empty())return true;
  for(auto d:cert->second.dependencies){
   if(d.first==chunk||d.first<0||size_t(d.first)>=w.tiles.revisions.size()||
      w.tiles.revisions[d.first]!=d.second)return true;
  }
  return false;
 };
 // Match live built-kit records against completed authoritative workshops
 // in one traversal instead of scanning all workshops once per kit.
 // Incomplete coverage is conservative, including a cold worklist.
 size_t liveBuilt=0,matchedBuilt=0;
 for(const auto& e:w.builtKits)if(!e.second.destroyed)++liveBuilt;
 if(liveBuilt){
  for(const auto& e:w.structuralWorkshops){
   const int recipe=e.second.recipe;
   if(e.second.orders||recipe<7||recipe>10)continue;
   const int a=w.construction_target(e.first);
   auto kit=w.builtKits.find(a);
   if(kit==w.builtKits.end()||kit->second.destroyed)continue;
   if(affected(a,recipe))return true;
   ++matchedBuilt;
  }
  if(matchedBuilt!=liveBuilt)return true;
 }
 for(const auto& e:w.constructionTargets){
  auto job=w.structuralWorkshops.find(e.first);
  if(job==w.structuralWorkshops.end())return true;
  if(job->second.orders)continue;
  const int recipe=job->second.recipe;
  if(recipe==14&&!w.destroyedColumns.count(e.second)&&affected(e.second,recipe))return true;
  if(recipe>=11&&recipe<=13&&!w.destroyedSurfaces.count(e.second)&&affected(e.second,recipe))return true;
 }
 return false;
}
int32_t DF_CALL df_fluid_excavate(DFWorld* w,int32_t x,int32_t y,int32_t z){if(w)w->schedulerGeneration.invalidate();
 // A public support edit may interrupt a strict active terrain worker on
 // the subsequent gravity boundary. Do not leave partially published terrain,
 // reservations or journal on allocation failure in this full-mode scope.
 // Rejected protected footprints remain rejected without a backup allocation.
 if(w&&w->strictRepairClaims&&w->concurrentTerrainRecovery&&
    (w->terrainAccessDig.wall>=0||w->secondaryTerrainDig.wall>=0)){
  int cell=w->index(x,y,z);
  if(cell<0)return -1;
  if(w->terrain_footprint_reserved(cell)||(!w->fluidEnabled&&!w->structuralEnabled)||
     !w->solid(cell)||std::as_const(w->tiles)[cell].designation||
     (w->phaseEnabled&&w->rock[cell]&&!w->coupledMagma))return -2;
  try{
   DFWorld backup(*w);
   backup.tiles.changedChunks.reserve(w->tiles.changedChunks.capacity());
   backup.tiles.accessChangedChunks.reserve(w->tiles.accessChangedChunks.capacity());
   backup.tiles.wakeTiles.reserve(w->tiles.wakeTiles.capacity());
   backup.structuralFrontier.reserve(w->structuralFrontier.capacity());
   backup.structuralEvents.reserve(w->structuralEvents.capacity());
   backup.corridorDigs.reserve(w->corridorDigs.capacity());
   backup.generalDigs.reserve(w->generalDigs.capacity());
   static_assert(std::is_nothrow_move_assignable<DFWorld>::value,"strict active support edit rollback must not allocate");
   int rc=fluid_excavate_unchecked(w,x,y,z);
   if(rc)*w=std::move(backup);
   return rc;
  }catch(...){return -3;}
 }
 // A completed support column or an embedded built kit and its direct
 // footing can induce remote surface or stacked staircase destruction.
 // Keep all dependency worklists, ownership and journal state transactional.
 // Thermal, natural-stair and debris-impact modes remain separate scopes.
 if(w&&w->structuralEnabled&&w->surfaceNavigation&&w->graphSupport&&
    !w->thermalEnabled&&!w->naturalStairRecovery&&!w->debrisImpact){
  const int cell=w->index(x,y,z);
  bool protectedSupport=false;
  if(cell>=0&&w->solid(cell)){
   protectedSupport=w->completed_column(cell)&&!w->destroyedColumns.count(cell);
   if(w->builtKitProvenance){
    auto live=[&](int a){auto it=w->builtKits.find(a);return it!=w->builtKits.end()&&!it->second.destroyed;};
    protectedSupport=protectedSupport||live(cell)||(w->staircaseSupport&&live(w->neighbors(cell)[5]));
   }
   if(!protectedSupport)protectedSupport=remote_support_edit_requires_rollback(*w,cell);
  }
  if(protectedSupport&&!w->terrain_footprint_reserved(cell)&&
     !std::as_const(w->tiles)[cell].designation){
   try{
    // Synchronous nonthermal excavation only restarts the incremental
    // structural scheduler. The dense support marks are read/written by
    // later structural ticks, never by this command. Exclude them from
    // the logical copy while preserving the original storage in place.
    // Restore even if the world copy constructor throws.
    DFWorld backup=[&](){
     struct RetainMarks {
      DFWorld& world;std::vector<uint8_t> marks;
      explicit RetainMarks(DFWorld& q) noexcept:world(q){marks.swap(world.structuralMarks);}
      ~RetainMarks(){marks.swap(world.structuralMarks);}
     } retain(*w);
     return DFWorld(*w);
    }();
    backup.tiles.changedChunks.reserve(w->tiles.changedChunks.capacity());
    backup.tiles.accessChangedChunks.reserve(w->tiles.accessChangedChunks.capacity());
    backup.tiles.wakeTiles.reserve(w->tiles.wakeTiles.capacity());
    backup.structuralEvents.reserve(w->structuralEvents.capacity());
    backup.corridorDigs.reserve(w->corridorDigs.capacity());
    backup.generalDigs.reserve(w->generalDigs.capacity());
    static_assert(std::is_nothrow_move_assignable<DFWorld>::value,"support column excavation rollback must not allocate");
    // A synchronous excavation restarts structural discovery; it never
    // appends to the incremental frontier. Keep its original preallocated
    // storage in the rollback image rather than reserving a second full
    // lattice-sized queue. The working copy retains the same entries.
    backup.structuralFrontier.swap(w->structuralFrontier);
    int rc;
    try{rc=fluid_excavate_unchecked(w,x,y,z);}
    catch(...){backup.structuralMarks.swap(w->structuralMarks);*w=std::move(backup);return -3;}
    if(rc){backup.structuralMarks.swap(w->structuralMarks);*w=std::move(backup);return rc;}
    // Successful excavation has restarted discovery. Reclaim original
    // queue capacity without allocation; no old entry is published.
    if(w->incrementalStructural&&w->structuralStage==1&&
       w->structuralHead==0&&w->structuralCursor==0&&w->structuralFrontier.empty()){
     backup.structuralFrontier.clear();
     backup.structuralFrontier.swap(w->structuralFrontier);
    }
    return 0;
   }catch(...){return -3;}
  }
 }

 // Scoped legacy hydrology boundary insertion can allocate after the
 // terrain edit while publishing derived regions and portal candidates.
 // Protect the warm-cache path, without changing structural/thermal modes.
 if(w&&w->fluidEnabled&&!w->structuralEnabled&&!w->thermalEnabled&&!w->surfaceNavigation&&!w->connectivityDirty){
  const int cell=w->index(x,y,z);
  if(cell>=0&&w->solid(cell)&&w->on_boundary(cell)&&!w->terrain_footprint_reserved(cell)){
   if(!w->populatedFluid&&!w->unrestrictedFluid&&w->dwarves.empty()&&w->routes.empty()&&
      !w->burial&&!w->concurrentRescue&&!w->incrementalStructural&&!w->adaptiveAccess&&
      !w->immediateAccess&&!w->naturalStairRecovery&&!w->structuralHistory&&!w->coupledMagma&&
      !w->corridorAccess&&!w->persistentAccess&&!w->adaptiveRescue&&!w->accessDig.victim&&
      !w->componentReadinessScheduling&&w->rescueFailures.empty()&&w->rescueFrontiers.empty()&&
      !w->local.empty()&&w->portalCandidates.size()==w->boundary.size())
    return excavate_empty_legacy_boundary(w,cell,x,y,z);
   try{
    DFWorld backup(*w);
    backup.tiles.changedChunks.reserve(w->tiles.changedChunks.capacity());
    backup.tiles.accessChangedChunks.reserve(w->tiles.accessChangedChunks.capacity());
    backup.tiles.wakeTiles.reserve(w->tiles.wakeTiles.capacity());
    static_assert(std::is_nothrow_move_assignable<DFWorld>::value,"legacy boundary excavation rollback must not allocate");
    const int rc=fluid_excavate_unchecked(w,x,y,z);
    if(rc)*w=std::move(backup);
    return rc;
   }catch(...){return -3;}
  }
 }
 if(!w||!w->stagedTerrainRecovery||w->naturalStairs.empty())return fluid_excavate_unchecked(w,x,y,z);
 int a=w->index(x,y,z);bool affects=false;
 if(a>=0&&w->solid(a))for(int lower:w->naturalStairs){for(int b=w->neighbors(lower)[4];b>=0;b=w->neighbors(b)[4])if(b==a){affects=true;break;}if(affects)break;}
 if(!affects||w->terrain_footprint_reserved(a))return fluid_excavate_unchecked(w,x,y,z);
 try{
  DFWorld backup(*w);
  backup.tiles.changedChunks.reserve(w->tiles.changedChunks.capacity());backup.tiles.accessChangedChunks.reserve(w->tiles.accessChangedChunks.capacity());backup.tiles.wakeTiles.reserve(w->tiles.wakeTiles.capacity());backup.structuralFrontier.reserve(w->structuralFrontier.capacity());backup.structuralEvents.reserve(w->structuralEvents.capacity());backup.corridorDigs.reserve(w->corridorDigs.capacity());backup.generalDigs.reserve(w->generalDigs.capacity());
  static_assert(std::is_nothrow_move_assignable<DFWorld>::value,"natural stair rollback must not allocate");
  int rc=fluid_excavate_unchecked(w,x,y,z);if(rc)*w=std::move(backup);return rc;
 }catch(...){return -3;}
}
int32_t DF_CALL df_get_fluid_stats(const DFWorld* w,DFFluidStats* out){if(!w||!out)return -1;*out={w->fluidEnabled?1u:0u,w->fluidVolume,uint32_t(w->wet.size()),w->fluidProbes,w->waterAdded,w->waterRemoved};return 0;}
// Initial thermal qualification deliberately excludes water and populations.
int32_t DF_CALL df_enable_thermal(DFWorld* w){if(w)w->schedulerGeneration.invalidate();if(!w)return -1;if(w->automaticOverload||w->hydraulicDebrisBurial)return -2;if(w->thermalEnabled)return 0;
 if(!w->fluidEnabled||w->populatedFluid||!w->dwarves.empty()||!w->stockpiles.empty()||!w->wet.empty())return -2;
 for(auto h:w->hydraulic)if(h.second!=2)return -2;
 try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.reserve(w->journal.size()+1);}RollbackPages<uint32_t> heat(w->tiles.size(),DFWorld::ambientEnergy);RollbackPages<uint8_t> magma(w->tiles.size(),0);w->heat.swap(heat);w->magma.swap(magma);w->thermalEnergy=uint64_t(w->tiles.size())*DFWorld::ambientEnergy;w->thermalEnabled=true;if(w->recording)w->journal.push_back({w->s.tick,41,0,0,0});return 0;}catch(...){return -3;}}
// Atomic initialization from a dry unrestricted hydrology world. Existing water
// must be drained first, so the ambient-energy baseline remains exact.
int32_t DF_CALL df_enable_populated_thermal(DFWorld* w){if(w)w->schedulerGeneration.invalidate();
 if(!w)return -1;
 if(w->populatedThermal)return 0;
 if(w->structuralEnabled||w->thermalEnabled||!w->unrestrictedFluid||!w->wet.empty())return -2;
 try{
  if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.reserve(w->journal.size()+1);}
  RollbackPages<uint32_t> heat(w->tiles.size(),DFWorld::ambientEnergy);
  RollbackPages<uint8_t> magma(w->tiles.size()),steam(w->tiles.size()),rock(w->tiles.size());
  w->heat.swap(heat);w->magma.swap(magma);w->steam.swap(steam);w->rock.swap(rock);
  w->thermalEnergy=uint64_t(w->tiles.size())*DFWorld::ambientEnergy;
  w->thermalEnabled=w->phaseEnabled=w->vaporTransport=w->populatedThermal=true;
  if(w->recording)w->journal.push_back({w->s.tick,48,0,0,0});
  return 0;
 }catch(...){return -3;}
}
int32_t DF_CALL df_enable_nutrition_recovery(DFWorld* w){if(w)w->schedulerGeneration.invalidate();if(!w)return -1;if(!w->safeThermalRoutes||!w->physicalNutrition)return -2;if(w->nutritionRecovery)return 0;try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,52,0,0,0});}w->nutritionRecovery=true;return 0;}catch(...){return -3;}}
int32_t DF_CALL df_enable_environmental_telemetry(DFWorld* w){if(w)w->schedulerGeneration.invalidate();if(!w)return -1;if(!w->thermalHazards)return -2;if(w->telemetry)return 0;try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,51,0,0,0});}w->telemetry=true;return 0;}catch(...){return -3;}}
int32_t DF_CALL df_get_environmental_stats(const DFWorld* w,DFEnvironmentalStats* out){if(!w||!out)return -1;if(!w->telemetry)return -2;*out=w->env;return 0;}
int32_t DF_CALL df_enable_safe_thermal_routes(DFWorld* w){if(w)w->schedulerGeneration.invalidate();if(!w)return -1;if(!w->thermalHazards)return -2;if(w->safeThermalRoutes)return 0;try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,50,0,0,0});}for(auto& r:w->routes)r=DFWorld::Route{};w->safeThermalRoutes=true;return 0;}catch(...){return -3;}}
int32_t DF_CALL df_enable_thermal_hazards(DFWorld* w){if(w)w->schedulerGeneration.invalidate();if(!w)return -1;if(w->coupledHeat)return 0;if(!w->populatedThermal)return -2;if(w->thermalHazards)return 0;try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,49,0,0,0});}w->thermalHazards=true;return 0;}catch(...){return -3;}}
static int thermal_command(DFWorld* w,int kind,int x,int y,int z){if(!w)return -1;int a=w->index(x,y,z);if(a<0)return -1;if(!w->thermalEnabled||(w->coupledHeat&&!w->coupledMagma&&(kind==43||kind==44)))return -2;
 uint32_t q=kind==42?800u:kind==43?(w->phaseEnabled?1800u:1400u):kind==44?uint32_t(w->temperature(a))+(w->phaseEnabled?400u:0u):800u;bool add=kind==42||kind==43;
 if((kind==43&&(!w->water_cell(a)||w->magma[a]>=w->magma_capacity(a)))||(kind==44&&!w->magma[a])||(add&&(w->heat[a]>DFWorld::maxThermalEnergy-q||w->energyAdded>UINT64_MAX-q-uint64_t(w->tiles.size())*DFWorld::ambientEnergy))||(!add&&w->heat[a]<q+w->latent(a)-(kind==44&&w->phaseEnabled?400u:0u))||(kind==43&&w->magmaAdded==UINT64_MAX)||(kind==44&&w->magmaRemoved==UINT64_MAX))return -2;
 try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.reserve(w->journal.size()+1);}w->thermalActive.insert(a);if(add){w->heat[a]+=q;w->thermalEnergy+=q;w->energyAdded+=q;}else{w->heat[a]-=q;w->thermalEnergy-=q;w->energyRemoved+=q;}if(kind==43){++w->magma[a];++w->magmaVolume;++w->magmaAdded;}if(kind==44){--w->magma[a];--w->magmaVolume;++w->magmaRemoved;}w->thermal_touch(a);w->reconcile_coupled_heat();if(w->recording)w->journal.push_back({w->s.tick,kind,x,y,z});return 0;}catch(...){return -3;}}
int32_t DF_CALL df_add_heat(DFWorld* w,int32_t x,int32_t y,int32_t z){if(w)w->schedulerGeneration.invalidate();return thermal_command(w,42,x,y,z);}
int32_t DF_CALL df_add_magma(DFWorld* w,int32_t x,int32_t y,int32_t z){if(w)w->schedulerGeneration.invalidate();return thermal_command(w,43,x,y,z);}
int32_t DF_CALL df_drain_magma(DFWorld* w,int32_t x,int32_t y,int32_t z){if(w)w->schedulerGeneration.invalidate();return thermal_command(w,44,x,y,z);}
int32_t DF_CALL df_remove_heat(DFWorld* w,int32_t x,int32_t y,int32_t z){if(w)w->schedulerGeneration.invalidate();return thermal_command(w,45,x,y,z);}
int32_t DF_CALL df_get_thermal_tile(const DFWorld* w,int32_t x,int32_t y,int32_t z,DFThermalTile* out){if(!w||!out)return -1;int a=w->index(x,y,z);if(a<0)return -1;if(!w->thermalEnabled)return -2;*out={w->heat[a],uint32_t(w->temperature(a)),w->magma[a]};return 0;}
int32_t DF_CALL df_copy_thermal_layer(const DFWorld* w,int32_t z,DFThermalTile* out,int32_t cap){if(!w||!out||z<0||z>=w->c.levels||cap<w->c.width*w->c.height)return -1;if(!w->thermalEnabled)return -2;int n=w->c.width*w->c.height;for(int i=0;i<n;++i){int a=z*n+i;out[i]={w->heat[a],uint32_t(w->temperature(a)),w->magma[a]};}return n;}
int32_t DF_CALL df_get_thermal_stats(const DFWorld* w,DFThermalStats* out){if(!w||!out)return -1;*out={w->thermalEnabled?1u:0u,w->thermalProbes,uint32_t(w->thermalActive.size()),w->magmaVolume,w->thermalEnergy,w->energyAdded,w->energyRemoved,w->magmaAdded,w->magmaRemoved};return 0;}
int32_t DF_CALL df_enable_phases(DFWorld* w){if(w)w->schedulerGeneration.invalidate();if(!w)return -1;if(w->phaseEnabled)return 0;if(w->coupledHeat||!w->thermalEnabled||w->magmaVolume||w->fluidVolume)return -2;try{RollbackPages<uint8_t> a(w->tiles.size()),b(w->tiles.size());if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.reserve(w->journal.size()+1);}w->steam.swap(a);w->rock.swap(b);w->phaseEnabled=true;if(w->recording)w->journal.push_back({w->s.tick,46,0,0,0});return 0;}catch(...){return -3;}}
int32_t DF_CALL df_enable_vapor_transport(DFWorld* w){if(w)w->schedulerGeneration.invalidate();if(!w)return -1;if(w->vaporTransport)return 0;if(!w->phaseEnabled)return -2;try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,47,0,0,0});}w->vaporTransport=true;return 0;}catch(...){return -3;}}
int32_t DF_CALL df_get_phase_tile(const DFWorld* w,int32_t x,int32_t y,int32_t z,DFPhaseTile* out){if(!w||!out)return -1;int a=w->index(x,y,z);if(a<0)return -1;if(!w->phaseEnabled)return -2;*out={uint32_t(w->tiles[a].water),w->magma[a],w->steam[a],w->rock[a],w->latent(a)};return 0;}
int32_t DF_CALL df_copy_phase_layer(const DFWorld* w,int32_t z,DFPhaseTile* out,int32_t cap){if(!w||!out||z<0||z>=w->c.levels||cap<w->c.width*w->c.height)return -1;if(!w->phaseEnabled)return -2;int n=w->c.width*w->c.height;for(int i=0;i<n;++i){int a=z*n+i;out[i]={uint32_t(w->tiles[a].water),w->magma[a],w->steam[a],w->rock[a],w->latent(a)};}return n;}
int32_t DF_CALL df_get_phase_stats(const DFWorld* w,DFPhaseStats* out){if(!w||!out)return -1;*out={};if(!w->phaseEnabled)return 0;uint64_t vapor=w->evaporated-w->condensed;uint64_t latent=800*vapor+400ull*w->magmaVolume;*out={1u,w->fluidVolume,w->magmaVolume,uint32_t(vapor),w->rockVolume,w->thermalEnergy-latent,latent,w->waterAdded-w->condensed,w->waterRemoved-w->evaporated,w->magmaAdded,w->magmaRemoved-w->rockVolume,w->evaporated,w->condensed};return 0;}
int32_t DF_CALL df_enable_structural(DFWorld* w){if(w)w->schedulerGeneration.invalidate();if(!w)return -1;if(w->structuralEnabled)return 0;try{if(!w->structural_compatible())return -2;if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,53,0,0,0});}w->structuralEnabled=true;return 0;}catch(...){return -3;}}
int32_t DF_CALL df_get_structural_stats(const DFWorld* w,DFStructuralStats* out){if(!w||!out)return -1;*out={};if(!w->structuralEnabled)return 0;try{auto support=w->structural_support();out->enabled=1;out->displacements=w->structuralMoves;for(size_t a=0;a<support.size();++a)if(w->solid(int(a))){if(support[a])++out->supported;else ++out->unsupported;}return 0;}catch(...){return -3;}}
int32_t DF_CALL df_enable_incremental_structural(DFWorld* w){if(w)w->schedulerGeneration.invalidate();if(!w)return -1;if(w->incrementalStructural)return 0;if(!w->structuralEnabled)return -2;try{std::vector<uint8_t> marks(w->tiles.size());std::vector<int> frontier;frontier.reserve(w->tiles.size());if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,54,0,0,0});}w->structuralMarks=std::move(marks);w->structuralFrontier=std::move(frontier);w->incrementalStructural=true;w->structural_restart();return 0;}catch(...){return -3;}}
int32_t DF_CALL df_get_structural_schedule(const DFWorld* w,DFStructuralSchedule* out){if(!w||!out)return -1;*out={};if(w->incrementalStructural)*out={1,w->structuralStage,w->structuralOps,w->structuralCursor,uint32_t(w->structuralFrontier.size()-w->structuralHead)};return 0;}
int32_t DF_CALL df_enable_populated_structural(DFWorld* w){if(w)w->schedulerGeneration.invalidate();if(!w)return -1;if(w->populatedStructural)return 0;if(w->structuralEnabled||w->dwarves.empty()||!w->structural_compatible(true))return -2;try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,55,0,0,0});}w->structuralEnabled=w->populatedStructural=true;return 0;}catch(...){return -3;}}
int32_t DF_CALL df_get_structural_impact(const DFWorld* w,DFStructuralImpact* out){if(!w||!out)return -1;*out=w->impact;return 0;}
int32_t DF_CALL df_enable_structural_evacuation(DFWorld* w){if(w)w->schedulerGeneration.invalidate();if(!w)return -1;if(w->structuralEvacuation)return 0;if(!w->populatedStructural||!w->incrementalStructural)return -2;try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,56,0,0,0});}w->structuralEvacuation=true;return 0;}catch(...){return -3;}}
int32_t DF_CALL df_get_structural_escapes(const DFWorld* w,uint64_t* out){if(!w||!out)return -1;*out=w->structuralEscapes;return 0;}
int32_t DF_CALL df_enable_structural_cooldown(DFWorld* w){if(w)w->schedulerGeneration.invalidate();if(!w)return -1;if(w->impactCooldown)return 0;if(!w->localizedStructural)return -2;try{std::vector<uint32_t> times(w->dwarves.size());if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,58,0,0,0});}w->lastImpact=std::move(times);w->impactCooldown=true;return 0;}catch(...){return -3;}}
int32_t DF_CALL df_enable_localized_structural(DFWorld* w){if(w)w->schedulerGeneration.invalidate();if(!w)return -1;if(w->localizedStructural)return 0;if(!w->populatedStructural||!w->incrementalStructural)return -2;try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,57,0,0,0});}w->localizedStructural=true;w->structural_restart();return 0;}catch(...){return -3;}}
int32_t DF_CALL df_get_deferred_collapse(const DFWorld* w,uint32_t* out){if(!w||!out)return -1;*out=uint32_t(w->deferredCollapse.size());return 0;}
int32_t DF_CALL df_enable_burial(DFWorld* w){if(w)w->schedulerGeneration.invalidate();if(!w)return -1;if(w->burial)return 0;if(!w->impactCooldown)return -2;try{auto ledger=std::make_unique<fortress::BurialLedger>(uint32_t(w->dwarves.size()),uint32_t(w->tiles.size()));if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,59,0,0,0});}w->burial=std::move(ledger);return 0;}catch(...){return -3;}}
int32_t DF_CALL df_get_buried_count(const DFWorld* w,uint32_t* out){if(!w||!out)return -1;*out=w->burial?uint32_t(w->burial->size()):0;return 0;}
int32_t DF_CALL df_enable_burial_survival(DFWorld* w){if(w)w->schedulerGeneration.invalidate();if(!w)return -1;if(w->burialSurvival)return 0;if(!w->burial)return -2;try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,60,0,0,0});}w->burialSurvival=true;return 0;}catch(...){return -3;}}
int32_t DF_CALL df_get_burial_stats(const DFWorld* w,DFBurialStats* out){if(!w||!out)return -1;*out=w->burialStats;return 0;}
int32_t DF_CALL df_get_burial_worker(const DFWorld* w,uint32_t id,DFBurialWorker* out){if(!w||!out||!id||id>w->dwarves.size())return -1;const auto& d=w->dwarves[id-1];*out={id,uint32_t(w->burial&&w->burial->buried(id)),d.x,d.y,d.z,d.health};return 0;}
int32_t DF_CALL df_enable_rescue(DFWorld* w){if(w)w->schedulerGeneration.invalidate();if(!w)return -1;if(w->rescueEnabled)return 0;if(!w->burialSurvival)return -2;try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,61,0,0,0});}w->rescueEnabled=true;return 0;}catch(...){return -3;}}
int32_t DF_CALL df_enable_rescue_pathfinding(DFWorld* w){if(w)w->schedulerGeneration.invalidate();if(!w)return -1;if(w->rescuePathfinding)return 0;if(!w->rescueEnabled)return -2;try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,62,0,0,0});}w->rescuePathfinding=true;return 0;}catch(...){return -3;}}
int32_t DF_CALL df_enable_concurrent_rescue(DFWorld* w){if(w)w->schedulerGeneration.invalidate();if(!w)return -1;if(w->concurrentRescue)return 0;if(!w->rescuePathfinding||w->rescueVictim)return -2;try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,63,0,0,0});}w->concurrentRescue=true;return 0;}catch(...){return -3;}}
int32_t DF_CALL df_enable_persistent_rescue(DFWorld* w){if(w)w->schedulerGeneration.invalidate();if(!w)return -1;if(w->persistentRescue)return 0;if(!w->concurrentRescue)return -2;try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,64,0,0,0});}w->persistentRescue=true;return 0;}catch(...){return -3;}}
int32_t DF_CALL df_enable_adaptive_rescue(DFWorld* w){if(w)w->schedulerGeneration.invalidate();if(!w)return -1;if(!w->persistentRescue)return -2;if(w->adaptiveRescue)return 0;try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,66,0,0,0});}w->adaptiveRescue=true;w->rescueQuietTicks=0;return 0;}catch(...){return -3;}}
int32_t DF_CALL df_set_rescue_capacity(DFWorld* w,uint32_t capacity){if(w)w->schedulerGeneration.invalidate();if(!w)return -1;if(!w->persistentRescue||w->adaptiveRescue||!(capacity==8||capacity==16||capacity==32||capacity==64)||w->rescueJobs.size()>capacity)return -2;if(w->rescueCapacity==capacity)return 0;try{if(w->recording){if(w->journal.size()>=1000000)return -2;w->journal.push_back({w->s.tick,65,int32_t(capacity),0,0});}w->rescueCapacity=capacity;return 0;}catch(...){return -3;}}
int32_t DF_CALL df_copy_rescue_reservations(const DFWorld* w,DFNativeRescueReservation* out,int32_t capacity){
 if(!w||capacity<0)return -1;if(!w->concurrentRescue)return -2;
 const int count=int(w->rescueJobs.size());if(!out)return count;if(capacity<count)return -1;
 int i=0;for(const auto& entry:w->rescueJobs.jobs()){const auto& r=entry.second;out[i++]={r.victim,r.worker,r.tile,r.progress};}return count;
}
int32_t DF_CALL df_get_concurrent_rescue_count(const DFWorld* w,uint32_t* out){if(!w||!out)return -1;if(!w->concurrentRescue)return -2;*out=uint32_t(w->rescueJobs.size());return 0;}
int32_t DF_CALL df_get_rescue_search_ops(const DFWorld* w,uint32_t* out){if(!w||!out)return -1;if(!w->rescuePathfinding)return -2;*out=w->rescueSearchOps;return 0;}
int32_t DF_CALL df_get_rescue_stats(const DFWorld* w,DFRescueStats* out){if(!w||!out)return -1;if(!w->rescueEnabled)return -2;*out={w->rescueRecovered,w->rescueVictim,w->rescueWorker,w->rescueProgress,0};return 0;}
DFWorld* DF_CALL df_replay(const uint8_t* checkpoint,uint32_t size,const DFCommand* commands,int32_t count,uint32_t end){if(count<0||count>1000000||(!commands&&count))return nullptr;std::unique_ptr<DFWorld> w(df_load(checkpoint,size));if(!w||end<w->s.tick||end-w->s.tick>1000000)return nullptr;auto advance=[&](uint32_t tick){if(tick<w->s.tick||tick>end)return false;while(w->s.tick<tick){if(df_step(w.get(),std::min(10000u,tick-w->s.tick)))return false;}return true;};for(int i=0;i<count;++i){auto c=commands[i];if(!advance(c.tick))return nullptr;int result=-1;switch(c.kind){
 case 218:if(!c.a&&!c.b&&!c.c)result=enable_shared_staging(w.get());break;
 case 219:{
  if(c.a<0||c.a>255||c.b<0||c.c<0||i+1>=count)return nullptr;
  const auto& dep=commands[i+1];if(dep.kind!=220||dep.tick!=c.tick||dep.a<0||dep.b||dep.c)return nullptr;
  uint32_t id=0;result=enqueue_shared_staging(w.get(),uint32_t(c.a),c.b,c.c,uint32_t(dep.a),&id);++i;break;
 }
 case 220:return nullptr;
 case 221:if(c.a>0&&!c.b&&!c.c)result=acquire_shared_staging(w.get(),uint32_t(c.a));break;
 case 222:if(c.a>0&&!c.b&&!c.c)result=cancel_shared_staging(w.get(),uint32_t(c.a));break;
 case 223:if(c.a>0&&c.b>=0&&!c.c)result=migrate_completed_shared_staging(w.get(),uint32_t(c.a),c.b);break;
 case 224:{
  if(c.a<0||c.a>255||c.b<1||c.b>32||c.c<0||c.c>64||c.b+c.c>count-i-1)return nullptr;
  std::array<SharedGroupSite,32> sites{};std::array<uint32_t,64> deps{};
  for(int k=0;k<c.b;++k){auto m=commands[i+1+k];if(m.kind!=225||m.tick!=c.tick||m.a<0||m.b<0||m.c<7||m.c>14||(k&&m.a<=sites[k-1].target))return nullptr;sites[k]={m.a,m.b,m.c};}
  for(int k=0;k<c.c;++k){auto m=commands[i+1+c.b+k];if(m.kind!=226||m.tick!=c.tick||m.a<=0||m.b||m.c||(k&&uint32_t(m.a)<=deps[k-1]))return nullptr;deps[k]=uint32_t(m.a);}
  uint32_t id=0;result=enqueue_shared_group(w.get(),uint32_t(c.a),sites.data(),size_t(c.b),deps.data(),size_t(c.c),&id);i+=c.b+c.c;break;
 }
 case 225:case 226:return nullptr;
 case 227:if(c.a>0&&!c.b&&!c.c)result=acquire_shared_group(w.get(),uint32_t(c.a));break;
 case 228:if(c.a>0&&!c.b&&!c.c)result=cancel_shared_group(w.get(),uint32_t(c.a));break;
 case 229:if(c.a>0&&!c.b&&!c.c)result=acquire_shared_group(w.get(),uint32_t(c.a),true);break;
 case 230:if(c.a>=0&&c.b>=0&&c.c>=0)result=configure_automatic_shared_scheduler(w.get(),uint32_t(c.a),uint32_t(c.b),uint32_t(c.c));break;
 case 231:if((c.a==0||c.a==1)&&!c.b&&!c.c)result=configure_automatic_shared_lifecycle(w.get(),c.a!=0);break;
 case 211:if(!c.a&&!c.b&&!c.c)result=enable_construction_projects(w.get());break;
 case 212:{
  if(c.a<0||c.a>255||c.b<1||c.b>32||c.c<0||c.c>64||c.b+c.c>count-i-1)return nullptr;
  try{
   std::vector<uint32_t> targets,deps;
   for(int k=0;k<c.b+c.c;++k){const auto& m=commands[i+1+k];bool target=k<c.b;
    if(m.kind!=(target?213:214)||m.tick!=c.tick||m.a<0||m.c||(!target&&m.b))return nullptr;
    if(target){int stage=w->explicit_construction_stage(m.a);auto job=w->structuralWorkshops.find(stage);if(job==w->structuralWorkshops.end()||(m.b!=0&&(m.b<8||m.b>14))||job->second.recipe!=(m.b?m.b:7))return nullptr;}
    auto& v=target?targets:deps;if(!v.empty()&&uint32_t(m.a)<=v.back())return nullptr;v.push_back(uint32_t(m.a));}
   uint32_t id=0;result=create_construction_project(w.get(),uint32_t(c.a),std::move(targets),std::move(deps),&id);i+=c.b+c.c;
  }catch(...){return nullptr;}break;
 }
 case 213:case 214:return nullptr;
 case 215:case 216:case 217:if(c.a>0&&!c.b&&!c.c)result=change_construction_project(w.get(),uint32_t(c.a),c.kind);break;
 case 208:{
 if(c.b||c.c||c.a<1||c.a>32||c.a>count-i-1)return nullptr;
 int targets[32];for(int k=0;k<c.a;++k){const auto& member=commands[i+1+k];
  if(member.kind!=209||member.tick!=c.tick||member.b||member.c)return nullptr;
  targets[k]=member.a;
 }
 result=abandon_framed_group(w.get(),targets,size_t(c.a));i+=c.a;break;
 }case 209:return nullptr;case 210:if(!c.a&&!c.b&&!c.c)result=df_enable_strict_repair_claims(w.get());break;case 152:if(!c.a&&!c.b&&!c.c)result=df_enable_basalt_provenance(w.get());break;case 207:if(!c.b&&!c.c)result=df_set_automatic_overload(w.get(),c.a);break;case 206:if(!c.c)result=df_apply_structural_overload(w.get(),c.a,c.b);break;case 205:if(!c.a&&!c.b&&!c.c)result=df_enable_recovery_liveness(w.get());break;case 204:if(!c.a&&!c.b&&!c.c)result=df_enable_cross_level_recovery(w.get());break;case 203:if(!c.a&&!c.b&&!c.c)result=df_enable_concurrent_disaster_recovery(w.get());break;case 202:if(!c.a&&!c.b&&!c.c)result=df_enable_concurrent_topology_recovery(w.get());break;case 201:if(!c.a&&!c.b&&!c.c)result=df_enable_concurrent_terrain_recovery(w.get());break;case 200:if(!c.c)result=df_set_natural_stair_reservation(w.get(),c.a,c.b);break;case 199:if(!c.a&&!c.b&&!c.c)result=df_enable_global_stair_reservations(w.get());break;case 198:if(!c.a&&!c.b&&!c.c)result=df_enable_fair_goal_recovery(w.get());break;case 197:if(!c.a&&!c.b&&!c.c)result=df_enable_deep_descent_recovery(w.get());break;case 196:if(!c.a&&!c.b&&!c.c)result=df_enable_pinned_goal_recovery(w.get());break;case 195:if(!c.a&&!c.b&&!c.c)result=df_enable_mixed_direction_recovery(w.get());break;case 194:if(!c.a&&!c.b&&!c.c)result=df_enable_saturated_horizontal_recovery(w.get());break;case 193:if(!c.a&&!c.b&&!c.c)result=df_enable_multistage_downward_recovery(w.get());break;case 192:if(!c.a&&!c.b&&!c.c)result=df_enable_capacity_aware_terrain_recovery(w.get());break;case 191:if(!c.a&&!c.b&&!c.c)result=df_enable_downward_terrain_recovery(w.get());break;case 190:if(!c.a&&!c.b&&!c.c)result=df_enable_geological_degradation(w.get());break;case 189:if(!c.a&&!c.b&&!c.c)result=df_enable_generalized_frontier_recovery(w.get());break;case 188:if(!c.a&&!c.b&&!c.c)result=df_enable_frontier_terrain_recovery(w.get());break;case 187:if(!c.a&&!c.b&&!c.c)result=df_enable_transit_terrain_recovery(w.get());break;case 186:if(!c.a&&!c.b&&!c.c)result=df_enable_dynamic_terrain_recovery(w.get());break;case 185:if(!c.a&&!c.b&&!c.c)result=df_enable_staged_terrain_recovery(w.get());break;case 184:if(!c.a&&!c.b&&!c.c)result=df_cancel_terrain_access_project(w.get());break;case 183:if(!c.a&&!c.b&&!c.c)result=df_enable_exclusive_terrain_recovery(w.get());break;case 182:if(!c.a&&!c.b&&!c.c)result=df_enable_turning_terrain_recovery(w.get());break;case 181:if(!c.a&&!c.b&&!c.c)result=df_enable_corridor_terrain_recovery(w.get());break;case 180:if(!c.a&&!c.b&&!c.c)result=df_enable_natural_stair_recovery(w.get());break;case 179:if(!c.a&&!c.b&&!c.c)result=df_enable_terrain_access_recovery(w.get());break;case 178:if(!c.a&&!c.b&&!c.c)result=df_enable_hardened_deck_recovery(w.get());break;case 177:if(!c.a&&!c.b&&!c.c)result=df_enable_dependency_deck_recovery(w.get());break;case 176:if(!c.a&&!c.b&&!c.c)result=df_enable_saturated_stair_recovery(w.get());break;case 175:if(!c.a&&!c.b&&!c.c)result=df_enable_gravity_material_delivery(w.get());break;case 174:if(!c.a&&!c.b&&!c.c)result=df_enable_bottom_up_recovery(w.get());break;case 173:if(!c.a&&!c.b&&!c.c)result=df_enable_cross_claim_recovery(w.get());break;case 172:if(!c.a&&!c.b&&!c.c)result=df_enable_component_bridge_recovery(w.get());break;case 171:if(!c.a&&!c.b&&!c.c)result=df_enable_survivable_bridge_recovery(w.get());break;case 170:if(!c.a&&!c.b&&!c.c)result=df_enable_fair_clearance_recovery(w.get());break;case 169:if(!c.a&&!c.b&&!c.c)result=df_enable_exhaustion_recovery(w.get());break;case 168:if(!c.a&&!c.b&&!c.c)result=df_enable_project_clearance(w.get());break;case 167:if(!c.a&&!c.b&&!c.c)result=df_enable_clearance_lifecycle(w.get());break;case 166:if(!c.a&&!c.b&&!c.c)result=df_enable_access_reassignment(w.get());break;case 165:if(!c.a&&!c.b&&!c.c)result=df_enable_clearance_aware_recovery(w.get());break;case 164:if(!c.a&&!c.b&&!c.c)result=df_enable_cascading_bridge_recovery(w.get());break;case 163:if(!c.a&&!c.b&&!c.c)result=df_enable_transactional_support_salvage(w.get());break;case 162:if(!c.a&&!c.b&&!c.c)result=df_enable_resilient_salvage_projects(w.get());break;case 161:if(!c.a&&!c.b&&!c.c)result=df_enable_managed_salvage_projects(w.get());break;case 160:if(!c.a&&!c.b&&!c.c)result=df_enable_automatic_salvage_access(w.get());break;case 159:if(!c.b&&!c.c&&c.a>=0&&size_t(c.a)<w->tiles.size()){auto p=w->pos(c.a);result=df_salvage_bridge_segment(w.get(),p[0],p[1],p[2]);}break;case 158:if(!c.c)result=set_bridge_intent(w.get(),c.a,c.b);break;case 157:if(!c.a&&!c.b&&!c.c)result=df_enable_automatic_bridge_spans(w.get());break;case 156:if(!c.c)result=designate_bridge_span(w.get(),c.a,c.b);break;case 155:if(!c.a&&!c.b&&!c.c)result=df_enable_resumable_thermal_egress(w.get());break;case 154:if(!c.a&&!c.b&&!c.c)result=df_enable_shared_thermal_egress(w.get());break;case 153:if(!c.a&&!c.b&&!c.c)result=df_enable_fair_thermal_egress(w.get());break;case 151:if(!c.a&&!c.b&&!c.c)result=df_enable_basalt_logistics(w.get());break;case 138:if(!c.a&&!c.b&&!c.c)result=df_enable_production_demolition(w.get());break;case 150:result=df_harvest_partial_basalt(w.get(),c.a,c.b,c.c);break;case 149:if(!c.a&&!c.b&&!c.c)result=df_enable_basalt_recovery(w.get());break;case 148:if(!c.a&&!c.b&&!c.c)result=df_enable_item_enthalpy(w.get());break;case 147:if(!c.a&&!c.b&&!c.c)result=df_enable_structural_strength(w.get());break;case 146:if(!c.a&&!c.b&&!c.c)result=df_enable_structural_magma(w.get());break;case 145:if(!c.a&&!c.b&&!c.c)result=df_enable_structural_phases(w.get());break;case 144:if(!c.a&&!c.b&&!c.c)result=df_enable_structural_thermal(w.get());break;case 143:if(!c.a&&!c.b&&!c.c)result=df_enable_scheduling_closure(w.get());break;case 142:if(!c.a&&!c.b&&!c.c)result=df_enable_impact_recovery(w.get());break;case 141:if(!c.a&&!c.b&&!c.c)result=df_enable_hazard_evacuation(w.get());break;case 140:if(!c.a&&!c.b&&!c.c)result=df_enable_fatal_recovery(w.get());break;case 139:if(!c.a&&!c.b&&!c.c)result=df_enable_egress_demolition(w.get());break;case 137:if(!c.a&&!c.b&&!c.c)result=df_enable_operational_demolition(w.get());break;case 136:if(!c.a&&!c.b&&!c.c)result=df_enable_structural_history_causes(w.get());break;case 135:if(!c.a&&!c.b&&!c.c)result=df_enable_region_evacuation(w.get());break;case 134:if(!c.a&&!c.b&&!c.c)result=df_enable_demolition_evacuation(w.get());break;case 133:if(!c.a&&!c.b&&!c.c)result=df_enable_resilient_demolition(w.get());break;case 132:case 131:if(!c.b&&!c.c&&c.a>=0&&size_t(c.a)<w->tiles.size()){auto p=w->pos(c.a);result=c.kind==131?df_queue_structural_demolition(w.get(),p[0],p[1],p[2]):df_cancel_structural_demolition(w.get(),p[0],p[1],p[2]);}break;case 130:if(!c.a&&!c.b&&!c.c)result=df_enable_scheduled_demolition(w.get());break;case 129:if(!c.a&&!c.b&&!c.c)result=df_enable_structural_history(w.get());break;case 128:if(!c.b&&!c.c&&c.a>=0&&size_t(c.a)<w->tiles.size()){auto p=w->pos(c.a);result=df_deconstruct_structural_construction(w.get(),p[0],p[1],p[2]);}break;case 127:if(!c.b&&!c.c&&c.a>=0&&size_t(c.a)<w->tiles.size()){auto p=w->pos(c.a);result=df_abandon_structural_construction(w.get(),p[0],p[1],p[2]);}break;case 126:if(!c.a&&!c.b&&!c.c)result=df_enable_general_reconstruction(w.get());break;case 125:if(!c.c&&c.a>=0&&size_t(c.a)<w->tiles.size()){auto p=w->pos(c.a);result=df_set_reconstruction_enabled(w.get(),p[0],p[1],p[2],c.b);}break;case 124:if(!c.a&&!c.b&&!c.c)result=df_enable_reconstruction_policy(w.get());break;case 123:if(!c.a&&!c.b&&!c.c)result=df_enable_stair_reconstruction(w.get());break;case 122:if(!c.a&&!c.b&&!c.c)result=df_enable_indexed_prefix_access(w.get());break;case 121:if(!c.a&&!c.b&&!c.c)result=df_enable_complete_prefix_access(w.get());break;case 120:if(!c.a&&!c.b&&!c.c)result=df_enable_extended_approach(w.get());break;case 119:if(!c.a&&!c.b&&!c.c)result=df_enable_mixed_level_access(w.get());break;case 118:if(!c.a&&!c.b&&!c.c)result=df_enable_stacked_access(w.get());break;case 117:if(!c.a&&!c.b&&!c.c)result=df_enable_vertical_access(w.get());break;case 116:if(!c.a&&!c.b&&!c.c)result=df_enable_precise_access(w.get());break;case 115:if(!c.a&&!c.b&&!c.c)result=df_enable_reactive_access(w.get());break;case 114:if(!c.a&&!c.b&&!c.c)result=df_enable_adaptive_access(w.get());break;case 113:if(!c.a&&!c.b&&!c.c)result=df_enable_cooled_access(w.get());break;case 112:if(!c.a&&!c.b&&!c.c)result=df_enable_managed_access(w.get());break;case 111:if(!c.a&&!c.b&&!c.c)result=df_enable_immediate_access(w.get());break;case 110:if(!c.a&&!c.b&&!c.c)result=df_enable_durable_access(w.get());break;case 109:if(!c.a&&!c.b&&!c.c)result=df_enable_fair_access(w.get());break;case 108:if(!c.a&&!c.b&&!c.c)result=df_enable_dynamic_access(w.get());break;case 107:if(!c.a&&!c.b&&!c.c)result=df_enable_persistent_access(w.get());break;case 106:if(!c.a&&!c.b&&!c.c)result=df_enable_cost_aware_access(w.get());break;case 105:if(!c.a&&!c.b&&!c.c)result=df_enable_general_access(w.get());break;case 104:if(!c.a&&!c.b&&!c.c)result=df_enable_corridor_access(w.get());break;case 103:if(!c.a&&!c.b&&!c.c)result=df_enable_emergency_access(w.get());break;case 102:if(!c.a&&!c.b&&!c.c)result=df_enable_extended_hydraulic_displacement(w.get());break;case 101:if(!c.a&&!c.b&&!c.c)result=df_enable_hydraulic_debris_burial(w.get());break;case 100:if(!c.a&&!c.b&&!c.c)result=df_enable_component_readiness_scheduling(w.get());break;case 99:if(!c.a&&!c.b&&!c.c)result=df_enable_scalable_workshop_scheduling(w.get());break;case 98:if(!c.a&&!c.b&&!c.c)result=df_enable_indexed_material_scheduling(w.get());break;case 97:if(!c.a&&!c.b&&!c.c)result=df_enable_component_material_scheduling(w.get());break;case 96:if(!c.a&&!c.b&&!c.c)result=df_enable_fair_construction_scheduling(w.get());break;case 95:if(!c.a&&!c.b&&!c.c)result=df_enable_staircase_support(w.get());break;case 94:if(!c.a&&!c.b&&!c.c)result=df_enable_built_kit_provenance(w.get());break;case 93:if(!c.a&&!c.b&&!c.c)result=df_enable_flooded_debris_impact(w.get());break;case 92:if(!c.a&&!c.b&&!c.c)result=df_enable_debris_impact(w.get());break;case 91:if(!c.a&&!c.b&&!c.c)result=df_enable_surface_debris(w.get());break;case 90:if(!c.a&&!c.b&&!c.c)result=df_enable_structural_debris(w.get());break;case 89:if(!c.a&&!c.b&&!c.c)result=df_enable_support_graph(w.get());break;case 88:if(!c.a&&!c.b&&!c.c)result=df_enable_foundation_support(w.get());break;case 87:if(!c.a&&!c.b&&!c.c)result=df_enable_surface_gravity(w.get());break;case 86:if(!c.a&&!c.b&&!c.c)result=df_enable_surface_navigation(w.get());break;case 85:if(c.c>=11&&c.c<=14)result=designate_construction_pair(w.get(),c.a,c.b,c.c);break;case 84:if(c.c>=8&&c.c<=10)result=designate_construction_pair(w.get(),c.a,c.b,c.c);break;case 83:if(!c.a&&!c.b&&!c.c)result=df_enable_logistics_audit(w.get());break;case 82:if(!c.a&&!c.b&&!c.c)result=df_enable_resilient_logistics(w.get());break;case 81:if(!c.a&&!c.b&&!c.c)result=df_enable_dynamic_construction_staging(w.get());break;case 80:if(!c.c)result=designate_construction_pair(w.get(),c.a,c.b);break;case 76:if(!c.c&&c.b>=0&&size_t(c.b)<w->tiles.size()){auto p=w->pos(c.b);result=df_designate_structural_workshop(w.get(),c.a,p[0],p[1],p[2]);}break;case 79:if(!c.a&&!c.b&&!c.c)result=df_enable_industrial_reconciliation(w.get());break;case 78:if(!c.c)result=df_set_structural_inventory_target(w.get(),c.a,c.b);break;case 77:if(!c.c&&c.a>=0&&size_t(c.a)<w->tiles.size()){auto p=w->pos(c.a);result=df_queue_structural_recipe(w.get(),p[0],p[1],p[2],c.b);}break;case 74:result=df_designate_structural_kitchen(w.get(),c.a,c.b,c.c);break;case 75:if(!c.b&&!c.c)result=df_queue_structural_meals(w.get(),c.a);break;case 73:if(!c.a&&!c.b&&!c.c)result=df_enable_structural_nutrition_reservations(w.get());break;case 72:if(!c.a&&!c.b&&!c.c)result=df_enable_structural_nutrition(w.get());break;case 71:if(!c.a&&!c.b&&!c.c)result=df_enable_destructible_stockpiles(w.get());break;case 70:if(!c.a&&!c.b&&!c.c)result=df_enable_structural_hauling(w.get());break;case 68:result=df_designate_structural_stockpile(w.get(),c.a,c.b,c.c);break;case 69:result=df_remove_structural_stockpile(w.get(),c.a,c.b,c.c);break;case 67:if(!c.c&&c.b>=0&&size_t(c.b)<w->tiles.size()){auto p=w->pos(c.b);result=df_supply_structural_item(w.get(),c.a,p[0],p[1],p[2]);}break;case 66:if(!c.a&&!c.b&&!c.c)result=df_enable_adaptive_rescue(w.get());break;case 65:if(!c.b&&!c.c)result=df_set_rescue_capacity(w.get(),uint32_t(c.a));break;case 64:if(!c.a&&!c.b&&!c.c)result=df_enable_persistent_rescue(w.get());break;case 63:if(!c.a&&!c.b&&!c.c)result=df_enable_concurrent_rescue(w.get());break;case 62:if(!c.a&&!c.b&&!c.c)result=df_enable_rescue_pathfinding(w.get());break;case 61:if(!c.a&&!c.b&&!c.c)result=df_enable_rescue(w.get());break;case 60:if(!c.a&&!c.b&&!c.c)result=df_enable_burial_survival(w.get());break;case 59:if(!c.a&&!c.b&&!c.c)result=df_enable_burial(w.get());break;case 58:if(!c.a&&!c.b&&!c.c)result=df_enable_structural_cooldown(w.get());break;case 57:if(!c.a&&!c.b&&!c.c)result=df_enable_localized_structural(w.get());break;case 56:if(!c.a&&!c.b&&!c.c)result=df_enable_structural_evacuation(w.get());break;case 55:if(!c.a&&!c.b&&!c.c)result=df_enable_populated_structural(w.get());break;case 54:if(!c.a&&!c.b&&!c.c)result=df_enable_incremental_structural(w.get());break;case 53:if(!c.a&&!c.b&&!c.c)result=df_enable_structural(w.get());break;case 52:if(!c.a&&!c.b&&!c.c)result=df_enable_nutrition_recovery(w.get());break;case 51:if(!c.a&&!c.b&&!c.c)result=df_enable_environmental_telemetry(w.get());break;case 50:if(!c.a&&!c.b&&!c.c)result=df_enable_safe_thermal_routes(w.get());break;case 49:if(!c.a&&!c.b&&!c.c)result=df_enable_thermal_hazards(w.get());break;case 48:if(!c.a&&!c.b&&!c.c)result=df_enable_populated_thermal(w.get());break;case 47:if(!c.a&&!c.b&&!c.c)result=df_enable_vapor_transport(w.get());break;case 46:if(!c.a&&!c.b&&!c.c)result=df_enable_phases(w.get());break;case 41:if(!c.a&&!c.b&&!c.c)result=df_enable_thermal(w.get());break;case 42:case 43:case 44:case 45:result=thermal_command(w.get(),c.kind,c.a,c.b,c.c);break;case 40:if(!c.a&&!c.b&&!c.c)result=df_enable_unrestricted_hydrology(w.get());break;case 39:if(!c.a&&!c.b&&!c.c)result=df_seed_geological_reservoirs(w.get());break;case 33:if(!c.a&&!c.b&&!c.c)result=df_enable_populated_hydrology(w.get());break;case 34:case 35:case 36:case 37:case 38:result=df_set_hydraulic_boundary(w.get(),c.kind-34,c.a,c.b,c.c);break;case 29:if(!c.a&&!c.b&&!c.c)result=df_enable_hydrology(w.get());break;case 30:result=df_add_water(w.get(),c.a,c.b,c.c);break;case 31:result=df_drain_water(w.get(),c.a,c.b,c.c);break;case 32:result=df_fluid_excavate(w.get(),c.a,c.b,c.c);break;case 1:result=df_designate_mine(w.get(),c.a,c.b,c.c);break;case 2:result=df_set_stairs(w.get(),c.a,c.b,c.c);break;case 3:if(c.c==0)result=df_queue_production(w.get(),c.a,c.b);break;case 4:result=df_cancel_mine(w.get(),c.a,c.b,c.c);break;case 5:result=df_remove_stairs(w.get(),c.a,c.b,c.c);break;case 6:result=df_place_wall(w.get(),c.a,c.b,c.c);break;case 7:result=df_designate_stockpile(w.get(),c.a,c.b,c.c);break;case 8:result=df_designate_wall(w.get(),c.a,c.b,c.c);break;case 9:result=df_cancel_wall(w.get(),c.a,c.b,c.c);break;case 10:result=df_designate_stonework(w.get(),c.a,c.b,c.c);break;case 11:result=df_queue_stone_block(w.get(),c.a,c.b,c.c);break;case 12:result=df_queue_masonry_kit(w.get(),c.a,c.b,c.c);break;case 13:result=df_queue_smelting(w.get(),c.a,c.b,c.c);break;case 14:result=df_queue_forging(w.get(),c.a,c.b,c.c);break;case 15:result=df_set_coal_deposit(w.get(),c.a,c.b,c.c);break;case 16:result=df_designate_farm(w.get(),c.a,c.b,c.c);break;case 17:result=df_supply_seed(w.get(),c.a,c.b,c.c);break;case 18:result=df_queue_plant(w.get(),c.a,c.b,c.c);break;case 19:if(!c.a&&!c.b&&!c.c)result=df_enable_physical_nutrition(w.get());break;case 20:case 21:result=df_queue_recipe(w.get(),c.kind-14,c.a,c.b,c.c);break;case 22:case 23:result=df_supply_provision(w.get(),c.kind-12,c.a,c.b,c.c);break;case 28:if(!c.a&&!c.b&&!c.c)result=df_enable_long_horizon(w.get());break;case 24:case 25:case 26:case 27:result=df_set_auto_production(w.get(),c.kind==24?0:c.kind-20,c.a,c.b,c.c);break;}if(result)return nullptr;}if(!advance(end))return nullptr;return w.release();}
}
