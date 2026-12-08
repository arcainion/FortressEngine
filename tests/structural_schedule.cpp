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
int main(){DFConfig c{32,32,16,0,42};World w(df_create(&c),df_destroy);CHECK(w);auto initial=save(w.get());CHECK(!df_journal_begin(w.get()));CHECK(df_enable_incremental_structural(w.get())<0);CHECK(!df_enable_structural(w.get()));auto legacy=save(w.get());World old(df_load(legacy.data(),legacy.size()),df_destroy);CHECK(old);CHECK(!df_enable_incremental_structural(w.get()));CHECK(!df_enable_incremental_structural(w.get()));int z=c.levels/2;CHECK(!df_place_wall(w.get(),15,15,z));CHECK(!df_place_wall(w.get(),15,15,z+1));CHECK(!df_place_wall(w.get(),16,15,z+1));CHECK(!df_fluid_excavate(w.get(),15,15,z));auto before=inventory(w.get());DFStructuralSchedule sched{};uint32_t ticks=0;bool stages[5]={};
for(;ticks<200;){CHECK(!df_step(w.get(),1));++ticks;CHECK(!df_get_structural_schedule(w.get(),&sched)&&sched.enabled&&sched.operations<=4096&&sched.stage<=4);stages[sched.stage]=true;auto b=save(w.get());CHECK(!b.empty());World restored(df_load(b.data(),b.size()),df_destroy);CHECK(restored&&save(restored.get())==b);CHECK(inventory(w.get())==before);if(!sched.stage)break;}
CHECK(ticks<200&&stages[1]&&stages[3]&&stages[4]);DFStructuralStats st{};CHECK(!df_get_structural_stats(w.get(),&st)&&st.displacements==2&&st.unsupported==0);CHECK(tile(w.get(),15,15,z).material==1&&tile(w.get(),16,15,z).material==1);CHECK(df_connected(w.get(),15,15,z+1,16,15,z+1)==1);CHECK(!df_step(w.get(),1));++ticks;CHECK(!df_get_structural_schedule(w.get(),&sched)&&sched.stage==0&&sched.operations==0);
// Editing during analysis restarts the frontier and prevents stale classifications.
CHECK(!df_place_wall(w.get(),15,15,z+1));CHECK(!df_step(w.get(),1));++ticks;CHECK(!df_get_structural_schedule(w.get(),&sched)&&sched.stage==1&&sched.cursor>0);CHECK(!df_fluid_excavate(w.get(),15,15,z+1));CHECK(!df_get_structural_schedule(w.get(),&sched)&&sched.stage==1&&sched.cursor==0);auto mid=save(w.get());World copy(df_load(mid.data(),mid.size()),df_destroy);CHECK(copy);CHECK(!df_step(w.get(),30)&&!df_step(copy.get(),30));ticks+=30;CHECK(save(copy.get())==save(w.get()));
std::vector<DFCommand> j(df_journal_count(w.get()));CHECK(df_journal_copy(w.get(),j.data(),j.size())==int(j.size()));World replay(df_replay(initial.data(),initial.size(),j.data(),j.size(),ticks),df_destroy);CHECK(replay&&save(replay.get())==save(w.get()));
// Corrupt stage with valid outer checksum.
mid[16]=9;uint32_t h=2166136261u;for(size_t i=0;i<mid.size()-4;++i){h^=mid[i];h*=16777619u;}for(int i=0;i<4;++i)mid[mid.size()-4+i]=uint8_t(h>>(8*i));CHECK(!df_load(mid.data(),mid.size()));std::cout<<"Incremental cross-chunk collapse, bounded operations, intermediate saves, edits, idle and replay PASS ticks="<<ticks<<"\n";}
