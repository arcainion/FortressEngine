#include "fortress.h"
#include <vector>
#include <memory>
#include <iostream>
#include <stdexcept>
#include <algorithm>
#include <set>
#define CHECK(x) do{if(!(x)){std::cerr<<#x<<" line "<<__LINE__<<'\n';return 1;}}while(0)
using W=std::unique_ptr<DFWorld,decltype(&df_destroy)>;
static std::vector<uint8_t> save(DFWorld* w){uint32_t n=0;if(df_save_size(w,&n))throw std::runtime_error("size");std::vector<uint8_t>b(n);if(df_save(w,b.data(),n))throw std::runtime_error("save");return b;}
static std::vector<DFItem> items(DFWorld* w){std::vector<DFItem>a(df_copy_items(w,nullptr,0));if(df_copy_items(w,a.data(),int(a.size()))!=int(a.size()))throw std::runtime_error("items");return a;}
int main(){DFConfig c{24,16,3,8,42};W w(df_create(&c),df_destroy);CHECK(w);auto cp=save(w.get());CHECK(df_enable_physical_nutrition(w.get())==-2);CHECK(!df_journal_begin(w.get()));CHECK(!df_designate_stockpile(w.get(),1,1,1));CHECK(!df_enable_physical_nutrition(w.get()));CHECK(df_physical_nutrition(w.get())==1);DFRecipe r{};CHECK(!df_get_recipe(6,&r)&&r.first==9&&r.output==10);CHECK(!df_get_recipe(7,&r)&&r.first==9&&r.output==11);DFStats initial{};CHECK(!df_get_stats(w.get(),&initial));
 for(int i=0;i<12;++i){int x=3+i%6*3,y=4+i/6*3;CHECK(!df_designate_farm(w.get(),x,y,1));CHECK(!df_supply_seed(w.get(),x,y,1));CHECK(!df_queue_plant(w.get(),x,y,1));}
 for(int i=0;i<4;++i){CHECK(!df_designate_stonework(w.get(),3+i*4,12,1));CHECK(!df_queue_recipe(w.get(),i==0?6:7,3+i*4,12,1));}
 bool reserved=false,meal=false,drink=false,ate=false,drank=false;int harvests=0,consumed=0;std::vector<DFDwarf> prev(8),ds(8);CHECK(df_copy_dwarves(w.get(),prev.data(),8)==8);
 for(int t=1;t<=10000;++t){CHECK(!df_step(w.get(),1));CHECK(df_copy_dwarves(w.get(),ds.data(),8)==8);for(int i=0;i<8;++i){CHECK(ds[i].health>0);ate|=ds[i].food>prev[i].food;drank|=ds[i].drink>prev[i].drink;consumed+=(ds[i].food>prev[i].food)+(ds[i].drink>prev[i].drink);}prev=ds;
  auto its=items(w.get());std::set<int> owners;int seeds=0,edible=0;for(auto v:its){seeds+=v.type==8;edible+=v.type>=9;meal|=v.type==10;drink|=v.type==11;if(v.state==9){CHECK(owners.insert(v.worker).second);if(!reserved){auto b=save(w.get());W twin(df_load(b.data(),uint32_t(b.size())),df_destroy);CHECK(twin&&save(twin.get())==b);W other(df_load(b.data(),uint32_t(b.size())),df_destroy);CHECK(other);CHECK(!df_step(twin.get(),70));CHECK(!df_step(other.get(),70));CHECK(save(twin.get())==save(other.get()));reserved=true;}}}CHECK(seeds==12);
  DFFarm fs[12];CHECK(df_copy_farms(w.get(),fs,12)==12);for(auto f:fs)if(f.state==0){++harvests;CHECK(!df_queue_plant(w.get(),f.x,f.y,f.z));}
  CHECK(edible+consumed==harvests);
  std::vector<DFConstruction> jobs(df_copy_construction(w.get(),nullptr,0));CHECK(df_copy_construction(w.get(),jobs.data(),int(jobs.size()))==int(jobs.size()));for(int i=0;i<4;++i){int x=3+i*4;if(std::none_of(jobs.begin(),jobs.end(),[&](auto j){return j.x==x&&j.y==12&&j.z==1;}))CHECK(!df_queue_recipe(w.get(),i==0?6:7,x,12,1));}
 }
 DFStats st{};CHECK(!df_get_stats(w.get(),&st));CHECK(st.food==initial.food&&st.drink==initial.drink&&st.meals==initial.meals);CHECK(reserved&&meal&&drink&&ate&&drank);std::vector<DFCommand> cmds(df_journal_count(w.get()));CHECK(df_journal_copy(w.get(),cmds.data(),int(cmds.size()))==int(cmds.size()));W replay(df_replay(cp.data(),uint32_t(cp.size()),cmds.data(),int(cmds.size()),st.tick),df_destroy);CHECK(replay&&save(replay.get())==save(w.get()));std::cout<<"8 dwarves survived 10000 ticks; harvests="<<harvests<<", consumed="<<consumed<<"; physical consumption, unchanged legacy nutrition, reservation checkpoint and replay passed\n";
 // No consumables: legacy food and drink cannot prevent death.
 W dry(df_create(&c),df_destroy);CHECK(dry);CHECK(!df_designate_stockpile(dry.get(),1,1,1));CHECK(!df_enable_physical_nutrition(dry.get()));CHECK(!df_step(dry.get(),3000));CHECK(df_copy_dwarves(dry.get(),ds.data(),8)==8);for(auto d:ds)CHECK(!d.health);CHECK(!df_get_stats(dry.get(),&st));CHECK(st.food==initial.food&&st.drink==initial.drink);std::cout<<"Deprivation test passed: no free nutrition\n";
}
