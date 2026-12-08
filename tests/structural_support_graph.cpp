#define main previous_main
#include "structural_hauling.cpp"
#undef main
static int graph_case(bool wet){
 DFConfig c{8,8,8,1,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();auto initial=snap(n);CHECK(!df_journal_begin(n));int z=n->dwarves[0].z;CHECK(!df_set_stairs(n,0,0,z)&&!df_set_stairs(n,0,0,z+1));
 CHECK(!df_enable_populated_structural(n)&&!df_enable_incremental_structural(n)&&!df_enable_structural_evacuation(n)&&!df_enable_structural_hauling(n)&&!df_enable_structural_nutrition(n)&&!df_enable_destructible_stockpiles(n)&&!df_enable_dynamic_construction_staging(n)&&!df_enable_resilient_logistics(n)&&!df_enable_logistics_audit(n)&&!df_enable_surface_navigation(n)&&!df_enable_surface_gravity(n)&&!df_enable_foundation_support(n)&&!df_enable_support_graph(n));
 if(wet)CHECK(!df_enable_unrestricted_hydrology(n));CHECK(!df_place_wall(n,1,0,z));CHECK(!df_place_wall(n,2,1,z));CHECK(!df_place_wall(n,3,1,z));
 CHECK(!df_designate_structural_infrastructure(n,2,0,z,2,4));CHECK(!df_supply_structural_item(n,4,0,1,z));
 for(int t=0;t<200&&n->items[0].state!=4;++t){CHECK(!df_step(n,1));CHECK(!df_audit_logistics(n));}CHECK(n->items[0].state==4);
 // Horizontal solid dependency retains connectivity after direct support is removed.
 CHECK(!df_fluid_excavate(n,2,0,z-1));CHECK(df_get_foundation_support(n,2,0,z)==1);CHECK(!n->destroyedColumns.count(n->index(2,0,z)));
 CHECK(!df_designate_structural_infrastructure(n,2,0,z+1,1,2));CHECK(!df_supply_structural_item(n,4,0,1,z));
 for(int t=0;t<200&&n->items[1].state!=4;++t){CHECK(!df_step(n,1));CHECK(!df_audit_logistics(n));}CHECK(n->items[1].state==4);
 // Adjacent platform can use the completed platform as its sole anchor.
 CHECK(!df_designate_structural_infrastructure(n,3,0,z+1,4,2));CHECK(!df_supply_structural_item(n,4,0,1,z));
 for(int t=0;t<200&&n->items[2].state!=4;++t){CHECK(!df_step(n,1));CHECK(!df_audit_logistics(n));}CHECK(n->items[2].state==4);
 auto cp=snap(n);World loaded(df_load(cp.data(),cp.size()),df_destroy);CHECK(loaded&&snap(loaded.get())==cp&&loaded->graphSupport);
 if(wet){for(int i=0;i<7;++i)CHECK(!df_add_water(n,4,0,z));}CHECK(!df_fluid_excavate(n,2,0,z));int k=0;CHECK(df_get_structural_infrastructure(n,2,0,z,&k)==3&&k==4);CHECK(n->destroyedColumns.count(n->index(2,0,z)));CHECK(n->destroyedSurfaces.count(n->index(2,0,z+1))&&n->destroyedSurfaces.count(n->index(3,0,z+1)));CHECK(!df_audit_logistics(n));
 if(wet){CHECK(!df_step(n,1));uint64_t water=0;for(size_t i=0;i<n->tiles.size();++i){CHECK(!n->solid(i)||!n->tiles[i].water);water+=n->tiles[i].water;}CHECK(water==7&&n->fluidVolume==7);}cp=snap(n);auto bad=cp;for(int i=0;i<4;++i)bad[16+i]=255;auto sum=checksum(bad.data(),bad.size()-4);for(int i=0;i<4;++i)bad[bad.size()-4+i]=uint8_t(sum>>(8*i));CHECK(!df_load(bad.data(),bad.size()));World loaded2(df_load(cp.data(),cp.size()),df_destroy);CHECK(loaded2&&snap(loaded2.get())==cp);std::vector<DFCommand> j(df_journal_count(n));CHECK(df_journal_copy(n,j.data(),j.size())==int(j.size()));World replay(df_replay(initial.data(),initial.size(),j.data(),j.size(),n->s.tick),df_destroy);CHECK(replay&&snap(replay.get())==cp);std::cout<<(wet?"wet ":"dry ")<<"horizontal dependency, column provenance, cascading platforms, checkpoint/replay PASS ticks="<<n->s.tick<<'\n';return 0;
}
int main(){if(graph_case(false))return 1;return graph_case(true);}
