#define FE_STAGE530_NO_MAIN
#include "../stage530/qualification.cpp"

// Inspect the generation just published by the strategy under test.
// Do not run another incremental solve before comparing the cache.
static bool published_exact(DFWorld* n,const fortress::load::WorldSnapshot& dense){
 const auto key=n->dynamicLoadCache;if(!key||!n->dynamic_load_matches())return false;
 const auto& r=key->snapshot;
 if(r.selected.tile!=dense.selected.tile||r.selected.excess!=dense.selected.excess||
    std::tie(r.input,r.foundation,r.unresolved,r.geologicalLateral,r.surfaceLateral,r.bridgeInput,r.bridgeReactions,r.bridgeUnresolved,r.groundedSolids,r.groundedSurfaces,r.overloaded)!=
    std::tie(dense.input,dense.foundation,dense.unresolved,dense.geologicalLateral,dense.surfaceLateral,dense.bridgeInput,dense.bridgeReactions,dense.bridgeUnresolved,dense.groundedSolids,dense.groundedSurfaces,dense.overloaded)||
    r.cells.size()!=dense.cells.size()||r.spans.size()!=dense.spans.size())return false;
 size_t candidates=0;
 for(size_t a=0;a<r.cells.size();++a){const auto& x=r.cells[a];const auto& y=dense.cells[a];
  if(std::tie(x.self,x.worker,x.resource,x.incoming,x.rank,x.kind,x.recipe,x.planned,x.blocked)!=
     std::tie(y.self,y.worker,y.resource,y.incoming,y.rank,y.kind,y.recipe,y.planned,y.blocked))return false;
  candidates+=DFWorld::load_candidate_excess(y)!=0;
 }
 for(size_t i=0;i<r.spans.size();++i)if(!equal_load(r.spans[i],dense.spans[i]))return false;
 return candidates==key->candidates.size();
}
static int source_shapes(bool stacked){
 using namespace fortress::load;
 DFConfig cfg{256,256,64,1000,42};World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();CHECK(modes(n));
 int z=n->dwarves[0].z;prepare_spans(*n,z,64);
 const size_t cutoff=n->tiles.size()/192;CHECK(cutoff==21845);
 const std::vector<int> counts=stacked?std::vector<int>{32768}:std::vector<int>{int(cutoff/2),int(cutoff/2+1)};
 for(int count:counts){
  n->items.clear();n->dynamicLoadCache.reset();
  for(int i=0;i<count;++i){int loc=stacked?i%128:i;DFWorld::Item item{};item.type=7;item.tile=n->index(loc%256,64+loc/256,z);n->items.push_back(item);}
  CHECK(paged_exact(n));auto old=n->dynamicLoadCache;
  OverloadCandidate selected;size_t visits=SIZE_MAX;
  if(stacked){
   CHECK(!n->inspect_world_loads_incremental_impl(nullptr,&selected,&visits)&&!visits);
   auto work=n->dynamicLoadCache->work;
   CHECK(work.warm&&!work.detachedPages&&!work.changedSources&&work.fallback==DFWorld::LoadFallback::None);
  }
  for(int i=0;i<count;++i){int loc=stacked?i%128:i;n->items[i].tile=n->index(loc%256,128+loc/256,z);}
  WorldSnapshot dense;CHECK(!n->inspect_world_loads(dense));
  // Same pre-mutation cache and identical authoritative sources.
  n->dynamicLoadCache=old;auto start=std::chrono::steady_clock::now();
  CHECK(!n->inspect_world_loads_incremental_impl(nullptr,&selected,&visits));
  double ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
  CHECK(selected.tile==dense.selected.tile&&selected.excess==dense.selected.excess&&published_exact(n,dense));
  auto work=n->dynamicLoadCache->work;
  if(stacked)CHECK(work.warm&&work.fallback==DFWorld::LoadFallback::None&&!work.changedSources&&work.detachedPages>0&&work.detachedPages<1024);
  else if(size_t(2*count)<cutoff)CHECK(work.fallback!=DFWorld::LoadFallback::SourceCoverage&&work.changedSources==size_t(2*count));
  else CHECK(!work.warm&&!visits&&work.fallback==DFWorld::LoadFallback::SourceCoverage&&work.changedSources==cutoff&&!work.abandonedPages&&work.scratchBytes==64*(n->dwarves.size()+n->items.size()));
  CHECK(work.scratchBytes<=DFWorld::dynamicLoadScratchBudget);
  std::cout<<"SOURCE_SHAPE stacked="<<stacked<<" records="<<count<<" cutoff="<<cutoff<<" changed_checked="<<work.changedSources<<" fallback="<<int(work.fallback)<<" pages="<<work.detachedPages<<" abandoned="<<work.abandonedPages<<" scratch="<<work.scratchBytes<<" adaptive_ms="<<ms<<" direct_exact=PASS\n";
  // Disabled preflight must remain exact as an independent comparison.
  n->dynamicLoadCache=old;
  CHECK(!n->inspect_world_loads_incremental_impl(nullptr,&selected,&visits,DFWorld::dynamicLoadPublicationBudget,DFWorld::dynamicLoadScratchBudget,0,false));
  CHECK(selected.tile==dense.selected.tile&&selected.excess==dense.selected.excess&&published_exact(n,dense));
  CHECK(n->dynamicLoadCache->work.fallback!=DFWorld::LoadFallback::SourceCoverage);
  CHECK(!n->inspect_world_loads_incremental_impl(nullptr,&selected,&visits)&&!visits&&published_exact(n,dense));
  CHECK(n->dynamicLoadCache->work.warm&&!n->dynamicLoadCache->work.detachedPages);
 }
 return 0;
}
int main(int argc,char** argv){
 std::cout<<std::unitbuf;std::cerr<<std::unitbuf;std::string mode=argc>1?argv[1]:"stacked";
 int rc=mode=="stacked"?source_shapes(true):mode=="boundary"?source_shapes(false):mode=="policy"?policy():mode=="projects"?projects():mode=="rescue"?rescue_gate():1;
 if(!rc)std::cout<<"PASS Stage532 "<<mode<<'\n';return rc;
}
