#include "fortress.h"
#include <algorithm>
#include <chrono>
#include <iostream>
#include <memory>
#include <vector>
#include <set>
#define CHECK(x) do{if(!(x)){std::cerr<<#x<<" line "<<__LINE__<<'\n';return 1;}}while(0)
int main(){DFConfig c{128,128,8,1000,42};std::unique_ptr<DFWorld,decltype(&df_destroy)> w(df_create(&c),df_destroy);CHECK(w);auto p=w.get();CHECK(!df_designate_stockpile(p,0,0,4));CHECK(!df_enable_physical_nutrition(p));DFStats initial{};CHECK(!df_get_stats(p,&initial));
 constexpr int plots=1000, stations=200;for(int i=0;i<plots;++i){int x=2+i%50*2,y=12+i/50*4;CHECK(!df_designate_farm(p,x,y,4));CHECK(!df_supply_seed(p,x,y,4));CHECK(!df_queue_plant(p,x,y,4));}
 for(int i=0;i<stations;++i){int x=2+i%50*2,y=14+i/50*16;CHECK(!df_designate_stonework(p,x,y,4));CHECK(!df_queue_recipe(p,i%4==0?6:7,x,y,4));}
 std::vector<DFFarm> fs(plots);std::vector<DFDwarf> ds(1000),prev(1000);CHECK(df_copy_dwarves(p,prev.data(),1000)==1000);std::vector<double> times;int harvests=0,consumed=0,alive=1000,firstDeath=0;for(int t=1;t<=10000;++t){auto start=std::chrono::steady_clock::now();CHECK(!df_step(p,1));times.push_back(std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count());CHECK(df_copy_dwarves(p,ds.data(),1000)==1000);alive=0;for(int i=0;i<1000;++i){alive+=ds[i].health>0;consumed+=(ds[i].food>prev[i].food)+(ds[i].drink>prev[i].drink);}prev=ds;if(alive<1000&&!firstDeath)firstDeath=t;
 CHECK(df_copy_farms(p,fs.data(),plots)==plots);for(auto f:fs)if(f.state==0){++harvests;CHECK(!df_queue_plant(p,f.x,f.y,f.z));}
 std::vector<DFConstruction> jobs(df_copy_construction(p,nullptr,0));CHECK(df_copy_construction(p,jobs.data(),int(jobs.size()))==int(jobs.size()));std::set<int> pending;for(auto j:jobs)pending.insert(j.y*128+j.x);for(int i=0;i<stations;++i){int x=2+i%50*2,y=14+i/50*16;if(!pending.count(y*128+x))CHECK(!df_queue_recipe(p,i%4==0?6:7,x,y,4));}
 if(t%100==0){std::vector<DFItem> its(df_copy_items(p,nullptr,0));CHECK(df_copy_items(p,its.data(),int(its.size()))==int(its.size()));int seeds=0,edible=0;for(auto v:its){seeds+=v.type==8;edible+=v.type>=9;}CHECK(seeds==plots&&edible+consumed==harvests);DFStats st{};CHECK(!df_get_stats(p,&st));CHECK(st.food==initial.food&&st.drink==initial.drink&&st.meals==initial.meals);if(t%1000==0)std::cout<<"tick="<<t<<" alive="<<alive<<" harvests="<<harvests<<" consumed="<<consumed<<std::endl;}
 }
 double sum=0;for(auto n:times)sum+=n;std::sort(times.begin(),times.end());std::cout<<"1000 dwarves, "<<plots<<" plots, "<<stations<<" stations, 10000 ticks; alive="<<alive<<", first death tick="<<firstDeath<<", harvests="<<harvests<<", consumed="<<consumed<<", mean="<<sum/times.size()<<" ms, p95="<<times[9499]<<" ms, max="<<times.back()<<" ms; sampled accounting passed\n";return alive==1000?0:2;
}
