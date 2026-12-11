#define FE_STAGE517_NO_MAIN
#include "../stage517/qualification.cpp"
static bool candidate_exact(DFWorld* n,size_t* visits=nullptr){
 using namespace fortress::load;
 WorldSnapshot dense;if(n->inspect_world_loads(dense))return false;
 OverloadCandidate candidate;size_t visited=SIZE_MAX;
 if(n->inspect_world_loads_incremental_impl(nullptr,&candidate,&visited))return false;
 auto key=n->dynamicLoadCache;if(!key||!n->dynamic_load_matches())return false;
 if(visits)*visits=visited;
 const auto& r=key->snapshot;
 if(candidate.tile!=dense.selected.tile||candidate.excess!=dense.selected.excess||
    r.overloaded!=dense.overloaded||r.input!=dense.input||r.foundation!=dense.foundation||
    r.unresolved!=dense.unresolved||r.cells.size()!=dense.cells.size())return false;
 // Explicitly materialize a warm unchanged snapshot; the candidate-only
 // publication above must have been sufficient to produce every dense field.
 WorldSnapshot copy;if(n->inspect_world_loads_incremental(copy)||!equal_world(dense,copy))return false;
 // Retain the measured candidate-only publication for the caller's telemetry.
 n->dynamicLoadCache=key;return true;
}
static int indexed(){
 using namespace fortress::load;
 DFConfig cfg{8,8,8,1,42};World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();auto initial=snap(n);
 CHECK(!df_journal_begin(n)&&modes(n));int z=n->dwarves[0].z;
 for(int x:{5,1}){
  CHECK(!df_designate_structural_wall(n,x,1,z,4)&&!df_supply_structural_item(n,4,0,0,z)&&wait_built(n,x,1,z,7,x==5?1:2));
  CHECK(!df_set_reconstruction_enabled(n,x,1,z,0));
 }
 CHECK(!df_set_automatic_overload(n,1)&&candidate_exact(n));
 auto previous=n->dynamicLoadCache;size_t visits=0;CHECK(candidate_exact(n,&visits)&&!visits);
 CHECK(!n->dynamicLoadCache->work.ratedCells&&!n->dynamicLoadCache->work.detachedPages);
 for(int x:{1,5})for(int i=0;i<5;++i){
  CHECK(!df_supply_structural_item(n,7,x,1,z+1)&&candidate_exact(n,&visits)&&visits>0);
 }
 auto low=n->index(1,1,z),high=n->index(5,1,z);auto key=n->dynamicLoadCache;
 CHECK(key->candidates.size()==2&&key->snapshot.selected.tile==low);
 // Stronger high-tile root supersedes the equal-excess low-tile tie.
 for(int i=0;i<2;++i)CHECK(!df_supply_structural_item(n,7,5,1,z+1)&&candidate_exact(n));
 CHECK(n->dynamicLoadCache->snapshot.selected.tile==high);
 auto cp=snap(n);int j=df_journal_count(n);auto tick=n->s.tick;
 key=n->dynamicLoadCache;OverloadCandidate sentinel{123,456};
 fail_after=0;int rc=n->inspect_world_loads_incremental_impl(nullptr,&sentinel,nullptr);fail_after=-1;
 CHECK(rc==-3&&sentinel.tile==123&&sentinel.excess==456&&n->dynamicLoadCache==key&&snap(n)==cp);
 CHECK(!df_step(n,1)&&!n->solid(high)&&n->solid(low)&&n->s.tick==tick+1);
 CHECK(!n->dynamic_load_matches()&&candidate_exact(n)&&n->dynamicLoadCache->snapshot.selected.tile==low);
 CHECK(!df_step(n,1)&&!n->solid(low)&&df_journal_count(n)==j&&candidate_exact(n));
 CHECK(n->dynamicLoadCache->candidates.empty()&&checkpoint(n)&&replay_equal(n,initial)&&!df_audit_logistics(n));
 std::cout<<"PAGED_LOAD exact_index=PASS tie=PASS stronger_root=PASS removal=PASS fault=PASS replay=PASS\n";return 0;
}
static int scale(){
 using namespace fortress::load;
 DFConfig cfg{128,64,32,250,42};World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();CHECK(modes(n));
 auto cp=snap(n);CHECK(!cp.empty());
 auto start=std::chrono::steady_clock::now();OverloadCandidate candidate;
 CHECK(!n->inspect_world_loads_incremental_impl(nullptr,&candidate,nullptr)&&n->dynamic_load_matches());
 double cold=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
 auto prior=n->dynamicLoadCache;CHECK(prior->snapshot.cells.size()==262144&&prior->snapshot.cells.size()<=DFWorld::dynamicLoadCellLimit);
 auto& d=n->dwarves[0];auto x=d.x;d.x=(d.x+1)%cfg.width;
 size_t visits=0,alloc=scalar_allocations;auto peak0=peak_rss();start=std::chrono::steady_clock::now();
 CHECK(!n->inspect_world_loads_incremental_impl(nullptr,&candidate,&visits)&&n->dynamic_load_matches());
 double warm=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();alloc=scalar_allocations-alloc;
 auto key=n->dynamicLoadCache;auto work=key->work;auto peak1=peak_rss();
 size_t shared=0,totalPages=0;
 for(size_t a=0;a<n->tiles.size();a+=DFWorld::dynamicLoadPageSize){++totalPages;shared+=prior->snapshot.cells.page_identity(a)==key->snapshot.cells.page_identity(a);}
 CHECK(work.warm&&work.solids==visits&&visits>0&&work.ratedCells>0&&work.ratedCells<n->tiles.size()/100);
 CHECK(work.detachedPages==totalPages-shared&&shared>totalPages/2&&work.detachedPages>0);
 CHECK(candidate_exact(n));
 // The previous publication is immutable and has the original worker load.
 int oldTile=n->index(x,d.y,d.z);CHECK(prior->snapshot.cells[oldTile].worker==key->snapshot.cells[oldTile].worker+worker_weight);
 d.x=x;CHECK(candidate_exact(n)&&snap(n)==cp&&checkpoint(n));
 std::cout<<"PAGED_LOAD cells="<<n->tiles.size()<<" workers="<<n->dwarves.size()<<" graph="<<n->graphSupport<<" cold_ms="<<cold<<" warm_ms="<<warm<<" pages="<<totalPages<<" shared_pages="<<shared<<" detached_pages="<<work.detachedPages<<" rated_cells="<<work.ratedCells<<" dirty_solids="<<work.solids<<" allocations="<<alloc<<" page_payload_bytes="<<totalPages*DFWorld::dynamicLoadPageSize*sizeof(WorldNode)<<" peak_before="<<peak0<<" peak_after="<<peak1<<" differential=PASS immutable=PASS\n";return 0;
}
static int mixed_index(){
 // Use actual public bridge cascade regression and a prepared four-deck
 // span with two adjacent floor nodes to verify phase telemetry.
 using namespace fortress::load;
 DFConfig cfg{8,8,8,1,42};DFWorld w(cfg);w.structuralEnabled=true;w.graphSupport=true;
 for(size_t a=0;a<w.tiles.size();++a)w.tiles[a].material=0;
 for(int x:{1,6})for(int z=0;z<2;++z)w.tiles[w.index(x,2,z)].material=1;
 auto surface=[&](int x,int y,int z,int recipe){int a=w.index(x,y,z);w.constructionTargets.emplace(a,a);w.structuralWorkshops.emplace(a,DFWorld::StructuralWorkshop{recipe});return a;};
 w.bridgePlans.emplace(w.index(1,2,2),w.index(6,2,2));
 for(int x=2;x<=5;++x)surface(x,2,2,13);
 surface(3,3,2,11);int peer=surface(3,4,2,12);
 auto& d=w.dwarves[0];d.x=3;d.y=4;d.z=2;
 CHECK(candidate_exact(&w));
 DFWorld::Item item{};item.type=7;item.tile=peer;w.items.push_back(item);
 CHECK(candidate_exact(&w));auto work=w.dynamicLoadCache->work;
 CHECK(work.floors==2&&work.spans==1&&work.solids>0&&work.ratedCells>0);
 w.items[0].state=4;CHECK(candidate_exact(&w)&&w.dynamicLoadCache->candidates.empty());
 std::cout<<"PAGED_LOAD floor_nodes="<<work.floors<<" spans="<<work.spans<<" solid_nodes="<<work.solids<<" rated_cells="<<work.ratedCells<<" bridge_index=PASS\n";
 return cascade();
}
int main(int argc,char** argv){
 std::cout<<std::unitbuf;std::cerr<<std::unitbuf;std::string mode=argc>1?argv[1]:"indexed";
 int rc=mode=="indexed"?indexed():mode=="scale"?scale():mode=="mixed"?mixed_index():mode=="rescue"?rescue_gate():1;
 if(!rc)std::cout<<"PASS Stage524 "<<mode<<'\n';return rc;
}
