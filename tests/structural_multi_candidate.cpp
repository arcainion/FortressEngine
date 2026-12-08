#include "fortress.h"
#include <iostream>
#include <vector>
#include <map>
#include <tuple>
#include <memory>
#define CHECK(x) do{if(!(x)){std::cerr<<"failure line "<<__LINE__<<": "<<#x<<'\n';return 1;}}while(0)
using World=std::unique_ptr<DFWorld,decltype(&df_destroy)>;
static std::vector<uint8_t> save(DFWorld* w){uint32_t n=0;if(df_save_size(w,&n))return {};std::vector<uint8_t> b(n);if(df_save(w,b.data(),n))return {};return b;}
static DFTile tile(DFWorld* w,int x,int y,int z){DFTile t{};df_get_tile(w,x,y,z,&t);return t;}
static auto inventory(DFWorld* w){std::map<std::tuple<int,int,int>,int> r;DFConfig c{};df_get_config(w,&c);for(int z=0;z<c.levels;++z)for(int y=0;y<c.height;++y)for(int x=0;x<c.width;++x){auto t=tile(w,x,y,z);if(t.material)++r[{t.material,t.hardness,t.ore}];}return r;}
int main(){
 DFConfig c{32,32,16,3,42};World w(df_create(&c),df_destroy);CHECK(w);auto initial=save(w.get());CHECK(!df_journal_begin(w.get()));CHECK(!df_enable_populated_structural(w.get()));CHECK(!df_enable_incremental_structural(w.get()));CHECK(!df_enable_localized_structural(w.get()));CHECK(!df_enable_structural_cooldown(w.get()));
 DFDwarf ds[3]{};CHECK(df_copy_dwarves(w.get(),ds,3)==3);int y=ds[0].y,z=ds[0].z; // Adjacent workers share an enclosed corridor; all overhead cells are unsupported.
 for(int x=0;x<3;++x){CHECK(!df_place_wall(w.get(),x,y,z+1));CHECK(!df_place_wall(w.get(),x,y+1,z));}CHECK(!df_place_wall(w.get(),3,y,z));
 auto before=inventory(w.get());DFStructuralImpact st{};DFStructuralSchedule sc{};unsigned tick=0,maxPending=0;bool fair=false;uint64_t lastBlocked=0;std::vector<unsigned> last(3,0),hits(3,0);int prev[3]={10000,10000,10000};
 for(;tick<45;){CHECK(!df_step(w.get(),1));++tick;CHECK(!df_get_structural_schedule(w.get(),&sc)&&sc.operations<=4096);CHECK(!df_get_structural_impact(w.get(),&st));uint32_t pending=0;CHECK(!df_get_deferred_collapse(w.get(),&pending));maxPending=std::max(maxPending,pending);CHECK(df_copy_dwarves(w.get(),ds,3)==3);for(int i=0;i<3;++i){if(prev[i]-ds[i].health>900){CHECK(!last[i]||tick-last[i]>=10);last[i]=tick;++hits[i];}prev[i]=ds[i].health;CHECK(tile(w.get(),ds[i].x,ds[i].y,ds[i].z).material==0);}CHECK(inventory(w.get())==before);if(pending>=2&&sc.stage==0&&st.blocked==lastBlocked+1)fair=true;lastBlocked=st.blocked;auto cp=save(w.get());World copy(df_load(cp.data(),cp.size()),df_destroy);CHECK(copy&&save(copy.get())==cp);}
 CHECK(maxPending>=2&&fair);CHECK(hits[0]&&hits[1]&&hits[2]);std::vector<DFCommand> j(df_journal_count(w.get()));CHECK(df_journal_copy(w.get(),j.data(),j.size())==int(j.size()));World replay(df_replay(initial.data(),initial.size(),j.data(),j.size(),tick),df_destroy);CHECK(replay&&save(replay.get())==save(w.get()));std::cout<<"multi-candidate cooldown PASS ticks="<<tick<<" max_pending="<<maxPending<<" hits="<<hits[0]<<","<<hits[1]<<","<<hits[2]<<" blocked="<<st.blocked<<"\n";
}
