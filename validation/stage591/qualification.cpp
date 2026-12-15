#define FE_STAGE584_NO_MAIN
#include "../stage584/qualification.cpp"
using Stage591State=fortress::SharedStagingRequests::State;
static constexpr std::array<int,8> stage591_targets{{2379,2383,2387,2391,2395,2429,2433,2437}};
// Keep the original full seven-peer fixture. Independent controls isolate
// root construction from successor admission without substituting a
// weaker fixture for the handover or exhaustive fault requirements.
static void stage591_setup_state(DFWorld* n,const char* label){
 std::cerr<<"Stage591 setup state="<<label<<" tick="<<n->s.tick<<" workshops="<<n->structuralWorkshops.size()
  <<" items="<<n->items.size()<<" projects="<<(n->constructionProjects?n->constructionProjects->records().size():0)
  <<" requests="<<(n->sharedStaging?n->sharedStaging->records().size():0)<<"\n";
 if(n->constructionProjects)for(const auto& e:n->constructionProjects->records())
  std::cerr<<"Stage591 project id="<<e.first<<" priority="<<e.second.priority<<" state="<<uint32_t(e.second.state)
   <<" members="<<e.second.targets.size()<<" dependency_ready="<<n->constructionProjects->ready(e.first)<<"\n";
 if(n->sharedStaging)for(const auto& e:n->sharedStaging->records()){
  const auto& q=e.second;auto p=n->pos(int(q.target));int recipe=0,uid=0;
  int status=df_get_construction_provenance(n,p[0],p[1],p[2],&recipe,&uid);
  std::cerr<<"Stage591 request id="<<q.id<<" project="<<q.project<<" target="<<q.target<<" stage="<<q.stage
   <<" recipe="<<q.recipe<<" state="<<uint32_t(q.state)<<" physical_stage="<<n->explicit_construction_stage(int(q.target))
   <<" provenance="<<status<<" physical_recipe="<<recipe<<" uid="<<uid<<" lease="<<n->sharedStaging->lease(q.stage)<<"\n";
 }
 for(size_t i=0;i<n->items.size();++i){const auto& v=n->items[i];std::cerr<<"Stage591 item index="<<i<<" uid="<<v.uid<<" state="<<v.state<<" tile="<<v.tile<<" worker="<<v.worker<<" destination="<<v.destination<<"\n";}
 for(const auto& d:n->dwarves)std::cerr<<"Stage591 worker id="<<d.id<<" x="<<d.x<<" y="<<d.y<<" z="<<d.z<<" health="<<d.health<<"\n";
}
static bool stage591_setup(DFWorld* n,int peerCount=7){
 auto require_rc=[&](const char* operation,int rc){
  std::cout<<"Stage591 setup operation="<<operation<<" rc="<<rc<<" tick="<<n->s.tick<<"\n";
  if(rc){stage591_setup_state(n,operation);return false;}return true;
 };
 if(!require_rc("journal_begin",df_journal_begin(n)))return false;
 if(!stage584_modes(n)){stage591_setup_state(n,"parent_modes");return false;}
 if(!require_rc("enable_shared_staging",enable_shared_staging(n)))return false;
 std::array<SharedGroupSite,8> root{};std::array<SharedGroupSite,7> peer{};
 for(int i=0;i<8;++i)root[i]={stage591_targets[i],stage591_targets[i]+1,7+i};
 for(int i=1;i<8;++i)peer[i-1]={stage591_targets[i]+2,stage591_targets[i]+1,7};
 // Exact Stage589 peer geometry for the independent historical control.
 const SharedGroupSite historical[]={{2427,2428,7},{2381,2380,7}};
 auto inspect=[&](const char* group,const SharedGroupSite* sites,size_t count){
  for(size_t i=0;i<count;++i){
   const auto& q=sites[i];auto t=n->pos(q.target),a=n->pos(q.stage);
   int rc=construction_pair_preflight(n,q.target,q.stage,q.recipe,false,false);
   std::cout<<"Stage591 preflight group="<<group<<" ordinal="<<i<<" target="<<q.target<<" stage="<<q.stage<<" recipe="<<q.recipe
    <<" target_xyz="<<t[0]<<","<<t[1]<<","<<t[2]<<" stage_xyz="<<a[0]<<","<<a[1]<<","<<a[2]
    <<" rc="<<rc<<"\n";
  }
 };
 inspect("root",root.data(),root.size());
 const SharedGroupSite* peers=peerCount==2?historical:peer.data();
 if(peerCount)inspect("peer",peers,size_t(peerCount));
 uint32_t a=0,b=0;
 if(!require_rc("enqueue_root",enqueue_shared_group(n,1,root.data(),root.size(),nullptr,0,&a))||a!=1)return false;
 if(peerCount&&(!require_rc("enqueue_peer",enqueue_shared_group(n,255,peers,size_t(peerCount),&a,1,&b))||b!=2))return false;
 if(!require_rc("acquire_root",acquire_shared_group(n,a)))return false;
 if(!require_rc("activate_root",df_activate_construction_project(n,a)))return false;
 int z=n->dwarves[0].z;
 for(int i=0;i<8;++i){
  int rc=df_supply_structural_item(n,4,1+i%4,1+i/4,z);
  if(rc){std::cerr<<"Stage591 supply ordinal="<<i<<"\n";if(!require_rc("supply_root_kit",rc))return false;}
 }
 std::cout<<"Stage591 setup supplied="<<n->items.size()<<" peer_count="<<peerCount<<"\n";
 int previous=-1;
 for(int t=0;t<500;++t){
  int done=0;for(int i=0;i<8;++i)done+=stage584_built(n,stage591_targets[i],7+i);
  if(done!=previous){std::cout<<"Stage591 setup progress tick="<<n->s.tick<<" completed="<<done<<"/8\n";previous=done;}
  if(done==8){
   if(!require_rc("complete_root",df_complete_construction_project(n,a)))return false;
   if(!stage584_clean(n)){stage591_setup_state(n,"completed_audit");return false;}
   return true;
  }
  int rc=df_step(n,1);
  if(rc){if(!require_rc("step_root",rc))return false;}
  if(!stage584_clean(n)){stage591_setup_state(n,"tick_audit");return false;}
 }
 stage591_setup_state(n,"root_timeout");return false;
}
static int stage591_setup_controls(){
 const DFConfig cfg{24,24,8,8,42};
 int failed=0;
 for(int count:{0,2,7}){
  World world(df_create(&cfg),df_destroy);CHECK(world);auto n=world.get();auto origin=snap(n);
  bool ok=!origin.empty()&&stage591_setup(n,count)&&n->items.size()==8&&checkpoint(n)&&replay_equal(n,origin);
  std::cout<<"Stage591 setup control peers="<<count<<" result="<<(ok?"PASS":"FAIL")<<" tick="<<n->s.tick<<"\n";
  if(!ok)++failed;
 }
 CHECK(!failed);
 std::cout<<"PASS Stage591 setup root_only=PASS historical_peer=PASS full_peer=PASS checkpoint_replay=PASS\n";return 0;
}
static bool stage591_migrated(DFWorld* n,int i,int uid){
 int target=stage591_targets[i],old=target+1,replacement=target-1,actual=0;
 if(n->sharedStaging->find(uint32_t(i+1))->state!=Stage591State::completed||n->sharedStaging->lease(old)||n->structuralWorkshops.count(old)||n->structuralStockpiles.count(old)||!n->structuralStockpiles.count(replacement)||n->explicit_construction_stage(target)!=replacement||n->reconstruction_stage(target)!=replacement||!stage584_built(n,target,7+i,&actual)||actual!=uid||!stage584_clean(n))return false;
 if(i>=4&&n->use_structure_worklist()&&n->structureWorkReady){
  auto w=n->structureWork.find(target);
  if(w==n->structureWork.end()||w->second.key!=replacement||w->second.recipe!=7+i||n->structurePending[DFWorld::structure_phase(7+i)].count(old))return false;
 }
 return true;
}
static int stage591_handover(){
 DFConfig cfg{24,24,8,8,42};World world(df_create(&cfg),df_destroy);CHECK(world);auto n=world.get();auto origin=snap(n);
 CHECK(!origin.empty()&&stage591_setup(n)&&n->items.size()==8);
 std::array<int,8> uids{};std::set<int> distinct;
 for(int i=0;i<8;++i)CHECK(stage584_built(n,stage591_targets[i],7+i,&uids[i])&&distinct.insert(uids[i]).second);
 auto cp=snap(n);World clone(df_load(cp.data(),uint32_t(cp.size())),df_destroy);CHECK(clone&&snap(clone.get())==cp);
 CHECK(acquire_shared_group(n,2)==-2);
 for(int i=1;i<8;++i){
  int t=stage591_targets[i],replacement=t-1;
  cp=snap(n);auto j=journal_of(n);
  CHECK(migrate_completed_shared_staging(n,uint32_t(i+1),t+1)==-2&&migrate_completed_shared_staging(n,uint32_t(i+1),t+2)==-2&&snap(n)==cp&&command_equal(journal_of(n),j));
  CHECK(!migrate_completed_shared_staging(n,uint32_t(i+1),replacement)&&!migrate_completed_shared_staging(clone.get(),uint32_t(i+1),replacement)&&stage591_migrated(n,i,uids[i])&&stage591_migrated(clone.get(),i,uids[i])&&snap(n)==snap(clone.get())&&checkpoint(n));
  if(i<7)CHECK(acquire_shared_group(n,2)==-2);
  std::cout<<"Stage591 migrated recipe="<<7+i<<" uid="<<uids[i]<<" old="<<t+1<<" repair="<<replacement<<"\n";
 }
 CHECK(!acquire_shared_group(n,2)&&!acquire_shared_group(clone.get(),2)&&!df_activate_construction_project(n,2)&&!df_activate_construction_project(clone.get(),2));
 int z=n->dwarves[0].z;
 for(int i=0;i<7;++i)CHECK(!df_supply_structural_item(n,4,1+i%4,1+i/4,z)&&!df_supply_structural_item(clone.get(),4,1+i%4,1+i/4,z));
 auto peers_built=[&](DFWorld* q){for(int i=1;i<8;++i)if(!stage584_built(q,stage591_targets[i]+2,7))return false;return true;};
 for(int t=0;t<500&&!peers_built(n);++t)CHECK(!df_step(n,1)&&!df_step(clone.get(),1)&&stage584_clean(n)&&snap(n)==snap(clone.get()));
 CHECK(peers_built(n)&&!df_complete_construction_project(n,2)&&!df_complete_construction_project(clone.get(),2));
 std::array<int,8> peerUids{};
 for(int i=1;i<8;++i)CHECK(stage584_built(n,stage591_targets[i]+2,7,&peerUids[i])&&distinct.insert(peerUids[i]).second);
 CHECK(distinct.size()==15&&n->items.size()==15&&checkpoint(n));
 // Ordinary public terrain edits destroy each original structure while the
 // successor retains the old staging lease. For open surfaces, a temporary
 // solid wall invalidates the surface; excavating it restores the workface.
 // No internal mutation of geometry, items, or provenance is used.
 for(int i=1;i<8;++i){
  int target=stage591_targets[i],r=7+i;auto pos=n->pos(target);
  auto edit=[&](DFWorld* q){
   if(r<=10)return df_remove_stairs(q,pos[0],pos[1],pos[2]);
   if(r==14)return df_fluid_excavate(q,pos[0],pos[1],pos[2]);
   return df_place_wall(q,pos[0],pos[1],pos[2]);
  };
  // Wait only for ordinary worker movement if a surface target is occupied.
  if(r>=11&&r<=13){
   auto occupied=[&](){for(const auto& d:n->dwarves)if(n->index(d.x,d.y,d.z)==target)return true;return false;};
   for(int t=0;t<30&&occupied();++t)CHECK(!df_step(n,1)&&!df_step(clone.get(),1)&&stage584_clean(n)&&snap(n)==snap(clone.get()));
   CHECK(!occupied());
  }
  CHECK(!edit(n)&&!edit(clone.get())&&snap(n)==snap(clone.get()));
  int actualRecipe=0,actualUid=0,status=df_get_construction_provenance(n,pos[0],pos[1],pos[2],&actualRecipe,&actualUid);
  CHECK(status==3&&actualRecipe==r&&actualUid==uids[i]&&n->reconstruction_stage(target)==target-1&&stage584_clean(n)&&checkpoint(n));
  if(r<=10)CHECK(!df_set_reconstruction_enabled(n,pos[0],pos[1],pos[2],1)&&!df_set_reconstruction_enabled(clone.get(),pos[0],pos[1],pos[2],1));
  if(r>=11&&r<=13)CHECK(!df_fluid_excavate(n,pos[0],pos[1],pos[2])&&!df_fluid_excavate(clone.get(),pos[0],pos[1],pos[2]));
  bool pending=false;
  for(int t=0;t<500&&!stage584_built(n,target,r);++t){
   CHECK(!df_step(n,1)&&!df_step(clone.get(),1)&&stage584_clean(n)&&snap(n)==snap(clone.get()));
   if(df_get_construction_provenance(n,pos[0],pos[1],pos[2],&actualRecipe,&actualUid)==4&&!pending){CHECK(actualUid==uids[i]&&checkpoint(n));pending=true;}
   for(int k=1;k<8;++k)CHECK(stage584_built(n,stage591_targets[k]+2,7,&actualUid)&&actualUid==peerUids[k]&&n->sharedStaging->lease(stage591_targets[k]+1)==uint32_t(8+k));
  }
  CHECK(pending&&stage584_built(n,target,r,&actualUid)&&actualUid==uids[i]&&n->explicit_construction_stage(target)==target-1&&n->items.size()==15&&checkpoint(n));
  std::cout<<"Stage591 reconstructed recipe="<<r<<" original_uid="<<actualUid<<" tick="<<n->s.tick<<"\n";
 }
 CHECK(stage584_clean(n)&&snap(n)==snap(clone.get())&&replay_equal(n,origin));
 auto commands=journal_of(n);auto final=snap(n);
 for(auto& cmd:commands)if(cmd.kind==223){cmd.c=1;break;}
 World invalid(df_replay(origin.data(),uint32_t(origin.size()),commands.data(),int(commands.size()),n->s.tick),df_destroy);CHECK(!invalid&&snap(n)==final);
 std::cout<<"PASS Stage591 handover recipes=7 migrations=7 reconstructed=7 successor_walls=7 distinct_kits=15 suffix_replay=PASS malformed_replay=PASS tick="<<n->s.tick<<"\n";return 0;
}
static int stage591_faults(){
 DFConfig cfg{24,24,8,8,42};World world(df_create(&cfg),df_destroy);CHECK(world);CHECK(stage591_setup(world.get()));
 const auto cp=snap(world.get());size_t total=0,failures=0,committed=0;
 auto restore=[&](){return World(df_load(cp.data(),uint32_t(cp.size())),df_destroy);};
 for(int i=1;i<8;++i){
  int target=stage591_targets[i],uid=0;CHECK(stage584_built(world.get(),target,7+i,&uid));
  World control=restore();CHECK(control&&snap(control.get())==cp&&!df_journal_begin(control.get()));
  size_t start=scalar_allocations;int rc=migrate_completed_shared_staging(control.get(),uint32_t(i+1),target-1);size_t count=scalar_allocations-start;
  CHECK(!rc&&count>0&&stage591_migrated(control.get(),i,uid));
  auto expected=snap(control.get());auto expectedJournal=journal_of(control.get());
  size_t rejected=0,success=0;
  for(size_t k=0;k<count;++k){
   World test=restore();CHECK(test&&!df_journal_begin(test.get()));
   arm_lifecycle_fault("typed_completed_migration",long(k));rc=migrate_completed_shared_staging(test.get(),uint32_t(i+1),target-1);disarm_lifecycle_fault();
   if(rc){CHECK(rc==-3&&snap(test.get())==cp&&df_journal_count(test.get())==0&&stage584_clean(test.get()));++rejected;CHECK(!migrate_completed_shared_staging(test.get(),uint32_t(i+1),target-1));}
   else ++success;
   CHECK(snap(test.get())==expected&&command_equal(journal_of(test.get()),expectedJournal)&&stage591_migrated(test.get(),i,uid));
  }
  CHECK(rejected>0&&rejected+success==count&&checkpoint(control.get())&&replay_equal(control.get(),cp));
  total+=count;failures+=rejected;committed+=success;
  std::cout<<"Stage591 faults recipe="<<7+i<<" allocations="<<count<<" rejected="<<rejected<<" committed="<<success<<"\n";
 }
 CHECK(total==failures+committed);
 std::cout<<"PASS Stage591 faults recipes=7 allocations="<<total<<" rejected="<<failures<<" committed="<<committed<<" exhaustive=PASS rollback_retry=PASS\n";return 0;
}
int main(int argc,char** argv){lifecycle_diagnostics();std::cout<<std::unitbuf;std::cerr<<std::unitbuf;std::string mode=argc==2?argv[1]:"";return mode=="setup"?stage591_setup_controls():mode=="handover"?stage591_handover():mode=="faults"?stage591_faults():1;}
