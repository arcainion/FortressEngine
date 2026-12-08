#include "fortress.h"
#include <iostream>
#include <vector>
#include <map>
#include <tuple>
#include <memory>
#define CHECK(x) do{if(!(x)){std::cerr<<"failure line "<<__LINE__<<": "<<#x<<'\n';return 1;}}while(0)
using World=std::unique_ptr<DFWorld,decltype(&df_destroy)>;
static std::vector<uint8_t> save(DFWorld* w){uint32_t n=0;if(df_save_size(w,&n))return {};std::vector<uint8_t> b(n);if(df_save(w,b.data(),n))return {};return b;}
static DFTile tile(DFWorld* w,int x,int y,int z){DFTile t{};df_get_tile(w,x,y,z,&t);return t;}
static auto inventory(DFWorld* w){std::map<std::tuple<int,int,int>,int> r;DFConfig c{};df_get_config(w,&c);for(int z=0;z<c.levels;++z)for(int y=0;y<c.height;++y)for(int x=0;x<c.width;++x){auto t=tile(w,x,y,z);if(t.material)++r[{t.material,t.hardness,t.ore}];}return r;}
int main(){
 DFConfig c{8,8,8,5,42};World w(df_create(&c),df_destroy);CHECK(w);auto initial=save(w.get());CHECK(!df_journal_begin(w.get()));CHECK(!df_enable_populated_structural(w.get()));CHECK(!df_enable_incremental_structural(w.get()));CHECK(!df_enable_localized_structural(w.get()));CHECK(!df_enable_structural_cooldown(w.get()));CHECK(!df_enable_burial(w.get()));CHECK(!df_enable_burial_survival(w.get()));CHECK(!df_enable_rescue(w.get()));CHECK(!df_enable_rescue_pathfinding(w.get()));CHECK(!df_enable_concurrent_rescue(w.get()));
 DFDwarf ds[5]{};CHECK(df_copy_dwarves(w.get(),ds,5)==5);for(int i:{3,4}){std::cerr<<i<<" "<<ds[i].x<<","<<ds[i].y<<","<<ds[i].z<<"\n";CHECK(!df_place_wall(w.get(),ds[i].x,ds[i].y,ds[i].z+1));}
 uint32_t tick=0,peak=0,peakJobs=0;bool sawBurial=false,sawTravel=false;DFRescueStats st{};
 for(;tick<250&&st.recovered<2;){CHECK(!df_step(w.get(),1));++tick;uint32_t ops=0,count=0;CHECK(!df_get_rescue_search_ops(w.get(),&ops)&&ops<=4096);peak=std::max(peak,ops);CHECK(!df_get_buried_count(w.get(),&count));sawBurial|=count>0;CHECK(!df_get_rescue_stats(w.get(),&st));uint32_t jobs=0;CHECK(!df_get_concurrent_rescue_count(w.get(),&jobs));peakJobs=std::max(peakJobs,jobs);sawTravel|=jobs&&ops>0;auto cp=save(w.get());World copy(df_load(cp.data(),cp.size()),df_destroy);CHECK(copy&&save(copy.get())==cp);}
 std::cerr<<"recovered="<<st.recovered<<" peak="<<peakJobs<<"\n";CHECK(sawBurial&&st.recovered==2&&peakJobs>=2);DFBurialWorker b{};CHECK(!df_get_burial_worker(w.get(),5,&b)&&!b.buried&&b.health>0);std::vector<DFCommand> j(df_journal_count(w.get()));CHECK(df_journal_copy(w.get(),j.data(),j.size())==int(j.size()));World replay(df_replay(initial.data(),initial.size(),j.data(),j.size(),tick),df_destroy);CHECK(replay&&save(replay.get())==save(w.get()));std::cout<<"rescue PASS ticks="<<tick<<" peak_search="<<peak<<" peak_jobs="<<peakJobs<<" travel="<<sawTravel<<" health="<<b.health<<"\n";
}
