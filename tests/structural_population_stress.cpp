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
#include <algorithm>
#include <chrono>
#include <cstdlib>
int main(int argc,char** argv){
 int population=argc>1?std::atoi(argv[1]):100, ticks=argc>2?std::atoi(argv[2]):200, stride=argc>3?std::atoi(argv[3]):3;
 CHECK(population>=1&&population<=1000&&ticks>=2&&ticks<=10000&&stride>=1);
 DFConfig c{64,64,16,population,42};World w(df_create(&c),df_destroy);CHECK(w);auto initial=save(w.get());CHECK(!initial.empty());CHECK(!df_journal_begin(w.get()));CHECK(!df_enable_populated_structural(w.get()));CHECK(!df_enable_incremental_structural(w.get()));CHECK(!df_enable_structural_evacuation(w.get()));CHECK(!df_enable_localized_structural(w.get()));CHECK(!df_enable_structural_cooldown(w.get()));
 std::vector<DFDwarf> ds(population);CHECK(df_copy_dwarves(w.get(),ds.data(),population)==population);int placed=0;
 for(int i=0;i<population;i+=stride){auto d=ds[i];if(!tile(w.get(),d.x,d.y,d.z+1).material){CHECK(!df_place_wall(w.get(),d.x,d.y,d.z+1));++placed;}}
 CHECK(placed>0);auto before=inventory(w.get());std::vector<double> ms;DFStructuralSchedule sc{};DFStructuralImpact st{};uint32_t peak=0,ops=0;std::vector<int> prev(population,10000),last(population,-100);uint64_t escapes=0;
 for(int k=1;k<=ticks;++k){auto t=std::chrono::steady_clock::now();CHECK(!df_step(w.get(),1));ms.push_back(std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t).count());CHECK(!df_get_structural_schedule(w.get(),&sc)&&sc.operations<=4096);ops=std::max(ops,sc.operations);uint32_t pending=0;CHECK(!df_get_deferred_collapse(w.get(),&pending));peak=std::max(peak,pending);CHECK(df_copy_dwarves(w.get(),ds.data(),population)==population);for(int i=0;i<population;++i){CHECK(tile(w.get(),ds[i].x,ds[i].y,ds[i].z).material==0);if(prev[i]-ds[i].health>900){CHECK(k-last[i]>=10);last[i]=k;}prev[i]=ds[i].health;}
 if(k==ticks/2){auto cp=save(w.get());World copy(df_load(cp.data(),cp.size()),df_destroy);CHECK(copy&&save(copy.get())==cp);CHECK(!df_step(copy.get(),1));auto expected=save(copy.get());CHECK(!df_step(w.get(),1));CHECK(save(w.get())==expected);++k;CHECK(df_copy_dwarves(w.get(),ds.data(),population)==population);for(int i=0;i<population;++i)prev[i]=ds[i].health;}}
 CHECK(inventory(w.get())==before);CHECK(!df_get_structural_impact(w.get(),&st));CHECK(!df_get_structural_escapes(w.get(),&escapes));DFStructuralStats ss{};CHECK(!df_get_structural_stats(w.get(),&ss));std::vector<DFCommand> j(df_journal_count(w.get()));CHECK(df_journal_copy(w.get(),j.data(),j.size())==int(j.size()));World replay(df_replay(initial.data(),initial.size(),j.data(),j.size(),ticks),df_destroy);CHECK(replay&&save(replay.get())==save(w.get()));std::sort(ms.begin(),ms.end());double p95=ms[(ms.size()*95+99)/100-1];std::cout<<"population="<<population<<" ticks="<<ticks<<" placed="<<placed<<" escapes="<<escapes<<" moves="<<ss.displacements<<" hits="<<st.hits<<" deaths="<<st.deaths<<" blocked="<<st.blocked<<" peak_queue="<<peak<<" max_ops="<<ops<<" p95_ms="<<p95<<" max_ms="<<ms.back()<<" conservation=PASS replay=PASS checkpoint=PASS\n";return p95<25&&ms.back()<100?0:2;
}
