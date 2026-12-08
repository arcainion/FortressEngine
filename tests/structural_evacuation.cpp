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
int main(){DFConfig c{8,8,8,1,42};World w(df_create(&c),df_destroy);CHECK(w);auto initial=save(w.get());CHECK(df_enable_structural_evacuation(w.get())<0);CHECK(!df_journal_begin(w.get()));CHECK(!df_enable_populated_structural(w.get()));CHECK(!df_enable_incremental_structural(w.get()));CHECK(!df_enable_structural_evacuation(w.get()));CHECK(!df_enable_structural_evacuation(w.get()));
#ifdef LOCALIZED_TEST
CHECK(!df_enable_localized_structural(w.get()));
#endif
DFDwarf d{};CHECK(df_copy_dwarves(w.get(),&d,1)==1);int x=d.x,y=d.y,z=d.z;CHECK(!df_place_wall(w.get(),x,y,z+1));auto before=inventory(w.get());DFStructuralImpact st{};uint64_t escapes=0;CHECK(!df_step(w.get(),1));CHECK(!df_get_structural_escapes(w.get(),&escapes)&&escapes==1);CHECK(!df_get_structural_impact(w.get(),&st)&&!st.hits&&!st.deaths&&!st.blocked);CHECK(tile(w.get(),x,y,z).material==1&&tile(w.get(),x,y,z+1).material==0);CHECK(df_copy_dwarves(w.get(),&d,1)==1&&d.health==10000&&(d.x!=x||d.y!=y));CHECK(inventory(w.get())==before);auto cp=save(w.get());CHECK(cp[4]==30);World copy(df_load(cp.data(),cp.size()),df_destroy);CHECK(copy&&save(copy.get())==cp);CHECK(!df_step(w.get(),20)&&!df_step(copy.get(),20));CHECK(save(copy.get())==save(w.get()));CHECK(inventory(w.get())==before);std::vector<DFCommand> j(df_journal_count(w.get()));CHECK(df_journal_copy(w.get(),j.data(),j.size())==int(j.size()));World replay(df_replay(initial.data(),initial.size(),j.data(),j.size(),21),df_destroy);CHECK(replay&&save(replay.get())==save(w.get()));std::cout<<"Emergency evacuation, collapse, conservation and replay PASS\n";}
