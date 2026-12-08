#include "fortress.h"
#include <iostream>
#include <vector>
#include <memory>
#include <map>
#include <tuple>
#define CHECK(x) do{if(!(x)){std::cerr<<__LINE__<<": "<<#x<<'\n';return 1;}}while(0)
using World=std::unique_ptr<DFWorld,decltype(&df_destroy)>;
static std::vector<uint8_t> snap(DFWorld* w){uint32_t n=0;if(df_save_size(w,&n))return {};std::vector<uint8_t> b(n);if(df_save(w,b.data(),n))return {};return b;}
static auto inventory(DFWorld* w){std::map<std::tuple<int,int,int>,int> r;DFConfig c{};df_get_config(w,&c);for(int z=0;z<c.levels;++z)for(int y=0;y<c.height;++y)for(int x=0;x<c.width;++x){DFTile t{};df_get_tile(w,x,y,z,&t);if(t.material)++r[{t.material,t.hardness,t.ore}];}return r;}
static void put(std::vector<uint8_t>& b,size_t at,uint32_t v){for(int i=0;i<4;++i)b[at+i]=uint8_t(v>>(8*i));}
int main(){DFConfig c{8,8,8,0,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();auto initial=snap(n);CHECK(df_supply_structural_item(n,1,3,3,4)==-2);CHECK(!df_journal_begin(n));CHECK(!df_enable_structural(n));CHECK(!df_place_wall(n,3,3,4));CHECK(!df_place_wall(n,3,3,5));CHECK(!df_place_wall(n,4,3,5));CHECK(!df_fluid_excavate(n,3,3,4));
 CHECK(!df_supply_structural_item(n,1,3,3,4));CHECK(!df_supply_structural_item(n,7,3,3,4));CHECK(!df_supply_structural_item(n,10,4,3,4));CHECK(!df_supply_structural_item(n,11,6,6,4));CHECK(df_supply_structural_item(n,12,6,6,4)==-1);CHECK(df_designate_stockpile(n,6,6,4)==-2);
 DFItem a[4]{};CHECK(df_copy_items(n,a,4)==4);for(int i=0;i<4;++i)CHECK(a[i].id==i+1&&a[i].state==0&&a[i].quantity==1);auto before=inventory(n);CHECK(!df_step(n,1));CHECK(inventory(n)==before);CHECK(df_copy_items(n,a,4)==4);for(int i=0;i<3;++i)CHECK(a[i].state==10&&a[i].id==i+1&&a[i].quantity==1&&a[i].worker==0);CHECK(a[3].state==0&&a[3].id==4);CHECK(df_supply_structural_item(n,2,3,3,4)==-2);
 auto cp=snap(n);CHECK(cp.size()>40&&cp[4]==42);World restored(df_load(cp.data(),cp.size()),df_destroy);CHECK(restored&&snap(restored.get())==cp);auto bad=cp;put(bad,16,0);uint32_t h=2166136261u;for(size_t i=0;i<bad.size()-4;++i)h=(h^bad[i])*16777619u;put(bad,bad.size()-4,h);CHECK(!df_load(bad.data(),bad.size()));
 for(auto p:{n,restored.get()}){CHECK(!df_fluid_excavate(p,3,3,4));CHECK(df_copy_items(p,a,4)==4&&a[0].state==0&&a[1].state==0&&a[2].state==10);CHECK(!df_fluid_excavate(p,4,3,4));CHECK(df_copy_items(p,a,4)==4);for(int i=0;i<4;++i)CHECK(a[i].id==i+1&&a[i].state==0&&a[i].quantity==1);CHECK(!df_step(p,10));}CHECK(snap(n)==snap(restored.get()));
 std::vector<DFCommand> cmds(df_journal_count(n));CHECK(df_journal_copy(n,cmds.data(),cmds.size())==int(cmds.size()));World replay(df_replay(initial.data(),initial.size(),cmds.data(),cmds.size(),11),df_destroy);CHECK(replay&&snap(replay.get())==snap(n));std::cout<<"3 buried, 3 recovered, 4 unique items conserved; geological conservation, malformed save, checkpoint and journal replay PASS\n";}
