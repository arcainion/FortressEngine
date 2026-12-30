using System;
using System.Runtime.InteropServices;
namespace FortressEngine {
 public static class Native {
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_shared_staging(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enqueue_shared_group(IntPtr world,uint priority,uint[] targets,uint[] stages,uint[] recipes,int count,uint[] deps,int depCount,out uint id);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_cancel_shared_group(IntPtr world,uint project);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_migrate_completed_shared_staging(IntPtr world,uint request,uint replacement);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_configure_automatic_shared_scheduler(IntPtr world,uint period,uint initial,uint ceiling);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_configure_automatic_shared_lifecycle(IntPtr world,uint enabled);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_copy_automatic_shared_policy(IntPtr world,[Out] uint[] words,int capacity);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_copy_shared_requests(IntPtr world,uint project,[Out] uint[] ids,int capacity);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_copy_shared_request_info(IntPtr world,uint request,[Out] uint[] words,int capacity);
 [StructLayout(LayoutKind.Sequential)] public struct RescueStats {public ulong recovered;public uint victim,worker,progress,reserved;}
 [StructLayout(LayoutKind.Sequential)] public struct NativeRescueReservation {public uint victim,worker,tile,progress;}
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_rescue(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_persistent_rescue(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_adaptive_rescue(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_set_rescue_capacity(IntPtr world,uint capacity);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_concurrent_rescue(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_get_concurrent_rescue_count(IntPtr world,out uint count);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_copy_rescue_reservations(IntPtr world,[Out] NativeRescueReservation[] rows,int capacity);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_copy_access_path(IntPtr world,int kind,uint victim,[Out] int[] path,int capacity);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_copy_access_reservations(IntPtr world,int kind,[Out] NativeRescueReservation[] rows,int capacity);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_rescue_pathfinding(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_get_rescue_stats(IntPtr world,out RescueStats stats);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_get_rescue_search_ops(IntPtr world,out uint ops);

 [StructLayout(LayoutKind.Sequential)] public struct BurialStats {public ulong health_lost,deaths;}
 [StructLayout(LayoutKind.Sequential)] public struct BurialWorker {public uint id,buried;public int x,y,z,health;}
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_burial_survival(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_get_burial_stats(IntPtr world,out BurialStats stats);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_get_burial_worker(IntPtr world,uint id,out BurialWorker worker);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_burial(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_get_buried_count(IntPtr world,out uint count);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_structural_cooldown(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_localized_structural(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_get_deferred_collapse(IntPtr world,out uint count);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_structural_evacuation(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_get_structural_escapes(IntPtr world,out ulong count);
 [StructLayout(LayoutKind.Sequential)] public struct StructuralImpact {public ulong hits,health_lost,deaths,blocked;}
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_populated_structural(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_get_structural_impact(IntPtr world,out StructuralImpact stats);
 [StructLayout(LayoutKind.Sequential)] public struct StructuralSchedule {public uint enabled,stage,operations,cursor,frontier;}
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_incremental_structural(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_get_structural_schedule(IntPtr world,out StructuralSchedule stats);
 [StructLayout(LayoutKind.Sequential)] public struct StructuralStats {public uint enabled,supported,unsupported,reserved;public ulong displacements;}
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_structural(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_get_structural_stats(IntPtr world,out StructuralStats stats);
 [StructLayout(LayoutKind.Sequential)] public struct EconomyStats {public uint enabled,allocated,retired,live,last_id,reused,harvested,food_consumed,drink_consumed,completed_wall,completed_stone,completed_kit,completed_smelt,completed_forge,completed_plant,completed_cook,completed_brew;}
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_long_horizon(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_get_economy_stats(IntPtr world,out EconomyStats stats);
 [StructLayout(LayoutKind.Sequential)] public struct Farm {public int id,x,y,z,state,remaining,item;}
 [StructLayout(LayoutKind.Sequential)] public struct Crop {public int kind,seed,product,plant_ticks,growth_ticks,product_count,seed_count;}
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_designate_farm(IntPtr world,int x,int y,int z);
 [StructLayout(LayoutKind.Sequential)] public struct NutritionStats { public int alive,hungry,thirsty,critical_food,critical_drink,crops,meals,drinks,nutrition_reserved,planting_orders,cooking_orders,brewing_orders; }
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_get_nutrition_stats(IntPtr world,out NutritionStats stats);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_supply_provision(IntPtr world,int type,int x,int y,int z);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_extract_loose_material(IntPtr world,int uid,int type);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_import_loose_material(IntPtr world,int type,int x,int y,int z,ref int uid);
 [StructLayout(LayoutKind.Sequential)] public struct MaterialConversion {public int recipe,first_uid,second_uid,x,y,z;}
 [StructLayout(LayoutKind.Sequential)] public struct NativeProductionEvent {public uint tick,sequence;public int kind,recipe,site,uid,before_type,after_type,before_state,after_state,before_worker,after_worker,before_destination,after_destination,secondary_uid;}
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_extract_profile_material(IntPtr world,int uid,int type);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_import_profile_material(IntPtr world,int type,int x,int y,int z,ref int uid);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_get_basalt_custody_stats(IntPtr world,out ulong imported,out ulong exported);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_extract_basalt_material(IntPtr world,int uid,ref uint units,ref uint enthalpy);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_import_basalt_material(IntPtr world,int x,int y,int z,uint units,uint enthalpy,ref int uid);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_extract_enthalpy_material(IntPtr world,int uid,int type,ref uint enthalpy);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_import_enthalpy_material(IntPtr world,int type,int x,int y,int z,uint enthalpy,ref int uid);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_convert_material_batch(IntPtr world,MaterialConversion[] units,int count,[Out] int[] outputs,int capacity);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_step_production_trace(IntPtr world,[Out] NativeProductionEvent[] events,int capacity,ref int written);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_cancel_coupled_reservation(IntPtr world,int uid,int worker,int destination);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_step_coupled_production_trace(IntPtr world,[Out] NativeProductionEvent[] events,int capacity,ref int written);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_step_consolidation_production_trace(IntPtr world,[Out] NativeProductionEvent[] events,int capacity,ref int written);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_step_nutrition_production_trace(IntPtr world,[Out] NativeProductionEvent[] events,int capacity,ref int written);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_step_access_production_trace(IntPtr world,[Out] NativeProductionEvent[] events,int capacity,ref int written);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_step_access_geometry_trace(IntPtr world,[Out] NativeProductionEvent[] events,int capacity,ref int written);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_step_hub_phase_trace(IntPtr world,[Out] NativeProductionEvent[] events,int capacity,ref int written);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_bridge_environment_cycle_trace(IntPtr world,int worker,int x,int y,int z,[Out] NativeProductionEvent[] events,int capacity,ref int written);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_bridge_fluid_admission_trace(IntPtr world,int action, int worker,int x,int y,int z,[Out] NativeProductionEvent[] events,int capacity,ref int written);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_environment_causal_trace(IntPtr world,int action,int x,int y,int z,[Out] NativeProductionEvent[] events,int capacity,ref int written);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_environment_hub_mutation_trace(IntPtr world,int action,int x,int y,int z,[Out] NativeProductionEvent[] events,int capacity,ref int written);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_step_hub_mutation_trace(IntPtr world,[Out] NativeProductionEvent[] events,int capacity,ref int written);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_step_bridge_fluid_trace(IntPtr world,[Out] NativeProductionEvent[] events,int capacity,ref int written);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_step_rescue_production_trace(IntPtr world,[Out] NativeProductionEvent[] events,int capacity,ref int written);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_step_continuous_production_trace(IntPtr world,[Out] NativeProductionEvent[] events,int capacity,ref int written);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_cancel_production_trace(IntPtr world,int recipe,int x,int y,int z,[Out] NativeProductionEvent[] events,int capacity,ref int written);

 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_set_auto_production(IntPtr world,int kind,int x,int y,int z);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_physical_nutrition(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_physical_nutrition(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_supply_structural_item(IntPtr world,int type,int x,int y,int z);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_structural_hauling(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_structural_nutrition(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_designate_structural_workshop(IntPtr world,int recipe,int x,int y,int z);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_resilient_logistics(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_surface_gravity(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_support_graph(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_structural_debris(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_surface_debris(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_debris_impact(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_flooded_debris_impact(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_hydraulic_debris_burial(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_emergency_access(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_corridor_access(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_general_access(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_cost_aware_access(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_persistent_access(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_fair_access(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_durable_access(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_managed_access(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_cooled_access(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_adaptive_access(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_reactive_access(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_precise_access(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_vertical_access(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_stacked_access(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_mixed_level_access(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_complete_prefix_access(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_indexed_prefix_access(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_stair_reconstruction(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_reconstruction_policy(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_get_construction_provenance(IntPtr world,int x,int y,int z,out int recipe,out int uid);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_deconstruct_structural_construction(IntPtr world,int x,int y,int z);
 [StructLayout(LayoutKind.Sequential)] public struct DeconstructionImpact {public uint dependent_losses,workers_affected,rescue_assignments_lost,falling_items;}
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_preview_structural_deconstruction(IntPtr world,int x,int y,int z,out DeconstructionImpact impact);
 [StructLayout(LayoutKind.Sequential)] public struct DeconstructionReservationLoss {public uint kind,worker,subject;public int x,y,z;public uint progress;}
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_preview_structural_reservation_losses(IntPtr world,int x,int y,int z,out DeconstructionImpact impact,[Out] DeconstructionReservationLoss[] records,int capacity);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_operational_guarded_deconstruction(IntPtr world,int x,int y,int z);
 [StructLayout(LayoutKind.Sequential)] public struct DeconstructionDetail {public uint kind;public int id,x,y,z,to_x,to_y,to_z;}
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_preview_structural_deconstruction_details(IntPtr world,int x,int y,int z,out DeconstructionImpact impact,[Out] DeconstructionDetail[] records,int capacity);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_structural_history_causes(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_guarded_structural_deconstruction(IntPtr world,int x,int y,int z);
 [StructLayout(LayoutKind.Sequential)] public struct StructuralHistoryEvent {public uint tick,kind;public int x,y,z,recipe,uid;}
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_structural_history(IntPtr world);
 [StructLayout(LayoutKind.Sequential)] public struct DemolitionJob {public int x,y,z,recipe,uid;public uint worker,progress;}
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_scheduled_demolition(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_queue_structural_demolition(IntPtr world,int x,int y,int z);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_cancel_structural_demolition(IntPtr world,int x,int y,int z);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_copy_demolition_jobs(IntPtr world,[Out] DemolitionJob[] jobs,int capacity);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_resilient_demolition(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_demolition_evacuation(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_region_evacuation(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_operational_demolition(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_production_demolition(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_egress_demolition(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_fatal_recovery(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_scheduling_closure(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_structural_thermal(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_structural_phases(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_structural_magma(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_structural_strength(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_item_enthalpy(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_basalt_recovery(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_basalt_logistics(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_basalt_provenance(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_fair_thermal_egress(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_shared_thermal_egress(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_automatic_bridge_spans(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_automatic_salvage_access(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_managed_salvage_projects(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_resilient_salvage_projects(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_transactional_support_salvage(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_cascading_bridge_recovery(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_clearance_aware_recovery(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_access_reassignment(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_clearance_lifecycle(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_project_clearance(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_exhaustion_recovery(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_fair_clearance_recovery(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_survivable_bridge_recovery(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_component_bridge_recovery(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_cross_claim_recovery(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_bottom_up_recovery(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_gravity_material_delivery(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_saturated_stair_recovery(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_dependency_deck_recovery(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_hardened_deck_recovery(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_terrain_access_recovery(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_natural_stair_recovery(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_corridor_terrain_recovery(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_turning_terrain_recovery(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_exclusive_terrain_recovery(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_staged_terrain_recovery(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_dynamic_terrain_recovery(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_transit_terrain_recovery(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_frontier_terrain_recovery(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_generalized_frontier_recovery(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_geological_degradation(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_downward_terrain_recovery(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_capacity_aware_terrain_recovery(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_multistage_downward_recovery(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_saturated_horizontal_recovery(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_mixed_direction_recovery(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_fair_goal_recovery(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_concurrent_terrain_recovery(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_concurrent_topology_recovery(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_concurrent_disaster_recovery(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_cross_level_recovery(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_recovery_liveness(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_global_stair_reservations(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_set_natural_stair_reservation(IntPtr world,int owner,int pairs);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_get_natural_stair_available(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_deep_descent_recovery(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_pinned_goal_recovery(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_cancel_terrain_access_project(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_set_bridge_span_intent(IntPtr world,int x,int y,int z,int state);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_salvage_bridge_segment(IntPtr world,int x,int y,int z);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_get_structural_overload(IntPtr world,out int tile,out int uid,out ulong excess);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_apply_structural_overload(IntPtr world,int expectedTile,int expectedUid);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_get_automatic_overload(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_set_automatic_overload(IntPtr world,int enabled);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_get_bridge_span_intent(IntPtr world,int x,int y,int z,out int state);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_designate_bridge_span(IntPtr world,int x1,int y1,int x2,int y2,int z);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_get_bridge_span(IntPtr world,int x,int y,int z,out Point first,out Point last);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_resumable_thermal_egress(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_copy_basalt_transfers(IntPtr world,[Out] uint[] records,int cap,out ulong total);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_harvest_partial_basalt(IntPtr world,int x,int y,int z);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_get_basalt_units(IntPtr world,int uid,out uint units);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_get_basalt_recovery_stats(IntPtr world,out ulong harvested,out ulong active);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_get_item_enthalpy(IntPtr world,int uid,out uint enthalpy);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_get_item_energy_stats(IntPtr world,out ulong energy,out ulong added,out ulong removed);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_get_structural_strength_stats(IntPtr world,out ulong failures,out ulong buriedHeatLost,out ulong weakenedKits);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_impact_recovery(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_hazard_evacuation(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_copy_evacuation_route(IntPtr world,uint worker,[Out] Point[] points,int capacity);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_page_structural_site_history(IntPtr world,int x,int y,int z,uint cursor,[Out] StructuralHistoryEvent[] events,int capacity,out uint next,out uint omitted);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_copy_structural_site_history(IntPtr world,int x,int y,int z,[Out] StructuralHistoryEvent[] events,int capacity,out uint omitted);

 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_copy_structural_history(IntPtr world,[Out] StructuralHistoryEvent[] events,int capacity,out uint omitted);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_abandon_structural_construction(IntPtr world,int x,int y,int z);
 // Feature >=224. Pass a validated array of 1..32 distinct sites.
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_abandon_structural_construction_group(IntPtr world,Point[] sites,int count);
 public static int AbandonConstructionGroup(IntPtr world,Point[] sites) {
  if(world==IntPtr.Zero || sites==null || sites.Length<1 || sites.Length>32) return -1;
  if(df_feature_version()<224) return -2;
  return df_abandon_structural_construction_group(world,sites,sites.Length);
 }
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_general_reconstruction(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_strict_repair_claims(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_get_strict_repair_claims(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_get_strict_repair_claim(IntPtr world,int x,int y,int z,out int uid);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_set_reconstruction_enabled(IntPtr world,int x,int y,int z,int enabled);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_get_reconstruction_enabled(IntPtr world,int x,int y,int z,out int enabled);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_extended_approach(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_immediate_access(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_dynamic_access(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_extended_hydraulic_displacement(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_built_kit_provenance(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_staircase_support(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_fair_construction_scheduling(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_component_material_scheduling(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_indexed_material_scheduling(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_scalable_workshop_scheduling(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_component_readiness_scheduling(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_get_built_kit(IntPtr world,int x,int y,int z,out uint uid,out int state);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_get_column_kit_accounting(IntPtr world,out uint completed,out uint destroyed);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_foundation_support(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_get_foundation_support(IntPtr world,int x,int y,int z);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_surface_navigation(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_get_surface(IntPtr world,int x,int y,int z,out int type,out int state);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_logistics_audit(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_audit_logistics(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_dynamic_construction_staging(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_designate_structural_stair(IntPtr world,int x,int y,int z,int direction,int kind);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_designate_structural_infrastructure(IntPtr world,int x,int y,int z,int direction,int kind);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_get_structural_infrastructure(IntPtr world,int x,int y,int z,out int kind);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_designate_structural_wall(IntPtr world,int x,int y,int z,int direction);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_industrial_reconciliation(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_set_structural_inventory_target(IntPtr world,int type,int count);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_queue_structural_recipe(IntPtr world,int x,int y,int z,int count);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_designate_structural_kitchen(IntPtr world,int x,int y,int z);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_queue_structural_meals(IntPtr world,int count);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_structural_nutrition_reservations(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_destructible_stockpiles(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_designate_structural_stockpile(IntPtr world,int x,int y,int z);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_remove_structural_stockpile(IntPtr world,int x,int y,int z);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_supply_seed(IntPtr world,int x,int y,int z);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_queue_plant(IntPtr world,int x,int y,int z);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_copy_farms(IntPtr world,[Out] Farm[] farms,int capacity);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_get_crop(int kind,out Crop crop);
 [StructLayout(LayoutKind.Sequential)] public struct Recipe {public int kind,first,second,output,ticks;}
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern IntPtr df_material_name(int id);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_queue_recipe(IntPtr world,int kind,int x,int y,int z);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_get_recipe(int kind,out Recipe recipe);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_set_coal_deposit(IntPtr world,int x,int y,int z);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_queue_smelting(IntPtr world,int x,int y,int z);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_queue_forging(IntPtr world,int x,int y,int z);
 [StructLayout(LayoutKind.Sequential)] public struct Construction {public int id,x,y,z,worker,item,progress,total,kind;}
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_designate_wall(IntPtr world,int x,int y,int z);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_cancel_wall(IntPtr world,int x,int y,int z);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_copy_construction(IntPtr world,[Out] Construction[] jobs,int capacity);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_designate_stonework(IntPtr world,int x,int y,int z);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_queue_stone_block(IntPtr world,int x,int y,int z);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_queue_masonry_kit(IntPtr world,int x,int y,int z);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_copy_workshops(IntPtr world,[Out] Point[] workshops,int capacity);
 [StructLayout(LayoutKind.Sequential)] public struct Item {public int id,type,quantity,x,y,z,state,worker,destination;}
 [StructLayout(LayoutKind.Sequential)] public struct Stockpile {public int id,x,y,z,occupied;}
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_designate_stockpile(IntPtr world,int x,int y,int z);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_copy_items(IntPtr world,[Out] Item[] items,int capacity);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_copy_stockpiles(IntPtr world,[Out] Stockpile[] piles,int capacity);
 [StructLayout(LayoutKind.Sequential)] public struct WorkStats {public uint searches,expansions,cache_hits,deferred,candidates;}
 [StructLayout(LayoutKind.Sequential)] public struct Job {public int id,x,y,z,worker,progress,total;}
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_get_work_stats(IntPtr world,out WorkStats stats);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_copy_jobs(IntPtr world,[Out] Job[] jobs,int capacity);
 [StructLayout(LayoutKind.Sequential)] public struct GraphStats {public ulong tiles_relabelled,chunks_rebuilt,portal_edges;}
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_get_graph_stats(IntPtr world,out GraphStats stats);
 [StructLayout(LayoutKind.Sequential)] public struct NavStats {public uint components,rebuilds,rejected;}
 [StructLayout(LayoutKind.Sequential)] public struct JobDetail {public int kind,id,state,worker,x,y,z,progress,total,remaining,recipe;}
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_get_nav_stats(IntPtr world,out NavStats stats);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_connected(IntPtr world,int ax,int ay,int az,int bx,int by,int bz);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_cancel_mine(IntPtr world,int x,int y,int z);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_copy_job_details(IntPtr world,[Out] JobDetail[] jobs,int capacity);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_remove_stairs(IntPtr world,int x,int y,int z);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_place_wall(IntPtr world,int x,int y,int z);
 [StructLayout(LayoutKind.Sequential)] public struct Point {public int x,y,z;}
 [StructLayout(LayoutKind.Sequential)] public struct PortalWorkStats {public uint attempts,accepted,fallbacks,operations;}
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_get_portal_work_stats(IntPtr world,out PortalWorkStats stats);
 [StructLayout(LayoutKind.Sequential)] public struct RouteStats {public uint operations,regions_expanded,tiles_expanded,portals,required;}
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_plan_route(IntPtr world,Point start,Point goal,uint limit,[Out] Point[] points,int capacity,out RouteStats stats);
 const string Lib="FortressEngine";
 [StructLayout(LayoutKind.Sequential)] public struct Config {public int width,height,levels,dwarves;public uint seed;}
 [StructLayout(LayoutKind.Sequential)] public struct Tile {public int material,hardness,water,temperature,ore,designation,stairs;}
 [StructLayout(LayoutKind.Sequential)] public struct Dwarf {public int id,x,y,z,food,drink,sleep,social,work,health,stamina,mood,stress,mining,crafting,farming,activity;}
 [StructLayout(LayoutKind.Sequential)] public struct Stats {public uint tick;public int food,drink,stone,iron_ore,coal,iron_bar,pickaxe,raw_meat,meals,pending;}
 [StructLayout(LayoutKind.Sequential)] public struct Command {public uint tick;public int kind,a,b,c;}
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_chunk_revisions(IntPtr world,[Out] ulong[] revisions,int capacity);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_journal_begin(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_journal_count(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_journal_copy(IntPtr world,[Out] Command[] commands,int capacity);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern IntPtr df_replay(byte[] checkpoint,uint size,Command[] commands,int count,uint end);
 // Feature226: see fortress.h for the word layout, index convention and limits.
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_construction_projects(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_get_construction_projects_enabled(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_designate_construction_blueprint(IntPtr world,uint priority,uint[] targets,uint[] staging,int count,uint[] dependencies,int depCount,out uint id);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_activate_construction_project(IntPtr world,uint id);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_complete_construction_project(IntPtr world,uint id);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_cancel_construction_project(IntPtr world,uint id);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_copy_construction_projects(IntPtr world,[Out] uint[] ids,int capacity);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_copy_construction_project_info(IntPtr world,uint id,[Out] uint[] words,int capacity);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_copy_construction_project_members(IntPtr world,uint id,int kind,[Out] uint[] members,int capacity);
 // Feature227 typed low-level calls. Prefer ConstructionProjects for checked array lengths.
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_designate_typed_construction_blueprint(IntPtr world,uint priority,uint[] targets,uint[] staging,uint[] recipes,int count,uint[] dependencies,int depCount,out uint id);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_copy_construction_project_recipes(IntPtr world,uint id,[Out] uint[] recipes,int capacity);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_copy_construction_project_estimate(IntPtr world,uint id,[Out] uint[] words,int capacity);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern uint df_feature_version();
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_get_config(IntPtr world,out Config config);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_save_size(IntPtr world,out uint size);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_save(IntPtr world,[Out] byte[] data,uint capacity);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern IntPtr df_load(byte[] data,uint size);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_copy_chunk(IntPtr world,int cx,int cy,int cz,[Out] Tile[] tiles,int capacity);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern uint df_abi_version();
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern IntPtr df_create(ref Config config);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern IntPtr df_create_profile(ref Config config,uint profile);
 [StructLayout(LayoutKind.Sequential)] public struct FluidStats { public uint enabled,volume,wet_cells,probes; public ulong added,removed; }
 [StructLayout(LayoutKind.Sequential)] public struct PhaseTile { public uint water,magma,steam,rock,latent; }
 [StructLayout(LayoutKind.Sequential)] public struct PhaseStats { public uint enabled,water,magma,steam,rock; public ulong sensible,latent,water_added,water_removed,magma_added,magma_removed,evaporated,condensed; }
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_vapor_transport(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_populated_thermal(IntPtr world);
 [StructLayout(LayoutKind.Sequential)] public struct EnvironmentalStats {public ulong temperature_damage,magma_damage,steam_damage,drowning_damage,actual_health_lost,thermal_deaths,magma_deaths,steam_deaths,drowning_deaths,mixed_deaths,evacuation_attempts,evacuation_steps,evacuation_failures,route_invalidations;}
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_nutrition_recovery(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_environmental_telemetry(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_get_environmental_stats(IntPtr world,out EnvironmentalStats stats);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_safe_thermal_routes(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_thermal_hazards(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_phases(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_get_phase_tile(IntPtr world,int x,int y,int z,out PhaseTile tile);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_copy_phase_layer(IntPtr world,int z,[Out] PhaseTile[] tiles,int capacity);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_get_phase_stats(IntPtr world,out PhaseStats stats);
 [StructLayout(LayoutKind.Sequential)] public struct ThermalTile { public uint energy,temperature,magma; }
 [StructLayout(LayoutKind.Sequential)] public struct ThermalStats { public uint enabled,probes,active_cells,magma_volume; public ulong energy,energy_added,energy_removed,magma_added,magma_removed; }
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_thermal(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_add_heat(IntPtr world,int x,int y,int z);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_remove_heat(IntPtr world,int x,int y,int z);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_add_magma(IntPtr world,int x,int y,int z);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_drain_magma(IntPtr world,int x,int y,int z);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_get_thermal_tile(IntPtr world,int x,int y,int z,out ThermalTile tile);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_copy_thermal_layer(IntPtr world,int z,[Out] ThermalTile[] tiles,int capacity);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_get_thermal_stats(IntPtr world,out ThermalStats stats);
 [StructLayout(LayoutKind.Sequential)] public struct FloodStats { public uint enabled,endangered,submerged,submerged_items,wet_farms,flooded_workshops,flooded_stockpiles; }
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_unrestricted_hydrology(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_get_flood_stats(IntPtr world,out FloodStats stats);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_populated_hydrology(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_seed_geological_reservoirs(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_get_hydraulic_boundary(IntPtr world,int x,int y,int z);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_set_hydraulic_boundary(IntPtr world,int kind,int x,int y,int z);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_enable_hydrology(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_add_water(IntPtr world,int x,int y,int z);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_drain_water(IntPtr world,int x,int y,int z);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_fluid_excavate(IntPtr world,int x,int y,int z);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_get_fluid_stats(IntPtr world,out FluidStats stats);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_get_generation_profile(IntPtr world,out uint profile);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern void df_destroy(IntPtr world);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_step(IntPtr world,uint ticks);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_get_tile(IntPtr world,int x,int y,int z,out Tile tile);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_copy_layer(IntPtr world,int z,[Out] Tile[] tiles,int capacity);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_copy_dwarves(IntPtr world,[Out] Dwarf[] dwarves,int capacity);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_get_stats(IntPtr world,out Stats stats);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_designate_mine(IntPtr world,int x,int y,int z);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_set_stairs(IntPtr world,int x,int y,int z);
 [DllImport(Lib,CallingConvention=CallingConvention.Cdecl)] public static extern int df_queue_production(IntPtr world,int recipe,int quantity);
 }
}
