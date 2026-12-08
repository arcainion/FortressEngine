#include "fortress.h"
#include <vector>
#include <iostream>
#include <memory>
#define CHECK(x) do{if(!(x)){std::cerr<<#x<<" line "<<__LINE__<<'\n';return 1;}}while(0)
using World=std::unique_ptr<DFWorld,decltype(&df_destroy)>;
std::vector<uint8_t> save(DFWorld* w){uint32_t n=0;if(df_save_size(w,&n))return {};std::vector<uint8_t>b(n);if(df_save(w,b.data(),n))return {};return b;}
int main(){DFConfig c{16,16,8,1,42};World w(df_create(&c),df_destroy);CHECK(w);auto p=w.get();auto checkpoint=save(p);CHECK(!checkpoint.empty());CHECK(!df_journal_begin(p));CHECK(df_place_wall(p,0,0,4)==-2);CHECK(!df_set_stairs(p,1,1,4));CHECK(!df_set_stairs(p,1,1,5));CHECK(df_connected(p,0,0,4,0,0,5)==1);CHECK(df_place_wall(p,1,1,4)==-2);CHECK(!df_remove_stairs(p,1,1,5));CHECK(df_connected(p,0,0,4,0,0,5)==0);CHECK(!df_set_stairs(p,1,1,5));CHECK(df_connected(p,0,0,4,0,0,5)==1);for(int y=0;y<16;++y)CHECK(!df_place_wall(p,8,y,4));CHECK(df_connected(p,0,0,4,14,0,4)==0);CHECK(!df_designate_mine(p,8,0,4));CHECK(!df_step(p,500));CHECK(df_connected(p,0,0,4,14,0,4)==1);auto b=save(p);CHECK(!b.empty());World l(df_load(b.data(),uint32_t(b.size())),df_destroy);CHECK(l);CHECK(!df_step(p,50)&&!df_step(l.get(),50)&&save(p)==save(l.get()));std::vector<DFCommand> cmds(df_journal_count(p));CHECK(df_journal_copy(p,cmds.data(),int(cmds.size()))==int(cmds.size()));World r(df_replay(checkpoint.data(),uint32_t(checkpoint.size()),cmds.data(),int(cmds.size()),550),df_destroy);CHECK(r&&save(r.get())==save(p));std::cout<<"Topology split, rejoin, occupied tile protection, replay and restoration passed\n";}
