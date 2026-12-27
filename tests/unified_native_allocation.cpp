// Standalone native fault-injection executable. Not linked into the public ABI.
#include <cstdlib>
#include <new>
#include <limits>
#include <cstdio>
namespace fault {
 constexpr size_t off=std::numeric_limits<size_t>::max();
 static size_t countdown=off,calls=0;
 static bool fired=false;
 void* allocate(size_t n){
  ++calls;if(countdown!=off){if(!countdown){countdown=off;fired=true;throw std::bad_alloc();}--countdown;}
  if(auto p=std::malloc(n?n:1))return p;throw std::bad_alloc();
 }
}
void* operator new(size_t n){return fault::allocate(n);}
void* operator new[](size_t n){return fault::allocate(n);}
void operator delete(void* p)noexcept{std::free(p);}
void operator delete[](void* p)noexcept{std::free(p);}
void operator delete(void* p,size_t)noexcept{std::free(p);}
void operator delete[](void* p,size_t)noexcept{std::free(p);}
void* operator new(size_t n,const std::nothrow_t&)noexcept{try{return fault::allocate(n);}catch(...){return nullptr;}}
void* operator new[](size_t n,const std::nothrow_t&)noexcept{try{return fault::allocate(n);}catch(...){return nullptr;}}
void operator delete(void* p,const std::nothrow_t&)noexcept{std::free(p);}
void operator delete[](void* p,const std::nothrow_t&)noexcept{std::free(p);}
#include "../src/engine.cpp"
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
  fault::fired=false;fault::countdown=index;int rc=invoke(candidate.get(),output,rows);fault::countdown=fault::off;
  CHECK(fault::fired);
  if(rc){++failed;CHECK(output==-123&&std::memcmp(rows,sentinel,sizeof(rows))==0&&save(candidate.get())==before);
   CHECK(!invoke(candidate.get(),output,rows)&&output==expected&&save(candidate.get())==after);
  }else{++success;CHECK(output==expected&&save(candidate.get())==after);}
  if(trace)CHECK(std::memcmp(rows,canonical,size_t(expected)*sizeof(rows[0]))==0);
 }
 CHECK(failed>0);std::printf("native allocation sweep op=%s allocations=%zu sampled=%zu rejected=%zu recovered=%zu PASS\n",trace?"trace":"batch",allocations,positions.size(),failed,success);
}
int main(){sweep(false);sweep(true);}
