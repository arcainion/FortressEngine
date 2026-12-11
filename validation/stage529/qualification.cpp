#define FE_STAGE528_NO_MAIN
#include "../stage528/qualification.cpp"
static int budget_faults(){
 using namespace fortress::load;
 DFConfig cfg{64,64,16,8,42};World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();CHECK(modes(n));
 auto before=snap(n);WorldSnapshot dense;CHECK(!n->inspect_world_loads(dense));
 size_t estimate=n->estimate_dynamic_publication(dense);CHECK(estimate!=SIZE_MAX&&estimate>0);
 CHECK(n->estimate_dynamic_publication(dense,estimate-1)==SIZE_MAX&&n->estimate_dynamic_publication(dense,estimate)==estimate);
 OverloadCandidate selected{123,456};size_t visits=SIZE_MAX;
 CHECK(!n->inspect_world_loads_incremental_impl(nullptr,&selected,&visits,estimate-1));
 CHECK(!n->dynamicLoadCache&&selected.tile==dense.selected.tile&&selected.excess==dense.selected.excess&&!visits&&snap(n)==before);
 // Optional publication must fail atomically at early and late allocation
 // sites, without losing the independently completed dense result.
 size_t start=scalar_allocations;n->remember_dynamic_load(dense);size_t coldAllocs=scalar_allocations-start;
 CHECK(n->dynamic_load_matches()&&n->dynamicLoadCache->estimatedPublicationBytes==estimate&&coldAllocs>16);
 for(size_t at:std::set<size_t>{0,1,2,coldAllocs/2,coldAllocs-2,coldAllocs-1}){
  n->dynamicLoadCache.reset();fail_after=long(at);n->remember_dynamic_load(dense);fail_after=-1;
  CHECK(!n->dynamicLoadCache&&snap(n)==before);
  n->remember_dynamic_load(dense);CHECK(n->dynamic_load_matches());
 }
 // Warm faults must preserve the prior immutable generation, output,
 // authoritative world and journal. Retry the identical changed load.
 auto old=n->dynamicLoadCache;auto& d=n->dwarves[0];d.x=(d.x+1)%cfg.width;
 auto changed=snap(n);start=scalar_allocations;CHECK(!n->inspect_world_loads_incremental_impl(nullptr,&selected,&visits));
 size_t warmAllocs=scalar_allocations-start;CHECK(warmAllocs>8&&visits>0&&paged_exact(n));
 for(size_t at:std::set<size_t>{0,1,warmAllocs/4,warmAllocs/2,3*warmAllocs/4,warmAllocs-2,warmAllocs-1}){
  n->dynamicLoadCache=old;OverloadCandidate sentinel{123,456};size_t count=SIZE_MAX;
  fail_after=long(at);int rc=n->inspect_world_loads_incremental_impl(nullptr,&sentinel,&count);fail_after=-1;
  CHECK(rc==-3&&sentinel.tile==123&&sentinel.excess==456&&count==SIZE_MAX&&n->dynamicLoadCache==old&&snap(n)==changed);
  CHECK(paged_exact(n));
 }
 std::cout<<"LOAD_BUDGET estimate_bytes="<<estimate<<" cold_allocations="<<coldAllocs<<" warm_allocations="<<warmAllocs<<" denied_exact=PASS optional_late_faults=PASS warm_late_faults=PASS retry=PASS canonical=PASS\n";return 0;
}
static int broad(){
 using namespace fortress::load;
 DFConfig cfg{256,256,64,1000,42};World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();CHECK(modes(n));int z=n->dwarves[0].z;
 // Prepared computational stress, not a gameplay ownership/replay claim.
 prepare_spans(*n,z,64);
 for(int i=0;i<4096;++i){DFWorld::Item item{};item.type=7;item.tile=n->index(i%256,130+i/256,z);n->items.push_back(item);}
 CHECK(paged_exact(n));auto old=n->dynamicLoadCache;auto estimate=old->estimatedPublicationBytes;
 for(size_t i=0;i<n->dwarves.size();++i){auto& d=n->dwarves[i];d.x=int(i%256);d.y=200+int(i/256);}
 for(int i=0;i<4096;++i)n->items[i].tile=n->index(i%256,160+i/256,z);
 for(int i=0;i<64;++i)for(int x:{3,5}){DFWorld::Item item{};item.type=7;item.tile=n->index(x,2+2*i,z);n->items.push_back(item);}
 OverloadCandidate candidate;size_t visits=0,alloc=scalar_allocations;auto peak0=peak_rss();auto start=std::chrono::steady_clock::now();
 CHECK(!n->inspect_world_loads_incremental_impl(nullptr,&candidate,&visits));
 double ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();alloc=scalar_allocations-alloc;
 auto key=n->dynamicLoadCache;auto work=key->work;auto peak1=peak_rss();
 CHECK(work.warm&&work.spans==128&&work.detachedSpanPages==8&&work.solids>100000&&work.ratedCells>100000&&work.detachedPages>1000&&visits==work.solids+work.spans+work.floors);
 CHECK(estimate<=DFWorld::dynamicLoadPublicationBudget&&paged_exact(n));
 // Repeated unchanged candidate inspection must not detach any pages.
 CHECK(!n->inspect_world_loads_incremental_impl(nullptr,&candidate,&visits)&&!visits&&!n->dynamicLoadCache->work.detachedPages&&!n->dynamicLoadCache->work.detachedSpanPages);
 std::cout<<"MAX_BROAD cells="<<n->tiles.size()<<" workers=1000 moved_resources=4096 added_deck_sources=128 dirty_solids="<<work.solids<<" dirty_spans="<<work.spans<<" rated_cells="<<work.ratedCells<<" detached_pages="<<work.detachedPages<<" detached_span_pages="<<work.detachedSpanPages<<" estimate_bytes="<<estimate<<" elapsed_ms="<<ms<<" allocations="<<alloc<<" peak_before="<<peak0<<" peak_after="<<peak1<<" differential=PASS unchanged=PASS\n";return 0;
}
static int projects(){
 DFConfig cfg{256,256,64,3,42};World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();CHECK(modes(n)&&!df_enable_automatic_bridge_spans(n));int z=n->dwarves[0].z;
 for(int x:{1,3})CHECK(!df_designate_structural_infrastructure(n,x,1,z,4,4)&&!df_supply_structural_item(n,4,0,0,z)&&wait_built(n,x,1,z,14,x==1?1:2));
 CHECK(!df_set_stairs(n,0,1,z)&&!df_set_stairs(n,0,1,z+1));
 CHECK(!df_designate_bridge_span(n,1,1,3,1,z+1));
 CHECK(!df_designate_structural_infrastructure(n,5,4,z,4,1)&&!df_designate_structural_infrastructure(n,6,2,z,4,4));
 for(int i=0;i<3;++i)CHECK(!df_supply_structural_item(n,4,0,i+1,z));
 int recipe=0,id=0;CHECK(df_get_construction_provenance(n,5,4,z,&recipe,&id)==1&&recipe==11);
 CHECK(df_get_construction_provenance(n,6,2,z,&recipe,&id)==1&&recipe==14);
 bool concurrent=false;std::set<int> ids;int completed=0;size_t maxCarriers=0;
 for(int t=0;t<400;++t){
  CHECK(!df_step(n,1)&&!df_audit_logistics(n));
  const int targets[3][4]={{2,1,z+1,13},{5,4,z,11},{6,2,z,14}};
  int pending=0;completed=0;ids.clear();
  for(const auto& a:targets){
   int status=df_get_construction_provenance(n,a[0],a[1],a[2],&recipe,&id);
   if(status==1&&recipe==a[3])++pending;
   if(status==2&&recipe==a[3]){++completed;CHECK(id>=3&&id<=5&&ids.insert(id).second);}
  }
  concurrent|=pending==3;size_t carriers=0;for(int slot:n->hauling)if(slot>=0&&n->items[slot].state==2)++carriers;
  maxCarriers=std::max(maxCarriers,carriers);
  if(completed==3)break;
 }
 CHECK(completed==3&&concurrent&&maxCarriers>0&&ids.size()==3&&paged_exact(n));
 // After actual concurrent construction, test physical load admissions
 // and automatic dependent bridge collapse on the same maximum world.
 for(int x:{1,3})CHECK(!df_set_reconstruction_enabled(n,x,1,z,0));
 CHECK(!df_set_reconstruction_enabled(n,2,1,z+1,0));
 while(n->s.tick%10)CHECK(!df_step(n,1));
 auto initial=snap(n);CHECK(!initial.empty()&&!df_journal_begin(n)&&!df_set_automatic_overload(n,1));
 CHECK(!automatic_overload_boundary(n)&&n->dynamic_load_matches());
 for(int i=0;i<9;++i)CHECK(!df_supply_structural_item(n,7,1,1,z+1));
 for(int i=0;i<7;++i)CHECK(!df_supply_structural_item(n,7,3,1,z+1));
 CHECK(!df_supply_structural_item(n,7,2,1,z+1)&&paged_exact(n));
 const int left=n->index(1,1,z),right=n->index(3,1,z),deck=n->index(2,1,z+1);
 int tile=-1,uid=0;uint64_t excess=0;CHECK(get(n,tile,uid,excess)&&tile==left&&uid==1);
 CHECK(!df_step(n,1)&&!n->solid(left)&&n->solid(right));
 while(n->s.tick%10)CHECK(!df_step(n,1));
 CHECK(get(n,tile,uid,excess)&&tile==right&&uid==2);
 CHECK(!df_step(n,1)&&!n->solid(right)&&n->destroyedSurfaces.count(deck)&&!df_audit_logistics(n));
 CHECK(df_get_construction_provenance(n,1,1,z,&recipe,&id)==3&&recipe==14&&id==1);
 CHECK(df_get_construction_provenance(n,3,1,z,&recipe,&id)==3&&recipe==14&&id==2);
 CHECK(df_get_construction_provenance(n,2,1,z+1,&recipe,&id)==3&&recipe==13&&ids.count(id));
 CHECK(df_get_construction_provenance(n,5,4,z,&recipe,&id)==2&&recipe==11&&ids.count(id));
 CHECK(df_get_construction_provenance(n,6,2,z,&recipe,&id)==2&&recipe==14&&ids.count(id));
 auto expected=snap(n);int count=df_journal_count(n);std::vector<DFCommand> commands(count);CHECK(df_journal_copy(n,commands.data(),count)==count);
 for(auto c:commands)CHECK(c.kind!=206);
 auto end=n->s.tick;w.reset();World replay(df_replay(initial.data(),uint32_t(initial.size()),commands.data(),count,end),df_destroy);
 CHECK(replay&&snap(replay.get())==expected&&!df_audit_logistics(replay.get()));
 std::cout<<"MAX_PROJECTS cells=4194304 workers=3 concurrent_pending=3 max_carriers="<<maxCarriers<<" original_kits=PASS autonomous_completion=PASS dependent_bridge_collapse=PASS replay=PASS commands="<<count<<" peak_bytes="<<peak_rss()<<"\n";return 0;
}
#ifndef FE_STAGE529_NO_MAIN
int main(int argc,char** argv){
 std::cout<<std::unitbuf;std::cerr<<std::unitbuf;std::string mode=argc>1?argv[1]:"budget";
 int rc=mode=="budget"?budget_faults():mode=="broad"?broad():mode=="projects"?projects():mode=="rescue"?rescue_gate():1;
 if(!rc)std::cout<<"PASS Stage529 "<<mode<<'\n';return rc;
}

#endif
