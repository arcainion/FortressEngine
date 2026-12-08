#include "fortress.h"
#include <algorithm>
#include <chrono>
#include <iostream>
#include <memory>
#include <vector>
#include <set>
#include <cstdlib>
#define CHECK(x) do{if(!(x)){std::cerr<<#x<<" line "<<__LINE__<<'\n';return 1;}}while(0)
static std::vector<uint8_t> save(DFWorld* w){uint32_t n=0;if(df_save_size(w,&n))return {};std::vector<uint8_t>b(n);if(df_save(w,b.data(),n))return {};return b;}
int main(int argc,char** argv){int provisions=argc>1?std::atoi(argv[1]):3;CHECK(provisions>=0&&provisions<=20);DFConfig c{128,128,8,1000,42};std::unique_ptr<DFWorld,decltype(&df_destroy)> w(df_create(&c),df_destroy);CHECK(w);auto p=w.get();bool verify=argc>2;auto cp=save(p);if(verify)CHECK(!df_journal_begin(p));CHECK(!df_designate_stockpile(p,0,0,4));CHECK(!df_enable_physical_nutrition(p));DFStats initial{};CHECK(!df_get_stats(p,&initial));
 constexpr int plots=1000, stations=200;for(int i=0;i<plots;++i){int x=2+i%50*2,y=12+i/50*4;CHECK(!df_designate_farm(p,x,y,4));CHECK(!df_supply_seed(p,x,y,4));CHECK(!df_set_auto_production(p,5,x,y,4));}
 for(int i=0;i<stations;++i){int x=2+i%50*2,y=14+i/50*16;CHECK(!df_designate_stonework(p,x,y,4));CHECK(!df_set_auto_production(p,i%4==0?6:7,x,y,4));}
 for(int i=0;i<1000;++i)for(int n=0;n<provisions;++n){CHECK(!df_supply_provision(p,10,i%127,i/127,4));CHECK(!df_supply_provision(p,11,i%127,i/127,4));}
 std::unique_ptr<DFWorld,decltype(&df_destroy)> twin(nullptr,df_destroy);
 std::vector<DFFarm> fs(plots),old(plots);std::vector<DFDwarf> ds(1000),prev(1000);CHECK(df_copy_dwarves(p,prev.data(),1000)==1000);std::vector<double> times;int harvests=0,consumed=0,alive=1000,firstDeath=0;for(int t=1;t<=10000;++t){auto start=std::chrono::steady_clock::now();CHECK(!df_step(p,1));times.push_back(std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count());CHECK(df_copy_dwarves(p,ds.data(),1000)==1000);alive=0;for(int i=0;i<1000;++i){alive+=ds[i].health>0;consumed+=(ds[i].food>prev[i].food)+(ds[i].drink>prev[i].drink);}prev=ds;if(alive<1000&&!firstDeath)firstDeath=t;
 CHECK(df_copy_farms(p,fs.data(),plots)==plots);for(int j=0;j<plots;++j)if(old[j].state==2&&fs[j].state!=2)++harvests;old=fs;
 if(verify&&t==4000){auto b=save(p);CHECK(!b.empty());twin.reset(df_load(b.data(),uint32_t(b.size())));CHECK(twin&&save(twin.get())==b);}
 if(twin&&t>4000&&t<=4100){CHECK(!df_step(twin.get(),1));if(t==4100){CHECK(save(twin.get())==save(p));twin.reset();std::cout<<"active priority save/load continuation passed\n";}}
 if(t%100==0){std::vector<DFItem> its(df_copy_items(p,nullptr,0));CHECK(df_copy_items(p,its.data(),int(its.size()))==int(its.size()));int seeds=0,edible=0;for(auto v:its){seeds+=v.type==8;edible+=v.type>=9;}CHECK(seeds==plots&&edible+consumed==harvests+2000*provisions);DFStats st{};CHECK(!df_get_stats(p,&st));CHECK(st.food==initial.food&&st.drink==initial.drink&&st.meals==initial.meals);if(t%1000==0){DFNutritionStats n{};CHECK(!df_get_nutrition_stats(p,&n)&&n.alive==alive);std::cout<<"tick="<<t<<" alive="<<alive<<" harvests="<<harvests<<" consumed="<<consumed<<" hungry="<<n.hungry<<" thirsty="<<n.thirsty<<" critical_food="<<n.critical_food<<" critical_drink="<<n.critical_drink<<" available_crops="<<n.crops<<" meals="<<n.meals<<" drinks="<<n.drinks<<" reservations="<<n.nutrition_reserved<<" plant_orders="<<n.planting_orders<<" cook_orders="<<n.cooking_orders<<" brew_orders="<<n.brewing_orders<<std::endl;}}
 }
 if(verify){std::vector<DFCommand> cmds(df_journal_count(p));CHECK(df_journal_copy(p,cmds.data(),int(cmds.size()))==int(cmds.size()));twin.reset(df_replay(cp.data(),uint32_t(cp.size()),cmds.data(),int(cmds.size()),10000));CHECK(twin&&save(twin.get())==save(p));std::cout<<"full scenario replay passed\n";}
 double sum=0;for(auto n:times)sum+=n;std::sort(times.begin(),times.end());std::cout<<"startup per dwarf per type="<<provisions<<"; 1000 dwarves, "<<plots<<" plots, "<<stations<<" stations, 10000 ticks; alive="<<alive<<", first death tick="<<firstDeath<<", harvests="<<harvests<<", consumed="<<consumed<<", mean="<<sum/times.size()<<" ms, p95="<<times[9499]<<" ms, max="<<times.back()<<" ms; sampled accounting passed\n";return alive==1000?0:2;
}
