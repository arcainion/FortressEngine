#define FE_STAGE530_NO_MAIN
#include "../stage530/qualification.cpp"

// These fixtures issue only public commands; internal reads are observations.
// No artificial ownership, worker positioning or burial ledger insertion.
static bool wall_identity(DFWorld* n,int x,int z,int expected,int uid){
 int recipe=0,id=0;
 return df_get_construction_provenance(n,x,1,z,&recipe,&id)==expected&&recipe==7&&id==uid;
}
static bool rescue_active(DFWorld* n){
 return (n->burial&&n->burial->size())||n->rescueWorker||!n->rescueJobs.jobs().empty()||
 n->accessDig.worker||!n->corridorDigs.empty()||!n->generalDigs.empty()||
 n->terrainAccessDig.worker||n->secondaryTerrainDig.worker;
}
// The generated eastern boundary is solid. Reserve only legal, distinct,
// ground-supported ordinary destinations, excluding construction stages.
static bool reserve_recovery_storage(DFWorld* n,int z,size_t required){
 size_t admitted=0;
 for(int y=n->c.height-1;y>=0&&admitted<required;--y)
  for(int x=0;x<n->c.width&&admitted<required;++x){
   int a=n->index(x,y,z);
   if(!n->walkable(a)||n->tiles[a].stairs||n->construction_owned(a)||
      n->structuralStockpiles.count(a)||n->terrain_footprint_reserved(a)||n->bridge_span(a).first>=0)continue;
   int rc=df_designate_structural_stockpile(n,x,y,z);
   if(rc){std::cerr<<"STORAGE_REJECT x="<<x<<" y="<<y<<" z="<<z<<" rc="<<rc<<"\n";return false;}
   ++admitted;
  }
 std::cout<<"STORAGE_ADMITTED count="<<admitted<<" required="<<required<<"\n";
 return admitted==required;
}
static int recovery_pair(){
 DFConfig cfg{8,8,8,3,42};World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();
 auto initial=snap(n);CHECK(!initial.empty()&&!df_journal_begin(n)&&modes(n));
 int z=n->dwarves[0].z;
 for(int x:{1,5}){int uid=x==1?1:2;CHECK(!df_designate_structural_wall(n,x,1,z,4)&&!df_supply_structural_item(n,4,0,0,z)&&wait_built(n,x,1,z,7,uid));}
 CHECK(!df_designate_structural_wall(n,5,5,z,4)&&!df_supply_structural_item(n,4,0,0,z)&&wait_built(n,5,5,z,7,3));
 // Reserve sufficient ordinary storage for all released overload cargo.
 // Designate before loading so no user interventions follow activation.
 auto storageBefore=snap(n);int storageJournal=df_journal_count(n);
 CHECK(n->solid(n->index(7,6,z))&&df_designate_structural_stockpile(n,7,6,z)==-2&&snap(n)==storageBefore&&df_journal_count(n)==storageJournal);
 CHECK(reserve_recovery_storage(n,z,16));
 for(int x:{1,5})for(int i=0;i<(x==1?7:5);++i)CHECK(!df_supply_structural_item(n,7,x,1,z+1));
 int a=n->index(1,1,z),b=n->index(5,1,z),c=n->index(5,5,z);
 int tile=-1,uid=0;uint64_t excess=0;CHECK(get(n,tile,uid,excess)&&tile==a&&uid==1);
 CHECK(!df_set_automatic_overload(n,1));auto before=snap(n);int j=df_journal_count(n);
 // Allocation rejection at the initial scheduler boundary, before tick/AI.
 fail_after=0;int rc=df_step(n,1);fail_after=-1;
 CHECK(rc==-3&&snap(n)==before&&df_journal_count(n)==j);
 CHECK(!df_step(n,1)&&!n->solid(a)&&n->solid(b)&&n->solid(c)&&!df_audit_logistics(n));
 CHECK(wall_identity(n,1,z,4,1)&&wall_identity(n,5,z,2,2));
 int firstTick=n->s.tick,secondTick=-1,restoredA=-1,restoredB=-1;
 bool pendingTogether=false;size_t peakCarried=0;
 World restored(nullptr,df_destroy);
 for(int i=0;i<800;++i){
  bool active=rescue_active(n);
  CHECK(!df_step(n,1)&&!df_audit_logistics(n)&&df_journal_count(n)==j&&n->solid(c));
  if(restored){CHECK(!df_step(restored.get(),1)&&!df_audit_logistics(restored.get())&&snap(restored.get())==snap(n));}
  bool pendingA=wall_identity(n,1,z,4,1),pendingB=wall_identity(n,5,z,4,2);
  if(secondTick<0&&!n->solid(b)){
   CHECK(!active&&pendingB);secondTick=n->s.tick;
   CHECK(checkpoint(n)&&replay_equal(n,initial));
   auto cp=snap(n);restored.reset(df_load(cp.data(),uint32_t(cp.size())));CHECK(restored&&snap(restored.get())==cp);
   std::cout<<"PAIR_FAILURE ticks="<<firstTick<<","<<secondTick<<" pending="<<pendingA<<","<<pendingB<<" replay=PASS\n";
  }
  pendingTogether|=pendingA&&pendingB;
  size_t carried=0;
  for(const auto& item:n->items)if(item.state==2&&(item.uid==1||item.uid==2))++carried;
  peakCarried=std::max(peakCarried,carried);
  if(secondTick>=0&&wall_identity(n,1,z,2,1)&&restoredA<0)restoredA=n->s.tick;
  if(secondTick>=0&&wall_identity(n,5,z,2,2)&&restoredB<0)restoredB=n->s.tick;
  if(i%50==0)std::cout<<"PAIR_PROGRESS tick="<<n->s.tick<<" pending="<<pendingA<<","<<pendingB<<" rebuilt="<<restoredA<<","<<restoredB<<" carrying="<<carried<<"\n";
  if(restoredA>=0&&restoredB>=0&&n->solid(a)&&n->solid(b))break;
 }
 CHECK(secondTick>firstTick&&pendingTogether&&restoredA>0&&restoredB>0&&peakCarried>0&&restored);
 // Require a stable recovered state for 20 ordinary ticks with overload
 // enabled, not merely a transient reconstruction followed by recollapse.
 for(int i=0;i<20;++i){CHECK(!df_step(n,1)&&!df_step(restored.get(),1)&&!df_audit_logistics(n)&&snap(n)==snap(restored.get()));CHECK(wall_identity(n,1,z,2,1)&&wall_identity(n,5,z,2,2));}
 CHECK(wall_identity(n,1,z,2,1)&&wall_identity(n,5,z,2,2)&&n->solid(a)&&n->solid(b)&&n->solid(c));
 CHECK(get(n,tile,uid,excess)&&tile==-1&&!uid&&!excess);
 std::vector<DFItem> cargo(df_copy_items(n,nullptr,0));CHECK(cargo.size()==12&&df_copy_items(n,cargo.data(),int(cargo.size()))==int(cargo.size()));
 std::set<int> ids;for(auto v:cargo)CHECK(v.type==7&&v.id>=4&&v.id<=15&&ids.insert(v.id).second);
 std::vector<DFCommand> commands(j);CHECK(df_journal_copy(n,commands.data(),j)==j);for(auto cmd:commands)CHECK(cmd.kind!=206);
 CHECK(df_journal_count(n)==j&&checkpoint(n)&&replay_equal(n,initial)&&paged_exact(n));
 std::cout<<"PAIR_RECOVERY failures=2 pending_overlap=PASS peak_original_carriers="<<peakCarried<<" rebuilt_ticks="<<restoredA<<","<<restoredB<<" cargo=12 stable_ticks=20 rollback=PASS checkpoint=PASS replay=PASS\n";
 return 0;
}
static int overlapping_rescue(){
 // Historical public two-roof disaster scenario. Deliberately use the
 // original rescue mode chain: evacuation can prevent roof burial.
 DFConfig cfg{8,8,8,5,42};World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();
 auto initial=snap(n);CHECK(!df_journal_begin(n));
 CHECK(!df_enable_populated_structural(n)&&!df_enable_incremental_structural(n)&&!df_enable_localized_structural(n)&&!df_enable_structural_cooldown(n)&&!df_enable_burial(n)&&!df_enable_burial_survival(n)&&!df_enable_rescue(n)&&!df_enable_rescue_pathfinding(n)&&!df_enable_concurrent_rescue(n));
 DFDwarf ds[5]{};CHECK(df_copy_dwarves(n,ds,5)==5);
 for(int i:{3,4})CHECK(!df_place_wall(n,ds[i].x,ds[i].y,ds[i].z+1));
 int j=df_journal_count(n);unsigned peakJobs=0,peakBuried=0;World restored(nullptr,df_destroy);DFRescueStats st{};
 for(int t=0;t<250&&st.recovered<2;++t){
  CHECK(!df_step(n,1)&&df_journal_count(n)==j);
  if(restored){CHECK(!df_step(restored.get(),1)&&snap(restored.get())==snap(n));}
  uint32_t jobs=0,buried=0,ops=0;
  CHECK(!df_get_concurrent_rescue_count(n,&jobs)&&!df_get_buried_count(n,&buried)&&!df_get_rescue_search_ops(n,&ops)&&ops<=4096&&!df_get_rescue_stats(n,&st));
  peakJobs=std::max(peakJobs,jobs);peakBuried=std::max(peakBuried,buried);
  std::set<uint32_t> workers,victims;
  for(auto e:n->rescueJobs.jobs()){CHECK(workers.insert(e.second.worker).second&&victims.insert(e.second.victim).second);}
  if(!restored&&jobs>=2){CHECK(checkpoint(n)&&replay_equal(n,initial));auto cp=snap(n);restored.reset(df_load(cp.data(),uint32_t(cp.size())));CHECK(restored&&snap(restored.get())==cp);}
 }
 CHECK(restored&&peakJobs>=2&&peakBuried>=2&&st.recovered==2);
 for(uint32_t id:{4u,5u}){DFBurialWorker b{};CHECK(!df_get_burial_worker(n,id,&b)&&!b.buried&&b.health>0);}
 CHECK(checkpoint(n)&&replay_equal(n,initial));
 std::cout<<"OVERLAP_RESCUE peak_jobs="<<peakJobs<<" peak_buried="<<peakBuried<<" recovered="<<st.recovered<<" reservation_uniqueness=PASS continuation=PASS replay=PASS tick="<<n->s.tick<<"\n";
 return 0;
}
#ifndef FE_STAGE533_NO_MAIN
int main(int argc,char** argv){
 std::cout<<std::unitbuf;std::cerr<<std::unitbuf;std::string mode=argc>1?argv[1]:"recovery";
 int rc=mode=="recovery"?recovery_pair():mode=="overlap"?overlapping_rescue():mode=="rescue_gate"?rescue_gate():mode=="projects"?projects():mode=="policy"?policy():1;
 if(!rc)std::cout<<"PASS Stage533 "<<mode<<'\n';return rc;
}

#endif
