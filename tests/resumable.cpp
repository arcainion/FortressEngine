#include "fortress.h"
#include <vector>
#include <iostream>
#include <cstdint>
#define CHECK(x) do{if(!(x)){std::cerr<<#x<<" line "<<__LINE__<<'\n';return 1;}}while(0)
static std::vector<uint8_t> save(DFWorld* w){uint32_t n=0;if(df_save_size(w,&n))return {};std::vector<uint8_t>b(n);if(df_save(w,b.data(),n))return {};return b;}
static void put(std::vector<uint8_t>& b,size_t i,uint32_t v){for(int k=0;k<4;++k)b[i+k]=uint8_t(v>>(8*k));}
int main(){DFConfig c{64,64,3,1,42};auto w=df_create(&c);CHECK(w);auto b=save(w);df_destroy(w);
// Transform a canonical fixture into a version-1 save with a long serpentine corridor.
b.erase(b.end()-16,b.end()-4);put(b,4,1);
for(int y=0;y<64;++y)for(int x=0;x<64;++x){bool open=y<63&&(y%2==0||(x==((y/2)%2==0?62:0)));size_t off=76+28*(64*64+y*64+x);put(b,off,open?0:1);put(b,off+4,open?0:5);put(b,off+20,0);put(b,off+24,0);}
// The final corridor row is y=62, entered from x=62, goal face at x=0.
uint32_t h=2166136261u;for(size_t i=0;i<b.size()-4;++i)h=(h^b[i])*16777619u;put(b,b.size()-4,h);
w=df_load(b.data(),uint32_t(b.size()));CHECK(w);CHECK(!df_designate_mine(w,0,63,1));CHECK(df_connected(w,0,0,1,0,62,1)==1);
bool deferred=false;for(int t=0;t<20&&!deferred;++t){CHECK(!df_step(w,1));DFWorkStats s{};CHECK(!df_get_work_stats(w,&s));CHECK(s.expansions<=1000);deferred=s.deferred>0;}CHECK(deferred);auto mid=save(w);auto l=df_load(mid.data(),uint32_t(mid.size()));CHECK(l&&save(l)==mid);
for(int t=0;t<6000&&df_copy_jobs(w,nullptr,0);++t){CHECK(!df_step(w,1)&&!df_step(l,1));DFWorkStats s{};CHECK(!df_get_work_stats(w,&s)&&s.expansions<=1000);}
CHECK(df_copy_jobs(w,nullptr,0)==0);CHECK(save(w)==save(l));DFStats s{};CHECK(!df_get_stats(w,&s));std::cout<<"Long corridor completed at tick "<<s.tick<<"; mid-search restore matches; v1 migration passed\n";df_destroy(w);df_destroy(l);}
