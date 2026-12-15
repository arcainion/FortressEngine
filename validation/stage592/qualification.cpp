#define FE_STAGE584_NO_MAIN
#include "../stage584/qualification.cpp"
static constexpr std::array<int,8> stage592_targets{{2379,2383,2387,2391,2395,2429,2433,2437}};
// The pre-instrumentation Stage591 full fixture, with optional diagnostic
// preflight only. Both branches must reproduce identical recorded state.
// Stack-only boundary trace. Cold mode makes no extra preflight calls,
// allocations, or logging before the operation under test. Failure is
// reported after the command returns, rather than warming derived caches.
struct Stage592Boundary {const char* operation="start";int rc=0;int ordinal=-1;};
static bool stage592_original_setup(DFWorld* n,bool warm,Stage592Boundary& trace){
 auto mark=[&](const char* op,int rc,int ordinal=-1){trace={op,rc,ordinal};return rc==0;};
 if(!mark("journal_begin",df_journal_begin(n)))return false;
 if(!mark("parent_modes",stage584_modes(n)?0:-1))return false;
 if(!mark("enable_shared_staging",enable_shared_staging(n)))return false;
 std::array<SharedGroupSite,8> root{};std::array<SharedGroupSite,7> peer{};
 for(int i=0;i<8;++i)root[i]={stage592_targets[i],stage592_targets[i]+1,7+i};
 for(int i=1;i<8;++i)peer[i-1]={stage592_targets[i]+2,stage592_targets[i]+1,7};
 if(warm){
  for(size_t i=0;i<root.size();++i){auto q=root[i];if(!mark("root_preflight",construction_pair_preflight(n,q.target,q.stage,q.recipe,false,false),int(i)))return false;}
  for(size_t i=0;i<peer.size();++i){auto q=peer[i];if(!mark("peer_preflight",construction_pair_preflight(n,q.target,q.stage,q.recipe,false,false),int(i)))return false;}
 }
 uint32_t a=0,b=0;
 if(!mark("enqueue_root",enqueue_shared_group(n,1,root.data(),root.size(),nullptr,0,&a)))return false;
 if(!mark("root_id",a==1?0:-1))return false;
 if(!mark("enqueue_peer",enqueue_shared_group(n,255,peer.data(),peer.size(),&a,1,&b)))return false;
 if(!mark("peer_id",b==2?0:-1))return false;
 if(!mark("acquire_root",acquire_shared_group(n,a)))return false;
 if(!mark("activate_root",df_activate_construction_project(n,a)))return false;
 int z=n->dwarves[0].z;
 for(int i=0;i<8;++i)if(!mark("supply",df_supply_structural_item(n,4,1+i%4,1+i/4,z),i))return false;
 for(int t=0;t<500;++t){
  bool all=true;for(int i=0;i<8;++i)all&=stage584_built(n,stage592_targets[i],7+i);
  if(all){
   if(!mark("complete_root",df_complete_construction_project(n,a)))return false;
   return mark("completed_audit",stage584_clean(n)?0:-1);
  }
  if(!mark("step",df_step(n,1),t)||!mark("tick_audit",stage584_clean(n)?0:-1,t))return false;
 }
 return mark("root_timeout",-2);
}
static int stage592_repeat(){
 DFConfig cfg{24,24,8,8,42};std::vector<uint8_t> expected;std::vector<DFCommand> expectedJournal;
 int failed=0,cold=0,warmPassed=0;
 for(int i=0;i<6;++i){
  World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();auto origin=snap(n);
  bool warm=i%2!=0;Stage592Boundary trace;
  bool ok=stage592_original_setup(n,warm,trace);
  std::cout<<"Stage592 repeat ordinal="<<i<<" diagnostic_preflight="<<warm<<" setup="<<(ok?"PASS":"FAIL")<<" operation="<<trace.operation<<" rc="<<trace.rc<<" member="<<trace.ordinal<<" tick="<<n->s.tick<<" items="<<n->items.size()<<" projects="<<(n->constructionProjects?n->constructionProjects->records().size():0)<<" requests="<<(n->sharedStaging?n->sharedStaging->records().size():0)<<" workshops="<<n->structuralWorkshops.size()<<"\n";
  if(!ok){
   if(n->sharedStaging)for(const auto& e:n->sharedStaging->records()){
    auto q=e.second;std::cerr<<"Stage592 failure request="<<q.id<<" project="<<q.project<<" target="<<q.target<<" stage="<<q.stage<<" recipe="<<q.recipe<<" state="<<uint32_t(q.state)<<" actual_stage="<<n->explicit_construction_stage(int(q.target))<<"\n";
   }
   ++failed;continue;
  }
  if(n->items.size()!=8||!checkpoint(n)||!replay_equal(n,origin)){
   std::cerr<<"Stage592 checkpoint or replay failure ordinal="<<i<<"\n";++failed;continue;
  }
  auto actual=snap(n);auto j=journal_of(n);
  if(expected.empty()){expected=actual;expectedJournal=j;}
  else if(actual!=expected||!command_equal(j,expectedJournal)){
   std::cerr<<"Stage592 snapshot or journal mismatch ordinal="<<i<<"\n";++failed;continue;
  }
  if(warm)++warmPassed;else ++cold;
 }
 std::cout<<"Stage592 repeat summary cold="<<cold<<"/3 warm="<<warmPassed<<"/3 failures="<<failed<<"\n";
 CHECK(!failed&&cold==3&&warmPassed==3);
 std::cout<<"PASS Stage592 repeat cold=3 diagnostic_preflight=3 identical_snapshot_journal=PASS replay=PASS\n";return 0;
}
static int stage592_arbitration(){
 DFConfig cfg{24,24,8,4,42};World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();auto origin=snap(n);
 CHECK(!origin.empty()&&!df_journal_begin(n)&&stage584_modes(n)&&!enable_shared_staging(n));
 const SharedGroupSite holder[]={{2379,2380,7}},blocked[]={{2381,2380,7},{2383,2384,8}},ready[]={{2385,2384,7}},independent[]={{2391,2392,7}};
 uint32_t a=0,b=0,c=0,d=0;
 CHECK(!enqueue_shared_group(n,1,holder,1,nullptr,0,&a)&&a==1&&!acquire_shared_group(n,a));
 CHECK(!enqueue_shared_group(n,250,blocked,2,nullptr,0,&b)&&b==2&&!enqueue_shared_group(n,1,ready,1,nullptr,0,&c)&&c==3);
 CHECK(!enqueue_shared_group(n,255,independent,1,&b,1,&d)&&d==4);
 auto before=snap(n);auto j=journal_of(n);
 CHECK(acquire_shared_group(n,c)==-2&&next_global_shared_group(n)==c&&acquire_shared_group(n,b,true)==-2&&acquire_shared_group(n,d,true)==-2&&snap(n)==before&&command_equal(journal_of(n),j));
 World clone(df_load(before.data(),uint32_t(before.size())),df_destroy);CHECK(clone&&next_global_shared_group(clone.get())==c);
 arm_lifecycle_fault("global_acquire",0);int rc=acquire_shared_group(n,c,true);disarm_lifecycle_fault();
 CHECK(rc==-3&&snap(n)==before&&command_equal(journal_of(n),j));
 CHECK(!acquire_shared_group(n,c,true)&&!acquire_shared_group(clone.get(),c,true)&&snap(n)==snap(clone.get())&&n->sharedStaging->lease(2384)==4&&next_global_shared_group(n)==0);
 CHECK(!cancel_shared_group(n,a)&&!cancel_shared_group(clone.get(),a)&&next_global_shared_group(n)==0);
 CHECK(!cancel_shared_group(n,c)&&!cancel_shared_group(clone.get(),c)&&next_global_shared_group(n)==b&&next_global_shared_group(clone.get())==b);
 CHECK(!acquire_shared_group(n,b,true)&&!acquire_shared_group(clone.get(),b,true)&&!df_activate_construction_project(n,b)&&!df_activate_construction_project(clone.get(),b));
 int z=n->dwarves[0].z;
 for(int i=0;i<2;++i)CHECK(!df_supply_structural_item(n,4,1+i,1,z)&&!df_supply_structural_item(clone.get(),4,1+i,1,z));
 for(int t=0;t<500&&!(stage584_built(n,2381,7)&&stage584_built(n,2383,8));++t)CHECK(!df_step(n,1)&&!df_step(clone.get(),1)&&stage584_clean(n)&&snap(n)==snap(clone.get()));
 int u=0,v=0;CHECK(stage584_built(n,2381,7,&u)&&stage584_built(n,2383,8,&v)&&u!=v&&(u==1||v==1)&&(u==2||v==2));
 CHECK(!df_complete_construction_project(n,b)&&!df_complete_construction_project(clone.get(),b)&&next_global_shared_group(n)==d);
 CHECK(!acquire_shared_group(n,d,true)&&!acquire_shared_group(clone.get(),d,true)&&!cancel_shared_group(n,d)&&!cancel_shared_group(clone.get(),d)&&snap(n)==snap(clone.get())&&checkpoint(n)&&replay_equal(n,origin));
 auto final=snap(n);auto commands=journal_of(n);bool changed=false;
 for(auto& cmd:commands)if(cmd.kind==229){cmd.a=int32_t(b);changed=true;break;}
 CHECK(changed);World invalid(df_replay(origin.data(),uint32_t(origin.size()),commands.data(),int(commands.size()),n->s.tick),df_destroy);CHECK(!invalid&&snap(n)==final);
 std::cout<<"PASS Stage592 arbitration blocked_head_bypass=PASS dependency=PASS atomic=PASS original_kits=2 checkpoint_replay=PASS invalid_winner=PASS tick="<<n->s.tick<<"\n";return 0;
}
static int stage592_ageing(){
 // The populated structural prerequisite rejects zero-worker worlds.
 // Verify the rejection explicitly and use two workers, with no ticks
 // advanced, for the admission-ordinal ageing test.
 DFConfig empty{16,16,8,0,42};World unsupported(df_create(&empty),df_destroy);CHECK(unsupported);
 auto emptyBefore=snap(unsupported.get());
 CHECK(df_enable_populated_structural(unsupported.get())==-2&&snap(unsupported.get())==emptyBefore);
 DFConfig cfg{16,16,8,2,42};World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();auto origin=snap(n);
 CHECK(!origin.empty()&&!df_journal_begin(n)&&stage584_modes(n)&&!enable_shared_staging(n));
 int z=n->dwarves[0].z;CHECK(n->s.tick==0);
 const SharedGroupSite old[]={{n->index(7,7,z),n->index(8,7,z),7}},fresh[]={{n->index(9,7,z),n->index(8,7,z),7}},history[]={{n->index(5,11,z),n->index(6,11,z),7}};
 uint32_t id=0;
 CHECK(!enqueue_shared_group(n,0,old,1,nullptr,0,&id)&&id==1);
 // Before saturation, high-priority fresh requests still win. Cancel
 // 254 distinct historical projects without changing the old request.
 CHECK(!enqueue_shared_group(n,255,fresh,1,nullptr,0,&id)&&id==2&&next_global_shared_group(n)==2&&!cancel_shared_group(n,2));
 for(uint32_t k=3;k<=255;++k){
  CHECK(!enqueue_shared_group(n,1,history,1,nullptr,0,&id)&&id==k&&!cancel_shared_group(n,k));
 }
 CHECK(!enqueue_shared_group(n,255,fresh,1,nullptr,0,&id)&&id==256&&n->constructionProjects->next_id()==257);
 auto cp=snap(n);auto j=journal_of(n);uint32_t bad=999;
 CHECK(enqueue_shared_group(n,255,history,1,nullptr,0,&bad)==-2&&bad==999&&snap(n)==cp&&command_equal(journal_of(n),j));
 CHECK(next_global_shared_group(n)==1&&acquire_shared_group(n,256,true)==-2&&snap(n)==cp);
 World clone(df_load(cp.data(),uint32_t(cp.size())),df_destroy);CHECK(clone&&next_global_shared_group(clone.get())==1&&snap(clone.get())==cp);
 CHECK(!acquire_shared_group(n,1,true)&&!acquire_shared_group(clone.get(),1,true)&&next_global_shared_group(n)==0);
 CHECK(!cancel_shared_group(n,1)&&!cancel_shared_group(clone.get(),1)&&next_global_shared_group(n)==256);
 CHECK(!acquire_shared_group(n,256,true)&&!acquire_shared_group(clone.get(),256,true)&&!cancel_shared_group(n,256)&&!cancel_shared_group(clone.get(),256));
 CHECK(n->s.tick==0&&n->sharedStaging->records().size()==256&&n->structuralWorkshops.empty()&&next_global_shared_group(n)==0&&stage584_clean(n)&&snap(n)==snap(clone.get())&&checkpoint(n)&&replay_equal(n,origin));
 std::cout<<"PASS Stage592 ageing historical_projects=256 capped_age=255 older_tie=PASS overflow=PASS checkpoint_replay=PASS\n";return 0;
}
// Independent global acquisition rollback sweep. A higher-priority
// group needs a held tile; its remaining tile is contested by the
// globally feasible two-member mixed-recipe group.
static int stage592_faults(){
 DFConfig cfg{24,24,8,4,42};World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();
 CHECK(stage584_modes(n)&&!enable_shared_staging(n));
 const SharedGroupSite holder[]={{2379,2380,7}},blocked[]={{2381,2380,7},{2383,2384,8}},ready[]={{2385,2384,7},{2395,2396,11}};
 uint32_t a=0,b=0,c=0;
 CHECK(!enqueue_shared_group(n,1,holder,1,nullptr,0,&a)&&a==1&&!acquire_shared_group(n,a));
 CHECK(!enqueue_shared_group(n,250,blocked,2,nullptr,0,&b)&&b==2&&!enqueue_shared_group(n,1,ready,2,nullptr,0,&c)&&c==3);
 auto cp=snap(n);CHECK(!cp.empty()&&next_global_shared_group(n)==c);
 auto restore=[&](){return World(df_load(cp.data(),uint32_t(cp.size())),df_destroy);};
 World control=restore();CHECK(control&&snap(control.get())==cp&&!df_journal_begin(control.get()));
 CHECK(control->direct_infrastructure_proof(2395,11)&&control->infrastructure_supported(2395,11));
 // Measure on another cold restore, not a diagnostic-warmed support cache.
 World selection=restore();CHECK(selection&&snap(selection.get())==cp);
 size_t queryStart=scalar_allocations;uint32_t selected=next_global_shared_group(selection.get());size_t queryAllocations=scalar_allocations-queryStart;
 CHECK(selected==c&&queryAllocations==0&&snap(selection.get())==cp);
 std::cout<<"Stage592 cold_global_selection winner="<<selected<<" scalar_allocations="<<queryAllocations<<"\n";
 selection.reset();
 // Control must also be cold, so the sweep measures the same state as
 // each injected trial, not the preceding reference proof comparison.
 control=restore();CHECK(control&&snap(control.get())==cp&&!df_journal_begin(control.get()));
 size_t start=scalar_allocations;int rc=acquire_shared_group(control.get(),c,true);size_t count=scalar_allocations-start;
 std::cout<<"Stage592 measured_global_acquisition allocations="<<count<<"\n";
 CHECK(!rc&&count>0&&stage584_clean(control.get())&&control->structuralWorkshops.size()==3&&control->sharedStaging->lease(2384)==4&&control->sharedStaging->lease(2396)==5);
 auto expected=snap(control.get());auto expectedJournal=journal_of(control.get());
 CHECK(expectedJournal.size()==1&&expectedJournal[0].kind==229&&expectedJournal[0].a==int32_t(c));
 size_t rejected=0,committed=0;
 for(size_t k=0;k<count;++k){
  World test=restore();CHECK(test&&snap(test.get())==cp&&!df_journal_begin(test.get()));
  arm_lifecycle_fault("global_group_acquisition",long(k));rc=acquire_shared_group(test.get(),c,true);disarm_lifecycle_fault();
  if(rc){
   CHECK(rc==-3&&snap(test.get())==cp&&df_journal_count(test.get())==0&&stage584_clean(test.get())&&next_global_shared_group(test.get())==c);
   ++rejected;CHECK(!acquire_shared_group(test.get(),c,true));
  }else ++committed;
  CHECK(snap(test.get())==expected&&command_equal(journal_of(test.get()),expectedJournal)&&stage584_clean(test.get()));
 }
 CHECK(rejected>0&&rejected+committed==count&&checkpoint(control.get())&&replay_equal(control.get(),cp));
 std::cout<<"PASS Stage592 faults allocations="<<count<<" rejected="<<rejected<<" committed="<<committed<<" two_member_global_rollback=PASS replay=PASS\n";return 0;
}
int main(int argc,char** argv){
 lifecycle_diagnostics();std::cout<<std::unitbuf;std::cerr<<std::unitbuf;
 std::string mode=argc==2?argv[1]:"";return mode=="repeat"?stage592_repeat():mode=="arbitration"?stage592_arbitration():mode=="ageing"?stage592_ageing():mode=="faults"?stage592_faults():1;
}
