// Public API timing only; no direct engine source inclusion or staged worker relocation.
#include "fortress.h"
#include <chrono>
#include <iostream>
#include <vector>
#include <memory>
#include <cstdlib>
#include <cstdint>
using Clock=std::chrono::steady_clock;
using World=std::unique_ptr<DFWorld,decltype(&df_destroy)>;
#define CHECK(x) do{if(!(x)){std::cerr<<__LINE__<<": "<<#x<<std::endl;return 1;}}while(0)
static bool modes(DFWorld* n){return !df_enable_populated_structural(n)&&!df_enable_incremental_structural(n)&&!df_enable_localized_structural(n)&&!df_enable_structural_cooldown(n)&&!df_enable_burial(n)&&!df_enable_burial_survival(n)&&!df_enable_rescue(n)&&!df_enable_rescue_pathfinding(n)&&!df_enable_concurrent_rescue(n)&&!df_enable_persistent_rescue(n)&&!df_enable_adaptive_rescue(n)&&!df_enable_structural_evacuation(n)&&!df_enable_structural_hauling(n)&&!df_enable_structural_nutrition(n)&&!df_enable_destructible_stockpiles(n)&&!df_enable_dynamic_construction_staging(n)&&!df_enable_resilient_logistics(n)&&!df_enable_logistics_audit(n)&&!df_enable_surface_navigation(n)&&!df_enable_surface_gravity(n)&&!df_enable_foundation_support(n)&&!df_enable_support_graph(n)&&!df_enable_structural_debris(n)&&!df_enable_surface_debris(n)&&!df_enable_debris_impact(n)&&!df_enable_built_kit_provenance(n)&&!df_enable_staircase_support(n)&&!df_enable_unrestricted_hydrology(n)&&!df_enable_flooded_debris_impact(n)&&!df_enable_hydraulic_debris_burial(n)&&!df_enable_extended_hydraulic_displacement(n)&&!df_enable_emergency_access(n)&&!df_enable_corridor_access(n)&&!df_enable_general_access(n)&&!df_enable_cost_aware_access(n)&&!df_enable_persistent_access(n)&&!df_enable_dynamic_access(n)&&!df_enable_fair_access(n)&&!df_enable_durable_access(n)&&!df_enable_immediate_access(n)&&!df_enable_managed_access(n)&&!df_enable_cooled_access(n)&&!df_enable_adaptive_access(n)&&!df_enable_reactive_access(n)&&!df_enable_precise_access(n)&&!df_enable_vertical_access(n)&&!df_enable_stacked_access(n)&&!df_enable_mixed_level_access(n)&&!df_enable_extended_approach(n)&&!df_enable_complete_prefix_access(n)&&!df_enable_indexed_prefix_access(n)&&!df_enable_stair_reconstruction(n)&&!df_enable_reconstruction_policy(n)&&!df_enable_general_reconstruction(n);}
static bool thermal_modes(DFWorld* n){if(!modes(n)){std::cerr<<"base modes failed\n";return false;}
if(int rc=df_enable_structural_history(n)){std::cerr<<"df_enable_structural_history rc="<<rc<<"\n";return false;}
if(int rc=df_enable_scheduled_demolition(n)){std::cerr<<"df_enable_scheduled_demolition rc="<<rc<<"\n";return false;}
if(int rc=df_enable_resilient_demolition(n)){std::cerr<<"df_enable_resilient_demolition rc="<<rc<<"\n";return false;}
if(int rc=df_enable_demolition_evacuation(n)){std::cerr<<"df_enable_demolition_evacuation rc="<<rc<<"\n";return false;}
if(int rc=df_enable_region_evacuation(n)){std::cerr<<"df_enable_region_evacuation rc="<<rc<<"\n";return false;}
if(int rc=df_enable_operational_demolition(n)){std::cerr<<"df_enable_operational_demolition rc="<<rc<<"\n";return false;}
if(int rc=df_enable_production_demolition(n)){std::cerr<<"df_enable_production_demolition rc="<<rc<<"\n";return false;}
if(int rc=df_enable_egress_demolition(n)){std::cerr<<"df_enable_egress_demolition rc="<<rc<<"\n";return false;}
if(int rc=df_enable_fatal_recovery(n)){std::cerr<<"df_enable_fatal_recovery rc="<<rc<<"\n";return false;}
if(int rc=df_enable_hazard_evacuation(n)){std::cerr<<"df_enable_hazard_evacuation rc="<<rc<<"\n";return false;}
if(int rc=df_enable_impact_recovery(n)){std::cerr<<"df_enable_impact_recovery rc="<<rc<<"\n";return false;}
if(int rc=df_enable_scheduling_closure(n)){std::cerr<<"df_enable_scheduling_closure rc="<<rc<<"\n";return false;}
if(int rc=df_enable_structural_thermal(n)){std::cerr<<"df_enable_structural_thermal rc="<<rc<<"\n";return false;}
if(int rc=df_enable_structural_phases(n)){std::cerr<<"df_enable_structural_phases rc="<<rc<<"\n";return false;}
if(int rc=df_enable_structural_magma(n)){std::cerr<<"df_enable_structural_magma rc="<<rc<<"\n";return false;}
if(int rc=df_enable_structural_strength(n)){std::cerr<<"df_enable_structural_strength rc="<<rc<<"\n";return false;}
if(int rc=df_enable_item_enthalpy(n)){std::cerr<<"df_enable_item_enthalpy rc="<<rc<<"\n";return false;}
return true;}


int main(int argc,char** argv){
 CHECK(argc==2); int side=std::atoi(argv[1]); CHECK(side==64||side==128||side==256);
 DFConfig c{side,side,side/4,side==256?1000:side==128?100:25,42};
 auto start=Clock::now(); auto phase=[&](const char* name){auto now=Clock::now(); std::cout<<name<<","<<std::chrono::duration<double,std::milli>(now-start).count()<<std::endl; start=now;};
 std::cout<<"cells,"<<size_t(c.width)*c.height*c.levels<<"\nphase,ms"<<std::endl;
 World w(df_create(&c),df_destroy); CHECK(w);phase("create"); CHECK(thermal_modes(w.get()));phase("activate");
 int z=c.levels/2-1,x=c.width-4,y=c.height-4;
 CHECK(!df_fluid_excavate(w.get(),x-1,y,z)&&!df_fluid_excavate(w.get(),x+1,y,z));phase("prepare");
 uint32_t n=0;CHECK(!df_save_size(w.get(),&n));phase("save_size"); std::cout<<"checkpoint_bytes,"<<n<<std::endl;
 std::vector<uint8_t> b(n);phase("allocate_output");CHECK(!df_save(w.get(),b.data(),n));phase("save");
 w.reset();phase("destroy_original");
 World restored(df_load(b.data(),n),df_destroy);CHECK(restored);phase("load");
 uint32_t m=0;CHECK(!df_save_size(restored.get(),&m)&&m==n);phase("restored_save_size");
 std::vector<uint8_t> out(m);CHECK(!df_save(restored.get(),out.data(),m));phase("restored_save");CHECK(out==b);phase("compare");CHECK(!df_audit_logistics(restored.get()));phase("audit");
 std::cout<<"PASS canonical public API roundtrip"<<std::endl;return 0;
}
