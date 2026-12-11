#define FE_STAGE533_NO_MAIN
#include "../stage533/qualification.cpp"

// Keep storage near the actual disaster rather than the remote map edge.
static bool local_storage(DFWorld* n,int z,size_t required){
 size_t count=0;
 for(int y=6;y<12&&y<n->c.height&&count<required;++y)
  for(int x=0;x<7&&x<n->c.width&&count<required;++x){
   int a=n->index(x,y,z);
   if(!n->walkable(a)||n->tiles[a].stairs||n->structuralStockpiles.count(a)||n->construction_owned(a))continue;
   if(df_designate_structural_stockpile(n,x,y,z))return false;
   ++count;
  }
 return count==required;
}
static int scaled_recovery(bool maximum){
 DFConfig cfg=maximum?DFConfig{256,256,64,3,42}:DFConfig{64,64,17,3,42};
 World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();CHECK(modes(n));
 int z=n->dwarves[0].z;
 for(int x:{1,5})CHECK(!df_designate_structural_wall(n,x,1,z,4)&&!df_supply_structural_item(n,4,0,0,z)&&wait_built(n,x,1,z,7,x==1?1:2));
 CHECK(!df_designate_structural_wall(n,5,5,z,4)&&!df_supply_structural_item(n,4,0,0,z)&&wait_built(n,5,5,z,7,3));
 CHECK(local_storage(n,z,16));
 while(n->s.tick%10)CHECK(!df_step(n,1)&&!df_audit_logistics(n));
 auto origin=snap(n);CHECK(!origin.empty()&&!df_journal_begin(n));
 for(int x:{1,5})for(int i=0;i<(x==1?7:5);++i)CHECK(!df_supply_structural_item(n,7,x,1,z+1));
 int a=n->index(1,1,z),b=n->index(5,1,z),c=n->index(5,5,z);
 int tile=-1,uid=0;uint64_t excess=0;
 CHECK(get(n,tile,uid,excess)&&tile==a&&uid==1&&!df_set_automatic_overload(n,1));
 const int j=df_journal_count(n);
 {
  auto before=snap(n);fail_after=0;int rc=df_step(n,1);fail_after=-1;
  CHECK(rc==-3&&snap(n)==before&&df_journal_count(n)==j);
 }
 CHECK(!df_step(n,1)&&!n->solid(a)&&n->solid(b)&&n->solid(c)&&wall_identity(n,1,z,4,1)&&!df_audit_logistics(n));
 const int first=n->s.tick;int second=-1,rebuiltA=-1,rebuiltB=-1;
 bool pendingTogether=false;size_t peakCarriers=0;
 std::vector<uint8_t> intermediate;uint32_t intermediateTick=0;
 auto start=std::chrono::steady_clock::now();
 for(int t=0;t<800;++t){
  auto beforeTick=n->s.tick;
  bool active=rescue_active(n);
  CHECK(!df_step(n,1)&&!df_audit_logistics(n)&&n->solid(c)&&df_journal_count(n)==j);
  bool pa=wall_identity(n,1,z,4,1),pb=wall_identity(n,5,z,4,2);
  if(second<0&&!n->solid(b)){
   CHECK(!active&&beforeTick%10==0&&pb&&n->s.tick==uint32_t(first+10));
   second=n->s.tick;intermediateTick=n->s.tick;intermediate=snap(n);CHECK(!intermediate.empty());
  }
  pendingTogether|=pa&&pb;
  size_t carried=0;for(size_t i=0;i<n->items.size();++i)if(n->items[i].state==2&&(n->public_id(int(i))==1||n->public_id(int(i))==2))++carried;
  peakCarriers=std::max(peakCarriers,carried);
  if(second>0&&wall_identity(n,1,z,2,1)&&rebuiltA<0)rebuiltA=n->s.tick;
  if(second>0&&wall_identity(n,5,z,2,2)&&rebuiltB<0)rebuiltB=n->s.tick;
  if(t%25==0)std::cout<<"SCALED_PROGRESS cells="<<n->tiles.size()<<" tick="<<n->s.tick<<" roots="<<first<<","<<second<<" pending="<<pa<<","<<pb<<" rebuilt="<<rebuiltA<<","<<rebuiltB<<" carried="<<carried<<"\n";
  if(rebuiltA>0&&rebuiltB>0&&n->solid(a)&&n->solid(b))break;
 }
 CHECK(second>first&&pendingTogether&&peakCarriers>0&&rebuiltA>0&&rebuiltB>0&&!intermediate.empty());
 for(int t=0;t<20;++t){
  CHECK(!df_step(n,1)&&!df_audit_logistics(n)&&wall_identity(n,1,z,2,1)&&wall_identity(n,5,z,2,2)&&n->solid(c));
 }
 CHECK(get(n,tile,uid,excess)&&tile==-1&&!uid&&!excess&&paged_exact(n));
 std::vector<DFItem> cargo(df_copy_items(n,nullptr,0));CHECK(cargo.size()==12&&df_copy_items(n,cargo.data(),int(cargo.size()))==12);
 std::set<int> ids;for(auto item:cargo)CHECK(item.type==7&&item.id>=4&&item.id<=15&&ids.insert(item.id).second);
 CHECK(df_journal_count(n)==j);std::vector<DFCommand> cmds(j);CHECK(df_journal_copy(n,cmds.data(),j)==j);for(auto cmd:cmds)CHECK(cmd.kind!=206);
 auto final=snap(n);auto end=n->s.tick;CHECK(!final.empty());w.reset();
 // Only one full active world at a time. No cache serialized.
 World restored(df_load(intermediate.data(),uint32_t(intermediate.size())),df_destroy);
 CHECK(restored&&snap(restored.get())==intermediate);
 std::vector<uint8_t>().swap(intermediate);
 for(uint32_t t=intermediateTick;t<end;++t)CHECK(!df_step(restored.get(),1)&&!df_audit_logistics(restored.get()));
 CHECK(snap(restored.get())==final);restored.reset();
 World replay(df_replay(origin.data(),uint32_t(origin.size()),cmds.data(),j,end),df_destroy);
 CHECK(replay&&snap(replay.get())==final&&!df_audit_logistics(replay.get()));
 CHECK(wall_identity(replay.get(),1,z,2,1)&&wall_identity(replay.get(),5,z,2,2)&&replay->solid(c));
 double ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
 std::cout<<"SCALED_RECOVERY cells="<<replay->tiles.size()<<" roots="<<first<<","<<second<<" rebuilt="<<rebuiltA<<","<<rebuiltB<<" peak_carriers="<<peakCarriers<<" pending_overlap=PASS stable_ticks=20 cargo=PASS rollback=PASS checkpoint_suffix=PASS journal=PASS elapsed_ms="<<ms<<" peak_bytes="<<peak_rss()<<"\n";
 return 0;
}
static int dual_full_rescue(){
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
 // Drive real hauling across both independent floor sites. Supply only via
 // public commands; observe actual live worker occupancy before undermining.
 CHECK(reserve_recovery_storage(n,z,24));
 std::set<int> cargoIds;
 for(int k=0;k<2;++k)for(int i=0;i<4;++i){
  CHECK(!df_supply_structural_item(n,7,xs[k],ys[k],z));
  cargoIds.insert(n->public_id(int(n->items.size()-1)));
 }
 std::array<std::set<uint32_t>,2> occupants;
 bool ready=false;
 for(int t=0;t<300;++t){
  CHECK(!df_step(n,1)&&!df_audit_logistics(n));
  for(auto& ids:occupants)ids.clear();
  for(const auto& d:n->dwarves)if(d.health)for(int k=0;k<2;++k)if(n->index(d.x,d.y,d.z)==top[k])occupants[k].insert(uint32_t(d.id));
  if(!occupants[0].empty()&&!occupants[1].empty()){ready=true;break;}
 }
 std::cout<<"DUAL_SETUP ready="<<ready<<" occupied="<<occupants[0].size()<<","<<occupants[1].size()<<" tick="<<n->s.tick<<"\n";
 CHECK(ready);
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
 for(auto xy:std::array<std::pair<int,int>,2>{{{5,5},{1,1}}})for(int i=0;i<(xy.first==5?7:5);++i){
  CHECK(!df_supply_structural_item(n,7,xy.first,xy.second,z+1));
  cargoIds.insert(n->public_id(int(n->items.size()-1)));
 }
 CHECK(cargoIds.size()==20);
 int a=n->index(5,5,z),b=n->index(1,1,z),tile=-1,uid=0;uint64_t excess=0;
 CHECK(get(n,tile,uid,excess)&&tile==a&&uid==1&&!df_set_automatic_overload(n,1));
 auto active=snap(n);const int j=df_journal_count(n);CHECK(!automatic_overload_boundary(n)&&snap(n)==active&&checkpoint(n)&&replay_equal(n,origin));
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
  if(second<0&&!n->solid(b)){CHECK(first>0&&!wasActive&&live(1,1,2,4));second=n->s.tick;CHECK(checkpoint(n)&&replay_equal(n,origin));}
  concurrent|=live(5,5,1,4)&&live(1,1,2,4);
  size_t carried=0;for(size_t i=0;i<n->items.size();++i)if(n->items[i].state==2&&(n->public_id(int(i))==1||n->public_id(int(i))==2))++carried;
  peakCarriers=std::max(peakCarriers,carried);
  if(t%25==0)std::cout<<"DUAL_PROGRESS tick="<<n->s.tick<<" rescued="<<allRecovered<<" roots="<<first<<","<<second<<" carried="<<carried<<"\n";
  if(second>0&&live(5,5,1,2)&&live(1,1,2,2))break;
 }
 CHECK(deferred>0&&allRecovered>0&&first>allRecovered&&second>first&&concurrent&&peakCarriers>0&&live(5,5,1,2)&&live(1,1,2,2));
 for(int t=0;t<20;++t){CHECK(!df_step(n,1)&&!df_step(restored.get(),1)&&!df_audit_logistics(n)&&snap(n)==snap(restored.get())&&live(5,5,1,2)&&live(1,1,2,2));}
 CHECK(get(n,tile,uid,excess)&&tile==-1&&!uid&&!excess);
 for(auto id:victims)CHECK(!n->burial->buried(id)&&n->dwarves[id-1].health>0);
 CHECK(!rescue_active(n)&&n->rescueRecovered>=victims.size());
 std::vector<DFItem> cargo(df_copy_items(n,nullptr,0));CHECK(df_copy_items(n,cargo.data(),int(cargo.size()))==int(cargo.size()));
 std::set<int> actual;for(auto item:cargo)if(item.type==7)CHECK(actual.insert(item.id).second);
 CHECK(actual==cargoIds&&df_journal_count(n)==j&&checkpoint(n)&&replay_equal(n,origin)&&paged_exact(n));
 std::cout<<"DUAL_RECOVERY victims="<<victims.size()<<" peak_jobs="<<peakJobs<<" deferred="<<deferred<<" recovered_tick="<<allRecovered<<" roots="<<first<<","<<second<<" peak_carriers="<<peakCarriers<<" cargo=PASS stable_ticks=20 replay=PASS\n";
 return 0;
}
static int dual_falling_rescue(){
 DFConfig cfg{8,8,8,5,42};World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();
 auto origin=snap(n);CHECK(!origin.empty()&&!df_journal_begin(n)&&modes(n));
 int z=n->dwarves[0].z;
 CHECK(!df_designate_structural_wall(n,5,5,z,4)&&!df_supply_structural_item(n,4,0,0,z)&&wait_built(n,5,5,z,7,1));
 CHECK(!df_designate_structural_wall(n,1,1,z,4)&&!df_supply_structural_item(n,4,0,0,z)&&wait_built(n,1,1,z,7,2));
 // Use observed distinct single-worker ground landings. Loose masonry
 // supplied in the unsupported cell above falls through production gravity.
 // Unlike the previous floor-hauling fixture, no simultaneous routing
 // coincidence is required; neither worker position nor burial is injected.
 std::map<int,std::vector<uint32_t>> occupied;
 std::array<int,2> bottom{{-1,-1}};std::set<uint32_t> victims;
 for(int t=0;t<100&&bottom[1]<0;++t){
  occupied.clear();
  for(const auto& d:n->dwarves)if(d.health)occupied[n->index(d.x,d.y,d.z)].push_back(uint32_t(d.id));
  size_t count=0;victims.clear();bottom={{-1,-1}};
  for(auto& e:occupied){
   int p=e.first,above=n->neighbors(p)[5],below=n->neighbors(p)[4];
   if(e.second.size()!=1||!n->pass(p)||n->tiles[p].stairs||n->tiles[p].water||n->tiles[p].designation||
      n->construction_owned(p)||n->structuralStockpiles.count(p)||above<0||!n->pass(above)||
      n->tiles[above].stairs||n->gravity_landing(above)!=p||below<0||!n->solid(below)||!n->graph_grounded(below))continue;
   bottom[count++]=p;victims.insert(e.second.front());if(count==2)break;
  }
  if(bottom[1]<0)CHECK(!df_step(n,1)&&!df_audit_logistics(n));
 }
 CHECK(bottom[0]>=0&&bottom[1]>=0&&victims.size()==2);
 std::set<int> cargoIds,impactIds;
 for(int p:bottom){auto pos=n->pos(p);
  CHECK(!df_supply_structural_item(n,4,pos[0],pos[1],pos[2]+1));
  CHECK(impactIds.insert(n->public_id(int(n->items.size()-1))).second);
 }
 CHECK(impactIds.size()==2);
 std::cout<<"DUAL_FALLING_SETUP sites="<<bottom[0]<<","<<bottom[1]<<" tick="<<n->s.tick<<" observed_victims=2\n";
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
 for(auto id:victims)CHECK(n->burial->buried(id));
 for(int p:bottom)CHECK(n->solid(p));
 CHECK(reserve_recovery_storage(n,z,20));
 for(auto xy:std::array<std::pair<int,int>,2>{{{5,5},{1,1}}})for(int i=0;i<(xy.first==5?7:5);++i){
  CHECK(!df_supply_structural_item(n,7,xy.first,xy.second,z+1));
  cargoIds.insert(n->public_id(int(n->items.size()-1)));
 }
 CHECK(cargoIds.size()==12);
 int a=n->index(5,5,z),b=n->index(1,1,z),tile=-1,uid=0;uint64_t excess=0;
 CHECK(get(n,tile,uid,excess)&&tile==a&&uid==1&&!df_set_automatic_overload(n,1));
 auto active=snap(n);const int j=df_journal_count(n);CHECK(!automatic_overload_boundary(n)&&snap(n)==active&&checkpoint(n)&&replay_equal(n,origin));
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
  if(second<0&&!n->solid(b)){CHECK(first>0&&!wasActive&&live(1,1,2,4));second=n->s.tick;CHECK(checkpoint(n)&&replay_equal(n,origin));}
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
 std::set<int> actual,impacts;
 for(auto item:cargo){if(item.type==7)CHECK(actual.insert(item.id).second);if(item.type==4)CHECK(impacts.insert(item.id).second);}
 CHECK(impacts==impactIds);
 CHECK(actual==cargoIds&&df_journal_count(n)==j&&checkpoint(n)&&replay_equal(n,origin)&&paged_exact(n));
 std::cout<<"DUAL_RECOVERY victims="<<victims.size()<<" peak_jobs="<<peakJobs<<" deferred="<<deferred<<" recovered_tick="<<allRecovered<<" roots="<<first<<","<<second<<" peak_carriers="<<peakCarriers<<" cargo=PASS stable_ticks=20 replay=PASS\n";
 return 0;
}
#ifndef FE_STAGE535_NO_MAIN
int main(int argc,char** argv){
 std::cout<<std::unitbuf;std::cerr<<std::unitbuf;std::string mode=argc>1?argv[1]:"medium";
 int rc=mode=="medium"?scaled_recovery(false):mode=="maximum"?scaled_recovery(true):mode=="dual"?dual_falling_rescue():mode=="dual_floor"?dual_full_rescue():mode=="recovery"?recovery_pair():1;
 if(!rc)std::cout<<"PASS Stage535 "<<mode<<'\n';return rc;
}

#endif
