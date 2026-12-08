#include "fortress.h"
#include <algorithm>
#include <chrono>
#include <cstdint>
#include <iostream>
#include <memory>
#include <set>
#include <vector>
#define CHECK(x) do{if(!(x)){std::cerr<<#x<<" line "<<__LINE__<<'\n';return 1;}}while(0)
using W=std::unique_ptr<DFWorld,decltype(&df_destroy)>;
static void put(std::vector<uint8_t>& b,size_t at,uint32_t v){for(int k=0;k<4;++k)b[at+k]=uint8_t(v>>(8*k));}
int main(){DFConfig c{128,128,8,1000,42};W w(df_create(&c),df_destroy);CHECK(w);uint32_t n=0;CHECK(!df_save_size(w.get(),&n));std::vector<uint8_t>b(n);CHECK(!df_save(w.get(),b.data(),n));
 // Keep legacy nutrition sufficient for the experiment. This is not a food sustainability test.
 put(b,36,100000);put(b,40,100000);uint32_t hash=2166136261u;for(size_t i=0;i<b.size()-4;++i)hash=(hash^b[i])*16777619u;put(b,b.size()-4,hash);w.reset(df_load(b.data(),n));CHECK(w);
 for(int y=0;y<4;++y)for(int x=0;x<127;++x)CHECK(!df_designate_stockpile(w.get(),x,y,4));
 constexpr int plots=100;for(int i=0;i<plots;++i){int x=5+(i%10)*3,y=20+(i/10)*3;CHECK(!df_designate_farm(w.get(),x,y,4));CHECK(!df_supply_seed(w.get(),x,y,4));CHECK(!df_queue_plant(w.get(),x,y,4));}
 std::vector<DFFarm> fs(plots);std::vector<double> times;int completed=0,queued=plots;int minAlive=1000;std::vector<DFDwarf> dwarves(c.dwarves);
 for(int t=1;t<=10000;++t){auto start=std::chrono::steady_clock::now();CHECK(!df_step(w.get(),1));times.push_back(std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count());CHECK(df_copy_farms(w.get(),fs.data(),plots)==plots);for(auto f:fs)if(f.state==0){++completed;CHECK(!df_queue_plant(w.get(),f.x,f.y,f.z));++queued;}
  if(t%100==0){int count=df_copy_items(w.get(),nullptr,0);CHECK(count==plots+completed);std::vector<DFItem> items(count);CHECK(df_copy_items(w.get(),items.data(),count)==count);std::set<int> ids;int seeds=0,crops=0;for(auto item:items){CHECK(ids.insert(item.id).second&&item.quantity==1);seeds+=item.type==8;crops+=item.type==9;}CHECK(seeds==plots&&crops==completed);CHECK(df_copy_dwarves(w.get(),dwarves.data(),c.dwarves)==c.dwarves);int alive=0;for(auto d:dwarves)alive+=d.health>0;minAlive=std::min(minAlive,alive);}
 }
 double sum=0;for(double ms:times)sum+=ms;std::sort(times.begin(),times.end());std::cout<<"1000 dwarves, 100 farm plots, 100 initial seeds, 10000 continuously requeued ticks; completed harvests="<<completed<<", planting orders="<<queued<<", minimum sampled alive="<<minAlive<<", mean="<<sum/times.size()<<" ms, p95="<<times[9499]<<" ms, max="<<times.back()<<" ms\n";CHECK(completed>=100&&minAlive==1000);}
