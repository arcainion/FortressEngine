#define FE_STAGE551_NO_MAIN
#include "../stage551/qualification.cpp"

// Start with the already-qualified public-command floor overload trajectory.
// A controlled low-health/needs checkpoint is used to isolate an actual fatal
// update_dwarf tick. No health, material, worker or route edits after the
// replay origin; the carrier dies by the real starvation damage path.
static int stage553_carrier_death(){
 DFConfig cfg{8,8,8,3,42};World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();auto fresh=snap(n);
 CHECK(!fresh.empty()&&!df_journal_begin(n)&&modes(n)&&!df_enable_structural_history(n)&&!df_enable_strict_repair_claims(n));
 int z=n->dwarves[0].z,x=1,y=1,a=n->index(x,y,z);
 CHECK(!df_designate_structural_infrastructure(n,x,y,z,4,1)&&!df_supply_structural_item(n,4,0,0,z)&&wait_built(n,x,y,z,11,1)&&reserve_recovery_storage(n,z,16));
 for(int i=0;i<7;++i)CHECK(!df_supply_structural_item(n,7,x,y,z));
 int tile=-1,uid=0;uint64_t excess=0;
 CHECK(get(n,tile,uid,excess)&&tile==a&&uid==1&&excess>0&&!df_apply_structural_overload(n,tile,uid));
 auto active=[&](){int stage=n->reconstruction_stage(a);return stage>=0&&state(n,x,y,z,4,11,1)&&n->pendingInfrastructureRepair.count(a)&&n->items[0].state==2&&n->items[0].destination==stage;};
 for(int t=0;t<500&&!active();++t)CHECK(!df_step(n,1)&&!df_audit_logistics(n));
 CHECK(active()&&claim_at(n,x,y,z,1)&&checkpoint(n)&&replay_equal(n,fresh));
 CHECK(!df_supply_structural_item(n,4,0,0,z));int spare=int(n->items.size()-1);
 int dead=n->items[0].worker,landing=n->items[0].tile,stage=n->items[0].destination;
 CHECK(dead>=1&&dead<=int(n->dwarves.size())&&n->hauling[dead-1]==0&&n->walkable(landing));
 auto& d=n->dwarves[dead-1];d.health=20;d.food=0;d.drink=10000;
 // Make the release boundary observable before a replacement can pick up.
 // This is fixture preparation, not a simulation command or a death claim.
 for(size_t i=0;i<n->dwarves.size();++i)if(int(i+1)!=dead){n->dwarves[i].sleep=0;CHECK(n->dwarves[i].health>0);}
 auto origin=snap(n);CHECK(!origin.empty());World prepared(df_load(origin.data(),uint32_t(origin.size())),df_destroy);
 CHECK(prepared&&snap(prepared.get())==origin&&!df_audit_logistics(prepared.get()));
 w=std::move(prepared);n=w.get();CHECK(!df_journal_begin(n));
 CHECK(!df_step(n,1)&&!df_audit_logistics(n)&&!n->dwarves[dead-1].health&&n->hauling[dead-1]<0);
 CHECK(n->logistics[dead-1].phase==4&&n->logistics[dead-1].reason==4&&n->logistics[dead-1].uid==1&&n->logistics[dead-1].target==a);
 CHECK(n->items[0].state==0||n->items[0].state==3);
 CHECK(n->items[0].tile==landing&&!n->items[0].worker&&n->items[0].destination==-1&&n->freeStockpiles.count(stage)&&claim_at(n,x,y,z,1));
 CHECK(checkpoint(n)&&replay_equal(n,origin));int fatal=n->s.tick,replacement=-1,pickup=-1,installed=-1;
 // Exercise the new selector independently on a clone after the fatal tick.
 // This is a direct internal admission probe, not the actual replay trajectory.
 auto dropped=snap(n);World probe(df_load(dropped.data(),uint32_t(dropped.size())),df_destroy);CHECK(probe);
 bool direct=false;
 for(size_t i=0;i<probe->dwarves.size();++i){
  if(int(i+1)==dead||probe->hauling[i]>=0||!probe->dwarves[i].health)continue;
  auto worker=probe->dwarves[i];int at=probe->index(worker.x,worker.y,worker.z);probe->budget=20000;
  if(probe->reserve_interrupted_original(i,at)==0){CHECK(probe->items[0].worker==int(i+1)&&probe->items[0].destination==stage&&!df_audit_logistics(probe.get()));direct=true;break;}
 }
 CHECK(direct);
 for(int t=0;t<500;++t){
  CHECK(!df_step(n,1)&&!df_audit_logistics(n)&&n->items[spare].state!=4&&!n->dwarves[dead-1].health);
  const auto& v=n->items[0];
  if(v.state==1||v.state==2){CHECK(v.worker!=dead&&v.destination==stage);if(v.state==2&&pickup<0){replacement=v.worker;pickup=n->s.tick;CHECK(checkpoint(n));}}
  if(state(n,x,y,z,2,11,1)){installed=n->s.tick;break;}
  CHECK(claim_at(n,x,y,z,1));
 }
 CHECK(replacement>0&&replacement!=dead&&pickup>fatal&&installed>=pickup&&claim_at(n,x,y,z,0)&&n->items.size()==9);
 CHECK(checkpoint(n)&&replay_equal(n,origin)&&df_journal_count(n)==0);
 std::cout<<"STRICT_CARRIER_DEATH prepared_needs=YES actual_fatal_tick="<<fatal<<" dead_worker="<<dead<<" released_uid=1 replacement_worker="<<replacement<<" pickup="<<pickup<<" installed="<<installed<<" direct_admission=PASS spare_preserved=PASS checkpoint=PASS replay=PASS\n";return 0;
}
int main(){lifecycle_diagnostics();std::cout<<std::unitbuf;std::cerr<<std::unitbuf;int rc=stage553_carrier_death();if(!rc)std::cout<<"PASS Stage553 carrier_death\n";return rc;}
