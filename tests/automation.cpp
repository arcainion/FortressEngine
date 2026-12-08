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
int main(){DFConfig c{24,16,3,8,42};W w(df_create(&c),df_destroy);CHECK(w);auto cp=save(w.get());CHECK(!df_journal_begin(w.get()));CHECK(!df_designate_stockpile(w.get(),1,1,1));CHECK(!df_enable_physical_nutrition(w.get()));CHECK(df_supply_provision(w.get(),8,0,0,1)==-1);CHECK(df_set_auto_production(w.get(),5,5,5,1)==-2);
for(int i=0;i<12;++i){int x=3+i%6*3,y=4+i/6*3;CHECK(!df_designate_farm(w.get(),x,y,1));CHECK(!df_supply_seed(w.get(),x,y,1));CHECK(!df_set_auto_production(w.get(),5,x,y,1));}
for(int i=0;i<4;++i){CHECK(!df_designate_stonework(w.get(),3+i*4,12,1));CHECK(!df_set_auto_production(w.get(),i==0?6:7,3+i*4,12,1));}
for(int i=0;i<8;++i){CHECK(!df_supply_provision(w.get(),10,i,0,1));CHECK(!df_supply_provision(w.get(),11,i,0,1));}
CHECK(!df_step(w.get(),250));CHECK(df_supply_provision(w.get(),11,0,0,1)==-2);auto b=save(w.get());W twin(df_load(b.data(),uint32_t(b.size())),df_destroy);CHECK(twin&&save(twin.get())==b);CHECK(!df_step(w.get(),9750));CHECK(!df_step(twin.get(),9750));CHECK(save(w.get())==save(twin.get()));DFDwarf ds[8];CHECK(df_copy_dwarves(w.get(),ds,8)==8);for(auto d:ds)CHECK(d.health>0);int seeds=0,edible=0;for(auto v:items(w.get())){seeds+=v.type==8;edible+=v.type>=9;}CHECK(seeds==12&&edible>16);DFNutritionStats n{};CHECK(!df_get_nutrition_stats(w.get(),&n)&&n.alive==8&&n.crops+n.meals+n.drinks<=edible);CHECK(!df_set_auto_production(w.get(),0,3,4,1));std::vector<DFCommand> cmds(df_journal_count(w.get()));CHECK(df_journal_copy(w.get(),cmds.data(),int(cmds.size()))==int(cmds.size()));W replay(df_replay(cp.data(),uint32_t(cp.size()),cmds.data(),int(cmds.size()),10000),df_destroy);CHECK(replay&&save(replay.get())==save(w.get()));std::cout<<"automation save/load, replay, startup provision guard and 8 survivors passed; edible remaining="<<edible<<"\n";
}
