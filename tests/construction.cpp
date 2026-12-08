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
int main(){DFConfig c{24,16,3,8,42};W w(df_create(&c),df_destroy);CHECK(w);auto cp=save(w.get());CHECK(!df_journal_begin(w.get()));CHECK(df_designate_wall(w.get(),12,12,1)==-2);for(int y=0;y<8;++y)CHECK(!df_designate_stockpile(w.get(),1,y,1));CHECK(!df_designate_wall(w.get(),12,12,1));CHECK(!df_designate_stonework(w.get(),10,10,1));CHECK(!df_queue_stone_block(w.get(),10,10,1));CHECK(df_queue_stone_block(w.get(),10,10,1)==-2);CHECK(df_place_wall(w.get(),10,10,1)==-2);CHECK(!df_step(w.get(),100));DFTile tile{};CHECK(!df_get_tile(w.get(),12,12,1,&tile)&&tile.material==0);CHECK(items(w.get()).empty()&&jobs(w.get()).size()==2);
 for(int y:{1,2,4,5})CHECK(!df_designate_mine(w.get(),23,y,1));
 W restored(nullptr,df_destroy);int end=0;bool mid=false;for(int t=0;t<2000;++t){CHECK(!df_step(w.get(),1));if(restored)CHECK(!df_step(restored.get(),1));auto a=items(w.get());std::set<int> workers,ids;for(auto v:a){CHECK(ids.insert(v.id).second);if(v.state==1||v.state==2||v.state==5||v.state==6)CHECK(workers.insert(v.worker).second);if(v.state==6&&!restored){auto b=save(w.get());restored.reset(df_load(b.data(),uint32_t(b.size())));CHECK(restored&&save(restored.get())==b);mid=true;}}
 if(jobs(w.get()).empty()&&a.size()==3){end=t+101;break;}}
 CHECK(end&&mid&&restored);CHECK(save(w.get())==save(restored.get()));CHECK(!df_get_tile(w.get(),12,12,1,&tile)&&tile.material==1);int blocks=0;for(auto v:items(w.get()))blocks+=v.type==3;CHECK(blocks==1);CHECK(df_copy_workshops(w.get(),nullptr,0)==1);DFStats st{};CHECK(!df_get_stats(w.get(),&st)&&st.stone==0);std::vector<DFCommand> commands(df_journal_count(w.get()));CHECK(df_journal_copy(w.get(),commands.data(),int(commands.size()))==int(commands.size()));W replay(df_replay(cp.data(),uint32_t(cp.size()),commands.data(),int(commands.size()),st.tick),df_destroy);CHECK(replay&&save(replay.get())==save(w.get()));
 // Cancellation during carriage must return the reserved resource, not build the wall.
 CHECK(!df_designate_wall(w.get(),15,12,1));bool cancelled=false;for(int t=0;t<1000;++t){CHECK(!df_step(w.get(),1));for(auto v:items(w.get()))if(v.state==6){CHECK(!df_cancel_wall(w.get(),15,12,1));cancelled=true;break;}if(cancelled)break;}CHECK(cancelled&&jobs(w.get()).empty()&&items(w.get()).size()==3);CHECK(!df_get_tile(w.get(),15,12,1,&tile)&&tile.material==0);auto b=save(w.get());W probe(df_load(b.data(),uint32_t(b.size())),df_destroy);CHECK(probe&&save(probe.get())==b);CHECK(!df_step(w.get(),100)&&!df_step(probe.get(),100)&&save(probe.get())==save(w.get()));std::cout<<"Wall and stone block completed by tick "<<end<<"; no-material blocking, exact accounting, exclusive ownership, mid-carry restoration, replay and cancellation passed\n";
}
