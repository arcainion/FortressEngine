#include <string>
#define FE_MANAGED_ACCESS_NO_MAIN
#include "structural_managed_access.cpp"
#undef FE_MANAGED_ACCESS_NO_MAIN
static int precise_stress(bool arrival){
 DFConfig c{96,96,8,arrival?74:73,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();int z=n->dwarves[0].z;
 for(int i=0;i<72;++i){n->dwarves[i].x=7+10*(i%9);n->dwarves[i].y=7+10*(i/9);}n->dwarves[72].x=9;n->dwarves[72].y=7;if(arrival){n->dwarves[73].x=92;n->dwarves[73].y=92;}
 auto initial=snap(n);CHECK(!df_journal_begin(n)&&df_enable_reactive_access(n)==-2&&managed_enable(n)&&!df_enable_cooled_access(n)&&!df_enable_adaptive_access(n)&&!df_enable_reactive_access(n)&&df_enable_precise_access(n)==0&&!df_enable_precise_access(n));
 for(int i=0;i<72;++i){auto d=n->dwarves[i];for(auto xy:std::array<std::pair<int,int>,4>{{{1,0},{-1,0},{0,1},{0,-1}}}){CHECK(!df_place_wall(n,d.x+xy.first,d.y+xy.second,z));if(!i||xy.first==1)CHECK(!df_place_wall(n,d.x+xy.first,d.y+xy.second,z+1));}CHECK(!df_supply_structural_item(n,4,d.x,d.y,z+1));}
 for(auto xy:std::array<std::pair<int,int>,3>{{{10,7},{9,6},{9,8}}})CHECK(!df_place_wall(n,xy.first,xy.second,z));
 if(arrival)for(auto xy:std::array<std::pair<int,int>,4>{{{93,92},{91,92},{92,93},{92,91}}})CHECK(!df_place_wall(n,xy.first,xy.second,z));
 for(int t=0;t<40&&n->accessCooldown.empty();++t)CHECK(!df_step(n,1)&&!df_audit_logistics(n)&&n->accessSearchOps<=4096&&n->accessFrontiers.size()<=64);
 CHECK(n->accessFrontiers.size()==64&&!n->accessCooldown.empty());auto cp=snap(n);CHECK(word(cp,4)==90&&word(cp,16)==89);
 for(auto badWord:std::array<std::pair<size_t,uint32_t>,2>{{{8,word(cp,8)-1},{16,88}}}){auto bad=cp;overwrite(bad,badWord.first,badWord.second);World invalid(df_load(bad.data(),bad.size()),df_destroy);CHECK(!invalid);}
 DFCommand malformed{n->s.tick,116,1,0,0};CHECK(!df_replay(cp.data(),cp.size(),&malformed,1,n->s.tick));
 if(!arrival){
  auto id=n->accessCooldown.begin()->first;auto d=n->dwarves[id-1];auto old=n->accessCooldown;
  // Internal water movement in a distant chunk is not a local wake event.
  {World far(df_load(cp.data(),cp.size()),df_destroy);CHECK(far);CHECK(!df_add_water(far.get(),93,93,z+2)&&far->accessCooldown==old);
   CHECK(!df_step(far.get(),1)&&!df_audit_logistics(far.get())&&far->tiles[far->index(93,93,z+1)].water==1&&far->accessCooldown.count(id)&&far->accessInternalWakeups==0);
   std::cout<<"distant internal flow: target cooldown preserved, wakeups=0"<<std::endl;
  }
  // Same chunk as the victim but outside its conservative horizontal footprint.
  {World exact(df_load(cp.data(),cp.size()),df_destroy);World coarse(df_load(cp.data()+12,cp.size()-16),df_destroy);CHECK(exact&&coarse);
   int x=d.x/16*16,y=d.y/16*16;CHECK(std::abs(x-d.x)+std::abs(y-d.y)>10);
   CHECK(!df_journal_begin(exact.get()));
   for(auto q:{exact.get(),coarse.get()})CHECK(!df_add_water(q,x,y,z+2)&&q->accessCooldown==old);
   CHECK(!df_step(exact.get(),1)&&!df_step(coarse.get(),1)&&!df_audit_logistics(exact.get())&&!df_audit_logistics(coarse.get()));
   CHECK(exact->tiles[exact->index(x,y,z+1)].water==1&&exact->accessCooldown.count(id)&&!coarse->accessCooldown.count(id)&&exact->accessWakeTileChecks>0&&!exact->accessWakeFallbacks);
   std::cout<<"same-chunk remote flow: victim="<<id<<" xy="<<x<<","<<y<<" precise retained; coarse cleared; checks="<<exact->accessWakeTileChecks<<std::endl;
   CHECK(checkpoint(exact.get())&&replay(exact.get(),cp)&&write_extended_fixture(exact.get(),cp,"precise_remote_same_chunk"));
  }
  // Isolated event-buffer capacity test on a disposable clone. Revision events
  // are deliberately injected to exercise the overflow path, not physical flow.
  {World probe(df_load(cp.data(),cp.size()),df_destroy);CHECK(probe);auto q=probe.get();auto before=q->tiles.mutationRevision;q->tiles.begin_wake_tracking();
   int far=q->index(93,93,z+1);for(size_t i=0;i<DFWorld::ChunkGrid::wakeLimit;++i)q->tiles.changed(far);
   CHECK(q->tiles.wakeTiles.size()==DFWorld::ChunkGrid::wakeLimit&&!q->tiles.wakeOverflow);
   q->tiles.changed(q->index(d.x,d.y,z+1));CHECK(q->tiles.wakeOverflow);q->reactive_terrain_boundary(before);
   CHECK(q->accessWakeFallbacks==1&&!q->accessCooldown.count(id)&&q->tiles.wakeTiles.empty()&&!q->tiles.wakeOverflow);q->tiles.end_wake_tracking();CHECK(!df_audit_logistics(q));
   std::cout<<"overflow: 4096 recorded events, subsequent local event conservatively wakes target PASS"<<std::endl;
  }
  // Add water above the public wake footprint, then let actual flow reach it.
  CHECK(z+2<c.levels&&!df_add_water(n,d.x,d.y,z+2)&&n->accessCooldown==old);
  auto active=snap(n);World r(df_load(active.data(),active.size()),df_destroy);CHECK(r&&snap(r.get())==active);
  World legacy(df_load(active.data()+12,active.size()-16),df_destroy);CHECK(legacy&&!legacy->preciseAccess&&legacy->reactiveAccess);
  CHECK(!df_step(n,1)&&!df_step(r.get(),1)&&!df_step(legacy.get(),1)&&snap(n)==snap(r.get())&&!df_audit_logistics(n));
  CHECK(n->tiles[n->index(d.x,d.y,z+1)].water==1&&n->fluidVolume==1&&n->accessInternalWakeups>0&&!n->accessCooldown.count(id)&&!legacy->accessCooldown.count(id));
  std::cout<<"hydraulic wake tick="<<n->s.tick<<" victim="<<id<<" internal wakeups="<<n->accessInternalWakeups<<" both modes wake local target"<<std::endl;
  CHECK(checkpoint(n)&&replay(n,initial)&&write_extended_fixture(n,initial,"precise_internal_flow"));return 0;
 }
 // Controlled checkpoint places an idle worker at the perimeter. An actual
 // stockpile order and supply are issued; only normal ticks move the worker.
 const uint32_t id=30;CHECK(n->accessCooldown.count(id));const auto v=n->dwarves[id-1];
 const int dx=-5,dy=5,ax=v.x+dx+1,ay=v.y+dy;
 int a=n->index(v.x+dx,v.y+dy,z),inward=n->index(ax,ay,z);CHECK(n->general_open_safe(a)&&n->general_open_safe(inward)&&n->connected(a,inward));
 World trial(df_load(cp.data(),cp.size()),df_destroy);CHECK(trial);auto q=trial.get();auto& d=q->dwarves[73];q->release(73);q->drop_haul(73);q->release_build(73);d.x=v.x+dx;d.y=v.y+dy;d.z=z;
 CHECK(!df_audit_logistics(q));auto start=snap(q);World r(df_load(start.data(),start.size()),df_destroy);CHECK(r&&snap(r.get())==start);
 World legacy(df_load(start.data()+24,start.size()-32),df_destroy);CHECK(legacy&&!legacy->reactiveAccess);
 CHECK(!df_journal_begin(q));
 for(auto world:{q,r.get(),legacy.get()})CHECK(!df_designate_structural_stockpile(world,v.x+dx,v.y+dy,z)&&!df_supply_structural_item(world,4,ax,ay,z));
 bool found=false;
 for(int t=0;t<8&&q->accessCooldown.count(id);++t){auto prior=q->accessWorkerWakeups;auto before=q->reactive_worker_origins();CHECK(!df_step(q,1)&&!df_step(r.get(),1)&&!df_step(legacy.get(),1)&&snap(q)==snap(r.get())&&!df_audit_logistics(q));
  if(q->accessWorkerWakeups>prior&&!q->accessCooldown.count(id)&&legacy->accessCooldown.count(id)){
   auto after=q->reactive_worker_origins();CHECK(before[73]!=after[73]&&before[73]>=0&&after[73]>=0);auto p=q->pos(after[73]),prev=q->pos(before[73]);CHECK(std::abs(p[0]-v.x)+std::abs(p[1]-v.y)<=9&&p[2]==z&&std::abs(prev[0]-v.x)+std::abs(prev[1]-v.y)>9&&q->accessInternalWakeups==0);
   std::cout<<"worker arrival wake tick="<<q->s.tick<<" victim="<<id<<" origin="<<prev[0]<<","<<prev[1]<<" arrived="<<p[0]<<","<<p[1]<<" wakeups="<<q->accessWorkerWakeups<<" hauling="<<q->hauling[73]<<std::endl;found=true;break;
  }
 }
 CHECK(found&&checkpoint(q)&&replay(q,start)&&write_extended_fixture(q,start,"precise_worker_arrival"));return 0;
}
static int precise_population(bool maximum){
 DFConfig c{96,96,8,maximum?1000:73,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();int z=n->dwarves[0].z;
 for(int i=0;i<72;++i){n->dwarves[i].x=7+10*(i%9);n->dwarves[i].y=7+10*(i/9);}n->dwarves[72].x=9;n->dwarves[72].y=7;
 for(size_t i=73;i<n->dwarves.size();++i){n->dwarves[i].x=92;n->dwarves[i].y=92;}
 auto initial=snap(n);CHECK(df_enable_adaptive_access(n)==-2&&!df_journal_begin(n)&&managed_enable(n)&&!df_enable_cooled_access(n)&&!df_enable_adaptive_access(n)&&!df_enable_reactive_access(n)&&!df_enable_precise_access(n));
 for(int i=0;i<72;++i){auto d=n->dwarves[i];for(auto xy:std::array<std::pair<int,int>,4>{{{1,0},{-1,0},{0,1},{0,-1}}}){CHECK(!df_place_wall(n,d.x+xy.first,d.y+xy.second,z));if(!i||xy.first==1)CHECK(!df_place_wall(n,d.x+xy.first,d.y+xy.second,z+1));}CHECK(!df_supply_structural_item(n,4,d.x,d.y,z+1));}
 for(auto xy:std::array<std::pair<int,int>,3>{{{10,7},{9,6},{9,8}}})CHECK(!df_place_wall(n,xy.first,xy.second,z));
 if(maximum)for(auto xy:std::array<std::pair<int,int>,4>{{{93,92},{91,92},{92,93},{92,91}}})CHECK(!df_place_wall(n,xy.first,xy.second,z));
 size_t peak=0;for(int t=0;t<40&&n->accessCooldown.empty();++t){CHECK(!df_step(n,1)&&!df_audit_logistics(n)&&n->accessSearchOps<=4096&&n->accessFrontiers.size()<=64);peak=std::max(peak,n->accessFrontiers.size());}
 CHECK(peak==64&&!n->accessCooldown.empty());auto cp=snap(n);CHECK(word(cp,4)==90&&word(cp,12+4)==89);World restored(df_load(cp.data(),cp.size()),df_destroy);CHECK(restored&&snap(restored.get())==cp&&restored->adaptiveAccess);
 for(auto badWord:std::array<std::pair<size_t,uint32_t>,2>{{{8,word(cp,8)-1},{16,88}}}){auto bad=cp;overwrite(bad,badWord.first,badWord.second);World invalid(df_load(bad.data(),bad.size()),df_destroy);CHECK(!invalid);}
 DFCommand malformed{n->s.tick,116,1,0,0};CHECK(!df_replay(cp.data(),cp.size(),&malformed,1,n->s.tick));
 // Independent priority decision on a disposable clone with controlled health.
 {World probe(df_load(cp.data(),cp.size()),df_destroy);CHECK(probe);std::vector<uint32_t> exhausted;uint32_t incoming=0;
  for(auto& e:probe->accessFrontiers)if(e.second.pending.empty())exhausted.push_back(e.first);
  for(uint32_t i=1;i<=72;++i)if(!probe->accessFrontiers.count(i)){incoming=i;break;}
  CHECK(incoming&&!exhausted.empty());for(auto id:exhausted)probe->dwarves[id-1].health=451;
  probe->dwarves[incoming-1].health=501;auto blocked=snap(probe.get());CHECK(!probe->make_access_room(incoming)&&probe->accessPriorityDeferrals==1&&snap(probe.get())==blocked);
  probe->dwarves[incoming-1].health=500;CHECK(probe->make_access_room(incoming)&&!probe->accessFrontiers.count(exhausted.back()));
  CHECK(!df_audit_logistics(probe.get()));std::cout<<"priority: incoming 11 ticks protected resident 10 ticks; equal deadline admitted, exhausted="<<exhausted.size()<<std::endl;
 }
 auto old=n->accessCooldown;auto id=old.begin()->first;auto d=n->dwarves[id-1];
 // No-op and distant edits must not disturb an existing cooldown.
 int far=-1;for(int y=90;y<95&&far<0;++y)for(int x=90;x<95;++x){int a=n->index(x,y,z);if(n->pass(a)&&!n->tiles[a].stairs&&!n->tiles[a].water&&std::none_of(n->dwarves.begin(),n->dwarves.end(),[&](const auto& v){return n->index(v.x,v.y,v.z)==a;})){far=a;break;}}CHECK(far>=0);auto fp=n->pos(far);
 for(auto q:{n,restored.get()}){CHECK(!df_remove_stairs(q,d.x+2,d.y,z));CHECK(!df_place_wall(q,fp[0],fp[1],fp[2]));CHECK(q->accessCooldown==old);}
 int rx=d.x+1,ry=d.y;auto expected=old;for(auto it=expected.begin();it!=expected.end();){const auto& v=n->dwarves[it->first-1];if(std::abs(rx-v.x)+std::abs(ry-v.y)<=DFWorld::generalSteps+2)it=expected.erase(it);else ++it;}
 // The actual local wall removal must end the cooldown before the call returns.
 for(auto q:{n,restored.get()}){CHECK(!df_fluid_excavate(q,rx,ry,z+1));CHECK(q->accessCooldown==expected&&!q->access_cooling(id)&&!df_audit_logistics(q));}
 CHECK(snap(n)==snap(restored.get()));auto repaired=snap(n);restored.reset(df_load(repaired.data(),repaired.size()));CHECK(restored&&snap(restored.get())==repaired);
 std::cout<<"workers="<<c.dwarves<<" wake tick="<<n->s.tick<<" victim="<<id<<" woken="<<old.size()-expected.size()<<" retained="<<expected.size()<<" peak="<<peak<<std::endl;
 // Allow the original saturated workload to reach the established repair tick.
 while(n->s.tick<25){CHECK(!df_step(n,1)&&!df_step(restored.get(),1)&&snap(n)==snap(restored.get())&&!df_audit_logistics(n));}
 // Repair the reachable victim's approach, then use actual scheduler execution.
 for(auto q:{n,restored.get()})CHECK(!df_fluid_excavate(q,8,7,z+1));
 bool admitted=false;for(int t=0;t<100&&n->burial->buried(1);++t){CHECK(!df_step(n,1)&&!df_step(restored.get(),1)&&snap(n)==snap(restored.get())&&!df_audit_logistics(n)&&n->accessSearchOps<=4096&&n->accessFrontiers.size()<=64);for(auto& g:n->generalDigs)admitted|=g.victim==1&&g.worker==73;}
 auto alive=std::count_if(n->dwarves.begin(),n->dwarves.end(),[](const auto& v){return v.health>0;});std::cout<<"recovery tick="<<n->s.tick<<" living="<<alive<<" wakes="<<n->accessRepairWakeups<<" priority deferrals="<<n->accessPriorityDeferrals<<" evictions="<<n->accessEvictions<<" admitted="<<admitted<<std::endl;
 CHECK(alive==c.dwarves&&admitted&&!n->burial->buried(1)&&n->dwarves[0].health&&n->items[0].uid==1&&checkpoint(n)&&replay(n,initial)&&write_extended_fixture(n,initial,maximum?"precise_access_1000":"precise_access_stress"));return 0;
}

int main(int argc,char** argv){return argc>1&&std::string(argv[1])=="maximum"?precise_population(true):precise_stress(argc>1);}
