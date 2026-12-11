#define FE_STAGE517_NO_MAIN
#include "../stage517/qualification.cpp"
static bool exact(DFWorld* n,bool warm,size_t* visits=nullptr){
 auto cache=n->dynamicLoadCache; if(n->dynamic_load_matches()!=warm)return false;
 WorldSnapshot dense,delta;size_t count=SIZE_MAX;
 if(n->inspect_world_loads(dense)||n->dynamicLoadCache!=cache||n->inspect_world_loads_incremental(delta,&count))return false;
 if(visits)*visits=count;
 return equal_world(dense,delta)&&n->dynamic_load_matches();
}
static int actual_bridge(){
 DFConfig cfg{8,8,8,1,42};World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();auto initial=snap(n);
 CHECK(!df_journal_begin(n)&&modes(n)&&!df_enable_automatic_bridge_spans(n));int z=n->dwarves[0].z;
 for(int x:{1,3})CHECK(!df_designate_structural_infrastructure(n,x,1,z,4,4)&&!df_supply_structural_item(n,4,0,0,z)&&wait_built(n,x,1,z,14,x==1?1:2));
 CHECK(!df_set_stairs(n,0,1,z)&&!df_set_stairs(n,0,1,z+1));
 CHECK(!df_designate_bridge_span(n,1,1,3,1,z+1)&&!df_supply_structural_item(n,4,0,0,z)&&wait_built(n,2,1,z+1,13,3));
 CHECK(!df_designate_structural_wall(n,5,5,z,4)&&!df_supply_structural_item(n,4,0,0,z)&&wait_built(n,5,5,z,7,4));
 for(int x:{1,3})CHECK(!df_set_reconstruction_enabled(n,x,1,z,0));
 CHECK(!df_set_reconstruction_enabled(n,2,1,z+1,0)&&!df_set_automatic_overload(n,1));
 CHECK(exact(n,false)&&n->dynamicLoadCache->snapshot.spans.size()==1);
 size_t visits=0;
 for(int i=0;i<7;++i){CHECK(!df_supply_structural_item(n,7,1,1,z+1)&&exact(n,true,&visits)&&visits>0);}
 for(int i=0;i<6;++i){CHECK(!df_supply_structural_item(n,7,3,1,z+1)&&exact(n,true,&visits)&&visits>0);}
 CHECK(!df_supply_structural_item(n,7,2,1,z+1)&&exact(n,true,&visits)&&visits>0);
 int left=n->index(1,1,z),right=n->index(3,1,z),deck=n->index(2,1,z+1);
 auto before=snap(n);int j=df_journal_count(n);auto tick=n->s.tick;
 auto prior=n->dynamicLoadCache;WorldSnapshot sentinel;sentinel.input=123;
 fail_after=0;int rc=n->inspect_world_loads_incremental(sentinel);fail_after=-1;
 CHECK(rc==-3&&sentinel.input==123&&n->dynamicLoadCache==prior&&snap(n)==before);
 CHECK(!df_step(n,1)&&!n->solid(left)&&n->solid(right)&&!n->destroyedSurfaces.count(deck)&&n->s.tick==tick+1);
 CHECK(!n->dynamic_load_matches()&&exact(n,false)&&exact(n,true));
 CHECK(!df_step(n,1)&&!n->solid(right)&&n->destroyedSurfaces.count(deck)&&df_journal_count(n)==j);
 CHECK(exact(n,false)&&exact(n,true)&&checkpoint(n)&&replay_equal(n,initial)&&!df_audit_logistics(n));
 int recipe=0,id=0;for(int x:{1,3})CHECK(df_get_construction_provenance(n,x,1,z,&recipe,&id)==3&&recipe==14&&id==(x==1?1:2));
 CHECK(df_get_construction_provenance(n,2,1,z+1,&recipe,&id)==3&&recipe==13&&id==3);
 std::cout<<"MIXED_DIRTY actual_bridge=PASS source_changes=14 cascade=PASS fault=PASS original_kits=PASS replay=PASS\n";return 0;
}
// Prepared diagnostic geometry, not public construction evidence. The
// four-segment span, lateral floor and disconnected deck exercise exact
// integer shares and topology rebuild independently of gameplay scheduling.
static int mixed(){
 using namespace fortress::load;
 DFConfig cfg{8,8,8,1,42};DFWorld w(cfg);w.structuralEnabled=true;w.graphSupport=true;
 for(size_t a=0;a<w.tiles.size();++a)w.tiles[a].material=0;
 auto stone=[&](int x,int y,int z){int a=w.index(x,y,z);w.tiles[a].material=1;return a;};
 auto surface=[&](int x,int y,int z,int recipe){int a=w.index(x,y,z);w.constructionTargets.emplace(a,a);w.structuralWorkshops.emplace(a,DFWorld::StructuralWorkshop{recipe});return a;};
 for(int x:{1,6})for(int z=0;z<2;++z)stone(x,2,z);
 w.bridgePlans.emplace(w.index(1,2,2),w.index(6,2,2));
 for(int x=2;x<=5;++x)surface(x,2,2,13);
 int floor=surface(3,3,2,11),peer=surface(3,4,2,12);
 // Legacy bridge at (3,6,2), independent opposing banks.
 for(int x:{2,4})for(int z=0;z<2;++z)stone(x,6,z);
 int legacy=surface(3,6,2,13),floating=surface(7,7,5,11);
 auto& d=w.dwarves[0];d.x=3;d.y=4;d.z=2;
 CHECK(exact(&w,false));const auto& snap0=w.dynamicLoadCache->snapshot;
 CHECK(snap0.cells[floor].rank==1&&snap0.cells[peer].rank==2&&snap0.cells[legacy].rank==0&&snap0.cells[floating].rank<0);
 CHECK(snap0.spans.size()==1&&snap0.spans[0].nodes[0].anchor&&snap0.spans[0].nodes[5].anchor);
 DFWorld::Item item{};item.type=7;item.tile=peer;w.items.push_back(item);
 size_t visits=0;CHECK(exact(&w,true,&visits)&&visits>0);
 for(int a:{floor,legacy,w.index(2,2,2),w.index(5,2,2),floating,w.index(0,0,0),peer}){
  w.items[0].tile=a;CHECK(exact(&w,true,&visits));
 }
 w.items[0].state=4;CHECK(exact(&w,true));
 d.health=0;CHECK(exact(&w,true));d.health=10000;CHECK(exact(&w,true));
 // Remove one bank's footing, then the other: span loses all reactions.
 w.tiles[w.index(1,2,1)].material=0;CHECK(exact(&w,false)&&exact(&w,true));
 w.tiles[w.index(6,2,1)].material=0;CHECK(exact(&w,false)&&exact(&w,true));
 CHECK(w.dynamicLoadCache->snapshot.bridgeUnresolved>0);
 w.items[0].state=0;w.items[0].tile=w.index(4,2,2);CHECK(exact(&w,true,&visits)&&visits>0);
 std::cout<<"MIXED_DIRTY floor_chain=PASS asymmetric_span=PASS legacy=PASS disconnected=PASS source_removal=PASS\n";return 0;
}
static int retained(){
 std::ifstream f("validation/stage423/fixtures/fair_exchange.initial",std::ios::binary);
 std::vector<uint8_t> cp((std::istreambuf_iterator<char>(f)),{});World w(df_load(cp.data(),uint32_t(cp.size())),df_destroy);
 CHECK(w&&w->bridgePlans.size()>=2&&snap(w.get())==cp);
 CHECK(w->tiles.size()<=DFWorld::dynamicLoadCellLimit&&exact(w.get(),false)&&exact(w.get(),true));
 auto n=w.get();CHECK(!n->dwarves.empty());auto& d=n->dwarves[0];auto x=d.x;d.x=(d.x+1)%n->c.width;
 CHECK(exact(n,true));d.x=x;CHECK(exact(n,true)&&snap(n)==cp);
 std::cout<<"MIXED_DIRTY retained_multi_span=PASS worker_change=PASS checkpoint=PASS\n";return 0;
}
#ifndef FE_STAGE523_NO_MAIN
int main(int argc,char** argv){
 std::cout<<std::unitbuf;std::cerr<<std::unitbuf;std::string mode=argc>1?argv[1]:"actual";
 int rc=mode=="actual"?actual_bridge():mode=="mixed"?mixed():mode=="retained"?retained():mode=="rescue"?rescue_gate():1;
 if(!rc)std::cout<<"PASS Stage523 "<<mode<<'\n';return rc;
}

#endif
