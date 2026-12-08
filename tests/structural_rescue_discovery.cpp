// White-box regression: exercises actual DFWorld candidate selection with controlled geometry.
#include "../src/engine.cpp"
#include <iostream>
#define CHECK(x) do{if(!(x)){std::cerr<<"line "<<__LINE__<<": "<<#x<<'\n';return 1;}}while(0)
static void place(DFWorld& w,int i,int x,int y,int health,bool buried){auto& d=w.dwarves[i];d.x=x;d.y=y;d.z=4;d.health=health;if(buried){int t=w.index(x,y,4);w.tiles[t].material=1;w.tiles[t].hardness=5;if(!w.burial->bury(i+1,t,true))throw std::runtime_error("fixture");}}
static void setup(DFWorld& w){w.burial=std::make_unique<fortress::BurialLedger>(w.dwarves.size(),w.tiles.size());w.persistentRescue=true;w.concurrentRescue=true;}
static std::vector<uint8_t> snapshot(DFWorld* w){uint32_t n=0;if(df_save_size(w,&n))return {};std::vector<uint8_t> v(n);if(df_save(w,v.data(),n))return {};return v;}
int main(){
 DFWorld w({16,16,8,2,42});setup(w);place(w,0,1,1,10000,false);place(w,1,12,12,9000,true);
 int target=w.index(12,12,4);w.rescue_path_step(0,0,1);
 CHECK(w.rescueWorker==1&&w.rescueVictim==2);CHECK(w.rescueSearchOps==1);CHECK(w.rescueFrontiers.count(target)==1);
 auto before=w.rescueFrontiers.at(target).encode();CHECK(before[2]==1);CHECK(w.dwarves[0].x==1&&w.dwarves[0].y==1);
 CHECK(w.rescueJobs.reserve({2,1,uint32_t(target),0}));
 w.rescueSearchOps=0;w.rescue_path_step(2,1,1);CHECK(w.rescueFrontiers.at(target).encode()[2]==2);CHECK(w.rescueSearchOps==1);
 w.rescueSearchOps=0;w.rescue_path_step(2,1,4096);CHECK(w.rescueWorker==1);CHECK(w.dwarves[0].x!=1||w.dwarves[0].y!=1);
 // Full native mode chain, with a controlled pending search at a tick boundary.
 DFConfig c{16,16,8,2,42};std::unique_ptr<DFWorld> native(df_create(&c));CHECK(native);
 auto* n=native.get();CHECK(!df_enable_populated_structural(n));CHECK(!df_enable_incremental_structural(n));CHECK(!df_enable_localized_structural(n));CHECK(!df_enable_structural_cooldown(n));CHECK(!df_enable_burial(n));CHECK(!df_enable_burial_survival(n));CHECK(!df_enable_rescue(n));CHECK(!df_enable_rescue_pathfinding(n));CHECK(!df_enable_concurrent_rescue(n));CHECK(!df_enable_persistent_rescue(n));
 place(*n,0,1,1,10000,false);place(*n,1,12,12,9000,true);n->tiles.changed(target);n->topology_removed(target);n->structural_restart();
 n->rescue_path_step(0,0,1);CHECK(n->rescueWorker==1&&n->rescueVictim==2);CHECK(n->rescueJobs.reserve({2,1,uint32_t(target),0}));n->rescueVictim=n->rescueWorker=n->rescueProgress=0;n->rescueBusy=SIZE_MAX;
 auto cp=snapshot(n);CHECK(!cp.empty());std::unique_ptr<DFWorld> restored(df_load(cp.data(),cp.size()));CHECK(restored);CHECK(snapshot(restored.get())==cp);CHECK(restored->rescueFrontiers.at(target).encode()==n->rescueFrontiers.at(target).encode());
 CHECK(!df_step(n,1));CHECK(!df_step(restored.get(),1));CHECK(snapshot(n)==snapshot(restored.get()));
 std::unique_ptr<DFWorld> replay(df_replay(cp.data(),cp.size(),nullptr,0,n->s.tick));CHECK(replay&&snapshot(replay.get())==snapshot(n));
 std::cout<<"pending discovery native checkpoint and replay PASS\n";
 std::cout<<"discovery retained, resumed and promoted to movement PASS\n";
}
