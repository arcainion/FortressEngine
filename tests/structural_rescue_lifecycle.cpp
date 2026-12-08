#include "../src/engine.cpp"
#include <chrono>
#include <iostream>
#include <fstream>
#define CHECK(x) do{if(!(x)){std::cerr<<"line "<<__LINE__<<": "<<#x<<'\n';return 1;}}while(0)
static std::vector<uint8_t> snap(DFWorld* w){uint32_t n=0;if(df_save_size(w,&n))return {};std::vector<uint8_t> v(n);if(df_save(w,v.data(),n))return {};return v;}
struct Life {int wait=0,search=0,travel=0,dig=0,other=0,first=-1,end=-1,hp=0;bool dead=false,ever=false;int drops=0;};
int main(int argc,char** argv){
 DFConfig c{64,64,8,1000,42};std::unique_ptr<DFWorld> w(df_create(&c));CHECK(w);auto*n=w.get();
 CHECK(!df_enable_populated_structural(n));CHECK(!df_enable_incremental_structural(n));CHECK(!df_enable_localized_structural(n));CHECK(!df_enable_structural_cooldown(n));CHECK(!df_enable_burial(n));CHECK(!df_enable_burial_survival(n));CHECK(!df_enable_rescue(n));CHECK(!df_enable_rescue_pathfinding(n));CHECK(!df_enable_concurrent_rescue(n));CHECK(!df_enable_persistent_rescue(n));
 CHECK(!df_set_stairs(n,0,0,4));CHECK(!df_set_stairs(n,0,0,5));
 for(int i=0;i<8;++i){auto&a=n->dwarves[i];a.x=0;a.y=0;a.z=5;a.health=10000;auto&b=n->dwarves[i+8];b.x=55+i;b.y=60;b.z=4;b.health=10000;int t=n->index(b.x,b.y,b.z);auto&r=n->tiles[t];r.material=1;r.hardness=5;r.ore=0;n->tiles.changed(t);n->topology_removed(t);CHECK(n->burial->bury(i+9,t,true));}
 // Add 92 distinct buried workers on the lower level, away from the eight primary targets.
 for(int i=16;i<108;++i){auto& b=n->dwarves[i];b.x=10+(i-16)%23;b.y=10+(i-16)/23;b.z=4;b.health=10000;int t=n->index(b.x,b.y,b.z);auto&r=n->tiles[t];r.material=1;r.hardness=5;r.ore=0;n->tiles.changed(t);n->topology_removed(t);CHECK(n->burial->bury(i+1,t,true));}
 for(int i=108;i<1000;++i){auto& d=n->dwarves[i];d.z=5;}
 n->structural_restart();
 // Seed authoritative reservations to isolate fairness from discovery admission.
 for(int i=0;i<8;++i){auto&b=n->dwarves[i+8];auto t=n->index(b.x,b.y,b.z);CHECK(n->rescueJobs.reserve({uint32_t(i+9),uint32_t(i+1),uint32_t(t),0}));}
 auto initial=snap(n);CHECK(!initial.empty());std::unique_ptr<DFWorld> copy(df_load(initial.data(),initial.size()));CHECK(copy&&snap(copy.get())==initial);
 std::map<uint32_t,Life> life;for(uint32_t id=9;id<=108;++id)life[id]=Life{};
 std::ofstream trace("rescue-lifecycle-ticks.csv");trace<<"tick,jobs,pending,found,search_ops,recovered,deaths,frontier_losses\n";
 std::set<uint32_t> oldJobs;std::map<int,int> oldFrontiers;int losses=0,full=0;
 auto observe=[&](){int tick=int(n->s.tick);std::map<uint32_t,fortress::RescueReservation> jobs;std::map<int,int> frontiers;int pending=0,found=0,lost=0;
 for(auto& e:n->rescueJobs.jobs())jobs.emplace(e.second.victim,e.second);
 for(auto& e:n->rescueFrontiers){auto v=e.second.encode();frontiers[e.first]=v[2];if(v[3]<0)++pending;else ++found;}
 for(auto& e:oldFrontiers)if(!frontiers.count(e.first)||frontiers[e.first]<e.second)++lost;losses+=lost;if(jobs.size()==8)++full;
 for(auto& e:life){auto id=e.first;auto& l=e.second;auto& d=n->dwarves[id-1];if(l.end>=0)continue;auto j=jobs.find(id);if(j!=jobs.end()){l.ever=true;if(l.first<0)l.first=tick;}
 if(oldJobs.count(id)&&j==jobs.end()&&d.health&&n->burial->buried(id))++l.drops;
 if(!d.health||!n->burial->buried(id)){l.end=tick;l.hp=d.health;l.dead=!d.health;continue;}
 if(j==jobs.end())++l.wait;else if(j->second.progress)++l.dig;else {auto f=n->rescueFrontiers.find(j->second.tile);if(f==n->rescueFrontiers.end())++l.other;else if(f->second.encode()[3]<0)++l.search;else ++l.travel;}}
 oldJobs.clear();for(auto& e:jobs)oldJobs.insert(e.first);oldFrontiers=std::move(frontiers);trace<<tick<<','<<jobs.size()<<','<<pending<<','<<found<<','<<n->rescueSearchOps<<','<<n->rescueRecovered<<','<<n->burialStats.deaths<<','<<lost<<'\n';};
 for(auto& e:n->rescueJobs.jobs()){life[e.second.victim].ever=true;life[e.second.victim].first=0;oldJobs.insert(e.second.victim);}
 uint32_t peak=0;int saturated=0;std::map<int,int> previous;std::vector<double> timings;int discovered=0;
 for(int tick=0;tick<40;++tick){auto start=std::chrono::steady_clock::now();CHECK(!df_step(n,1));observe();timings.push_back(std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count());CHECK(n->rescueSearchOps<=4096);peak=std::max(peak,n->rescueSearchOps);CHECK(n->rescueJobs.size()==8);CHECK(n->rescueFrontiers.size()==8);int found=0;for(auto& e:n->rescueFrontiers){auto v=e.second.encode();if(v[3]>=0)++found;else {CHECK(v[2]>previous[e.first]);if(tick<10)CHECK(v[2]-previous[e.first]==512);}previous[e.first]=v[2];}if(!found&&n->rescueSearchOps==4096)++saturated;CHECK(!df_step(copy.get(),1));CHECK(snap(n)==snap(copy.get()));if(tick==3){auto cp=snap(n);copy.reset(df_load(cp.data(),cp.size()));CHECK(copy&&snap(copy.get())==cp);}if(found==8){discovered=tick+1;break;}}
 CHECK(saturated>=10);CHECK(discovered>0);CHECK(peak==4096);auto end=snap(n);std::unique_ptr<DFWorld> replay(df_replay(initial.data(),initial.size(),nullptr,0,n->s.tick));CHECK(replay&&snap(replay.get())==end);
 // Continue full simulation after discovery, recording survival without assuming all are recoverable.
 for(int tick=discovered;tick<300;++tick){auto start=std::chrono::steady_clock::now();CHECK(!df_step(n,1));observe();timings.push_back(std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count());CHECK(n->rescueSearchOps<=4096);std::set<uint32_t> ids;for(auto& e:n->rescueJobs.jobs()){auto r=e.second;CHECK(ids.insert(r.worker).second&&ids.insert(r.victim).second);}}
 end=snap(n);replay.reset(df_replay(initial.data(),initial.size(),nullptr,0,n->s.tick));CHECK(replay&&snap(replay.get())==end);
 if(argc>1){std::ofstream out(argv[1],std::ios::binary);out.write(reinterpret_cast<const char*>(end.data()),end.size());CHECK(out.good());}
 std::ofstream csv("rescue-lifecycle-victims.csv");csv<<"victim,first_assignment,terminal_tick,health,dead,unassigned_ticks,pending_ticks,route_ticks,excavation_ticks,other_reserved_ticks,observed_drops\n";int never=0,neverdead=0,assigneddead=0,alive=0;for(auto& e:life){auto& l=e.second;CHECK(l.end>=0);CHECK(l.wait+l.search+l.travel+l.dig+l.other==l.end-1);never+=!l.ever;neverdead+=l.dead&&!l.ever;assigneddead+=l.dead&&l.ever;alive+=!l.dead;csv<<e.first<<','<<l.first<<','<<l.end<<','<<l.hp<<','<<l.dead<<','<<l.wait<<','<<l.search<<','<<l.travel<<','<<l.dig<<','<<l.other<<','<<l.drops<<'\n';}CHECK(alive==int(n->rescueRecovered));CHECK(neverdead+assigneddead==int(n->burialStats.deaths));CHECK(csv.good()&&trace.good());std::cout<<"never_assigned="<<never<<" never_assigned_deaths="<<neverdead<<" assigned_deaths="<<assigneddead<<" observed_frontier_losses="<<losses<<" full_reservation_ticks="<<full<<"\n";
 std::cout<<"recovered="<<n->rescueRecovered<<" deaths="<<n->burialStats.deaths<<" ";
 std::sort(timings.begin(),timings.end());std::cout<<"frontiers=8 saturated_ticks="<<saturated<<" discovery_ticks="<<discovered<<" peak="<<peak<<" p95_ms="<<timings[(timings.size()*95+99)/100-1]<<" max_ms="<<timings.back()<<" checkpoint/replay PASS\n";
}
