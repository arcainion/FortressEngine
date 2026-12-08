#include "fortress.h"
#include <vector>
#include <iostream>
#include <cstdlib>
#define CHECK(x) do{if(!(x)){std::cerr<<#x<<" line "<<__LINE__<<'\n';return 1;}}while(0)
static std::vector<uint8_t> save(DFWorld* w){uint32_t n=0;if(df_save_size(w,&n))return {};std::vector<uint8_t>b(n);if(df_save(w,b.data(),n))return {};return b;}
static void put(std::vector<uint8_t>& b,size_t i,uint32_t v){for(int k=0;k<4;++k)b[i+k]=uint8_t(v>>(8*k));}
static void hash(std::vector<uint8_t>& b){uint32_t h=2166136261u;for(size_t i=0;i<b.size()-4;++i)h=(h^b[i])*16777619u;put(b,b.size()-4,h);}
int main(){DFConfig c{64,4,3,1,42};auto w=df_create(&c);CHECK(w);auto legacy=save(w);put(legacy,4,2);hash(legacy);auto old=df_load(legacy.data(),uint32_t(legacy.size()));CHECK(old);df_destroy(old);CHECK(!df_designate_mine(w,63,0,1));bool accepted=false;for(int i=0;i<20&&!accepted;++i){CHECK(!df_step(w,1));DFPortalWorkStats p{};DFWorkStats s{};CHECK(!df_get_portal_work_stats(w,&p)&&!df_get_work_stats(w,&s));CHECK(p.operations<=s.expansions&&s.expansions<=1000);accepted=p.accepted>0;}CHECK(accepted);auto mid=save(w);auto l=df_load(mid.data(),uint32_t(mid.size()));CHECK(l&&save(l)==mid);
// Add an unrelated stair connection while a completed hierarchical route exists.
for(auto world:{w,l})CHECK(!df_set_stairs(world,0,3,1));CHECK(save(w)==save(l));auto before=save(w);auto bad=before; // last route is the single worker's explicit path
// Corrupt its final coordinate, then recompute checksum: structural validation must reject it.
put(bad,bad.size()-8,UINT32_MAX);hash(bad);CHECK(!df_load(bad.data(),uint32_t(bad.size())));
for(int i=0;i<1000&&df_copy_jobs(w,nullptr,0);++i){DFDwarf a{},b{};CHECK(df_copy_dwarves(w,&a,1)==1);CHECK(!df_step(w,1)&&!df_step(l,1));CHECK(df_copy_dwarves(w,&b,1)==1);CHECK(std::abs(a.x-b.x)+std::abs(a.y-b.y)+std::abs(a.z-b.z)<=1);DFTile t{};CHECK(!df_get_tile(w,b.x,b.y,b.z,&t)&&t.material==0);}
CHECK(!df_copy_jobs(w,nullptr,0)&&save(w)==save(l));df_destroy(w);df_destroy(l);std::cout<<"Autonomous portal route accepted; v2 migration, explicit path restoration, addition retention, invalid path rejection and completion passed\n";}
