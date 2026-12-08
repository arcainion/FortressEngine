#include <string>
#define FE_VERTICAL_ACCESS_NO_MAIN
#include "structural_vertical_access.cpp"
#undef FE_VERTICAL_ACCESS_NO_MAIN
static int extended_route(bool down,int interruption){
 DFConfig c{32,32,8,2,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();const int x=14,y=14,z=n->dwarves[0].z,dir=down?1:-1,mid=z+dir,sz=z+2*dir;
 CHECK(df_enable_extended_approach(n)==-2&&vertical_enable(n)&&!df_enable_stacked_access(n)&&!df_enable_mixed_level_access(n));auto old=snap(n);CHECK(!df_journal_begin(n)&&!df_enable_extended_approach(n)&&!df_enable_extended_approach(n)&&replay(n,old)&&write_extended_fixture(n,old,"extended_approach_activation"));
 for(auto p:std::array<std::pair<int,int>,4>{{{x+6,sz},{x+6,mid},{x+2,mid},{x+2,z}}}){if(n->solid(n->index(p.first,y,p.second)))CHECK(!df_fluid_excavate(n,p.first,y,p.second));CHECK(!df_set_stairs(n,p.first,y,p.second));}
 for(int i=x+3;i<x+6;++i){if(n->solid(n->index(i,y,mid)))CHECK(!df_fluid_excavate(n,i,y,mid));CHECK(!df_set_stairs(n,i,y,mid));}
 n->dwarves[0].x=x;n->dwarves[0].y=y;n->dwarves[0].z=z;n->dwarves[1].x=x+6;n->dwarves[1].y=y;n->dwarves[1].z=sz;
 std::vector<int> prefix;CHECK(!n->access_stair_prefix(n->index(x+6,y,sz),z,prefix));
 auto initial=snap(n);CHECK(initial[4]==94);w.reset(df_load(initial.data(),initial.size()));CHECK(w&&snap(w.get())==initial);n=w.get();CHECK(!df_journal_begin(n));
 for(auto xy:std::array<std::pair<int,int>,4>{{{1,0},{-1,0},{0,1},{0,-1}}})CHECK(!df_place_wall(n,x+xy.first,y+xy.second,z));CHECK(!df_supply_structural_item(n,4,x,y,z+1));
 bool cross=false;for(int t=0;t<12&&!cross;++t){CHECK(!df_step(n,1)&&!df_audit_logistics(n)&&n->accessSearchOps<=4096);cross=!n->generalDigs.empty()&&n->dwarves[1].z==mid;}
 CHECK(cross&&n->accessVerticalAdmissions==1&&n->dwarves[1].x==x+6&&n->generalDigs[0].path.front()==n->index(x+5,y,mid));
 std::cout<<"first vertical transition tick="<<n->s.tick<<" probes="<<n->accessSearchOps<<std::endl;
 auto cp=snap(n);World restored(df_load(cp.data(),cp.size()),df_destroy);CHECK(restored&&snap(restored.get())==cp&&cp[12]==1);
 {auto bad=cp;overwrite(bad,4,93);World invalid(df_load(bad.data(),bad.size()),df_destroy);CHECK(!invalid);}
 {auto bad=cp;overwrite(bad,32,UINT32_MAX);World invalid(df_load(bad.data(),bad.size()),df_destroy);CHECK(!invalid);}
 DFCommand malformed{0,120,1,0,0};CHECK(!df_replay(initial.data(),initial.size(),&malformed,1,0));
 auto stepBoth=[&](){return !df_step(n,1)&&!df_step(restored.get(),1)&&!df_audit_logistics(n)&&n->accessSearchOps<=4096&&snap(n)==snap(restored.get());};
 if(interruption==1){for(auto q:{n,restored.get()})CHECK(!df_remove_stairs(q,x+2,y,mid)&&q->generalDigs.empty());CHECK(stepBoth()&&stepBoth());for(auto q:{n,restored.get()})CHECK(!df_set_stairs(q,x+2,y,mid));}
 if(interruption==2){
  for(auto q:{n,restored.get()}){for(int u=0;u<7;++u)CHECK(!df_add_water(q,x+2,y,mid));CHECK(q->generalDigs.empty());}
  for(int t=0;t<3;++t){CHECK(stepBoth()&&n->burial->buried(1)&&n->fluidVolume==7);}
  CHECK(n->accessVerticalAdmissions==1);auto wetCheckpoint=snap(n);World wetRestore(df_load(wetCheckpoint.data(),wetCheckpoint.size()),df_destroy);CHECK(wetRestore&&snap(wetRestore.get())==wetCheckpoint);
  for(auto q:{n,restored.get()}){std::vector<int> wet(q->wet.begin(),q->wet.end());for(int a:wet){auto p=q->pos(a);while(q->tiles[a].water)CHECK(!df_drain_water(q,p[0],p[1],p[2]));}CHECK(q->fluidVolume==0);}
  std::cout<<"delayed drain tick="<<n->s.tick<<std::endl;
 }
 bool horizontal=false;for(int t=0;t<65&&n->burial->buried(1);++t){CHECK(stepBoth());if(n->dwarves[1].z==mid&&n->dwarves[1].x==x+2)horizontal=true;}
 CHECK(horizontal&&!n->burial->buried(1)&&n->rescueRecovered==1&&n->items.size()==1&&n->items[0].uid==1&&n->dwarves[0].health&&n->dwarves[1].health);
 CHECK(checkpoint(n)&&replay(n,initial)&&write_extended_fixture(n,initial,interruption==1?"extended_approach_repair":interruption==2?"extended_approach_delayed_drain":down?"extended_approach_descent":"extended_approach_ascent"));
 std::cout<<"recovered tick="<<n->s.tick<<" vertical moves="<<n->accessVerticalAdmissions<<" original UID="<<n->items[0].uid<<" PASS"<<std::endl;return 0;
}
static int extended_queue(){
 DFConfig c{64,64,8,1000,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();int z=n->dwarves[0].z;CHECK(vertical_enable(n)&&!df_enable_stacked_access(n)&&!df_enable_mixed_level_access(n)&&!df_enable_extended_approach(n));
 constexpr int count=12;int xs[count],ys[count];
 for(int i=0;i<count;++i){int x=xs[i]=8+14*(i%4),y=ys[i]=10+18*(i/4),dir=i%2?1:-1,mid=z+dir,sz=z+2*dir;
  for(auto p:std::array<std::pair<int,int>,4>{{{x+3,sz},{x+3,mid},{x+2,mid},{x+2,z}}}){if(n->solid(n->index(p.first,y,p.second)))CHECK(!df_fluid_excavate(n,p.first,y,p.second));CHECK(!df_set_stairs(n,p.first,y,p.second));}
  auto& v=n->dwarves[2*i];auto& r=n->dwarves[2*i+1];v.x=x;v.y=y;v.z=z;r.x=x+3;r.y=y;r.z=sz;
 }
 for(size_t j=2*count;j<n->dwarves.size();++j){auto& d=n->dwarves[j];d.x=60;d.y=60;d.z=z;}
 auto initial=snap(n);w.reset(df_load(initial.data(),initial.size()));CHECK(w&&snap(w.get())==initial);n=w.get();CHECK(!df_journal_begin(n));
 for(int i=0;i<count;++i){for(auto xy:std::array<std::pair<int,int>,4>{{{1,0},{-1,0},{0,1},{0,-1}}})CHECK(!df_place_wall(n,xs[i]+xy.first,ys[i]+xy.second,z));CHECK(!df_supply_structural_item(n,4,xs[i],ys[i],z+1));}
 CHECK(!df_step(n,1)&&!df_audit_logistics(n)&&n->accessSearchOps<=4096);
 auto cp=snap(n);World restored(df_load(cp.data(),cp.size()),df_destroy);CHECK(restored&&snap(restored.get())==cp);
 size_t peak=n->generalDigs.size();unsigned probes=n->accessSearchOps;std::set<uint32_t> admitted;for(auto& d:n->generalDigs)admitted.insert(d.victim);CHECK(admitted.size()<count);
 for(int t=0;t<100&&n->rescueRecovered<count;++t){CHECK(!df_step(n,1)&&!df_step(restored.get(),1)&&snap(n)==snap(restored.get())&&!df_audit_logistics(n)&&n->accessSearchOps<=4096);for(auto& d:n->generalDigs)admitted.insert(d.victim);peak=std::max(peak,n->generalDigs.size());probes=std::max(probes,n->accessSearchOps);}
 std::cout<<"workers="<<n->dwarves.size()<<" recovered="<<n->rescueRecovered<<" tick="<<n->s.tick<<" peak routes="<<peak<<" peak counted probes="<<probes<<" vertical moves="<<n->accessVerticalAdmissions<<std::endl;
 CHECK(admitted.size()==count&&peak==8&&n->rescueRecovered==count&&n->accessVerticalAdmissions==2*count&&n->items.size()==count&&std::all_of(n->dwarves.begin(),n->dwarves.end(),[](const auto& d){return d.health>0;}));
 for(int i=0;i<count;++i)CHECK(n->items[i].uid==unsigned(i+1)&&!n->burial->buried(2*i+1));
 CHECK(checkpoint(n)&&replay(n,initial)&&write_extended_fixture(n,initial,"extended_approach_queue_1000"));return 0;
}
// A crowded off-level candidate pool exhausts the counted allowance before
// the only feasible worker. The durable cursor must reach that worker later.
static int extended_budget(){
 DFConfig c{48,48,8,65,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();const int x=24,y=24,z=n->dwarves[0].z,mid=z-1,sz=z-2;
 CHECK(vertical_enable(n)&&!df_enable_stacked_access(n)&&!df_enable_mixed_level_access(n)&&!df_enable_extended_approach(n));
 auto stair=[&](int a,int b,int l){if(n->solid(n->index(a,b,l))&&df_fluid_excavate(n,a,b,l))return false;return !df_set_stairs(n,a,b,l);};
 for(int i=-6;i<=-2;++i)for(int j=-2;j<=2;++j)CHECK(stair(x+i,y+j,mid));
 for(auto p:std::array<std::pair<int,int>,4>{{{x+3,sz},{x+3,mid},{x+2,mid},{x+2,z}}})CHECK(stair(p.first,y,p.second));
 n->dwarves[0].x=x;n->dwarves[0].y=y;n->dwarves[0].z=z;
 for(size_t j=1;j+1<n->dwarves.size();++j){auto& d=n->dwarves[j];d.x=x-4;d.y=y;d.z=mid;}
 auto& rescuer=n->dwarves.back();rescuer.x=x+3;rescuer.y=y;rescuer.z=sz;
 auto initial=snap(n);w.reset(df_load(initial.data(),initial.size()));CHECK(w&&snap(w.get())==initial);n=w.get();CHECK(!df_journal_begin(n));
 for(auto xy:std::array<std::pair<int,int>,4>{{{1,0},{-1,0},{0,1},{0,-1}}})CHECK(!df_place_wall(n,x+xy.first,y+xy.second,z));CHECK(!df_supply_structural_item(n,4,x,y,z+1));
 CHECK(!df_step(n,1)&&!df_audit_logistics(n)&&n->generalDigs.empty()&&n->accessFrontiers.count(1));
 auto cursor=n->accessFrontiers.at(1).durableWorker;auto peak=n->accessSearchOps;
 std::cout<<"budget first tick probes="<<peak<<" cursor="<<cursor<<std::endl;
 CHECK(cursor>1&&cursor<65&&peak>3000&&peak<=4096);
 auto cp=snap(n);World r(df_load(cp.data(),cp.size()),df_destroy);CHECK(r&&snap(r.get())==cp&&r->accessFrontiers.at(1).durableWorker==cursor);
 bool admitted=false;for(int t=0;t<80&&n->burial->buried(1);++t){CHECK(!df_step(n,1)&&!df_step(r.get(),1)&&snap(n)==snap(r.get())&&!df_audit_logistics(n)&&n->accessSearchOps<=4096);peak=std::max(peak,n->accessSearchOps);for(auto& d:n->generalDigs)admitted|=d.victim==1&&d.worker==65;}
 std::cout<<"budget peak="<<peak<<" recovered tick="<<n->s.tick<<" assigned worker65="<<admitted<<std::endl;
 CHECK(admitted&&n->rescueRecovered==1&&!n->burial->buried(1)&&n->dwarves[0].health&&n->items.size()==1&&n->items[0].uid==1&&checkpoint(n)&&replay(n,initial)&&write_extended_fixture(n,initial,"extended_approach_budget"));return 0;
}
static int extended_wake(){
 DFConfig c{96,96,8,74,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();int z=n->dwarves[0].z;CHECK(vertical_enable(n)&&!df_enable_stacked_access(n)&&!df_enable_mixed_level_access(n)&&!df_enable_extended_approach(n));
 for(int i=0;i<72;++i){n->dwarves[i].x=7+10*(i%9);n->dwarves[i].y=7+10*(i/9);}n->dwarves[72].x=9;n->dwarves[72].y=7;n->dwarves[73].x=92;n->dwarves[73].y=92;
 const uint32_t id=6;const auto v=n->dwarves[id-1];int x=v.x-4,y=v.y,az=z+1;
 for(int a=x;a<=x+2;++a)CHECK(!df_set_stairs(n,a,y,az));CHECK(!df_set_stairs(n,x+2,y,z));
 auto beforeDisaster=snap(n);w.reset(df_load(beforeDisaster.data(),beforeDisaster.size()));CHECK(w&&snap(w.get())==beforeDisaster);n=w.get();CHECK(!df_journal_begin(n));
 for(int i=0;i<72;++i){auto d=n->dwarves[i];for(auto xy:std::array<std::pair<int,int>,4>{{{1,0},{-1,0},{0,1},{0,-1}}}){CHECK(!df_place_wall(n,d.x+xy.first,d.y+xy.second,z));if(!i||xy.first==1)CHECK(!df_place_wall(n,d.x+xy.first,d.y+xy.second,z+1));}CHECK(!df_supply_structural_item(n,4,d.x,d.y,z+1));}
 for(auto xy:std::array<std::pair<int,int>,3>{{{10,7},{9,6},{9,8}}})CHECK(!df_place_wall(n,xy.first,xy.second,z));
 for(auto xy:std::array<std::pair<int,int>,4>{{{93,92},{91,92},{92,93},{92,91}}})CHECK(!df_place_wall(n,xy.first,xy.second,z));
 for(int t=0;t<40&&!n->accessCooldown.count(id);++t){CHECK(!df_step(n,1)&&!df_audit_logistics(n));if(t%5==0||n->accessCooldown.count(id)){std::cout<<"cooldown tick="<<n->s.tick<<" IDs=";for(auto& e:n->accessCooldown)std::cout<<e.first<<",";std::cout<<std::endl;}}
 CHECK(n->accessCooldown.count(id)&&checkpoint(n)&&replay(n,beforeDisaster)&&write_extended_fixture(n,beforeDisaster,"extended_approach_natural_eviction"));std::cout<<"natural eviction tick="<<n->s.tick<<" victim="<<id<<std::endl;
 // Staged checkpoint positions the worker; only ordinary hauling ticks cause arrival.
 auto& d=n->dwarves[73];n->release(73);n->drop_haul(73);n->release_build(73);n->release_nutrition(73);d.x=x;d.y=y;d.z=az;
 auto initial=snap(n);w.reset(df_load(initial.data(),initial.size()));CHECK(w&&snap(w.get())==initial);n=w.get();World r(df_load(initial.data(),initial.size()),df_destroy);CHECK(r&&snap(r.get())==initial);
 CHECK(!df_journal_begin(n));for(auto q:{n,r.get()})CHECK(!df_designate_structural_stockpile(q,x+2,y+2,z)&&!df_supply_structural_item(q,4,x+2,y+1,z));
 bool woke=false,admitted=false;for(int t=0;t<65&&n->burial->buried(id);++t){auto before=n->reactive_worker_origins();auto prior=n->accessWorkerWakeups,internal=n->accessInternalWakeups;bool cooled=n->accessCooldown.count(id);CHECK(!df_step(n,1)&&!df_step(r.get(),1)&&snap(n)==snap(r.get())&&!df_audit_logistics(n)&&n->accessSearchOps<=4096);auto after=n->reactive_worker_origins();if(cooled&&!n->accessCooldown.count(id)&&n->accessWorkerWakeups>prior&&n->accessInternalWakeups==internal&&before[73]>=0&&after[73]>=0&&before[73]!=after[73]){woke=true;std::cout<<"ordinary arrival woke victim tick="<<n->s.tick<<std::endl;}for(auto& g:n->generalDigs)admitted|=g.victim==id&&g.worker==74;}
 std::cout<<"woke="<<woke<<" admitted="<<admitted<<" buried="<<n->burial->buried(id)<<" victim health="<<n->dwarves[id-1].health<<" tick="<<n->s.tick<<std::endl;
 CHECK(woke&&admitted&&!n->burial->buried(id)&&n->dwarves[id-1].health&&n->dwarves[73].health&&checkpoint(n)&&replay(n,initial)&&write_extended_fixture(n,initial,"extended_approach_wake"));return 0;
}
int main(int argc,char** argv){std::string mode=argc>1?argv[1]:"up";return mode=="queue"?extended_queue():mode=="budget"?extended_budget():mode=="wake"?extended_wake():extended_route(mode=="down",mode=="repair"?1:mode=="drain"?2:0);}
