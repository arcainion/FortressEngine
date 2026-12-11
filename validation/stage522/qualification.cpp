#define FE_STAGE517_NO_MAIN
#include "../stage517/qualification.cpp"
static bool compare_incremental(DFWorld* n,bool expectWarm,size_t* count=nullptr,double* ms=nullptr){
 if(n->dynamic_load_matches()!=expectWarm)return false;
 auto previous=n->dynamicLoadCache;
 WorldSnapshot dense,delta;if(n->inspect_world_loads(dense)||n->dynamicLoadCache!=previous)return false;
 size_t visited=SIZE_MAX;auto start=std::chrono::steady_clock::now();
 if(n->inspect_world_loads_incremental(delta,&visited))return false;
 if(ms)*ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
 if(count)*count=visited;
 return equal_world(dense,delta)&&(!expectWarm||n->dynamic_load_matches());
}
static int physical(){
 DFConfig cfg{8,8,8,1,42};World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();auto initial=snap(n);
 CHECK(!df_journal_begin(n)&&modes(n));int z=n->dwarves[0].z;
 CHECK(!df_designate_structural_wall(n,1,1,z,4)&&!df_supply_structural_item(n,4,0,0,z)&&wait_built(n,1,1,z,7,1));
 CHECK(!df_set_reconstruction_enabled(n,1,1,z,0)&&!df_set_automatic_overload(n,1));
 size_t visited=0;CHECK(!automatic_overload_boundary(n)&&n->dynamic_load_matches()&&n->load_negative_matches());
 auto before=snap(n);CHECK(compare_incremental(n,true,&visited)&&!visited&&snap(n)==before);
 for(int i=0;i<5;++i){
  CHECK(!df_supply_structural_item(n,7,1,1,z+1)&&!n->load_negative_matches()&&compare_incremental(n,true,&visited)&&visited>0);
 }
 int tile=-1,uid=0;uint64_t excess=0;CHECK(get(n,tile,uid,excess)&&tile==n->index(1,1,z)&&uid==1&&excess>0);
 auto loaded=snap(n);auto tick=n->s.tick;int j=df_journal_count(n);auto key=n->dynamicLoadCache;
 fail_after=0;int rc=df_step(n,1);fail_after=-1;
 CHECK(rc==-3&&snap(n)==loaded&&n->s.tick==tick&&df_journal_count(n)==j&&n->dynamicLoadCache==key);
 CHECK(!df_step(n,1)&&!n->solid(tile)&&!n->dynamic_load_matches()&&df_journal_count(n)==j);
 int recipe=0,id=0;CHECK(df_get_construction_provenance(n,1,1,z,&recipe,&id)==3&&recipe==7&&id==1);
 CHECK(compare_incremental(n,false)&&compare_incremental(n,true)&&checkpoint(n)&&replay_equal(n,initial)&&!df_audit_logistics(n));
 auto after=snap(n);World restored(df_load(after.data(),uint32_t(after.size())),df_destroy);
 CHECK(restored&&!restored->dynamicLoadCache&&compare_incremental(restored.get(),false)&&snap(restored.get())==after);
 std::cout<<"DIRTY_LOAD physical=PASS overload=PASS fault=PASS canonical=PASS replay=PASS\n";return 0;
}
// Diagnostic geometry deliberately isolates a two-way horizontal split,
// downstream reconvergence, ungrounded rock, blocked rock and open payloads.
// No public ownership or replay claim is made for this prepared fixture.
static int splits(){
 using namespace fortress::load;
 DFConfig cfg{8,8,8,1,42};DFWorld w(cfg);w.structuralEnabled=true;w.graphSupport=true;
 for(size_t a=0;a<w.tiles.size();++a)w.tiles[a].material=0;
 auto stone=[&](int x,int y,int z){int a=w.index(x,y,z);w.tiles[a].material=1;return a;};
 stone(2,2,0);stone(1,2,0);stone(3,2,0);stone(1,2,1);stone(3,2,1);
 int center=stone(2,2,1); // remove its direct footing for two-way split
 w.tiles[w.index(2,2,0)].material=0;
 int floating=stone(6,6,3),blocked=stone(5,5,1);w.destroyedColumns.insert(blocked);
 auto& d=w.dwarves[0];d.x=2;d.y=2;d.z=2;
 CHECK(compare_incremental(&w,false)&&w.dynamic_load_matches());
 CHECK(w.dynamicLoadCache->snapshot.cells[center].rank==2&&w.dynamicLoadCache->snapshot.geologicalLateral>0);
 // 21-unit tool added above center changes the odd integer remainder.
 DFWorld::Item item{};item.type=7;item.tile=w.index(2,2,2);w.items.push_back(item);
 size_t visited=0;CHECK(compare_incremental(&w,true,&visited)&&visited==5);
 // Move the item from the split to a floating support; then to a void,
 // foundation open cell and blocked solid; retirement removes its load.
 for(int a:{floating,w.index(6,6,4),w.index(7,7,0),blocked,w.index(0,0,5),center}){
  w.items[0].tile=a;CHECK(compare_incremental(&w,true,&visited));
 }
 w.items[0].state=4;CHECK(compare_incremental(&w,true));
 d.health=0;CHECK(compare_incremental(&w,true));d.health=10000;CHECK(compare_incremental(&w,true));
 // A surface introduction must invalidate the exact topology key and
 // rebuild from dense before v5.14 may reuse the mixed solution.
 int a=w.index(4,4,1);w.constructionTargets.emplace(a,a);
 w.structuralWorkshops.emplace(a,DFWorld::StructuralWorkshop{11});
 CHECK(compare_incremental(&w,false)&&w.dynamic_load_matches()&&compare_incremental(&w,true));
 std::cout<<"DIRTY_LOAD odd_split=PASS source_removal=PASS floating=PASS blocked=PASS surface_rebuild=PASS\n";return 0;
}
static int scale(){
 DFConfig cfg{64,64,17,128,42};World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();CHECK(modes(n));
 auto before=snap(n);double cold=0,warm=0;size_t visited=0;
 CHECK(compare_incremental(n,false,nullptr,&cold)&&n->dynamic_load_matches());
 auto& d=n->dwarves[0];int oldx=d.x;d.x=(d.x+1)%cfg.width;
 CHECK(compare_incremental(n,true,&visited,&warm)&&visited>0&&visited<n->tiles.size()/100);
 d.x=oldx;CHECK(compare_incremental(n,true)&&snap(n)==before&&checkpoint(n));
 std::cout<<"DIRTY_LOAD cells="<<n->tiles.size()<<" workers="<<n->dwarves.size()<<" dirty_nodes="<<visited<<" cold_ms="<<cold<<" warm_ms="<<warm<<" differential=PASS\n";return 0;
}
static int maximum_admission(){
 DFConfig cfg{256,256,64,1000,42};World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();CHECK(!df_enable_populated_structural(n));
 CHECK(compare_incremental(n,false)&&n->dynamic_load_matches()&&n->dynamicLoadCache->snapshot.cells.size()==n->tiles.size());
 std::cout<<"DIRTY_LOAD maximum_cells="<<n->tiles.size()<<" workers="<<n->dwarves.size()<<" maximum_admission=PASS\n";return 0;
}
int main(int argc,char** argv){
 std::cout<<std::unitbuf;std::cerr<<std::unitbuf;std::string mode=argc>1?argv[1]:"physical";
 int rc=mode=="physical"?physical():mode=="splits"?splits():mode=="medium"?scale():mode=="maximum"?maximum_admission():mode=="cascade"?cascade():1;
 if(!rc)std::cout<<"PASS Stage522 "<<mode<<'\n';return rc;
}
