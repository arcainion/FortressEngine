#include "construction_projects.h"
#include <iostream>
#include <cstdlib>
#include <new>
#include <string>
using Registry=fortress::ConstructionProjects;
static long fail_after=-1;
void* operator new(size_t n){if(fail_after==0)throw std::bad_alloc();if(fail_after>0)--fail_after;if(void* p=std::malloc(n?n:1))return p;throw std::bad_alloc();}
void* operator new[](size_t n){return ::operator new(n);}
void operator delete(void* p)noexcept{std::free(p);}
void operator delete[](void* p)noexcept{std::free(p);}
void operator delete(void* p,size_t)noexcept{std::free(p);}
void operator delete[](void* p,size_t)noexcept{std::free(p);}
#define CHECK(x) do{if(!(x)){std::cerr<<__LINE__<<": "<<#x<<'\n';return 1;}}while(0)
static bool reject(const std::vector<uint32_t>& v,uint32_t tiles=128){try{(void)Registry::decode(v,tiles);return false;}catch(const std::invalid_argument&){return true;}}
static int lifecycle(){
 Registry r(128);CHECK(r.create(5,{8,4})==1&&r.create(9,{9,5})==2&&r.create(9,{6},{1})==3&&r.create(9,{7})==4);
 auto cp=r.encode();CHECK(!r.create(1,{4,20})&&!r.create(1,{20,20})&&!r.create(256,{20})&&!r.create(1,{128})&&!r.create(1,{20},{99})&&r.encode()==cp);
 CHECK(r.owner(4)==1&&r.owner(9)==2&&r.next_ready()==2&&!r.activate(3)&&!r.complete(1));
 CHECK(r.activate(2)&&r.next_ready()==4&&r.activate(4)&&r.cancel(4)&&r.owner(7)==0);
 CHECK(r.create(2,{7},{2})==5&&r.next_ready()==1&&r.activate(1)&&r.complete(1));
 CHECK(r.next_ready()==3&&r.activate(3)&&r.complete(2)&&r.ready(5));
 CHECK(!r.cancel(1)&&!r.activate(2)&&!r.complete(4)&&r.owner(4)==0&&r.owner(6)==3);
 CHECK(r.create(8,{4},{1})==6&&r.create(1,{10})==7&&r.create(7,{11},{7})==8&&r.cancel(7));
 CHECK(!r.ready(8)&&!r.activate(8)&&!r.create(1,{12},{7})&&r.next_ready()==6);
 auto restored=Registry::decode(r.encode(),128);CHECK(restored.encode()==r.encode()&&restored.next_id()==9);
 CHECK(r.activate(6)&&restored.activate(6)&&r.complete(6)&&restored.complete(6)&&r.encode()==restored.encode());
 std::cout<<"PASS Stage576 lifecycle stable_ids=8 priority_ties=PASS dependency_gate=PASS cancellation=PASS continuation=PASS\n";return 0;
}
static int malformed(){
 Registry r(128);CHECK(r.create(1,{4,8})==1&&r.create(2,{5},{1})==2);auto good=r.encode();CHECK(Registry::decode(good,128).encode()==good);
 for(size_t i=0;i<good.size();++i){auto bad=good;bad.resize(i);CHECK(reject(bad));}
 // record1 at 4, record2 at 11: id,priority,state,target count,dependency count,targets,deps.
 for(auto m:std::vector<std::pair<size_t,uint32_t>>{{0,2},{1,129},{2,99},{3,257},{4,2},{5,256},{6,4},{7,0},{7,257},{8,65},{9,8},{10,128},{11,1},{13,1},{13,2},{14,0},{16,4},{17,0},{17,2},{17,99}}){auto bad=good;bad[m.first]=m.second;CHECK(reject(bad));}
 auto trailing=good;trailing.push_back(0);CHECK(reject(trailing)&&reject(good,127));
 std::cout<<"PASS Stage576 malformed truncations="<<good.size()<<" mutations=20 trailing=PASS world_binding=PASS\n";return 0;
}
static int capacity(){
 Registry r(8192);std::vector<uint32_t> targets(256);for(uint32_t i=0;i<16;++i){for(uint32_t j=0;j<256;++j)targets[j]=i*256+j;CHECK(r.create(0,targets)==i+1);}
 auto before=r.encode();CHECK(!r.create(0,{4096})&&r.encode()==before&&Registry::decode(before,8192).encode()==before);
 Registry q(512);for(uint32_t i=0;i<256;++i){CHECK(q.create(0,{i})==i+1&&q.cancel(i+1));}before=q.encode();CHECK(!q.create(0,{300})&&q.next_id()==257&&q.encode()==before&&Registry::decode(before,512).encode()==before);
 std::cout<<"PASS Stage576 capacity historical_records=256 historical_members=4096 bounded_rejection=PASS\n";return 0;
}
static int faults(){
 Registry source(128);CHECK(source.create(1,{4})==1);auto before=source.encode();auto control=source;CHECK(control.create(2,{5,6},{1})==2);auto expected=control.encode();unsigned rejected=0,success=0;
 for(long point=0;point<16;++point){auto r=source;std::vector<uint32_t> t{5,6},d{1};uint32_t id=0;fail_after=point;try{id=r.create(2,std::move(t),std::move(d));}catch(const std::bad_alloc&){}fail_after=-1;
  if(!id){++rejected;CHECK(r.encode()==before&&r.next_id()==2&&r.create(2,{5,6},{1})==2);}else ++success;
  CHECK(r.encode()==expected);
 }CHECK(rejected&&success);
 std::cout<<"PASS Stage576 faults sampled=16 rejected="<<rejected<<" success="<<success<<" rollback_retry=PASS\n";return 0;
}
int main(){return lifecycle()||malformed()||capacity()||faults();}
