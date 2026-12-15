#define FE_STAGE584_NO_MAIN
#include "../stage584/qualification.cpp"
static int stage589_typed(){
 DFConfig cfg{24,24,8,8,42};World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();auto origin=snap(n);
 CHECK(!origin.empty()&&!df_journal_begin(n)&&stage584_modes(n)&&!enable_shared_staging(n));
 const std::array<int,8> targets{{2379,2383,2387,2391,2395,2429,2433,2437}};
 std::array<SharedGroupSite,8> root{};for(int i=0;i<8;++i)root[7-i]={targets[i],targets[i]+1,7+i};
 const SharedGroupSite child[]={{2427,2428,7},{2381,2380,7}};
 uint32_t first=0,second=0;
 CHECK(!enqueue_shared_group(n,1,root.data(),root.size(),nullptr,0,&first)&&first==1);
 CHECK(!enqueue_shared_group(n,255,child,2,&first,1,&second)&&second==2);
 CHECK(n->sharedStaging->records().size()==10&&n->sharedStaging->find(9)->project==2&&n->constructionProjects->find(1)->recipe_at(7)==14&&n->structuralWorkshops.empty());
 auto before=snap(n);auto journal=journal_of(n);
 CHECK(acquire_shared_group(n,2)==-2&&acquire_shared_staging(n,1)==-2&&cancel_shared_staging(n,1)==-2&&df_activate_construction_project(n,1)==-2&&snap(n)==before&&command_equal(journal_of(n),journal));
 CHECK(checkpoint(n)&&!acquire_shared_group(n,1)&&n->structuralWorkshops.size()==8&&stage584_clean(n)&&!df_activate_construction_project(n,1));
 int z=n->dwarves[0].z;for(int i=0;i<8;++i)CHECK(!df_supply_structural_item(n,4,1+i%4,1+i/4,z));
 bool partial=false;int done=0;
 for(int t=0;t<1000;++t){
  CHECK(!df_step(n,1)&&stage584_clean(n));done=0;
  for(int i=0;i<8;++i)done+=stage584_built(n,targets[i],7+i);
  if(done==8)break;
  if(done>0&&!partial){auto cp=snap(n);auto j=journal_of(n);CHECK(df_complete_construction_project(n,1)==-2&&cancel_shared_group(n,1)==-2&&acquire_shared_group(n,2)==-2&&snap(n)==cp&&command_equal(journal_of(n),j)&&checkpoint(n));partial=true;}
 }
 CHECK(done==8&&partial&&!df_complete_construction_project(n,1)&&acquire_shared_group(n,2)==-2);
 int uid=0;CHECK(stage584_built(n,targets[0],7,&uid));const int firstUid=uid;
 CHECK(!migrate_completed_shared_staging(n,1,2378)&&n->sharedStaging->next_ready(2380)==9&&stage584_built(n,targets[0],7,&uid)&&uid==firstUid);
 auto cp=snap(n);World clone(df_load(cp.data(),uint32_t(cp.size())),df_destroy);CHECK(clone&&snap(clone.get())==cp);
 CHECK(!acquire_shared_group(n,2)&&!acquire_shared_group(clone.get(),2)&&!df_activate_construction_project(n,2)&&!df_activate_construction_project(clone.get(),2));
 for(int i=0;i<2;++i)CHECK(!df_supply_structural_item(n,4,1+i,1,z)&&!df_supply_structural_item(clone.get(),4,1+i,1,z));
 for(int t=0;t<500&&!(stage584_built(n,2381,7)&&stage584_built(n,2427,7));++t)CHECK(!df_step(n,1)&&!df_step(clone.get(),1)&&stage584_clean(n)&&snap(n)==snap(clone.get()));
 CHECK(stage584_built(n,2381,7)&&stage584_built(n,2427,7)&&!df_complete_construction_project(n,2)&&!df_complete_construction_project(clone.get(),2));
 std::set<int> uids;for(int i=0;i<8;++i)CHECK(stage584_built(n,targets[i],7+i,&uid)&&uids.insert(uid).second);
 for(auto q:child)CHECK(stage584_built(n,q.target,q.recipe,&uid)&&uids.insert(uid).second);
 CHECK(uids.size()==10&&n->items.size()==10&&snap(n)==snap(clone.get())&&stage584_clean(n)&&checkpoint(n)&&replay_equal(n,origin));
 auto final=snap(n);auto commands=journal_of(n);
 for(auto& cmd:commands)if(cmd.kind==225){cmd.c=15;break;}
 World invalid(df_replay(origin.data(),uint32_t(origin.size()),commands.data(),int(commands.size()),n->s.tick),df_destroy);CHECK(!invalid&&snap(n)==final);
 std::cout<<"PASS Stage589 typed recipes=8 members=10 dependency_bypass=PASS partial_completion=PASS atomic_acquisition=PASS wall_migration=PASS replay=PASS malformed=PASS tick="<<n->s.tick<<"\n";return 0;
}
static int stage589_cancel(){
 DFConfig cfg{24,24,8,4,42};World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();auto origin=snap(n);
 CHECK(!origin.empty()&&!df_journal_begin(n)&&stage584_modes(n)&&!enable_shared_staging(n));
 const SharedGroupSite first[]={{2379,2380,7},{2383,2384,8}},second[]={{2385,2384,7},{2381,2380,7}},overlap[]={{2391,2392,7},{2393,2392,7}};
 uint32_t a=0,b=0,bad=999;
 CHECK(!enqueue_shared_group(n,1,first,2,nullptr,0,&a)&&a==1&&!enqueue_shared_group(n,10,second,2,nullptr,0,&b)&&b==2);
 auto cp=snap(n);auto journal=journal_of(n);
 CHECK(enqueue_shared_group(n,1,overlap,2,nullptr,0,&bad)==-1&&bad==999&&acquire_shared_group(n,a)==-2&&n->structuralWorkshops.empty()&&snap(n)==cp&&command_equal(journal_of(n),journal));
 arm_lifecycle_fault("shared_group_acquire",0);int rc=acquire_shared_group(n,b);disarm_lifecycle_fault();
 CHECK(rc==-3&&snap(n)==cp&&command_equal(journal_of(n),journal)&&stage584_clean(n));
 CHECK(!acquire_shared_group(n,b)&&n->structuralWorkshops.size()==2&&acquire_shared_group(n,a)==-2&&!df_activate_construction_project(n,b));
 int z=n->dwarves[0].z;CHECK(!df_supply_structural_item(n,4,1,1,z));
 for(int t=0;t<300&&!stage584_held(n,0);++t)CHECK(!df_step(n,1)&&stage584_clean(n));
 CHECK(n->items.size()==1&&stage584_held(n,0));
 cp=snap(n);journal=journal_of(n);World clone(df_load(cp.data(),uint32_t(cp.size())),df_destroy);CHECK(clone&&snap(clone.get())==cp);
 arm_lifecycle_fault("shared_group_cancel",0);rc=cancel_shared_group(n,b);disarm_lifecycle_fault();
 CHECK(rc==-3&&snap(n)==cp&&command_equal(journal_of(n),journal));
 CHECK(!cancel_shared_group(n,b)&&!cancel_shared_group(clone.get(),b)&&snap(n)==snap(clone.get())&&n->structuralWorkshops.empty()&&n->items[0].uid==1&&n->items[0].state==0);
 CHECK(!acquire_shared_group(n,a)&&!acquire_shared_group(clone.get(),a)&&!df_activate_construction_project(n,a)&&!df_activate_construction_project(clone.get(),a));
 CHECK(!df_supply_structural_item(n,4,2,1,z)&&!df_supply_structural_item(clone.get(),4,2,1,z));
 for(int t=0;t<500&&!(stage584_built(n,2379,7)&&stage584_built(n,2383,8));++t)CHECK(!df_step(n,1)&&!df_step(clone.get(),1)&&stage584_clean(n)&&snap(n)==snap(clone.get()));
 int u=0,v=0;CHECK(stage584_built(n,2379,7,&u)&&stage584_built(n,2383,8,&v)&&u!=v&&(u==1||v==1)&&(u==2||v==2));
 CHECK(!df_complete_construction_project(n,a)&&!df_complete_construction_project(clone.get(),a)&&snap(n)==snap(clone.get())&&checkpoint(n)&&replay_equal(n,origin));
 std::cout<<"PASS Stage589 cancel cross_order=PASS rollback=PASS group_release=PASS exact_uids=PASS replay=PASS tick="<<n->s.tick<<"\n";return 0;
}
int main(int argc,char** argv){lifecycle_diagnostics();std::cout<<std::unitbuf;std::cerr<<std::unitbuf;std::string mode=argc==2?argv[1]:"";return mode=="typed"?stage589_typed():mode=="cancel"?stage589_cancel():1;}
