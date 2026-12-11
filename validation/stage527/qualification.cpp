// Retain the qualified actual bridge, mixed and multi-span fixtures in
// this executable; explicit guard survives the nested Stage515 main macro.
#define FE_STAGE523_NO_MAIN
#include "../stage523/qualification.cpp"
static bool candidate_exact(DFWorld* n){
 using namespace fortress::load;
 WorldSnapshot dense;if(n->inspect_world_loads(dense))return false;
 OverloadCandidate candidate;if(n->inspect_world_loads_incremental_impl(nullptr,&candidate,nullptr))return false;
 auto key=n->dynamicLoadCache;if(!key||!n->dynamic_load_matches()||!key->bridgeDependencies)return false;
 if(candidate.tile!=dense.selected.tile||candidate.excess!=dense.selected.excess)return false;
 WorldSnapshot delta;if(n->inspect_world_loads_incremental(delta)||!equal_world(dense,delta))return false;
 n->dynamicLoadCache=key;return true;
}
// Prepared topology, not public construction or ownership evidence.
// Shared bank between adjacent spans, plus isolated spans on separate rows.
static void prepare_spans(DFWorld& w,int z,int rows){
 auto deck=[&](int x,int y){int a=w.index(x,y,z);
  w.constructionTargets.emplace(a,a);
  w.structuralWorkshops.emplace(a,DFWorld::StructuralWorkshop{13});
 };
 for(int i=0;i<rows;++i){
  int y=2+i*2;
  w.bridgePlans.emplace(w.index(1,y,z),w.index(4,y,z));
  w.bridgePlans.emplace(w.index(4,y,z),w.index(7,y,z));
  for(int x:{2,3,5,6})deck(x,y);
 }
}
static int shared_bank(){
 using namespace fortress::load;
 DFConfig cfg{32,64,16,1,42};DFWorld w(cfg);w.structuralEnabled=true;w.graphSupport=true;
 int z=cfg.levels/2,plane=cfg.width*cfg.height;prepare_spans(w,z,20);
 auto& d=w.dwarves[0];d.x=0;d.y=0;d.z=z;
 CHECK(candidate_exact(&w));auto old=w.dynamicLoadCache;const auto& deps=*old->bridgeDependencies;
 const int bank=w.index(4,2,z)-plane,deck=w.index(3,2,z);
 CHECK(deps.deckOwner.size()==80&&deps.footingConsumers.at(bank).size()==2&&old->snapshot.spans.size()==40);
 size_t first=deps.deckOwner.at(deck),second=deps.deckOwner.at(w.index(5,2,z));
 CHECK(first!=second&&old->snapshot.spans[first].nodes[3].anchor&&old->snapshot.spans[second].nodes[0].anchor);
 DFWorld::Item item{};item.type=7;item.tile=deck;w.items.push_back(item);
 CHECK(candidate_exact(&w));auto key=w.dynamicLoadCache;auto work=key->work;
 CHECK(key->bridgeDependencies==old->bridgeDependencies&&work.spans==1&&work.footingRefreshes>=3&&work.detachedSpanPages==1);
 CHECK(key->snapshot.spans[second].deckInput==old->snapshot.spans[second].deckInput);
 CHECK(key->snapshot.spans[second].nodes[0].footingTotal>old->snapshot.spans[second].nodes[0].footingTotal);
 CHECK(key->snapshot.spans[first].nodes[3].footingTotal==key->snapshot.spans[second].nodes[0].footingTotal);
 size_t pages=0,shared=0;
 for(size_t i=0;i<key->snapshot.spans.size();i+=DFWorld::dynamicSpanPageSize){
  ++pages;shared+=key->snapshot.spans.page_identity(i)==old->snapshot.spans.page_identity(i);
 }
 CHECK(pages==3&&shared==2);
 // A direct bank payload refreshes both consumers with no deck transfer.
 w.items[0].tile=w.index(4,2,z);
 CHECK(candidate_exact(&w));w.items[0].state=4;CHECK(candidate_exact(&w));
 auto removed=w.dynamicLoadCache;CHECK(!removed->work.spans&&removed->work.footingRefreshes==2);
 CHECK(removed->snapshot.spans[second].nodes[0].footingTotal==old->snapshot.spans[second].nodes[0].footingTotal);
 // Unchanged candidate query shares all span pages.
 CHECK(candidate_exact(&w)&&!w.dynamicLoadCache->work.detachedSpanPages&&!w.dynamicLoadCache->work.footingRefreshes);
 // Topology mutation must rebuild ownership and footing consumers.
 w.tiles[bank].material=0;CHECK(!w.dynamic_load_matches()&&candidate_exact(&w));
 CHECK(w.dynamicLoadCache->bridgeDependencies!=old->bridgeDependencies&&!w.dynamicLoadCache->bridgeDependencies->footingConsumers.count(bank));
 std::cout<<"BRIDGE_INDEX spans=40 shared_span_pages="<<shared<<" total_span_pages="<<pages<<" dirty_spans="<<work.spans<<" footing_refreshes="<<work.footingRefreshes<<" shared_bank=PASS direct_bank=PASS topology_rebuild=PASS immutable=PASS differential=PASS\n";
 return 0;
}
static int two_million(){
 using namespace fortress::load;
 DFConfig cfg{256,128,64,1000,42};World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();CHECK(modes(n));
 auto cp=snap(n);CHECK(!cp.empty());OverloadCandidate candidate;
 auto start=std::chrono::steady_clock::now();
 CHECK(!n->inspect_world_loads_incremental_impl(nullptr,&candidate,nullptr)&&n->dynamic_load_matches());
 double cold=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
 auto prior=n->dynamicLoadCache;CHECK(prior->snapshot.cells.size()==2097152&&prior->snapshot.cells.size()<=DFWorld::dynamicLoadCellLimit&&n->graphSupport);
 auto& d=n->dwarves[0];auto x=d.x;d.x=(d.x+1)%cfg.width;
 size_t visits=0,alloc=scalar_allocations;auto peak0=peak_rss();start=std::chrono::steady_clock::now();
 CHECK(!n->inspect_world_loads_incremental_impl(nullptr,&candidate,&visits));
 double warm=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();alloc=scalar_allocations-alloc;
 auto work=n->dynamicLoadCache->work;auto peak1=peak_rss();
 CHECK(work.warm&&visits==work.solids&&visits>0&&work.ratedCells<n->tiles.size()/100);
 CHECK(candidate_exact(n));d.x=x;CHECK(candidate_exact(n)&&snap(n)==cp&&checkpoint(n));
 std::cout<<"BRIDGE_SCALE cells="<<n->tiles.size()<<" workers="<<n->dwarves.size()<<" graph="<<n->graphSupport<<" cold_ms="<<cold<<" warm_ms="<<warm<<" dirty_solids="<<visits<<" detached_pages="<<work.detachedPages<<" rated_cells="<<work.ratedCells<<" allocations="<<alloc<<" peak_before="<<peak0<<" peak_after="<<peak1<<" differential=PASS canonical=PASS\n";
 // Separate prepared scaled mixed network, not a public replay claim.
 prior.reset();std::vector<uint8_t>().swap(cp);
 prepare_spans(*n,d.z,32);int deck=n->index(3,2,d.z);
 CHECK(!n->dynamic_load_matches()&&candidate_exact(n));auto mixedOld=n->dynamicLoadCache;
 CHECK(mixedOld->snapshot.spans.size()==64&&mixedOld->bridgeDependencies->deckOwner.size()==128);
 DFWorld::Item item{};item.type=7;item.tile=deck;n->items.push_back(item);
 CHECK(candidate_exact(n));auto mixedKey=n->dynamicLoadCache;auto mixedWork=mixedKey->work;
 CHECK(mixedKey->bridgeDependencies==mixedOld->bridgeDependencies&&mixedWork.spans==1&&mixedWork.detachedSpanPages==1&&mixedWork.footingRefreshes>=3);
 size_t shared=0;for(size_t i=0;i<mixedKey->snapshot.spans.size();i+=DFWorld::dynamicSpanPageSize)
  shared+=mixedKey->snapshot.spans.page_identity(i)==mixedOld->snapshot.spans.page_identity(i);
 CHECK(shared==3);
 n->items.back().state=4;CHECK(candidate_exact(n));
 std::cout<<"BRIDGE_SCALE_MIXED spans=64 deck_tiles=128 dirty_spans="<<mixedWork.spans<<" shared_span_pages="<<shared<<" footing_refreshes="<<mixedWork.footingRefreshes<<" differential=PASS prepared=PASS\n";return 0;
}
#ifndef FE_STAGE527_NO_MAIN
int main(int argc,char** argv){
 std::cout<<std::unitbuf;std::cerr<<std::unitbuf;std::string mode=argc>1?argv[1]:"shared";
 int rc=mode=="shared"?shared_bank():mode=="scale"?two_million():mode=="actual"?actual_bridge():mode=="mixed"?mixed():mode=="retained"?retained():mode=="rescue"?rescue_gate():1;
 if(!rc)std::cout<<"PASS Stage527 "<<mode<<'\n';return rc;
}

#endif
