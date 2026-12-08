#include "fortress.h"
#include <vector>
#include <set>
#include <memory>
#include <iostream>
#include <stdexcept>
#define CHECK(x) do{if(!(x)){std::cerr<<#x<<" line "<<__LINE__<<'\n';return 1;}}while(0)
using W=std::unique_ptr<DFWorld,decltype(&df_destroy)>;
static std::vector<uint8_t> save(DFWorld* w){uint32_t n=0;if(df_save_size(w,&n))throw std::runtime_error("size");std::vector<uint8_t>b(n);if(df_save(w,b.data(),n))throw std::runtime_error("save");return b;}
static uint32_t get(const std::vector<uint8_t>& b,size_t pos){uint32_t n=0;for(int i=0;i<4;++i)n|=uint32_t(b[pos+i])<<(8*i);return n;}
static void put(std::vector<uint8_t>& b,size_t pos,uint32_t n){for(int i=0;i<4;++i)b[pos+i]=uint8_t(n>>(8*i));}
int main(){DFConfig c{24,16,3,8,42};W w(df_create(&c),df_destroy);CHECK(w);auto p=w.get();CHECK(df_enable_long_horizon(p)==-2);CHECK(!df_designate_stockpile(p,1,1,1));CHECK(!df_enable_physical_nutrition(p));
for(int i=0;i<12;++i){int x=3+i%6*3,y=4+i/6*3;CHECK(!df_designate_farm(p,x,y,1));CHECK(!df_supply_seed(p,x,y,1));CHECK(!df_set_auto_production(p,5,x,y,1));}
for(int i=0;i<4;++i){CHECK(!df_designate_stonework(p,3+i*4,12,1));CHECK(!df_set_auto_production(p,i==0?6:7,3+i*4,12,1));}
for(int i=0;i<8;++i)for(int j=0;j<3;++j){CHECK(!df_supply_provision(p,10,i,0,1));CHECK(!df_supply_provision(p,11,i,0,1));}
CHECK(!df_step(p,2500));auto legacy=save(p);CHECK(get(legacy,4)==10);W migrated(df_load(legacy.data(),uint32_t(legacy.size())),df_destroy);CHECK(migrated&&save(migrated.get())==legacy);p=migrated.get();DFEconomyStats before{};CHECK(!df_get_economy_stats(p,&before)&&!before.enabled&&before.retired>0);CHECK(!df_journal_begin(p));CHECK(!df_enable_long_horizon(p));CHECK(!df_enable_long_horizon(p));
std::set<int> prev,ever;uint32_t prior=0;for(int t=0;t<=10000;t+=10){if(t)CHECK(!df_step(p,10));DFEconomyStats e{};CHECK(!df_get_economy_stats(p,&e)&&e.enabled&&e.last_id==e.allocated+e.reused&&e.live+e.retired==e.allocated);std::vector<DFItem> items(df_copy_items(p,nullptr,0));CHECK(df_copy_items(p,items.data(),int(items.size()))==int(items.size())&&items.size()==e.live);std::set<int> current;int seeds=0;for(auto v:items){CHECK(v.id>0&&current.insert(v.id).second);if(!prev.count(v.id)&&t)CHECK(!ever.count(v.id)&&uint32_t(v.id)>prior);seeds+=v.type==8;}CHECK(seeds==12);ever.insert(current.begin(),current.end());prev=std::move(current);prior=e.last_id;}
DFEconomyStats e{};CHECK(!df_get_economy_stats(p,&e)&&e.reused>0&&e.food_consumed>0&&e.drink_consumed>0&&e.completed[7]>0);DFNutritionStats n{};CHECK(!df_get_nutrition_stats(p,&n)&&n.alive==8);auto b=save(p);CHECK(get(b,4)==11);W restored(df_load(b.data(),uint32_t(b.size())),df_destroy);CHECK(restored&&save(restored.get())==b);auto bad=b;size_t last=bad.size()-8;put(bad,last,get(bad,last-4));uint32_t hash=2166136261u;for(size_t i=0;i<bad.size()-4;++i)hash=(hash^bad[i])*16777619u;put(bad,bad.size()-4,hash);CHECK(!df_load(bad.data(),uint32_t(bad.size())));std::vector<DFCommand> cmds(df_journal_count(p));CHECK(cmds.size()==1&&df_journal_copy(p,cmds.data(),int(cmds.size()))==1);W replay(df_replay(legacy.data(),uint32_t(legacy.size()),cmds.data(),int(cmds.size()),12500),df_destroy);CHECK(replay&&save(replay.get())==b);CHECK(!df_step(p,100)&&!df_step(restored.get(),100)&&save(p)==save(restored.get()));std::cout<<"legacy v10 migration, stable IDs, retired slots, duplicate ID rejection, save continuation and replay passed; reused="<<e.reused<<" allocated="<<e.allocated<<"\n";
}
