#include "../src/engine.cpp"
#include <chrono>
#include <iostream>
#define CHECK(x) do{if(!(x)){std::cerr<<"line "<<__LINE__<<": "<<#x<<'\n';return 1;}}while(0)
static std::vector<uint8_t> snap(DFWorld* w){uint32_t n=0;if(df_save_size(w,&n))return {};std::vector<uint8_t> v(n);if(df_save(w,v.data(),n))return {};return v;}
int main(){
 DFConfig c{64,64,8,2,42};std::unique_ptr<DFWorld> w(df_create(&c));CHECK(w);auto*n=w.get();
 CHECK(!df_enable_populated_structural(n));CHECK(!df_enable_incremental_structural(n));CHECK(!df_enable_localized_structural(n));CHECK(!df_enable_structural_cooldown(n));CHECK(!df_enable_burial(n));CHECK(!df_enable_burial_survival(n));CHECK(!df_enable_rescue(n));CHECK(!df_enable_rescue_pathfinding(n));CHECK(!df_enable_concurrent_rescue(n));CHECK(!df_enable_persistent_rescue(n));
 for(int y=0;y<2;++y)for(int z=4;z<=5;++z)CHECK(!df_set_stairs(n,0,y,z));
 auto&a=n->dwarves[0];a.x=0;a.y=0;a.z=5;a.health=10000;auto&b=n->dwarves[1];b.x=60;b.y=60;b.z=4;b.health=10000;
 int target=n->index(60,60,4);auto&t=n->tiles[target];t.material=1;t.hardness=5;t.ore=0;n->tiles.changed(target);n->topology_removed(target);n->structural_restart();CHECK(n->burial->bury(2,target,true));
 CHECK(!df_step(n,1));CHECK(n->rescueSearchOps==4096);CHECK(n->rescueJobs.size()==1);CHECK(n->rescueFrontiers.count(target));auto f=n->rescueFrontiers.at(target).encode();CHECK(f[2]==4096&&f[3]==-1);CHECK(a.z==5);
 auto cp=snap(n);CHECK(!cp.empty());std::unique_ptr<DFWorld> copy(df_load(cp.data(),cp.size()));CHECK(copy&&snap(copy.get())==cp);
 CHECK(!df_step(n,1));CHECK(!df_step(copy.get(),1));CHECK(snap(n)==snap(copy.get()));CHECK(n->rescueFrontiers.count(target));auto g=n->rescueFrontiers.at(target).encode();CHECK(g[2]>f[2]);CHECK(g[3]>=0);std::cout<<"first=4096 resumed="<<g[2]<<" route="<<n->rescueFrontiers.at(target).route().size()<<std::endl;
 // Disrupt primary stair in independently restored pending world; alternative remains.
 std::unique_ptr<DFWorld> edit(df_load(cp.data(),cp.size()));CHECK(edit);CHECK(!df_remove_stairs(edit.get(),0,0,4));CHECK(edit->rescueFrontiers.empty());
 uint32_t peak=4096;int k=0;for(;k<190&&edit->burial->buried(2);++k){CHECK(!df_step(edit.get(),1));peak=std::max(peak,edit->rescueSearchOps);CHECK(edit->rescueSearchOps<=4096);}CHECK(!edit->burial->buried(2)&&edit->dwarves[1].health);CHECK(edit->dwarves[0].z==4);
 for(int i=0;i<190&&n->burial->buried(2);++i){CHECK(!df_step(n,1));CHECK(n->rescueSearchOps<=4096);}CHECK(!n->burial->buried(2)&&n->dwarves[1].health);std::unique_ptr<DFWorld> replay(df_replay(cp.data(),cp.size(),nullptr,0,n->s.tick));CHECK(replay&&snap(replay.get())==snap(n));
 std::cout<<"alternative recovery ticks="<<k<<" health="<<edit->dwarves[1].health<<" peak="<<peak<<" baseline health="<<n->dwarves[1].health<<" checkpoint and replay PASS\n";
}
