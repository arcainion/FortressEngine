#define FE_STAGE542_NO_MAIN
#include "../stage542/qualification.cpp"

static int competing_cancellation(){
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
 auto retained=n->items[ib];int worker=retained.worker;int ua=n->public_id(ia),ub=n->public_id(ib),physical=n->items[ia].tile;
 CHECK(!lifecycle_faults(n,a,false,"competing_carriers"));
 CHECK(!edit(n,a,false)&&released_site(n,a,sa)&&state(n,10,5,z,1,7,0));
 CHECK(n->items[ia].state==0&&!n->items[ia].worker&&n->items[ia].destination==-1&&n->items[ia].tile==physical);
 CHECK(n->items[ib].state==retained.state&&n->items[ib].worker==worker&&n->items[ib].tile==retained.tile&&n->items[ib].destination==sb&&n->hauling[worker-1]==ib);
 auto cp=snap(n);World clone(df_load(cp.data(),uint32_t(cp.size())),df_destroy);CHECK(clone&&snap(clone.get())==cp);
 for(auto q:{n,clone.get()})CHECK(!df_designate_structural_wall(q,5,5,z,4));
 for(int t=0;t<500&&!(state(n,5,5,z,2,7,ua)&&state(n,10,5,z,2,7,ub));++t)CHECK(!df_step(n,1)&&!df_step(clone.get(),1)&&!df_audit_logistics(n)&&snap(n)==snap(clone.get()));
 CHECK(state(n,5,5,z,2,7,ua)&&state(n,10,5,z,2,7,ub)&&n->items.size()==2&&checkpoint(n)&&replay_equal(n,origin)&&paged_exact(n));
 std::cout<<"COMPETING_CANCEL distinct_carriers=2 unaffected_reservation=PASS original_uids="<<ua<<","<<ub<<" replay=PASS tick="<<n->s.tick<<"\n";return 0;
}
static int scheduled_cancel(){
 DFConfig cfg{16,16,8,2,42};World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();auto origin=snap(n);
 CHECK(!origin.empty()&&!df_journal_begin(n)&&modes(n)&&!df_enable_structural_history(n)&&!df_enable_scheduled_demolition(n));
 int x=7,y=7,z=n->dwarves[0].z,a=n->index(x,y,z),stage=n->index(x+1,y,z);
 CHECK(!df_designate_structural_wall(n,x,y,z,2)&&!df_supply_structural_item(n,4,1,1,z)&&wait_built(n,x,y,z,7,1));
 CHECK(!df_designate_structural_stockpile(n,x-1,y,z)&&!df_queue_structural_demolition(n,x,y,z));
 auto progress=[&](int p){DFDemolitionJob d{};return df_copy_demolition_jobs(n,&d,1)==1&&d.uid==1&&d.worker&&d.progress==unsigned(p);};
 for(int t=0;t<150&&!progress(2);++t)CHECK(!df_step(n,1)&&!df_audit_logistics(n));
 CHECK(progress(2));auto cancelTick=n->s.tick;auto cp=snap(n);
 // Exercise command132 journal allocation boundary on a fresh restored world.
 World probe(df_load(cp.data(),uint32_t(cp.size())),df_destroy);CHECK(probe&&!df_journal_begin(probe.get()));
 arm_lifecycle_fault("scheduled_cancel",0);int rc=df_cancel_structural_demolition(probe.get(),x,y,z);disarm_lifecycle_fault();
 if(rc){CHECK(rc==-3&&snap(probe.get())==cp&&df_journal_count(probe.get())==0);CHECK(!df_cancel_structural_demolition(probe.get(),x,y,z));}
 CHECK(df_journal_count(probe.get())==1&&df_copy_demolition_jobs(probe.get(),nullptr,0)==0&&state(probe.get(),x,y,z,2,7,1));
 CHECK(!df_cancel_structural_demolition(n,x,y,z)&&snap(n)==snap(probe.get()));probe.reset();
 for(int t=0;t<8;++t)CHECK(!df_step(n,1)&&!df_audit_logistics(n)&&state(n,x,y,z,2,7,1)&&df_copy_demolition_jobs(n,nullptr,0)==0);
 CHECK(!df_queue_structural_demolition(n,x,y,z));
 for(int t=0;t<150&&!progress(4);++t)CHECK(!df_step(n,1)&&!df_audit_logistics(n));
 CHECK(progress(4)&&checkpoint(n));cp=snap(n);World clone(df_load(cp.data(),uint32_t(cp.size())),df_destroy);CHECK(clone&&snap(clone.get())==cp);
 auto j=journal_of(n);
 for(int t=0;t<20&&n->solid(a);++t)CHECK(!df_step(n,1)&&!df_step(clone.get(),1)&&!df_audit_logistics(n)&&snap(n)==snap(clone.get()));
 CHECK(released_site(n,a,stage)&&!n->solid(a)&&df_copy_demolition_jobs(n,nullptr,0)==0&&n->items.size()==1&&n->items[0].uid==1&&n->items[0].state!=4&&command_equal(j,journal_of(n)));
 CHECK(std::count_if(j.begin(),j.end(),[](const DFCommand& c){return c.kind==132;})==1&&std::none_of(j.begin(),j.end(),[](const DFCommand& c){return c.kind==128;}));
 CHECK(checkpoint(n)&&replay_equal(n,origin));
 std::cout<<"SCHEDULED_CANCEL active_tick="<<cancelTick<<" final_tick="<<n->s.tick<<" allocation_rejection="<<(rc==-3?"PASS":"NO_ALLOCATION")<<" autonomous_commit=PASS uid=1 replay=PASS\n";return 0;
}
static int bridge_cancel(){
 DFConfig cfg{8,8,8,3,42};World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();auto origin=snap(n);
 CHECK(!origin.empty()&&!df_journal_begin(n)&&modes(n)&&!df_enable_automatic_bridge_spans(n));
 int z=n->dwarves[0].z;
 for(int y=0;y<8;++y)for(int x:{2,3})CHECK(!df_fluid_excavate(n,x,y,z-1));
 CHECK(!df_designate_bridge_span(n,1,0,4,0,z)&&!df_supply_structural_item(n,4,0,1,z)&&!df_supply_structural_item(n,4,0,2,z));
 int kit=-1,target=-1,stage=-1;
 for(int t=0;t<200&&kit<0;++t){
  CHECK(!df_step(n,1)&&!df_audit_logistics(n));
  for(int i=0;i<int(n->items.size());++i){auto& v=n->items[i];if(v.state==2&&n->constructionTargets.count(v.destination)){int a=n->constructionTargets.at(v.destination);if(n->bridge_span(a).first>=0){kit=i;target=a;stage=v.destination;break;}}}
 }
 CHECK(kit>=0);auto p=n->pos(target);auto before=snap(n);int j=df_journal_count(n);
 CHECK(df_set_bridge_span_intent(n,p[0],p[1],p[2],2)==-2&&snap(n)==before&&df_journal_count(n)==j);
 CHECK(!df_set_bridge_span_intent(n,p[0],p[1],p[2],1));
 CHECK(!lifecycle_faults(n,target,false,"paused_registered_span"));
 CHECK(!edit(n,target,false)&&released_site(n,target,stage)&&n->items[kit].state==0);
 CHECK(!df_set_bridge_span_intent(n,p[0],p[1],p[2],2));
 for(int t=0;t<20;++t)CHECK(!df_step(n,1)&&!df_audit_logistics(n)&&n->constructionTargets.empty());
 CHECK(checkpoint(n)&&replay_equal(n,origin)&&!df_set_bridge_span_intent(n,p[0],p[1],p[2],0));
 for(int t=0;t<500;++t){int r=0,u=0,r2=0,u2=0;if(df_get_construction_provenance(n,2,0,z,&r,&u)==2&&df_get_construction_provenance(n,3,0,z,&r2,&u2)==2)break;CHECK(!df_step(n,1)&&!df_audit_logistics(n));}
 int r1=0,r2=0,u1=0,u2=0;CHECK(df_get_construction_provenance(n,2,0,z,&r1,&u1)==2&&df_get_construction_provenance(n,3,0,z,&r2,&u2)==2&&r1==13&&r2==13&&u1!=u2&&std::set<int>({u1,u2})==std::set<int>({1,2}));
 CHECK(n->items.size()==2&&checkpoint(n)&&replay_equal(n,origin)&&paged_exact(n));
 std::cout<<"REGISTERED_CANCEL pause=PASS retire=PASS resumed=PASS original_uid_set=PASS tick="<<n->s.tick<<"\n";return 0;
}
static int maximum_cancel(){
 DFConfig cfg{256,256,64,3,42};World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();CHECK(modes(n)&&!df_enable_structural_history(n));
 int z=n->dwarves[0].z,a=n->index(1,1,z),stage=n->index(1,2,z);
 CHECK(!df_designate_structural_wall(n,1,1,z,4)&&!df_journal_begin(n));
 auto before=snap(n);CHECK(!before.empty());auto tick=n->s.tick;
 arm_lifecycle_fault("maximum_unstarted",0);int rc=edit(n,a,false);disarm_lifecycle_fault();
 CHECK(rc==-3&&snap(n)==before&&df_journal_count(n)==0);
 const auto prePeak=peak_rss();auto start=std::chrono::steady_clock::now();auto count=scalar_allocations;
 CHECK(!edit(n,a,false));auto ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
 auto allocations=scalar_allocations-count;auto editPeak=peak_rss();
 CHECK(released_site(n,a,stage)&&n->s.tick==tick);auto j=journal_of(n);CHECK(j.size()==1&&j[0].kind==127);auto final=snap(n);CHECK(!final.empty());w.reset();
 World replay(df_replay(before.data(),uint32_t(before.size()),j.data(),1,tick),df_destroy);
 CHECK(replay&&snap(replay.get())==final&&!df_audit_logistics(replay.get()));
 std::cout<<"MAX_CANCEL cells="<<replay->tiles.size()<<" elapsed_ms="<<ms<<" allocations="<<allocations<<" pre_peak_bytes="<<prePeak<<" edit_peak_bytes="<<editPeak<<" total_peak_bytes="<<peak_rss()<<" replay=PASS rollback=PASS\n";return 0;
}
int main(int argc,char** argv){
 lifecycle_diagnostics();std::cout<<std::unitbuf;std::cerr<<std::unitbuf;std::string mode=argc>1?argv[1]:"competing";
 int rc=mode=="competing"?competing_cancellation():mode=="scheduled"?scheduled_cancel():mode=="bridge"?bridge_cancel():mode=="maximum"?maximum_cancel():1;
 if(!rc)std::cout<<"PASS Stage543 "<<mode<<'\n';return rc;
}
