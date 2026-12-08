#include <string>
#define FE_SCHEDULED_DEMOLITION_NO_MAIN
#include "structural_scheduled_demolition.cpp"
#undef FE_SCHEDULED_DEMOLITION_NO_MAIN
static bool impact_modes69(DFWorld* n){return !df_enable_resilient_demolition(n)&&!df_enable_demolition_evacuation(n)&&!df_enable_region_evacuation(n)&&!df_enable_operational_demolition(n)&&!df_enable_production_demolition(n)&&!df_enable_egress_demolition(n)&&!df_enable_fatal_recovery(n)&&!df_enable_hazard_evacuation(n)&&!df_enable_impact_recovery(n);}
static void stage69(DFWorld* n,size_t i,int x,int y,int z){n->release(i);n->drop_haul(i);n->release_build(i);n->release_nutrition(i);auto& d=n->dwarves[i];d.x=x;d.y=y;d.z=z;d.food=d.drink=d.sleep=d.social=d.stamina=10000;}
#include <chrono>

static int fairness70(){
 DFConfig c{16,16,8,4,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();CHECK(init(n)&&impact_modes69(n));int z=n->dwarves[0].z,y=7;
 int a=n->index(7,y,z),b=n->index(9,y,z),safe=n->index(12,10,z);
 for(int x:{7,9}){CHECK(!df_designate_structural_stair(n,x,y,z,3,1)&&!df_supply_structural_item(n,4,1,1,z));for(int t=0;t<300&&!live(n,n->index(x,y,z));++t)CHECK(run_ticks(n,1));CHECK(live(n,n->index(x,y,z)));}
 CHECK(!df_designate_structural_wall(n,12,10,z,2)&&!df_supply_structural_item(n,4,1,1,z));for(int t=0;t<300&&!live(n,safe);++t)CHECK(run_ticks(n,1));CHECK(live(n,safe));
 stage69(n,0,8,y,z);stage69(n,1,7,y,z);stage69(n,2,9,y,z);stage69(n,3,13,10,z);n->dwarves[1].sleep=n->dwarves[2].sleep=0;
 CHECK(!df_queue_structural_demolition(n,7,y,z)&&!df_queue_structural_demolition(n,9,y,z)&&!df_queue_structural_demolition(n,12,10,z));
 auto& reserved=n->demolitionJobs.at(safe);reserved.worker=4;reserved.face=n->index(13,10,z);reserved.progress=4;
 auto cp=snap(n);w.reset(df_load(cp.data(),cp.size()));CHECK(w);n=w.get();World old(df_load(cp.data(),cp.size()),df_destroy),limited(df_load(cp.data(),cp.size()),df_destroy);CHECK(old&&limited&&!df_enable_scheduling_closure(limited.get()));
 int at=n->index(8,y,z);CHECK(!old->demolition_work(0,at)&&old->demolitionPreviews==2);CHECK(!limited->demolition_work(0,at)&&limited->demolitionPreviews==1);CHECK(live(old.get(),a)&&live(old.get(),b)&&live(limited.get(),a)&&live(limited.get(),b));
 CHECK(!df_journal_begin(n)&&!df_enable_scheduling_closure(n)&&run_ticks(n,1));CHECK(!live(n,safe)&&live(n,a)&&live(n,b)&&n->demolitionJobs.size()==2&&n->demolitionPreviews<=8&&checkpoint(n));
 CHECK(!df_cancel_structural_demolition(n,7,y,z)&&!df_cancel_structural_demolition(n,9,y,z)&&checkpoint(n)&&replay(n,cp)&&write_extended_fixture(n,cp,"closure_failed_preview_fairness"));
 std::cout<<"occupied target rejections per worker legacy=2 closure=1; independently reserved safe wall committed at tick "<<n->s.tick<<"; blocked stairs retained\n";return 0;
}
static int batch70(){
 DFConfig c{32,32,8,10,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();CHECK(init(n)&&impact_modes69(n));int z=n->dwarves[0].z;std::vector<int> sites;
 for(int i=0;i<10;++i){int x=5+6*(i%5),y=7+8*(i/5);sites.push_back(n->index(x,y,z));CHECK(!df_designate_structural_wall(n,x,y,z,2)&&!df_supply_structural_item(n,4,x-1,y,z));}
 auto left=[&](){return std::count_if(sites.begin(),sites.end(),[&](int a){return !live(n,a);});};for(int t=0;t<800&&left();++t)CHECK(run_ticks(n,1));CHECK(!left());
 for(int i=0;i<9;++i){auto p=n->pos(sites[i]);CHECK(!df_queue_structural_demolition(n,p[0],p[1],p[2]));}
 // Two asleep ticks prevent autonomous job removal while testing the scan cursor.
 for(size_t i=0;i<n->dwarves.size();++i){auto d=n->dwarves[i];stage69(n,i,d.x,d.y,d.z);n->dwarves[i].sleep=0;}
 auto cp=snap(n);w.reset(df_load(cp.data(),cp.size()));CHECK(w);n=w.get();World old(df_load(cp.data(),cp.size()),df_destroy),batch(df_load(cp.data(),cp.size()),df_destroy);CHECK(old&&batch&&!df_enable_scheduling_closure(batch.get()));
 // Equal eight-candidate batches; repeated read-only helper comparison. The
 // old rotating tick is aligned to select the same first eight targets.
 while((uint64_t(old->s.tick)*8)%9!=0)++old->s.tick;
 using clock=std::chrono::steady_clock;double oldms=0,newms=0;for(int j=0;j<5;++j){batch->hazardScanCursor=-1;auto start=clock::now();collect_demolition_hazards(old.get());auto mid=clock::now();collect_demolition_hazards(batch.get());auto stop=clock::now();oldms+=std::chrono::duration<double,std::milli>(mid-start).count();newms+=std::chrono::duration<double,std::milli>(stop-mid).count();CHECK(old->hazardPreviewAttempts==8&&old->hazardPreviewSnapshots==8&&batch->hazardPreviewAttempts==8&&batch->hazardPreviewSnapshots==1&&old->evacuationHazards==batch->evacuationHazards&&batch->hazardScanCursor==sites[7]);}
 std::cout<<"hazard batch 8 clones, snapshots legacy=8 closure=1; mean ms legacy="<<oldms/5<<" closure="<<newms/5<<"\n";
 CHECK(!df_journal_begin(n)&&!df_enable_scheduling_closure(n)&&run_ticks(n,1)&&n->hazardScanCursor==sites[7]&&n->demolitionJobs.size()==9&&checkpoint(n));auto mid=snap(n);World restored(df_load(mid.data(),mid.size()),df_destroy);CHECK(restored&&restored->hazardScanCursor==sites[7]);
 for(auto q:{n,restored.get()}){auto p=q->pos(sites[7]),add=q->pos(sites[9]);CHECK(!df_cancel_structural_demolition(q,p[0],p[1],p[2])&&!df_queue_structural_demolition(q,add[0],add[1],add[2]));CHECK(run_ticks(q,1)&&q->hazardScanCursor==sites[5]&&q->hazardPreviewAttempts==8&&q->hazardPreviewSnapshots==1);}
 CHECK(snap(n)==snap(restored.get())&&checkpoint(n)&&replay(n,cp)&&write_extended_fixture(n,cp,"closure_hazard_cursor_churn"));
 std::cout<<"cursor survives checkpoint and deletion of previous target; next batch begins at its successor; 9 jobs retained\n";return 0;
}
static int hazard70(){
 DFConfig c{16,16,8,3,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();CHECK(init(n)&&impact_modes69(n));int x=7,y=7,z=n->dwarves[0].z,a=n->index(x,y,z),upper=n->index(x,y,z+1),wallSite=n->index(12,10,z);
 CHECK(!df_place_wall(n,x-1,y,z)&&stairs(n,x-2,y,z)&&stairs(n,x-2,y,z+1));CHECK(!df_designate_structural_infrastructure(n,x,y,z,3,4)&&!df_supply_structural_item(n,4,1,1,z));for(int t=0;t<300&&!infra_live(n,a,4);++t)CHECK(run_ticks(n,1));CHECK(infra_live(n,a,4));
 CHECK(!df_designate_structural_infrastructure(n,x,y,z+1,1,1)&&!df_supply_structural_item(n,4,1,1,z));for(int t=0;t<400&&!infra_live(n,upper,1);++t)CHECK(run_ticks(n,1));CHECK(infra_live(n,upper,1));
 CHECK(!df_designate_structural_wall(n,12,10,z,2)&&!df_supply_structural_item(n,4,1,1,z));for(int t=0;t<300&&!live(n,wallSite);++t)CHECK(run_ticks(n,1));CHECK(live(n,wallSite));
 stage69(n,0,x,y,z+1);stage69(n,1,x-2,y,z);stage69(n,2,13,10,z);CHECK(!df_queue_structural_demolition(n,x,y,z)&&!df_queue_structural_demolition(n,12,10,z));auto cp=snap(n);w.reset(df_load(cp.data(),cp.size()));CHECK(w);n=w.get();World old(df_load(cp.data(),cp.size()),df_destroy),batch(df_load(cp.data(),cp.size()),df_destroy);CHECK(old&&batch&&!df_enable_scheduling_closure(batch.get()));
 collect_demolition_hazards(old.get());collect_demolition_hazards(batch.get());CHECK(old->hazardPreviewAttempts==2&&old->hazardPreviewSnapshots==2&&batch->hazardPreviewAttempts==2&&batch->hazardPreviewSnapshots==1&&batch->evacuationHazards.count(upper)&&old->evacuationHazards==batch->evacuationHazards);
 CHECK(!df_journal_begin(n)&&!df_enable_scheduling_closure(n)&&run_ticks(n,1)&&n->index(n->dwarves[0].x,n->dwarves[0].y,n->dwarves[0].z)!=upper&&n->dwarves[0].health&&infra_live(n,a,4)&&infra_live(n,upper,1));int evacuated=n->s.tick;
 CHECK(!df_queue_structural_demolition(n,x,y,z+1));for(int t=0;t<200&&!n->demolitionJobs.empty();++t)CHECK(run_ticks(n,1));CHECK(n->demolitionJobs.empty()&&!infra_live(n,a,4)&&!infra_live(n,upper,1)&&!live(n,wallSite)&&n->items.size()==3&&checkpoint(n)&&replay(n,cp)&&write_extended_fixture(n,cp,"closure_nonempty_hazard_batch"));std::cout<<"nonempty hazard sets identical with independent clones; dependent worker evacuated at "<<evacuated<<"; three safe demolitions complete at "<<n->s.tick<<"\n";return 0;
}
static int saturation70(){
 DFConfig c{48,48,8,65,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();CHECK(general(n));auto initial=snap(n);CHECK(!df_journal_begin(n)&&!df_enable_fair_construction_scheduling(n)&&!df_enable_component_material_scheduling(n)&&!df_enable_indexed_material_scheduling(n)&&!df_enable_scalable_workshop_scheduling(n)&&!df_enable_structural_history(n)&&!df_enable_scheduled_demolition(n)&&impact_modes69(n)&&!df_enable_scheduling_closure(n));int z=n->dwarves[0].z;std::vector<int> sites;
 for(int i=0;i<65;++i){int x=4+5*(i%9),y=4+5*(i/9),a=n->index(x,y,z);sites.push_back(a);CHECK(!df_designate_structural_wall(n,x,y,z,2)&&!df_supply_structural_item(n,4,x-1,y,z));}
 auto remaining=[&](){return std::count_if(sites.begin(),sites.end(),[&](int a){return !live(n,a);});};for(int k=0;k<1500&&remaining();++k)CHECK(run_ticks(n,1));std::cout<<"built "<<65-remaining()<<" of 65 at tick "<<n->s.tick<<std::endl;CHECK(!remaining());
 for(int i=0;i<64;++i){auto p=n->pos(sites[i]);CHECK(!df_queue_structural_demolition(n,p[0],p[1],p[2]));}auto p=n->pos(sites.back());auto before=snap(n);auto j=df_journal_count(n);CHECK(df_queue_structural_demolition(n,p[0],p[1],p[2])==-2&&snap(n)==before&&df_journal_count(n)==j&&checkpoint(n));
 CHECK(write_extended_fixture(n,initial,"closure_full_queue_admission"));size_t peak=0;int start=n->s.tick;for(int k=0;k<300&&!n->demolitionJobs.empty();++k){CHECK(run_ticks(n,1)&&n->hazardPreviewAttempts<=8&&n->hazardPreviewSnapshots<=1&&n->demolitionPreviews<=8);std::set<uint32_t> workers;for(auto e:n->demolitionJobs)if(e.second.worker)CHECK(workers.insert(e.second.worker).second);peak=std::max(peak,workers.size());if(k%10==0)std::cout<<"queue tick "<<n->s.tick<<" pending "<<n->demolitionJobs.size()<<" reserved "<<workers.size()<<" previews "<<n->demolitionPreviews<<std::endl;}
 std::cout<<"64-site queue remaining "<<n->demolitionJobs.size()<<" peak "<<peak<<" elapsed "<<n->s.tick-start<<std::endl;CHECK(peak>0&&n->demolitionJobs.empty()&&live(n,sites.back())&&n->items.size()==65&&checkpoint(n)&&replay(n,initial)&&write_extended_fixture(n,initial,"closure_full_queue"));for(int i=0;i<64;++i)CHECK(!live(n,sites[i]));return 0;
}

static int activation70(){DFConfig c{16,16,8,1,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();CHECK(df_enable_scheduling_closure(nullptr)==-1&&df_enable_scheduling_closure(n)==-2&&init(n));auto initial=snap(n);CHECK(!df_journal_begin(n)&&impact_modes69(n)&&!df_enable_scheduling_closure(n));auto cp=snap(n);int jc=df_journal_count(n);CHECK(cp[4]==112&&n->hazardScanCursor==-1&&checkpoint(n)&&!df_enable_scheduling_closure(n)&&df_journal_count(n)==jc);auto bad=cp;overwrite(bad,16,uint32_t(n->tiles.size()));CHECK(!df_load(bad.data(),bad.size()));DFCommand cmd{0,143,1,0,0};CHECK(!df_replay(initial.data(),initial.size(),&cmd,1,0));CHECK(replay(n,initial)&&write_extended_fixture(n,initial,"closure_activation"));return 0;}
int main(int argc,char** argv){std::string m=argc>1?argv[1]:"fairness";return m=="activation"?activation70():m=="batch"?batch70():m=="hazard"?hazard70():m=="queue"?saturation70():fairness70();}
