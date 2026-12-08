#include <string>
#include "fortress.h"
#include <vector>
#include <memory>
#include <iostream>
#include <set>
#define CHECK(x) do{if(!(x)){std::cerr<<#x<<" line "<<__LINE__<<'\n';return 1;}}while(0)
using W=std::unique_ptr<DFWorld,decltype(&df_destroy)>;
static std::vector<uint8_t> save(DFWorld* w){uint32_t n=0;if(df_save_size(w,&n))throw std::runtime_error("helper error line " + std::to_string(__LINE__));std::vector<uint8_t>b(n);if(df_save(w,b.data(),n))throw std::runtime_error("helper error line " + std::to_string(__LINE__));return b;}
static std::vector<DFItem> items(DFWorld* w){std::vector<DFItem>a(df_copy_items(w,nullptr,0));if(df_copy_items(w,a.data(),int(a.size()))!=int(a.size()))throw std::runtime_error("helper error line " + std::to_string(__LINE__));return a;}
static std::vector<DFConstruction> jobs(DFWorld* w){std::vector<DFConstruction>a(df_copy_construction(w,nullptr,0));if(df_copy_construction(w,a.data(),int(a.size()))!=int(a.size()))throw std::runtime_error("helper error line " + std::to_string(__LINE__));return a;}
int main(){DFConfig c{24,16,3,8,42};W w(df_create(&c),df_destroy);CHECK(w);auto cp=save(w.get());CHECK(!df_journal_begin(w.get()));for(int y=0;y<8;++y)CHECK(!df_designate_stockpile(w.get(),1,y,1));CHECK(!df_designate_stonework(w.get(),10,10,1));CHECK(!df_designate_stonework(w.get(),12,10,1));for(int y:{1,2,4,5})CHECK(!df_designate_mine(w.get(),23,y,1));
 auto count=[&](int type){int n=0;for(auto v:items(w.get()))n+=v.type==type;return n;};
 CHECK(!df_queue_stone_block(w.get(),10,10,1));for(int t=0;t<1000&&count(3)<1;++t)CHECK(!df_step(w.get(),1));CHECK(count(3)==1);
 CHECK(!df_queue_masonry_kit(w.get(),12,10,1));CHECK(!df_step(w.get(),100));CHECK(jobs(w.get()).size()==1&&jobs(w.get())[0].worker==0&&count(3)==1);
 CHECK(!df_queue_stone_block(w.get(),10,10,1));bool staged=false;for(int t=0;t<2000&&!staged;++t){CHECK(!df_step(w.get(),1));for(auto v:items(w.get()))if(v.state==7)staged=true;}CHECK(staged&&count(3)==2);
 auto b=save(w.get());W restored(df_load(b.data(),uint32_t(b.size())),df_destroy);CHECK(restored&&save(restored.get())==b); CHECK(!df_step(w.get(),1)&&!df_step(restored.get(),1)&&save(w.get())==save(restored.get()));
 CHECK(!df_cancel_wall(w.get(),12,10,1));CHECK(count(3)==2);for(auto v:items(w.get()))CHECK(v.state<5);CHECK(!df_queue_masonry_kit(w.get(),12,10,1));
 for(int t=0;t<2000&&count(4)==0;++t)CHECK(!df_step(w.get(),1));CHECK(count(4)==1&&count(3)==0&&items(w.get()).size()==3);
 CHECK(!df_step(restored.get(),500));int kits=0;for(auto v:items(restored.get()))kits+=v.type==4;CHECK(kits==1);
 W twin(df_load(b.data(),uint32_t(b.size())),df_destroy);CHECK(twin&&!df_step(twin.get(),501)&&save(twin.get())==save(restored.get()));
 DFStats st{};CHECK(!df_get_stats(w.get(),&st));std::vector<DFCommand> commands(df_journal_count(w.get()));CHECK(df_journal_copy(w.get(),commands.data(),int(commands.size()))==int(commands.size()));W replay(df_replay(cp.data(),uint32_t(cp.size()),commands.data(),int(commands.size()),st.tick),df_destroy);CHECK(replay&&save(replay.get())==save(w.get()));std::cout<<"Two-input recipe, missing-input blocking, staged cancellation, deterministic restoration and replay passed at tick "<<st.tick<<"\n";
}
