#include "../src/engine.cpp"
#include <chrono>
#include <iostream>
#include <cstdlib>
#define CHECK(x) do { if(!(x)){std::cerr<<"failure "<<__LINE__<<": "<<#x<<'\n';return 1;} }while(0)
static std::vector<uint8_t> snap(DFWorld* w){uint32_t n=0;if(df_save_size(w,&n))return {};std::vector<uint8_t> v(n);if(df_save(w,v.data(),n))return {};return v;}
static auto inventory(DFWorld& w){std::map<std::tuple<int,int,int>,int> m;for(size_t i=0;i<w.tiles.size();++i){const auto& t=w.tiles[i];if(t.material)++m[{t.material,t.hardness,t.ore}];}return m;}
int main(int argc,char** argv){
 int pop=argc>1?std::atoi(argv[1]):100,ticks=argc>2?std::atoi(argv[2]):300;CHECK(pop>=100&&pop<=1000&&ticks>=2&&ticks<=10000);
 DFConfig c{64,64,16,pop,42};std::unique_ptr<DFWorld> w(df_create(&c));CHECK(w);auto* n=w.get();
 CHECK(!df_enable_populated_structural(n));CHECK(!df_enable_incremental_structural(n));CHECK(!df_enable_localized_structural(n));CHECK(!df_enable_structural_cooldown(n));CHECK(!df_enable_burial(n));CHECK(!df_enable_burial_survival(n));CHECK(!df_enable_rescue(n));CHECK(!df_enable_rescue_pathfinding(n));CHECK(!df_enable_concurrent_rescue(n));CHECK(!df_enable_persistent_rescue(n));
 int victims=pop/10;std::vector<int> targets;std::vector<int> recovery(victims,-1);int64_t health=0,latency=0;
 for(int i=0;i<victims;++i){auto& d=n->dwarves[i];int a=n->index(d.x,d.y,d.z);CHECK(!n->tiles[a].material);n->tiles[a].material=1;n->tiles[a].hardness=5;n->tiles[a].ore=0;n->tiles.changed(a);n->topology_removed(a);CHECK(n->burial->bury(i+1,a,true));targets.push_back(a);}
 n->structural_restart();auto before=inventory(*n);auto initial=snap(n);CHECK(!initial.empty());std::vector<double> ms;uint32_t peak=0,peakjobs=0;uint64_t ops=0;int recovered=0;
#ifdef DF_RESCUE_PROFILE
 uint64_t ranking=0,bfs=0,route=0,calls=0;
#endif
 for(int k=1;k<=ticks;++k){auto t=std::chrono::steady_clock::now();CHECK(!df_step(n,1));ms.push_back(std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t).count());
#ifdef DF_RESCUE_PROFILE
 ranking+=n->rescueProfile.ranking;bfs+=n->rescueProfile.bfs;route+=n->rescueProfile.route;calls+=n->rescueProfile.calls;n->rescueProfile={};
#endif
 CHECK(n->rescueSearchOps<=4096);ops+=n->rescueSearchOps;peak=std::max(peak,n->rescueSearchOps);peakjobs=std::max(peakjobs,uint32_t(n->rescueJobs.size()));CHECK(n->rescueJobs.size()<=8);std::set<uint32_t> ids;for(auto& e:n->rescueJobs.jobs()){auto r=e.second;CHECK(e.first==r.tile&&ids.insert(r.worker).second&&ids.insert(r.victim).second);}
 for(int i=0;i<victims;++i)if(recovery[i]<0&&!n->burial->buried(i+1)){recovery[i]=k;if(n->dwarves[i].health){++recovered;health+=n->dwarves[i].health;latency+=k;}}
 if(k==1||k==ticks/2){auto cp=snap(n);std::unique_ptr<DFWorld> copy(df_load(cp.data(),cp.size()));CHECK(copy&&snap(copy.get())==cp);CHECK(!df_step(copy.get(),1));CHECK(!df_step(n,1));CHECK(snap(copy.get())==snap(n));w.reset(df_load(cp.data(),cp.size()));CHECK(w);n=w.get();}}
 int excavated=0;for(int a:targets)if(!n->tiles[a].material)++excavated;before[{1,5,0}]-=excavated;if(!before[{1,5,0}])before.erase({1,5,0});CHECK(inventory(*n)==before);
 std::unique_ptr<DFWorld> replay(df_replay(initial.data(),initial.size(),nullptr,0,n->s.tick));CHECK(replay&&snap(replay.get())==snap(n));CHECK(peakjobs==8);std::sort(ms.begin(),ms.end());double p95=ms[(ms.size()*95+99)/100-1];
 #ifdef DF_RESCUE_PROFILE
 std::cerr<<"profile,"<<pop<<','<<ranking<<','<<bfs<<','<<route<<','<<calls<<'\n';
#endif
 std::cout<<pop<<','<<victims<<','<<ticks<<','<<recovered<<','<<n->burialStats.deaths<<','<<excavated<<','<<peakjobs<<','<<peak<<','<<ops<<','<<health<<','<<latency<<','<<p95<<','<<ms.back()<<",PASS,PASS,PASS\n";return p95<25&&ms.back()<100?0:2;
}
