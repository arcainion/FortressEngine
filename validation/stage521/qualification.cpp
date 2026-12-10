#define FE_STAGE517_NO_MAIN
#include "../stage517/qualification.cpp"
static bool differential(DFWorld* n,bool expectWarm,double* ms=nullptr){
 auto old=n->solidLoadTopology;
 if(n->solid_load_topology_matches()!=expectWarm)return false;
 WorldSnapshot dense,cached;
 if(n->inspect_world_loads(dense)||n->solidLoadTopology!=old)return false;
 auto start=std::chrono::steady_clock::now();
 if(n->inspect_world_loads_impl(cached,true))return false;
 if(ms)*ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
 return equal_world(dense,cached)&&n->solid_load_topology_matches()&&
        (expectWarm?n->solidLoadTopology==old:n->solidLoadTopology!=old);
}
static int physical(){
 DFConfig cfg{8,8,8,1,42};World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();auto initial=snap(n);
 CHECK(!df_journal_begin(n)&&modes(n));int z=n->dwarves[0].z;
 CHECK(!df_designate_structural_wall(n,1,1,z,4)&&!df_supply_structural_item(n,4,0,0,z)&&wait_built(n,1,1,z,7,1));
 CHECK(!df_set_reconstruction_enabled(n,1,1,z,0)&&!df_set_automatic_overload(n,1));
 auto before=snap(n);CHECK(differential(n,false)&&differential(n,true)&&snap(n)==before);
 auto key=n->solidLoadTopology;CHECK(!automatic_overload_boundary(n)&&n->load_negative_matches()&&n->solidLoadTopology==key);
 // Physical source admission invalidates the negative certificate without
 // changing grounded-solid topology. Every transfer is still recomputed.
 for(int i=0;i<5;++i){
  CHECK(!df_supply_structural_item(n,7,1,1,z+1)&&!n->load_negative_matches()&&differential(n,true));
 }
 int tile=-1,uid=0;uint64_t excess=0;CHECK(get(n,tile,uid,excess)&&tile==n->index(1,1,z)&&uid==1&&excess>0);
 auto loaded=snap(n);auto tick=n->s.tick;int j=df_journal_count(n);
 fail_after=0;int rc=df_step(n,1);fail_after=-1;
 CHECK(rc==-3&&snap(n)==loaded&&n->s.tick==tick&&df_journal_count(n)==j&&n->solidLoadTopology==key);
 CHECK(!df_step(n,1)&&!n->solid(tile)&&!n->solid_load_topology_matches()&&df_journal_count(n)==j);
 int recipe=0,id=0;CHECK(df_get_construction_provenance(n,1,1,z,&recipe,&id)==3&&recipe==7&&id==1);
 CHECK(differential(n,false)&&differential(n,true)&&checkpoint(n)&&replay_equal(n,initial)&&!df_audit_logistics(n));
 auto after=snap(n);World restored(df_load(after.data(),uint32_t(after.size())),df_destroy);
 CHECK(restored&&!restored->solidLoadTopology&&differential(restored.get(),false)&&snap(restored.get())==after);
 std::cout<<"SOLID_TOPOLOGY physical_sources=5 root_failure=PASS differential=PASS rollback=PASS rebuild=PASS replay=PASS\n";return 0;
}
static int scale(bool maximum){
 DFConfig cfg=maximum?DFConfig{256,256,64,1000,42}:DFConfig{64,64,17,8,42};
 World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();
 if(maximum)CHECK(!df_enable_populated_structural(n));else CHECK(modes(n));
 auto before=snap(n);CHECK(!before.empty());
 double cold=0,warm=0;CHECK(differential(n,false,&cold)&&differential(n,true,&warm)&&snap(n)==before);
 auto key=n->solidLoadTopology;
 // Controlled worker-source perturbation: exact topology must remain
 // reusable even though dense worker load changes. Restore before audit.
 auto& d=n->dwarves[0];auto oldx=d.x;d.x=(d.x+1)%cfg.width;
 CHECK(differential(n,true)&&n->solidLoadTopology==key);
 d.x=oldx;CHECK(snap(n)==before&&differential(n,true));
 if(!maximum){
  int z=d.z;CHECK(!df_set_stairs(n,0,0,z)&&differential(n,true));
  // Material changes invalidate even when no public edit hook is called.
  int tile=n->index(0,0,z-1);auto material=n->tiles[tile].material;
  n->tiles[tile].material=material==1?0:1;
  CHECK(!n->solid_load_topology_matches());n->tiles[tile].material=material;
  CHECK(n->solid_load_topology_matches());
  CHECK(!df_fluid_excavate(n,0,0,z-1)&&differential(n,false)&&differential(n,true));
  CHECK(checkpoint(n));
 }
 std::cout<<"SOLID_TOPOLOGY cells="<<n->tiles.size()<<" workers="<<n->dwarves.size()<<" graph="<<n->graphSupport<<" cold_ms="<<cold<<" warm_ms="<<warm<<" rank_count="<<key->order.size()<<" material_bytes="<<key->material.size()<<" differential=PASS worker_change=PASS\n";return 0;
}
int main(int argc,char** argv){
 std::cout<<std::unitbuf;std::cerr<<std::unitbuf;std::string mode=argc>1?argv[1]:"physical";
 int rc=mode=="physical"?physical():mode=="medium"?scale(false):mode=="maximum"?scale(true):mode=="cascade"?cascade():1;
 if(!rc)std::cout<<"PASS Stage521 "<<mode<<'\n';return rc;
}
