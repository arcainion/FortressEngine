#include <string>
#include "../src/engine.cpp"
#include <chrono>
#include <iostream>
#include <fstream>
#define CHECK(x) do{if(!(x)){std::cerr<<"line "<<__LINE__<<": "<<#x<<'\n';return 1;}}while(0)
static std::vector<uint8_t> snap(DFWorld* w){uint32_t n=0;if(df_save_size(w,&n))return {};std::vector<uint8_t> v(n);if(df_save(w,v.data(),n))return {};return v;}
static void place(DFWorld& w,int i,int x,int y,int hp,bool buried){
 auto& d=w.dwarves[i];d.x=x;d.y=y;d.z=4;d.health=hp;
 if(buried){int t=w.index(x,y,4);w.tiles[t].material=1;w.tiles[t].hardness=5;if(!w.burial->bury(i+1,t,true))throw std::runtime_error("fixture");}
}
static void setup(DFWorld& w){w.burial=std::make_unique<fortress::BurialLedger>(w.dwarves.size(),w.tiles.size());w.persistentRescue=true;w.concurrentRescue=true;w.adaptiveRescue=true;}
static int focused(){
 // A reservation can complete on the last living tick with one dig tick left.
 {DFWorld w({16,16,8,2,42});setup(w);place(w,0,5,6,10000,false);place(w,1,6,6,50,true);int t=w.index(6,6,4);CHECK(w.rescueJobs.reserve({2,1,uint32_t(t),9}));w.concurrent_rescue_step();CHECK(w.rescueRecovered==1);CHECK(!w.burial->buried(2));}
 // An impossible reservation releases the worker for an achievable victim this tick.
 {DFWorld w({16,16,8,3,42});setup(w);place(w,0,5,6,10000,false);place(w,1,12,12,50,true);place(w,2,6,6,1000,true);int t=w.index(12,12,4);CHECK(w.rescueJobs.reserve({2,1,uint32_t(t),0}));w.concurrent_rescue_step();CHECK(!w.rescueJobs.jobs().count(t));CHECK(w.rescueJobs.size()==1);CHECK(w.rescueJobs.jobs().begin()->second.victim==3);}
 // Manhattan estimate fits, but a wall detour does not: reject the discovered route.
 {DFWorld w({16,16,8,2,42});setup(w);place(w,0,5,6,10000,false);place(w,1,8,6,750,true);for(int y=0;y<=10;++y){auto& t=w.tiles[w.index(6,y,4)];t.material=1;t.hardness=5;}w.rescue_path_step(2,1);CHECK(w.rescueSearchOps>0);CHECK(w.rescueVictim==0&&w.rescueWorker==0);CHECK(w.rescueFrontiers.empty());CHECK(w.dwarves[0].x==5&&w.dwarves[0].y==6);}
 // A victim at exactly the excavation deadline is admitted (rescue precedes damage).
 {DFWorld w({16,16,8,2,42});setup(w);place(w,0,5,6,10000,false);place(w,1,6,6,500,true);w.rescue_path_step();CHECK(w.rescueVictim==2&&w.rescueProgress==1);}
 return 0;
}
int main(int argc,char** argv){
 CHECK(!focused());std::cout<<"deadline boundaries, partial excavation, reassignment and detour rejection PASS\n";
 CHECK(DFWorld::rescue_deadline_feasible(50,0,1));CHECK(!DFWorld::rescue_deadline_feasible(50,1,1));CHECK(DFWorld::rescue_deadline_feasible(501,1,10));CHECK(!DFWorld::rescue_deadline_feasible(500,1,10));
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
 auto end=snap(n);DFCommand cmd{0,66,0,0,0};std::unique_ptr<DFWorld> replay(df_replay(initial.data(),initial.size(),&cmd,1,n->s.tick));CHECK(replay&&snap(replay.get())==end);CHECK(n->rescueRecovered+n->burialStats.deaths==100);CHECK(n->rescueRecovered+n->burialStats.deaths==100);CHECK(n->rescueCapacity==8);CHECK(peakJobs>8);std::sort(times.begin(),times.end());std::cout<<cap<<","<<n->rescueRecovered<<","<<n->burialStats.deaths<<","<<assigned.size()<<","<<peakJobs<<","<<peak<<","<<times[284]<<","<<times.back()<<"\n";
}
