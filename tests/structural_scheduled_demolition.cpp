#include <string>
#define FE_LIFECYCLE_NO_MAIN
#include "structural_lifecycle.cpp"
#undef FE_LIFECYCLE_NO_MAIN
static_assert(sizeof(DFDemolitionJob)==28);
static bool init(DFWorld* w){return general(w)&&!df_enable_structural_history(w)&&!df_enable_scheduled_demolition(w);}
static bool run_ticks(DFWorld* w,int n){for(int i=0;i<n;++i)if(df_step(w,1)||df_audit_logistics(w))return false;return true;}
static bool job(DFWorld* w,int a,DFDemolitionJob& out){int n=df_copy_demolition_jobs(w,nullptr,0);if(n<0)return false;std::vector<DFDemolitionJob> v(n);if(df_copy_demolition_jobs(w,v.data(),n)!=n)return false;for(auto j:v)if(w->index(j.x,j.y,j.z)==a){out=j;return true;}return false;}
static bool wait_progress(DFWorld* w,int a,unsigned progress){DFDemolitionJob j{};for(int t=0;t<150;++t){if(job(w,a,j)&&j.progress==progress&&j.worker)return true;if(!run_ticks(w,1))return false;}return false;}
static bool history(DFWorld* w,int a,std::initializer_list<unsigned> kinds){auto p=w->pos(a);uint32_t omitted=99;int n=df_copy_structural_site_history(w,p[0],p[1],p[2],nullptr,0,&omitted);if(n!=int(kinds.size())||omitted)return false;std::vector<DFStructuralHistoryEvent> v(n);if(df_copy_structural_site_history(w,p[0],p[1],p[2],v.data(),n,&omitted)!=n)return false;size_t i=0;for(auto k:kinds)if(v[i++].kind!=k)return false;return true;}
static int wall(){DFConfig c{16,16,8,2,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();CHECK(general(n));auto initial=snap(n);CHECK(!df_journal_begin(n)&&!df_enable_structural_history(n)&&!df_enable_scheduled_demolition(n));int x=7,y=7,z=n->dwarves[0].z,a=n->index(x,y,z);
 CHECK(!df_designate_structural_wall(n,x,y,z,2)&&!df_supply_structural_item(n,4,1,1,z));for(int t=0;t<300&&!live(n,a);++t)CHECK(run_ticks(n,1));CHECK(live(n,a));CHECK(!df_designate_structural_stockpile(n,x-1,y,z));
 CHECK(!df_queue_structural_demolition(n,x,y,z)&&!df_queue_structural_demolition(n,x,y,z)&&df_copy_demolition_jobs(n,nullptr,0)==1&&live(n,a));int queued=n->s.tick;
 CHECK(wait_progress(n,a,2));DFDemolitionJob j{};CHECK(job(n,a,j)&&j.uid==1&&j.recipe==7&&checkpoint(n));auto cancelTick=n->s.tick;CHECK(!df_cancel_structural_demolition(n,x,y,z)&&df_copy_demolition_jobs(n,nullptr,0)==0&&run_ticks(n,8)&&live(n,a));
 CHECK(!df_queue_structural_demolition(n,x,y,z)&&wait_progress(n,a,3)&&checkpoint(n));auto cp=snap(n);World r(df_load(cp.data(),cp.size()),df_destroy);CHECK(r);int journal=df_journal_count(n);for(int t=0;t<20&&live(n,a);++t)CHECK(run_ticks(n,1)&&run_ticks(r.get(),1)&&snap(n)==snap(r.get()));
 CHECK(provenance(n,a,0,0,0)&&df_copy_demolition_jobs(n,nullptr,0)==0&&n->items.size()==1&&n->items[0].state!=4&&history(n,a,{1,2,6,5})&&df_journal_count(n)==journal&&checkpoint(n)&&replay(n,initial)&&write_extended_fixture(n,initial,"scheduled_wall_cancel_resume"));std::cout<<"queued "<<queued<<" cancelled at "<<cancelTick<<" completed "<<n->s.tick<<" uid=1, no internal journal command\n";return 0;}
static int dependents(){DFConfig c{16,16,8,2,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();CHECK(general(n));auto initial=snap(n);CHECK(!df_journal_begin(n)&&!df_enable_structural_history(n)&&!df_enable_scheduled_demolition(n));int x=7,y=7,z=n->dwarves[0].z,a=n->index(x,y,z),upper=n->index(x,y,z+1);
 CHECK(!df_place_wall(n,x-1,y,z)&&stairs(n,x-2,y,z)&&stairs(n,x-2,y,z+1));CHECK(!df_designate_structural_infrastructure(n,x,y,z,3,4)&&!df_supply_structural_item(n,4,1,1,z));for(int t=0;t<300&&!infra_live(n,a,4);++t)CHECK(run_ticks(n,1));CHECK(infra_live(n,a,4));CHECK(!df_designate_structural_infrastructure(n,x,y,z+1,1,1)&&!df_supply_structural_item(n,4,1,1,z));for(int t=0;t<400&&!infra_live(n,upper,1);++t)CHECK(run_ticks(n,1));CHECK(infra_live(n,upper,1));
 CHECK(!df_queue_structural_demolition(n,x,y,z)&&run_ticks(n,12)&&infra_live(n,a,4)&&infra_live(n,upper,1));CHECK(!df_queue_structural_demolition(n,x,y,z+1)&&checkpoint(n));int floorTick=-1;for(int t=0;t<200&&df_copy_demolition_jobs(n,nullptr,0);++t){CHECK(run_ticks(n,1));if(!infra_live(n,upper,1)&&floorTick<0)floorTick=n->s.tick;CHECK(infra_live(n,a,4)||floorTick>=0);}
 CHECK(floorTick>0&&df_copy_demolition_jobs(n,nullptr,0)==0&&provenance(n,a,0,0,0)&&provenance(n,upper,0,0,0)&&history(n,a,{1,2,6,5})&&history(n,upper,{1,2,6,5})&&n->items.size()==2&&checkpoint(n)&&replay(n,initial)&&write_extended_fixture(n,initial,"scheduled_dependent_order"));std::cout<<"unsafe column deferred; floor removed "<<floorTick<<" column removed "<<n->s.tick<<"\n";return 0;}
static int stale(){DFConfig c{16,16,8,2,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();CHECK(general(n));auto initial=snap(n);CHECK(!df_journal_begin(n)&&!df_enable_structural_history(n)&&!df_enable_scheduled_demolition(n));int x=7,y=7,z=n->dwarves[0].z,a=n->index(x,y,z);
 CHECK(!df_designate_structural_wall(n,x,y,z,2)&&!df_supply_structural_item(n,4,1,1,z));for(int t=0;t<300&&!live(n,a);++t)CHECK(run_ticks(n,1));CHECK(live(n,a)&&!df_designate_structural_stockpile(n,x-1,y,z)&&!df_queue_structural_demolition(n,x,y,z)&&wait_progress(n,a,2));
 auto cp=snap(n);CHECK(cp[4]==101&&checkpoint(n));for(auto e:std::array<std::pair<int,uint32_t>,6>{{{12,65},{16,UINT32_MAX},{20,8},{24,999},{28,999},{32,5}}}){auto bad=cp;overwrite(bad,e.first,e.second);CHECK(!df_load(bad.data(),bad.size()));}
 CHECK(!df_fluid_excavate(n,x,y,z)&&df_copy_demolition_jobs(n,nullptr,0)==0&&checkpoint(n));for(int t=0;t<300&&!live(n,a);++t)CHECK(run_ticks(n,1));CHECK(live(n,a)&&run_ticks(n,10)&&live(n,a)&&df_copy_demolition_jobs(n,nullptr,0)==0&&history(n,a,{1,2,3,4})&&checkpoint(n)&&replay(n,initial)&&write_extended_fixture(n,initial,"scheduled_stale_target"));std::cout<<"destroyed target invalidates scheduled job, rebuilt UID remains live; six malformed saves rejected\n";return 0;}
static int commit_guard(){DFConfig c{16,16,8,2,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();CHECK(general(n));auto initial=snap(n);CHECK(!df_journal_begin(n)&&!df_enable_structural_history(n)&&!df_enable_scheduled_demolition(n));int x=7,y=7,z=n->dwarves[0].z,a=n->index(x,y,z+1);
 CHECK(!df_place_wall(n,x-1,y,z)&&!df_place_wall(n,x+1,y,z)&&stairs(n,x-2,y,z)&&stairs(n,x-2,y,z+1));CHECK(!df_designate_structural_infrastructure(n,x,y,z+1,1,3)&&!df_supply_structural_item(n,4,1,1,z));for(int t=0;t<400&&!infra_live(n,a,3);++t)CHECK(run_ticks(n,1));CHECK(infra_live(n,a,3));CHECK(!df_queue_structural_demolition(n,x,y,z+1)&&wait_progress(n,a,4)&&checkpoint(n)&&replay(n,initial)&&write_extended_fixture(n,initial,"scheduled_bridge_precommit"));
 DFDemolitionJob j{};CHECK(job(n,a,j));size_t other=j.worker==1?1:0;n->release(other);n->drop_haul(other);n->release_build(other);n->release_nutrition(other);auto& d=n->dwarves[other];d.x=x;d.y=y;d.z=z+1;d.sleep=0;
 auto staged=snap(n);w.reset(df_load(staged.data(),staged.size()));CHECK(w);n=w.get();CHECK(!df_journal_begin(n)&&run_ticks(n,1)&&infra_live(n,a,3)&&job(n,a,j)&&j.progress==0&&history(n,a,{1,2})&&checkpoint(n));CHECK(replay(n,staged)&&write_extended_fixture(n,staged,"scheduled_bridge_blocked_commit"));std::cout<<"commit safety rejected newly occupied bridge at tick "<<n->s.tick<<" (occupancy staged at progress four); history unchanged\n";return 0;}
static int rescue_priority(){
 DFConfig c{32,32,8,2,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();int x=14,y=14,z=n->dwarves[0].z,mid=z+1,sz=z+2;
 CHECK(general(n));auto start=snap(n);CHECK(!df_journal_begin(n)&&!df_enable_structural_history(n)&&!df_enable_scheduled_demolition(n));
 for(int i=x+2;i<=x+6;++i)CHECK(!df_place_wall(n,i,y+1,z));
 for(int i=x+3;i<=x+6;++i)CHECK(!df_place_wall(n,i,y,z));
 CHECK(!df_place_wall(n,x+6,y-1,z)&&!df_place_wall(n,x+6,y-1,mid));
 for(int l=z;l<=sz;++l)CHECK(stairs(n,x+6,y-2,l));
 for(int i=x+2;i<=x+6;++i)CHECK(stairs(n,i,y+2,mid));CHECK(stairs(n,x+6,y+2,z));
 std::array<std::array<int,4>,4> sites{{{{x+2,z,1,0}},{{x+2,mid,2,4}},{{x+6,mid,1,4}},{{x+6,sz,2,3}}}};
 for(auto p:sites){int a=n->index(p[0],y,p[1]);CHECK(!df_designate_structural_stair(n,p[0],y,p[1],p[3],p[2])&&!df_supply_structural_item(n,4,1,1,z));for(int t=0;t<500&&!live(n,a);++t)CHECK(!df_step(n,1)&&!df_audit_logistics(n));CHECK(live(n,a));}
 CHECK(checkpoint(n)&&replay(n,start));
 // Stage workers only before the initial emergency checkpoint; subsequent motion is autonomous.
 for(size_t j=0;j<2;++j){n->release(j);n->drop_haul(j);n->release_build(j);n->release_nutrition(j);auto& d=n->dwarves[j];d.x=x+(j?6:0);d.y=y;d.z=j?sz:z;}
 auto initial=snap(n);w.reset(df_load(initial.data(),initial.size()));CHECK(w&&snap(w.get())==initial);n=w.get();CHECK(!df_journal_begin(n)&&disaster(n,x,y,z));
 CHECK(!df_step(n,1)&&!df_audit_logistics(n)&&n->burial->buried(1)&&n->generalDigs.size()==1&&n->dwarves[1].z==mid);
 int target=n->index(x+2,y,mid);CHECK(!df_queue_structural_demolition(n,x+2,y,mid)&&checkpoint(n));DFDemolitionJob jobInfo{};CHECK(job(n,target,jobInfo)&&!jobInfo.worker);
 for(int t=0;t<100&&n->burial->buried(1);++t){CHECK(run_ticks(n,1));CHECK(live(n,target));if(n->burial->buried(1))CHECK(job(n,target,jobInfo)&&!jobInfo.worker&&!jobInfo.progress);}
 CHECK(!n->burial->buried(1)&&n->rescueRecovered==1&&live(n,target)&&checkpoint(n));int recovered=n->s.tick;
 for(int t=0;t<100&&live(n,target);++t)CHECK(run_ticks(n,1));
 CHECK(provenance(n,target,0,0,0)&&df_copy_demolition_jobs(n,nullptr,0)==0&&history(n,target,{1,2,6,5})&&checkpoint(n)&&replay(n,initial)&&write_extended_fixture(n,initial,"scheduled_rescue_priority"));std::cout<<"active rescue protected until recovery tick "<<recovered<<", scheduled stair demolition completed at "<<n->s.tick<<"\n";return 0;}
// A public-built wall with a dry but isolated nearest face. A wet tile is
// the only entrance to that face; alternate dry faces remain accessible.
static int resilient_faces(){
 DFConfig c{16,16,8,1,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();CHECK(init(n));int x=7,y=7,z=n->dwarves[0].z,a=n->index(x,y,z);
 CHECK(!df_designate_structural_wall(n,x,y,z,2)&&!df_supply_structural_item(n,4,1,1,z));for(int t=0;t<300&&!live(n,a);++t)CHECK(run_ticks(n,1));CHECK(live(n,a));
 CHECK(!df_place_wall(n,x-1,y-1,z)&&!df_place_wall(n,x-1,y+1,z)&&!df_add_water(n,x-2,y,z));
 n->release(0);n->drop_haul(0);n->release_build(0);n->release_nutrition(0);auto& d=n->dwarves[0];d.x=x-3;d.y=y;d.z=z;
 auto initial=snap(n);w.reset(df_load(initial.data(),initial.size()));CHECK(w);n=w.get();CHECK(!df_journal_begin(n)&&!df_queue_structural_demolition(n,x,y,z));
 int at=n->index(x-3,y,z),near=n->index(x-1,y,z),wet=n->index(x-2,y,z);CHECK(n->demolition_face(at)&&n->demolition_face(near)&&!n->demolition_face(wet));
 DFRouteStats oldStats{},dryStats{};std::vector<int> oldPath,dryPath;CHECK(!n->safe_route(at,near,512,oldPath,oldStats)&&oldPath.size()==3&&oldPath[1]==wet);CHECK(n->safe_route(at,near,512,dryPath,dryStats,true)!=0);
 auto cp=snap(n);World old(df_load(cp.data(),cp.size()),df_destroy);CHECK(old);old->budget=20000;CHECK(!old->demolition_work(0,at));
 CHECK(!df_enable_resilient_demolition(n));n->budget=20000;CHECK(n->demolition_work(0,at)&&n->demolitionJobs.at(a).face!=near&&n->demolition_face(n->index(n->dwarves[0].x,n->dwarves[0].y,n->dwarves[0].z)));
 std::cout<<"legacy nearest face blocked; alternative dry face selected, probes="<<20000-n->budget<<"\n";
 // Direct helper comparison is staged; persist it, then use real simulation ticks.
 auto staged=snap(n);w.reset(df_load(staged.data(),staged.size()));CHECK(w&&snap(w.get())==staged);n=w.get();CHECK(!df_journal_begin(n));
 for(int t=0;t<150&&live(n,a);++t)CHECK(run_ticks(n,1));CHECK(!live(n,a)&&!df_copy_demolition_jobs(n,nullptr,0)&&n->items.size()==1&&checkpoint(n)&&replay(n,staged)&&write_extended_fixture(n,staged,"resilient_dry_face"));std::cout<<"autonomous completion tick "<<n->s.tick<<"\n";return 0;
}
static int resilient_budget(){
 DFConfig c{16,16,8,2,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();CHECK(general(n));auto initial=snap(n);CHECK(!df_journal_begin(n)&&!df_enable_structural_history(n)&&!df_enable_scheduled_demolition(n)&&!df_enable_resilient_demolition(n)&&!df_enable_resilient_demolition(n));int x=7,y=7,z=n->dwarves[0].z,a=n->index(x,y,z);
 CHECK(!df_designate_structural_wall(n,x,y,z,2)&&!df_supply_structural_item(n,4,1,1,z));for(int t=0;t<300&&!live(n,a);++t)CHECK(run_ticks(n,1));CHECK(live(n,a)&&!df_queue_structural_demolition(n,x,y,z)&&wait_progress(n,a,4));
 auto cp=snap(n);CHECK(cp[4]==102&&checkpoint(n));DFDemolitionJob j{};CHECK(job(n,a,j)&&j.worker&&j.progress==4);size_t i=j.worker-1;int at=n->index(n->dwarves[i].x,n->dwarves[i].y,n->dwarves[i].z);
 // Isolated eight-preview boundary: actual active job, synthetic exhausted counter.
 World probe(df_load(cp.data(),cp.size()),df_destroy);CHECK(probe);probe->demolitionPreviews=8;CHECK(probe->demolition_work(i,at)&&probe->demolitionWorked.count(j.worker)&&job(probe.get(),a,j)&&j.progress==4&&live(probe.get(),a));probe->reconcile_demolition();CHECK(job(probe.get(),a,j)&&j.progress==4&&checkpoint(probe.get()));
 CHECK(run_ticks(probe.get(),1)&&run_ticks(n,1)&&snap(n)==snap(probe.get())&&!live(n,a));
 auto bad=cp;overwrite(bad,32,5);CHECK(!df_load(bad.data(),bad.size()));DFCommand malformed{0,133,1,0,0};CHECK(!df_replay(initial.data(),initial.size(),&malformed,1,0));
 CHECK(checkpoint(n)&&replay(n,initial)&&write_extended_fixture(n,initial,"resilient_budget"));std::cout<<"preview budget preserves progress four, completion tick "<<n->s.tick<<"\n";return 0;
}
static int resilient_history(){
 DFConfig c{16,16,8,1,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();CHECK(general(n));auto initial=snap(n);CHECK(!df_journal_begin(n)&&!df_enable_structural_history(n)&&!df_enable_scheduled_demolition(n)&&!df_enable_resilient_demolition(n));int x=7,y=7,z=n->dwarves[0].z,a=n->index(x,y,z);
 CHECK(!df_designate_structural_wall(n,x,y,z,2)&&!df_designate_structural_wall(n,x,y+2,z,2)&&!df_abandon_structural_construction(n,x,y+2,z)&&!df_supply_structural_item(n,4,1,1,z));for(int t=0;t<300&&!live(n,a);++t)CHECK(run_ticks(n,1));CHECK(live(n,a)&&!df_queue_structural_demolition(n,x,y,z));for(int t=0;t<100&&live(n,a);++t)CHECK(run_ticks(n,1));CHECK(!live(n,a));
 auto before=snap(n);uint32_t cursor=0,next=0,omitted=99;DFStructuralHistoryEvent e{};std::vector<unsigned> kinds;for(int i=0;i<10;++i){int count=df_page_structural_site_history(n,x,y,z,cursor,&e,1,&next,&omitted);CHECK(count>=0&&!omitted&&next>=cursor);if(!count)break;CHECK(next>cursor);kinds.push_back(e.kind);cursor=next;}CHECK(kinds==std::vector<unsigned>({1,2,6,5}));CHECK(df_page_structural_site_history(n,x,y,z,999999,&e,1,&next,&omitted)==-1&&df_page_structural_site_history(n,x,y,z,0,&e,0,&next,&omitted)==-1&&snap(n)==before&&checkpoint(n)&&replay(n,initial)&&write_extended_fixture(n,initial,"resilient_history_page"));std::cout<<"four matching events paginated across six global events, cursor monotonic\n";return 0;
}
static int resilient_contention(){
 DFConfig c{32,32,8,9,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();CHECK(general(n));auto initial=snap(n);CHECK(!df_journal_begin(n)&&!df_enable_structural_history(n)&&!df_enable_scheduled_demolition(n));int z=n->dwarves[0].z;std::vector<int> sites;
 for(int i=0;i<9;++i){int x=8+8*(i%3),y=8+8*(i/3),a=n->index(x,y,z);sites.push_back(a);CHECK(!df_designate_structural_wall(n,x,y,z,2)&&!df_supply_structural_item(n,4,1,1,z));for(int t=0;t<500&&!live(n,a);++t)CHECK(run_ticks(n,1));CHECK(live(n,a));}
 CHECK(checkpoint(n)&&replay(n,initial)&&write_extended_fixture(n,initial,"resilient_contention_construction"));
 // Stage nine genuine physical targets at the same final service boundary.
 for(size_t i=0;i<sites.size();++i){auto p=n->pos(sites[i]);CHECK(!df_queue_structural_demolition(n,p[0],p[1],p[2]));n->release(i);n->drop_haul(i);n->release_build(i);n->release_nutrition(i);auto& d=n->dwarves[i];d.x=p[0]+1;d.y=p[1];d.z=p[2];d.food=d.drink=d.sleep=d.social=d.stamina=10000;int face=n->index(d.x,d.y,d.z);CHECK(n->demolition_face(face));auto& j=n->demolitionJobs.at(sites[i]);j.worker=uint32_t(i+1);j.progress=4;j.face=face;}
 auto staged=snap(n);w.reset(df_load(staged.data(),staged.size()));CHECK(w&&snap(w.get())==staged);n=w.get();World old(df_load(staged.data(),staged.size()),df_destroy);CHECK(old);CHECK(!df_journal_begin(n)&&!df_enable_resilient_demolition(n)&&run_ticks(n,1)&&run_ticks(old.get(),1));
 CHECK(n->demolitionPreviews==8&&old->demolitionPreviews==8&&n->demolitionJobs.size()==1&&old->demolitionJobs.size()==1);auto last=n->demolitionJobs.begin()->second;CHECK(last.worker&&last.progress==4&&!old->demolitionJobs.begin()->second.progress);CHECK(checkpoint(n)&&run_ticks(n,1)&&n->demolitionJobs.empty()&&n->items.size()==9&&checkpoint(n)&&replay(n,staged)&&write_extended_fixture(n,staged,"resilient_contention_commit"));
 std::cout<<"nine physical jobs: eight committed on first tick, retained ninth progress four and completed on next tick "<<n->s.tick<<"; legacy reset progress\n";return 0;
}
#ifndef FE_SCHEDULED_DEMOLITION_NO_MAIN
int main(int argc,char** argv){std::string m=argc>1?argv[1]:"wall";return m=="contention"?resilient_contention():m=="faces"?resilient_faces():m=="budget"?resilient_budget():m=="page"?resilient_history():m=="rescue"?rescue_priority():m=="guard"?commit_guard():m=="dependents"?dependents():m=="stale"?stale():wall();}

#endif
