#pragma once
#include <stdint.h>
#ifdef _WIN32
 #ifdef DF_BUILD
  #define DF_API __declspec(dllexport)
 #else
  #define DF_API __declspec(dllimport)
 #endif
 #define DF_CALL __cdecl
#else
 #define DF_API __attribute__((visibility("default")))
 #define DF_CALL
#endif
#ifdef __cplusplus
extern "C" {
#endif
typedef struct DFWorld DFWorld;
typedef struct { int32_t width,height,levels,dwarves; uint32_t seed; } DFConfig;
typedef struct { int32_t material,hardness,water,temperature,ore,designation,stairs; } DFTile;
typedef struct { int32_t id,x,y,z,food,drink,sleep,social,work,health,stamina,mood,stress,mining,crafting,farming,activity; } DFDwarf;
typedef struct { uint32_t tick; int32_t food,drink,stone,iron_ore,coal,iron_bar,pickaxe,raw_meat,meals,pending; } DFStats;
/* Materials: 0 empty, 1 stone, 2 soil, 3 water, 4 magma.
   Needs/health/stamina: 0..10000; mood/stress: 0..10000.
   Activities: 0 idle, 1 mining, 2 eating, 3 drinking, 4 sleeping, 5 social, 6 hauling, 7 construction/stoneworking.
   Returns: 0 success, -1 invalid argument, -2 rejected, -3 internal failure.
   Handles are single-thread owned; destroy exactly once. */
DF_API uint32_t DF_CALL df_abi_version(void);
DF_API DFWorld* DF_CALL df_create(const DFConfig* config);
/* Profile 0: legacy flat terrain; profile 1: integer-noise geology, min 16x16x8.
   Profile 1 contains an explicit dry embark shaft and exposed starter seams.
   Profile metadata persists in a version-12 envelope; config ABI unchanged. */
DF_API DFWorld* DF_CALL df_create_profile(const DFConfig*,uint32_t profile);
DF_API int32_t DF_CALL df_get_generation_profile(const DFWorld*,uint32_t*);
DF_API void DF_CALL df_destroy(DFWorld* world);
DF_API int32_t DF_CALL df_step(DFWorld* world,uint32_t ticks);
DF_API int32_t DF_CALL df_get_tile(const DFWorld* world,int32_t x,int32_t y,int32_t z,DFTile* out);
DF_API int32_t DF_CALL df_copy_layer(const DFWorld* world,int32_t z,DFTile* out,int32_t capacity);
DF_API int32_t DF_CALL df_copy_dwarves(const DFWorld* world,DFDwarf* out,int32_t capacity);
DF_API int32_t DF_CALL df_get_stats(const DFWorld* world,DFStats* out);
DF_API int32_t DF_CALL df_designate_mine(DFWorld* world,int32_t x,int32_t y,int32_t z);
DF_API int32_t DF_CALL df_set_stairs(DFWorld* world,int32_t x,int32_t y,int32_t z);
/* v0.8 terrain editing primitives. Walls reject occupied, wet or stair tiles.
   Removal invalidates navigation; next connectivity query rebuilds exact labels. */
DF_API int32_t DF_CALL df_remove_stairs(DFWorld*,int32_t,int32_t,int32_t);
DF_API int32_t DF_CALL df_place_wall(DFWorld*,int32_t,int32_t,int32_t);
/* Recipes: 0 iron smelting, 1 tool forging, 2 food preparation. */
DF_API int32_t DF_CALL df_queue_production(DFWorld* world,int32_t recipe,int32_t quantity);
/* Additive ABI 1 extensions. Save versions 3–8 are canonical little-endian; versions 1–7 remain readable.
   Load returns a new owned handle or NULL; never modifies an existing world.
   Chunk coordinates in units of 16 tiles; local index (z*16+y)*16+x.
   Out-of-world padding is zero; caller must clip using config dimensions. */
DF_API uint32_t DF_CALL df_feature_version(void);
DF_API int32_t DF_CALL df_get_config(const DFWorld*,DFConfig*);
DF_API int32_t DF_CALL df_save_size(const DFWorld*,uint32_t*);
DF_API int32_t DF_CALL df_save(const DFWorld*,uint8_t*,uint32_t);
DF_API DFWorld* DF_CALL df_load(const uint8_t*,uint32_t);
DF_API int32_t DF_CALL df_copy_chunk(const DFWorld*,int32_t,int32_t,int32_t,DFTile*,int32_t);
/* Revision order: (cz*ny+cy)*nx+cx. Reset consumer cache on handle replacement.
   Journal records successful commands in call order at the current completed tick.
   Capture checkpoint immediately before journal_begin; replay returns owned handle. */
typedef struct {uint32_t tick; int32_t kind,a,b,c;} DFCommand;
DF_API int32_t DF_CALL df_chunk_revisions(const DFWorld*,uint64_t*,int32_t);
DF_API int32_t DF_CALL df_journal_begin(DFWorld*);
DF_API int32_t DF_CALL df_journal_count(const DFWorld*);
DF_API int32_t DF_CALL df_journal_copy(const DFWorld*,DFCommand*,int32_t);
DF_API DFWorld* DF_CALL df_replay(const uint8_t*,uint32_t,const DFCommand*,int32_t,uint32_t);
/* Last completed tick diagnostics (not persistent). NULL job output queries count. */
typedef struct {uint32_t searches,expansions,cache_hits,deferred,candidates;} DFWorkStats;
typedef struct {int32_t id,x,y,z,worker,progress,total;} DFJob;
DF_API int32_t DF_CALL df_get_work_stats(const DFWorld*,DFWorkStats*);
DF_API int32_t DF_CALL df_copy_jobs(const DFWorld*,DFJob*,int32_t);
/* v0.13: first stockpile enables physical mining drops. Legacy inventory remains separate.
   Item types 1 stone, 2 ore, 3 block, 4 kit, 5 coal, 6 iron bar, 7 pickaxe, 8 crop seed, 9 crop.
   States 0 loose, 1 reserved, 2 carried, 3 stored, 5 build/craft reserved, 6 build/craft carried, 7 staged, 8 planted.
   Destination is a logical tile index or -1; worker is dwarf ID or 0.
   Each stockpile tile accepts one item; occupied includes reserved destinations.
   NULL snapshot output queries count; short buffers return -1. */
typedef struct {int32_t id,type,quantity,x,y,z,state,worker,destination;} DFItem;
typedef struct {int32_t id,x,y,z,occupied;} DFStockpile;
DF_API int32_t DF_CALL df_designate_stockpile(DFWorld*,int32_t,int32_t,int32_t);
/* Protected structural destinations; no hauling until explicitly supported. */
DF_API int32_t DF_CALL df_enable_structural_hauling(DFWorld*);
DF_API int32_t DF_CALL df_enable_structural_nutrition(DFWorld*);
/* Structural recipes: 1 crop -> meal (10 ticks), 2 crop -> drink (15 ticks). */
DF_API int32_t DF_CALL df_enable_surface_gravity(DFWorld*);
DF_API int32_t DF_CALL df_enable_support_graph(DFWorld*);
DF_API int32_t DF_CALL df_enable_structural_debris(DFWorld*);
DF_API int32_t DF_CALL df_enable_surface_debris(DFWorld*);
DF_API int32_t DF_CALL df_enable_debris_impact(DFWorld*);
DF_API int32_t DF_CALL df_enable_flooded_debris_impact(DFWorld*);
DF_API int32_t DF_CALL df_enable_hydraulic_debris_burial(DFWorld*);
DF_API int32_t DF_CALL df_enable_emergency_access(DFWorld*);
DF_API int32_t DF_CALL df_enable_corridor_access(DFWorld*);
DF_API int32_t DF_CALL df_enable_general_access(DFWorld*);
DF_API int32_t DF_CALL df_enable_cost_aware_access(DFWorld*);
DF_API int32_t DF_CALL df_enable_persistent_access(DFWorld*);
DF_API int32_t DF_CALL df_enable_fair_access(DFWorld*);
DF_API int32_t DF_CALL df_enable_durable_access(DFWorld*);
DF_API int32_t DF_CALL df_enable_managed_access(DFWorld*);
DF_API int32_t DF_CALL df_enable_cooled_access(DFWorld*);
DF_API int32_t DF_CALL df_enable_adaptive_access(DFWorld*);
DF_API int32_t DF_CALL df_enable_reactive_access(DFWorld*);
DF_API int32_t DF_CALL df_enable_precise_access(DFWorld*);
DF_API int32_t DF_CALL df_enable_vertical_access(DFWorld*);
DF_API int32_t DF_CALL df_enable_stacked_access(DFWorld*);
DF_API int32_t DF_CALL df_enable_mixed_level_access(DFWorld*);
DF_API int32_t DF_CALL df_enable_complete_prefix_access(DFWorld*);
DF_API int32_t DF_CALL df_enable_indexed_prefix_access(DFWorld*);
// Opt-in automatic reconstruction of destroyed physical directional stairs.
DF_API int32_t DF_CALL df_enable_stair_reconstruction(DFWorld*);
// Opt-in policy: explicit stair removal suppresses rebuilding; physical explicit walls may rebuild.
DF_API int32_t DF_CALL df_enable_reconstruction_policy(DFWorld*);
DF_API int32_t DF_CALL df_enable_general_reconstruction(DFWorld*);
// Feature 225: initial opt-in only, after general reconstruction and before
// explicit construction. Claims persist during suppression until abandonment.
DF_API int32_t DF_CALL df_enable_strict_repair_claims(DFWorld*);
DF_API int32_t DF_CALL df_get_strict_repair_claims(const DFWorld*);
// 1 claimed (original UID), 0 no claim (UID 0), -2 disabled, -1 invalid.
DF_API int32_t DF_CALL df_get_strict_repair_claim(const DFWorld*,int32_t,int32_t,int32_t,int32_t*);
// Explicit construction provenance: 0 absent, 1 initial pending, 2 live, 3 destroyed, 4 pending repair.
// Outputs recipe and historical/current physical kit UID (0 if no kit has been incorporated).
DF_API int32_t DF_CALL df_get_construction_provenance(const DFWorld*,int32_t,int32_t,int32_t,int32_t*,int32_t*);
// Abandon an unfinished or already destroyed explicit construction; live structures rejected.
DF_API int32_t DF_CALL df_abandon_structural_construction(DFWorld*,int32_t,int32_t,int32_t);
// Immediately deconstruct an unoccupied live explicit structure and release its site.
DF_API int32_t DF_CALL df_deconstruct_structural_construction(DFWorld*,int32_t,int32_t,int32_t);
// Immediate removal plus one isolated surface-gravity pass; no simulation ticks.
// Counts are conservative, not a guarantee against later geological hazards.
typedef struct {uint32_t dependent_losses,workers_affected,rescue_assignments_lost,falling_items;} DFDeconstructionImpact;
DF_API int32_t DF_CALL df_preview_structural_deconstruction(const DFWorld*,int32_t,int32_t,int32_t,DFDeconstructionImpact*);
// kind 1: dependent structure (id=kit UID, location repeated); 2: affected worker
// (id=worker ID, before/after positions); 3: gravity-moved item (id=item UID).
// Null records and zero capacity returns required count; insufficient capacity
// returns -1 without partial copies. Rescue cancellations remain aggregate only.
typedef struct {uint32_t kind;int32_t id,x,y,z,to_x,to_y,to_z;} DFDeconstructionDetail;
DF_API int32_t DF_CALL df_preview_structural_deconstruction_details(const DFWorld*,int32_t,int32_t,int32_t,DFDeconstructionImpact*,DFDeconstructionDetail*,int32_t);
// Operational preview: kind 1 legacy rescue, 2 concurrent rescue, 3 access dig,
// 4 corridor dig, 5 general access, 6 structural haul, 7 nutrition. subject is victim ID
// (rescue) or physical item UID (haul/nutrition); coordinates are victim tile, provision tile or haul
// destination. progress is excavation progress or item state (1/2 haul, 9 nutrition).
// In production demolition mode: kind 8 held input UID (workshop coordinates, state 13),
// kind 9 construction kit UID (construction target coordinates, work progress).
// Includes immediate haul reconciliation and nutrition connectivity on the isolated clone. Existing
// aggregate impact retains its original meaning. Returns required record count
// for null/zero, or copies all records; short capacity returns -1 without copy.
// Kinds 10..12 (egress mode) are access losses, not item reservations.
// 10: subject = disconnected peer worker ID, coordinates = peer position.
// 11/12: subject = representative former stockpile/workshop tile index + 1,
// coordinates = that tile; progress = 0 for all three kinds.
typedef struct {uint32_t kind,worker,subject;int32_t x,y,z;uint32_t progress;} DFDeconstructionReservationLoss;
DF_API int32_t DF_CALL df_preview_structural_reservation_losses(const DFWorld*,int32_t,int32_t,int32_t,DFDeconstructionImpact*,DFDeconstructionReservationLoss*,int32_t);
// Reject ordinary guarded impacts and any predicted operational reservation loss.
DF_API int32_t DF_CALL df_operational_guarded_deconstruction(DFWorld*,int32_t,int32_t,int32_t);
// Reject predicted dependent losses, worker harm or emergency assignment loss.
DF_API int32_t DF_CALL df_guarded_structural_deconstruction(DFWorld*,int32_t,int32_t,int32_t);
// Opt-in at tick zero, before any explicit construction designation. Events are
// ordered by execution, including same-tick events. The bounded ledger retains
// its first 65536 records and reports omitted events (saturating counter).
// kind: 1 designated, 2 built, 3 destroyed, 4 rebuilt, 5 abandoned,
// 6 intentionally deconstructed (selected target of command 128 only).
typedef struct {uint32_t tick,kind;int32_t x,y,z,recipe,uid;} DFStructuralHistoryEvent;
DF_API int32_t DF_CALL df_enable_structural_history(DFWorld*);
// Opt-in cause classification for future events; retains earlier history.
// 7 direct public excavation, 8 direct public stair removal,
// 9 other destruction during either edit or composite deconstruction.
// Outside the edit scope, generic destruction (3) remains unchanged.
DF_API int32_t DF_CALL df_enable_structural_history_causes(DFWorld*);
// With null output return retained count; otherwise copy all or reject short capacity.
DF_API int32_t DF_CALL df_copy_structural_history(const DFWorld*,DFStructuralHistoryEvent*,int32_t,uint32_t* omitted);
// Worker-scheduled demolition: 64 sites, worker is 1-based, progress 0..4.
typedef struct {int32_t x,y,z,recipe,uid;uint32_t worker,progress;} DFDemolitionJob;
DF_API int32_t DF_CALL df_enable_scheduled_demolition(DFWorld*);
DF_API int32_t DF_CALL df_queue_structural_demolition(DFWorld*,int32_t,int32_t,int32_t);
DF_API int32_t DF_CALL df_cancel_structural_demolition(DFWorld*,int32_t,int32_t,int32_t);
DF_API int32_t DF_CALL df_copy_demolition_jobs(const DFWorld*,DFDemolitionJob*,int32_t);
DF_API int32_t DF_CALL df_enable_resilient_demolition(DFWorld*);
DF_API int32_t DF_CALL df_enable_demolition_evacuation(DFWorld*);
DF_API int32_t DF_CALL df_enable_region_evacuation(DFWorld*);
DF_API int32_t DF_CALL df_enable_operational_demolition(DFWorld*);
// Adds held production-input and newly unsupported construction reservation inspection.
DF_API int32_t DF_CALL df_enable_production_demolition(DFWorld*);
DF_API int32_t DF_CALL df_enable_egress_demolition(DFWorld*);
/* Opt-in: deceased worker coordinates do not block physical construction. */
DF_API int32_t DF_CALL df_enable_fatal_recovery(DFWorld*);
// Release demolition and evacuation ownership immediately on gravitational displacement.
DF_API int32_t DF_CALL df_enable_scheduling_closure(DFWorld*);
// Opt-in fixed-capacity sensible heat with structural scheduling; no phase changes.
DF_API int32_t DF_CALL df_enable_structural_thermal(DFWorld*);
DF_API int32_t DF_CALL df_enable_structural_phases(DFWorld*);
DF_API int32_t DF_CALL df_enable_structural_magma(DFWorld*);
DF_API int32_t DF_CALL df_enable_structural_strength(DFWorld*);
DF_API int32_t DF_CALL df_enable_item_enthalpy(DFWorld*);
// Opt-in physical basalt fragments: seven units form one usable raw stone.
DF_API int32_t DF_CALL df_enable_basalt_recovery(DFWorld*);
DF_API int32_t DF_CALL df_enable_basalt_logistics(DFWorld*);
DF_API int32_t DF_CALL df_enable_basalt_provenance(DFWorld*);
/* Opt-in deterministic first-service cohort rotation under thermal contention. */
DF_API int32_t DF_CALL df_enable_fair_thermal_egress(DFWorld*);
DF_API int32_t DF_CALL df_enable_shared_thermal_egress(DFWorld*);
DF_API int32_t DF_CALL df_enable_resumable_thermal_egress(DFWorld*);
// Recent 4096 transfers, oldest first; cap in uint32 words, null out queries count.
// Eight words per record: tick, donor UID, receiver UID, tile, mass, heat, donor mass before, receiver mass before. total includes evicted transfers.
DF_API int32_t DF_CALL df_copy_basalt_transfers(const DFWorld*,uint32_t* out,int32_t cap,uint64_t* total);
DF_API int32_t DF_CALL df_harvest_partial_basalt(DFWorld*,int32_t x,int32_t y,int32_t z);
DF_API int32_t DF_CALL df_get_basalt_units(const DFWorld*,int32_t uid,uint32_t* out);
DF_API int32_t DF_CALL df_get_basalt_recovery_stats(const DFWorld*,uint64_t* harvested,uint64_t* active);
DF_API int32_t DF_CALL df_get_item_enthalpy(const DFWorld*,int32_t uid,uint32_t* out);
DF_API int32_t DF_CALL df_get_item_energy_stats(const DFWorld*,uint64_t* energy,uint64_t* added,uint64_t* removed);
DF_API int32_t DF_CALL df_get_structural_strength_stats(const DFWorld*,uint64_t*,uint64_t*,uint64_t*);
DF_API int32_t DF_CALL df_enable_impact_recovery(DFWorld*);
DF_API int32_t DF_CALL df_enable_hazard_evacuation(DFWorld*);
// Cursor is a global retained-ledger index; next advances past scanned records. Zero means no more matches at the current snapshot.
DF_API int32_t DF_CALL df_page_structural_site_history(const DFWorld*,int32_t,int32_t,int32_t,uint32_t cursor,DFStructuralHistoryEvent*,int32_t capacity,uint32_t* next,uint32_t* omitted);
DF_API int32_t DF_CALL df_copy_structural_site_history(const DFWorld*,int32_t,int32_t,int32_t,DFStructuralHistoryEvent*,int32_t,uint32_t* omitted);



DF_API int32_t DF_CALL df_set_reconstruction_enabled(DFWorld*,int32_t,int32_t,int32_t,int32_t);
DF_API int32_t DF_CALL df_get_reconstruction_enabled(const DFWorld*,int32_t,int32_t,int32_t,int32_t*);
DF_API int32_t DF_CALL df_enable_extended_approach(DFWorld*);
DF_API int32_t DF_CALL df_enable_immediate_access(DFWorld*);
DF_API int32_t DF_CALL df_enable_dynamic_access(DFWorld*);
DF_API int32_t DF_CALL df_enable_extended_hydraulic_displacement(DFWorld*);
DF_API int32_t DF_CALL df_enable_built_kit_provenance(DFWorld*);
DF_API int32_t DF_CALL df_enable_staircase_support(DFWorld*);
DF_API int32_t DF_CALL df_enable_fair_construction_scheduling(DFWorld*);
DF_API int32_t DF_CALL df_enable_component_material_scheduling(DFWorld*);
DF_API int32_t DF_CALL df_enable_indexed_material_scheduling(DFWorld*);
DF_API int32_t DF_CALL df_enable_scalable_workshop_scheduling(DFWorld*);
DF_API int32_t DF_CALL df_enable_component_readiness_scheduling(DFWorld*);
// State: 0 absent, 1 embedded, 2 released.
DF_API int32_t DF_CALL df_get_built_kit(const DFWorld*,int32_t,int32_t,int32_t,uint32_t*,int32_t*);
/* Nominal kit-equivalents in current completed/destroyed column records; not salvage or lifetime mass. */
DF_API int32_t DF_CALL df_get_column_kit_accounting(const DFWorld*,uint32_t* completed,uint32_t* destroyed);
DF_API int32_t DF_CALL df_enable_foundation_support(DFWorld*);
DF_API int32_t DF_CALL df_get_foundation_support(const DFWorld*,int32_t x,int32_t y,int32_t z);
DF_API int32_t DF_CALL df_enable_surface_navigation(DFWorld*);
DF_API int32_t DF_CALL df_get_surface(const DFWorld*,int32_t,int32_t,int32_t,int32_t*,int32_t*);
DF_API int32_t DF_CALL df_enable_logistics_audit(DFWorld*);
DF_API int32_t DF_CALL df_audit_logistics(const DFWorld*);
DF_API int32_t DF_CALL df_enable_resilient_logistics(DFWorld*);
DF_API int32_t DF_CALL df_enable_dynamic_construction_staging(DFWorld*);
/* kind: 1 up, 2 down, 3 both; direction: 0 auto, 1 -X, 2 +X, 3 -Y, 4 +Y. */
// Infrastructure kinds: floor=1, platform=2, one-cell bridge=3, support column=4.
DF_API int32_t DF_CALL df_designate_structural_infrastructure(DFWorld*,int32_t,int32_t,int32_t,int32_t,int32_t);
/* Straight bridge plan between foundation-connected banks on one level.
   1..4 interior cells. Order individual segments using infrastructure kind 3.
   Query returns 1 for planned interior, 0 absent, -1 invalid. */
// Opt-in persistent automatic scheduling of bridge spans.
DF_API int32_t DF_CALL df_enable_automatic_bridge_spans(DFWorld*);
DF_API int32_t DF_CALL df_enable_automatic_salvage_access(DFWorld*);
DF_API int32_t DF_CALL df_enable_managed_salvage_projects(DFWorld*);
DF_API int32_t DF_CALL df_enable_resilient_salvage_projects(DFWorld*);
DF_API int32_t DF_CALL df_enable_transactional_support_salvage(DFWorld*);
DF_API int32_t DF_CALL df_enable_cascading_bridge_recovery(DFWorld*);
DF_API int32_t DF_CALL df_enable_clearance_aware_recovery(DFWorld*);
DF_API int32_t DF_CALL df_enable_access_reassignment(DFWorld*);
DF_API int32_t DF_CALL df_enable_clearance_lifecycle(DFWorld*);
DF_API int32_t DF_CALL df_enable_project_clearance(DFWorld*);
DF_API int32_t DF_CALL df_enable_exhaustion_recovery(DFWorld*);
DF_API int32_t DF_CALL df_enable_fair_clearance_recovery(DFWorld*);
DF_API int32_t DF_CALL df_enable_survivable_bridge_recovery(DFWorld*);
DF_API int32_t DF_CALL df_enable_component_bridge_recovery(DFWorld*);
DF_API int32_t DF_CALL df_enable_cross_claim_recovery(DFWorld*);
DF_API int32_t DF_CALL df_enable_bottom_up_recovery(DFWorld*);
DF_API int32_t DF_CALL df_enable_gravity_material_delivery(DFWorld*);
DF_API int32_t DF_CALL df_enable_saturated_stair_recovery(DFWorld*);
DF_API int32_t DF_CALL df_enable_dependency_deck_recovery(DFWorld*);
DF_API int32_t DF_CALL df_enable_hardened_deck_recovery(DFWorld*);
/* Single safe same-level natural rock barrier, only for isolated solo recovery. */
DF_API int32_t DF_CALL df_enable_terrain_access_recovery(DFWorld*);
DF_API int32_t DF_CALL df_enable_natural_stair_recovery(DFWorld*);
DF_API int32_t DF_CALL df_enable_corridor_terrain_recovery(DFWorld*);
DF_API int32_t DF_CALL df_enable_turning_terrain_recovery(DFWorld*);
DF_API int32_t DF_CALL df_enable_exclusive_terrain_recovery(DFWorld*);
DF_API int32_t DF_CALL df_enable_staged_terrain_recovery(DFWorld*);
DF_API int32_t DF_CALL df_enable_dynamic_terrain_recovery(DFWorld*);
DF_API int32_t DF_CALL df_enable_transit_terrain_recovery(DFWorld*);
DF_API int32_t DF_CALL df_enable_frontier_terrain_recovery(DFWorld*);
DF_API int32_t DF_CALL df_enable_generalized_frontier_recovery(DFWorld*);
DF_API int32_t DF_CALL df_enable_geological_degradation(DFWorld*);
DF_API int32_t DF_CALL df_enable_downward_terrain_recovery(DFWorld*);
DF_API int32_t DF_CALL df_enable_mixed_direction_recovery(DFWorld*);
DF_API int32_t DF_CALL df_enable_fair_goal_recovery(DFWorld*);
// Capacity-only project claims: owner slots 1..16, pairs 0..4 (0 releases).
// The active autonomous project is accounted for separately; claims do not
// grant excavation or material ownership. Commands are journalled.
DF_API int32_t DF_CALL df_enable_concurrent_terrain_recovery(DFWorld*);
DF_API int32_t DF_CALL df_enable_concurrent_topology_recovery(DFWorld*);
DF_API int32_t DF_CALL df_enable_concurrent_disaster_recovery(DFWorld*);
DF_API int32_t DF_CALL df_enable_cross_level_recovery(DFWorld*);
DF_API int32_t DF_CALL df_enable_recovery_liveness(DFWorld*);
DF_API int32_t DF_CALL df_enable_global_stair_reservations(DFWorld*);
DF_API int32_t DF_CALL df_set_natural_stair_reservation(DFWorld*,int32_t owner,int32_t pairs);
DF_API int32_t DF_CALL df_get_natural_stair_available(const DFWorld*);
DF_API int32_t DF_CALL df_enable_deep_descent_recovery(DFWorld*);
DF_API int32_t DF_CALL df_enable_pinned_goal_recovery(DFWorld*);
DF_API int32_t DF_CALL df_enable_saturated_horizontal_recovery(DFWorld*);
DF_API int32_t DF_CALL df_enable_multistage_downward_recovery(DFWorld*);
DF_API int32_t DF_CALL df_enable_capacity_aware_terrain_recovery(DFWorld*);
DF_API int32_t DF_CALL df_cancel_terrain_access_project(DFWorld*);
// Interior deck coordinate identifies span. 0 active, 1 drain/pause, 2 retire idle intent (geometry retained).
DF_API int32_t DF_CALL df_set_bridge_span_intent(DFWorld*,int32_t x,int32_t y,int32_t z,int32_t state);
// Explicit physical salvage retaining the site and original kit for later repair.
DF_API int32_t DF_CALL df_salvage_bridge_segment(DFWorld*,int32_t x,int32_t y,int32_t z);
// Explicit, single-operation opt-in. Query returns tile=-1, uid=0, excess=0
// when no grounded constructed overload exists. Apply revalidates tile and UID.
// -1 invalid arguments, -2 ineligible/stale/unsupported mode, -3 transaction failure.
DF_API int32_t DF_CALL df_get_structural_overload(const DFWorld*,int32_t* tile,int32_t* uid,uint64_t* excess);
DF_API int32_t DF_CALL df_apply_structural_overload(DFWorld*,int32_t expected_tile,int32_t expected_uid);
// Persistent opt-in. One selected root failure per due pre-tick boundary;
// worlds above 65536 cells scan every ten ticks. 0/1 state, -1 invalid.
DF_API int32_t DF_CALL df_get_automatic_overload(const DFWorld*);
DF_API int32_t DF_CALL df_set_automatic_overload(DFWorld*,int32_t enabled);

DF_API int32_t DF_CALL df_get_bridge_span_intent(const DFWorld*,int32_t x,int32_t y,int32_t z,int32_t* state);
DF_API int32_t DF_CALL df_designate_bridge_span(DFWorld*,int32_t x1,int32_t y1,int32_t x2,int32_t y2,int32_t z);
DF_API int32_t DF_CALL df_get_structural_infrastructure(const DFWorld*,int32_t,int32_t,int32_t,int32_t*);
DF_API int32_t DF_CALL df_designate_structural_stair(DFWorld*,int32_t,int32_t,int32_t,int32_t,int32_t);
DF_API int32_t DF_CALL df_designate_structural_wall(DFWorld*,int32_t,int32_t,int32_t,int32_t);
DF_API int32_t DF_CALL df_designate_structural_workshop(DFWorld*,int32_t,int32_t,int32_t,int32_t);
DF_API int32_t DF_CALL df_enable_industrial_reconciliation(DFWorld*);
DF_API int32_t DF_CALL df_set_structural_inventory_target(DFWorld*,int32_t,int32_t);
DF_API int32_t DF_CALL df_queue_structural_recipe(DFWorld*,int32_t,int32_t,int32_t,int32_t);
DF_API int32_t DF_CALL df_designate_structural_kitchen(DFWorld*,int32_t,int32_t,int32_t);
DF_API int32_t DF_CALL df_queue_structural_meals(DFWorld*,int32_t);
DF_API int32_t DF_CALL df_enable_structural_nutrition_reservations(DFWorld*);
DF_API int32_t DF_CALL df_enable_destructible_stockpiles(DFWorld*);
DF_API int32_t DF_CALL df_designate_structural_stockpile(DFWorld*,int32_t,int32_t,int32_t);
DF_API int32_t DF_CALL df_remove_structural_stockpile(DFWorld*,int32_t,int32_t,int32_t);
/* Structural loose resource placement; snapshot state 10 means buried by solid terrain.
   State 13 means a physical input held by an active multi-input workshop transaction. */
DF_API int32_t DF_CALL df_supply_structural_item(DFWorld*,int32_t type,int32_t x,int32_t y,int32_t z);
DF_API int32_t DF_CALL df_copy_items(const DFWorld*,DFItem*,int32_t);
/* FE-005: one ordinary loose unit (types 1,2,3,5,6,7), native v11 only.
   Reject active native journals, unsupported worlds, reservations and wet/solid tiles.
   Extraction validates the expected stable UID and type; import allocates a fresh UID.
   Return 0 success; -1 invalid; -2 rejected; -3 internal failure. On failure
   authoritative world and output UID remain unchanged. Caller owns transfer custody. */
DF_API int32_t DF_CALL df_extract_loose_material(DFWorld*,int32_t uid,int32_t type);
DF_API int32_t DF_CALL df_import_loose_material(DFWorld*,int32_t type,int32_t x,int32_t y,int32_t z,int32_t* uid);
/* FE-012 opt-in: base v11, geological v12, populated hydrology v14-v16 and thermal v21-v23 wrapping v16/v11.
   Profile material exchange and explicit batches require dry ambient sites.
   Atomic failure leaves the world and output buffers unchanged. */
typedef struct {int32_t recipe,first_uid,second_uid,x,y,z;} DFMaterialConversion;
typedef struct {uint32_t tick,sequence;int32_t kind,recipe,site,uid,before_type,after_type,before_state,after_state,before_worker,after_worker,before_destination,after_destination,secondary_uid;} DFNativeProductionEvent;
DF_API int32_t DF_CALL df_extract_profile_material(DFWorld*,int32_t uid,int32_t type);
DF_API int32_t DF_CALL df_import_profile_material(DFWorld*,int32_t type,int32_t x,int32_t y,int32_t z,int32_t* uid);
// FE-015: exact v117 coupled structural profile; outputs unchanged on failure.
/* Tagged basalt custody, exact mass in seventh-stone units. */
DF_API int32_t DF_CALL df_get_basalt_custody_stats(const DFWorld*,uint64_t* imported,uint64_t* exported);
DF_API int32_t DF_CALL df_extract_basalt_material(DFWorld*,int32_t uid,uint32_t* units,uint32_t* enthalpy);
DF_API int32_t DF_CALL df_import_basalt_material(DFWorld*,int32_t x,int32_t y,int32_t z,uint32_t units,uint32_t enthalpy,int32_t* uid);
DF_API int32_t DF_CALL df_extract_enthalpy_material(DFWorld*,int32_t uid,int32_t type,uint32_t* enthalpy);
DF_API int32_t DF_CALL df_import_enthalpy_material(DFWorld*,int32_t type,int32_t x,int32_t y,int32_t z,uint32_t enthalpy,int32_t* uid);
/* Recipes 1,2,3,4; 1..64 independent units. Fresh output UID per unit.
   Profile material import/extract additionally support construction kit type 4. */
DF_API int32_t DF_CALL df_convert_material_batch(DFWorld*,const DFMaterialConversion* units,int32_t count,int32_t* outputs,int32_t capacity);
/* Kind 1 claim, 2 phase, 3 release, 4 completion, 5 consumption.
   One native tick; -2 on insufficient capacity, no partial advancement. */
DF_API int32_t DF_CALL df_step_production_trace(DFWorld*,DFNativeProductionEvent* events,int32_t capacity,int32_t* written);
// FE-016: v117 completion trace. Kind 6: output/count; kind 7: input/output UID.
// Both encode event-time item enthalpy in after_destination, not a tile.
/* Compare and release one coupled structural haul, including held inputs. */
DF_API int32_t DF_CALL df_cancel_coupled_reservation(DFWorld*,int32_t uid,int32_t worker,int32_t destination);
/* Kind 9: chronological fragment merge; uid=donor, secondary_uid=receiver,
   before/after_state=prior donor/receiver mass, before/after_destination=mass/enthalpy moved.
   Kind 11: geological harvest; site=source cell, uid=receiver, before/after_state=tag mass,
   before_destination=portion mass, after_destination=portion enthalpy, secondary_uid=delivery cell. */
DF_API int32_t DF_CALL df_step_coupled_production_trace(DFWorld*,DFNativeProductionEvent* events,int32_t capacity,int32_t* written);
/* FE-023 opt-in trace: kind 12 exact structural haul/held custody transitions.
   site=reservation site; type/state/worker/destination are native before/after
   tuples. Production consumption is still kind 7, merge is still kind 9. */
// Opt-in local geological consolidation; one merge per eligible worker per tick.
DF_API int32_t DF_CALL df_step_consolidation_production_trace(DFWorld*,DFNativeProductionEvent* events,int32_t capacity,int32_t* written);
// Kind 13: nutrition custody; recipe=consumer, secondary_uid=consumed enthalpy.
// Kind 14: concurrent rescue reservation, victim actor UID, progress in type fields.
// FE-030: native chronological access, rescue and production receipts.
DF_API int32_t DF_CALL df_step_access_production_trace(DFWorld*,DFNativeProductionEvent* events,int32_t capacity,int32_t* written);
// Kind 17: ordered complete path cells at each native access admission.
DF_API int32_t DF_CALL df_step_access_geometry_trace(DFWorld*,DFNativeProductionEvent* events,int32_t capacity,int32_t* written);
/* FE-039: strict geometry plus kind 19, recipe=completed native phase (1..9), stockpile membership delta. */
DF_API int32_t DF_CALL df_step_hub_phase_trace(DFWorld*,DFNativeProductionEvent* events,int32_t capacity,int32_t* written);
/* FE-040: combined local consolidation and strict geometry; kind 20 individual hub mutations in native order. */
/* Environmental action 1=heat, 2=cool, 3=water, 4=drain, 5=magma, 6=drain magma.
   Exact native hub mutations, no tick advance; transactional on short buffer. */
/* Ordered native hub, resource and actor releases; no tick advance. */
/* Explicit no-tick gravity-delivery retry followed by heat at the idle worker.
   Commits only an actual temporary hub/kit acquire-release cycle. */
DF_API int32_t DF_CALL df_bridge_environment_cycle_trace(DFWorld*,int32_t worker,int32_t x,int32_t y,int32_t z,DFNativeProductionEvent* events,int32_t capacity,int32_t* written);
// Drain the final fluid unit at a blocked ledge, then require genuine native temporary hub/kit admission.
DF_API int32_t DF_CALL df_bridge_fluid_admission_trace(DFWorld*,int32_t action,int32_t worker,int32_t x,int32_t y,int32_t z,DFNativeProductionEvent* events,int32_t capacity,int32_t* written);
DF_API int32_t DF_CALL df_environment_causal_trace(DFWorld*,int32_t action,int32_t x,int32_t y,int32_t z,DFNativeProductionEvent* events,int32_t capacity,int32_t* written);
DF_API int32_t DF_CALL df_environment_hub_mutation_trace(DFWorld*,int32_t action,int32_t x,int32_t y,int32_t z,DFNativeProductionEvent* events,int32_t capacity,int32_t* written);
DF_API int32_t DF_CALL df_step_hub_mutation_trace(DFWorld*,DFNativeProductionEvent* events,int32_t capacity,int32_t* written);
/* Certified full native tick; retire fluid-blocked bridge delivery before worker scheduling. */
DF_API int32_t DF_CALL df_step_bridge_fluid_trace(DFWorld*,DFNativeProductionEvent* events,int32_t capacity,int32_t* written);
DF_API int32_t DF_CALL df_step_rescue_production_trace(DFWorld*,DFNativeProductionEvent* events,int32_t capacity,int32_t* written);
DF_API int32_t DF_CALL df_step_nutrition_production_trace(DFWorld*,DFNativeProductionEvent* events,int32_t capacity,int32_t* written);
DF_API int32_t DF_CALL df_step_continuous_production_trace(DFWorld*,DFNativeProductionEvent* events,int32_t capacity,int32_t* written);
/* Cancel an exact recipe at the specified site, with release events. */
DF_API int32_t DF_CALL df_cancel_production_trace(DFWorld*,int32_t recipe,int32_t x,int32_t y,int32_t z,DFNativeProductionEvent* events,int32_t capacity,int32_t* written);

DF_API int32_t DF_CALL df_copy_stockpiles(const DFWorld*,DFStockpile*,int32_t);
/* v0.14 autonomous stone wall: one stone or block, 30 work ticks. Item states 5/6
   construction reserved/carried; consumed items omitted from snapshots. */
typedef struct {int32_t id,x,y,z,worker,item,progress,total,kind;} DFConstruction;
DF_API int32_t DF_CALL df_designate_wall(DFWorld*,int32_t,int32_t,int32_t);
DF_API int32_t DF_CALL df_cancel_wall(DFWorld*,int32_t,int32_t,int32_t);
DF_API int32_t DF_CALL df_copy_construction(const DFWorld*,DFConstruction*,int32_t);
/* v0.5: exact connected components, derived diagnostics, unified job inspection.
   Job kinds 1 mining, 2 production. States 0 queued, 1 reserved, 2 started.
   Production IDs are queue ordinals, not stable handles. Coordinates -1 for production.
   Connectivity queries may rebuild derived caches; do not call concurrently with step. */
typedef struct {uint32_t components,rebuilds,rejected;} DFNavStats;
/* Cumulative local relabel counters; portal_edges at last graph rebuild. */
typedef struct {uint64_t tiles_relabelled,chunks_rebuilt,portal_edges;} DFGraphStats;
DF_API int32_t DF_CALL df_get_graph_stats(DFWorld*,DFGraphStats*);
typedef struct {int32_t kind,id,state,worker,x,y,z,progress,total,remaining,recipe;} DFJobDetail;
DF_API int32_t DF_CALL df_get_nav_stats(const DFWorld*,DFNavStats*);
/* v0.10 portal route-query API. Returns point count (including endpoints),
   -2 disconnected, -4 operation budget exhausted, -1 invalid/short buffer.
   NULL output with capacity 0 queries size. No partial output on failure.
   Budget counts boundary candidates and local A* pops, not connectivity rebuilds.
   Route minimizes region hops, not weighted tile distance. */
typedef struct {uint32_t attempts,accepted,fallbacks,operations;} DFPortalWorkStats;
DF_API int32_t DF_CALL df_get_portal_work_stats(const DFWorld*,DFPortalWorkStats*);
typedef struct {int32_t x,y,z;} DFPoint;
/* Feature 224: atomically abandon 1..32 distinct unfinished/destroyed sites.
   -1 invalid arguments/duplicates; -2 absent/live/ineligible or journal full;
   -3 allocation failure. Caller order is retained. No partial edit on error. */
DF_API int32_t DF_CALL df_abandon_structural_construction_group(DFWorld*,const DFPoint* sites,int32_t count);
DF_API int32_t DF_CALL df_get_bridge_span(const DFWorld*,int32_t x,int32_t y,int32_t z,DFPoint* first,DFPoint* last);
/* Free spatial workshop designation; one physical stone -> one block (type 3).
   One active order per workshop. df_cancel_wall cancels either order kind. */
DF_API int32_t DF_CALL df_designate_stonework(DFWorld*,int32_t,int32_t,int32_t);
DF_API int32_t DF_CALL df_queue_stone_block(DFWorld*,int32_t,int32_t,int32_t);
typedef struct {int32_t kind,first,second,output,ticks;} DFRecipe;
/* Farming: state 0 empty, 1 planting queued, 2 growing/awaiting capacity.
   Supply seed is an editor/scenario command, not renewable production. */
typedef struct {int32_t id,x,y,z,state,remaining,item;} DFFarm;
/* Crop kind 1: one seed plants one plot; harvest yields one crop plus one seed. */
typedef struct {int32_t kind,seed,product,plant_ticks,growth_ticks,product_count,seed_count;} DFCrop;
DF_API int32_t DF_CALL df_get_crop(int32_t,DFCrop*);
DF_API int32_t DF_CALL df_designate_farm(DFWorld*,int32_t,int32_t,int32_t);
DF_API int32_t DF_CALL df_supply_seed(DFWorld*,int32_t,int32_t,int32_t);
DF_API int32_t DF_CALL df_queue_plant(DFWorld*,int32_t,int32_t,int32_t);
DF_API int32_t DF_CALL df_copy_farms(const DFWorld*,DFFarm*,int32_t);
/* Static UTF-8 name, borrowed pointer; NULL for unknown ID. */
DF_API const char* DF_CALL df_material_name(int32_t);
DF_API int32_t DF_CALL df_enable_physical_nutrition(DFWorld*);
// Current physical nutrition supply and demand; counts, not cumulative counters.
typedef struct { int32_t alive, hungry, thirsty, critical_food, critical_drink;
 int32_t crops, meals, drinks, nutrition_reserved, planting_orders, cooking_orders, brewing_orders;
} DFNutritionStats;
typedef struct {uint32_t enabled,allocated,retired,live,last_id,reused,harvested,food_consumed,drink_consumed;uint32_t completed[8];} DFEconomyStats;
DF_API int32_t DF_CALL df_enable_long_horizon(DFWorld*);
DF_API int32_t DF_CALL df_get_economy_stats(const DFWorld*,DFEconomyStats*);
DF_API int32_t DF_CALL df_get_nutrition_stats(const DFWorld*,DFNutritionStats*);
DF_API int32_t DF_CALL df_supply_provision(DFWorld*,int32_t type,int32_t x,int32_t y,int32_t z);
DF_API int32_t DF_CALL df_set_auto_production(DFWorld*,int32_t kind,int32_t x,int32_t y,int32_t z);
DF_API int32_t DF_CALL df_physical_nutrition(const DFWorld*);
DF_API int32_t DF_CALL df_queue_recipe(DFWorld*,int32_t,int32_t,int32_t,int32_t);
DF_API int32_t DF_CALL df_get_recipe(int32_t,DFRecipe*);
DF_API int32_t DF_CALL df_queue_smelting(DFWorld*,int32_t,int32_t,int32_t);
DF_API int32_t DF_CALL df_queue_forging(DFWorld*,int32_t,int32_t,int32_t);
DF_API int32_t DF_CALL df_set_coal_deposit(DFWorld*,int32_t,int32_t,int32_t);
DF_API int32_t DF_CALL df_queue_masonry_kit(DFWorld*,int32_t,int32_t,int32_t);
/* Remaining evacuation path includes the current tile. Null/zero queries count; no partial copy. */
DF_API int32_t DF_CALL df_copy_evacuation_route(const DFWorld*,uint32_t,DFPoint*,int32_t);
DF_API int32_t DF_CALL df_copy_workshops(const DFWorld*,DFPoint*,int32_t);
typedef struct {uint32_t operations,regions_expanded,tiles_expanded,portals,required;} DFRouteStats;
DF_API int32_t DF_CALL df_plan_route(DFWorld*,DFPoint,DFPoint,uint32_t,DFPoint*,int32_t,DFRouteStats*);
DF_API int32_t DF_CALL df_connected(DFWorld*,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t);
DF_API int32_t DF_CALL df_cancel_mine(DFWorld*,int32_t,int32_t,int32_t);
DF_API int32_t DF_CALL df_copy_job_details(const DFWorld*,DFJobDetail*,int32_t);
/* Experimental isolated hydrology: requires zero population and no stockpiles. */
typedef struct {uint32_t enabled,volume,wet_cells,probes;uint64_t added,removed;} DFFluidStats;
DF_API int32_t DF_CALL df_enable_hydrology(DFWorld*);
/* Protected populated mode: occupied infrastructure cannot fully flood; farms stay dry. */
// Current-state flood diagnostics. Counts are snapshots, not cumulative events.
// endangered: living dwarves at depth >=5; submerged: living dwarves at depth 7.
typedef struct { uint32_t enabled,endangered,submerged,submerged_items,wet_farms,flooded_workshops,flooded_stockpiles; } DFFloodStats;
// Opt-in, irreversible. May upgrade protected mode; isolated mode cannot be upgraded.
// Initialize natural reservoirs in protected mode BEFORE enabling unrestricted mode.
DF_API int32_t DF_CALL df_enable_unrestricted_hydrology(DFWorld*);
DF_API int32_t DF_CALL df_get_flood_stats(const DFWorld*,DFFloodStats*);
DF_API int32_t DF_CALL df_enable_populated_hydrology(DFWorld*);
/* 0 removes, 1 source, 2 drain, 3 closed liquid barrier (dry tile), 4 one-unit lift pump. */
DF_API int32_t DF_CALL df_set_hydraulic_boundary(DFWorld*,int32_t,int32_t,int32_t,int32_t);
/* Tick-zero geological mode: fill floors of sealed cave components, accounted as initial water. */
DF_API int32_t DF_CALL df_seed_geological_reservoirs(DFWorld*);
DF_API int32_t DF_CALL df_get_hydraulic_boundary(const DFWorld*,int32_t,int32_t,int32_t);
DF_API int32_t DF_CALL df_add_water(DFWorld*,int32_t,int32_t,int32_t);
DF_API int32_t DF_CALL df_drain_water(DFWorld*,int32_t,int32_t,int32_t);
DF_API int32_t DF_CALL df_fluid_excavate(DFWorld*,int32_t,int32_t,int32_t);
DF_API int32_t DF_CALL df_get_fluid_stats(const DFWorld*,DFFluidStats*);
/* Experimental dry, isolated thermal mode. Requires isolated hydrology and no water. */
// In phase mode thermal energy includes sensible plus latent energy.
// Existing liquid ledgers include internal conversions; use DFPhaseStats for external flows.
typedef struct {uint32_t water,magma,steam,rock,latent;} DFPhaseTile;
typedef struct {uint32_t enabled,water,magma,steam,rock;uint64_t sensible,latent,water_added,water_removed,magma_added,magma_removed,evaporated,condensed;} DFPhaseStats;
DF_API int32_t DF_CALL df_copy_phase_layer(const DFWorld*,int32_t,DFPhaseTile*,int32_t);
DF_API int32_t DF_CALL df_get_phase_stats(const DFWorld*,DFPhaseStats*);
DF_API int32_t DF_CALL df_enable_vapor_transport(DFWorld*);
DF_API int32_t DF_CALL df_enable_populated_thermal(DFWorld*);
typedef struct { uint64_t temperature_damage, magma_damage, steam_damage, drowning_damage, actual_health_lost, thermal_deaths, magma_deaths, steam_deaths, drowning_deaths, mixed_deaths, evacuation_attempts, evacuation_steps, evacuation_failures, route_invalidations; } DFEnvironmentalStats;
typedef struct { uint64_t hits,health_lost,deaths,blocked; } DFStructuralImpact;
typedef struct { uint64_t health_lost, deaths; } DFBurialStats;
typedef struct { uint64_t recovered; uint32_t victim, worker, progress, reserved; } DFRescueStats;
DF_API int32_t DF_CALL df_enable_rescue(DFWorld* world);
DF_API int32_t DF_CALL df_enable_persistent_rescue(DFWorld*);
DF_API int32_t DF_CALL df_enable_adaptive_rescue(DFWorld*);
DF_API int32_t DF_CALL df_set_rescue_capacity(DFWorld*,uint32_t capacity);
DF_API int32_t DF_CALL df_enable_concurrent_rescue(DFWorld*);
typedef struct {uint32_t victim,worker,tile,progress;} DFNativeRescueReservation;
DF_API int32_t DF_CALL df_copy_rescue_reservations(const DFWorld*,DFNativeRescueReservation* out,int32_t capacity);
// FE-029: kind 1 emergency, 2 corridor, 3 general (first path tile).
// FE-031: complete ordered remaining route, query count with null output.
DF_API int32_t DF_CALL df_copy_access_path(const DFWorld*,int32_t kind,uint32_t victim,int32_t* out,int32_t capacity);
DF_API int32_t DF_CALL df_copy_access_reservations(const DFWorld*,int32_t kind,DFNativeRescueReservation* out,int32_t capacity);
DF_API int32_t DF_CALL df_get_concurrent_rescue_count(const DFWorld*,uint32_t*);
DF_API int32_t DF_CALL df_enable_rescue_pathfinding(DFWorld* world);
DF_API int32_t DF_CALL df_get_rescue_search_ops(const DFWorld* world,uint32_t* out);
DF_API int32_t DF_CALL df_get_rescue_stats(const DFWorld* world,DFRescueStats* out);
typedef struct { uint32_t id, buried; int32_t x,y,z,health; } DFBurialWorker;
DF_API int32_t DF_CALL df_enable_burial_survival(DFWorld* world);
DF_API int32_t DF_CALL df_get_burial_stats(const DFWorld* world,DFBurialStats* out);
DF_API int32_t DF_CALL df_get_burial_worker(const DFWorld* world,uint32_t id,DFBurialWorker* out);
DF_API int32_t DF_CALL df_enable_burial(DFWorld* world);
DF_API int32_t DF_CALL df_get_buried_count(const DFWorld* world,uint32_t* out);
DF_API int32_t DF_CALL df_enable_structural_cooldown(DFWorld* world);
DF_API int32_t DF_CALL df_enable_localized_structural(DFWorld* world);
DF_API int32_t DF_CALL df_get_deferred_collapse(const DFWorld* world,uint32_t* out);
DF_API int32_t DF_CALL df_enable_structural_evacuation(DFWorld* world);
DF_API int32_t DF_CALL df_get_structural_escapes(const DFWorld* world,uint64_t* out);
DF_API int32_t DF_CALL df_enable_populated_structural(DFWorld*);
DF_API int32_t DF_CALL df_get_structural_impact(const DFWorld*,DFStructuralImpact*);
typedef struct { uint32_t enabled,supported,unsupported,reserved; uint64_t displacements; } DFStructuralStats;
typedef struct { uint32_t enabled,stage,operations,cursor,frontier; } DFStructuralSchedule;
DF_API int32_t DF_CALL df_enable_incremental_structural(DFWorld*);
DF_API int32_t DF_CALL df_get_structural_schedule(const DFWorld*,DFStructuralSchedule*);
DF_API int32_t DF_CALL df_enable_structural(DFWorld*);
DF_API int32_t DF_CALL df_get_structural_stats(const DFWorld*,DFStructuralStats*);
DF_API int32_t DF_CALL df_enable_nutrition_recovery(DFWorld*);
DF_API int32_t DF_CALL df_enable_environmental_telemetry(DFWorld*);
DF_API int32_t DF_CALL df_get_environmental_stats(const DFWorld*, DFEnvironmentalStats*);
DF_API int32_t DF_CALL df_enable_safe_thermal_routes(DFWorld*);
DF_API int32_t DF_CALL df_enable_thermal_hazards(DFWorld*);
DF_API int32_t DF_CALL df_enable_phases(DFWorld*);
DF_API int32_t DF_CALL df_get_phase_tile(const DFWorld*,int32_t,int32_t,int32_t,DFPhaseTile*);
typedef struct {uint32_t energy,temperature,magma;} DFThermalTile;
typedef struct {uint32_t enabled,probes,active_cells,magma_volume;uint64_t energy,energy_added,energy_removed,magma_added,magma_removed;} DFThermalStats;
DF_API int32_t DF_CALL df_enable_thermal(DFWorld*);
DF_API int32_t DF_CALL df_add_heat(DFWorld*,int32_t,int32_t,int32_t);
DF_API int32_t DF_CALL df_remove_heat(DFWorld*,int32_t,int32_t,int32_t);
DF_API int32_t DF_CALL df_add_magma(DFWorld*,int32_t,int32_t,int32_t);
DF_API int32_t DF_CALL df_drain_magma(DFWorld*,int32_t,int32_t,int32_t);
DF_API int32_t DF_CALL df_get_thermal_tile(const DFWorld*,int32_t,int32_t,int32_t,DFThermalTile*);
DF_API int32_t DF_CALL df_copy_thermal_layer(const DFWorld*,int32_t,DFThermalTile*,int32_t);
DF_API int32_t DF_CALL df_get_thermal_stats(const DFWorld*,DFThermalStats*);
// Feature226: opt-in atomic wall blueprints, strict repair mode at tick zero.
// Target/staging arrays contain linear tile indices (x + width*(y + height*z)).
// 1..32 pairs, 0..64 dependency IDs. Output ID is unchanged on failure.
// Lifecycle states: 0 draft, 1 active, 2 completed, 3 cancelled.
// Activate only the highest-priority ready draft (ties: lowest ID).
// Complete requires all member recipes physically live; cancel rejects any live member.
// Info: exactly 7 uint32 words [id,priority,state,members,live,deps,ready].
// Live is current physically live members for draft/active, historical total
// for completed, zero for cancelled. Ready is dependency readiness, not rank.
// Copy calls return required count for null output and capacity zero; an
// insufficient buffer rejects without writing. Membership kind 0 targets,
// 1 dependency IDs, sorted ascending. Terminal project records are retained.
DF_API int32_t DF_CALL df_enable_construction_projects(DFWorld*);
DF_API int32_t DF_CALL df_get_construction_projects_enabled(const DFWorld*);
DF_API int32_t DF_CALL df_designate_construction_blueprint(DFWorld*,uint32_t,const uint32_t*,const uint32_t*,int32_t,const uint32_t*,int32_t,uint32_t*);
DF_API int32_t DF_CALL df_activate_construction_project(DFWorld*,uint32_t);
DF_API int32_t DF_CALL df_complete_construction_project(DFWorld*,uint32_t);
DF_API int32_t DF_CALL df_cancel_construction_project(DFWorld*,uint32_t);
DF_API int32_t DF_CALL df_copy_construction_projects(const DFWorld*,uint32_t*,int32_t);
DF_API int32_t DF_CALL df_copy_construction_project_info(const DFWorld*,uint32_t,uint32_t*,int32_t);
DF_API int32_t DF_CALL df_copy_construction_project_members(const DFWorld*,uint32_t,int32_t,uint32_t*,int32_t);
// Feature227: typed atomic blueprints. Each recipe is 7 wall, 8 up stair,
// 9 down stair, 10 both stairs, 11 floor, 12 platform, 13 one-cell bridge,
// or 14 support column. Each target must have an independently valid staging
// face and physical support at admission. Planned bridge spans are excluded.
// Same counts, limits and rejection contract as the wall-only function.
// Recipes are returned in the same order as membership kind 0 (target IDs).
// Estimate returns 2 words: total original masonry kits and nominal work
// ticks (sum, not elapsed time); unchanged by completion, cancellation or
// disaster. Not remaining work, material availability or an ETA.
DF_API int32_t DF_CALL df_designate_typed_construction_blueprint(DFWorld*,uint32_t,const uint32_t*,const uint32_t*,const uint32_t*,int32_t,const uint32_t*,int32_t,uint32_t*);
DF_API int32_t DF_CALL df_copy_construction_project_recipes(const DFWorld*,uint32_t,uint32_t*,int32_t);
DF_API int32_t DF_CALL df_copy_construction_project_estimate(const DFWorld*,uint32_t,uint32_t*,int32_t);
// Feature228: shared staging and automatic scheduling, opt-in at tick zero
// after enabling construction projects (empty registry). Serialized access.
// Return codes: 0 success for mutation; -1 malformed arguments; -2 state or
// semantic rejection; -3 operational failure. ID output unchanged on failure.
// Enqueue uses typed blueprint arrays, 1..32 members, 0..64 dependencies;
// stage-stage overlap between projects is legal, target overlap is not.
// Cancel uses project ID. Migration uses a leased request ID of a completed
// project and replacement linear tile index; it is explicit, not automatic.
// Configure period 1..1024, 1 <= initial <= ceiling <= 134217728; (0,0,0)
// disables cadence AND lifecycle. Same policy is idempotent, other changes
// reset epoch to current tick and credit to initial. Lifecycle 0/1 is separate,
// enabling requires nonzero cadence. Credit is logical work, not time.
// Copy calls: null output and capacity zero return required count; short or
// malformed buffers are rejected without writes. Policy always available:
// 8 words [shared_enabled,epoch,period,initial,ceiling,credit,lifecycle,tick].
// Request list is ascending ID; project=0 means all requests. Request info:
// 7 words [id,project,target,stage,recipe,priority,state]; state 0 queued,
// 1 leased, 2 completed/released, 3 cancelled. History is retained; a
// completed migration keeps the original request stage, not its new physical site.
// No transient continuation, pointers or derived counters are exported.
DF_API int32_t DF_CALL df_enable_shared_staging(DFWorld*);
DF_API int32_t DF_CALL df_enqueue_shared_group(DFWorld*,uint32_t,const uint32_t*,const uint32_t*,const uint32_t*,int32_t,const uint32_t*,int32_t,uint32_t*);
DF_API int32_t DF_CALL df_cancel_shared_group(DFWorld*,uint32_t);
DF_API int32_t DF_CALL df_migrate_completed_shared_staging(DFWorld*,uint32_t,uint32_t);
DF_API int32_t DF_CALL df_configure_automatic_shared_scheduler(DFWorld*,uint32_t,uint32_t,uint32_t);
DF_API int32_t DF_CALL df_configure_automatic_shared_lifecycle(DFWorld*,uint32_t);
DF_API int32_t DF_CALL df_copy_automatic_shared_policy(const DFWorld*,uint32_t*,int32_t);
DF_API int32_t DF_CALL df_copy_shared_requests(const DFWorld*,uint32_t,uint32_t*,int32_t);
DF_API int32_t DF_CALL df_copy_shared_request_info(const DFWorld*,uint32_t,uint32_t*,int32_t);
#ifdef __cplusplus
}
#endif
