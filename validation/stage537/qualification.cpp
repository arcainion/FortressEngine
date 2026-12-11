#define FE_STAGE535_NO_MAIN
#include "../stage535/qualification.cpp"

static int maximum_repeated_recovery(){
 DFConfig cfg{256,256,64,3,42};World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();CHECK(modes(n));
 int z=n->dwarves[0].z;
 for(int x:{1,5})CHECK(!df_designate_structural_wall(n,x,1,z,4)&&!df_supply_structural_item(n,4,0,0,z)&&wait_built(n,x,1,z,7,x==1?1:2));
 CHECK(!df_designate_structural_wall(n,5,5,z,4)&&!df_supply_structural_item(n,4,0,0,z)&&wait_built(n,5,5,z,7,3));
 CHECK(local_storage(n,z,32));
 while(n->s.tick%10)CHECK(!df_step(n,1)&&!df_audit_logistics(n));
 auto origin=snap(n);CHECK(!origin.empty()&&!df_journal_begin(n));
 int a=n->index(1,1,z),b=n->index(5,1,z),c=n->index(5,5,z);
 std::set<int> ids;std::vector<uint8_t> between;int prefix=0;uint32_t betweenTick=0;
 auto started=std::chrono::steady_clock::now();
 std::array<uint32_t,2> waveEnds{};
 for(int wave=0;wave<2;++wave){
  CHECK(n->solid(a)&&n->solid(b)&&n->solid(c)&&wall_identity(n,1,z,2,1)&&wall_identity(n,5,z,2,2));
  while(n->s.tick%10)CHECK(!df_step(n,1)&&!df_audit_logistics(n));
  for(int x:{1,5})for(int i=0;i<(x==1?7:5);++i){
   CHECK(!df_supply_structural_item(n,7,x,1,z+1));
   CHECK(ids.insert(n->public_id(int(n->items.size()-1))).second);
  }
  int tile=-1,uid=0;uint64_t excess=0;CHECK(get(n,tile,uid,excess)&&tile==a&&uid==1);
  if(!wave)CHECK(!df_set_automatic_overload(n,1));
  CHECK(df_get_automatic_overload(n)==1);
  const int j=df_journal_count(n);const auto start=n->s.tick;
  if(!wave){auto before=snap(n);fail_after=0;int rc=df_step(n,1);fail_after=-1;CHECK(rc==-3&&snap(n)==before&&df_journal_count(n)==j);}
  int first=-1,second=-1,ra=-1,rb=-1;bool pendingTogether=false;size_t peak=0;
  for(int t=0;t<800;++t){
   bool active=rescue_active(n);auto previous=n->s.tick;
   CHECK(!df_step(n,1)&&!df_audit_logistics(n)&&df_journal_count(n)==j&&n->solid(c));
   if(first<0&&!n->solid(a)){CHECK(!active&&previous%10==0&&n->solid(b)&&wall_identity(n,1,z,4,1));first=n->s.tick;}
   if(second<0&&!n->solid(b)){CHECK(first>0&&!active&&previous%10==0&&wall_identity(n,5,z,4,2));second=n->s.tick;CHECK(!df_audit_logistics(n));}
   pendingTogether|=wall_identity(n,1,z,4,1)&&wall_identity(n,5,z,4,2);
   size_t carrying=0;std::set<uint32_t> carriers;
   for(const auto& item:n->items)if(item.state==2&&(item.uid==1||item.uid==2)){CHECK(item.worker&&carriers.insert(uint32_t(item.worker)).second);++carrying;}
   peak=std::max(peak,carrying);
   if(second>0&&wall_identity(n,1,z,2,1)&&ra<0)ra=n->s.tick;
   if(second>0&&wall_identity(n,5,z,2,2)&&rb<0)rb=n->s.tick;
   if(t%50==0)std::cout<<"REPEAT_PROGRESS wave="<<wave+1<<" tick="<<n->s.tick<<" failures="<<first<<","<<second<<" rebuilt="<<ra<<","<<rb<<" carriers="<<carrying<<"\n";
   if(ra>0&&rb>0&&n->solid(a)&&n->solid(b))break;
  }
  CHECK(first==int(start+1)&&second==first+10&&pendingTogether&&peak==2&&ra>0&&rb>0);
  for(int t=0;t<20;++t)CHECK(!df_step(n,1)&&!df_audit_logistics(n)&&wall_identity(n,1,z,2,1)&&wall_identity(n,5,z,2,2)&&n->solid(c));
  CHECK(get(n,tile,uid,excess)&&tile==-1&&!uid&&!excess&&paged_exact(n));
  std::vector<DFItem> items(df_copy_items(n,nullptr,0));CHECK(items.size()==ids.size()&&df_copy_items(n,items.data(),int(items.size()))==int(items.size()));
  std::set<int> actual;for(auto v:items)CHECK(v.type==7&&actual.insert(v.id).second);CHECK(actual==ids);
  CHECK(df_journal_count(n)==j);waveEnds[wave]=n->s.tick;
  std::cout<<"REPEAT_WAVE wave="<<wave+1<<" failures="<<first<<","<<second<<" rebuilt="<<ra<<","<<rb<<" peak_carriers="<<peak<<" cargo="<<actual.size()<<" stable_ticks=20 original_kits=PASS\n";
  if(!wave){between=snap(n);prefix=j;betweenTick=n->s.tick;CHECK(!between.empty());}
 }
 const int j=df_journal_count(n);std::vector<DFCommand> cmds(j);CHECK(df_journal_copy(n,cmds.data(),j)==j&&prefix>0&&prefix<j);
 int toggles=0;for(auto c:cmds){CHECK(c.kind!=206);toggles+=c.kind==207;}CHECK(toggles==1&&ids.size()==24);
 auto final=snap(n);const auto end=n->s.tick;const auto cells=n->tiles.size();CHECK(!final.empty());w.reset();
 // Never hold two maximum worlds at once, including the intermediate
 // whole-journal replay and suffix replay. Compare canonical bytes at both ends.
 World first(df_replay(origin.data(),uint32_t(origin.size()),cmds.data(),prefix,betweenTick),df_destroy);
 CHECK(first&&snap(first.get())==between&&!df_audit_logistics(first.get()));first.reset();
 World suffix(df_replay(between.data(),uint32_t(between.size()),cmds.data()+prefix,j-prefix,end),df_destroy);
 CHECK(suffix&&snap(suffix.get())==final&&!df_audit_logistics(suffix.get()));
 CHECK(wall_identity(suffix.get(),1,z,2,1)&&wall_identity(suffix.get(),5,z,2,2));suffix.reset();
 std::vector<uint8_t>().swap(between);
 World replay(df_replay(origin.data(),uint32_t(origin.size()),cmds.data(),j,end),df_destroy);
 CHECK(replay&&snap(replay.get())==final&&!df_audit_logistics(replay.get()));
 CHECK(wall_identity(replay.get(),1,z,2,1)&&wall_identity(replay.get(),5,z,2,2)&&replay->solid(c));
 double elapsed=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-started).count();
 std::cout<<"MAX_REPEATED_RECOVERY cells="<<cells<<" waves=2 root_failures=4 original_kits=2 cargo=24 continuous_activation=PASS first_wave_replay=PASS suffix=PASS full_replay=PASS tick="<<end<<" wave_ends="<<waveEnds[0]<<","<<waveEnds[1]<<" elapsed_ms="<<elapsed<<" peak_bytes="<<peak_rss()<<"\n";
 return 0;
}

static int maximum_dual_rescue(){
 DFConfig cfg{256,256,64,5,42};World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();
 CHECK(modes(n));
 int z=n->dwarves[0].z;
 CHECK(!df_designate_structural_wall(n,5,5,z,4)&&!df_supply_structural_item(n,4,0,0,z)&&wait_built(n,5,5,z,7,1));
 CHECK(!df_designate_structural_wall(n,1,1,z,4)&&!df_supply_structural_item(n,4,0,0,z)&&wait_built(n,1,1,z,7,2));
 auto origin=snap(n);CHECK(!origin.empty()&&!df_journal_begin(n));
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
 CHECK(local_storage(n,z,20));
 for(auto xy:std::array<std::pair<int,int>,2>{{{5,5},{1,1}}})for(int i=0;i<(xy.first==5?7:5);++i){
  CHECK(!df_supply_structural_item(n,7,xy.first,xy.second,z+1));
  cargoIds.insert(n->public_id(int(n->items.size()-1)));
 }
 CHECK(cargoIds.size()==12);
 int a=n->index(5,5,z),b=n->index(1,1,z),tile=-1,uid=0;uint64_t excess=0;
 CHECK(get(n,tile,uid,excess)&&tile==a&&uid==1&&!df_set_automatic_overload(n,1));
 auto active=snap(n);const int j=df_journal_count(n);const auto activeTick=n->s.tick;
 CHECK(!active.empty()&&!automatic_overload_boundary(n)&&snap(n)==active);
 std::cout<<"MAX_DUAL_ACTIVE tick="<<activeTick<<" jobs="<<peakJobs<<"\n";
 auto live=[&](int x,int y,int id,int status){int r=0,u=0;return df_get_construction_provenance(n,x,y,z,&r,&u)==status&&r==7&&u==id;};
 int first=-1,second=-1,allRecovered=-1;unsigned deferred=0;bool concurrent=false;size_t peakCarriers=0;
 for(int t=0;t<800;++t){
  bool wasActive=rescue_active(n);auto previous=n->s.tick;
  CHECK(!df_step(n,1)&&!df_audit_logistics(n)&&df_journal_count(n)==j);
  if(wasActive&&first<0){++deferred;CHECK(n->solid(a)&&n->solid(b));}
  bool recovered=true;for(auto id:victims)recovered&=!n->burial->buried(id)&&n->dwarves[id-1].health>0;
  if(allRecovered<0&&recovered)allRecovered=n->s.tick;
  if(first<0&&!n->solid(a)){CHECK(allRecovered>0&&!wasActive&&previous%10==0&&n->solid(b)&&live(5,5,1,4));first=n->s.tick;}
  if(second<0&&!n->solid(b)){CHECK(first>0&&!wasActive&&previous%10==0&&live(1,1,2,4));second=n->s.tick;}
  concurrent|=live(5,5,1,4)&&live(1,1,2,4);
  size_t carried=0;for(size_t i=0;i<n->items.size();++i)if(n->items[i].state==2&&(n->public_id(int(i))==1||n->public_id(int(i))==2))++carried;
  peakCarriers=std::max(peakCarriers,carried);
  if(t%25==0)std::cout<<"DUAL_PROGRESS tick="<<n->s.tick<<" rescued="<<allRecovered<<" roots="<<first<<","<<second<<" carried="<<carried<<"\n";
  if(second>0&&live(5,5,1,2)&&live(1,1,2,2))break;
 }
 CHECK(deferred>0&&allRecovered>0&&first>allRecovered&&second==first+10&&concurrent&&peakCarriers==2&&live(5,5,1,2)&&live(1,1,2,2));
 for(int t=0;t<20;++t){CHECK(!df_step(n,1)&&!df_audit_logistics(n)&&live(5,5,1,2)&&live(1,1,2,2));}
 CHECK(get(n,tile,uid,excess)&&tile==-1&&!uid&&!excess);
 for(auto id:victims)CHECK(!n->burial->buried(id)&&n->dwarves[id-1].health>0);
 CHECK(!rescue_active(n)&&n->rescueRecovered>=victims.size());
 std::vector<DFItem> cargo(df_copy_items(n,nullptr,0));CHECK(df_copy_items(n,cargo.data(),int(cargo.size()))==int(cargo.size()));
 std::set<int> actual,impacts;
 for(auto item:cargo){if(item.type==7)CHECK(actual.insert(item.id).second);if(item.type==4)CHECK(impacts.insert(item.id).second);}
 CHECK(impacts==impactIds);
 CHECK(actual==cargoIds&&df_journal_count(n)==j&&paged_exact(n));
 std::vector<DFCommand> cmds(j);CHECK(df_journal_copy(n,cmds.data(),j)==j);for(auto cmd:cmds)CHECK(cmd.kind!=206);
 auto final=snap(n);const auto end=n->s.tick;CHECK(!final.empty());w.reset();
 World restored(df_load(active.data(),uint32_t(active.size())),df_destroy);CHECK(restored&&snap(restored.get())==active);
 std::vector<uint8_t>().swap(active);
 for(uint32_t t=activeTick;t<end;++t)CHECK(!df_step(restored.get(),1)&&!df_audit_logistics(restored.get()));
 CHECK(snap(restored.get())==final);restored.reset();
 World replay(df_replay(origin.data(),uint32_t(origin.size()),cmds.data(),j,end),df_destroy);
 CHECK(replay&&snap(replay.get())==final&&!df_audit_logistics(replay.get()));
 for(auto id:victims)CHECK(!replay->burial->buried(id)&&replay->dwarves[id-1].health>0);
 std::cout<<"MAX_DUAL_RECOVERY cells="<<replay->tiles.size()<<" victims="<<victims.size()<<" peak_jobs="<<peakJobs<<" deferred="<<deferred<<" recovered_tick="<<allRecovered<<" roots="<<first<<","<<second<<" peak_carriers="<<peakCarriers<<" cargo=PASS stable_ticks=20 checkpoint_suffix=PASS replay=PASS peak_bytes="<<peak_rss()<<"\n";
 return 0;
}

static int installed_floor_pair(){
 DFConfig cfg{8,8,8,3,42};World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();
 auto initial=snap(n);CHECK(!initial.empty()&&!df_journal_begin(n)&&modes(n));int z=n->dwarves[0].z;
 // Independent installed floors directly on natural foundation. Overload
 // retires the surface, not the foundation; original kits remain reachable.
 for(int x:{1,5})CHECK(!df_designate_structural_infrastructure(n,x,1,z,4,1)&&!df_supply_structural_item(n,4,0,0,z)&&wait_built(n,x,1,z,11,x==1?1:2));
 CHECK(reserve_recovery_storage(n,z,20));
 std::set<int> cargoIds;
 for(int x:{1,5})for(int i=0;i<(x==1?7:5);++i){
  CHECK(!df_supply_structural_item(n,7,x,1,z));
  CHECK(cargoIds.insert(n->public_id(int(n->items.size()-1))).second);
 }
 int a=n->index(1,1,z),b=n->index(5,1,z),tile=-1,uid=0;uint64_t excess=0;
 CHECK(get(n,tile,uid,excess)&&tile==a&&uid==1&&excess>0&&!df_set_automatic_overload(n,1));
 auto state=[&](int x,int expected,int id){int r=0,u=0;return df_get_construction_provenance(n,x,1,z,&r,&u)==expected&&r==11&&u==id;};
 const int j=df_journal_count(n);
 CHECK(!df_step(n,1)&&n->destroyedSurfaces.count(a)+n->pendingInfrastructureRepair.count(a)==1&&state(1,4,1)&&state(5,2,2)&&!df_audit_logistics(n));
 auto first=n->s.tick;int second=-1,ra=-1,rb=-1;bool overlap=false;
 World restored(nullptr,df_destroy);
 for(int t=0;t<600;++t){
  CHECK(!df_step(n,1)&&!df_audit_logistics(n)&&df_journal_count(n)==j);
  if(restored)CHECK(!df_step(restored.get(),1)&&snap(restored.get())==snap(n));
  if(second<0&&state(5,4,2)){
   second=n->s.tick;CHECK(checkpoint(n)&&replay_equal(n,initial));
   auto cp=snap(n);restored.reset(df_load(cp.data(),uint32_t(cp.size())));CHECK(restored&&snap(restored.get())==cp);
  }
  overlap|=state(1,4,1)&&state(5,4,2);
  if(second>0&&state(1,2,1)&&ra<0)ra=n->s.tick;
  if(second>0&&state(5,2,2)&&rb<0)rb=n->s.tick;
  if(t%25==0)std::cout<<"FLOOR_PROGRESS tick="<<n->s.tick<<" roots="<<first<<","<<second<<" rebuilt="<<ra<<","<<rb<<"\n";
  if(ra>0&&rb>0&&state(1,2,1)&&state(5,2,2))break;
 }
 CHECK(second>int(first)&&overlap&&ra>0&&rb>0&&restored);
 for(int t=0;t<20;++t)CHECK(!df_step(n,1)&&!df_step(restored.get(),1)&&!df_audit_logistics(n)&&snap(n)==snap(restored.get())&&state(1,2,1)&&state(5,2,2));
 CHECK(n->walkable(a)&&n->walkable(b)&&n->solid(n->neighbors(a)[4])&&n->solid(n->neighbors(b)[4])&&n->pendingInfrastructureRepair.empty());
 CHECK(get(n,tile,uid,excess)&&tile==-1&&!uid&&!excess);
 std::vector<DFItem> cargo(df_copy_items(n,nullptr,0));CHECK(cargo.size()==12&&df_copy_items(n,cargo.data(),int(cargo.size()))==12);
 std::set<int> actual;for(auto item:cargo)CHECK(item.type==7&&actual.insert(item.id).second);
 CHECK(actual==cargoIds&&checkpoint(n)&&replay_equal(n,initial)&&paged_exact(n)&&df_journal_count(n)==j);
 std::cout<<"INSTALLED_FLOORS failures=2 roots="<<first<<","<<second<<" rebuilt="<<ra<<","<<rb<<" original_kits=PASS foundation=PASS cargo=PASS stable_ticks=20 replay=PASS\n";
 return 0;
}

int main(int argc,char** argv){
 std::cout<<std::unitbuf;std::cerr<<std::unitbuf;std::string mode=argc>1?argv[1]:"maximum_repeated";
 int rc=mode=="maximum_repeated"?maximum_repeated_recovery():mode=="maximum_dual"?maximum_dual_rescue():mode=="floors"?installed_floor_pair():mode=="dual"?dual_falling_rescue():1;
 if(!rc)std::cout<<"PASS Stage537 "<<mode<<'\n';return rc;
}
