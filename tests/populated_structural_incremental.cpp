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
int main(){DFConfig c{32,32,16,1,42};World w(df_create(&c),df_destroy);CHECK(w);auto initial=save(w.get());CHECK(!df_journal_begin(w.get()));CHECK(!df_enable_populated_structural(w.get()));auto legacy=save(w.get());World old(df_load(legacy.data(),legacy.size()),df_destroy);CHECK(old);CHECK(!df_enable_incremental_structural(w.get()));CHECK(!df_enable_incremental_structural(w.get()));CHECK(df_enable_hydrology(w.get())<0);DFDwarf d{};CHECK(df_copy_dwarves(w.get(),&d,1)==1);int x=d.x,y=d.y,z=d.z;CHECK(!df_place_wall(w.get(),x,y,z+1)); // Seal horizontal exits so the worker remains beneath the unsupported block.
for(auto p:std::vector<std::pair<int,int>>{{x-1,y},{x+1,y},{x,y-1},{x,y+1}}) if(p.first>=0&&p.first<c.width&&p.second>=0&&p.second<c.height&&!tile(w.get(),p.first,p.second,z).material) CHECK(!df_place_wall(w.get(),p.first,p.second,z));
// Ensure ceiling is disconnected from walls (six-face adjacency).
auto before=inventory(w.get());DFStructuralImpact st{};DFStructuralSchedule sc{};unsigned ticks=0;bool retrySaved=false;for(;ticks<300;){CHECK(!df_step(w.get(),1));++ticks;CHECK(!df_get_structural_schedule(w.get(),&sc)&&sc.operations<=4096);CHECK(!df_get_structural_impact(w.get(),&st));CHECK(tile(w.get(),x,y,z).material==0);CHECK(inventory(w.get())==before);auto b=save(w.get());CHECK(!b.empty()&&b[4]==29);World restored(df_load(b.data(),b.size()),df_destroy);CHECK(restored&&save(restored.get())==b);if(b[36]==1){retrySaved=true;auto bad=b;bad[36]=0;uint32_t h=2166136261u;for(size_t i=0;i<bad.size()-4;++i){h^=bad[i];h*=16777619u;}for(int i=0;i<4;++i)bad[bad.size()-4+i]=uint8_t(h>>(8*i));CHECK(!df_load(bad.data(),bad.size()));}if(st.deaths)break;}
CHECK(retrySaved);CHECK(st.deaths==1&&st.hits>=10&&st.blocked>=st.hits&&st.health_lost>=10000);auto cp=save(w.get());World copy(df_load(cp.data(),cp.size()),df_destroy);CHECK(copy);CHECK(!df_step(w.get(),10)&&!df_step(copy.get(),10));ticks+=10;CHECK(save(copy.get())==save(w.get()));CHECK(!df_get_structural_impact(w.get(),&st)&&st.deaths==1);CHECK(inventory(w.get())==before);std::vector<DFCommand> j(df_journal_count(w.get()));CHECK(df_journal_copy(w.get(),j.data(),j.size())==int(j.size()));World replay(df_replay(initial.data(),initial.size(),j.data(),j.size(),ticks),df_destroy);CHECK(replay&&save(replay.get())==save(w.get()));std::cout<<"Incremental populated collapse retries, fatality, conservation, save/load and replay PASS ticks="<<ticks<<" hits="<<st.hits<<" deaths="<<st.deaths<<" blocked="<<st.blocked<<" health_lost="<<st.health_lost<<"\n";
}
