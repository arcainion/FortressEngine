#include "../src/engine.cpp"
#include <iostream>
#define CHECK(x) do{if(!(x)){std::cerr<<__LINE__<<": "<<#x<<'\n';return 1;}}while(0)
static std::vector<uint8_t> snap(DFWorld* w){uint32_t n=0;if(df_save_size(w,&n))return {};std::vector<uint8_t> v(n);if(df_save(w,v.data(),n))return {};return v;}
int main(){
 DFConfig c{32,32,8,4,42};std::unique_ptr<DFWorld> w(df_create(&c));CHECK(w);auto*n=w.get();
 CHECK(!df_enable_populated_structural(n));CHECK(!df_enable_incremental_structural(n));CHECK(!df_enable_localized_structural(n));CHECK(!df_enable_structural_cooldown(n));CHECK(!df_enable_burial(n));CHECK(!df_enable_burial_survival(n));CHECK(!df_enable_rescue(n));CHECK(!df_enable_rescue_pathfinding(n));CHECK(!df_enable_concurrent_rescue(n));CHECK(!df_enable_persistent_rescue(n));CHECK(!df_enable_adaptive_rescue(n));
 int targets[2];for(int k=0;k<2;++k){int x=2+24*k;auto&a=n->dwarves[2*k];a.x=x;a.y=2;a.z=5;a.health=10000;auto&b=n->dwarves[2*k+1];b.x=x+3;b.y=2;b.z=4;b.health=10000;CHECK(!df_set_stairs(n,x,2,5));CHECK(!df_set_stairs(n,x,2,4));int t=targets[k]=n->index(b.x,b.y,b.z);auto&r=n->tiles[t];r.material=1;r.hardness=5;r.ore=0;n->tiles.changed(t);n->topology_removed(t);CHECK(n->burial->bury(2*k+2,t,true));}
 n->structural_restart();
 for(int k=0;k<2;++k){n->rescue_path_step(2*k+2,2*k+1,n->rescueSearchOps+1);CHECK(n->rescueFrontiers.count(targets[k]));CHECK(n->rescueJobs.reserve({uint32_t(2*k+2),uint32_t(2*k+1),uint32_t(targets[k]),0}));n->rescueVictim=n->rescueWorker=n->rescueProgress=0;n->rescueBusy=SIZE_MAX;}
 auto first=n->rescueFrontiers.at(targets[0]).encode();auto second=n->rescueFrontiers.at(targets[1]).encode();CHECK(first[2]==1&&second[2]==1);
 auto cp=snap(n);CHECK(!cp.empty());std::unique_ptr<DFWorld> r(df_load(cp.data(),cp.size()));CHECK(r&&snap(r.get())==cp);
 // Distant stair removal affects only the first frontier.
 CHECK(!df_remove_stairs(n,2,2,4));CHECK(n->rescueFrontiers.count(targets[0])==0);CHECK(n->rescueFrontiers.at(targets[1]).encode()==second);
 CHECK(!df_set_stairs(n,2,2,4));CHECK(n->rescueFrontiers.at(targets[1]).encode()==second);
 auto ep=snap(n);r.reset(df_load(ep.data(),ep.size()));CHECK(r&&snap(r.get())==ep);
 CHECK(!df_step(n,1));CHECK(!df_step(r.get(),1));CHECK(snap(n)==snap(r.get()));
 std::unique_ptr<DFWorld> replay(df_replay(ep.data(),ep.size(),nullptr,0,n->s.tick));CHECK(replay&&snap(replay.get())==snap(n));
 // A change above a discovered node affects its overhead safety, even if not visited.
 r.reset(df_load(cp.data(),cp.size()));CHECK(r);CHECK(!df_place_wall(r.get(),2,2,6));CHECK(!r->rescueFrontiers.count(targets[0]));CHECK(r->rescueFrontiers.at(targets[1]).encode()==second);
 auto wp=snap(r.get());std::unique_ptr<DFWorld> wr(df_load(wp.data(),wp.size()));CHECK(wr&&snap(wr.get())==wp);
 std::cout<<"localized pending frontier preservation, stair and overhead invalidation, checkpoint/replay PASS\n";
}
