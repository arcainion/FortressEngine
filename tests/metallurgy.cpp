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
int main(){DFConfig c{24,16,3,8,42};W w(df_create(&c),df_destroy);CHECK(w);auto cp=save(w.get());CHECK(!df_journal_begin(w.get()));for(int y=0;y<8;++y)CHECK(!df_designate_stockpile(w.get(),1,y,1));CHECK(!df_designate_stonework(w.get(),10,10,1));CHECK(!df_designate_stonework(w.get(),12,10,1));
 DFRecipe r{};CHECK(!df_get_recipe(3,&r)&&r.first==2&&r.second==5&&r.output==6&&r.ticks==100);CHECK(df_get_recipe(5,&r)==-1);CHECK(df_material_name(5)&&std::string(df_material_name(5))=="Coal"&&!df_material_name(12));CHECK(df_queue_recipe(w.get(),99,10,10,1)==-1);
 CHECK(!df_set_coal_deposit(w.get(),23,1,1));CHECK(!df_set_coal_deposit(w.get(),23,2,1));auto deposit=save(w.get());W loaded(df_load(deposit.data(),uint32_t(deposit.size())),df_destroy);CHECK(loaded&&save(loaded.get())==deposit);
 CHECK(!df_queue_smelting(w.get(),10,10,1));CHECK(!df_queue_recipe(w.get(),4,12,10,1));CHECK(!df_designate_mine(w.get(),23,0,1));CHECK(!df_step(w.get(),150));CHECK(jobs(w.get()).size()==2);for(auto j:jobs(w.get()))CHECK(j.worker==0);
 for(int y:{1,2,3})CHECK(!df_designate_mine(w.get(),23,y,1));
 auto count=[&](int type){int n=0;for(auto v:items(w.get()))n+=v.type==type;return n;};
 bool staged=false;for(int i=0;i<2000&&!staged;++i){CHECK(!df_step(w.get(),1));for(auto v:items(w.get()))if(v.state==7)staged=true;}CHECK(staged);auto mid=save(w.get());W twin(df_load(mid.data(),uint32_t(mid.size())),df_destroy);CHECK(twin&&save(twin.get())==mid);CHECK(!df_cancel_wall(w.get(),10,10,1));CHECK(!df_cancel_wall(twin.get(),10,10,1));CHECK(save(w.get())==save(twin.get()));CHECK(!df_queue_smelting(w.get(),10,10,1));CHECK(!df_queue_smelting(twin.get(),10,10,1));
 for(int i=0;i<3000&&count(6)<1;++i){CHECK(!df_step(w.get(),1));CHECK(!df_step(twin.get(),1));}CHECK(count(6)==1&&save(w.get())==save(twin.get()));CHECK(!df_queue_smelting(w.get(),10,10,1));CHECK(!df_queue_smelting(twin.get(),10,10,1));
 for(int i=0;i<3000&&count(7)<1;++i){CHECK(!df_step(w.get(),1));CHECK(!df_step(twin.get(),1));}CHECK(count(7)==1&&items(w.get()).size()==1&&save(w.get())==save(twin.get()));
 DFStats st{};CHECK(!df_get_stats(w.get(),&st)&&st.iron_ore==4&&st.coal==4&&st.iron_bar==0&&st.pickaxe==0);std::vector<DFCommand> commands(df_journal_count(w.get()));CHECK(df_journal_copy(w.get(),commands.data(),int(commands.size()))==int(commands.size()));W replay(df_replay(cp.data(),uint32_t(cp.size()),commands.data(),int(commands.size()),st.tick),df_destroy);CHECK(replay&&save(replay.get())==save(w.get()));std::cout<<"Physical ore and coal to pickaxe, staged cancellation, save/load and replay passed at tick "<<st.tick<<"\n";
}
