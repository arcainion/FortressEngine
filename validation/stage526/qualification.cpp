#define FE_STAGE517_NO_MAIN
#include "../stage517/qualification.cpp"
static bool exact_candidate(DFWorld* n){
 using namespace fortress::load;
 WorldSnapshot dense;if(n->inspect_world_loads(dense))return false;
 OverloadCandidate candidate;if(n->inspect_world_loads_incremental_impl(nullptr,&candidate,nullptr))return false;
 auto key=n->dynamicLoadCache;if(!key||!n->dynamic_load_matches())return false;
 if(candidate.tile!=dense.selected.tile||candidate.excess!=dense.selected.excess)return false;
 WorldSnapshot delta;if(n->inspect_world_loads_incremental(delta)||!equal_world(dense,delta))return false;
 n->dynamicLoadCache=key;return true;
}
static bool scalar_terrain(const DFWorld* n,const std::vector<uint8_t>& key){
 if(key.size()!=n->tiles.chunks.size()*DFWorld::ChunkGrid::volume)return false;
 size_t at=0;for(const auto& chunk:n->tiles.chunks)for(const auto& t:*chunk)
  if(key[at++]!=uint8_t((t.material==1?1:t.material==2?2:0)|(t.stairs?4:0)))return false;
 return true;
}
static int chunks(){
 using namespace fortress::load;
 DFConfig cfg{19,17,21,3,42};World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();CHECK(modes(n));
 auto cp=snap(n);CHECK(exact_candidate(n));auto cache=n->dynamicLoadCache;const auto& key=cache->topology->terrain;
 size_t checked=0,mismatch=0;CHECK(n->load_terrain_matches(key,&checked,&mismatch)&&checked==n->tiles.chunks.size()&&mismatch==SIZE_MAX&&scalar_terrain(n,key));
 // A retained mutable reference, without revision or identity change,
 // must be seen even if it was acquired before certificate validation.
 for(int a:{n->index(0,0,0),n->index(18,16,20),n->index(16,0,16)}){
  auto& tile=n->tiles[a];auto old=tile;auto chunk=n->tiles.chunk_index(a);auto rev=n->tiles.revisions[chunk];
  CHECK(n->load_terrain_matches(key));
  tile.material=tile.material==1?0:1;
  CHECK(n->tiles.revisions[chunk]==rev&&!n->load_terrain_matches(key,&checked,&mismatch)&&mismatch==chunk&&checked==chunk+1&&!scalar_terrain(n,key)&&!n->dynamic_load_matches());
  tile=old;CHECK(n->load_terrain_matches(key));
  tile.stairs=tile.stairs?0:1;
  CHECK(!n->load_terrain_matches(key,&checked,&mismatch)&&mismatch==chunk&&!scalar_terrain(n,key));
  tile=old;tile.temperature+=1;CHECK(n->load_terrain_matches(key)&&scalar_terrain(n,key));tile=old;
 }
 // Include padding on non-multiple-of-16 dimensions. Prepared internal
 // perturbation only, restored before the canonical state comparison.
 auto k=n->tiles.chunks.size()-1;auto& block=*n->tiles.chunks[k];
 auto old=block.back();block.back().stairs=old.stairs?0:1;
 CHECK(!n->load_terrain_matches(key,&checked,&mismatch)&&mismatch==k&&!scalar_terrain(n,key));block.back()=old;
 auto count=scalar_allocations;fail_after=0;bool match=n->load_terrain_matches(key,&checked,&mismatch);fail_after=-1;
 CHECK(match&&scalar_allocations==count&&snap(n)==cp&&exact_candidate(n));
 std::cout<<"TERRAIN_CHUNKS cells="<<n->tiles.size()<<" chunks="<<checked<<" partial_padding=PASS retained_reference=PASS scalar_oracle=PASS nonstructural_edit=PASS zero_alloc=PASS canonical=PASS\n";return 0;
}
static int projects(){
 using namespace fortress::load;
 DFConfig cfg{8,8,8,3,42};World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();auto initial=snap(n);
 CHECK(!df_journal_begin(n)&&modes(n));int z=n->dwarves[0].z;
 CHECK(!df_designate_structural_wall(n,1,1,z,4)&&!df_supply_structural_item(n,4,0,0,z)&&wait_built(n,1,1,z,7,1));
 CHECK(!df_set_reconstruction_enabled(n,1,1,z,0)&&!df_set_automatic_overload(n,1));
 CHECK(!automatic_overload_boundary(n)&&n->load_negative_matches());
 // A genuine public stair edit with unchanged dynamic sources must miss
 // the shared terrain certificate; both derived caches are reconstructed.
 auto key=n->dynamicLoadCache;CHECK(key&&n->loadNegativeCertificate->sharedTerrain.get()==&key->topology->terrain);
 CHECK(!df_set_stairs(n,0,0,z));bool mismatch=false;
 CHECK(!n->load_negative_matches(&mismatch)&&mismatch);
 CHECK(!automatic_overload_boundary(n)&&n->dynamicLoadCache!=key&&n->load_negative_matches());
 CHECK(!df_designate_structural_wall(n,5,2,z,4)&&!df_designate_structural_wall(n,5,5,z,4));
 CHECK(!df_supply_structural_item(n,4,0,0,z)&&!df_supply_structural_item(n,4,2,0,z));
 std::vector<std::tuple<int,int,int>> carried;int recipe=0,id=0;
 for(int t=0;t<100;++t){
  CHECK(!df_step(n,1)&&!df_audit_logistics(n));carried.clear();
  for(int i=0;i<int(n->hauling.size());++i){int slot=n->hauling[i];if(slot>=0&&n->items[slot].state==2&&n->public_id(slot)>=2&&n->public_id(slot)<=3)
   carried.emplace_back(i,slot,n->items[slot].destination);}
  if(!carried.empty()&&df_get_construction_provenance(n,5,2,z,&recipe,&id)==1&&df_get_construction_provenance(n,5,5,z,&recipe,&id)==1)break;
 }
 CHECK(!carried.empty()&&df_get_construction_provenance(n,5,2,z,&recipe,&id)==1&&df_get_construction_provenance(n,5,5,z,&recipe,&id)==1);
 CHECK(exact_candidate(n));
 for(int i=0;i<5;++i)CHECK(!df_supply_structural_item(n,7,1,1,z+1)&&exact_candidate(n));
 auto cp=snap(n);World control(df_load(cp.data(),uint32_t(cp.size())),df_destroy);CHECK(control);
 // An internal boundary on a checkpoint verifies reservations without
 // conflating normal worker movement. Actual public tick runs separately.
 CHECK(!automatic_overload_boundary(control.get())&&!control->solid(n->index(1,1,z))&&!df_audit_logistics(control.get()));
 for(auto c:carried){int worker,slot,dest;std::tie(worker,slot,dest)=c;
  CHECK(control->hauling[worker]==slot&&control->items[slot].destination==dest&&control->items[slot].state==2&&control->public_id(slot)==n->public_id(slot));}
 CHECK(!df_step(n,1)&&!n->solid(n->index(1,1,z))&&!df_audit_logistics(n)&&replay_equal(n,initial)&&checkpoint(n));
 CHECK(df_get_construction_provenance(n,1,1,z,&recipe,&id)==3&&recipe==7&&id==1);
 int a=0,b=0;for(int t=0;t<400;++t){
  if(df_get_construction_provenance(n,5,2,z,&recipe,&a)==2&&df_get_construction_provenance(n,5,5,z,&recipe,&b)==2)break;
  CHECK(!df_step(n,1)&&!df_audit_logistics(n));
 }
 CHECK(df_get_construction_provenance(n,5,2,z,&recipe,&a)==2&&df_get_construction_provenance(n,5,5,z,&recipe,&b)==2);
 CHECK(a!=b&&std::min(a,b)==2&&std::max(a,b)==3&&checkpoint(n)&&replay_equal(n,initial)&&exact_candidate(n));
 std::cout<<"TERRAIN_PROJECTS workers=3 concurrent_pending=2 carried_at_boundary="<<carried.size()<<" shared_miss=PASS original_kits=PASS autonomous_completion=PASS replay=PASS\n";return 0;
}
static int million(){
 using namespace fortress::load;
 DFConfig cfg{128,128,64,1000,42};World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();CHECK(modes(n));
 auto cp=snap(n);CHECK(!cp.empty());OverloadCandidate selected;
 auto start=std::chrono::steady_clock::now();CHECK(!n->inspect_world_loads_incremental_impl(nullptr,&selected,nullptr)&&n->dynamic_load_matches());
 double cold=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
 auto prior=n->dynamicLoadCache;CHECK(prior->snapshot.cells.size()==1048576&&prior->snapshot.cells.size()<=DFWorld::dynamicLoadCellLimit&&n->graphSupport);
 const auto& terrain=prior->topology->terrain;size_t checked=0,mismatch=0;
 start=std::chrono::steady_clock::now();CHECK(n->load_terrain_matches_block(terrain,&checked,&mismatch));
 double blockMs=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
 start=std::chrono::steady_clock::now();CHECK(scalar_terrain(n,terrain));
 double scalarMs=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
 auto& d=n->dwarves[0];auto x=d.x;d.x=(d.x+1)%cfg.width;
 size_t visits=0,alloc=scalar_allocations;auto peak0=peak_rss();start=std::chrono::steady_clock::now();
 CHECK(!n->inspect_world_loads_incremental_impl(nullptr,&selected,&visits));
 double warm=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();alloc=scalar_allocations-alloc;
 auto current=n->dynamicLoadCache;auto work=current->work;auto peak1=peak_rss();
 CHECK(work.warm&&visits==work.solids&&visits>0&&work.detachedPages>0&&work.ratedCells<n->tiles.size()/100);
 CHECK(checked==n->tiles.chunks.size()&&mismatch==SIZE_MAX&&exact_candidate(n));
 d.x=x;CHECK(exact_candidate(n)&&snap(n)==cp&&checkpoint(n));
 std::cout<<"TERRAIN_MILLION cells="<<n->tiles.size()<<" workers="<<n->dwarves.size()<<" graph="<<n->graphSupport<<" chunks="<<checked<<" block_ms="<<blockMs<<" scalar_ms="<<scalarMs<<" cold_ms="<<cold<<" warm_ms="<<warm<<" dirty_solids="<<visits<<" detached_pages="<<work.detachedPages<<" rated_cells="<<work.ratedCells<<" allocations="<<alloc<<" peak_before="<<peak0<<" peak_after="<<peak1<<" differential=PASS checkpoint=PASS\n";return 0;
}
int main(int argc,char** argv){
 std::cout<<std::unitbuf;std::cerr<<std::unitbuf;std::string mode=argc>1?argv[1]:"chunks";
 int rc=mode=="chunks"?chunks():mode=="projects"?projects():mode=="million"?million():mode=="cascade"?cascade():mode=="rescue"?rescue_gate():1;
 if(!rc)std::cout<<"PASS Stage526 "<<mode<<'\n';return rc;
}
