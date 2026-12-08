#include "fortress.h"
#include <vector>
#include <set>
#include <memory>
#include <iostream>
#define CHECK(x) do{if(!(x)){std::cerr<<#x<<" line "<<__LINE__<<'\n';return 1;}}while(0)
using W=std::unique_ptr<DFWorld,decltype(&df_destroy)>;
static std::vector<uint8_t> save(DFWorld* w){uint32_t n=0;if(df_save_size(w,&n))return {};std::vector<uint8_t>b(n);if(df_save(w,b.data(),n))return {};return b;}
static std::vector<DFItem> items(DFWorld* w){std::vector<DFItem> a(df_copy_items(w,nullptr,0));if(df_copy_items(w,a.data(),int(a.size()))!=int(a.size()))throw 1;return a;}
static void put(std::vector<uint8_t>& b,size_t i,uint32_t v){for(int k=0;k<4;++k)b[i+k]=uint8_t(v>>(8*k));}
static void append(std::vector<uint8_t>& b,uint32_t v){auto i=b.size();b.resize(i+4);put(b,i,v);}
static void hash(std::vector<uint8_t>& b){uint32_t h=2166136261u;for(size_t i=0;i<b.size()-4;++i)h=(h^b[i])*16777619u;put(b,b.size()-4,h);}
int main(){DFConfig c{24,16,3,8,42};W w(df_create(&c),df_destroy);CHECK(w);auto checkpoint=save(w.get());CHECK(!df_journal_begin(w.get()));
 for(int y=0;y<12;++y){CHECK(!df_designate_stockpile(w.get(),1,y,1));CHECK(!df_designate_mine(w.get(),23,y,1));}CHECK(df_designate_stockpile(w.get(),23,15,1)==-2);CHECK(df_place_wall(w.get(),1,0,1)==-2);
 W restored(nullptr,df_destroy);bool carried=false;int end=0;for(int t=1;t<=2000;++t){CHECK(!df_step(w.get(),1));if(restored)CHECK(!df_step(restored.get(),1));auto a=items(w.get());std::set<int> ids,workers,dests,stored;int delivered=0;for(auto item:a){CHECK(ids.insert(item.id).second&&item.quantity==1);if(item.state==1||item.state==2){CHECK(workers.insert(item.worker).second&&dests.insert(item.destination).second);if(item.state==2&&!restored){auto mid=save(w.get());restored.reset(df_load(mid.data(),uint32_t(mid.size())));CHECK(restored&&save(restored.get())==mid);carried=true;}}if(item.state==3){++delivered;CHECK(stored.insert((item.z*c.height+item.y)*c.width+item.x).second);}}for(int v:stored)CHECK(!dests.count(v));if(t%7==0&&restored){auto mid=save(w.get());W probe(df_load(mid.data(),uint32_t(mid.size())),df_destroy);CHECK(probe&&save(probe.get())==mid);}if(delivered==12){end=t;break;}}
 CHECK(carried&&end>0&&restored);CHECK(save(w.get())==save(restored.get()));DFStats stats{};CHECK(!df_get_stats(w.get(),&stats)&&stats.stone==0&&stats.iron_ore==4);CHECK(items(w.get()).size()==12);DFItem small{};CHECK(df_copy_items(w.get(),&small,1)==-1);std::vector<DFStockpile> piles(12);CHECK(df_copy_stockpiles(w.get(),piles.data(),12)==12);for(auto p:piles)CHECK(p.occupied==1);
 std::vector<DFCommand> commands(df_journal_count(w.get()));CHECK(df_journal_copy(w.get(),commands.data(),int(commands.size()))==int(commands.size()));W replay(df_replay(checkpoint.data(),uint32_t(checkpoint.size()),commands.data(),int(commands.size()),stats.tick),df_destroy);CHECK(replay&&save(replay.get())==save(w.get()));
 // Full stockpile leaves subsequent drops in the world; no abstract credit.
 CHECK(!df_designate_mine(w.get(),23,12,1));CHECK(!df_step(w.get(),300));auto a=items(w.get());CHECK(a.size()==13&&a.back().state==0);CHECK(!df_designate_stockpile(w.get(),1,12,1));CHECK(!df_step(w.get(),300));CHECK(items(w.get()).back().state==3);
 // Large physical item snapshot fixture: exercise loader and count/copy without asserting throughput.
 DFConfig big{32,32,3,0,42};W b(df_create(&big),df_destroy);CHECK(b&& !df_designate_stockpile(b.get(),0,0,1));auto fixture=save(b.get());fixture.resize(fixture.size()-8);append(fixture,10000);for(int i=0;i<10000;++i){append(fixture,1);append(fixture,1024+(i%30)+32*((i/30)%32));append(fixture,0);append(fixture,0);append(fixture,UINT32_MAX);}append(fixture,0);hash(fixture);W large(df_load(fixture.data(),uint32_t(fixture.size())),df_destroy);CHECK(large&&df_copy_items(large.get(),nullptr,0)==10000&&save(large.get())==fixture);CHECK(items(large.get()).size()==10000);
 auto corrupt=fixture;put(corrupt,corrupt.size()-8,0);hash(corrupt);CHECK(!df_load(corrupt.data(),uint32_t(corrupt.size())));
 std::cout<<"12/12 mining drops hauled by tick "<<end<<"; full stockpile backlog and recovery, exclusive reservations, mid-carry save/load, replay, 10000-item snapshot and malformed save rejection passed\n";
}
