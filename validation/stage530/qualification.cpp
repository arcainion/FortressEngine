#define FE_STAGE529_NO_MAIN
#include "../stage529/qualification.cpp"
static int policy(){
 using namespace fortress::load;
 DFConfig cfg{64,64,16,8,42};World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();CHECK(modes(n));
 CHECK(paged_exact(n));auto old=n->dynamicLoadCache;
 auto& d=n->dwarves[0];d.x=(d.x+1)%cfg.width;
 auto cp=snap(n);int j=df_journal_count(n);WorldSnapshot dense;CHECK(!n->inspect_world_loads(dense));
 OverloadCandidate got{123,456};size_t visits=SIZE_MAX;
 fail_after=0;int rc=n->inspect_world_loads_incremental_impl(nullptr,&got,&visits,DFWorld::dynamicLoadPublicationBudget,0);fail_after=-1;
 CHECK(rc==-3&&got.tile==123&&got.excess==456&&visits==SIZE_MAX&&n->dynamicLoadCache==old&&snap(n)==cp);
 CHECK(!n->inspect_world_loads_incremental_impl(nullptr,&got,&visits,DFWorld::dynamicLoadPublicationBudget,0));
 CHECK(!visits&&got.tile==dense.selected.tile&&got.excess==dense.selected.excess&&n->dynamicLoadCache!=old);
 CHECK(n->dynamicLoadCache->work.fallback==DFWorld::LoadFallback::ScratchBudget&&n->dynamicLoadCache->work.scratchBytes==0&&paged_exact(n));
 n->dynamicLoadCache=old;WorldSnapshot out;
 CHECK(!n->inspect_world_loads_incremental_impl(&out,&got,&visits,0,0)&&!n->dynamicLoadCache&&!visits&&equal_world(out,dense));
 CHECK(snap(n)==cp&&df_journal_count(n)==j&&paged_exact(n));
 n->dynamicLoadCache=old;CHECK(!n->inspect_world_loads_incremental_impl(nullptr,&got,&visits));
 size_t scratch=n->dynamicLoadCache->work.scratchBytes,pages=n->dynamicLoadCache->work.detachedPages;
 CHECK(scratch>0&&pages>0&&visits>0);
 n->dynamicLoadCache=old;
 CHECK(!n->inspect_world_loads_incremental_impl(nullptr,&got,&visits,DFWorld::dynamicLoadPublicationBudget,scratch-1));
 auto work=n->dynamicLoadCache->work;
 CHECK(!visits&&work.fallback==DFWorld::LoadFallback::ScratchBudget&&work.scratchBytes<=scratch-1&&work.abandonedPages>0&&paged_exact(n));
 CHECK(snap(n)==cp&&df_journal_count(n)==j);
 std::cout<<"ADAPTIVE_POLICY warm_scratch="<<scratch<<" late_stop_bytes="<<work.scratchBytes<<" abandoned_pages="<<work.abandonedPages<<" exact_denial=PASS late_stop=PASS dense_failure_rollback=PASS canonical=PASS\n";return 0;
}
static int coverage(){
 using namespace fortress::load;
 DFConfig cfg{256,256,64,1000,42};World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();CHECK(modes(n));int z=n->dwarves[0].z;
 // Prepared diagnostic, not public item ownership or replay.
 prepare_spans(*n,z,64);
 for(int i=0;i<16384;++i){DFWorld::Item item{};item.type=7;item.tile=n->index(i%256,64+i/256,z);n->items.push_back(item);}
 CHECK(paged_exact(n));auto old=n->dynamicLoadCache;
 for(int i=0;i<16384;++i)n->items[i].tile=n->index(i%256,128+i/256,z);
 for(int i=0;i<64;++i)for(int x:{3,5}){DFWorld::Item item{};item.type=7;item.tile=n->index(x,2+2*i,z);n->items.push_back(item);}
 for(size_t i=0;i<n->dwarves.size();++i){auto& d=n->dwarves[i];d.x=int(i%256);d.y=220+int(i/256);}
 OverloadCandidate selected;size_t visits=SIZE_MAX,alloc=scalar_allocations;auto peak0=peak_rss();
 auto start=std::chrono::steady_clock::now();
 // Isolate the original page cutoff independently of the new source preflight.
 CHECK(!n->inspect_world_loads_incremental_impl(nullptr,&selected,&visits,DFWorld::dynamicLoadPublicationBudget,DFWorld::dynamicLoadScratchBudget,0,false));
 double elapsed=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();alloc=scalar_allocations-alloc;
 auto key=n->dynamicLoadCache;CHECK(key);auto work=key->work;auto peak1=peak_rss();
 CHECK(!visits&&!work.warm&&work.fallback==DFWorld::LoadFallback::PageCoverage&&work.abandonedPages==4096&&work.scratchBytes<=DFWorld::dynamicLoadScratchBudget);
 CHECK(old!=key&&paged_exact(n));
 CHECK(!n->inspect_world_loads_incremental_impl(nullptr,&selected,&visits)&&!visits&&n->dynamicLoadCache->work.warm&&!n->dynamicLoadCache->work.detachedPages&&n->dynamicLoadCache->work.fallback==DFWorld::LoadFallback::None);
 auto& d=n->dwarves[0];d.x=(d.x+1)%cfg.width;
 CHECK(!n->inspect_world_loads_incremental_impl(nullptr,&selected,&visits)&&visits>0&&n->dynamicLoadCache->work.warm&&paged_exact(n));
 std::cout<<"ADAPTIVE_MAX cells="<<n->tiles.size()<<" moved_resources=16384 workers=1000 page_cutoff="<<work.abandonedPages<<" scratch_bytes="<<work.scratchBytes<<" elapsed_ms="<<elapsed<<" allocations="<<alloc<<" peak_before="<<peak0<<" peak_after="<<peak1<<" dense_exact=PASS sparse_resume=PASS\n";return 0;
}
#ifndef FE_STAGE530_NO_MAIN
int main(int argc,char** argv){
 std::cout<<std::unitbuf;std::cerr<<std::unitbuf;std::string mode=argc>1?argv[1]:"policy";
 int rc=mode=="policy"?policy():mode=="coverage"?coverage():mode=="broad"?broad():mode=="projects"?projects():mode=="rescue"?rescue_gate():1;
 if(!rc)std::cout<<"PASS Stage530 "<<mode<<'\n';return rc;
}

#endif
