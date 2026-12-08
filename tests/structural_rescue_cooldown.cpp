#include "../src/engine.cpp"
#include <iostream>
#define CHECK(x) do{if(!(x)){std::cerr<<__LINE__<<": "<<#x<<'\n';return 1;}}while(0)
static std::vector<uint8_t> snap(DFWorld* w){uint32_t n=0;if(df_save_size(w,&n))return {};std::vector<uint8_t> v(n);if(df_save(w,v.data(),n))return {};return v;}
int main(){
 DFConfig c{16,16,8,2,42};std::unique_ptr<DFWorld> w(df_create(&c));CHECK(w);auto*n=w.get();
 CHECK(!df_enable_populated_structural(n));CHECK(!df_enable_incremental_structural(n));CHECK(!df_enable_localized_structural(n));CHECK(!df_enable_structural_cooldown(n));CHECK(!df_enable_burial(n));CHECK(!df_enable_burial_survival(n));CHECK(!df_enable_rescue(n));CHECK(!df_enable_rescue_pathfinding(n));CHECK(!df_enable_concurrent_rescue(n));CHECK(!df_enable_persistent_rescue(n));CHECK(!df_enable_adaptive_rescue(n));
 auto& a=n->dwarves[0];a.x=5;a.y=6;a.z=4;a.health=10000;
 auto& b=n->dwarves[1];b.x=8;b.y=6;b.z=4;b.health=750;
 int t=n->index(8,6,4);n->tiles[t].material=1;n->tiles[t].hardness=5;n->tiles[t].ore=0;n->tiles.changed(t);n->topology_removed(t);CHECK(n->burial->bury(2,t,true));
 for(int y=0;y<=10;++y){int k=n->index(6,y,4);n->tiles[k].material=1;n->tiles[k].hardness=5;n->tiles[k].ore=0;n->tiles.changed(k);n->topology_removed(k);}n->structural_restart();
 n->rescue_path_step(2,1);CHECK(n->rescueSearchOps>0);CHECK(n->rescueFailures.size()==1);CHECK(n->rescueFailures.begin()->second.reason==2);
 n->rescueSearchOps=0;n->rescue_path_step(2,1);CHECK(n->rescueSearchOps==0);
 auto cp=snap(n);CHECK(!cp.empty());CHECK(cp[4]==41);std::unique_ptr<DFWorld> r(df_load(cp.data(),cp.size()));CHECK(r&&snap(r.get())==cp);CHECK(r->rescue_candidate_blocked(2,1));
 CHECK(!df_step(n,1));CHECK(!df_step(r.get(),1));CHECK(snap(n)==snap(r.get()));std::unique_ptr<DFWorld> replay(df_replay(cp.data(),cp.size(),nullptr,0,n->s.tick));CHECK(replay&&snap(replay.get())==snap(n));
 r.reset(df_load(cp.data(),cp.size()));CHECK(r);r->dwarves[0].x=4;CHECK(!r->rescue_candidate_blocked(2,1));CHECK(r->rescueFailures.empty());
 r.reset(df_load(cp.data(),cp.size()));CHECK(r);r->topology_added(r->index(6,6,4));CHECK(r->rescueFailures.empty());
 r.reset(df_load(cp.data(),cp.size()));CHECK(r);r->s.tick+=30;CHECK(!r->rescue_candidate_blocked(2,1));
 auto bad=cp;bad[36]=99;uint32_t sum=checksum(bad.data(),bad.size()-4);for(int k=0;k<4;++k)bad[bad.size()-4+k]=uint8_t(sum>>(8*k));CHECK(!df_load(bad.data(),bad.size()));
 // Exercise bounded deterministic insertion using valid population identities.
 {DFWorld large({16,16,8,132,42});large.adaptiveRescue=true;
 large.burial=std::make_unique<fortress::BurialLedger>(large.dwarves.size(),large.tiles.size());
 for(uint32_t v=1;v<=65;++v){auto& d=large.dwarves[v-1];d.health=10000;d.x=(v-1)%16;d.y=(v-1)/16;d.z=4;int t=large.index(d.x,d.y,d.z);large.tiles[t].material=1;CHECK(large.burial->bury(v,t,true));
 for(uint32_t j=66;j<=132;++j){auto& a=large.dwarves[j-1];a.health=10000;a.x=0;a.y=10;a.z=4;large.record_rescue_failure(v,j,t,large.index(a.x,a.y,a.z),1);CHECK(large.rescueFailures.size()<=4096);}}
 CHECK(large.rescueFailures.size()==4096);CHECK(!large.rescueFailures.count({1,66}));CHECK(large.rescue_candidate_blocked(65,132));large.s.tick+=20;large.prune_rescue_failures();CHECK(large.rescueFailures.empty());}
 std::cout<<"registry saturation and expiry PASS\n";
 std::cout<<"cooldown, movement, topology, expiry, malformed save and checkpoint/replay PASS\n";
}
