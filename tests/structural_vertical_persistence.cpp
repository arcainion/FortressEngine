#include "../src/engine.cpp"
#include <iostream>
#define CHECK(x) do{if(!(x)){std::cerr<<__LINE__<<": "<<#x<<'\n';return 1;}}while(0)
static std::vector<uint8_t> snap(DFWorld* w){uint32_t n=0;if(df_save_size(w,&n))return {};std::vector<uint8_t> v(n);if(df_save(w,v.data(),n))return {};return v;}
static auto inventory(DFWorld& w){std::map<std::tuple<int,int,int>,int> m;for(size_t i=0;i<w.tiles.size();++i){const auto& t=w.tiles[i];if(t.material)++m[{t.material,t.hardness,t.ore}];}return m;}
int main(){
 DFConfig c{8,8,8,2,42};std::unique_ptr<DFWorld> w(df_create(&c));CHECK(w);
 auto* n=w.get();CHECK(!df_enable_populated_structural(n));CHECK(!df_enable_incremental_structural(n));CHECK(!df_enable_localized_structural(n));CHECK(!df_enable_structural_cooldown(n));CHECK(!df_enable_burial(n));CHECK(!df_enable_burial_survival(n));CHECK(!df_enable_rescue(n));CHECK(!df_enable_rescue_pathfinding(n));CHECK(!df_enable_concurrent_rescue(n));CHECK(!df_enable_persistent_rescue(n));
 auto& a=n->dwarves[0];a.x=2;a.y=2;a.z=5;a.health=10000;auto& b=n->dwarves[1];b.x=5;b.y=2;b.z=4;b.health=9000;
 int target=n->index(5,2,4);CHECK(!df_set_stairs(n,2,2,5));CHECK(!df_set_stairs(n,2,2,4));
 n->tiles[target].material=1;n->tiles[target].hardness=5;n->tiles[target].ore=0;n->tiles.changed(target);n->topology_removed(target);n->structural_restart();CHECK(n->burial->bury(2,target,true));
 n->rescue_path_step(0,0,1);CHECK(n->rescueWorker==1&&n->rescueVictim==2);CHECK(n->rescueFrontiers.count(target));CHECK(n->rescueJobs.reserve({2,1,uint32_t(target),0}));n->rescueVictim=n->rescueWorker=n->rescueProgress=0;n->rescueBusy=SIZE_MAX;
 auto cp=snap(n);CHECK(!cp.empty());std::unique_ptr<DFWorld> restored(df_load(cp.data(),cp.size()));CHECK(restored&&snap(restored.get())==cp);
 CHECK(!df_step(n,1));CHECK(!df_step(restored.get(),1));CHECK(snap(n)==snap(restored.get()));std::unique_ptr<DFWorld> replay(df_replay(cp.data(),cp.size(),nullptr,0,n->s.tick));CHECK(replay&&snap(replay.get())==snap(n));
 std::unique_ptr<DFWorld> edit(df_load(cp.data(),cp.size()));CHECK(edit);CHECK(!df_remove_stairs(edit.get(),2,2,4));CHECK(edit->rescueFrontiers.empty());CHECK(!df_set_stairs(edit.get(),2,2,4));CHECK(edit->rescueFrontiers.empty());auto ep=snap(edit.get());std::unique_ptr<DFWorld> ec(df_load(ep.data(),ep.size()));CHECK(ec&&snap(ec.get())==ep);
 // Protected stair test uses a separate dry world so excavation cannot affect the inventory audit.
 DFWorld s({8,8,8,0,42});s.structuralEnabled=true;s.persistentRescue=true;CHECK(!df_enable_incremental_structural(&s));CHECK(!df_set_stairs(&s,2,2,5));CHECK(!df_place_wall(&s,2,2,6));auto inv=inventory(s);for(int i=0;i<20;++i)s.structural_incremental_step();CHECK(s.tiles[s.index(2,2,5)].stairs&&s.tiles[s.index(2,2,5)].material==0);CHECK(s.tiles[s.index(2,2,6)].material==1);CHECK(inventory(s)==inv);CHECK(!df_remove_stairs(&s,2,2,5));for(int i=0;i<20;++i)s.structural_incremental_step();CHECK(s.tiles[s.index(2,2,6)].material==0);CHECK(inventory(s)==inv);
 std::cout<<"vertical pending checkpoint, replay, stair invalidation/reconstruction and protected stair conservation PASS\n";
}
