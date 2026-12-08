#define FE_MANAGED_ACCESS_NO_MAIN
#include "structural_managed_access.cpp"
#undef FE_MANAGED_ACCESS_NO_MAIN
static int adaptive_stress(bool maximum){
 DFConfig c{96,96,8,maximum?1000:73,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();int z=n->dwarves[0].z;
 for(int i=0;i<72;++i){n->dwarves[i].x=7+10*(i%9);n->dwarves[i].y=7+10*(i/9);}n->dwarves[72].x=9;n->dwarves[72].y=7;
 for(size_t i=73;i<n->dwarves.size();++i){n->dwarves[i].x=92;n->dwarves[i].y=92;}
 auto initial=snap(n);CHECK(df_enable_adaptive_access(n)==-2&&!df_journal_begin(n)&&managed_enable(n)&&!df_enable_cooled_access(n)&&!df_enable_adaptive_access(n)&&!df_enable_adaptive_access(n));
 for(int i=0;i<72;++i){auto d=n->dwarves[i];for(auto xy:std::array<std::pair<int,int>,4>{{{1,0},{-1,0},{0,1},{0,-1}}}){CHECK(!df_place_wall(n,d.x+xy.first,d.y+xy.second,z));if(!i||xy.first==1)CHECK(!df_place_wall(n,d.x+xy.first,d.y+xy.second,z+1));}CHECK(!df_supply_structural_item(n,4,d.x,d.y,z+1));}
 for(auto xy:std::array<std::pair<int,int>,3>{{{10,7},{9,6},{9,8}}})CHECK(!df_place_wall(n,xy.first,xy.second,z));
 if(maximum)for(auto xy:std::array<std::pair<int,int>,4>{{{93,92},{91,92},{92,93},{92,91}}})CHECK(!df_place_wall(n,xy.first,xy.second,z));
 size_t peak=0;for(int t=0;t<40&&n->accessCooldown.empty();++t){CHECK(!df_step(n,1)&&!df_audit_logistics(n)&&n->accessSearchOps<=4096&&n->accessFrontiers.size()<=64);peak=std::max(peak,n->accessFrontiers.size());}
 CHECK(peak==64&&!n->accessCooldown.empty());auto cp=snap(n);CHECK(word(cp,4)==88&&word(cp,12+4)==87);World restored(df_load(cp.data(),cp.size()),df_destroy);CHECK(restored&&snap(restored.get())==cp&&restored->adaptiveAccess);
 for(auto badWord:std::array<std::pair<size_t,uint32_t>,2>{{{8,word(cp,8)-1},{16,86}}}){auto bad=cp;overwrite(bad,badWord.first,badWord.second);World invalid(df_load(bad.data(),bad.size()),df_destroy);CHECK(!invalid);}
 DFCommand malformed{n->s.tick,114,1,0,0};CHECK(!df_replay(cp.data(),cp.size(),&malformed,1,n->s.tick));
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
 CHECK(admitted&&!n->burial->buried(1)&&n->dwarves[0].health&&n->items[0].uid==1&&checkpoint(n)&&replay(n,initial)&&write_extended_fixture(n,initial,maximum?"adaptive_access_1000":"adaptive_access_stress"));return 0;
}
int main(int argc,char**){return adaptive_stress(argc>1);}
