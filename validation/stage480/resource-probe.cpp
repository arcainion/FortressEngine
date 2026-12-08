// Prepared independent physical geometry; production feature activation,
// admission and post-checkpoint simulation are not replaced by test logic.
#define main resource_profile_main
#include "../../tests/large_world_terrain_commit_profile.cpp"
#undef main
using Project=DFWorld::TerrainAccessDig;
static bool bridge_modes(DFWorld* w){
#define ENABLE(x) if(int rc=df_enable_##x(w)){std::cerr<<#x<<" rc="<<rc<<std::endl;return false;}
 ENABLE(structural_nutrition_reservations);ENABLE(automatic_bridge_spans);ENABLE(automatic_salvage_access);ENABLE(managed_salvage_projects);ENABLE(resilient_salvage_projects);ENABLE(transactional_support_salvage);ENABLE(cascading_bridge_recovery);ENABLE(clearance_aware_recovery);ENABLE(access_reassignment);ENABLE(clearance_lifecycle);ENABLE(project_clearance);ENABLE(exhaustion_recovery);ENABLE(fair_clearance_recovery);ENABLE(survivable_bridge_recovery);ENABLE(component_bridge_recovery);ENABLE(cross_claim_recovery);ENABLE(bottom_up_recovery);ENABLE(gravity_material_delivery);ENABLE(saturated_stair_recovery);ENABLE(dependency_deck_recovery);ENABLE(hardened_deck_recovery);ENABLE(terrain_access_recovery);ENABLE(natural_stair_recovery);ENABLE(corridor_terrain_recovery);ENABLE(turning_terrain_recovery);ENABLE(exclusive_terrain_recovery);ENABLE(staged_terrain_recovery);ENABLE(dynamic_terrain_recovery);ENABLE(transit_terrain_recovery);ENABLE(frontier_terrain_recovery);ENABLE(generalized_frontier_recovery);ENABLE(geological_degradation);ENABLE(downward_terrain_recovery);ENABLE(capacity_aware_terrain_recovery);ENABLE(multistage_downward_recovery);ENABLE(saturated_horizontal_recovery);ENABLE(mixed_direction_recovery);ENABLE(pinned_goal_recovery);ENABLE(deep_descent_recovery);ENABLE(fair_goal_recovery);ENABLE(global_stair_reservations);ENABLE(concurrent_terrain_recovery);ENABLE(concurrent_topology_recovery);
#undef ENABLE
 return true;
}

static void air(DFWorld& w,int x,int y,int z,int stairs=0){auto& t=w.tiles[w.index(x,y,z)];t={};t.stairs=stairs;t.temperature=20;}
static void move_worker(DFWorld& w,int i,int cell){auto p=w.pos(cell);auto& d=w.dwarves[i];d.x=p[0];d.y=p[1];d.z=p[2];d.food=d.drink=d.sleep=d.social=d.work=d.stamina=d.health=10000;d.activity=0;}
static void rebuild(DFWorld& w){for(int z=0;z<8;++z)for(int y=0;y<std::min(w.c.height,17);++y)for(int x=0;x<std::min(w.c.width,17);++x)w.tiles.changed(w.index(x,y,z));if(w.dwarves.size()>2){for(int z=0;z<=4;++z)w.tiles.changed(w.index(w.c.width-3,w.c.height-3,z));}w.rebuild_accessible_items();w.invalidate_surfaces();w.structural_restart();w.structural_index();w.connectivityDirty=true;for(int k=0;k<int(w.tiles.chunks.size());++k)w.dirtyChunks.insert(k);w.ensure_connectivity();}
static bool guard(DFWorld& w,bool secondary){if(secondary)w.swap_terrain_slots();auto p=w.terrainAccessDig;w.budget=4096;int left=4096;bool result=w.terrain_peer_carve_safe(p,false,left);if(secondary)w.swap_terrain_slots();return result;}
static bool project_live(DFWorld& w,bool secondary){if(secondary)w.swap_terrain_slots();auto p=w.terrainAccessDig;w.budget=4096;int left=4096;std::vector<int> path;bool ok=w.terrain_access_live(p,at(&w,p.worker),left,path);if(secondary)w.swap_terrain_slots();return ok;}
static int state(const DFWorld& w,int uid){int result=-1;for(auto& it:w.items)if(it.uid==uid){if(result!=-1||it.type!=4)return -1;result=it.state;}return result;}
static bool replay(DFWorld& w,const std::vector<uint8_t>& initial){auto end=snap(&w);auto restored=restore(end);if(!restored||snap(restored.get())!=end)return false;restored.reset();std::vector<DFCommand> cmds(df_journal_count(&w));if(df_journal_copy(&w,cmds.data(),cmds.size())!=int(cmds.size()))return false;World rp(df_replay(initial.data(),uint32_t(initial.size()),cmds.data(),cmds.size(),w.s.tick),df_destroy);return rp&&snap(rp.get())==end&&!df_audit_logistics(rp.get());}
int main(int argc,char** argv){
 CHECK(argc==3);std::string mode=argv[1];const bool alternate=mode!="hold";CHECK(mode=="alternate"||mode=="hold"||mode=="fault"||mode=="hazard"||mode=="thermal_resume"||mode=="support_resume"||mode=="certificate");
 int side=std::atoi(argv[2]);CHECK(side==16||side==32||side==64||side==128||side==256);
 DFConfig c{side,side,side==16?8:side<128?side/4+4:side/4,side==256?1000:side==128?100:2,42};World w(df_create(&c),df_destroy);CHECK(w&&thermal_modes(w.get())&&bridge_modes(w.get()));auto& n=*w;
 // Embed the exact tested local geometry in an otherwise generated world.
 for(int z=0;z<8;++z)for(int y=0;y<std::min(side,17);++y)for(int x=0;x<std::min(side,17);++x){auto& t=n.tiles[n.index(x,y,z)];t={};t.material=1;t.hardness=8;t.temperature=20;}
 // Keep unrelated workers in a separate supported pocket with open headroom.
 if(c.dwarves>2){int x=side-3,y=side-3,z=3;for(int k=0;k<z;++k){auto& t=n.tiles[n.index(x,y,k)];t={};t.material=1;t.hardness=8;t.temperature=20;}air(n,x,y,z);air(n,x,y,z+1);for(size_t i=2;i<n.dwarves.size();++i)move_worker(n,int(i),n.index(x,y,z));}
 std::cout<<"WORLD cells="<<n.tiles.size()<<" workers="<<n.dwarves.size()<<std::endl;
 for(int z=5;z<8;++z)for(int y=0;y<16;++y)for(int x=0;x<16;++x)air(n,x,y,z);
 for(int y=3;y<=10;++y)air(n,2,y,3);
 for(int y:{4,10}){
  for(int x=2;x<=5;++x)air(n,x,y-1,3);
  // Primitive stairs are legacy physical access; directed 2/3 stair tiles
  // require an authoritative constructed or natural-pair ledger at load.
  air(n,2,y,3,1);air(n,2,y,4,1);
  for(int x=3;x<=8;++x)air(n,x,y,4);
  for(int x=5;x<=9;++x)air(n,x,y+1,3);
  air(n,8,y+1,2);
  // Upper bypass, interrupted at x=6,y-1. The blocked tile is not
  // in either excavation footprint; opening it is a journaled intervention.
  air(n,1,y,4);air(n,1,y-1,4);
  for(int x=1;x<=6;++x)air(n,x,y-2,4);
  n.tiles[n.index(5,y,3)].hardness=5;
  // The second bypass crosses the existing lower corridor at x=2.
  // Preserve walkable upper access with a canonical primitive stair pair.
  if(y==10){air(n,2,y-2,3,1);air(n,2,y-2,4,1);}
 }
 // A latent production-eligible natural barrier with open headroom.
 // Its overhead walking cell is a dead-end, not a required peer route.
 if(alternate){air(n,3,5,3);air(n,4,5,4);n.tiles[n.index(4,5,3)].hardness=5;}
 for(int y=0;y<16;++y)for(int x=0;x<16;++x)if(!n.solid(n.index(x,y,3))&&n.solid(n.index(x,y,4)))air(n,x,y,4);
 const int wallA=n.index(5,4,3),wallB=n.index(5,10,3),faceA=n.index(5,3,3),faceB=n.index(5,9,3);
 move_worker(n,0,faceA);move_worker(n,1,faceB);rebuild(n);
 int kits[2],uids[2];int index=0;
 // Prepared original destroyed deck provenance. Public supply and span
 // designation establish physical identities and geometric ownership.
 for(int y:{4,10}){
  int stage=n.index(7,y+1,3),target=n.index(8,y+1,3);
  CHECK(!df_designate_bridge_span(&n,7,y+1,9,y+1,3));
  kits[index]=int(n.items.size());int opposite=y==4?10:4;
  CHECK(!df_supply_structural_item(&n,4,8,opposite,4));uids[index]=n.items[kits[index]].uid;
  // Use production designation to set the construction-format prerequisites,
  // then represent the prepared historical destroyed completion.
  move_worker(n,index,stage);
  CHECK(!df_designate_structural_infrastructure(&n,8,y+1,3,1,3));
  n.structuralWorkshops.at(stage).orders=0;
  n.surfaceKits[target]=kits[index];n.destroyedSurfaces.insert(target);
  // Designation emitted kind 1. The prepared original completion and
  // destruction must also agree with the authoritative history ledger.
  n.history_event(2,target,13,n.public_id(kits[index]));
  n.history_destroy(target,13,kits[index]);
  move_worker(n,index,index?faceB:faceA);
  ++index;
 }
 rebuild(n);CHECK(n.terrain_access_barrier(wallA)&&n.terrain_access_barrier(wallB));
 CHECK(n.frontier_repair_stage(kits[0])>=0&&n.frontier_repair_stage(kits[1])>=0);
 CHECK(n.construction_terrain_clear(n.frontier_repair_stage(kits[0]))&&n.construction_terrain_clear(n.frontier_repair_stage(kits[1])));
 CHECK(n.connected(faceA,n.items[kits[0]].tile)&&n.connected(faceB,n.items[kits[1]].tile));
 CHECK(!n.connected(faceA,n.frontier_repair_stage(kits[0]))&&!n.connected(faceB,n.frontier_repair_stage(kits[1])));
 CHECK(!df_audit_logistics(&n));for(int owner=1;owner<=4;++owner)CHECK(!df_set_natural_stair_reservation(&n,owner,4));
 // Prepared pins restrict the search objective, never assign the excavation
 // record or advance its progress. Production scheduler must publish both.
 n.pinnedTerrainKit=kits[0];n.secondaryPinnedKit=kits[1];CHECK(n.terrain_access_record_valid());
 auto pre=snap(&n);CHECK(!pre.empty());auto canonical=restore(pre);CHECK(canonical);auto roundtrip=snap(canonical.get());if(roundtrip!=pre){size_t off=0;while(off<pre.size()&&off<roundtrip.size()&&pre[off]==roundtrip[off])++off;std::cerr<<"CANONICAL_DIFF first="<<off<<" original="<<pre.size()<<" restored="<<roundtrip.size()<<std::endl;}CHECK(roundtrip==pre);pre.clear();pre.shrink_to_fit();roundtrip.clear();roundtrip.shrink_to_fit();
 w.reset();auto& a=*canonical;CHECK(!df_audit_logistics(&a));
 for(int i=0;i<2;++i){a.s.tick+=uint32_t((10-(a.s.tick+i)%10)%10);a.budget=20000;
  if(i)a.swap_terrain_slots();bool admitted=a.terrain_access_step_slot(i,at(&a,i+1));if(i)a.swap_terrain_slots();
  std::cout<<"admission worker="<<i+1<<" result="<<admitted<<" primary="<<a.terrainAccessDig.wall<<" secondary="<<a.secondaryTerrainDig.wall<<std::endl;CHECK(admitted);
 }
 CHECK(a.terrainAccessDig.wall==wallA&&a.secondaryTerrainDig.wall==wallB&&a.terrain_access_record_valid()&&!df_audit_logistics(&a));
 // Progress only via the actual scheduler (no forced assignment/progress).
 for(int i=0;i<2;++i)for(int k=0;k<20;++k){auto p=i?a.secondaryTerrainDig:a.terrainAccessDig;if(p.progress==9)break;a.budget=20000;CHECK(a.terrain_access_step(i,at(&a,i+1)));}
 CHECK(a.terrainAccessDig.progress==9&&a.secondaryTerrainDig.progress==9&&project_live(a,false)&&project_live(a,true));
 CHECK(!guard(a,false)&&!guard(a,true));
 auto cp=snap(&a);auto q=restore(cp);CHECK(q&&snap(q.get())==cp&&!df_audit_logistics(q.get())&&!guard(*q,false)&&!guard(*q,true));canonical.reset();
 std::cout<<"ADMITTED_MUTUAL_CONFLICT canonical=PASS walls="<<wallA<<","<<wallB<<" uids="<<uids[0]<<","<<uids[1]<<std::endl;
 CHECK(!df_journal_begin(q.get()));
 if(alternate){
  const int replacement=q->index(4,5,3);CHECK(q->terrain_access_barrier(replacement));
  {World diagnostic(new DFWorld(*q),df_destroy);auto& v=*diagnostic;Project alt;alt.wall=replacement;alt.face=v.index(3,5,3);alt.far=v.index(5,5,3);alt.worker=1;alt.kit1=kits[0];alt.route[0]=replacement;alt.faces[0]=alt.face;
   int left=4096;v.budget=left;std::vector<int> path;bool live=v.terrain_access_live(alt,at(&v,1),left,path);
   bool safe=v.terrain_peer_carve_safe(alt,false,left);
   std::cout<<"ALTERNATE_PREFLIGHT live="<<live<<" peer_safe="<<safe<<" remaining="<<left<<std::endl;CHECK(live&&safe);}
  if(mode=="certificate"){
   // Prepared post-publication negative control: change the original kit's
   // reachable position to a dead-end across the candidate's overhead cell.
   // Both ordinary live and peer guards must still pass at commit time.
   auto t=restore(cp);CHECK(t);t->budget=4096;
   CHECK(t->terrain_access_step(0,at(t.get(),1))&&t->terrainAccessDig.wall==replacement);
   for(int i=0;i<60&&t->terrainAccessDig.progress<9;++i){t->budget=4096;CHECK(t->terrain_access_step(0,at(t.get(),1)));}
   auto alt=t->terrainAccessDig;CHECK(alt.wall==replacement&&alt.progress==9&&at(t.get(),1)==alt.face);
   {int left=4096;t->budget=left;CHECK(t->terrain_own_carve_safe(alt,alt.face,left));}
   air(*t,4,6,4);t->items[kits[0]].tile=t->index(4,6,4);rebuild(*t);
   CHECK(!df_audit_logistics(t.get())&&t->terrain_access_record_valid());
   auto prepared=snap(t.get());t=restore(prepared);CHECK(t&&snap(t.get())==prepared);alt=t->terrainAccessDig;
   int left=4096;t->budget=left;std::vector<int> path;
   bool live=t->terrain_access_live(alt,alt.face,left,path),peer=t->terrain_peer_carve_safe(alt,false,left),own=t->terrain_own_carve_safe(alt,alt.face,left);
   std::cout<<"CERTIFICATE_NEGATIVE live="<<live<<" peer="<<peer<<" own="<<own<<" remaining="<<left<<std::endl;
   CHECK(live&&peer&&!own&&left>0);
   t->budget=4096;CHECK(t->terrain_access_step(0,at(t.get(),1)));
   CHECK(t->solid(replacement)&&t->terrainAccessDig.wall==replacement&&t->terrainAccessDig.progress==9&&t->items[kits[0]].uid==uids[0]&&!df_audit_logistics(t.get()));
   // Independently remove the overhead support on a diagnostic clone;
   // physical connectivity must lose the original kit, without forced commit.
   {World oracle(new DFWorld(*t),df_destroy);auto& rock=oracle->tiles[replacement];rock.material=rock.hardness=rock.ore=0;rebuild(*oracle);CHECK(!oracle->walkable(oracle->neighbors(replacement)[5])&&!oracle->connected(alt.face,oracle->items[kits[0]].tile));}
   auto end=snap(t.get());auto restored=restore(end);CHECK(restored&&snap(restored.get())==end);
   std::cout<<"PASS isolated own-route certificate rejects actual scheduler commit"<<std::endl;return 0;
  }
  if(mode=="fault"){
   // Same authoritative start, same scheduler phase; count actual ordinary
   // scalar allocations before publication. Scope is not whole-tick rollback.
   auto control=restore(cp);CHECK(control);control->budget=4096;
   begin();bool ok=control->terrain_access_step(0,at(control.get(),1));measuring=false;const auto count=calls;
   CHECK(ok&&count>4&&control->terrainAccessDig.wall==replacement&&control->terrainAccessDig.progress==0);
   auto expected=snap(control.get());CHECK(!expected.empty());control.reset();
   std::set<uint64_t> positions{0,1,count/4,count/2,3*count/4,count-1};
   for(auto pos:positions){
    auto test=restore(cp);CHECK(test);test->budget=4096;bool threw=false;
    fail_after=long(pos);try{test->terrain_access_step(0,at(test.get(),1));}catch(const std::bad_alloc&){threw=true;}
    bool injected=fail_after<0;fail_after=-1;
    CHECK(injected&&threw&&snap(test.get())==cp&&!df_audit_logistics(test.get())&&test->terrain_access_record_valid());
    test->budget=4096;CHECK(test->terrain_access_step(0,at(test.get(),1))&&snap(test.get())==expected);
    test=restore(cp);CHECK(test);test->budget=4096;CHECK(test->terrain_access_step(0,at(test.get(),1))&&snap(test.get())==expected);
    std::cout<<"REPLAN_FAULT position="<<pos<<" rollback=PASS live_retry=PASS restored_retry=PASS"<<std::endl;
   }
   std::cout<<"PASS replan allocation atomicity side="<<side<<" calls="<<count<<" samples="<<positions.size()<<std::endl;return 0;
  }
  if(mode=="hazard"||mode=="thermal_resume"||mode=="support_resume"){
   // Let normal ticks publish the alternate. Inject a real journaled
   // thermal obstruction while it is reserved, before commit.
   unsigned steps=0;
   for(;steps<100&&q->terrainAccessDig.wall!=replacement;++steps)CHECK(!df_step(q.get(),1)&&!df_audit_logistics(q.get()));
   CHECK(steps<100&&q->solid(replacement)&&q->terrainAccessDig.wall==replacement);
   if(mode=="support_resume"){
    const int face=q->terrainAccessDig.face,foot=q->neighbors(face)[4];auto xyz=q->pos(foot);
    CHECK(q->solid(foot)&&q->walkable(face)&&!q->terrain_footprint_reserved(foot));
    CHECK(!df_fluid_excavate(q.get(),xyz[0],xyz[1],xyz[2]));CHECK(!q->solid(foot)&&!q->walkable(face));
    // The actual scheduler must reject the invalid live approach before carve.
    {World t(new DFWorld(*q),df_destroy);t->budget=4096;t->terrain_access_step(0,at(t.get(),1));CHECK(t->solid(replacement)&&t->solid(wallA)&&!df_audit_logistics(t.get())&&t->terrain_access_record_valid());}
    CHECK(!df_step(q.get(),1)&&q->solid(replacement)&&q->solid(wallA)&&!df_audit_logistics(q.get()));
    std::cout<<"SUPPORT_LOSS face="<<face<<" footing="<<foot<<" safe_hold=PASS"<<std::endl;
    CHECK(!df_place_wall(q.get(),xyz[0],xyz[1],xyz[2]));CHECK(q->solid(foot)&&q->walkable(face));
   }else{
   for(int k=0;k<24&&!q->unsafe_heat(replacement);++k)CHECK(!df_add_heat(q.get(),4,5,3));
   CHECK(q->unsafe_heat(replacement)&&!q->terrain_access_barrier(replacement));
   // Same-tick scheduler phase rejection on an isolated diagnostic copy.
   {World t(new DFWorld(*q),df_destroy);t->budget=4096;t->terrain_access_step(0,at(t.get(),1));CHECK(t->solid(replacement)&&t->solid(wallA)&&!df_audit_logistics(t.get())&&t->terrain_access_record_valid());}
   CHECK(!df_step(q.get(),1)&&q->solid(replacement)&&q->solid(wallA)&&!df_audit_logistics(q.get())&&q->terrain_access_record_valid());
   CHECK(state(*q,uids[0])>=0&&state(*q,uids[1])>=0&&replay(*q,cp));
   std::cout<<"PASS dynamic thermal obstruction after publication side="<<side<<" journal="<<df_journal_count(q.get())<<std::endl;if(mode=="hazard")return 0;
   // Remove only the hazard, never issue an excavation or assignment command.
   for(int k=0;k<24&&q->unsafe_heat(replacement);++k)CHECK(!df_remove_heat(q.get(),4,5,3));
   CHECK(!q->unsafe_heat(replacement));
   }
   unsigned recovery=0;for(;recovery<1500&&!(state(*q,uids[0])==4&&state(*q,uids[1])==4);++recovery){CHECK(!df_step(q.get(),1)&&!df_audit_logistics(q.get())&&q->terrain_access_record_valid()&&q->global_stair_capacity_valid());CHECK(state(*q,uids[0])>=0&&state(*q,uids[1])>=0);}
   CHECK(state(*q,uids[0])==4&&state(*q,uids[1])==4&&!q->solid(replacement)&&q->solid(wallA)&&replay(*q,cp));
   std::cout<<"PASS interruption recovery mode="<<mode<<" side="<<side<<" ticks="<<recovery<<" journal="<<df_journal_count(q.get())<<std::endl;return 0;
  }
  // Profile the actual scheduler publication in a canonical independent copy.
  std::vector<uint8_t> publication;
  for(int warm=0;warm<=1;++warm){
   auto t=restore(cp);CHECK(t);if(warm)t->ensure_connectivity();t->budget=4096;
   const auto rebuilds=t->nav.rebuilds;const bool dirty=t->connectivityDirty;
   begin();auto start=Clock::now();bool ok=t->terrain_access_step(0,at(t.get(),1));auto ms=std::chrono::duration<double,std::milli>(Clock::now()-start).count();measuring=false;
   CHECK(ok&&t->terrainAccessDig.wall==replacement&&t->terrainAccessDig.progress==0&&t->budget>=0&&t->budget<=4096);
   std::cout<<"CACHE_PROFILE side="<<side<<" warm="<<warm<<" dirty="<<dirty<<" rebuilds="<<(t->nav.rebuilds-rebuilds)<<" calls="<<calls<<" peak_requested="<<peak<<" total_requested="<<total<<" operations="<<(4096-t->budget)<<" ms="<<ms<<std::endl;
   auto result=snap(t.get());CHECK(!result.empty());if(!warm)publication=std::move(result);else CHECK(result==publication);
  }
  publication.clear();publication.shrink_to_fit();
  bool replanned=false;unsigned ticks=0;
  for(;ticks<1500&&!(state(*q,uids[0])==4&&state(*q,uids[1])==4);++ticks){
   CHECK(!df_step(q.get(),1)&&!df_audit_logistics(q.get())&&q->terrain_access_record_valid()&&q->global_stair_capacity_valid());
   auto p=q->terrainAccessDig,b=q->secondaryTerrainDig;
   if((p.wall==replacement&&p.kit1==kits[0])||(b.wall==replacement&&b.kit1==kits[0]))replanned=true;
   CHECK(state(*q,uids[0])>=0&&state(*q,uids[1])>=0);
  }
  std::cout<<"AUTONOMOUS_RESULT side="<<side<<" ticks="<<ticks<<" replanned="<<replanned<<" replacement_solid="<<q->solid(replacement)<<" originalA_solid="<<q->solid(wallA)<<" kit_states="<<state(*q,uids[0])<<","<<state(*q,uids[1])<<std::endl;
  CHECK(replanned&&!q->solid(replacement)&&q->solid(wallA)&&state(*q,uids[0])==4&&state(*q,uids[1])==4);
  CHECK(df_journal_count(q.get())==0&&replay(*q,cp));
  std::cout<<"PASS autonomous same-goal conflict replan and replay"<<std::endl;return 0;
 }
 for(int k=0;k<5;++k){CHECK(!df_step(q.get(),1)&&!df_audit_logistics(q.get())&&q->terrain_access_record_valid());CHECK(q->solid(wallA)&&q->solid(wallB));}
 std::cout<<"FULL_TICK_HOLD ticks=5 both_walls_intact=PASS"<<std::endl;
 // Safe physical resolution is an explicit external command, not a
 // claim of autonomous deadlock arbitration. Both edits are journaled.
 for(int y:{4,10})CHECK(!df_fluid_excavate(q.get(),6,y-1,4));
 bool safeA=guard(*q,false),safeB=guard(*q,true);
 std::cout<<"BYPASS_GUARDS primary="<<safeA<<" secondary="<<safeB<<std::endl;
 CHECK(safeA&&safeB);unsigned ticks=0;
 for(;ticks<500&&!(state(*q,uids[0])==4&&state(*q,uids[1])==4);++ticks){CHECK(!df_step(q.get(),1)&&!df_audit_logistics(q.get())&&q->terrain_access_record_valid());}
 std::cout<<"RESOLUTION ticks="<<ticks<<" walls="<<q->solid(wallA)<<","<<q->solid(wallB)<<" kit_states="<<state(*q,uids[0])<<","<<state(*q,uids[1])<<std::endl;
 CHECK(!q->solid(wallA)&&!q->solid(wallB)&&state(*q,uids[0])==4&&state(*q,uids[1])==4&&replay(*q,cp));
 std::cout<<"PASS admitted mutual conflict and journaled physical resolution"<<std::endl;return 0;
}
