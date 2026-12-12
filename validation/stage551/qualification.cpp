#define FE_STAGE544_NO_MAIN
#include "../stage544/qualification.cpp"
static bool full_access(DFWorld* n){
 // Public mode chain, enabled after the qualified explicit overload. Thermal
 // and natural-stair modes are incompatible with the overload command itself.
 const std::pair<const char*,int32_t(*)(DFWorld*)> modes[]={
  {"structural_nutrition_reservations",df_enable_structural_nutrition_reservations},
  {"scheduled_demolition",df_enable_scheduled_demolition},
  {"resilient_demolition",df_enable_resilient_demolition},
  {"demolition_evacuation",df_enable_demolition_evacuation},
  {"region_evacuation",df_enable_region_evacuation},
  {"operational_demolition",df_enable_operational_demolition},
  {"production_demolition",df_enable_production_demolition},
  {"egress_demolition",df_enable_egress_demolition},
  {"fatal_recovery",df_enable_fatal_recovery},
  {"hazard_evacuation",df_enable_hazard_evacuation},
  {"impact_recovery",df_enable_impact_recovery},
  {"scheduling_closure",df_enable_scheduling_closure},
  {"structural_thermal",df_enable_structural_thermal},
  {"structural_phases",df_enable_structural_phases},
  {"automatic_bridge_spans",df_enable_automatic_bridge_spans},
  {"automatic_salvage_access",df_enable_automatic_salvage_access},
  {"managed_salvage_projects",df_enable_managed_salvage_projects},
  {"resilient_salvage_projects",df_enable_resilient_salvage_projects},
  {"transactional_support_salvage",df_enable_transactional_support_salvage},
  {"cascading_bridge_recovery",df_enable_cascading_bridge_recovery},
  {"clearance_aware_recovery",df_enable_clearance_aware_recovery},
  {"access_reassignment",df_enable_access_reassignment},
  {"clearance_lifecycle",df_enable_clearance_lifecycle},
  {"project_clearance",df_enable_project_clearance},
  {"exhaustion_recovery",df_enable_exhaustion_recovery},
  {"fair_clearance_recovery",df_enable_fair_clearance_recovery},
  {"survivable_bridge_recovery",df_enable_survivable_bridge_recovery},
  {"component_bridge_recovery",df_enable_component_bridge_recovery},
  {"cross_claim_recovery",df_enable_cross_claim_recovery},
  {"bottom_up_recovery",df_enable_bottom_up_recovery},
  {"gravity_material_delivery",df_enable_gravity_material_delivery},
  {"saturated_stair_recovery",df_enable_saturated_stair_recovery},
  {"dependency_deck_recovery",df_enable_dependency_deck_recovery},
  {"hardened_deck_recovery",df_enable_hardened_deck_recovery},
  {"terrain_access_recovery",df_enable_terrain_access_recovery},
  {"natural_stair_recovery",df_enable_natural_stair_recovery},
  {"corridor_terrain_recovery",df_enable_corridor_terrain_recovery},
  {"turning_terrain_recovery",df_enable_turning_terrain_recovery},
  {"exclusive_terrain_recovery",df_enable_exclusive_terrain_recovery},
  {"staged_terrain_recovery",df_enable_staged_terrain_recovery},
  {"dynamic_terrain_recovery",df_enable_dynamic_terrain_recovery},
  {"transit_terrain_recovery",df_enable_transit_terrain_recovery},
  {"frontier_terrain_recovery",df_enable_frontier_terrain_recovery},
  {"generalized_frontier_recovery",df_enable_generalized_frontier_recovery},
  {"geological_degradation",df_enable_geological_degradation},
  {"downward_terrain_recovery",df_enable_downward_terrain_recovery},
  {"capacity_aware_terrain_recovery",df_enable_capacity_aware_terrain_recovery},
  {"multistage_downward_recovery",df_enable_multistage_downward_recovery},
  {"saturated_horizontal_recovery",df_enable_saturated_horizontal_recovery},
  {"mixed_direction_recovery",df_enable_mixed_direction_recovery},
  {"pinned_goal_recovery",df_enable_pinned_goal_recovery},
  {"deep_descent_recovery",df_enable_deep_descent_recovery},
  {"fair_goal_recovery",df_enable_fair_goal_recovery},
  {"global_stair_reservations",df_enable_global_stair_reservations},
  {"concurrent_terrain_recovery",df_enable_concurrent_terrain_recovery},
  {"concurrent_topology_recovery",df_enable_concurrent_topology_recovery},
  {"concurrent_disaster_recovery",df_enable_concurrent_disaster_recovery},
  {"cross_level_recovery",df_enable_cross_level_recovery},
  {"recovery_liveness",df_enable_recovery_liveness},
 };
 for(auto e:modes)if(int rc=e.second(n)){std::cerr<<"MODE_REJECT "<<e.first<<" rc="<<rc<<"\n";return false;}return true;
}
static bool claim_at(DFWorld* n,int x,int y,int z,int expected){
 int uid=-1;return df_get_strict_repair_claim(n,x,y,z,&uid)==(expected?1:0)&&uid==expected;
}
static int standalone(){
 DFConfig cfg{8,8,8,3,42};World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();auto origin=snap(n);
 CHECK(!origin.empty()&&!df_journal_begin(n)&&modes(n)&&!df_enable_structural_history(n)&&!df_enable_strict_repair_claims(n));
 int x=3,y=3,z=n->dwarves[0].z,a=n->index(x,y,z),pit=n->index(x,y,z-1);
 CHECK(!df_fluid_excavate(n,x,y,z-1)&&!df_designate_structural_infrastructure(n,x,y,z,4,3)&&!df_supply_structural_item(n,4,0,0,z)&&wait_built(n,x,y,z,13,1));
 CHECK(reserve_recovery_storage(n,z,16));int tile=-1,uid=0;uint64_t excess=0;int cargo=0;
 for(;cargo<16;++cargo){CHECK(get(n,tile,uid,excess));if(tile==a&&uid==1&&excess)break;CHECK(tile==-1&&!df_supply_structural_item(n,7,x,y,z));}
 CHECK(cargo>0&&cargo<16&&!df_apply_structural_overload(n,tile,uid)&&claim_at(n,x,y,z,1)&&n->items[0].tile==pit);
 CHECK(!df_supply_structural_item(n,4,0,0,z));int spare=int(n->items.size()-1);
 CHECK(full_access(n)&&n->bridgePlans.empty()&&n->strict_nonbridge_recovery_pending()&&n->terrain_goal_pending(0)&&checkpoint(n)&&replay_equal(n,origin));
 int stage=n->reconstruction_stage(a);CHECK(stage>=0&&!n->connected(pit,stage));
 bool project=false,activeRoundtrip=false,carved=false;int first=-1,installed=-1;std::set<int> sites;
 auto journal=journal_of(n);
 for(int t=0;t<800;++t){
  auto primary=n->terrainAccessDig,secondary=n->secondaryTerrainDig;
  CHECK(!df_step(n,1)&&!df_audit_logistics(n)&&command_equal(journal,journal_of(n)));
  for(auto q:{primary,secondary})if(q.wall>=0&&!n->solid(q.wall)){carved=true;sites.insert(q.wall);}
  for(auto q:{n->terrainAccessDig,n->secondaryTerrainDig})if(q.wall>=0){
   CHECK(q.kit1==0&&q.kit2==-1&&n->strict_terrain_claim_valid(q));project=true;if(first<0)first=n->s.tick;
   if(!activeRoundtrip){
    auto cp=snap(n);CHECK(checkpoint(n)&&cp.size()>16);
    // The same inner bytes without envelope172 must fail closed.
    World legacy(df_load(cp.data()+12,uint32_t(cp.size()-16)),df_destroy);CHECK(!legacy);activeRoundtrip=true;
   }
  }
  CHECK(n->items[spare].state!=4);
  if(state(n,x,y,z,2,13,1)){installed=n->s.tick;break;}
  CHECK(claim_at(n,x,y,z,1));
 }
 CHECK(project&&activeRoundtrip&&carved&&installed>=0&&n->naturalStairs.size()>0&&claim_at(n,x,y,z,0)&&checkpoint(n)&&replay_equal(n,origin));
 std::cout<<"STRICT_NONSPAN_ACCESS fresh_world=PASS registered_spans=0 first_project="<<first<<" installed="<<installed<<" distinct_carves="<<sites.size()<<" original_uid=1 spare_preserved=PASS active_checkpoint=PASS legacy_inner_rejected=PASS replay=PASS\n";return 0;
}
#ifndef FE_STAGE551_NO_MAIN
int main(){lifecycle_diagnostics();std::cout<<std::unitbuf;std::cerr<<std::unitbuf;int rc=standalone();if(!rc)std::cout<<"PASS Stage551 standalone\n";return rc;}

#endif
