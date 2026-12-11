#define FE_STAGE527_NO_MAIN
#include "../stage527/qualification.cpp"
static bool paged_exact(DFWorld* n){
 using namespace fortress::load;
 WorldSnapshot dense;if(n->inspect_world_loads(dense))return false;
 OverloadCandidate selected;if(n->inspect_world_loads_incremental_impl(nullptr,&selected,nullptr))return false;
 auto key=n->dynamicLoadCache;if(!key||!n->dynamic_load_matches())return false;
 const auto& r=key->snapshot;
 if(selected.tile!=dense.selected.tile||selected.excess!=dense.selected.excess||
    r.selected.tile!=dense.selected.tile||r.selected.excess!=dense.selected.excess||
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
static int full_scale(){
 using namespace fortress::load;
 DFConfig cfg{256,256,64,1000,42};World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();CHECK(modes(n));
 CHECK(n->tiles.size()==DFWorld::dynamicLoadCellLimit&&n->graphSupport);
 auto cp=snap(n);CHECK(!cp.empty());OverloadCandidate candidate;
 auto start=std::chrono::steady_clock::now();CHECK(!n->inspect_world_loads_incremental_impl(nullptr,&candidate,nullptr)&&n->dynamic_load_matches());
 double cold=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
 auto prior=n->dynamicLoadCache;const auto& key=prior->topology->terrain;size_t blocks=0,scalar=0,miss=0;
 start=std::chrono::steady_clock::now();CHECK(n->load_terrain_matches_block(key,&blocks,&miss)&&miss==SIZE_MAX);
 double blockMs=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
 start=std::chrono::steady_clock::now();CHECK(n->load_terrain_matches_scalar(key,&scalar,&miss)&&miss==SIZE_MAX&&blocks==scalar);
 double scalarMs=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
 auto& d=n->dwarves[0];auto x=d.x;d.x=(d.x+1)%cfg.width;
 size_t visited=0,alloc=scalar_allocations;auto peak0=peak_rss();start=std::chrono::steady_clock::now();
 CHECK(!n->inspect_world_loads_incremental_impl(nullptr,&candidate,&visited));
 double warm=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();alloc=scalar_allocations-alloc;
 auto work=n->dynamicLoadCache->work;auto peak1=peak_rss();
 CHECK(work.warm&&visited==work.solids&&visited>0&&work.ratedCells<n->tiles.size()/100&&work.detachedPages>0&&paged_exact(n));
 d.x=x;CHECK(paged_exact(n)&&snap(n)==cp);
 // Compare restored state with no serialized cache, while avoiding
 // simultaneous dense diagnostic copies and multiple full active worlds.
 prior.reset();w.reset();World restored(df_load(cp.data(),uint32_t(cp.size())),df_destroy);
 CHECK(restored&&!restored->dynamicLoadCache&&snap(restored.get())==cp&&paged_exact(restored.get()));
 std::cout<<"MAX_INCREMENTAL cells="<<restored->tiles.size()<<" workers="<<restored->dwarves.size()<<" graph="<<restored->graphSupport<<" cold_ms="<<cold<<" warm_ms="<<warm<<" block_ms="<<blockMs<<" scalar_ms="<<scalarMs<<" dirty_solids="<<visited<<" detached_pages="<<work.detachedPages<<" rated_cells="<<work.ratedCells<<" allocations="<<alloc<<" peak_before="<<peak0<<" peak_after="<<peak1<<" differential=PASS canonical=PASS\n";
 return 0;
}
static int max_mixed(){
 using namespace fortress::load;
 DFConfig cfg{256,256,64,1000,42};World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();CHECK(modes(n));
 int z=n->dwarves[0].z;prepare_spans(*n,z,64);
 // Add actual surface classes in a prepared topology; this fixture tests
 // load computation, not authoritative construction or resource replay.
 auto floor=[&](int x,int y){int a=n->index(x,y,z);n->constructionTargets.emplace(a,a);n->structuralWorkshops.emplace(a,DFWorld::StructuralWorkshop{11});return a;};
 int a=floor(2,3),b=floor(3,3);
 CHECK(paged_exact(n));auto old=n->dynamicLoadCache;
 CHECK(old->snapshot.spans.size()==128&&old->bridgeDependencies->deckOwner.size()==256);
 DFWorld::Item item{};item.type=7;item.tile=n->index(3,2,z);n->items.push_back(item);
 CHECK(!n->inspect_world_loads_incremental_impl(nullptr,nullptr,nullptr));auto key=n->dynamicLoadCache;auto work=key->work;
 CHECK(work.spans==1&&work.detachedSpanPages==1&&work.footingRefreshes>=3&&key->bridgeDependencies==old->bridgeDependencies&&paged_exact(n));
 n->items.back().tile=b;CHECK(paged_exact(n));n->items.back().state=4;CHECK(paged_exact(n));
 size_t shared=0;for(size_t i=0;i<key->snapshot.spans.size();i+=DFWorld::dynamicSpanPageSize)
  shared+=key->snapshot.spans.page_identity(i)==old->snapshot.spans.page_identity(i);
 CHECK(shared==7&&a!=b);
 std::cout<<"MAX_MIXED spans=128 decks=256 shared_span_pages="<<shared<<" dirty_spans="<<work.spans<<" footing_refreshes="<<work.footingRefreshes<<" prepared=PASS differential=PASS\n";return 0;
}
static int maximum_replay(){
 using namespace fortress::load;
 DFConfig cfg{256,256,64,1,42};World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();CHECK(modes(n));
 int z=n->dwarves[0].z;
 CHECK(!df_designate_structural_wall(n,1,1,z,4)&&!df_supply_structural_item(n,4,0,0,z)&&wait_built(n,1,1,z,7,1));
 CHECK(!df_set_reconstruction_enabled(n,1,1,z,0));
 while(n->s.tick%10)CHECK(!df_step(n,1));
 auto initial=snap(n);CHECK(!initial.empty()&&!df_journal_begin(n)&&!df_set_automatic_overload(n,1));
 CHECK(!automatic_overload_boundary(n)&&n->dynamic_load_matches()&&n->load_negative_matches());
 for(int i=0;i<5;++i)CHECK(!df_supply_structural_item(n,7,1,1,z+1));
 int tile=-1,uid=0;uint64_t excess=0;CHECK(get(n,tile,uid,excess)&&tile==n->index(1,1,z)&&uid==1&&excess>0);
 OverloadCandidate selected;CHECK(!n->inspect_world_loads_incremental_impl(nullptr,&selected,nullptr)&&selected.tile==tile&&selected.excess==excess&&n->dynamicLoadCache->work.warm);
 auto key=n->dynamicLoadCache;auto loaded=snap(n);auto tick=n->s.tick;int j=df_journal_count(n);
 fail_after=0;int rc=df_step(n,1);fail_after=-1;
 CHECK(rc==-3&&n->s.tick==tick&&snap(n)==loaded&&df_journal_count(n)==j&&n->dynamicLoadCache==key);
 key.reset();std::vector<uint8_t>().swap(loaded);
 CHECK(!df_step(n,1)&&n->s.tick==tick+1&&!n->solid(tile)&&df_journal_count(n)==j&&!df_audit_logistics(n));
 int recipe=0,id=0;CHECK(df_get_construction_provenance(n,1,1,z,&recipe,&id)==3&&recipe==7&&id==1);
 auto expected=snap(n);std::vector<DFCommand> commands(j);CHECK(df_journal_copy(n,commands.data(),j)==j);
 for(auto c:commands)CHECK(c.kind!=206);
 auto end=n->s.tick;w.reset();
 World replay(df_replay(initial.data(),uint32_t(initial.size()),commands.data(),int(commands.size()),end),df_destroy);
 CHECK(replay&&snap(replay.get())==expected&&!df_audit_logistics(replay.get()));
 CHECK(df_get_construction_provenance(replay.get(),1,1,z,&recipe,&id)==3&&recipe==7&&id==1);
 std::cout<<"MAX_REPLAY cells=4194304 workers=1 actual_wall=PASS warm_candidate=PASS rollback=PASS original_kit=PASS byte_identical_replay=PASS commands="<<j<<" peak_bytes="<<peak_rss()<<"\n";return 0;
}
#ifndef FE_STAGE528_NO_MAIN
int main(int argc,char** argv){
 std::cout<<std::unitbuf;std::cerr<<std::unitbuf;std::string mode=argc>1?argv[1]:"maximum";
 int rc=mode=="maximum"?full_scale():mode=="mixed"?max_mixed():mode=="replay"?maximum_replay():mode=="shared"?shared_bank():mode=="actual"?actual_bridge():mode=="rescue"?rescue_gate():1;
 if(!rc)std::cout<<"PASS Stage528 "<<mode<<'\n';return rc;
}

#endif
