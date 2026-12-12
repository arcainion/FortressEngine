#define FE_STAGE535_NO_MAIN
#include "../stage535/qualification.cpp"
static int synchronized_floors(){
 DFConfig cfg{8,8,8,5,42};World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();
 auto origin=snap(n);CHECK(!origin.empty()&&!df_journal_begin(n)&&modes(n));
 int z=n->dwarves[0].z;
 CHECK(!df_designate_structural_wall(n,5,5,z,4)&&!df_supply_structural_item(n,4,0,0,z)&&wait_built(n,5,5,z,7,1));
 CHECK(!df_designate_structural_wall(n,1,1,z,4)&&!df_supply_structural_item(n,4,0,0,z)&&wait_built(n,1,1,z,7,2));
 const int xs[2]={3,3},ys[2]={2,4};int top[2]{},bottom[2]{};
 for(int k=0;k<2;++k){
  int x=xs[k],y=ys[k];top[k]=n->index(x,y,z);bottom[k]=n->index(x,y,z-1);
  CHECK(!df_fluid_excavate(n,x,y+1,z-1)&&!df_set_stairs(n,x,y+1,z)&&!df_set_stairs(n,x,y+1,z-1));
  CHECK(!df_designate_structural_infrastructure(n,x,y,z,1,1)&&!df_supply_structural_item(n,4,0,1,z)&&wait_built(n,x,y,z,11,3+k));
  CHECK(!df_set_reconstruction_enabled(n,x,y,z,0));
 }
 // Branch only through public checkpoint/load and public hauling commands.
 // The first successful simultaneous observed occupancy is selected; no
 // post-collapse failures may be discarded or hidden by searching again.
 CHECK(!df_designate_structural_stockpile(n,0,3,z)&&!df_designate_structural_stockpile(n,6,3,z));
 auto prepared=snap(n);const auto preparedTick=n->s.tick;CHECK(!prepared.empty());
 // The journal prefix before the branch is carried into the selected run.
 int prefixCount=df_journal_count(n);std::vector<DFCommand> prefix(prefixCount);
 CHECK(df_journal_copy(n,prefix.data(),prefixCount)==prefixCount);
 std::array<std::set<uint32_t>,2> occupants;
 std::set<int> cargoIds;bool ready=false;unsigned attempts=0;int chosenDelay=-1,chosenOrder=-1,chosenCount=-1;
 // Starting from a real constructed state, use different release timings and
 // small numbers of physical items to synchronize worker arrivals.
 for(int count:{1,2,4}){
  for(int delay=0;delay<=30&&!ready;++delay)for(int order=0;order<2&&!ready;++order){
   ++attempts;World trial(df_load(prepared.data(),uint32_t(prepared.size())),df_destroy);CHECK(trial&&snap(trial.get())==prepared);
   auto q=trial.get();CHECK(!df_journal_begin(q));std::set<int> trialCargo;
   auto supply=[&](int k){for(int i=0;i<count;++i){if(df_supply_structural_item(q,7,xs[k],ys[k],z))return false;trialCargo.insert(q->public_id(int(q->items.size()-1)));}return true;};
   CHECK(supply(order));
   for(int t=0;t<150;++t){
    if(t==delay)CHECK(supply(1-order));
    CHECK(!df_step(q,1)&&!df_audit_logistics(q));
    for(auto& ids:occupants)ids.clear();
    for(const auto& d:q->dwarves)if(d.health)for(int k=0;k<2;++k)if(q->index(d.x,d.y,d.z)==top[k])occupants[k].insert(uint32_t(d.id));
    bool actual[2]{false,false};
    for(const auto& v:q->items)if(v.type==7&&v.state==2&&trialCargo.count(v.uid))for(int k=0;k<2;++k)if(v.tile==top[k]&&occupants[k].count(uint32_t(v.worker)))actual[k]=true;
    if(occupants[0].size()==1&&occupants[1].size()==1&&actual[0]&&actual[1]){
     // Retain complete original journal prefix separately; selected trial
     // begins at prepared checkpoint for deterministic suffix qualification.
     w=std::move(trial);n=w.get();cargoIds=std::move(trialCargo);ready=true;chosenDelay=delay;chosenOrder=order;chosenCount=count;break;
    }
   }
  }
  if(ready)break;
 }
 std::cout<<"FLOOR_SYNC ready="<<ready<<" attempts="<<attempts<<" delay="<<chosenDelay<<" order="<<chosenOrder<<" per_site="<<chosenCount<<" tick="<<n->s.tick<<"\n";
 CHECK(ready);
 // Prove the retained build prefix, and then replay the complete selected suffix.
 World prefixReplay(df_replay(origin.data(),uint32_t(origin.size()),prefix.data(),prefixCount,preparedTick),df_destroy);
 CHECK(prefixReplay&&snap(prefixReplay.get())==prepared);prefixReplay.reset();
 const size_t setupCargo=cargoIds.size();
 for(int k=0;k<2;++k)CHECK(!df_fluid_excavate(n,xs[k],ys[k],z-1)&&n->destroyedSurfaces.count(top[k]));
 std::set<uint32_t> victims;for(const auto& ids:occupants)victims.insert(ids.begin(),ids.end());
 CHECK(victims.size()>=2);
 // Both distinct physical burial cells must have simultaneous rescue jobs.
 bool overlap=false;size_t peakBuried=0,peakJobs=0;
 for(int t=0;t<100;++t){
  CHECK(!df_step(n,1)&&!df_audit_logistics(n));
  peakBuried=std::max(peakBuried,n->burial->size());peakJobs=std::max(peakJobs,n->rescueJobs.jobs().size());
  bool both=true;for(int k=0;k<2;++k)both&=n->rescueJobs.jobs().count(uint32_t(bottom[k]))!=0;
  if(both){overlap=true;break;}
 }
 std::cout<<"DUAL_BURIAL peak_buried="<<peakBuried<<" peak_jobs="<<peakJobs<<" overlap="<<overlap<<"\n";
 CHECK(overlap&&peakBuried>=2&&peakJobs>=2);
 for(int k=0;k<2;++k)for(auto id:occupants[k])CHECK(n->burial->buried(id));
 CHECK(reserve_recovery_storage(n,z,20));
 for(auto xy:std::array<std::pair<int,int>,2>{{{5,5},{1,1}}})for(int i=0;i<(xy.first==5?7:5);++i){
  CHECK(!df_supply_structural_item(n,7,xy.first,xy.second,z+1));
  cargoIds.insert(n->public_id(int(n->items.size()-1)));
 }
 CHECK(cargoIds.size()==setupCargo+12);
 int a=n->index(5,5,z),b=n->index(1,1,z),tile=-1,uid=0;uint64_t excess=0;
 CHECK(get(n,tile,uid,excess)&&tile==a&&uid==1&&!df_set_automatic_overload(n,1));
 auto active=snap(n);const int j=df_journal_count(n);CHECK(!automatic_overload_boundary(n)&&snap(n)==active&&checkpoint(n)&&replay_equal(n,prepared));
 World restored(df_load(active.data(),uint32_t(active.size())),df_destroy);CHECK(restored&&snap(restored.get())==active);
 auto live=[&](int x,int y,int id,int status){int r=0,u=0;return df_get_construction_provenance(n,x,y,z,&r,&u)==status&&r==7&&u==id;};
 int first=-1,second=-1,allRecovered=-1;unsigned deferred=0;bool concurrent=false;size_t peakCarriers=0;
 for(int t=0;t<800;++t){
  bool wasActive=rescue_active(n);
  CHECK(!df_step(n,1)&&!df_step(restored.get(),1)&&!df_audit_logistics(n)&&snap(n)==snap(restored.get())&&df_journal_count(n)==j);
  if(wasActive&&first<0){++deferred;CHECK(n->solid(a)&&n->solid(b));}
  bool recovered=true;for(auto id:victims)recovered&=!n->burial->buried(id)&&n->dwarves[id-1].health>0;
  if(allRecovered<0&&recovered)allRecovered=n->s.tick;
  if(first<0&&!n->solid(a)){CHECK(allRecovered>0&&!wasActive&&n->solid(b)&&live(5,5,1,4));first=n->s.tick;}
  if(second<0&&!n->solid(b)){CHECK(first>0&&!wasActive&&live(1,1,2,4));second=n->s.tick;CHECK(checkpoint(n)&&replay_equal(n,prepared));}
  concurrent|=live(5,5,1,4)&&live(1,1,2,4);
  size_t carried=0;for(size_t i=0;i<n->items.size();++i)if(n->items[i].state==2&&(n->public_id(int(i))==1||n->public_id(int(i))==2))++carried;
  peakCarriers=std::max(peakCarriers,carried);
  if(t%25==0)std::cout<<"DUAL_PROGRESS tick="<<n->s.tick<<" rescued="<<allRecovered<<" roots="<<first<<","<<second<<" carried="<<carried<<"\n";
  if(second>0&&live(5,5,1,2)&&live(1,1,2,2))break;
 }
 CHECK(deferred>0&&allRecovered>0&&first>allRecovered&&second>first&&concurrent&&peakCarriers==2&&live(5,5,1,2)&&live(1,1,2,2));
 for(int t=0;t<20;++t){CHECK(!df_step(n,1)&&!df_step(restored.get(),1)&&!df_audit_logistics(n)&&snap(n)==snap(restored.get())&&live(5,5,1,2)&&live(1,1,2,2));}
 CHECK(get(n,tile,uid,excess)&&tile==-1&&!uid&&!excess);
 for(auto id:victims)CHECK(!n->burial->buried(id)&&n->dwarves[id-1].health>0);
 CHECK(!rescue_active(n)&&n->rescueRecovered>=victims.size());
 std::vector<DFItem> cargo(df_copy_items(n,nullptr,0));CHECK(df_copy_items(n,cargo.data(),int(cargo.size()))==int(cargo.size()));
 std::set<int> actual,fallen;
 for(auto item:cargo){if(item.type==7)CHECK(actual.insert(item.id).second);if(item.type==4)CHECK(fallen.insert(item.id).second);}
 CHECK(fallen==std::set<int>({3,4}));
 CHECK(actual==cargoIds&&df_journal_count(n)==j&&checkpoint(n)&&replay_equal(n,prepared)&&paged_exact(n));
 std::cout<<"INSTALLED_DUAL_RECOVERY victims="<<victims.size()<<" peak_jobs="<<peakJobs<<" deferred="<<deferred<<" recovered_tick="<<allRecovered<<" roots="<<first<<","<<second<<" peak_carriers="<<peakCarriers<<" floor_kits=PASS cargo=PASS stable_ticks=20 replay=PASS\n";
 return 0;
}

int main(){std::cout<<std::unitbuf;std::cerr<<std::unitbuf;int rc=synchronized_floors();if(!rc)std::cout<<"PASS Stage539 installed dual burial\n";return rc;}
