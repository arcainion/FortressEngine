// Controlled white-box comparison of production rescue modes; no physical economy.
#include "../src/engine.cpp"
#include <chrono>
#include <iostream>
struct Result {uint64_t recovered,deaths,loss,ops; uint32_t peak; int first; std::vector<int> health;};
static void place(DFWorld& w,int i,int x,int y,int hp,bool buried,int hardness=5){auto& d=w.dwarves[i];d.x=x;d.y=y;d.z=4;d.health=hp;if(buried){int t=w.index(x,y,4);w.tiles[t].material=1;w.tiles[t].hardness=hardness;w.tiles.changed(t);w.topology_removed(t);if(!w.burial->bury(i+1,t,true))throw std::runtime_error("fixture");}}
static Result run(int scenario,bool ranked){DFWorld w({16,16,8,3,42});w.burial=std::make_unique<fortress::BurialLedger>(3,w.tiles.size());w.burialSurvival=true;w.rescueEnabled=true;w.rescuePathfinding=true;w.concurrentRescue=true;w.persistentRescue=ranked;
 place(w,0,5,6,10000,false);if(scenario==0){place(w,1,12,12,100,true);place(w,2,6,6,550,true);}else if(scenario==1){place(w,1,12,12,1000,true);place(w,2,6,6,1500,true);}else{place(w,1,4,6,1000,true);place(w,2,6,6,1000,true);}
 uint64_t ops=0;uint32_t peak=0;int first=0;for(int t=0;t<60;++t){++w.s.tick;w.rescue_step();if(!first&&!w.rescueJobs.jobs().empty())first=w.rescueJobs.jobs().begin()->second.victim;ops+=w.rescueSearchOps;peak=std::max(peak,w.rescueSearchOps);for(size_t i=0;i<w.dwarves.size();++i)if(w.burial->buried(i+1))w.update_dwarf(i);}
 return {w.rescueRecovered,w.burialStats.deaths,w.burialStats.health_lost,ops,peak,first,{w.dwarves[1].health,w.dwarves[2].health}};}
int main(){std::cout<<"scenario,policy,recovered,deaths,burial_hp_lost,total_bfs,peak_bfs,first_victim,hp2,hp3\n";for(int s=0;s<3;++s)for(bool p:{false,true}){auto a=run(s,p),b=run(s,p);if(a.recovered!=b.recovered||a.deaths!=b.deaths||a.loss!=b.loss||a.ops!=b.ops||a.peak!=b.peak||a.first!=b.first||a.health!=b.health||a.peak>4096||a.recovered+a.deaths!=2)return 1;std::cout<<s<<','<<(p?"deadline_persistent":"health_legacy")<<','<<a.recovered<<','<<a.deaths<<','<<a.loss<<','<<a.ops<<','<<a.peak<<','<<a.first<<','<<a.health[0]<<','<<a.health[1]<<'\n';}}
