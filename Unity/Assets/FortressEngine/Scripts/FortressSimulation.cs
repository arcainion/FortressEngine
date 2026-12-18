using System;
using UnityEngine;
namespace FortressEngine {
 public sealed class FortressSimulation : MonoBehaviour {
 [SerializeField] int width=32,height=32,levels=12,population=10;
 [SerializeField] uint seed=42;
 [SerializeField] bool geologicalTerrain=false;
 public uint GenerationProfile { get; private set; }
 [SerializeField] bool paused;
 IntPtr world; bool destroyed; double accumulator; public Native.Dwarf[] Dwarves {get;private set;}
 public Native.Tile[] Layer {get;private set;} public Native.Stats Stats {get;private set;}
 public int ViewLevel {get;private set;} public int Levels => levels; public int WorldGeneration {get;private set;} public int Width => width; public int Height => height;
 public event Action SnapshotChanged;
 void Start(){if(destroyed||world!=IntPtr.Zero)return;try {if(Native.df_abi_version()!=1||Native.df_feature_version()<3)throw new Exception("ABI mismatch");var c=new Native.Config{width=width,height=height,levels=levels,dwarves=population,seed=seed};if(geologicalTerrain&&Native.df_feature_version()<22)throw new Exception("Geological profile requires engine v0.22");world=geologicalTerrain?Native.df_create_profile(ref c,1):Native.df_create(ref c);GenerationProfile=geologicalTerrain?1u:0u;if(world==IntPtr.Zero)throw new Exception("Native world creation failed");Dwarves=new Native.Dwarf[population];Layer=new Native.Tile[width*height];ViewLevel=levels/2;Refresh();}catch(Exception e){Debug.LogException(e,this);enabled=false;}}
 void Update(){if(paused||world==IntPtr.Zero)return;accumulator+=Time.unscaledDeltaTime;uint n=(uint)Math.Min(8,Math.Floor(accumulator*10));if(n==0)return;if(Native.df_step(world,n)!=0){paused=true;Debug.LogError("Native simulation failed; reset required",this);return;}accumulator-=n*0.1;Refresh();}
 // Explicit opt-in after caller enables construction prerequisites at tick
 // zero. No implicit feature setup or automatic mutation during Start/Load.
 public int EnableConstructionProjects(){int rc=ConstructionProjects.Enable(world);if(rc==0)Refresh();return rc;}
 public int EnableAutomaticSharedStaging(){int rc=AutomaticConstructionScheduler.Enable(world);if(rc==0)Refresh();return rc;}
 public int ConfigureAutomaticSharedScheduler(uint period,uint initial,uint ceiling){int rc=AutomaticConstructionScheduler.Configure(world,period,initial,ceiling);if(rc==0)Refresh();return rc;}
 public int SetAutomaticSharedLifecycle(bool enabled){int rc=AutomaticConstructionScheduler.SetLifecycle(world,enabled);if(rc==0)Refresh();return rc;}
 public int EnqueueSharedGroup(uint priority,uint[] targets,uint[] stages,ConstructionProjects.Recipe[] recipes,uint[] dependencies,ref uint id){int rc=AutomaticConstructionScheduler.Enqueue(world,priority,targets,stages,recipes,dependencies,ref id);if(rc==0)Refresh();return rc;}
 public int CancelSharedGroup(uint id){int rc=AutomaticConstructionScheduler.Cancel(world,id);if(rc==0)Refresh();return rc;}
 public int MigrateCompletedSharedStaging(uint request,uint replacement){int rc=AutomaticConstructionScheduler.Migrate(world,request,replacement);if(rc==0)Refresh();return rc;}
 public int ReadAutomaticSharedPolicy(out AutomaticConstructionScheduler.Policy policy)=>AutomaticConstructionScheduler.ReadPolicy(world,out policy);
 public int ListSharedRequests(uint project,out uint[] ids)=>AutomaticConstructionScheduler.ListRequests(world,project,out ids);
 public int ReadSharedRequest(uint id,out AutomaticConstructionScheduler.Request request)=>AutomaticConstructionScheduler.ReadRequest(world,id,out request);
 public int EnableVaporTransport(){if(world==IntPtr.Zero||Native.df_feature_version()<29)return -1;int rc=Native.df_enable_vapor_transport(world);if(rc==0)Refresh();return rc;}
 public int EnablePopulatedThermal(){if(world==IntPtr.Zero||Native.df_feature_version()<31)return -1;int rc=Native.df_enable_populated_thermal(world);if(rc==0)Refresh();return rc;}
 public int EnableRescue(){if(world==IntPtr.Zero||Native.df_feature_version()<45)return -1;int rc=Native.df_enable_rescue(world);if(rc==0)Refresh();return rc;}
 public int EnableAdaptiveRescue(){if(world==IntPtr.Zero||Native.df_feature_version()<50)return -1;int rc=Native.df_enable_adaptive_rescue(world);if(rc==0)Refresh();return rc;}
 public int SetRescueCapacity(uint capacity){if(world==IntPtr.Zero||Native.df_feature_version()<49)return -1;int rc=Native.df_set_rescue_capacity(world,capacity);if(rc==0)Refresh();return rc;}
 public int EnablePersistentRescue(){if(world==IntPtr.Zero||Native.df_feature_version()<48)return -1;int rc=Native.df_enable_persistent_rescue(world);if(rc==0)Refresh();return rc;}
 public int EnableConcurrentRescue(){if(world==IntPtr.Zero||Native.df_feature_version()<47)return -1;int rc=Native.df_enable_concurrent_rescue(world);if(rc==0)Refresh();return rc;}
 public bool TryGetConcurrentRescueCount(out uint count){count=0;return world!=IntPtr.Zero&&Native.df_feature_version()>=47&&Native.df_get_concurrent_rescue_count(world,out count)==0;}
 public int EnableRescuePathfinding(){if(world==IntPtr.Zero||Native.df_feature_version()<46)return -1;int rc=Native.df_enable_rescue_pathfinding(world);if(rc==0)Refresh();return rc;}
 public bool TryGetRescueStats(out Native.RescueStats stats){stats=default;return world!=IntPtr.Zero&&Native.df_feature_version()>=45&&Native.df_get_rescue_stats(world,out stats)==0;}
 public bool TryGetRescueSearchOps(out uint ops){ops=0;return world!=IntPtr.Zero&&Native.df_feature_version()>=46&&Native.df_get_rescue_search_ops(world,out ops)==0;}
 public int EnableBurialSurvival(){if(world==IntPtr.Zero||Native.df_feature_version()<44)return -1;int rc=Native.df_enable_burial_survival(world);if(rc==0)Refresh();return rc;}
 public bool TryGetBurialStats(out Native.BurialStats stats){stats=default;return world!=IntPtr.Zero&&Native.df_feature_version()>=44&&Native.df_get_burial_stats(world,out stats)==0;}
 public bool TryGetBurialWorker(uint id,out Native.BurialWorker worker){worker=default;return world!=IntPtr.Zero&&Native.df_feature_version()>=44&&Native.df_get_burial_worker(world,id,out worker)==0;}
 public int EnableBurial(){if(world==IntPtr.Zero||Native.df_feature_version()<43)return -1;int rc=Native.df_enable_burial(world);if(rc==0)Refresh();return rc;}
 public bool TryGetBuriedCount(out uint count){count=0;return world!=IntPtr.Zero&&Native.df_feature_version()>=43&&Native.df_get_buried_count(world,out count)==0;}
 public int EnableStructuralCooldown(){if(world==IntPtr.Zero||Native.df_feature_version()<42)return -1;int rc=Native.df_enable_structural_cooldown(world);if(rc==0)Refresh();return rc;}
 public int EnableLocalizedStructural(){if(world==IntPtr.Zero||Native.df_feature_version()<41)return -1;int rc=Native.df_enable_localized_structural(world);if(rc==0)Refresh();return rc;}
 public bool TryGetDeferredCollapse(out uint count){count=0;return world!=IntPtr.Zero&&Native.df_feature_version()>=41&&Native.df_get_deferred_collapse(world,out count)==0;}
 public int EnableStructuralEvacuation(){if(world==IntPtr.Zero||Native.df_feature_version()<40)return -1;int rc=Native.df_enable_structural_evacuation(world);if(rc==0)Refresh();return rc;}
 public bool TryGetStructuralEscapes(out ulong count){count=0;return world!=IntPtr.Zero&&Native.df_feature_version()>=40&&Native.df_get_structural_escapes(world,out count)==0;}
 public int EnablePopulatedStructural(){if(world==IntPtr.Zero||Native.df_feature_version()<38)return -1;int rc=Native.df_enable_populated_structural(world);if(rc==0)Refresh();return rc;}
 public bool TryGetStructuralImpact(out Native.StructuralImpact stats){stats=default;return world!=IntPtr.Zero&&Native.df_feature_version()>=38&&Native.df_get_structural_impact(world,out stats)==0;}
 public int EnableIncrementalStructural(){if(world==IntPtr.Zero||Native.df_feature_version()<37)return -1;int rc=Native.df_enable_incremental_structural(world);if(rc==0)Refresh();return rc;}
 public bool TryGetStructuralSchedule(out Native.StructuralSchedule stats){stats=default;return world!=IntPtr.Zero&&Native.df_feature_version()>=37&&Native.df_get_structural_schedule(world,out stats)==0;}
 public int EnableStructural(){if(world==IntPtr.Zero||Native.df_feature_version()<36)return -1;int rc=Native.df_enable_structural(world);if(rc==0)Refresh();return rc;}
 public bool TryGetStructuralStats(out Native.StructuralStats stats){stats=default;return world!=IntPtr.Zero&&Native.df_feature_version()>=36&&Native.df_get_structural_stats(world,out stats)==0;}
 public int EnableNutritionRecovery(){if(world==IntPtr.Zero||Native.df_feature_version()<35)return -1;int rc=Native.df_enable_nutrition_recovery(world);if(rc==0)Refresh();return rc;}
 public int EnableEnvironmentalTelemetry(){if(world==IntPtr.Zero||Native.df_feature_version()<34)return -1;int rc=Native.df_enable_environmental_telemetry(world);if(rc==0)Refresh();return rc;}
 public bool TryGetEnvironmentalStats(out Native.EnvironmentalStats stats){stats=default(Native.EnvironmentalStats);return world!=IntPtr.Zero&&Native.df_feature_version()>=34&&Native.df_get_environmental_stats(world,out stats)==0;}
 public int EnableSafeThermalRoutes(){if(world==IntPtr.Zero||Native.df_feature_version()<33)return -1;int rc=Native.df_enable_safe_thermal_routes(world);if(rc==0)Refresh();return rc;}
 public int EnableThermalHazards(){if(world==IntPtr.Zero||Native.df_feature_version()<32)return -1;int rc=Native.df_enable_thermal_hazards(world);if(rc==0)Refresh();return rc;}
 bool PhaseReady()=>world!=IntPtr.Zero&&Native.df_feature_version()>=28;
 public int EnablePhases(){if(!PhaseReady())return -1;int rc=Native.df_enable_phases(world);if(rc==0)Refresh();return rc;}
 public bool TryGetPhaseTile(int x,int y,int z,out Native.PhaseTile tile){tile=default;return PhaseReady()&&Native.df_get_phase_tile(world,x,y,z,out tile)==0;}
 public bool TryCopyPhaseLayer(int z,Native.PhaseTile[] tiles){return PhaseReady()&&tiles!=null&&tiles.Length>=width*height&&Native.df_copy_phase_layer(world,z,tiles,tiles.Length)==width*height;}
 public bool TryGetPhaseStats(out Native.PhaseStats stats){stats=default;return PhaseReady()&&Native.df_get_phase_stats(world,out stats)==0;}
 bool ThermalReady()=>world!=IntPtr.Zero&&Native.df_feature_version()>=27;
 public int EnableThermal(){if(!ThermalReady())return -1;int rc=Native.df_enable_thermal(world);if(rc==0)Refresh();return rc;}
 public int AddHeat(int x,int y,int z){if(!ThermalReady())return -1;int rc=Native.df_add_heat(world,x,y,z);if(rc==0)Refresh();return rc;}
 public int RemoveHeat(int x,int y,int z){if(!ThermalReady())return -1;int rc=Native.df_remove_heat(world,x,y,z);if(rc==0)Refresh();return rc;}
 public int AddMagma(int x,int y,int z){if(!ThermalReady())return -1;int rc=Native.df_add_magma(world,x,y,z);if(rc==0)Refresh();return rc;}
 public int DrainMagma(int x,int y,int z){if(!ThermalReady())return -1;int rc=Native.df_drain_magma(world,x,y,z);if(rc==0)Refresh();return rc;}
 public bool TryGetThermalStats(out Native.ThermalStats stats){stats=default;return ThermalReady()&&Native.df_get_thermal_stats(world,out stats)==0;}
 public bool TryGetThermalTile(int x,int y,int z,out Native.ThermalTile tile){tile=default;return ThermalReady()&&Native.df_get_thermal_tile(world,x,y,z,out tile)==0;}
 public bool TryCopyThermalLayer(int z,Native.ThermalTile[] tiles){return ThermalReady()&&tiles!=null&&tiles.Length>=width*height&&Native.df_copy_thermal_layer(world,z,tiles,tiles.Length)==width*height;}
 public int EnableUnrestrictedHydrology()=>world==IntPtr.Zero||Native.df_feature_version()<26?-1:Native.df_enable_unrestricted_hydrology(world);
 public bool TryGetFloodStats(out Native.FloodStats stats){stats=default;return world!=IntPtr.Zero&&Native.df_feature_version()>=26&&Native.df_get_flood_stats(world,out stats)==0;}
 public int EnablePopulatedHydrology()=>world==IntPtr.Zero||Native.df_feature_version()<24?-1:Native.df_enable_populated_hydrology(world);
 public int SetHydraulicBoundary(int kind,int x,int y,int z)=>world==IntPtr.Zero||Native.df_feature_version()<(kind>=3?25:24)?-1:Native.df_set_hydraulic_boundary(world,kind,x,y,z);
 public int SeedGeologicalReservoirs()=>world==IntPtr.Zero||Native.df_feature_version()<25?-1:Native.df_seed_geological_reservoirs(world);
 public int GetHydraulicBoundary(int x,int y,int z)=>world==IntPtr.Zero||Native.df_feature_version()<25?-1:Native.df_get_hydraulic_boundary(world,x,y,z);
 public int EnableHydrology()=>world==IntPtr.Zero||Native.df_feature_version()<23?-1:Native.df_enable_hydrology(world);
 public int AddWater(int x,int y,int z){if(world==IntPtr.Zero||Native.df_feature_version()<23)return -1;int r=Native.df_add_water(world,x,y,z);if(r==0)Refresh();return r;}
 public int DrainWater(int x,int y,int z){if(world==IntPtr.Zero||Native.df_feature_version()<23)return -1;int r=Native.df_drain_water(world,x,y,z);if(r==0)Refresh();return r;}
 public int FluidExcavate(int x,int y,int z){if(world==IntPtr.Zero||Native.df_feature_version()<23)return -1;int r=Native.df_fluid_excavate(world,x,y,z);if(r==0)Refresh();return r;}
 public bool TryGetFluidStats(out Native.FluidStats stats){stats=default;return world!=IntPtr.Zero&&Native.df_feature_version()>=23&&Native.df_get_fluid_stats(world,out stats)==0;}
 public void SetPaused(bool value){paused=value;}
 public void SetLayer(int z){if(world==IntPtr.Zero||z<0||z>=levels)return;ViewLevel=z;Refresh();}
 public int Mine(int x,int y,int z)=>world==IntPtr.Zero?-1:Native.df_designate_mine(world,x,y,z);
 public int PlaceWall(int x,int y,int z){if(world==IntPtr.Zero||Native.df_feature_version()<8)return -1;int result=Native.df_place_wall(world,x,y,z);if(result==0)Refresh();return result;}
 public int RemoveStairs(int x,int y,int z){if(world==IntPtr.Zero||Native.df_feature_version()<8)return -1;int result=Native.df_remove_stairs(world,x,y,z);if(result==0)Refresh();return result;}
 public int DesignateStockpile(int x,int y,int z){if(world==IntPtr.Zero||Native.df_feature_version()<13)return -1;int rc=Native.df_designate_stockpile(world,x,y,z);if(rc==0)Refresh();return rc;}
 public Native.Item[] CopyItems(){if(world==IntPtr.Zero||Native.df_feature_version()<13)return Array.Empty<Native.Item>();int n=Native.df_copy_items(world,null,0);if(n<0)throw new Exception("Item count failed");var result=new Native.Item[n];if(Native.df_copy_items(world,result,n)!=n)throw new Exception("Item copy failed");return result;}
 public Native.Stockpile[] CopyStockpiles(){if(world==IntPtr.Zero||Native.df_feature_version()<13)return Array.Empty<Native.Stockpile>();int n=Native.df_copy_stockpiles(world,null,0);if(n<0)throw new Exception("Stockpile count failed");var result=new Native.Stockpile[n];if(Native.df_copy_stockpiles(world,result,n)!=n)throw new Exception("Stockpile copy failed");return result;}
 bool ConstructionReady()=>world!=IntPtr.Zero&&Native.df_feature_version()>=14;
 public int DesignateWall(int x,int y,int z){if(!ConstructionReady())return -1;int rc=Native.df_designate_wall(world,x,y,z);if(rc==0)Refresh();return rc;}
 public int CancelConstruction(int x,int y,int z){if(!ConstructionReady())return -1;int rc=Native.df_cancel_wall(world,x,y,z);if(rc==0)Refresh();return rc;}
 public int DesignateStonework(int x,int y,int z){if(!ConstructionReady())return -1;int rc=Native.df_designate_stonework(world,x,y,z);if(rc==0)Refresh();return rc;}
 public int QueueStoneBlock(int x,int y,int z){if(!ConstructionReady())return -1;int rc=Native.df_queue_stone_block(world,x,y,z);if(rc==0)Refresh();return rc;}
 public int QueueMasonryKit(int x,int y,int z){if(!ConstructionReady()||Native.df_feature_version()<15)return -1;int rc=Native.df_queue_masonry_kit(world,x,y,z);if(rc==0)Refresh();return rc;}
 bool FarmingReady()=>world!=IntPtr.Zero&&Native.df_feature_version()>=17;
 public int DesignateFarm(int x,int y,int z){if(!FarmingReady())return -1;int rc=Native.df_designate_farm(world,x,y,z);if(rc==0)Refresh();return rc;}
 // Scenario/editor provisioning only. Normal planting consumes physical seeds.
 public int EnableLongHorizon(){if(world==IntPtr.Zero||Native.df_feature_version()<21)return -1;int rc=Native.df_enable_long_horizon(world);if(rc==0)Refresh();return rc;}
 public bool TryGetEconomyStats(out Native.EconomyStats stats){stats=default(Native.EconomyStats);return world!=IntPtr.Zero&&Native.df_feature_version()>=21&&Native.df_get_economy_stats(world,out stats)==0;}
 public bool TryGetNutritionStats(out Native.NutritionStats stats){stats=default(Native.NutritionStats);return world!=IntPtr.Zero&&Native.df_feature_version()>=19&&Native.df_get_nutrition_stats(world,out stats)==0;}
 public int SupplyProvision(int type,int x,int y,int z){if(world==IntPtr.Zero||Native.df_feature_version()<19)return -1;int rc=Native.df_supply_provision(world,type,x,y,z);if(rc==0)Refresh();return rc;}
 public int SetAutoProduction(int kind,int x,int y,int z){if(world==IntPtr.Zero||Native.df_feature_version()<19)return -1;int rc=Native.df_set_auto_production(world,kind,x,y,z);if(rc==0)Refresh();return rc;}
 public int EnablePhysicalNutrition(){if(world==IntPtr.Zero||Native.df_feature_version()<18)return -1;int rc=Native.df_enable_physical_nutrition(world);if(rc==0)Refresh();return rc;}
 public bool PhysicalNutritionEnabled(){return world!=IntPtr.Zero&&Native.df_feature_version()>=18&&Native.df_physical_nutrition(world)==1;}
 public int SupplyStructuralItem(int type,int x,int y,int z){if(world==IntPtr.Zero||Native.df_feature_version()<52)return -1;int rc=Native.df_supply_structural_item(world,type,x,y,z);if(rc==0)Refresh();return rc;}
 public int EnableStructuralNutrition(){if(world==IntPtr.Zero||Native.df_feature_version()<56)return -1;int rc=Native.df_enable_structural_nutrition(world);if(rc==0)Refresh();return rc;}
 public int DesignateStructuralWorkshop(int recipe,int x,int y,int z){if(world==IntPtr.Zero||Native.df_feature_version()<(recipe==7?66u:recipe==6?63u:recipe==5?62u:recipe==4?61u:recipe==3?60u:59u))return -1;int rc=Native.df_designate_structural_workshop(world,recipe,x,y,z);if(rc==0)Refresh();return rc;}
 public int EnableResilientLogistics(){if(world==IntPtr.Zero||Native.df_feature_version()<70)return -1;int rc=Native.df_enable_resilient_logistics(world);if(rc==0)Refresh();return rc;}
 // Nominal kit-equivalents represented by completed/destroyed column records, not recoverable inventory.
 public int GetColumnKitAccounting(out uint completed,out uint destroyed){completed=destroyed=0;return world==IntPtr.Zero||Native.df_feature_version()<86?-1:Native.df_get_column_kit_accounting(world,out completed,out destroyed);}
 public int EnableSupportGraph(){if(world==IntPtr.Zero||Native.df_feature_version()<84)return -1;int rc=Native.df_enable_support_graph(world);if(rc==0)Refresh();return rc;}
 public int EnableStructuralDebris(){if(world==IntPtr.Zero||Native.df_feature_version()<87)return -1;int rc=Native.df_enable_structural_debris(world);if(rc==0)Refresh();return rc;}
 public int EnableDebrisImpact(){if(world==IntPtr.Zero||Native.df_feature_version()<92)return -1;int rc=Native.df_enable_debris_impact(world);if(rc==0)Refresh();return rc;}
 public int EnableFairConstructionScheduling(){if(world==IntPtr.Zero||Native.df_feature_version()<98)return -1;int rc=Native.df_enable_fair_construction_scheduling(world);if(rc==0)Refresh();return rc;}
 public int EnableComponentMaterialScheduling(){if(world==IntPtr.Zero||Native.df_feature_version()<99)return -1;int rc=Native.df_enable_component_material_scheduling(world);if(rc==0)Refresh();return rc;}
 public int EnableIndexedMaterialScheduling(){if(world==IntPtr.Zero||Native.df_feature_version()<100)return -1;int rc=Native.df_enable_indexed_material_scheduling(world);if(rc==0)Refresh();return rc;}
 public int EnableScalableWorkshopScheduling(){if(world==IntPtr.Zero||Native.df_feature_version()<101)return -1;int rc=Native.df_enable_scalable_workshop_scheduling(world);if(rc==0)Refresh();return rc;}
 public int EnableComponentReadinessScheduling(){if(world==IntPtr.Zero||Native.df_feature_version()<103)return -1;int rc=Native.df_enable_component_readiness_scheduling(world);if(rc==0)Refresh();return rc;}
 public int EnableStaircaseSupport(){if(world==IntPtr.Zero||Native.df_feature_version()<95)return -1;int rc=Native.df_enable_staircase_support(world);if(rc==0)Refresh();return rc;}
 public int EnableBuiltKitProvenance(){if(world==IntPtr.Zero||Native.df_feature_version()<94)return -1;int rc=Native.df_enable_built_kit_provenance(world);if(rc==0)Refresh();return rc;}
 public int EnableHydraulicDebrisBurial(){if(world==IntPtr.Zero||Native.df_feature_version()<109)return -1;int rc=Native.df_enable_hydraulic_debris_burial(world);if(rc==0)Refresh();return rc;}
 public int EnableGeneralAccess(){if(world==IntPtr.Zero||Native.df_feature_version()<117)return -1;int rc=Native.df_enable_general_access(world);if(rc==0)Refresh();return rc;}
 public int EnableCostAwareAccess(){if(world==IntPtr.Zero||Native.df_feature_version()<118)return -1;int rc=Native.df_enable_cost_aware_access(world);if(rc==0)Refresh();return rc;}
 public int EnablePersistentAccess(){if(world==IntPtr.Zero||Native.df_feature_version()<119)return -1;int rc=Native.df_enable_persistent_access(world);if(rc==0)Refresh();return rc;}
 public int EnableFairAccess(){if(world==IntPtr.Zero||Native.df_feature_version()<122)return -1;int rc=Native.df_enable_fair_access(world);if(rc==0)Refresh();return rc;}
 public int EnableManagedAccess(){if(world==IntPtr.Zero||Native.df_feature_version()<127)return -1;int rc=Native.df_enable_managed_access(world);if(rc==0)Refresh();return rc;}
 public int EnableCooledAccess(){if(world==IntPtr.Zero||Native.df_feature_version()<128)return -1;int rc=Native.df_enable_cooled_access(world);if(rc==0)Refresh();return rc;}
 public int EnableAdaptiveAccess(){if(world==IntPtr.Zero||Native.df_feature_version()<129)return -1;int rc=Native.df_enable_adaptive_access(world);if(rc==0)Refresh();return rc;}
 public int EnableReactiveAccess(){if(world==IntPtr.Zero||Native.df_feature_version()<130)return -1;int rc=Native.df_enable_reactive_access(world);if(rc==0)Refresh();return rc;}
 public int EnablePreciseAccess(){if(world==IntPtr.Zero||Native.df_feature_version()<131)return -1;int rc=Native.df_enable_precise_access(world);if(rc==0)Refresh();return rc;}
 public int EnableVerticalAccess(){if(world==IntPtr.Zero||Native.df_feature_version()<132)return -1;int rc=Native.df_enable_vertical_access(world);if(rc==0)Refresh();return rc;}
 public int EnableMixedLevelAccess(){if(world==IntPtr.Zero||Native.df_feature_version()<134)return -1;int rc=Native.df_enable_mixed_level_access(world);if(rc==0)Refresh();return rc;}
 public int EnableStairReconstruction(){if(world==IntPtr.Zero||Native.df_feature_version()<138)return -1;int rc=Native.df_enable_stair_reconstruction(world);if(rc==0)Refresh();return rc;}
 public int GetConstructionProvenance(int x,int y,int z,out int recipe,out int uid){recipe=uid=0;if(world==IntPtr.Zero||Native.df_feature_version()<141)return -1;return Native.df_get_construction_provenance(world,x,y,z,out recipe,out uid);}
 public int DeconstructStructuralConstruction(int x,int y,int z){if(world==IntPtr.Zero||Native.df_feature_version()<142)return -1;int rc=Native.df_deconstruct_structural_construction(world,x,y,z);if(rc==0)Refresh();return rc;}
 public int EnableStructuralHistoryCauses(){if(world==IntPtr.Zero||Native.df_feature_version()<149)return -1;int rc=Native.df_enable_structural_history_causes(world);if(rc==0)Refresh();return rc;}
 public int PreviewStructuralReservationLosses(int x,int y,int z,out Native.DeconstructionImpact impact,out Native.DeconstructionReservationLoss[] records){impact=default;records=Array.Empty<Native.DeconstructionReservationLoss>();if(world==IntPtr.Zero||Native.df_feature_version()<150)return -1;int n=Native.df_preview_structural_reservation_losses(world,x,y,z,out impact,null,0);if(n<=0)return n;var buffer=new Native.DeconstructionReservationLoss[n];int rc=Native.df_preview_structural_reservation_losses(world,x,y,z,out impact,buffer,n);if(rc>=0){Array.Resize(ref buffer,rc);records=buffer;}return rc;}
 public int OperationalGuardedDeconstruction(int x,int y,int z){if(world==IntPtr.Zero||Native.df_feature_version()<150)return -1;int rc=Native.df_operational_guarded_deconstruction(world,x,y,z);if(rc==0)Refresh();return rc;}
 public int PreviewStructuralDeconstructionDetails(int x,int y,int z,out Native.DeconstructionImpact impact,out Native.DeconstructionDetail[] records){impact=default;records=Array.Empty<Native.DeconstructionDetail>();if(world==IntPtr.Zero||Native.df_feature_version()<149)return -1;int n=Native.df_preview_structural_deconstruction_details(world,x,y,z,out impact,null,0);if(n<=0)return n;var buffer=new Native.DeconstructionDetail[n];int rc=Native.df_preview_structural_deconstruction_details(world,x,y,z,out impact,buffer,n);if(rc>=0){Array.Resize(ref buffer,rc);records=buffer;}return rc;}
 public int PreviewStructuralDeconstruction(int x,int y,int z,out Native.DeconstructionImpact impact){impact=default;return world==IntPtr.Zero||Native.df_feature_version()<143?-1:Native.df_preview_structural_deconstruction(world,x,y,z,out impact);}
 public int GuardedStructuralDeconstruction(int x,int y,int z){if(world==IntPtr.Zero||Native.df_feature_version()<143)return -1;int rc=Native.df_guarded_structural_deconstruction(world,x,y,z);if(rc==0)Refresh();return rc;}
 public int EnableResilientDemolition(){if(world==IntPtr.Zero||Native.df_feature_version()<146)return -1;int rc=Native.df_enable_resilient_demolition(world);if(rc==0)Refresh();return rc;}
 public int EnableDemolitionEvacuation(){if(world==IntPtr.Zero||Native.df_feature_version()<147)return -1;int rc=Native.df_enable_demolition_evacuation(world);if(rc==0)Refresh();return rc;}
 public int EnableOperationalDemolition(){if(world==IntPtr.Zero||Native.df_feature_version()<151)return -1;int rc=Native.df_enable_operational_demolition(world);if(rc==0)Refresh();return rc;}
 public int EnableProductionDemolition(){if(world==IntPtr.Zero||Native.df_feature_version()<152)return -1;int rc=Native.df_enable_production_demolition(world);if(rc==0)Refresh();return rc;}
 public int EnableFatalRecovery(){if(world==IntPtr.Zero||Native.df_feature_version()<154)return -1;int rc=Native.df_enable_fatal_recovery(world);if(rc==0)Refresh();return rc;}
 public int EnableStructuralPhases(){if(world==IntPtr.Zero||Native.df_feature_version()<159)return -1;int rc=Native.df_enable_structural_phases(world);if(rc==0)Refresh();return rc;}
 public int EnableStructuralMagma(){if(world==IntPtr.Zero||Native.df_feature_version()<160)return -1;int rc=Native.df_enable_structural_magma(world);if(rc==0)Refresh();return rc;}
 public int EnableBasaltRecovery(){if(world==IntPtr.Zero||Native.df_feature_version()<163)return -1;int rc=Native.df_enable_basalt_recovery(world);if(rc==0)Refresh();return rc;}
 public int EnableBasaltLogistics(){if(world==IntPtr.Zero||Native.df_feature_version()<165)return -1;int rc=Native.df_enable_basalt_logistics(world);if(rc==0)Refresh();return rc;}
 public int EnableManagedSalvageProjects(){if(world==IntPtr.Zero||Native.df_feature_version()<179)return -1;int rc=Native.df_enable_managed_salvage_projects(world);if(rc==0)Refresh();return rc;}
 public int EnableResilientSalvageProjects(){if(world==IntPtr.Zero||Native.df_feature_version()<180)return -1;int rc=Native.df_enable_resilient_salvage_projects(world);if(rc==0)Refresh();return rc;}
 public int EnableTransactionalSupportSalvage(){if(world==IntPtr.Zero||Native.df_feature_version()<181)return -1;int rc=Native.df_enable_transactional_support_salvage(world);if(rc==0)Refresh();return rc;}
 public int EnableCascadingBridgeRecovery(){if(world==IntPtr.Zero||Native.df_feature_version()<182)return -1;int rc=Native.df_enable_cascading_bridge_recovery(world);if(rc==0)Refresh();return rc;}
 public int EnableClearanceAwareRecovery(){if(world==IntPtr.Zero||Native.df_feature_version()<183)return -1;int rc=Native.df_enable_clearance_aware_recovery(world);if(rc==0)Refresh();return rc;}
 public int EnableAccessReassignment(){if(world==IntPtr.Zero||Native.df_feature_version()<184)return -1;int rc=Native.df_enable_access_reassignment(world);if(rc==0)Refresh();return rc;}
 public int EnableSurvivableBridgeRecovery(){if(world==IntPtr.Zero||Native.df_feature_version()<189)return -1;int rc=Native.df_enable_survivable_bridge_recovery(world);if(rc==0)Refresh();return rc;}
 public int EnableComponentBridgeRecovery(){if(world==IntPtr.Zero||Native.df_feature_version()<190)return -1;int rc=Native.df_enable_component_bridge_recovery(world);if(rc==0)Refresh();return rc;}
 public int EnableCrossClaimRecovery(){if(world==IntPtr.Zero||Native.df_feature_version()<191)return -1;int rc=Native.df_enable_cross_claim_recovery(world);if(rc==0)Refresh();return rc;}
 public int EnableBottomUpRecovery(){if(world==IntPtr.Zero||Native.df_feature_version()<192)return -1;int rc=Native.df_enable_bottom_up_recovery(world);if(rc==0)Refresh();return rc;}
 public int EnableSaturatedStairRecovery(){if(world==IntPtr.Zero||Native.df_feature_version()<194)return -1;int rc=Native.df_enable_saturated_stair_recovery(world);if(rc==0)Refresh();return rc;}
 public int EnableDependencyDeckRecovery(){if(world==IntPtr.Zero||Native.df_feature_version()<195)return -1;int rc=Native.df_enable_dependency_deck_recovery(world);if(rc==0)Refresh();return rc;}
 public int EnableHardenedDeckRecovery(){if(world==IntPtr.Zero||Native.df_feature_version()<196)return -1;int rc=Native.df_enable_hardened_deck_recovery(world);if(rc==0)Refresh();return rc;}
 public int EnableNaturalStairRecovery(){if(world==IntPtr.Zero||Native.df_feature_version()<198)return -1;int rc=Native.df_enable_natural_stair_recovery(world);if(rc==0)Refresh();return rc;}
 public int EnableCorridorTerrainRecovery(){if(world==IntPtr.Zero||Native.df_feature_version()<199)return -1;int rc=Native.df_enable_corridor_terrain_recovery(world);if(rc==0)Refresh();return rc;}
 public int EnableTurningTerrainRecovery(){if(world==IntPtr.Zero||Native.df_feature_version()<200)return -1;int rc=Native.df_enable_turning_terrain_recovery(world);if(rc==0)Refresh();return rc;}
 public int EnableExclusiveTerrainRecovery(){if(world==IntPtr.Zero||Native.df_feature_version()<201)return -1;int rc=Native.df_enable_exclusive_terrain_recovery(world);if(rc==0)Refresh();return rc;}
 public int EnableStagedTerrainRecovery(){if(world==IntPtr.Zero||Native.df_feature_version()<202)return -1;int rc=Native.df_enable_staged_terrain_recovery(world);if(rc==0)Refresh();return rc;}
 public int EnableTransitTerrainRecovery(){if(world==IntPtr.Zero||Native.df_feature_version()<204)return -1;int rc=Native.df_enable_transit_terrain_recovery(world);if(rc==0)Refresh();return rc;}
 public int EnableFrontierTerrainRecovery(){if(world==IntPtr.Zero||Native.df_feature_version()<205)return -1;int rc=Native.df_enable_frontier_terrain_recovery(world);if(rc==0)Refresh();return rc;}
 public int EnableGeneralizedFrontierRecovery(){if(world==IntPtr.Zero||Native.df_feature_version()<206)return -1;int rc=Native.df_enable_generalized_frontier_recovery(world);if(rc==0)Refresh();return rc;}
 public int EnableGeologicalDegradation(){if(world==IntPtr.Zero||Native.df_feature_version()<207)return -1;int rc=Native.df_enable_geological_degradation(world);if(rc==0)Refresh();return rc;}
 public int EnableCapacityAwareTerrainRecovery(){if(world==IntPtr.Zero||Native.df_feature_version()<209)return -1;int rc=Native.df_enable_capacity_aware_terrain_recovery(world);if(rc==0)Refresh();return rc;}
 public int EnableMultistageDownwardRecovery(){if(world==IntPtr.Zero||Native.df_feature_version()<210)return -1;int rc=Native.df_enable_multistage_downward_recovery(world);if(rc==0)Refresh();return rc;}
 public int EnableSaturatedHorizontalRecovery(){if(world==IntPtr.Zero||Native.df_feature_version()<211)return -1;int rc=Native.df_enable_saturated_horizontal_recovery(world);if(rc==0)Refresh();return rc;}
 public int EnableMixedDirectionRecovery(){if(world==IntPtr.Zero||Native.df_feature_version()<212)return -1;int rc=Native.df_enable_mixed_direction_recovery(world);if(rc==0)Refresh();return rc;}
 public int EnableConcurrentTerrainRecovery(){if(world==IntPtr.Zero||Native.df_feature_version()<217)return -1;int rc=Native.df_enable_concurrent_terrain_recovery(world);if(rc==0)Refresh();return rc;}
 public int EnableConcurrentTopologyRecovery(){if(world==IntPtr.Zero||Native.df_feature_version()<218)return -1;int rc=Native.df_enable_concurrent_topology_recovery(world);if(rc==0)Refresh();return rc;}
 public int EnableCrossLevelRecovery(){if(world==IntPtr.Zero||Native.df_feature_version()<220)return -1;int rc=Native.df_enable_cross_level_recovery(world);if(rc==0)Refresh();return rc;}
 public int EnableRecoveryLiveness(){if(world==IntPtr.Zero||Native.df_feature_version()<221)return -1;int rc=Native.df_enable_recovery_liveness(world);if(rc==0)Refresh();return rc;}
 public int EnableConcurrentDisasterRecovery(){if(world==IntPtr.Zero||Native.df_feature_version()<219)return -1;int rc=Native.df_enable_concurrent_disaster_recovery(world);if(rc==0)Refresh();return rc;}
 public int EnableGlobalStairReservations(){if(world==IntPtr.Zero||Native.df_feature_version()<216)return -1;int rc=Native.df_enable_global_stair_reservations(world);if(rc==0)Refresh();return rc;}
 public int SetNaturalStairReservation(int owner,int pairs){if(world==IntPtr.Zero||Native.df_feature_version()<216)return -1;int rc=Native.df_set_natural_stair_reservation(world,owner,pairs);if(rc==0)Refresh();return rc;}
 public int GetNaturalStairAvailable(){return world==IntPtr.Zero||Native.df_feature_version()<216?-1:Native.df_get_natural_stair_available(world);}
 public int EnableFairGoalRecovery(){if(world==IntPtr.Zero||Native.df_feature_version()<215)return -1;int rc=Native.df_enable_fair_goal_recovery(world);if(rc==0)Refresh();return rc;}
 public int EnableDeepDescentRecovery(){if(world==IntPtr.Zero||Native.df_feature_version()<214)return -1;int rc=Native.df_enable_deep_descent_recovery(world);if(rc==0)Refresh();return rc;}
 public int EnablePinnedGoalRecovery(){if(world==IntPtr.Zero||Native.df_feature_version()<213)return -1;int rc=Native.df_enable_pinned_goal_recovery(world);if(rc==0)Refresh();return rc;}
 public int EnableDownwardTerrainRecovery(){if(world==IntPtr.Zero||Native.df_feature_version()<208)return -1;int rc=Native.df_enable_downward_terrain_recovery(world);if(rc==0)Refresh();return rc;}
 public int EnableDynamicTerrainRecovery(){if(world==IntPtr.Zero||Native.df_feature_version()<203)return -1;int rc=Native.df_enable_dynamic_terrain_recovery(world);if(rc==0)Refresh();return rc;}
 public int CancelTerrainAccessProject(){if(world==IntPtr.Zero||Native.df_feature_version()<201)return -1;int rc=Native.df_cancel_terrain_access_project(world);if(rc==0)Refresh();return rc;}
 public int EnableTerrainAccessRecovery(){if(world==IntPtr.Zero||Native.df_feature_version()<197)return -1;int rc=Native.df_enable_terrain_access_recovery(world);if(rc==0)Refresh();return rc;}
 public int EnableGravityMaterialDelivery(){if(world==IntPtr.Zero||Native.df_feature_version()<193)return -1;int rc=Native.df_enable_gravity_material_delivery(world);if(rc==0)Refresh();return rc;}
 public int EnableFairClearanceRecovery(){if(world==IntPtr.Zero||Native.df_feature_version()<188)return -1;int rc=Native.df_enable_fair_clearance_recovery(world);if(rc==0)Refresh();return rc;}
 public int EnableExhaustionRecovery(){if(world==IntPtr.Zero||Native.df_feature_version()<187)return -1;int rc=Native.df_enable_exhaustion_recovery(world);if(rc==0)Refresh();return rc;}
 public int EnableProjectClearance(){if(world==IntPtr.Zero||Native.df_feature_version()<186)return -1;int rc=Native.df_enable_project_clearance(world);if(rc==0)Refresh();return rc;}
 public int EnableClearanceLifecycle(){if(world==IntPtr.Zero||Native.df_feature_version()<185)return -1;int rc=Native.df_enable_clearance_lifecycle(world);if(rc==0)Refresh();return rc;}
 public int EnableAutomaticSalvageAccess(){if(world==IntPtr.Zero||Native.df_feature_version()<178)return -1;int rc=Native.df_enable_automatic_salvage_access(world);if(rc==0)Refresh();return rc;}
 public int EnableAutomaticBridgeSpans(){if(world==IntPtr.Zero||Native.df_feature_version()<175)return -1;int rc=Native.df_enable_automatic_bridge_spans(world);if(rc==0)Refresh();return rc;}
 public int SetBridgeSpanIntent(int x,int y,int z,int state){if(world==IntPtr.Zero||Native.df_feature_version()<176)return -1;int rc=Native.df_set_bridge_span_intent(world,x,y,z,state);if(rc==0)Refresh();return rc;}
 public int SalvageBridgeSegment(int x,int y,int z){if(world==IntPtr.Zero||Native.df_feature_version()<177)return -1;int rc=Native.df_salvage_bridge_segment(world,x,y,z);if(rc==0)Refresh();return rc;}
 public int GetStructuralOverload(out int tile,out int uid,out ulong excess){tile=-1;uid=0;excess=0;return world==IntPtr.Zero||Native.df_feature_version()<222?-1:Native.df_get_structural_overload(world,out tile,out uid,out excess);}
 public int ApplyStructuralOverload(int expectedTile,int expectedUid){if(world==IntPtr.Zero||Native.df_feature_version()<222)return -1;int rc=Native.df_apply_structural_overload(world,expectedTile,expectedUid);if(rc==0)Refresh();return rc;}
 public int GetAutomaticOverload(){return world==IntPtr.Zero||Native.df_feature_version()<223?-1:Native.df_get_automatic_overload(world);}
 public int SetAutomaticOverload(int enabled){if(world==IntPtr.Zero||Native.df_feature_version()<223)return -1;int rc=Native.df_set_automatic_overload(world,enabled);if(rc==0)Refresh();return rc;}
 public int GetBridgeSpanIntent(int x,int y,int z,out int state){state=0;return world==IntPtr.Zero||Native.df_feature_version()<176?-1:Native.df_get_bridge_span_intent(world,x,y,z,out state);}
 public int DesignateBridgeSpan(int x1,int y1,int x2,int y2,int z){if(world==IntPtr.Zero||Native.df_feature_version()<174)return -1;int rc=Native.df_designate_bridge_span(world,x1,y1,x2,y2,z);if(rc==0)Refresh();return rc;}
 public int EnableResumableThermalEgress(){if(world==IntPtr.Zero||Native.df_feature_version()<173)return -1;int rc=Native.df_enable_resumable_thermal_egress(world);if(rc==0)Refresh();return rc;}
 public int EnableSharedThermalEgress(){if(world==IntPtr.Zero||Native.df_feature_version()<172)return -1;int rc=Native.df_enable_shared_thermal_egress(world);if(rc==0)Refresh();return rc;}
 public int EnableFairThermalEgress(){if(world==IntPtr.Zero||Native.df_feature_version()<170)return -1;int rc=Native.df_enable_fair_thermal_egress(world);if(rc==0)Refresh();return rc;}
 public int EnableBasaltProvenance(){if(world==IntPtr.Zero||Native.df_feature_version()<166)return -1;int rc=Native.df_enable_basalt_provenance(world);if(rc==0)Refresh();return rc;}
 public int CopyBasaltTransfers(uint[] records,out ulong total){total=0;return world==IntPtr.Zero||Native.df_feature_version()<166?-1:Native.df_copy_basalt_transfers(world,records,records==null?0:records.Length,out total);}
 public int HarvestPartialBasalt(int x,int y,int z){if(world==IntPtr.Zero||Native.df_feature_version()<163)return -1;int rc=Native.df_harvest_partial_basalt(world,x,y,z);if(rc==0)Refresh();return rc;}
 public int GetBasaltUnits(int uid,out uint units){units=0;return world==IntPtr.Zero||Native.df_feature_version()<163?-1:Native.df_get_basalt_units(world,uid,out units);}
 public int GetBasaltRecoveryStats(out ulong harvested,out ulong active){harvested=active=0;return world==IntPtr.Zero||Native.df_feature_version()<163?-1:Native.df_get_basalt_recovery_stats(world,out harvested,out active);}
 public int EnableItemEnthalpy(){if(world==IntPtr.Zero||Native.df_feature_version()<162)return -1;int rc=Native.df_enable_item_enthalpy(world);if(rc==0)Refresh();return rc;}
 public int GetItemEnthalpy(int uid,out uint enthalpy){enthalpy=0;return world==IntPtr.Zero||Native.df_feature_version()<162?-1:Native.df_get_item_enthalpy(world,uid,out enthalpy);}
 public int GetItemEnergyStats(out ulong energy,out ulong added,out ulong removed){energy=added=removed=0;return world==IntPtr.Zero||Native.df_feature_version()<162?-1:Native.df_get_item_energy_stats(world,out energy,out added,out removed);}
 public int EnableStructuralStrength(){if(world==IntPtr.Zero||Native.df_feature_version()<161)return -1;int rc=Native.df_enable_structural_strength(world);if(rc==0)Refresh();return rc;}
 public int GetStructuralStrengthStats(out ulong failures,out ulong buriedHeatLost,out ulong weakenedKits){failures=buriedHeatLost=weakenedKits=0;return world==IntPtr.Zero||Native.df_feature_version()<161?-1:Native.df_get_structural_strength_stats(world,out failures,out buriedHeatLost,out weakenedKits);}
 public int EnableStructuralThermal(){if(world==IntPtr.Zero||Native.df_feature_version()<158)return -1;int rc=Native.df_enable_structural_thermal(world);if(rc==0)Refresh();return rc;}
 public int EnableSchedulingClosure(){if(world==IntPtr.Zero||Native.df_feature_version()<157)return -1;int rc=Native.df_enable_scheduling_closure(world);if(rc==0)Refresh();return rc;}
 public int EnableImpactRecovery(){if(world==IntPtr.Zero||Native.df_feature_version()<156)return -1;int rc=Native.df_enable_impact_recovery(world);if(rc==0)Refresh();return rc;}
 public int EnableHazardEvacuation(){if(world==IntPtr.Zero||Native.df_feature_version()<155)return -1;int rc=Native.df_enable_hazard_evacuation(world);if(rc==0)Refresh();return rc;}
 public int CopyEvacuationRoute(uint worker,out Native.Point[] points){points=new Native.Point[0];if(world==IntPtr.Zero||Native.df_feature_version()<155)return -1;int n=Native.df_copy_evacuation_route(world,worker,null,0);if(n<=0)return n;var result=new Native.Point[n];int rc=Native.df_copy_evacuation_route(world,worker,result,n);if(rc>=0)points=result;return rc;}
 public int EnableEgressDemolition(){if(world==IntPtr.Zero||Native.df_feature_version()<153)return -1;int rc=Native.df_enable_egress_demolition(world);if(rc==0)Refresh();return rc;}
 public int EnableRegionEvacuation(){if(world==IntPtr.Zero||Native.df_feature_version()<148)return -1;int rc=Native.df_enable_region_evacuation(world);if(rc==0)Refresh();return rc;}
 public int PageStructuralSiteHistory(int x,int y,int z,uint cursor,int capacity,out Native.StructuralHistoryEvent[] events,out uint next,out uint omitted){events=Array.Empty<Native.StructuralHistoryEvent>();next=cursor;omitted=0;if(world==IntPtr.Zero||Native.df_feature_version()<146||capacity<1||capacity>65536)return -1;var page=new Native.StructuralHistoryEvent[capacity];int n=Native.df_page_structural_site_history(world,x,y,z,cursor,page,capacity,out next,out omitted);if(n>=0){Array.Resize(ref page,n);events=page;}return n;}
 public int EnableScheduledDemolition(){if(world==IntPtr.Zero||Native.df_feature_version()<145)return -1;int rc=Native.df_enable_scheduled_demolition(world);if(rc==0)Refresh();return rc;}
 public int QueueStructuralDemolition(int x,int y,int z){if(world==IntPtr.Zero||Native.df_feature_version()<145)return -1;int rc=Native.df_queue_structural_demolition(world,x,y,z);if(rc==0)Refresh();return rc;}
 public int CancelStructuralDemolition(int x,int y,int z){if(world==IntPtr.Zero||Native.df_feature_version()<145)return -1;int rc=Native.df_cancel_structural_demolition(world,x,y,z);if(rc==0)Refresh();return rc;}
 public int CopyDemolitionJobs(out Native.DemolitionJob[] jobs){jobs=Array.Empty<Native.DemolitionJob>();if(world==IntPtr.Zero||Native.df_feature_version()<145)return -1;int n=Native.df_copy_demolition_jobs(world,null,0);if(n<=0)return n;jobs=new Native.DemolitionJob[n];return Native.df_copy_demolition_jobs(world,jobs,n);}
 public int CopyStructuralSiteHistory(int x,int y,int z,out Native.StructuralHistoryEvent[] events,out uint omitted){events=Array.Empty<Native.StructuralHistoryEvent>();omitted=0;if(world==IntPtr.Zero||Native.df_feature_version()<145)return -1;int n=Native.df_copy_structural_site_history(world,x,y,z,null,0,out omitted);if(n<=0)return n;events=new Native.StructuralHistoryEvent[n];return Native.df_copy_structural_site_history(world,x,y,z,events,n,out omitted);}
 public int EnableStructuralHistory(){if(world==IntPtr.Zero||Native.df_feature_version()<144)return -1;int rc=Native.df_enable_structural_history(world);if(rc==0)Refresh();return rc;}
 public int CopyStructuralHistory(out Native.StructuralHistoryEvent[] events,out uint omitted){events=Array.Empty<Native.StructuralHistoryEvent>();omitted=0;if(world==IntPtr.Zero||Native.df_feature_version()<144)return -1;int count=Native.df_copy_structural_history(world,null,0,out omitted);if(count<=0)return count;events=new Native.StructuralHistoryEvent[count];return Native.df_copy_structural_history(world,events,count,out omitted);}
 public int AbandonStructuralConstruction(int x,int y,int z){if(world==IntPtr.Zero||Native.df_feature_version()<141)return -1;int rc=Native.df_abandon_structural_construction(world,x,y,z);if(rc==0)Refresh();return rc;}
 public int EnableGeneralReconstruction(){if(world==IntPtr.Zero||Native.df_feature_version()<140)return -1;int rc=Native.df_enable_general_reconstruction(world);if(rc==0)Refresh();return rc;}
 public int EnableReconstructionPolicy(){if(world==IntPtr.Zero||Native.df_feature_version()<139)return -1;int rc=Native.df_enable_reconstruction_policy(world);if(rc==0)Refresh();return rc;}
 public int SetReconstructionEnabled(int x,int y,int z,bool enabled){if(world==IntPtr.Zero||Native.df_feature_version()<139)return -1;int rc=Native.df_set_reconstruction_enabled(world,x,y,z,enabled?1:0);if(rc==0)Refresh();return rc;}
 public bool TryGetReconstructionEnabled(int x,int y,int z,out bool enabled){enabled=false;if(world==IntPtr.Zero||Native.df_feature_version()<139)return false;int rc=Native.df_get_reconstruction_enabled(world,x,y,z,out int value);enabled=value!=0;return rc==0;}
 public int EnableIndexedPrefixAccess(){if(world==IntPtr.Zero||Native.df_feature_version()<137)return -1;int rc=Native.df_enable_indexed_prefix_access(world);if(rc==0)Refresh();return rc;}
 public int EnableCompletePrefixAccess(){if(world==IntPtr.Zero||Native.df_feature_version()<136)return -1;int rc=Native.df_enable_complete_prefix_access(world);if(rc==0)Refresh();return rc;}
 public int EnableExtendedApproach(){if(world==IntPtr.Zero||Native.df_feature_version()<135)return -1;int rc=Native.df_enable_extended_approach(world);if(rc==0)Refresh();return rc;}
 public int EnableStackedAccess(){if(world==IntPtr.Zero||Native.df_feature_version()<133)return -1;int rc=Native.df_enable_stacked_access(world);if(rc==0)Refresh();return rc;}
 public int EnableImmediateAccess(){if(world==IntPtr.Zero||Native.df_feature_version()<126)return -1;int rc=Native.df_enable_immediate_access(world);if(rc==0)Refresh();return rc;}
 public int EnableDurableAccess(){if(world==IntPtr.Zero||Native.df_feature_version()<123)return -1;int rc=Native.df_enable_durable_access(world);if(rc==0)Refresh();return rc;}
 public int EnableDynamicAccess(){if(world==IntPtr.Zero||Native.df_feature_version()<120)return -1;int rc=Native.df_enable_dynamic_access(world);if(rc==0)Refresh();return rc;}
 public int EnableCorridorAccess(){if(world==IntPtr.Zero||Native.df_feature_version()<116)return -1;int rc=Native.df_enable_corridor_access(world);if(rc==0)Refresh();return rc;}
 public int EnableEmergencyAccess(){if(world==IntPtr.Zero||Native.df_feature_version()<115)return -1;int rc=Native.df_enable_emergency_access(world);if(rc==0)Refresh();return rc;}
 public int EnableExtendedHydraulicDisplacement(){if(world==IntPtr.Zero||Native.df_feature_version()<110)return -1;int rc=Native.df_enable_extended_hydraulic_displacement(world);if(rc==0)Refresh();return rc;}
 public int EnableFloodedDebrisImpact(){if(world==IntPtr.Zero||Native.df_feature_version()<93)return -1;int rc=Native.df_enable_flooded_debris_impact(world);if(rc==0)Refresh();return rc;}
 public int EnableSurfaceDebris(){if(world==IntPtr.Zero||Native.df_feature_version()<89)return -1;int rc=Native.df_enable_surface_debris(world);if(rc==0)Refresh();return rc;}
 public int EnableFoundationSupport(){if(world==IntPtr.Zero||Native.df_feature_version()<83)return -1;int rc=Native.df_enable_foundation_support(world);if(rc==0)Refresh();return rc;}
 public int GetFoundationSupport(int x,int y,int z){return world==IntPtr.Zero||Native.df_feature_version()<83?-1:Native.df_get_foundation_support(world,x,y,z);}
 public int EnableSurfaceGravity(){if(world==IntPtr.Zero||Native.df_feature_version()<75)return -1;int rc=Native.df_enable_surface_gravity(world);if(rc==0)Refresh();return rc;}
 public int EnableSurfaceNavigation(){if(world==IntPtr.Zero||Native.df_feature_version()<74)return -1;int rc=Native.df_enable_surface_navigation(world);if(rc==0)Refresh();return rc;}
 public int GetSurface(int x,int y,int z,out int type,out int state){type=state=0;return world==IntPtr.Zero||Native.df_feature_version()<74?-1:Native.df_get_surface(world,x,y,z,out type,out state);}
 public int EnableLogisticsAudit(){if(world==IntPtr.Zero||Native.df_feature_version()<71)return -1;int rc=Native.df_enable_logistics_audit(world);if(rc==0)Refresh();return rc;}
 public int AuditLogistics(){return world==IntPtr.Zero||Native.df_feature_version()<71?-1:Native.df_audit_logistics(world);}
 public int EnableDynamicConstructionStaging(){if(world==IntPtr.Zero||Native.df_feature_version()<69)return -1;int rc=Native.df_enable_dynamic_construction_staging(world);if(rc==0)Refresh();return rc;}
 public int DesignateStructuralStair(int x,int y,int z,int kind,int direction=0){if(world==IntPtr.Zero||Native.df_feature_version()<72)return -1;int rc=Native.df_designate_structural_stair(world,x,y,z,direction,kind);if(rc==0)Refresh();return rc;}
 public int DesignateStructuralInfrastructure(int x,int y,int z,int kind,int direction=0){if(world==IntPtr.Zero||Native.df_feature_version()<73)return -1;int rc=Native.df_designate_structural_infrastructure(world,x,y,z,direction,kind);if(rc==0)Refresh();return rc;}
 public int GetStructuralInfrastructure(int x,int y,int z,out int kind){kind=0;if(world==IntPtr.Zero||Native.df_feature_version()<73)return -1;return Native.df_get_structural_infrastructure(world,x,y,z,out kind);}
 public int DesignateStructuralWall(int x,int y,int z,int direction=0){if(world==IntPtr.Zero||Native.df_feature_version()<67)return -1;int rc=Native.df_designate_structural_wall(world,x,y,z,direction);if(rc==0)Refresh();return rc;}
 public int EnableIndustrialReconciliation(){if(world==IntPtr.Zero||Native.df_feature_version()<65)return -1;int rc=Native.df_enable_industrial_reconciliation(world);if(rc==0)Refresh();return rc;}
 public int SetStructuralInventoryTarget(int type,int count){if(world==IntPtr.Zero||Native.df_feature_version()<64)return -1;int rc=Native.df_set_structural_inventory_target(world,type,count);if(rc==0)Refresh();return rc;}
 public int QueueStructuralRecipe(int x,int y,int z,int count){if(world==IntPtr.Zero||Native.df_feature_version()<59)return -1;int rc=Native.df_queue_structural_recipe(world,x,y,z,count);if(rc==0)Refresh();return rc;}
 public int DesignateStructuralKitchen(int x,int y,int z){if(world==IntPtr.Zero||Native.df_feature_version()<58)return -1;int rc=Native.df_designate_structural_kitchen(world,x,y,z);if(rc==0)Refresh();return rc;}
 public int QueueStructuralMeals(int count){if(world==IntPtr.Zero||Native.df_feature_version()<58)return -1;return Native.df_queue_structural_meals(world,count);}
 public int EnableStructuralNutritionReservations(){if(world==IntPtr.Zero||Native.df_feature_version()<57)return -1;int rc=Native.df_enable_structural_nutrition_reservations(world);if(rc==0)Refresh();return rc;}
 public int EnableDestructibleStockpiles(){if(world==IntPtr.Zero||Native.df_feature_version()<55)return -1;int rc=Native.df_enable_destructible_stockpiles(world);if(rc==0)Refresh();return rc;}
 public int EnableStructuralHauling(){if(world==IntPtr.Zero||Native.df_feature_version()<54)return -1;int rc=Native.df_enable_structural_hauling(world);if(rc==0)Refresh();return rc;}
 public int DesignateStructuralStockpile(int x,int y,int z){if(world==IntPtr.Zero||Native.df_feature_version()<53)return -1;int rc=Native.df_designate_structural_stockpile(world,x,y,z);if(rc==0)Refresh();return rc;}
 public int RemoveStructuralStockpile(int x,int y,int z){if(world==IntPtr.Zero||Native.df_feature_version()<53)return -1;int rc=Native.df_remove_structural_stockpile(world,x,y,z);if(rc==0)Refresh();return rc;}
 public int SupplySeed(int x,int y,int z){if(!FarmingReady())return -1;int rc=Native.df_supply_seed(world,x,y,z);if(rc==0)Refresh();return rc;}
 public int QueuePlant(int x,int y,int z){if(!FarmingReady())return -1;int rc=Native.df_queue_plant(world,x,y,z);if(rc==0)Refresh();return rc;}
 public bool TryGetCrop(int kind,out Native.Crop crop){crop=default(Native.Crop);return FarmingReady()&&Native.df_get_crop(kind,out crop)==0;}
 public Native.Farm[] CopyFarms(){if(!FarmingReady())return Array.Empty<Native.Farm>();int n=Native.df_copy_farms(world,null,0);if(n<0)throw new Exception("Farm count failed");var result=new Native.Farm[n];if(Native.df_copy_farms(world,result,n)!=n)throw new Exception("Farm copy failed");return result;}
 bool MetallurgyReady()=>world!=IntPtr.Zero&&Native.df_feature_version()>=16;
 public int SetCoalDeposit(int x,int y,int z){if(!MetallurgyReady())return -1;int rc=Native.df_set_coal_deposit(world,x,y,z);if(rc==0)Refresh();return rc;}
 public int QueueRecipe(int kind,int x,int y,int z){if(!MetallurgyReady())return -1;int rc=Native.df_queue_recipe(world,kind,x,y,z);if(rc==0)Refresh();return rc;}
 public string MaterialName(int id){return MetallurgyReady()?System.Runtime.InteropServices.Marshal.PtrToStringAnsi(Native.df_material_name(id)):null;}
 public int QueueSmelting(int x,int y,int z){if(!MetallurgyReady())return -1;int rc=Native.df_queue_smelting(world,x,y,z);if(rc==0)Refresh();return rc;}
 public int QueueForging(int x,int y,int z){if(!MetallurgyReady())return -1;int rc=Native.df_queue_forging(world,x,y,z);if(rc==0)Refresh();return rc;}
 public bool TryGetRecipe(int kind,out Native.Recipe recipe){recipe=default(Native.Recipe);return MetallurgyReady()&&Native.df_get_recipe(kind,out recipe)==0;}
 public Native.Construction[] CopyConstruction(){if(!ConstructionReady())return Array.Empty<Native.Construction>();int n=Native.df_copy_construction(world,null,0);if(n<0)throw new Exception("Construction count failed");var result=new Native.Construction[n];if(Native.df_copy_construction(world,result,n)!=n)throw new Exception("Construction copy failed");return result;}
 public Native.Point[] CopyWorkshops(){if(!ConstructionReady())return Array.Empty<Native.Point>();int n=Native.df_copy_workshops(world,null,0);if(n<0)throw new Exception("Workshop count failed");var result=new Native.Point[n];if(Native.df_copy_workshops(world,result,n)!=n)throw new Exception("Workshop copy failed");return result;}
 public int Produce(int recipe,int quantity)=>world==IntPtr.Zero?-1:Native.df_queue_production(world,recipe,quantity);
 public byte[] SaveState(){if(world==IntPtr.Zero||Native.df_save_size(world,out uint n)!=0)throw new Exception("Save size failed");var data=new byte[checked((int)n)];if(Native.df_save(world,data,n)!=0)throw new Exception("Save failed");return data;}
 public bool LoadState(byte[] data){if(destroyed||data==null)return false;var candidate=Native.df_load(data,(uint)data.Length);if(candidate==IntPtr.Zero)return false;
 Native.Dwarf[] dwarves;Native.Tile[] layer;Native.Config c;
 try{if(Native.df_get_config(candidate,out c)!=0)throw new Exception("Config failed");dwarves=new Native.Dwarf[c.dwarves];layer=new Native.Tile[c.width*c.height];}catch{Native.df_destroy(candidate);throw;}
 if(world!=IntPtr.Zero)Native.df_destroy(world);world=candidate;GenerationProfile=0;if(Native.df_feature_version()>=22&&Native.df_get_generation_profile(world,out uint profile)==0)GenerationProfile=profile;geologicalTerrain=GenerationProfile==1;WorldGeneration++;width=c.width;height=c.height;levels=c.levels;population=c.dwarves;seed=c.seed;Dwarves=dwarves;Layer=layer;ViewLevel=Math.Min(ViewLevel,levels-1);accumulator=0;Refresh();return true;}
 public int PlanRoute(Native.Point start,Native.Point goal,uint limit,out Native.Point[] points,out Native.RouteStats stats){
 points=null;stats=default(Native.RouteStats);if(world==IntPtr.Zero||Native.df_feature_version()<10)return -1;
 int n=Native.df_plan_route(world,start,goal,limit,null,0,out stats);if(n<0)return n;
 var result=new Native.Point[n];int rc=Native.df_plan_route(world,start,goal,limit,result,n,out stats);if(rc==n)points=result;return rc;
 }
 public int CopyChunk(int cx,int cy,int cz,Native.Tile[] tiles)=>world==IntPtr.Zero||tiles==null?-1:Native.df_copy_chunk(world,cx,cy,cz,tiles,tiles.Length);
 public int CopyRevisions(ulong[] revisions)=>world==IntPtr.Zero||revisions==null?-1:Native.df_chunk_revisions(world,revisions,revisions.Length);
 public byte[] BeginReplay(){var checkpoint=SaveState();if(Native.df_journal_begin(world)!=0)throw new Exception("Journal start failed");return checkpoint;}
 public Native.Command[] CopyJournal(){int n=Native.df_journal_count(world);if(n<0)throw new Exception("Journal unavailable");var commands=new Native.Command[n];if(Native.df_journal_copy(world,commands,n)!=n)throw new Exception("Journal copy failed");return commands;}
 void Refresh(){if(Native.df_copy_layer(world,ViewLevel,Layer,Layer.Length)<0||Native.df_copy_dwarves(world,Dwarves,Dwarves.Length)<0||Native.df_get_stats(world,out var stats)!=0){paused=true;throw new Exception("Snapshot failed");}Stats=stats;SnapshotChanged?.Invoke();}
 void OnDestroy(){destroyed=true;var old=world;world=IntPtr.Zero;if(old!=IntPtr.Zero)Native.df_destroy(old);}
 public static Vector3 UnityPosition(Native.Dwarf d)=>new Vector3(d.x,d.z,d.y);
 }
}
