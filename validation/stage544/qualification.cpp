#define FE_STAGE542_NO_MAIN
#include "../stage542/qualification.cpp"

template<class Edit> static int group_faults(DFWorld* n,Edit apply,const char* name,size_t expectedCommands,bool exhaustive=false){
 auto cp=snap(n);CHECK(!cp.empty());
 World control(df_load(cp.data(),uint32_t(cp.size())),df_destroy);CHECK(control&&!df_journal_begin(control.get()));
 size_t base=scalar_allocations;CHECK(!apply(control.get()));size_t alloc=scalar_allocations-base;
 auto expected=snap(control.get());auto j=journal_of(control.get());CHECK(!expected.empty()&&alloc>8&&j.size()==expectedCommands&&!df_audit_logistics(control.get()));
 std::set<size_t> points;
 for(size_t i=0;i<std::min<size_t>(16,alloc);++i)points.insert(i);
 for(size_t i=1;i<=std::min<size_t>(24,alloc);++i)points.insert(alloc-i);
 for(size_t i=1;i<16;++i)points.insert(alloc*i/16);
 if(exhaustive)for(size_t i=0;i<alloc;++i)points.insert(i);
 unsigned rejected=0;
 for(auto k:points){
  World q(df_load(cp.data(),uint32_t(cp.size())),df_destroy);CHECK(q&&!df_journal_begin(q.get()));
  arm_lifecycle_fault(name,long(k));int rc=apply(q.get());disarm_lifecycle_fault();
  if(rc){CHECK(rc==-3&&snap(q.get())==cp&&df_journal_count(q.get())==0&&!df_audit_logistics(q.get()));++rejected;CHECK(!apply(q.get()));}
  CHECK(snap(q.get())==expected&&command_equal(j,journal_of(q.get()))&&!df_audit_logistics(q.get()));
 }
 CHECK(rejected>=8);
 World replay(df_replay(cp.data(),uint32_t(cp.size()),j.data(),int(j.size()),n->s.tick),df_destroy);
 CHECK(replay&&snap(replay.get())==expected);
 std::cout<<"GROUP_FAULTS case="<<name<<" allocations="<<alloc<<" sampled="<<points.size()<<" rejected="<<rejected<<" rollback=PASS retry=PASS replay=PASS\n";return 0;
}
static int group_cancel(bool exhaustive=false){
 DFConfig cfg{16,16,8,3,42};World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();auto origin=snap(n);
 CHECK(!origin.empty()&&!df_journal_begin(n)&&modes(n)&&!df_enable_structural_history(n));
 int z=n->dwarves[0].z,a=n->index(5,5,z),b=n->index(10,5,z),sa=n->index(5,6,z),sb=n->index(10,6,z);
 CHECK(!df_designate_structural_wall(n,5,5,z,4)&&!df_designate_structural_wall(n,10,5,z,4));
 CHECK(!df_supply_structural_item(n,4,1,1,z)&&!df_supply_structural_item(n,4,2,1,z));
 int ia=-1,ib=-1;
 for(int t=0;t<300;++t){
  CHECK(!df_step(n,1)&&!df_audit_logistics(n));ia=ib=-1;
  for(int i=0;i<int(n->items.size());++i){const auto& v=n->items[i];if(v.state==2){if(v.destination==sa)ia=i;if(v.destination==sb)ib=i;}}
  if(ia>=0&&ib>=0)break;
 }
 CHECK(ia>=0&&ib>=0&&ia!=ib&&n->items[ia].worker!=n->items[ib].worker);
 int targets[2]={a,b};auto cp=snap(n);auto j=journal_of(n);
 int duplicates[2]={a,a},absent[2]={a,n->index(0,0,z)},invalid[2]={a,-1};
 forbid_alloc=true;int rd=abandon_construction_group(n,duplicates,2),ra=abandon_construction_group(n,absent,2),ri=abandon_construction_group(n,invalid,2);forbid_alloc=false;
 CHECK(rd==-1&&ra==-2&&ri==-1&&snap(n)==cp&&command_equal(j,journal_of(n)));
 auto apply=[&](DFWorld* q){return abandon_construction_group(q,targets,2);};
 CHECK(!group_faults(n,apply,"two_carried_projects",2,exhaustive));
 World sequential(df_load(cp.data(),uint32_t(cp.size())),df_destroy);CHECK(sequential&&!df_journal_begin(sequential.get()));
 CHECK(!edit(sequential.get(),a,false)&&!edit(sequential.get(),b,false));
 int pa=n->items[ia].tile,pb=n->items[ib].tile;
 CHECK(!apply(n)&&snap(n)==snap(sequential.get())&&released_site(n,a,sa)&&released_site(n,b,sb));
 CHECK(n->items[ia].state==0&&n->items[ib].state==0&&n->items[ia].tile==pa&&n->items[ib].tile==pb&&!n->items[ia].worker&&!n->items[ib].worker);
 auto after=journal_of(n);CHECK(after.size()==j.size()+2&&after[after.size()-2].kind==127&&after.back().kind==127&&after[after.size()-2].a==a&&after.back().a==b&&after.back().tick==after[after.size()-2].tick);
 CHECK(!df_designate_structural_wall(n,5,5,z,4)&&!df_designate_structural_wall(n,10,5,z,4));
 int r1=0,r2=0,u1=0,u2=0;
 for(int t=0;t<500;++t){if(df_get_construction_provenance(n,5,5,z,&r1,&u1)==2&&df_get_construction_provenance(n,10,5,z,&r2,&u2)==2)break;CHECK(!df_step(n,1)&&!df_audit_logistics(n));}
 CHECK(r1==7&&r2==7&&u1!=u2&&std::set<int>({u1,u2})==std::set<int>({1,2})&&n->items.size()==2);
 CHECK(checkpoint(n)&&replay_equal(n,origin)&&paged_exact(n));
 std::cout<<"GROUP_CANCEL two_carriers=PASS invalid_groups=3 rollback=PASS ordered_legacy_commands=2 uid_set=PASS tick="<<n->s.tick<<"\n";return 0;
}
static int suppress_active_floor(bool exhaustive=false){
 DFConfig cfg{8,8,8,3,42};World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();auto origin=snap(n);CHECK(!origin.empty()&&!df_journal_begin(n)&&modes(n)&&!df_enable_structural_history(n));
 int z=n->dwarves[0].z,x=1,y=1,a=n->index(x,y,z);
 CHECK(!df_designate_structural_infrastructure(n,x,y,z,4,1)&&!df_supply_structural_item(n,4,0,0,z)&&wait_built(n,x,y,z,11,1)&&reserve_recovery_storage(n,z,16));
 for(int i=0;i<7;++i)CHECK(!df_supply_structural_item(n,7,x,y,z));
 int tile=-1,uid=0;uint64_t excess=0;CHECK(get(n,tile,uid,excess)&&tile==a&&uid==1&&excess>0&&!df_apply_structural_overload(n,tile,uid));
 int stage=n->reconstruction_stage(a);
 auto active=[&](){return state(n,x,y,z,4,11,1)&&n->pendingInfrastructureRepair.count(a)&&n->items[0].state==2&&n->items[0].destination==stage;};
 for(int t=0;t<500&&!active();++t)CHECK(!df_step(n,1)&&!df_audit_logistics(n));
 CHECK(active());int physical=n->items[0].tile;auto tick=n->s.tick;
 auto apply=[&](DFWorld* q){return df_set_reconstruction_enabled(q,x,y,z,0);};
 CHECK(!group_faults(n,apply,"carried_floor_repair_suppression",1,exhaustive));
 CHECK(!apply(n)&&state(n,x,y,z,3,11,1)&&!n->pendingInfrastructureRepair.count(a)&&n->surfaceKits.at(a)==0&&n->destroyedSurfaces.count(a));
 CHECK(n->items[0].tile==physical&&!n->items[0].worker&&n->items[0].destination==-1&&(n->items[0].state==0||n->items[0].state==3));
 int enabled=-1;CHECK(!df_get_reconstruction_enabled(n,x,y,z,&enabled)&&enabled==0&&checkpoint(n)&&replay_equal(n,origin));
 for(int t=0;t<20;++t)CHECK(!df_step(n,1)&&!df_audit_logistics(n)&&state(n,x,y,z,3,11,1));
 CHECK(!df_set_reconstruction_enabled(n,x,y,z,1)&&wait_built(n,x,y,z,11,1));
 CHECK(n->items.size()==8&&checkpoint(n)&&replay_equal(n,origin)&&paged_exact(n));
 std::cout<<"ACTIVE_SUPPRESSION tick="<<tick<<" original_floor_uid=1 stable_disabled_ticks=20 resumed=PASS replay=PASS final_tick="<<n->s.tick<<"\n";return 0;
}
static int maximum_active(){
 DFConfig cfg{256,256,64,3,42};World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();CHECK(modes(n)&&!df_enable_structural_history(n));
 int x=5,y=5,z=n->dwarves[0].z,a=n->index(x,y,z),stage=n->index(x,y+1,z);
 CHECK(!df_designate_structural_wall(n,x,y,z,4)&&!df_supply_structural_item(n,4,0,0,z));
 for(int t=0;t<300&&n->items[0].state!=2;++t)CHECK(!df_step(n,1)&&!df_audit_logistics(n));
 CHECK(n->items[0].state==2&&n->items[0].destination==stage);
 auto origin=snap(n);CHECK(!origin.empty()&&!df_journal_begin(n));
 int physical=n->items[0].tile;arm_lifecycle_fault("maximum_carried",0);int rc=edit(n,a,false);disarm_lifecycle_fault();
 CHECK(rc==-3&&snap(n)==origin&&df_journal_count(n)==0);
 auto pre=peak_rss();auto start=std::chrono::steady_clock::now();auto alloc=scalar_allocations;
 CHECK(!edit(n,a,false));auto cancelMs=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();auto cancelAlloc=scalar_allocations-alloc;auto cancelPeak=peak_rss();
 CHECK(released_site(n,a,stage)&&n->items[0].uid==1&&n->items[0].tile==physical&&!n->items[0].worker&&n->items[0].state==0);
 CHECK(!df_designate_structural_wall(n,x,y,z,4)&&wait_built(n,x,y,z,7,1)&&!df_designate_structural_stockpile(n,x-1,y,z));
 {
  auto before=snap(n);int j=df_journal_count(n);arm_lifecycle_fault("maximum_live_demolition",0);rc=edit(n,a,true);disarm_lifecycle_fault();
  CHECK(rc==-3&&snap(n)==before&&df_journal_count(n)==j);
 }
 auto preDemolish=peak_rss();start=std::chrono::steady_clock::now();alloc=scalar_allocations;
 CHECK(!edit(n,a,true));auto demolitionMs=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();auto demolitionAlloc=scalar_allocations-alloc;auto demolitionPeak=peak_rss();
 CHECK(released_site(n,a,stage)&&!n->solid(a)&&n->items[0].uid==1&&n->items[0].state!=4);
 for(int t=0;t<300&&n->items[0].state!=3;++t)CHECK(!df_step(n,1)&&!df_audit_logistics(n));
 CHECK(n->items[0].state==3&&n->items.size()==1);
 auto j=journal_of(n);auto final=snap(n);auto end=n->s.tick;CHECK(!final.empty());w.reset();
 World replay(df_replay(origin.data(),uint32_t(origin.size()),j.data(),int(j.size()),end),df_destroy);CHECK(replay&&snap(replay.get())==final&&!df_audit_logistics(replay.get()));
 std::cout<<"MAX_ACTIVE_LIFECYCLE cells="<<replay->tiles.size()<<" cancel_ms="<<cancelMs<<" cancel_allocations="<<cancelAlloc<<" cancel_pre_peak="<<pre<<" cancel_post_peak="<<cancelPeak<<" demolition_ms="<<demolitionMs<<" demolition_allocations="<<demolitionAlloc<<" demolition_pre_peak="<<preDemolish<<" demolition_post_peak="<<demolitionPeak<<" process_peak_bytes="<<peak_rss()<<" original_kit=PASS rollback=PASS replay=PASS tick="<<end<<"\n";return 0;
}
#ifndef FE_STAGE544_NO_MAIN
int main(int argc,char** argv){
 lifecycle_diagnostics();std::cout<<std::unitbuf;std::cerr<<std::unitbuf;std::string mode=argc>1?argv[1]:"group";
 int rc=mode=="group"?group_cancel():mode=="suppression"?suppress_active_floor():mode=="maximum_active"?maximum_active():1;
 if(!rc)std::cout<<"PASS Stage544 "<<mode<<'\n';return rc;
}

#endif
