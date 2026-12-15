#include "shared_staging_requests.h"
#include <cstdlib>
#include <iostream>
#include <new>
#include <utility>
using R=fortress::SharedStagingRequests;
using S=R::State;
static long remaining=-1;
static std::size_t allocations=0;
void* operator new(std::size_t n){
 ++allocations;
 if(remaining==0)throw std::bad_alloc();
 if(remaining>0)--remaining;
 if(void* p=std::malloc(n?n:1))return p;
 throw std::bad_alloc();
}
void* operator new[](std::size_t n){return ::operator new(n);}
void operator delete(void* p)noexcept{std::free(p);}
void operator delete[](void* p)noexcept{std::free(p);}
void operator delete(void* p,std::size_t)noexcept{std::free(p);}
void operator delete[](void* p,std::size_t)noexcept{std::free(p);}
#define CHECK(x) do{if(!(x)){std::cerr<<"Stage586 line "<<__LINE__<<": "<<#x<<'\n';return 1;}}while(0)
static bool reject(const std::vector<uint32_t>& words,uint32_t tiles=128){
 try{(void)R::decode(words,tiles);return false;}catch(const std::invalid_argument&){return true;}
}
static int arbitration(){
 R r(128);
 CHECK(r.enqueue(1,11,10,7,5)==1&&r.enqueue(2,12,10,8,10)==2&&r.enqueue(3,13,10,14,10)==3&&r.enqueue(4,21,20,9,1)==4);
 auto before=r.encode();
 CHECK(!r.enqueue(1,11,30,7,1)&&!r.enqueue(1,10,30,7,1)&&!r.enqueue(1,30,11,7,1)&&!r.enqueue(1,30,30,7,1));
 CHECK(!r.enqueue(0,31,30,7,1)&&!r.enqueue(257,31,30,7,1)&&!r.enqueue(1,128,30,7,1)&&!r.enqueue(1,31,128,7,1)&&!r.enqueue(1,31,30,6,1)&&!r.enqueue(1,31,30,15,1)&&!r.enqueue(1,31,30,7,256));
 CHECK(r.encode()==before&&r.next_id()==5&&r.target_owner(11)==1&&r.next_ready(10)==2&&r.next_ready(20)==4);
 CHECK(!r.acquire(1)&&!r.acquire(3)&&!r.release(2,S::completed)&&r.encode()==before);
 CHECK(r.acquire(2)&&r.acquire(4)&&r.lease(10)==2&&r.lease(20)==4&&!r.next_ready(10));
 CHECK(r.enqueue(5,14,10,12,255)==5&&!r.acquire(5)&&!r.cancel(2)&&!r.release(2,S::queued));
 auto cp=r.encode();auto restored=R::decode(cp,128);CHECK(restored.encode()==cp);
 auto suffix=[](R& v){
  return v.release(2,S::completed)&&v.next_ready(10)==5&&v.cancel(5)&&v.next_ready(10)==3&&
   v.acquire(3)&&v.release(3,S::cancelled)&&v.next_ready(10)==1&&v.acquire(1)&&
   v.lease(10)==1&&v.lease(20)==4&&v.release(1,S::completed)&&v.release(4,S::completed)&&
   !v.target_owner(11)&&!v.lease(10)&&!v.next_ready(10)&&v.enqueue(6,11,10,7,1)==6&&v.acquire(6);
 };
 CHECK(suffix(r)&&suffix(restored)&&r.encode()==restored.encode()&&r.next_id()==7);
 CHECK(!r.release(2,S::completed)&&!r.cancel(3)&&!r.acquire(5)&&r.lease(10)==6);
 CHECK(R::decode(r.encode(),128).encode()==r.encode());
 std::cout<<"PASS Stage586 arbitration priority_fifo=PASS non_preemption=PASS cross_role=PASS independent_leases=PASS stable_ids=PASS continuation=PASS\n";return 0;
}
static int codec(){
 R r(128);CHECK(r.enqueue(1,11,10,7,1)==1&&r.enqueue(2,12,10,8,2)==2&&r.enqueue(3,21,20,14,3)==3&&r.acquire(2)&&r.acquire(3));
 auto good=r.encode();
 const std::vector<uint32_t> exact{1,128,4,3,1,1,11,10,7,1,0,2,2,12,10,8,2,1,3,3,21,20,14,3,1};
 CHECK(good==exact&&r.encoded_words()==25&&R::decode(good,128).encode()==good);
 for(std::size_t i=0;i<good.size();++i){auto b=good;b.resize(i);CHECK(reject(b));}
 const std::vector<std::pair<std::size_t,uint32_t>> mutations{
  {0,2},{1,127},{2,0},{2,5},{3,4097},{3,2},{4,0},{4,2},{5,0},{5,257},
  {6,128},{7,128},{6,10},{8,6},{8,15},{9,256},{10,4},{10,1},
  {11,1},{13,11},{13,10},{14,11},{17,4},{20,12},{20,10},{21,11},{21,10}
 };
 for(auto m:mutations){auto b=good;b[m.first]=m.second;CHECK(reject(b));}
 auto extra=good;extra.push_back(0);CHECK(reject(extra)&&reject(good,127)&&reject(good,0));
 // Empty and entirely historical payloads are canonical; historical
 // target reuse is legal and not confused with a simultaneous owner.
 R empty(128);CHECK(R::decode(empty.encode(),128).encode()==empty.encode());
 CHECK(r.release(2,S::completed)&&r.enqueue(4,12,10,8,5)==4&&r.acquire(4));
 CHECK(R::decode(r.encode(),128).encode()==r.encode());
 std::cout<<"PASS Stage586 codec exact_words=25 truncations="<<good.size()<<" mutations="<<mutations.size()<<" historical_reuse=PASS\n";return 0;
}
static int faults(){
 R base(128);CHECK(base.enqueue(1,11,10,7,1)==1&&base.enqueue(2,12,10,8,2)==2);
 const auto before=base.encode();
 R control=base;auto count=allocations;CHECK(control.enqueue(3,13,10,14,3)==3);auto admission=allocations-count;auto expected=control.encode();
 CHECK(admission>0);
 for(std::size_t k=0;k<admission;++k){
  R q=base;bool caught=false;remaining=long(k);
  try{(void)q.enqueue(3,13,10,14,3);}catch(const std::bad_alloc&){caught=true;}
  remaining=-1;CHECK(caught&&q.encode()==before&&q.next_id()==3&&q.enqueue(3,13,10,14,3)==3&&q.encode()==expected);
 }
 count=allocations;auto decoded=R::decode(expected,128);auto decoding=allocations-count;
 CHECK(decoding>0&&decoded.encode()==expected);
 for(std::size_t k=0;k<decoding;++k){
  bool caught=false;remaining=long(k);
  try{(void)R::decode(expected,128);}catch(const std::bad_alloc&){caught=true;}
  remaining=-1;CHECK(caught&&base.encode()==before&&R::decode(expected,128).encode()==expected);
 }
 // These state transitions are deliberately allocation-free.
 count=allocations;remaining=0;
 bool ok=control.acquire(3)&&control.cancel(1)&&control.release(3,S::completed)&&control.acquire(2)&&control.release(2,S::cancelled);
 remaining=-1;CHECK(ok&&allocations==count);
 std::cout<<"PASS Stage586 faults admission="<<admission<<" decode="<<decoding<<" exhaustive=PASS rollback_retry=PASS allocation_free_transitions=PASS\n";return 0;
}
static int capacity(){
 R r(128);
 for(uint32_t i=1;i<=R::record_limit;++i){CHECK(r.enqueue(1,11,10,7,1)==i&&r.cancel(i));}
 auto cp=r.encode();CHECK(r.next_id()==R::record_limit+1&&!r.enqueue(1,11,10,7,1)&&r.encode()==cp&&!r.target_owner(11));
 CHECK(R::decode(cp,128).encode()==cp);
 std::cout<<"PASS Stage586 capacity records="<<R::record_limit<<" bounded_rejection=PASS monotonic_ids=PASS\n";return 0;
}
int main(){return arbitration()||codec()||faults()||capacity();}
