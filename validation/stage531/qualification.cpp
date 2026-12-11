#define FE_STAGE530_NO_MAIN
#include "../stage530/qualification.cpp"
static int crossover(){
 using namespace fortress::load;
 DFConfig cfg{256,256,64,1000,42};World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();CHECK(modes(n));int z=n->dwarves[0].z;
 // Prepared identical-source benchmark. No gameplay ownership claim.
 prepare_spans(*n,z,64);
 auto originalWorkers=n->dwarves;
 for(int count:{256,4096,8192,16384}){
  n->dwarves=originalWorkers;n->items.clear();n->dynamicLoadCache.reset();
  for(int i=0;i<count;++i){DFWorld::Item item{};item.type=7;item.tile=n->index(i%256,64+i/256,z);n->items.push_back(item);}
  CHECK(paged_exact(n));auto old=n->dynamicLoadCache;
  for(int i=0;i<count;++i)n->items[i].tile=n->index(i%256,128+i/256,z);
  for(size_t i=0;i<n->dwarves.size();++i){auto& d=n->dwarves[i];d.x=int(i%256);d.y=220+int(i/256);}
  double median[3]{};size_t allocation[3]{},detached=0,abandoned=0,changed=0,scratch=0;int reason=0;
  OverloadCandidate expected;WorldSnapshot reference;CHECK(!n->inspect_world_loads(reference));expected=reference.selected;
  reference=WorldSnapshot{};
  for(int strategy=0;strategy<3;++strategy){
   std::array<double,3> times{};std::array<size_t,3> allocs{};
   for(int rep=0;rep<3;++rep){
    n->dynamicLoadCache=old;OverloadCandidate selected;size_t visits=SIZE_MAX;
    auto alloc=scalar_allocations;auto start=std::chrono::steady_clock::now();
    int rc=strategy==0?n->inspect_world_loads_incremental_impl(nullptr,&selected,&visits,DFWorld::dynamicLoadPublicationBudget,SIZE_MAX,SIZE_MAX,false):
           strategy==1?n->inspect_world_loads_incremental_impl(nullptr,&selected,&visits,DFWorld::dynamicLoadPublicationBudget,0):
                       n->inspect_world_loads_incremental_impl(nullptr,&selected,&visits);
    times[rep]=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();allocs[rep]=scalar_allocations-alloc;
    CHECK(!rc&&n->dynamicLoadCache&&selected.tile==expected.tile&&selected.excess==expected.excess);
    auto work=n->dynamicLoadCache->work;
    if(strategy==0){CHECK(work.warm&&work.fallback==DFWorld::LoadFallback::None);detached=work.detachedPages;}
    if(strategy==1)CHECK(!work.warm&&!visits&&work.fallback==DFWorld::LoadFallback::ScratchBudget);
    if(strategy==2){reason=int(work.fallback);abandoned=work.abandonedPages;changed=work.changedSources;scratch=work.scratchBytes;
     CHECK(scratch<=DFWorld::dynamicLoadScratchBudget);
     if(count==16384)CHECK(!visits&&work.fallback==DFWorld::LoadFallback::SourceCoverage&&!abandoned&&changed==size_t(n->tiles.size()/192));
     if(count<=4096)CHECK(work.warm&&work.fallback==DFWorld::LoadFallback::None);
    }
    if(rep==2)CHECK(paged_exact(n));
   }
   std::sort(times.begin(),times.end());std::sort(allocs.begin(),allocs.end());median[strategy]=times[1];allocation[strategy]=allocs[1];
  }
  // Strategy comparisons include optional republishing on dense paths.
  std::cout<<"LOAD_CROSSOVER resources="<<count<<" workers=1000 sparse_ms="<<median[0]<<" dense_ms="<<median[1]<<" adaptive_ms="<<median[2]<<" sparse_alloc="<<allocation[0]<<" dense_alloc="<<allocation[1]<<" adaptive_alloc="<<allocation[2]<<" sparse_pages="<<detached<<" fallback_reason="<<reason<<" abandoned_pages="<<abandoned<<" source_changes_checked="<<changed<<" adaptive_scratch="<<scratch<<" exact=PASS median_of=3\n";
 }
 return 0;
}
static int independent(){
 using namespace fortress::load;
 DFConfig cfg{256,256,64,1,42};World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();CHECK(modes(n));int z=n->dwarves[0].z;
 for(int x:{1,5,9}){
  int kit=(x+3)/4;CHECK(!df_designate_structural_wall(n,x,1,z,4)&&!df_supply_structural_item(n,4,0,0,z)&&wait_built(n,x,1,z,7,kit));
  CHECK(!df_set_reconstruction_enabled(n,x,1,z,0));
 }
 while(n->s.tick%10)CHECK(!df_step(n,1));
 auto initial=snap(n);CHECK(!initial.empty()&&!df_journal_begin(n)&&!df_set_automatic_overload(n,1));
 CHECK(!automatic_overload_boundary(n)&&n->dynamic_load_matches());
 for(int x:{1,5})for(int i=0;i<(x==1?7:5);++i)CHECK(!df_supply_structural_item(n,7,x,1,z+1));
 int a=n->index(1,1,z),b=n->index(5,1,z),c=n->index(9,1,z);
 int tile=-1,uid=0;uint64_t excess=0;CHECK(get(n,tile,uid,excess)&&tile==a&&uid==1);
 // Force exact fallback with both modeled budgets denied. The scheduler
 // subsequently reconstructs its own optional cache as needed.
 OverloadCandidate selected;size_t visited=SIZE_MAX;
 CHECK(!n->inspect_world_loads_incremental_impl(nullptr,&selected,&visited,0,0)&&!n->dynamicLoadCache&&!visited&&selected.tile==a&&selected.excess==excess);
 int j=df_journal_count(n);auto tick=n->s.tick;
 CHECK(!df_step(n,1)&&!n->solid(a)&&n->solid(b)&&n->solid(c)&&n->s.tick==tick+1&&!df_audit_logistics(n));
 while(n->s.tick%10){CHECK(!df_step(n,1)&&n->solid(b)&&n->solid(c)&&!df_audit_logistics(n));}
 CHECK(get(n,tile,uid,excess)&&tile==b&&uid==2);
 CHECK(!df_step(n,1)&&!n->solid(b)&&n->solid(c)&&df_journal_count(n)==j&&!df_audit_logistics(n));
 int recipe=0,id=0;CHECK(df_get_construction_provenance(n,1,1,z,&recipe,&id)==3&&recipe==7&&id==1);
 CHECK(df_get_construction_provenance(n,5,1,z,&recipe,&id)==3&&recipe==7&&id==2);
 CHECK(df_get_construction_provenance(n,9,1,z,&recipe,&id)==2&&recipe==7&&id==3);
 CHECK(paged_exact(n));auto expected=snap(n);std::vector<DFCommand> commands(j);CHECK(df_journal_copy(n,commands.data(),j)==j);
 for(auto cmd:commands)CHECK(cmd.kind!=206);
 auto end=n->s.tick;w.reset();World replay(df_replay(initial.data(),uint32_t(initial.size()),commands.data(),j,end),df_destroy);
 CHECK(replay&&snap(replay.get())==expected&&!df_audit_logistics(replay.get()));
 std::cout<<"INDEPENDENT_MAX cells=4194304 roots=2 unrelated_wall=PASS due_boundary_order=PASS denied_cache=PASS original_kits=PASS replay=PASS commands="<<j<<"\n";return 0;
}
int main(int argc,char** argv){
 std::cout<<std::unitbuf;std::cerr<<std::unitbuf;std::string mode=argc>1?argv[1]:"crossover";
 int rc=mode=="crossover"?crossover():mode=="independent"?independent():mode=="policy"?policy():mode=="projects"?projects():mode=="rescue"?rescue_gate():1;
 if(!rc)std::cout<<"PASS Stage531 "<<mode<<'\n';return rc;
}
