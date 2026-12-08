#define FE_MANAGED_ACCESS_NO_MAIN
#include "structural_managed_access.cpp"
#undef FE_MANAGED_ACCESS_NO_MAIN
static int cooled_stress(bool maximum){
 DFConfig c{96,96,8,maximum?1000:73,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();int z=n->dwarves[0].z;
 for(int i=0;i<72;++i){n->dwarves[i].x=7+10*(i%9);n->dwarves[i].y=7+10*(i/9);}n->dwarves[72].x=9;n->dwarves[72].y=7;
 // Additional workers start in a remote sealed area, away from all candidate sites.
 for(size_t i=73;i<n->dwarves.size();++i){n->dwarves[i].x=92;n->dwarves[i].y=92;}
 auto initial=snap(n);CHECK(df_enable_cooled_access(n)==-2&&!df_journal_begin(n)&&managed_enable(n));
 for(int i=0;i<72;++i){auto d=n->dwarves[i];for(auto xy:std::array<std::pair<int,int>,4>{{{1,0},{-1,0},{0,1},{0,-1}}}){CHECK(!df_place_wall(n,d.x+xy.first,d.y+xy.second,z));if(!i)CHECK(!df_place_wall(n,d.x+xy.first,d.y+xy.second,z+1));}CHECK(!df_supply_structural_item(n,4,d.x,d.y,z+1));}
 for(auto xy:std::array<std::pair<int,int>,3>{{{10,7},{9,6},{9,8}}})CHECK(!df_place_wall(n,xy.first,xy.second,z));
 if(maximum)for(auto xy:std::array<std::pair<int,int>,4>{{{93,92},{91,92},{92,93},{92,91}}})CHECK(!df_place_wall(n,xy.first,xy.second,z));
 auto base=snap(n);World legacy(df_load(base.data(),base.size()),df_destroy);CHECK(legacy&&!df_enable_cooled_access(n)&&!df_enable_cooled_access(n));
 size_t peak=0,peakCooling=0;bool restoredOnce=false,priorityChecked=false;uint64_t oldEvictions=0;World restored(nullptr,df_destroy);
 for(int t=0;t<25;++t){CHECK(!df_step(n,1)&&!df_step(legacy.get(),1)&&!df_audit_logistics(n)&&n->accessSearchOps<=4096&&n->accessFrontiers.size()<=64);peak=std::max(peak,n->accessFrontiers.size());peakCooling=std::max(peakCooling,n->accessCooldown.size());
  if(!priorityChecked&&n->accessFrontiers.size()==64){
   std::vector<uint32_t> exhausted;for(auto& e:n->accessFrontiers)if(e.second.pending.empty())exhausted.push_back(e.first);
   if(exhausted.size()>=2){auto cp=snap(n);World probe(df_load(cp.data(),cp.size()),df_destroy);CHECK(probe);
    uint32_t incoming=0;for(uint32_t id=1;id<=72;++id)if(!probe->accessFrontiers.count(id)&&!probe->access_cooling(id)){incoming=id;break;}
    if(incoming){ // Deliberately vary health in a controlled, disposable clone to check priority.
     auto expected=exhausted.front();probe->dwarves[expected-1].health=1000;
     for(auto id:exhausted)if(id!=expected)probe->dwarves[id-1].health=500;
     auto cursor=probe->accessFrontiers.at(expected).durableWorker;
     CHECK(probe->make_access_room(incoming)&&!probe->accessFrontiers.count(expected)&&probe->accessCooldown.at(expected)==probe->s.tick&&probe->access_cooling(expected));
     if(cursor)CHECK(probe->evictedAccess.at(expected).second==cursor);
     for(auto id:exhausted)if(id!=expected)CHECK(probe->accessFrontiers.count(id));
     CHECK(!df_audit_logistics(probe.get()));priorityChecked=true;
     std::cout<<"priority eviction="<<expected<<" exhausted candidates="<<exhausted.size()<<" preserved cursor="<<cursor<<std::endl;
    }
   }
  }
  if(restored){CHECK(!df_step(restored.get(),1)&&snap(n)==snap(restored.get()));}
  if(!restoredOnce&&!n->accessCooldown.empty()){
   auto cp=snap(n);CHECK(word(cp,4)==87&&word(cp,12)>0);restored.reset(df_load(cp.data(),cp.size()));CHECK(restored&&snap(restored.get())==cp&&restored->accessCooldown==n->accessCooldown);restoredOnce=true;
   for(auto badWord:std::array<std::pair<size_t,uint32_t>,4>{{{12,1001},{16,0},{20,0},{20,n->s.tick+1}}}){auto bad=cp;overwrite(bad,badWord.first,badWord.second);World invalid(df_load(bad.data(),bad.size()),df_destroy);CHECK(!invalid);}
   DFCommand malformed{n->s.tick,113,1,0,0};CHECK(!df_replay(cp.data(),cp.size(),&malformed,1,n->s.tick));
  }
 }
 oldEvictions=legacy->accessEvictions;std::cout<<"workers="<<c.dwarves<<" peak="<<peak<<" peak cooling="<<peakCooling<<" legacy evictions="<<oldEvictions<<" cooled evictions="<<n->accessEvictions<<" cooldown deferrals="<<n->accessCooldownDeferrals<<std::endl;
 CHECK(peak==64&&restoredOnce&&priorityChecked&&peakCooling&&n->accessCooldownDeferrals&&n->accessEvictions<oldEvictions);
 if(!n->accessCooldown.empty()){auto bad=snap(n);CHECK(word(bad,4)==87);overwrite(bad,20,n->s.tick-DFWorld::accessCooldownTicks);World invalid(df_load(bad.data(),bad.size()),df_destroy);CHECK(!invalid);}
 CHECK(!df_fluid_excavate(n,8,7,z+1)&&!df_fluid_excavate(restored.get(),8,7,z+1)&&!df_fluid_excavate(legacy.get(),8,7,z+1));
 bool admitted=false;uint32_t legacyRecovery=0;for(int t=0;t<80&&n->burial->buried(1);++t){CHECK(!df_step(n,1)&&!df_step(restored.get(),1)&&!df_step(legacy.get(),1)&&snap(n)==snap(restored.get())&&!df_audit_logistics(n)&&n->accessFrontiers.size()<=64&&n->accessSearchOps<=4096);for(auto& d:n->generalDigs)admitted|=d.victim==1&&d.worker==73;if(!legacy->burial->buried(1)&&!legacyRecovery)legacyRecovery=legacy->s.tick;}
 for(int t=0;t<80&&!legacyRecovery&&legacy->dwarves[0].health;++t){CHECK(!df_step(legacy.get(),1));if(!legacy->burial->buried(1))legacyRecovery=legacy->s.tick;}
 size_t alive=std::count_if(n->dwarves.begin(),n->dwarves.end(),[](const auto& d){return d.health>0;});
 std::cout<<"living workers="<<alive<<" recovery tick="<<n->s.tick<<" legacy recovery="<<legacyRecovery<<" admitted="<<admitted<<" total evictions="<<n->accessEvictions<<std::endl;
 CHECK(admitted&&!n->burial->buried(1)&&n->dwarves[0].health&&!n->accessCooldown.count(1)&&checkpoint(n)&&replay(n,initial)&&write_extended_fixture(n,initial,maximum?"cooled_access_1000":"cooled_access_stress"));return 0;
}
int main(int argc,char**){return cooled_stress(argc>1);}
