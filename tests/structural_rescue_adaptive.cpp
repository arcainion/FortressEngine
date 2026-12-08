#include <string>
#include "../src/engine.cpp"
#include <chrono>
#include <iostream>
#include <fstream>
#define CHECK(x) do{if(!(x)){std::cerr<<"line "<<__LINE__<<": "<<#x<<'\n';return 1;}}while(0)
static std::vector<uint8_t> snap(DFWorld* w){uint32_t n=0;if(df_save_size(w,&n))return {};std::vector<uint8_t> v(n);if(df_save(w,v.data(),n))return {};return v;}
int main(int argc,char** argv){
 DFConfig c{64,64,8,1000,42};std::unique_ptr<DFWorld> w(df_create(&c));CHECK(w);auto*n=w.get();
 CHECK(!df_enable_populated_structural(n));CHECK(!df_enable_incremental_structural(n));CHECK(!df_enable_localized_structural(n));CHECK(!df_enable_structural_cooldown(n));CHECK(!df_enable_burial(n));CHECK(!df_enable_burial_survival(n));CHECK(!df_enable_rescue(n));CHECK(!df_enable_rescue_pathfinding(n));CHECK(!df_enable_concurrent_rescue(n));CHECK(!df_enable_persistent_rescue(n));
 CHECK(!df_set_stairs(n,0,0,4));CHECK(!df_set_stairs(n,0,0,5));
 for(int i=0;i<8;++i){auto&a=n->dwarves[i];a.x=0;a.y=0;a.z=5;a.health=10000;auto&b=n->dwarves[i+8];b.x=55+i;b.y=60;b.z=4;b.health=10000;int t=n->index(b.x,b.y,b.z);auto&r=n->tiles[t];r.material=1;r.hardness=5;r.ore=0;n->tiles.changed(t);n->topology_removed(t);CHECK(n->burial->bury(i+9,t,true));}
 // Add 92 distinct buried workers on the lower level, away from the eight primary targets.
 for(int i=16;i<108;++i){auto& b=n->dwarves[i];b.x=10+(i-16)%23;b.y=10+(i-16)/23;b.z=4;b.health=10000;int t=n->index(b.x,b.y,b.z);auto&r=n->tiles[t];r.material=1;r.hardness=5;r.ore=0;n->tiles.changed(t);n->topology_removed(t);CHECK(n->burial->bury(i+1,t,true));}
 for(int i=108;i<1000;++i){auto& d=n->dwarves[i];d.z=5;}
 n->structural_restart();
 auto cap=argc>1?uint32_t(std::stoi(argv[1])):8u;
 auto initial=snap(n);CHECK(!initial.empty());CHECK(df_set_rescue_capacity(n,17)!=0);CHECK(!df_enable_adaptive_rescue(n));CHECK(df_set_rescue_capacity(n,64)!=0);
 auto configured=snap(n);std::unique_ptr<DFWorld> copy(df_load(configured.data(),configured.size()));CHECK(copy&&snap(copy.get())==configured&&copy->adaptiveRescue&&copy->rescueCapacity==n->rescueCapacity);
 std::vector<double> times;size_t peakJobs=0;uint32_t peak=0;std::set<uint32_t> assigned;
 for(int tick=0;tick<300;++tick){auto start=std::chrono::steady_clock::now();CHECK(!df_step(n,1));times.push_back(std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count());CHECK(n->rescueSearchOps<=4096);peak=std::max(peak,n->rescueSearchOps);peakJobs=std::max(peakJobs,n->rescueJobs.size());CHECK(n->rescueJobs.size()<=n->rescueCapacity);std::set<uint32_t> ids;for(auto& e:n->rescueJobs.jobs()){auto r=e.second;CHECK(ids.insert(r.worker).second&&ids.insert(r.victim).second);assigned.insert(r.victim);}if(tick==3||tick==149){auto cp=snap(n);copy.reset(df_load(cp.data(),cp.size()));CHECK(copy&&snap(copy.get())==cp);CHECK(copy->adaptiveRescue&&copy->rescueCapacity==n->rescueCapacity);if(n->rescueJobs.size()>8)CHECK(df_set_rescue_capacity(copy.get(),8)!=0);}}
 auto end=snap(n);DFCommand cmd{0,66,0,0,0};std::unique_ptr<DFWorld> replay(df_replay(initial.data(),initial.size(),&cmd,1,n->s.tick));CHECK(replay&&snap(replay.get())==end);CHECK(n->rescueRecovered+n->burialStats.deaths==100);CHECK(n->rescueRecovered>=39);CHECK(n->rescueCapacity==8);CHECK(peakJobs>8);std::sort(times.begin(),times.end());std::cout<<cap<<","<<n->rescueRecovered<<","<<n->burialStats.deaths<<","<<assigned.size()<<","<<peakJobs<<","<<peak<<","<<times[284]<<","<<times.back()<<"\n";
}
