#define FE_STAGE544_NO_MAIN
#include "../stage544/qualification.cpp"

static bool claim_at(DFWorld* n,int x,int y,int z,int expected){
 int uid=-1;return df_get_strict_repair_claim(n,x,y,z,&uid)==(expected?1:0)&&uid==expected;
}
static std::vector<uint8_t> strict_wrapper(const std::vector<uint8_t>& inner){
 Writer w;w.u(0x46534644);w.u(172);w.u(uint32_t(inner.size()));w.b.insert(w.b.end(),inner.begin(),inner.end());w.u(checksum(w.b.data(),w.b.size()));return w.b;
}
static int explicit_only(){
 DFConfig cfg{8,8,8,3,42};World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();
 CHECK(modes(n));int z=n->dwarves[0].z;
 auto cp=snap(n);World legacy(df_load(cp.data(),uint32_t(cp.size())),df_destroy);CHECK(legacy&&!df_journal_begin(legacy.get()));
 CHECK(!df_designate_structural_workshop(legacy.get(),7,0,1,z));auto implicit=snap(legacy.get());auto j=journal_of(legacy.get());
 CHECK(df_enable_strict_repair_claims(legacy.get())==-2&&snap(legacy.get())==implicit&&command_equal(j,journal_of(legacy.get())));
 auto forged=strict_wrapper(implicit);World invalid(df_load(forged.data(),uint32_t(forged.size())),df_destroy);CHECK(!invalid);
 CHECK(!df_journal_begin(n)&&!df_enable_strict_repair_claims(n));auto strict=snap(n);auto sj=journal_of(n);
 CHECK(df_designate_structural_workshop(n,7,0,1,z)==-2&&snap(n)==strict&&command_equal(sj,journal_of(n)));
 CHECK(!df_designate_structural_wall(n,1,1,z,4)&&!df_supply_structural_item(n,4,0,0,z)&&wait_built(n,1,1,z,7,1)&&checkpoint(n)&&replay_equal(n,cp));
 std::cout<<"STRICT_EXPLICIT_ONLY legacy_implicit_allowed=PASS activation_rejected=PASS malformed_wrapper=PASS explicit_wall=PASS\n";return 0;
}
static int active_floor(){
 DFConfig cfg{8,8,8,3,42};World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();auto origin=snap(n);
 CHECK(!origin.empty()&&!df_journal_begin(n)&&modes(n)&&!df_enable_structural_history(n)&&!df_enable_strict_repair_claims(n));
 int z=n->dwarves[0].z,x=1,y=1,a=n->index(x,y,z);
 CHECK(!df_designate_structural_infrastructure(n,x,y,z,4,1)&&!df_supply_structural_item(n,4,0,0,z)&&wait_built(n,x,y,z,11,1)&&reserve_recovery_storage(n,z,16));
 for(int i=0;i<7;++i)CHECK(!df_supply_structural_item(n,7,x,y,z));
 int tile=-1,uid=0;uint64_t excess=0;CHECK(get(n,tile,uid,excess)&&tile==a&&uid==1&&excess>0&&!df_apply_structural_overload(n,tile,uid));
 auto active=[&](){int stage=n->reconstruction_stage(a);return stage>=0&&state(n,x,y,z,4,11,1)&&n->pendingInfrastructureRepair.count(a)&&n->items[0].state==2&&n->items[0].destination==stage;};
 for(int t=0;t<500&&!active();++t)CHECK(!df_step(n,1)&&!df_audit_logistics(n));
 CHECK(active()&&claim_at(n,x,y,z,1));int physical=n->items[0].tile;auto tick=n->s.tick;
 auto apply=[&](DFWorld* q){return df_set_reconstruction_enabled(q,x,y,z,0);};
 CHECK(!group_faults(n,apply,"strict_carried_floor_suppression",1,true));
 CHECK(!apply(n)&&state(n,x,y,z,3,11,1)&&claim_at(n,x,y,z,1)&&!n->pendingInfrastructureRepair.count(a)&&n->surfaceKits.at(a)==0&&n->destroyedSurfaces.count(a));
 CHECK(n->items[0].tile==physical&&!n->items[0].worker&&n->items[0].destination==-1&&(n->items[0].state==0||n->items[0].state==3));
 for(int t=0;t<20;++t)CHECK(!df_step(n,1)&&!df_audit_logistics(n)&&state(n,x,y,z,3,11,1)&&claim_at(n,x,y,z,1));
 CHECK(checkpoint(n)&&replay_equal(n,origin)&&!df_set_reconstruction_enabled(n,x,y,z,1)&&wait_built(n,x,y,z,11,1)&&claim_at(n,x,y,z,0));
 CHECK(n->items.size()==8&&checkpoint(n)&&replay_equal(n,origin)&&paged_exact(n));
 std::cout<<"STRICT_ACTIVE_FLOOR carried_tick="<<tick<<" retained_uid=1 disabled_ticks=20 resume=PASS replay=PASS\n";return 0;
}
static int dual_wall(){
 DFConfig cfg{8,8,8,3,42};World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();auto origin=snap(n);
 CHECK(!origin.empty()&&!df_journal_begin(n)&&modes(n)&&!df_enable_structural_history(n)&&!df_enable_strict_repair_claims(n));
 int z=n->dwarves[0].z,a=n->index(1,1,z),b=n->index(5,1,z);
 for(int x:{1,5})CHECK(!df_designate_structural_wall(n,x,1,z,4)&&!df_supply_structural_item(n,4,0,0,z)&&wait_built(n,x,1,z,7,x==1?1:2));
 CHECK(!df_designate_structural_wall(n,5,5,z,4)&&!df_supply_structural_item(n,4,0,0,z)&&wait_built(n,5,5,z,7,3));
 CHECK(reserve_recovery_storage(n,z,16));
 for(int x:{1,5})for(int i=0;i<(x==1?7:5);++i)CHECK(!df_supply_structural_item(n,7,x,1,z+1));
 int tile=-1,uid=0;uint64_t excess=0;CHECK(get(n,tile,uid,excess)&&tile==a&&uid==1&&!df_apply_structural_overload(n,tile,uid));
 CHECK(!df_set_reconstruction_enabled(n,1,1,z,0)&&claim_at(n,1,1,z,1));
 CHECK(get(n,tile,uid,excess)&&tile==b&&uid==2&&!df_apply_structural_overload(n,tile,uid));
 CHECK(!df_set_reconstruction_enabled(n,5,1,z,0)&&claim_at(n,5,1,z,2)&&state(n,5,5,z,2,7,3));
 int sa=n->reconstruction_stage(a),sb=n->reconstruction_stage(b);CHECK(sa>=0&&sb>=0&&sa!=sb);
 CHECK(!n->strict_repair_kit_blocked(0,sa)&&n->strict_repair_kit_blocked(0,sb)&&n->strict_repair_kit_blocked(1,sa)&&!n->strict_repair_kit_blocked(1,sb)&&n->strict_repair_kit_blocked(0,-1)&&n->strict_repair_kit_blocked(1,-1));
 auto dual=snap(n);CHECK(!dual.empty()&&checkpoint(n)&&replay_equal(n,origin));
 // Check strict authority directly, then reject a valid-checksum malformed
 // outer checkpoint. The nested legacy loader may also reject the corruption;
 // its acceptance is neither necessary nor desirable as a strict-mode gate.
 for(int id:{0,2}){
  World q(df_load(dual.data(),uint32_t(dual.size())),df_destroy);CHECK(q);q->builtKits.at(b).item=id;
  CHECK(!q->strict_repair_claims_valid()&&df_audit_logistics(q.get())==-2);
  q->strictRepairClaims=false;auto inner=snap(q.get());CHECK(!inner.empty());
  World legacy(df_load(inner.data(),uint32_t(inner.size())),df_destroy);
  auto malformed=strict_wrapper(inner);World bad(df_load(malformed.data(),uint32_t(malformed.size())),df_destroy);CHECK(!bad);
  std::cout<<"STRICT_MALFORMED_OWNER id="<<id<<" legacy_loader="<<(legacy?"accepted":"rejected")<<" strict_validator=REJECT strict_loader=REJECT\n";
 }
 // One original is deliberately suppressed while the other is actually
 // carried to its own repair stage. Both claims must persist.
 CHECK(!df_set_reconstruction_enabled(n,1,1,z,1));
 auto active=[&](){int stage=n->reconstruction_stage(a);return stage>=0&&state(n,1,1,z,4,7,1)&&n->items[0].state==2&&n->items[0].destination==stage;};
 for(int t=0;t<500&&!active();++t)CHECK(!df_step(n,1)&&!df_audit_logistics(n)&&claim_at(n,5,1,z,2));
 CHECK(active()&&claim_at(n,1,1,z,1)&&claim_at(n,5,1,z,2)&&state(n,5,1,z,3,7,2));
 auto carried=snap(n);auto journal=journal_of(n);int physical=n->items[0].tile;
 DFPoint sites[2]={{1,1,z},{5,1,z}},mixed[2]={{1,1,z},{5,5,z}};
 CHECK(df_abandon_structural_construction_group(n,mixed,2)==-2&&snap(n)==carried&&command_equal(journal,journal_of(n)));
 auto apply=[&](DFWorld* q){return df_abandon_structural_construction_group(q,sites,2);};
 CHECK(!group_faults(n,apply,"strict_active_and_suppressed_group",3,true));
 World q(df_load(carried.data(),uint32_t(carried.size())),df_destroy);CHECK(q&&!df_journal_begin(q.get())&&!apply(q.get()));
 CHECK(claim_at(q.get(),1,1,z,0)&&claim_at(q.get(),5,1,z,0)&&q->items[0].tile==physical&&q->items[0].state==0&&!q->items[0].worker&&state(q.get(),5,5,z,2,7,3)&&checkpoint(q.get())&&replay_equal(q.get(),carried));
 CHECK(!q->strict_repair_kit_blocked(0,-1)&&!q->strict_repair_kit_blocked(1,-1));
 // Original branch keeps both claims; resume the second while first is in flight.
 CHECK(!df_set_reconstruction_enabled(n,5,1,z,1));
 bool overlap=false;int first=-1,second=-1;
 for(int t=0;t<600;++t){
  CHECK(!df_step(n,1)&&!df_audit_logistics(n));
  overlap|=state(n,1,1,z,4,7,1)&&state(n,5,1,z,4,7,2);
  if(first<0&&state(n,1,1,z,2,7,1))first=n->s.tick;
  if(second<0&&state(n,5,1,z,2,7,2))second=n->s.tick;
  if(first>=0&&second>=0)break;
 }
 CHECK(first>=0&&second>=0&&overlap&&claim_at(n,1,1,z,0)&&claim_at(n,5,1,z,0)&&state(n,5,5,z,2,7,3));
 CHECK(n->items.size()==15&&checkpoint(n)&&replay_equal(n,origin)&&paged_exact(n));
 std::cout<<"STRICT_DUAL_WALL simultaneous_claims=2 mixed_group_rejection=PASS active_group_rollback=PASS malformed_ownership=2 overlapping_pending=PASS rebuilt_ticks="<<first<<","<<second<<" replay=PASS\n";return 0;
}
int main(int argc,char** argv){
 lifecycle_diagnostics();std::cout<<std::unitbuf;std::cerr<<std::unitbuf;std::string mode=argc>1?argv[1]:"explicit";
 int rc=mode=="explicit"?explicit_only():mode=="active_floor"?active_floor():mode=="dual_wall"?dual_wall():1;
 if(!rc)std::cout<<"PASS Stage548 "<<mode<<"\n";return rc;
}
