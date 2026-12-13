#define FE_STAGE551_NO_MAIN
#include "../stage551/qualification.cpp"
// The engine's own macro scope ends before this direct-inclusion test.
// Windows headers may restore the legacy 'far' macro; member names are
// subject to the same preprocessing as local identifiers.
#ifdef far
#undef far
#endif

static bool overload_one(DFWorld* n,int x,int y,int z,int expected){
 int tile=-1,uid=0;uint64_t excess=0;
 for(int cargo=0;cargo<16;++cargo){
  if(!get(n,tile,uid,excess))return false;
  if(tile==n->index(x,y,z)&&uid==expected&&excess)return !df_apply_structural_overload(n,tile,uid)&&claim_at(n,x,y,z,expected);
  if(tile!=-1||df_supply_structural_item(n,7,x,y,z))return false;
 }return false;
}
// Diagnostic probe uses independent clones and never modifies the trajectory.
static bool stage552_span_probe(DFWorld* n,int target,const char* phase){
 auto bytes=snap(n);if(bytes.empty())return false;
 for(size_t i=0;i<n->dwarves.size();++i){
  World q(df_load(bytes.data(),uint32_t(bytes.size())),df_destroy);if(!q)return false;
  auto& d=q->dwarves[i];if(!d.health)continue;
  int origin=q->index(d.x,d.y,d.z),stage=q->frontier_repair_stage(1),remaining=4096;
  q->budget=4096;
  auto result=q->find_claim_local_descent(i,origin,remaining,false);
  std::cout<<"SPAN_PROBE phase="<<phase<<" tick="<<q->s.tick<<" worker="<<i+1
   <<" pending="<<q->pendingInfrastructureRepair.count(target)<<" destroyed="<<q->destroyedSurfaces.count(target)
   <<" stage="<<stage<<" stage_connected="<<(stage>=0&&q->connected(origin,stage))
   <<" stage_free="<<(stage>=0&&q->freeStockpiles.count(stage))
   <<" stage_clear="<<(stage>=0&&q->construction_terrain_clear(stage))
   <<" source_connected="<<q->connected(origin,q->items[1].tile)
   <<" source_available="<<q->materialAvailable[4].count(1)
   <<" allowed="<<q->terrain_goal_allowed(1)<<" wall="<<result.wall<<" budget_used="<<4096-remaining<<"\n";
  // Enumerate the four physical side entrances to the actual landing.
  // The production probe may reject all of them; log each distinct gate.
  int landing=q->items[1].tile;
  for(int k=0;k<4;++k){
   int wall=q->neighbors(landing)[k];if(wall<0)continue;
   int face=q->neighbors(wall)[5];
   DFWorld::TerrainAccessDig probe{wall,face,landing,1,-1,int(i+1),0};
   bool endpoint=q->strict_span_descent_endpoint(probe,landing);
   std::cout<<"SPAN_GEOMETRY worker="<<i+1<<" wall="<<wall<<" face="<<face
    <<" far="<<landing<<" far_column_site="<<q->bridge_column_site(landing)
    <<" endpoint="<<endpoint<<" barrier="<<q->terrain_access_barrier(wall,int(i))
    <<" stair_candidate="<<q->natural_stair_candidate(wall,int(i))
    <<" footprint="<<q->terrain_footprint_clear(probe)
    <<" face_connected="<<(face>=0&&q->connected(origin,face))<<"\n";
   if(endpoint){
    if(q->strict_span_descent_endpoint(probe,wall)||q->strict_span_descent_endpoint(probe,face))return false;
    auto wrong=probe;wrong.kit1=0;if(q->strict_span_descent_endpoint(wrong,landing))return false;
    wrong=probe;wrong.kit2=0;if(q->strict_span_descent_endpoint(wrong,landing))return false;
    q->strictRepairClaims=false;bool legacy=q->strict_span_descent_endpoint(probe,landing);q->strictRepairClaims=true;
    if(legacy)return false;
   }
  }
  if(result.wall>=0){
   std::vector<int> path;
   if(result.kit1!=1||result.kit2!=-1||!q->terrain_access_live(result,origin,remaining,path))return false;
  }
 }
 return snap(n)==bytes;
}
static int stage552_mixed_categories(){
 DFConfig cfg{12,12,8,3,42};World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();auto origin=snap(n);
 CHECK(!origin.empty()&&!df_journal_begin(n)&&modes(n)&&!df_enable_structural_history(n)&&!df_enable_strict_repair_claims(n));
 int z=n->dwarves[0].z,a=n->index(3,3,z),b=n->index(8,3,z),pa=n->index(3,3,z-1),pb=n->index(8,3,z-1);
 CHECK(!df_fluid_excavate(n,3,3,z-1)&&!df_fluid_excavate(n,8,3,z-1));
 CHECK(!df_designate_structural_infrastructure(n,3,3,z,4,3)&&!df_supply_structural_item(n,4,0,0,z)&&wait_built(n,3,3,z,13,1));
 CHECK(!df_enable_automatic_bridge_spans(n)&&!df_designate_bridge_span(n,7,3,9,3,z));
 CHECK(!df_supply_structural_item(n,4,0,0,z)&&wait_built(n,8,3,z,13,2));
 CHECK(reserve_recovery_storage(n,z,16));
 CHECK(overload_one(n,3,3,z,1)&&overload_one(n,8,3,z,2));
 CHECK(n->items[0].tile==pa&&n->items[1].tile==pb&&n->bridge_disaster_pending()&&claim_at(n,3,3,z,1)&&claim_at(n,8,3,z,2));
 CHECK(full_access(n)&&n->strict_nonbridge_recovery_pending()&&checkpoint(n)&&replay_equal(n,origin));
 CHECK(stage552_span_probe(n,b,"mixed_origin"));
 // Verify exact first-category rotation without modifying the authoritative
 // trajectory. The two cloned searches use distinct scheduled epochs;
 // do not assert the first category is always feasible in every world.
 auto cp=snap(n);for(size_t worker=0;worker<n->dwarves.size();++worker){
  World q(df_load(cp.data(),uint32_t(cp.size())),df_destroy);CHECK(q);
  while((q->s.tick+worker)%10)++q->s.tick;
  bool first=q->prefer_strict_nonbridge(worker);q->s.tick+=10;
  CHECK(q->prefer_strict_nonbridge(worker)!=first);q->s.tick+=10;CHECK(q->prefer_strict_nonbridge(worker)==first);
 }
 // Actual simulation: both original kits must be restored while the other
 // claim cannot be consumed as a spare. No explicit terrain commands here.
 bool sawNonspan=false,sawSpan=false,overlap=false,dualLive=false,spanEndpoint=false;int firstA=-1,firstB=-1,installedA=-1,installedB=-1;auto j=journal_of(n);
 for(int t=0;t<1000;++t){
  CHECK(!df_step(n,1)&&!df_audit_logistics(n)&&command_equal(j,journal_of(n)));
  bool ca=claim_at(n,3,3,z,1),cb=claim_at(n,8,3,z,2);
  if(n->terrainAccessDig.wall>=0&&n->secondaryTerrainDig.wall>=0){
   auto p=n->terrainAccessDig,s=n->secondaryTerrainDig;
   CHECK(p.worker!=s.worker&&p.kit1!=s.kit1&&n->terrain_footprints_disjoint(p,s));
   if((p.kit1==0&&s.kit1==1)||(p.kit1==1&&s.kit1==0))dualLive=true;
  }
  for(auto q:{n->terrainAccessDig,n->secondaryTerrainDig})if(q.wall>=0){
   CHECK(q.kit2==-1&&n->strict_terrain_claim_valid(q));
   if(q.kit1==0){sawNonspan=true;if(firstA<0)firstA=n->s.tick;overlap|=cb;}
   if(q.kit1==1){sawSpan=true;if(firstB<0)firstB=n->s.tick;
    if(n->strict_span_descent_endpoint(q,q.far)){
     CHECK(q.far==pb&&q.wall!=pb&&q.face!=pb&&!n->solid(pb));
     spanEndpoint=true;
    }
   }
  }
  if(installedA<0&&state(n,3,3,z,2,13,1)){installedA=n->s.tick;if(installedB<0)CHECK(stage552_span_probe(n,b,"nonspan_restored"));}
  if(installedB<0&&state(n,8,3,z,2,13,2))installedB=n->s.tick;
  CHECK(ca||installedA>=0);CHECK(cb||installedB>=0);
  if(t%25==0){
   CHECK(checkpoint(n));
   std::cout<<"MIXED_PROGRESS tick="<<n->s.tick<<" claims="<<ca<<","<<cb<<" projects="<<n->terrainAccessDig.kit1<<","<<n->secondaryTerrainDig.kit1<<" pins="<<n->pinnedTerrainKit<<","<<n->secondaryPinnedKit<<" stages="<<n->reconstruction_stage(a)<<","<<n->reconstruction_stage(b)<<" item_tiles="<<n->items[0].tile<<","<<n->items[1].tile<<" item_states="<<n->items[0].state<<","<<n->items[1].state<<" stairs="<<n->naturalStairs.size()<<" installed="<<installedA<<","<<installedB<<" salvage="<<n->salvageProject.lower<<" delivery="<<n->deliveryKit<<"\n";
  }
  if(installedA>=0&&installedB>=0)break;
 }
 std::cout<<"MIXED_RESULT nonspan="<<sawNonspan<<" span="<<sawSpan<<" overlap="<<overlap<<" installed="<<installedA<<","<<installedB<<" stairs="<<n->naturalStairs.size()<<" dual_live="<<dualLive<<" span_endpoint="<<spanEndpoint<<"\n";
 CHECK(sawNonspan);CHECK(sawSpan);CHECK(overlap);CHECK(dualLive);CHECK(spanEndpoint);CHECK(installedA>=0);CHECK(installedB>=0);CHECK(n->naturalStairs.size()>=2);
 CHECK(checkpoint(n)&&replay_equal(n,origin)&&!n->strict_nonbridge_recovery_pending()&&!n->bridge_disaster_pending());
 std::cout<<"STRICT_MIXED_CATEGORY first_nonspan="<<firstA<<" first_span="<<firstB<<" installed_ticks="<<installedA<<","<<installedB<<" alternate_epochs=PASS nonspan_during_span_claim=PASS original_uids=PASS replay=PASS\n";return 0;
}
static int wall_column(){
 DFConfig cfg{8,8,8,3,42};World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();auto origin=snap(n);
 CHECK(!origin.empty()&&!df_journal_begin(n)&&modes(n)&&!df_enable_structural_history(n)&&!df_enable_strict_repair_claims(n));
 int z=n->dwarves[0].z;
 CHECK(!df_designate_structural_wall(n,1,1,z,4)&&!df_supply_structural_item(n,4,0,0,z)&&wait_built(n,1,1,z,7,1));
 CHECK(!df_designate_structural_infrastructure(n,5,1,z,4,4)&&!df_supply_structural_item(n,4,0,0,z)&&wait_built(n,5,1,z,14,2));
 CHECK(!df_fluid_excavate(n,1,1,z)&&!df_fluid_excavate(n,5,1,z));
 CHECK(!df_step(n,1)&&!df_audit_logistics(n)&&claim_at(n,1,1,z,1)&&claim_at(n,5,1,z,2));
 bool directA=false,directB=false;int sa=n->reconstruction_stage(n->index(1,1,z)),sb=n->reconstruction_stage(n->index(5,1,z));
 CHECK(sa>=0&&sb>=0&&n->structuralStockpiles.size()==2);
 for(int t=0;t<500;++t){
  directA|=(n->items[0].state==1||n->items[0].state==2)&&n->items[0].destination==sa;
  directB|=(n->items[1].state==1||n->items[1].state==2)&&n->items[1].destination==sb;
  if(state(n,1,1,z,2,7,1)&&state(n,5,1,z,2,14,2))break;
  CHECK(!df_step(n,1)&&!df_audit_logistics(n));
 }
 CHECK(directA&&directB&&state(n,1,1,z,2,7,1)&&state(n,5,1,z,2,14,2)&&n->items.size()==2&&n->structuralStockpiles.size()==2);
 CHECK(checkpoint(n)&&replay_equal(n,origin));
 std::cout<<"STRICT_WALL_COLUMN actual_destruction=PASS direct_original_hauls=2 ordinary_clearance_piles=0 original_uids=1,2 replay=PASS\n";return 0;
}
#ifndef FE_STAGE552_NO_MAIN
int main(int argc,char** argv){
 lifecycle_diagnostics();std::cout<<std::unitbuf;std::cerr<<std::unitbuf;std::string mode=argc>1?argv[1]:"mixed";
 int rc=mode=="mixed"?stage552_mixed_categories():mode=="wall_column"?wall_column():1;
 if(!rc)std::cout<<"PASS Stage552 "<<mode<<"\n";return rc;
}

#endif
