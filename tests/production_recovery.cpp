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
static void put(std::vector<uint8_t>& b,size_t at,uint32_t v){for(int k=0;k<4;++k)b[at+k]=uint8_t(v>>(8*k));}
int main(){DFConfig c{24,16,3,8,42};W w(df_create(&c),df_destroy);CHECK(w);for(int y=0;y<8;++y)CHECK(!df_designate_stockpile(w.get(),1,y,1));CHECK(!df_designate_stonework(w.get(),10,10,1));CHECK(!df_designate_stonework(w.get(),12,10,1));for(int y:{1,2,4,5})CHECK(!df_designate_mine(w.get(),23,y,1));
 auto count=[&](int type){int n=0;for(auto v:items(w.get()))n+=v.type==type;return n;};
 CHECK(!df_queue_stone_block(w.get(),10,10,1));for(int t=0;t<1000&&count(3)<1;++t)CHECK(!df_step(w.get(),1));CHECK(count(3)==1);
 CHECK(!df_queue_masonry_kit(w.get(),12,10,1));CHECK(!df_step(w.get(),100));CHECK(jobs(w.get()).size()==1&&jobs(w.get())[0].worker==0&&count(3)==1);
 CHECK(!df_queue_stone_block(w.get(),10,10,1));bool staged=false;for(int t=0;t<2000&&!staged;++t){CHECK(!df_step(w.get(),1));for(auto v:items(w.get()))if(v.state==7)staged=true;}CHECK(staged&&count(3)==2);

 CHECK(!df_designate_stonework(w.get(),14,10,1));CHECK(!df_queue_masonry_kit(w.get(),14,10,1));int owner=0;for(auto v:items(w.get()))if(v.state==7)owner=v.worker;CHECK(owner>0);
 // Inject a fatal health/food condition in a valid save fixture. Never introduce a debug death API.
 auto b=save(w.get());size_t offset=76+28*size_t(c.width)*c.height*c.levels+68*size_t(owner-1);put(b,offset+16,0);put(b,offset+36,1);uint32_t h=2166136261u;for(size_t i=0;i<b.size()-4;++i)h=(h^b[i])*16777619u;put(b,b.size()-4,h);
 W doomed(df_load(b.data(),uint32_t(b.size())),df_destroy);CHECK(doomed);CHECK(!df_step(doomed.get(),1));std::vector<DFDwarf> ds(c.dwarves);CHECK(df_copy_dwarves(doomed.get(),ds.data(),int(ds.size()))==int(ds.size())&&ds[owner-1].health==0);
 int blocks=0;for(auto v:items(doomed.get())){CHECK(v.worker!=owner);blocks+=v.type==3;}CHECK(blocks==2);auto recovered=save(doomed.get());W twin(df_load(recovered.data(),uint32_t(recovered.size())),df_destroy);CHECK(twin&&save(twin.get())==recovered);
 for(int i=0;i<1000;++i){CHECK(!df_step(doomed.get(),1)&&!df_step(twin.get(),1));int kits=0;for(auto v:items(doomed.get()))kits+=v.type==4;if(kits==1)break;}
 int kits=0;blocks=0;for(auto v:items(doomed.get())){kits+=v.type==4;blocks+=v.type==3;CHECK(v.worker!=owner);}CHECK(kits==1&&blocks==0&&items(doomed.get()).size()==3);auto pending=jobs(doomed.get());CHECK(pending.size()==1&&pending[0].worker==0&&pending[0].kind==2);CHECK(save(doomed.get())==save(twin.get()));CHECK(!df_step(doomed.get(),100));CHECK(jobs(doomed.get()).size()==1);DFStats st{};CHECK(!df_get_stats(doomed.get(),&st));std::cout<<"Staged input worker death recovery, competing two-input orders, resource accounting and restored continuation passed at tick "<<st.tick<<'\n';}
