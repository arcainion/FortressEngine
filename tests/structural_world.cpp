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
int main(){DFConfig c{8,8,8,0,42};World w(df_create(&c),df_destroy);CHECK(w);auto initial=save(w.get());CHECK(!initial.empty());CHECK(!df_journal_begin(w.get()));CHECK(!df_enable_structural(w.get()));CHECK(df_enable_hydrology(w.get())<0);CHECK(df_set_stairs(w.get(),3,3,4)<0);CHECK(df_designate_stockpile(w.get(),3,3,4)<0);CHECK(df_designate_mine(w.get(),3,3,3)<0);
// Build a supported pillar with an overhanging block, then remove the pillar.
CHECK(!df_place_wall(w.get(),3,3,4));CHECK(!df_place_wall(w.get(),3,3,5));CHECK(!df_place_wall(w.get(),4,3,5));DFStructuralStats st{};CHECK(!df_get_structural_stats(w.get(),&st)&&st.unsupported==0);CHECK(!df_fluid_excavate(w.get(),3,3,4));CHECK(!df_get_structural_stats(w.get(),&st)&&st.unsupported==2);auto before=inventory(w.get());CHECK(!df_step(w.get(),1));CHECK(tile(w.get(),3,3,4).material==1&&tile(w.get(),4,3,4).material==1);CHECK(tile(w.get(),3,3,5).material==0);CHECK(inventory(w.get())==before);CHECK(!df_get_structural_stats(w.get(),&st)&&st.displacements==2&&st.unsupported==0);CHECK(df_connected(w.get(),3,3,5,4,3,5)==1);CHECK(df_connected(w.get(),3,3,4,4,3,5)==0);auto checkpoint=save(w.get());CHECK(!checkpoint.empty());World copy(df_load(checkpoint.data(),checkpoint.size()),df_destroy);CHECK(copy&&save(copy.get())==checkpoint);CHECK(!df_step(w.get(),10)&&!df_step(copy.get(),10));CHECK(save(copy.get())==save(w.get()));std::vector<DFCommand> j(df_journal_count(w.get()));CHECK(df_journal_copy(w.get(),j.data(),j.size())==int(j.size()));World replay(df_replay(initial.data(),initial.size(),j.data(),j.size(),11),df_destroy);CHECK(replay&&save(replay.get())==save(w.get()));c.dwarves=1;World populated(df_create(&c),df_destroy);CHECK(populated&&df_enable_structural(populated.get())<0);std::cout<<"Authoritative collapse, material conservation, navigation, mode guards, save/load and replay PASS\n";}
