#define FE_STAGE584_NO_MAIN
#include "../stage584/qualification.cpp"
static constexpr std::array<int,8> stage592_targets{{2379,2383,2387,2391,2395,2429,2433,2437}};
// The pre-instrumentation Stage591 full fixture, with optional diagnostic
// preflight only. Both branches must reproduce identical recorded state.
static bool stage592_original_setup(DFWorld* n,bool warm){
 if(df_journal_begin(n)||!stage584_modes(n)||!enable_shared_staging(n))return false;
 std::array<SharedGroupSite,8> root{};std::array<SharedGroupSite,7> peer{};
 for(int i=0;i<8;++i)root[i]={stage592_targets[i],stage592_targets[i]+1,7+i};
 for(int i=1;i<8;++i)peer[i-1]={stage592_targets[i]+2,stage592_targets[i]+1,7};
 if(warm){
  for(auto q:root)if(construction_pair_preflight(n,q.target,q.stage,q.recipe,false,false))return false;
  for(auto q:peer)if(construction_pair_preflight(n,q.target,q.stage,q.recipe,false,false))return false;
 }
 uint32_t a=0,b=0;
 if(enqueue_shared_group(n,1,root.data(),root.size(),nullptr,0,&a)||a!=1||enqueue_shared_group(n,255,peer.data(),peer.size(),&a,1,&b)||b!=2||acquire_shared_group(n,a)||df_activate_construction_project(n,a))return false;
 int z=n->dwarves[0].z;
 for(int i=0;i<8;++i)if(df_supply_structural_item(n,4,1+i%4,1+i/4,z))return false;
 for(int t=0;t<500;++t){
  bool all=true;for(int i=0;i<8;++i)all&=stage584_built(n,stage592_targets[i],7+i);
  if(all)return !df_complete_construction_project(n,a)&&stage584_clean(n);
  if(df_step(n,1)||!stage584_clean(n))return false;
 }
 return false;
}
static int stage592_repeat(){
 DFConfig cfg{24,24,8,8,42};std::vector<uint8_t> expected;std::vector<DFCommand> expectedJournal;
 for(int i=0;i<6;++i){
  World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();auto origin=snap(n);
  bool warm=i%2!=0;
  bool ok=stage592_original_setup(n,warm);
  std::cout<<"Stage592 repeat ordinal="<<i<<" diagnostic_preflight="<<warm<<" setup="<<(ok?"PASS":"FAIL")<<" tick="<<n->s.tick<<"\n";
  CHECK(ok&&n->items.size()==8&&checkpoint(n)&&replay_equal(n,origin));
  auto actual=snap(n);auto j=journal_of(n);
  if(!i){expected=actual;expectedJournal=j;}
  else CHECK(actual==expected&&command_equal(j,expectedJournal));
 }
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
 DFConfig cfg{16,16,8,0,42};World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();auto origin=snap(n);
 CHECK(!origin.empty()&&!df_journal_begin(n)&&stage584_modes(n)&&!enable_shared_staging(n));
 int z=4;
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
 CHECK(n->sharedStaging->records().size()==256&&n->structuralWorkshops.empty()&&next_global_shared_group(n)==0&&stage584_clean(n)&&snap(n)==snap(clone.get())&&checkpoint(n)&&replay_equal(n,origin));
 std::cout<<"PASS Stage592 ageing historical_projects=256 capped_age=255 older_tie=PASS overflow=PASS checkpoint_replay=PASS\n";return 0;
}
int main(int argc,char** argv){
 lifecycle_diagnostics();std::cout<<std::unitbuf;std::cerr<<std::unitbuf;
 std::string mode=argc==2?argv[1]:"";return mode=="repeat"?stage592_repeat():mode=="arbitration"?stage592_arbitration():mode=="ageing"?stage592_ageing():1;
}
