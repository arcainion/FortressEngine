#define FE_STAGE544_NO_MAIN
#include "../stage544/qualification.cpp"

static bool claim_at(DFWorld* n,int x,int y,int z,int expected){
 int uid=-1;return df_get_strict_repair_claim(n,x,y,z,&uid)==(expected?1:0)&&uid==expected;
}
// No ordinary stockpile is available. The wall's original kit itself is the
// only obstruction; pickup must feed the repair directly, not a clearance pile.
static int self_block(bool maximum){
 DFConfig cfg=maximum?DFConfig{256,256,64,3,42}:DFConfig{8,8,8,3,42};
 World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();CHECK(modes(n)&&!df_enable_strict_repair_claims(n)&&!df_enable_structural_history(n));
 int x=1,y=1,z=n->dwarves[0].z,a=n->index(x,y,z);
 CHECK(!df_designate_structural_wall(n,x,y,z,4)&&!df_supply_structural_item(n,4,0,0,z)&&wait_built(n,x,y,z,7,1));
 auto cp=snap(n);CHECK(!cp.empty()&&!df_journal_begin(n));
 CHECK(!df_fluid_excavate(n,x,y,z));
 CHECK(!df_step(n,1)&&!df_audit_logistics(n)&&claim_at(n,x,y,z,1));
 int stage=n->reconstruction_stage(a);CHECK(stage>=0&&n->structuralStockpiles.size()==1&&n->items[0].tile==a);
 auto pre=peak_rss();auto start=std::chrono::steady_clock::now();
 size_t queries=0;for(int k=0;k<10000;++k){
  CHECK(claim_at(n,x,y,z,1)&&n->strict_repair_kit_blocked(0,-1)&&!n->strict_repair_kit_blocked(0,stage));queries+=3;
 }
 auto lookupMs=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
 start=std::chrono::steady_clock::now();CHECK(!df_audit_logistics(n));
 auto auditMs=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
 bool direct=false;for(int t=0;t<400&&!state(n,x,y,z,2,7,1);++t){
  const auto& v=n->items[0];direct|=(v.state==1||v.state==2)&&v.destination==stage;
  CHECK(!df_step(n,1)&&!df_audit_logistics(n));
 }
 CHECK(direct&&state(n,x,y,z,2,7,1)&&claim_at(n,x,y,z,0)&&n->items.size()==1&&n->structuralStockpiles.size()==1);
 auto cmds=journal_of(n);auto end=n->s.tick;auto final=snap(n);CHECK(!final.empty());w.reset();
 World replay(df_replay(cp.data(),uint32_t(cp.size()),cmds.data(),int(cmds.size()),end),df_destroy);
 CHECK(replay&&snap(replay.get())==final&&!df_audit_logistics(replay.get()));
 std::cout<<"STRICT_SELF_BLOCK cells="<<replay->tiles.size()<<" claims_profiled=1 queries="<<queries<<" lookup_ms="<<lookupMs<<" audit_ms="<<auditMs<<" initial_peak_bytes="<<pre<<" final_peak_bytes="<<peak_rss()<<" no_clearance_stockpile=PASS original_uid=1 replay=PASS\n";return 0;
}
// A real constructed bridge spans an excavated single-cell pit. Overload
// causes a gravity landing into the isolated lower cell. The original kit
// cannot reach the upper repair stage, even when a fresh spare is available.
static int isolated_bridge(bool flooded){
 DFConfig cfg{8,8,8,3,42};World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();auto origin=snap(n);
 CHECK(!origin.empty()&&!df_journal_begin(n)&&modes(n)&&!df_enable_structural_history(n)&&!df_enable_strict_repair_claims(n));
 int z=n->dwarves[0].z,x=3,y=3,a=n->index(x,y,z),pit=n->index(x,y,z-1);
 CHECK(!df_fluid_excavate(n,x,y,z-1));
 CHECK(!df_designate_structural_infrastructure(n,x,y,z,4,3)&&!df_supply_structural_item(n,4,0,0,z)&&wait_built(n,x,y,z,13,1));
 int stage=n->reconstruction_stage(a);CHECK(stage>=0&&!n->connected(pit,stage));
 CHECK(reserve_recovery_storage(n,z,16));
 if(flooded){for(int i=0;i<7;++i)CHECK(!df_add_water(n,x,y,z-1));CHECK(n->tiles[pit].water==7);}
 int tile=-1,uid=0;uint64_t excess=0;int cargo=0;
 for(;cargo<16;++cargo){
  CHECK(get(n,tile,uid,excess));if(tile==a&&uid==1&&excess)break;
  CHECK(tile==-1&&!df_supply_structural_item(n,7,x,y,z));
 }
 CHECK(cargo>0&&cargo<16&&tile==a&&uid==1&&excess&&!df_apply_structural_overload(n,tile,uid));
 CHECK(claim_at(n,x,y,z,1)&&n->items[0].tile==pit&&!n->connected(pit,stage));
 if(flooded)CHECK(n->tiles[pit].water>0);
 CHECK(!df_supply_structural_item(n,4,0,0,z));int spare=int(n->items.size()-1);
 for(int t=0;t<20;++t){
  CHECK(!df_step(n,1)&&!df_audit_logistics(n)&&claim_at(n,x,y,z,1)&&n->items[0].tile==pit&&n->items[spare].state!=4);
  stage=n->reconstruction_stage(a);CHECK(stage>=0&&!n->connected(pit,stage)&&n->strict_repair_kit_blocked(spare,stage));
 }
 CHECK(checkpoint(n)&&replay_equal(n,origin));
 // Explicit terrain intervention is distinguished from autonomous hauling.
 // Drain the actual landing, excavate the adjacent shaft, and publish paired
 // stairs via public commands. Workers must then resume the existing repair.
 while(n->tiles[pit].water)CHECK(!df_drain_water(n,x,y,z-1));
 CHECK(!df_fluid_excavate(n,x-1,y,z-1)&&!df_set_stairs(n,x-1,y,z-1)&&!df_set_stairs(n,x-1,y,z));
 stage=n->reconstruction_stage(a);CHECK(stage>=0&&n->connected(pit,stage));
 CHECK(wait_built(n,x,y,z,13,1)&&claim_at(n,x,y,z,0)&&n->items[spare].state!=4);
 CHECK(checkpoint(n)&&replay_equal(n,origin)&&paged_exact(n));
 std::cout<<"STRICT_ISOLATED_BRIDGE flooded="<<flooded<<" landing_z="<<z-1<<" inaccessible_ticks=20 cargo="<<cargo<<" spare_preserved=PASS explicit_access=PASS autonomous_original_uid=1 replay=PASS\n";return 0;
}
int main(int argc,char** argv){
 lifecycle_diagnostics();std::cout<<std::unitbuf;std::cerr<<std::unitbuf;std::string mode=argc>1?argv[1]:"self_block";
 int rc=mode=="self_block"?self_block(false):mode=="maximum"?self_block(true):mode=="isolated"?isolated_bridge(false):mode=="flooded"?isolated_bridge(true):1;
 if(!rc)std::cout<<"PASS Stage549 "<<mode<<"\n";return rc;
}
