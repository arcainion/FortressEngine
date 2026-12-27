// Standalone native fault-injection executable. Not linked into the public ABI.
#include <cstdlib>
#include <new>
#include <limits>
#include <cstdio>
#include <exception>
// Parse the native implementation before Windows SDK legacy macros (far/near).
#include "../src/engine.cpp"
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <dbghelp.h>
#endif
namespace fault {
 constexpr size_t off=std::numeric_limits<size_t>::max();
 extern size_t countdown,calls;
 extern bool fired;
#ifdef _WIN32
 extern void* frames[48];extern unsigned frame_count;
#endif
}
static size_t last_index=0;
static const char* last_op="startup";
static void termination(){std::fprintf(stderr,"TERMINATE operation=%s injection=%zu fired=%d\n",last_op,last_index,int(fault::fired));std::fflush(stderr);
#ifdef _WIN32
 fault::countdown=fault::off;HANDLE process=GetCurrentProcess();
 SymSetOptions(SYMOPT_LOAD_LINES|SYMOPT_UNDNAME|SYMOPT_DEFERRED_LOADS);
 const bool symbols=SymInitialize(process,nullptr,TRUE)!=FALSE;
 for(unsigned i=0;i<fault::frame_count;++i){
  alignas(SYMBOL_INFO) unsigned char buffer[sizeof(SYMBOL_INFO)+MAX_SYM_NAME]{};auto info=reinterpret_cast<SYMBOL_INFO*>(buffer);info->SizeOfStruct=sizeof(SYMBOL_INFO);info->MaxNameLen=MAX_SYM_NAME;
  DWORD64 address=reinterpret_cast<DWORD64>(fault::frames[i]),displacement=0;IMAGEHLP_LINE64 line{};line.SizeOfStruct=sizeof(line);DWORD offset=0;
  bool named=symbols&&SymFromAddr(process,address,&displacement,info);bool located=symbols&&SymGetLineFromAddr64(process,address,&offset,&line);
  std::fprintf(stderr,"ALLOCATION_FRAME %u %p %s %s:%lu\n",i,fault::frames[i],named?info->Name:"?",located?line.FileName:"?",located?line.LineNumber:0);
 }
 if(symbols)SymCleanup(process);
#endif
 std::fflush(stderr);std::abort();}
#include "../src/coordinator/unified_production_session.h"
#define CHECK(x) do{if(!(x)){std::fprintf(stderr,"FAIL %d %s\n",__LINE__,#x);std::abort();}}while(false)
using Bytes=std::vector<uint8_t>;
static Bytes save(DFWorld* w){uint32_t n=0;CHECK(!df_save_size(w,&n));Bytes b(n);CHECK(!df_save(w,b.data(),n));return b;}
static std::unique_ptr<DFWorld> load(const Bytes& b){auto w=std::unique_ptr<DFWorld>(df_load(b.data(),uint32_t(b.size())));CHECK(w);return w;}
static void sweep(bool trace){
 DFConfig c{12,12,3,trace?1:0,42};std::unique_ptr<DFWorld> w(df_create(&c));CHECK(w);
 CHECK(!df_designate_stockpile(w.get(),1,1,1)&&!df_enable_physical_nutrition(w.get())&&!df_enable_long_horizon(w.get()));
 int id=-1;
 if(trace){
  DFDwarf d{};CHECK(df_copy_dwarves(w.get(),&d,1)==1);
  CHECK(!df_import_profile_material(w.get(),1,d.x,d.y,d.z,&id)&&id==1);
  CHECK(!df_designate_stonework(w.get(),3,3,1)&&!df_queue_recipe(w.get(),1,3,3,1));
  CHECK(!df_step(w.get(),3));
 }else{
  CHECK(!df_import_profile_material(w.get(),2,3,3,1,&id)&&id==1);
  CHECK(!df_import_profile_material(w.get(),5,4,3,1,&id)&&id==2);
 }
 auto before=save(w.get());
 DFMaterialConversion u{3,1,2,4,4,1};
 auto invoke=[&](DFWorld* target,int& output,DFNativeProductionEvent* rows){return trace?df_step_production_trace(target,rows,8,&output):df_convert_material_batch(target,&u,1,&output,1);};
 int expected=-123;DFNativeProductionEvent canonical[8]{};auto start=fault::calls;
 CHECK(!invoke(w.get(),expected,canonical));auto allocations=fault::calls-start;
 CHECK(allocations>0&&expected>0);auto after=save(w.get());
 std::set<size_t> positions;
 for(size_t i=0;i<std::min(size_t(32),allocations);++i){positions.insert(i);positions.insert(allocations-1-i);}
 for(size_t i=0;i<32;++i)positions.insert(i*(allocations-1)/31);
 size_t failed=0,success=0;
 for(auto index:positions){
  auto candidate=load(before);int output=-123;DFNativeProductionEvent rows[8]{};std::memset(rows,0xa5,sizeof(rows));unsigned char sentinel[sizeof(rows)];std::memcpy(sentinel,rows,sizeof(rows));
  last_op=trace?"trace":"batch";last_index=index;fault::fired=false;fault::countdown=index;int rc=invoke(candidate.get(),output,rows);fault::countdown=fault::off;
  CHECK(fault::fired);
  if(rc){++failed;CHECK(output==-123&&std::memcmp(rows,sentinel,sizeof(rows))==0&&save(candidate.get())==before);
   CHECK(!invoke(candidate.get(),output,rows)&&output==expected&&save(candidate.get())==after);
  }else{++success;CHECK(output==expected&&save(candidate.get())==after);}
  if(trace)CHECK(std::memcmp(rows,canonical,size_t(expected)*sizeof(rows[0]))==0);
 }
 CHECK(failed>0);std::printf("native allocation sweep op=%s allocations=%zu sampled=%zu rejected=%zu recovered=%zu PASS\n",trace?"trace":"batch",allocations,positions.size(),failed,success);
}
static void multiworld(){
 using namespace fortress::coordinator;
 DFConfig cfg{12,12,3,0,42};NativeWorld a(df_create(&cfg)),b(df_create(&cfg));CHECK(a&&b);
 for(auto* w:{a.get(),b.get()})CHECK(!df_designate_stockpile(w,1,1,1)&&!df_enable_physical_nutrition(w)&&!df_enable_long_horizon(w));
 int uid=-1;CHECK(!df_import_profile_material(a.get(),4,3,3,1,&uid)&&uid==1);
 PhysicalExchange e(71,42);auto source=e.import_new(save(a.get())),target=e.import_new(save(b.get()));CHECK(source&&target&&e.enroll(*source,uid)==1);
 auto p=ProductionExchange::migrate(e.snapshot());CHECK(p);auto l=ProductionSession::migrate(p->snapshot());CHECK(l);auto u=UnifiedProductionSession::migrate(l->snapshot());CHECK(u);
 for(bool arrival:{false,true}){
  auto prior=u->snapshot();auto invoke=[&](UnifiedProductionSession& s){return arrival?s.settle({71,1},TransferStage::arrived):s.depart({{71,1},1,*source,*target,{4,4,1}});};
  auto start=fault::calls;CHECK(invoke(*u));auto n=fault::calls-start;auto expected=u->snapshot();CHECK(n>0);
  // Retain first/last and evenly distributed allocations, including native
  // extraction/import and coordinator reconciliation; never skip a fired fault.
  std::set<size_t> indices;for(size_t i=0;i<std::min(size_t(12),n);++i){indices.insert(i);indices.insert(n-1-i);}for(size_t i=0;i<32;++i)indices.insert(i*(n-1)/31);
  size_t failed=0,success=0;
  for(auto index:indices){auto candidate=UnifiedProductionSession::restore(prior);CHECK(candidate);last_op=arrival?"arrive":"depart";last_index=index;
   fault::fired=false;fault::countdown=index;bool rc=invoke(*candidate);fault::countdown=fault::off;CHECK(fault::fired);
   if(!rc){++failed;CHECK(candidate->snapshot()==prior);CHECK(invoke(*candidate));}else ++success;
   CHECK(candidate->snapshot()==expected);
  }
  CHECK(failed>0);std::printf("multiworld allocation op=%s allocations=%zu sampled=%zu rejected=%zu recovered=%zu PASS\n",arrival?"arrive":"depart",n,indices.size(),failed,success);
 }
}
int main(){std::set_terminate(termination);sweep(false);sweep(true);multiworld();return 0;}
