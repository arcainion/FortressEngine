#define FE_STAGE552_NO_MAIN
#include "../stage552/qualification.cpp"

// Exhaustively inject scalar allocation failures in the actual public edit
// with both naturally admitted projects live. The subsequent tick is not
// fault-injected; it must match the clean control after every retry.
static int stage555_support_faults(DFWorld* source,int lower){
 auto cp=snap(source);CHECK(!cp.empty());
 auto pos=source->pos(lower);
 auto apply=[&](DFWorld* n){return df_fluid_excavate(n,pos[0],pos[1],pos[2]);};
 World control(df_load(cp.data(),uint32_t(cp.size())),df_destroy);CHECK(control&&!df_journal_begin(control.get()));
 auto peak0=peak_rss();auto started=std::chrono::steady_clock::now();
 size_t begin=scalar_allocations;CHECK(!apply(control.get()));size_t allocations=scalar_allocations-begin;
 double elapsed=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-started).count();auto peak1=peak_rss();
 std::cout<<"SECONDARY_SUPPORT_RESOURCE cells="<<control->tiles.size()<<" scalar_allocations="<<allocations
  <<" elapsed_ms="<<elapsed<<" process_peak_before="<<peak0<<" process_peak_after="<<peak1<<"\n";
 auto expected=snap(control.get());auto commands=journal_of(control.get());
 CHECK(!expected.empty()&&allocations>8&&commands.size()==1&&commands[0].kind==32&&commands[0].a==pos[0]&&commands[0].b==pos[1]&&commands[0].c==pos[2]);
 CHECK(!df_step(control.get(),1)&&!df_audit_logistics(control.get()));
 auto next=snap(control.get());CHECK(!next.empty()&&replay_equal(control.get(),cp));
 size_t rejected=0,completed=0;
 for(size_t k=0;k<allocations;++k){
  World w(df_load(cp.data(),uint32_t(cp.size())),df_destroy);CHECK(w&&!df_journal_begin(w.get()));
  arm_lifecycle_fault("secondary_support_edit",long(k));int rc=apply(w.get());disarm_lifecycle_fault();
  if(rc){
   CHECK(rc==-3&&snap(w.get())==cp&&df_journal_count(w.get())==0&&!df_audit_logistics(w.get()));
   ++rejected;CHECK(!apply(w.get()));
  }else ++completed;
  CHECK(snap(w.get())==expected&&command_equal(journal_of(w.get()),commands)&&!df_audit_logistics(w.get()));
  CHECK(!df_step(w.get(),1)&&!df_audit_logistics(w.get())&&snap(w.get())==next&&command_equal(journal_of(w.get()),commands));
 }
 CHECK(rejected>=8&&rejected+completed==allocations&&snap(source)==cp);
 std::cout<<"SECONDARY_SUPPORT_FAULTS allocations="<<allocations<<" exhaustive="<<allocations<<" rejected="<<rejected<<" completed="<<completed<<" rollback=PASS retry=PASS next_tick=PASS replay=PASS\n";
 return 0;
}

// Reuse the public-command mixed disaster trajectory; do not manufacture
// active project records, worker positions, original materials or routes.
static int stage555_secondary_interrupt(bool support){
 DFConfig cfg{12,12,8,3,42};World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();auto fresh=snap(n);
 CHECK(!fresh.empty()&&!df_journal_begin(n)&&modes(n)&&!df_enable_structural_history(n)&&!df_enable_strict_repair_claims(n));
 int z=n->dwarves[0].z,a=n->index(3,3,z),b=n->index(8,3,z);
 CHECK(!df_fluid_excavate(n,3,3,z-1)&&!df_fluid_excavate(n,8,3,z-1));
 CHECK(!df_designate_structural_infrastructure(n,3,3,z,4,3)&&!df_supply_structural_item(n,4,0,0,z)&&wait_built(n,3,3,z,13,1));
 CHECK(!df_enable_automatic_bridge_spans(n)&&!df_designate_bridge_span(n,7,3,9,3,z));
 CHECK(!df_supply_structural_item(n,4,0,0,z)&&wait_built(n,8,3,z,13,2));
 CHECK(reserve_recovery_storage(n,z,16)&&overload_one(n,3,3,z,1)&&overload_one(n,8,3,z,2));
 CHECK(full_access(n)&&checkpoint(n)&&replay_equal(n,fresh));
 bool dual=false,selected=false;int lower=-1,at=-1;
 DFWorld::TerrainAccessDig primary,secondary;
 for(int tick=0;tick<1000;++tick){
  CHECK(!df_step(n,1)&&!df_audit_logistics(n));
  if(n->terrainAccessDig.wall<0||n->secondaryTerrainDig.wall<0)continue;
  dual=true;primary=n->terrainAccessDig;secondary=n->secondaryTerrainDig;
  CHECK(primary.kit1!=secondary.kit1&&primary.worker!=secondary.worker&&n->terrain_footprints_disjoint(primary,secondary));
  const auto& d=n->dwarves[secondary.worker-1];
  at=n->index(d.x,d.y,d.z);lower=n->neighbors(at)[4];
  bool editable=lower>=0&&n->solid(lower)&&!n->terrain_footprint_reserved(lower)&&!n->tiles[at].stairs&&
   n->solid(n->neighbors(lower)[4])&&!n->construction_owned(at)&&!n->structuralStockpiles.count(at)&&!n->itemsByTile.count(at);
  bool alone=true;for(const auto& peer:n->dwarves)if(peer.id!=d.id&&n->index(peer.x,peer.y,peer.z)==at)alone=false;
  std::cout<<"DUAL_ORIGIN tick="<<n->s.tick<<" primary="<<primary.worker<<","<<primary.kit1<<","<<primary.progress
   <<" secondary="<<secondary.worker<<","<<secondary.kit1<<","<<secondary.progress<<" position="<<at
   <<" lower="<<lower<<" editable="<<editable<<" alone="<<alone<<"\n";
  if(!support||(editable&&alone)){selected=true;break;}
 }
 CHECK(dual&&selected&&claim_at(n,3,3,z,1)&&claim_at(n,8,3,z,2)&&checkpoint(n)&&replay_equal(n,fresh));
 // Reserved excavation cells cannot be edited even during concurrent work.
 auto live=snap(n);World reject(df_load(live.data(),uint32_t(live.size())),df_destroy);CHECK(reject&&!df_journal_begin(reject.get()));
 for(int wall:{primary.wall,secondary.wall}){
  auto p=reject->pos(wall);CHECK(df_fluid_excavate(reject.get(),p[0],p[1],p[2])==-2);
  CHECK(snap(reject.get())==live&&df_journal_count(reject.get())==0&&!df_audit_logistics(reject.get()));
 }
 int worker=secondary.worker,kit=secondary.kit1;
 CHECK(worker>0&&kit>=0&&kit<2);
 // Needs variant prepares only the health/needs of the actual assigned
 // worker, not its position. Support variant uses the unmodified live world.
 if(!support){auto& d=n->dwarves[worker-1];d.health=20;d.food=0;d.drink=10000;}
 auto origin=snap(n);World prepared(df_load(origin.data(),uint32_t(origin.size())),df_destroy);
 CHECK(prepared&&snap(prepared.get())==origin&&!df_audit_logistics(prepared.get()));
 w=std::move(prepared);n=w.get();CHECK(!df_journal_begin(n));
 int priorZ=n->dwarves[worker-1].z,priorHealth=n->dwarves[worker-1].health;
 if(support){CHECK(!stage555_support_faults(n,lower));auto p=n->pos(lower);CHECK(!df_fluid_excavate(n,p[0],p[1],p[2]));}
 CHECK(!df_step(n,1)&&!df_audit_logistics(n));
 const auto& d=n->dwarves[worker-1];
 if(support){CHECK(d.z<priorZ&&d.health<priorHealth);}
 else CHECK(!d.health);
 // No stale work ownership after the actual fall or death.
 auto stillOwns=[&](const DFWorld::TerrainAccessDig& p){return p.wall>=0&&p.worker==worker&&p.kit1==kit;};
 CHECK(!stillOwns(n->terrainAccessDig)&&!stillOwns(n->secondaryTerrainDig));
 CHECK(claim_at(n,3,3,z,1)&&claim_at(n,8,3,z,2));
 // Primary may finish its carve on this tick; otherwise it must survive
 // with its original assignment, footprint and monotonic progress.
 bool primaryCarved=!n->solid(primary.wall);
 auto preserved=[&](const DFWorld::TerrainAccessDig& p){return p.wall==primary.wall&&p.worker==primary.worker&&p.kit1==primary.kit1&&p.progress>=primary.progress;};
 CHECK(primaryCarved||preserved(n->terrainAccessDig)||preserved(n->secondaryTerrainDig));
 CHECK(checkpoint(n)&&replay_equal(n,origin));
 int interrupted=n->s.tick,replacement=-1,repTick=-1,installA=-1,installB=-1;
 auto journal=journal_of(n);
 for(int tick=0;tick<1000;++tick){
  CHECK(!df_step(n,1)&&!df_audit_logistics(n)&&command_equal(journal,journal_of(n)));
  if(!support)CHECK(!n->dwarves[worker-1].health);
  for(auto p:{n->terrainAccessDig,n->secondaryTerrainDig})if(p.wall>=0){
   CHECK(p.kit2==-1&&n->strict_terrain_claim_valid(p));
   if(p.kit1==kit&&p.worker!=worker&&replacement<0){replacement=p.worker;repTick=n->s.tick;CHECK(checkpoint(n));}
  }
  if(n->terrainAccessDig.wall>=0&&n->secondaryTerrainDig.wall>=0)
   CHECK(n->terrainAccessDig.worker!=n->secondaryTerrainDig.worker&&n->terrain_footprints_disjoint(n->terrainAccessDig,n->secondaryTerrainDig));
  if(installA<0&&state(n,3,3,z,2,13,1))installA=n->s.tick;
  if(installB<0&&state(n,8,3,z,2,13,2))installB=n->s.tick;
  CHECK(installA>=0||claim_at(n,3,3,z,1));CHECK(installB>=0||claim_at(n,8,3,z,2));
  if(tick%25==0)CHECK(checkpoint(n));
  if(installA>=0&&installB>=0)break;
 }
 std::cout<<"SECONDARY_RESULT mode="<<(support?"support":"needs")<<" interrupted="<<interrupted
  <<" old_worker="<<worker<<" replacement="<<replacement<<" replacement_tick="<<repTick
  <<" original_uids="<<installA<<","<<installB<<" primary_carved_at_boundary="<<primaryCarved
  <<" stairs="<<n->naturalStairs.size()<<"\n";
 CHECK(replacement>0&&replacement!=worker&&repTick>interrupted&&installA>=0&&installB>=0);
 CHECK(n->naturalStairs.size()>=2&&checkpoint(n)&&replay_equal(n,origin)&&!n->strict_nonbridge_recovery_pending()&&!n->bridge_disaster_pending());
 std::cout<<"STRICT_SECONDARY_INTERRUPTION actual_dual_admission=PASS reserved_edit_rejection=PASS primary_preserved=PASS replacement=PASS original_uids=PASS replay=PASS\n";return 0;
}
int main(int argc,char** argv){
 lifecycle_diagnostics();std::cout<<std::unitbuf;std::cerr<<std::unitbuf;
 std::string mode=argc>1?argv[1]:"needs";
 int rc=mode=="needs"?stage555_secondary_interrupt(false):mode=="support"?stage555_secondary_interrupt(true):1;
 if(!rc)std::cout<<"PASS Stage555 "<<mode<<"\n";return rc;
}
