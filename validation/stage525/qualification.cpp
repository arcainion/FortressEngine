#define FE_STAGE517_NO_MAIN
#include "../stage517/qualification.cpp"
static bool exact_candidate(DFWorld* n,bool materialize=true){
 using namespace fortress::load;
 WorldSnapshot dense;if(n->inspect_world_loads(dense))return false;
 OverloadCandidate got; if(n->inspect_world_loads_incremental_impl(nullptr,&got,nullptr))return false;
 auto key=n->dynamicLoadCache;if(!key||!n->dynamic_load_matches())return false;
 const auto& r=key->snapshot;
 size_t count=0;for(const auto& node:dense.cells)if(DFWorld::load_candidate_excess(node))++count;
 if(count!=key->candidates.size()||got.tile!=dense.selected.tile||got.excess!=dense.selected.excess||
    r.overloaded!=dense.overloaded||r.input!=dense.input||r.foundation!=dense.foundation||r.unresolved!=dense.unresolved)return false;
 if(materialize){WorldSnapshot copy;if(n->inspect_world_loads_incremental(copy)||!equal_world(dense,copy))return false;n->dynamicLoadCache=key;}
 return true;
}
static int hierarchy(){
 using namespace fortress::load;
 // Prepared diagnostic: multiple candidate pages, multiple candidates
 // per page, ties, decrement and removal. Not public construction evidence.
 DFConfig cfg{64,64,16,1,42};DFWorld w(cfg);w.structuralEnabled=true;w.graphSupport=true;int z=cfg.levels/2;
 std::vector<int> roots;
 for(int y:{1,2,5,9,17,25})for(int x:{1,3}){
  int a=w.index(x,y,z);w.tiles[a].material=1;w.constructionTargets.emplace(a,a);
  w.structuralWorkshops.emplace(a,DFWorld::StructuralWorkshop{7});roots.push_back(a);
  for(int k=0;k<5;++k){DFWorld::Item item{};item.type=7;item.tile=a+cfg.width*cfg.height;w.items.push_back(item);}
 }
 CHECK(exact_candidate(&w)&&w.dynamicLoadCache->candidates.size()==roots.size());
 auto initial=w.dynamicLoadCache;CHECK(initial->snapshot.selected.tile==roots.front());
 // One candidate changes on a distant page; only its leaf and ancestors
 // may change, not the entire index. Earlier publication remains immutable.
 DFWorld::Item extra{};extra.type=7;extra.tile=roots.back()+cfg.width*cfg.height;w.items.push_back(extra);
 CHECK(exact_candidate(&w));auto key=w.dynamicLoadCache;auto work=key->work;
 CHECK(key->snapshot.selected.tile==roots.back()&&initial->snapshot.selected.tile==roots.front());
 CHECK(work.candidatePages==1&&work.candidateScannedCells==DFWorld::dynamicLoadPageSize&&work.candidateTreeWrites>0&&work.candidateTreeWrites<=16);
 size_t shared=0,pages=0;for(size_t p=0;p<key->candidates.tree.size();p+=64){++pages;shared+=initial->candidates.tree.page_identity(p)==key->candidates.tree.page_identity(p);}
 CHECK(shared>0&&shared<pages);
 w.items.back().state=4;CHECK(exact_candidate(&w)&&w.dynamicLoadCache->snapshot.selected.tile==roots.front());
 for(int i=0;i<5;++i)w.items[i].state=4;
 CHECK(exact_candidate(&w)&&w.dynamicLoadCache->candidates.size()==roots.size()-1&&w.dynamicLoadCache->snapshot.selected.tile==roots[1]);
 for(auto& item:w.items)item.state=4;
 CHECK(exact_candidate(&w)&&w.dynamicLoadCache->candidates.empty()&&w.dynamicLoadCache->snapshot.selected.tile==-1);
 CHECK(initial->candidates.size()==roots.size());
 std::cout<<"CANDIDATE_TREE roots="<<roots.size()<<" shared_tree_pages="<<shared<<" tree_pages="<<pages<<" changed_leaves="<<work.candidatePages<<" summary_writes="<<work.candidateTreeWrites<<" tie=PASS removal=PASS immutable=PASS differential=PASS\n";return 0;
}
static int active(){
 DFConfig cfg{8,8,8,1,42};World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();auto initial=snap(n);
 CHECK(!df_journal_begin(n)&&modes(n));int z=n->dwarves[0].z;
 CHECK(!df_designate_structural_wall(n,1,1,z,4)&&!df_supply_structural_item(n,4,0,0,z)&&wait_built(n,1,1,z,7,1));
 CHECK(!df_set_reconstruction_enabled(n,1,1,z,0));
 CHECK(!df_designate_structural_wall(n,5,2,z,4)&&!df_supply_structural_item(n,4,0,0,z));
 int activeSlot=-1,activeStage=-1;
 for(int t=0;t<150;++t){
  CHECK(!df_step(n,1)&&!df_audit_logistics(n));int slot=n->hauling[0];
  if(slot>=0&&n->items[slot].state==2&&n->public_id(slot)==2){activeSlot=slot;activeStage=n->items[slot].destination;break;}
 }
 CHECK(activeSlot>=0&&activeStage>=0);
 CHECK(!df_set_automatic_overload(n,1)&&!automatic_overload_boundary(n));
 auto cache=n->dynamicLoadCache;auto cert=n->loadNegativeCertificate;
 CHECK(cache&&cert&&cert->sharedTerrain&&cert->terrain.empty()&&cert->sharedTerrain.get()==&cache->topology->terrain&&n->load_negative_matches());
 for(int i=0;i<5;++i)CHECK(!df_supply_structural_item(n,7,1,1,z+1)&&exact_candidate(n));
 auto before=snap(n);auto key=n->dynamicLoadCache;fortress::load::OverloadCandidate sentinel{12,34};
 fail_after=0;int rc=n->inspect_world_loads_incremental_impl(nullptr,&sentinel,nullptr);fail_after=-1;
 CHECK(rc==-3&&sentinel.tile==12&&sentinel.excess==34&&n->dynamicLoadCache==key&&snap(n)==before);
 CHECK(!automatic_overload_boundary(n)&&!n->solid(n->index(1,1,z))&&!df_audit_logistics(n));
 CHECK(n->hauling[0]==activeSlot&&n->items[activeSlot].destination==activeStage&&n->items[activeSlot].state==2&&n->public_id(activeSlot)==2);
 int recipe=0,id=0;CHECK(df_get_construction_provenance(n,1,1,z,&recipe,&id)==3&&recipe==7&&id==1);
 CHECK(checkpoint(n)&&exact_candidate(n));
 // Boundary is internal, so replay after this point is tested separately
 // by the retained real cascade/scheduled suites, not by this fixture.
 std::cout<<"CANDIDATE_TREE active_project=PASS carried_uid=PASS shared_terrain=PASS rollback=PASS canonical=PASS\n";return 0;
}
static int scale(){
 using namespace fortress::load;
 DFConfig cfg{128,128,32,500,42};World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();CHECK(modes(n));
 auto cp=snap(n);CHECK(!cp.empty());
 OverloadCandidate selected;auto start=std::chrono::steady_clock::now();
 CHECK(!n->inspect_world_loads_incremental_impl(nullptr,&selected,nullptr)&&n->dynamic_load_matches());
 double cold=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
 auto prior=n->dynamicLoadCache;CHECK(prior->snapshot.cells.size()==524288&&prior->snapshot.cells.size()<=DFWorld::dynamicLoadCellLimit&&n->graphSupport);
 auto& d=n->dwarves[0];auto oldx=d.x;d.x=(d.x+1)%cfg.width;
 size_t visits=0,alloc=scalar_allocations;auto peak0=peak_rss();start=std::chrono::steady_clock::now();
 CHECK(!n->inspect_world_loads_incremental_impl(nullptr,&selected,&visits));
 double warm=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();alloc=scalar_allocations-alloc;
 auto key=n->dynamicLoadCache;auto work=key->work;auto peak1=peak_rss();
 CHECK(work.warm&&work.solids==visits&&visits>0&&work.scratchPages>0&&work.scratchPages<n->tiles.size()/DFWorld::dynamicLoadPageSize/2);
 CHECK(work.ratedCells>0&&!work.candidatePages&&!work.candidateTreeWrites&&work.detachedPages<=work.scratchPages);
 CHECK(exact_candidate(n));d.x=oldx;CHECK(exact_candidate(n)&&snap(n)==cp&&checkpoint(n));
 // Unannounced material/stair edits must miss even without dirty hooks.
 int a=n->index(0,0,d.z-1);auto material=n->tiles[a].material;n->tiles[a].material=0;
 CHECK(!n->dynamic_load_matches());n->tiles[a].material=material;CHECK(n->dynamic_load_matches());
 a=n->index(0,0,d.z);auto stairs=n->tiles[a].stairs;n->tiles[a].stairs=!stairs;
 CHECK(!n->dynamic_load_matches());n->tiles[a].stairs=stairs;CHECK(n->dynamic_load_matches());
 std::cout<<"CANDIDATE_TREE cells="<<n->tiles.size()<<" workers="<<n->dwarves.size()<<" cold_ms="<<cold<<" warm_ms="<<warm<<" dirty_solids="<<visits<<" scratch_pages="<<work.scratchPages<<" detached_pages="<<work.detachedPages<<" rated_cells="<<work.ratedCells<<" allocations="<<alloc<<" peak_before="<<peak0<<" peak_after="<<peak1<<" exact_terrain=PASS differential=PASS\n";return 0;
}
int main(int argc,char** argv){
 std::cout<<std::unitbuf;std::cerr<<std::unitbuf;std::string mode=argc>1?argv[1]:"hierarchy";
 int rc=mode=="hierarchy"?hierarchy():mode=="active"?active():mode=="scale"?scale():mode=="cascade"?cascade():mode=="rescue"?rescue_gate():1;
 if(!rc)std::cout<<"PASS Stage525 "<<mode<<'\n';return rc;
}
