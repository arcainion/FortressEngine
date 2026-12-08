#include <chrono>
#define main previous_main
#include "structural_hauling.cpp"
#undef main
static int graph_case(bool wet){
 DFConfig c{8,8,8,1,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();auto initial=snap(n);CHECK(!df_journal_begin(n));int z=n->dwarves[0].z;CHECK(!df_set_stairs(n,0,0,z)&&!df_set_stairs(n,0,0,z+1));
 CHECK(!df_enable_populated_structural(n)&&!df_enable_incremental_structural(n)&&!df_enable_structural_evacuation(n)&&!df_enable_structural_hauling(n)&&!df_enable_structural_nutrition(n)&&!df_enable_destructible_stockpiles(n)&&!df_enable_dynamic_construction_staging(n)&&!df_enable_resilient_logistics(n)&&!df_enable_logistics_audit(n)&&!df_enable_surface_navigation(n)&&!df_enable_surface_gravity(n)&&!df_enable_foundation_support(n)&&!df_enable_support_graph(n));
 if(wet)CHECK(!df_enable_unrestricted_hydrology(n));CHECK(!df_place_wall(n,1,0,z));CHECK(!df_place_wall(n,2,1,z));CHECK(!df_place_wall(n,3,1,z));
 CHECK(!df_designate_structural_infrastructure(n,2,0,z,2,4));CHECK(!df_supply_structural_item(n,4,0,1,z));
 for(int t=0;t<200&&n->items[0].state!=4;++t){CHECK(!df_step(n,1));CHECK(!df_audit_logistics(n));}CHECK(n->items[0].state==4);uint32_t built=0,lost=0;CHECK(!df_get_column_kit_accounting(n,&built,&lost)&&built==1&&lost==0);
 // Horizontal solid dependency retains connectivity after direct support is removed.
 CHECK(!df_fluid_excavate(n,2,0,z-1));CHECK(df_get_foundation_support(n,2,0,z)==1);CHECK(!n->destroyedColumns.count(n->index(2,0,z)));
 CHECK(!df_designate_structural_infrastructure(n,2,0,z+1,1,2));CHECK(!df_supply_structural_item(n,4,0,1,z));
 for(int t=0;t<200&&n->items[1].state!=4;++t){CHECK(!df_step(n,1));CHECK(!df_audit_logistics(n));}CHECK(n->items[1].state==4);
 // Adjacent platform can use the completed platform as its sole anchor.
 CHECK(!df_designate_structural_infrastructure(n,3,0,z+1,4,2));CHECK(!df_supply_structural_item(n,4,0,1,z));
 for(int t=0;t<200&&n->items[2].state!=4;++t){CHECK(!df_step(n,1));CHECK(!df_audit_logistics(n));}CHECK(n->items[2].state==4);
 // A reachable staging tile is insufficient when the proposed surface has no anchor.
 int unsupported=-1,stage=-1,dir=0;for(int y=0;y<8&&unsupported<0;++y)for(int x=0;x<8&&unsupported<0;++x){int a=n->index(x,y,z);if(!n->pass(a)||n->tiles[a].stairs||n->construction_owned(a)||n->structuralStockpiles.count(a)||!n->solid(n->neighbors(a)[4])||x<4)continue;auto ns=n->neighbors(a);for(int k=0;k<4;++k){int b=ns[k];if(!n->walkable(b)||n->tiles[b].stairs||n->structuralStockpiles.count(b)||n->construction_owned(b)||!n->connected(n->index(n->dwarves[0].x,n->dwarves[0].y,n->dwarves[0].z),b))continue;unsupported=a;stage=b;dir=k+1;break;}}CHECK(unsupported>=0);auto u=n->pos(unsupported);CHECK(!df_fluid_excavate(n,u[0],u[1],u[2]-1));CHECK(n->walkable(stage)&&!n->infrastructure_supported(unsupported,12));auto preReject=snap(n);CHECK(df_designate_structural_infrastructure(n,u[0],u[1],u[2],dir,2)==-2);CHECK(snap(n)==preReject);
 auto cp=snap(n);World loaded(df_load(cp.data(),cp.size()),df_destroy);CHECK(loaded&&snap(loaded.get())==cp&&loaded->graphSupport);
 CHECK(!df_designate_structural_stockpile(n,0,2,z));CHECK(!df_supply_structural_item(n,7,2,0,z+1));auto uid=n->items[3].uid;int top=n->index(2,0,z+1);CHECK(n->items[3].tile==top);for(int t=0;t<200&&n->items[3].state!=2;++t){CHECK(!df_step(n,1));CHECK(!df_audit_logistics(n));}CHECK(n->items[3].state==2&&n->items[3].tile==top);auto hp=n->dwarves[0].health;if(wet){for(int i=0;i<7;++i)CHECK(!df_add_water(n,4,0,z));}CHECK(!df_fluid_excavate(n,1,0,z));CHECK(n->solid(n->index(2,0,z)));CHECK(!df_fluid_excavate(n,2,1,z));CHECK(!n->solid(n->index(2,0,z)));int k=0;CHECK(df_get_structural_infrastructure(n,2,0,z,&k)==3&&k==4);CHECK(n->destroyedColumns.count(n->index(2,0,z)));CHECK(!df_get_column_kit_accounting(n,&built,&lost)&&built==1&&lost==1);CHECK(n->destroyedSurfaces.count(n->index(2,0,z+1))&&n->destroyedSurfaces.count(n->index(3,0,z+1)));CHECK(!df_audit_logistics(n));
 CHECK(!df_step(n,1));CHECK(n->items[3].uid==uid&&n->items[3].state==0&&n->items[3].tile!=top&&n->pos(n->items[3].tile)[2]<z+1);CHECK(n->dwarves[0].z<z+1&&n->dwarves[0].health<hp&&n->hauling[0]<0);CHECK(!df_audit_logistics(n));if(wet){uint64_t water=0;for(size_t i=0;i<n->tiles.size();++i){CHECK(!n->solid(i)||!n->tiles[i].water);water+=n->tiles[i].water;}CHECK(water==7&&n->fluidVolume==7);}cp=snap(n);auto bad=cp;for(int i=0;i<4;++i)bad[16+i]=255;auto sum=checksum(bad.data(),bad.size()-4);for(int i=0;i<4;++i)bad[bad.size()-4+i]=uint8_t(sum>>(8*i));CHECK(!df_load(bad.data(),bad.size()));World loaded2(df_load(cp.data(),cp.size()),df_destroy);CHECK(loaded2&&snap(loaded2.get())==cp);CHECK(!df_get_column_kit_accounting(loaded2.get(),&built,&lost)&&built==1&&lost==1);std::vector<DFCommand> j(df_journal_count(n));CHECK(df_journal_copy(n,j.data(),j.size())==int(j.size()));World replay(df_replay(initial.data(),initial.size(),j.data(),j.size(),n->s.tick),df_destroy);CHECK(replay&&snap(replay.get())==cp);
 // Isolated fixture on the restored copy: remove only destruction markers to exercise
 // the raw cyclic reachability predicate on two adjacent, unanchored surfaces.
 loaded2->destroyedSurfaces.clear();CHECK(!loaded2->infrastructure_supported(loaded2->index(2,0,z+1),12)&&!loaded2->infrastructure_supported(loaded2->index(3,0,z+1),12));
 std::cout<<(wet?"wet ":"dry ")<<"physical column removal, worker and original item fall, cascading platforms, checkpoint/replay PASS ticks="<<n->s.tick<<'\n';return 0;
}


static int cache_case(){
 DFConfig c{32,32,8,1,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();auto initial=snap(n);CHECK(!df_journal_begin(n));
 CHECK(!df_enable_populated_structural(n)&&!df_enable_incremental_structural(n)&&!df_enable_structural_evacuation(n)&&!df_enable_structural_hauling(n)&&!df_enable_structural_nutrition(n)&&!df_enable_destructible_stockpiles(n)&&!df_enable_dynamic_construction_staging(n)&&!df_enable_resilient_logistics(n)&&!df_enable_logistics_audit(n)&&!df_enable_surface_navigation(n)&&!df_enable_surface_gravity(n)&&!df_enable_foundation_support(n)&&!df_enable_support_graph(n));
 int z=n->dwarves[0].z;int a=n->index(2,2,z),b=n->index(20,20,z);CHECK(n->pass(a)&&n->pass(b));CHECK(!df_place_wall(n,2,2,z)&&!df_place_wall(n,20,20,z));
 CHECK(n->graph_grounded(a)&&n->graph_grounded(b));auto hits=n->groundCacheHits;CHECK(n->graph_grounded(a)&&n->groundCacheHits==hits+1);
 CHECK(!df_fluid_excavate(n,2,2,z));auto invalid=n->groundCacheInvalidations;CHECK(!n->graph_grounded(a));CHECK(n->groundCacheInvalidations>invalid);hits=n->groundCacheHits;CHECK(n->graph_grounded(b)&&n->groundCacheHits==hits+1);
 CHECK(!df_place_wall(n,2,2,z));CHECK(n->graph_grounded(a));
 // A negative search observes the empty frontier in a different chunk.
 int f=n->index(15,4,z+1),anchor=n->index(16,4,z+1);CHECK(n->pass(f)&&n->pass(anchor)&&n->pass(anchor-1024)&&n->pass(f-1024));
 CHECK(!df_place_wall(n,15,4,z+1));CHECK(!n->graph_grounded(f));hits=n->groundCacheHits;CHECK(!n->graph_grounded(f)&&n->groundCacheHits==hits+1);
 CHECK(!df_place_wall(n,16,4,z));CHECK(!df_place_wall(n,16,4,z+1));CHECK(n->graph_grounded(f)&&n->graph_grounded_reference(f));
 CHECK(!df_fluid_excavate(n,16,4,z+1));CHECK(!n->graph_grounded(f)&&!n->graph_grounded_reference(f));
 auto noCacheState=snap(n);for(int i=0;i<100;++i)CHECK(n->graph_grounded(b));CHECK(snap(n)==noCacheState);
 for(int cycle=0;cycle<8;++cycle){CHECK(!df_fluid_excavate(n,2,2,z));CHECK(!n->graph_grounded(a));CHECK(!df_place_wall(n,2,2,z));CHECK(n->graph_grounded(a));for(int y=0;y<32;y+=3)for(int x=0;x<32;x+=3)for(int k=0;k<8;++k){int t=n->index(x,y,k);CHECK(n->graph_grounded(t)==n->graph_grounded_reference(t));}CHECK(!df_audit_logistics(n));CHECK(n->groundCache.size()<=256);}
 auto cp=snap(n);World loaded(df_load(cp.data(),cp.size()),df_destroy);CHECK(loaded&&snap(loaded.get())==cp);std::vector<DFCommand> j(df_journal_count(n));CHECK(df_journal_copy(n,j.data(),j.size())==int(j.size()));World replay(df_replay(initial.data(),initial.size(),j.data(),j.size(),n->s.tick),df_destroy);CHECK(replay&&snap(replay.get())==cp);
 std::cout<<"localized cache hits="<<n->groundCacheHits<<" misses="<<n->groundCacheMisses<<" invalidations="<<n->groundCacheInvalidations<<" reference, checkpoint/replay PASS\n";return 0;
}
static int graph_industrial_case(){
 DFConfig c{8,8,8,1,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();auto initial=snap(n);CHECK(!df_journal_begin(n));int z=n->dwarves[0].z;CHECK(!df_set_stairs(n,0,0,z)&&!df_set_stairs(n,0,0,z+1));
 CHECK(!df_enable_populated_structural(n)&&!df_enable_incremental_structural(n)&&!df_enable_localized_structural(n)&&!df_enable_structural_cooldown(n)&&!df_enable_burial(n)&&!df_enable_burial_survival(n)&&!df_enable_structural_evacuation(n)&&!df_enable_structural_hauling(n)&&!df_enable_structural_nutrition(n)&&!df_enable_destructible_stockpiles(n)&&!df_enable_dynamic_construction_staging(n)&&!df_enable_resilient_logistics(n)&&!df_enable_logistics_audit(n)&&!df_enable_surface_navigation(n)&&!df_enable_surface_gravity(n)&&!df_enable_foundation_support(n)&&!df_enable_support_graph(n)&&!df_enable_unrestricted_hydrology(n));
 CHECK(!df_place_wall(n,1,0,z)&&!df_place_wall(n,2,1,z)&&!df_place_wall(n,3,1,z));
 CHECK(!df_designate_structural_infrastructure(n,2,0,z,2,4)&&!df_supply_structural_item(n,4,0,1,z));
 for(int t=0;t<200&&n->items[0].state!=4;++t){CHECK(!df_step(n,1)&&!df_audit_logistics(n));}CHECK(n->items[0].state==4);
 CHECK(!df_fluid_excavate(n,2,0,z-1));CHECK(n->graph_grounded(n->index(2,0,z)));
 CHECK(!df_designate_structural_infrastructure(n,2,0,z+1,1,2)&&!df_supply_structural_item(n,4,0,1,z));
 for(int t=0;t<200&&n->items[1].state!=4;++t){CHECK(!df_step(n,1)&&!df_audit_logistics(n));}CHECK(n->items[1].state==4);
 int ws=n->index(0,3,z),top=n->index(2,0,z+1);CHECK(!df_designate_structural_workshop(n,6,0,3,z)&&!df_queue_structural_recipe(n,0,3,z,1));
 CHECK(!df_supply_structural_item(n,3,0,2,z)&&!df_supply_structural_item(n,3,1,2,z)&&!df_supply_structural_item(n,6,2,0,z+1));
 std::vector<int> uids;for(int id=2;id<=4;++id)uids.push_back(n->items[id].uid);
 for(int t=0;t<100&&n->smeltHeld.count(ws)!=2;++t)CHECK(!df_step(n,1));CHECK(n->smeltHeld.count(ws)==2&&n->items[4].state==13&&n->items[4].tile==top);
 // Remove the final foundation connection; the physical column disappears and the held bar falls.
 CHECK(!df_fluid_excavate(n,1,0,z));CHECK(n->solid(n->index(2,0,z)));CHECK(!df_fluid_excavate(n,2,1,z));CHECK(!n->solid(n->index(2,0,z))&&n->destroyedSurfaces.count(top));
 int land=n->gravity_landing(top);CHECK(land!=top&&n->pos(land)[2]==z-1);auto l=n->pos(land);
 for(int k=0;k<7;++k)CHECK(!df_add_water(n,l[0],l[1],l[2]));CHECK(!df_step(n,1)&&!df_audit_logistics(n));CHECK(n->items[4].uid==uids[2]&&n->items[4].tile==land&&n->items[4].state==0&&n->tiles[land].water==7);
 for(int k=0;k<7;++k)CHECK(!df_drain_water(n,l[0],l[1],l[2]));
 CHECK(!df_enable_rescue(n)&&!df_enable_rescue_pathfinding(n)&&!df_enable_concurrent_rescue(n)&&!df_enable_persistent_rescue(n));
 // Construct a separate adjacent access route rather than overwriting destroyed construction targets.
 CHECK(!df_fluid_excavate(n,1,0,z-1));CHECK(!df_set_stairs(n,1,0,z)&&!df_set_stairs(n,1,0,z-1));CHECK(n->connected(ws,land));
 for(int t=0;t<600&&n->structuralWorkshops.at(ws).orders;++t){CHECK(!df_step(n,1)&&!df_audit_logistics(n));}CHECK(!n->structuralWorkshops.at(ws).orders&&n->items.size()==6);
 for(int id=2;id<=4;++id)CHECK(n->items[id].uid==uids[id-2]&&n->items[id].state==4);CHECK(n->items[5].type==4&&n->items[5].tile==ws&&n->items[5].state==0);
 CHECK(n->fluidVolume==0&&n->waterAdded==7&&n->waterRemoved==7);uint32_t built=0,lost=0;CHECK(!df_get_column_kit_accounting(n,&built,&lost)&&built==1&&lost==1);
 auto cp=snap(n);World loaded(df_load(cp.data(),cp.size()),df_destroy);CHECK(loaded&&snap(loaded.get())==cp);std::vector<DFCommand> j(df_journal_count(n));CHECK(df_journal_copy(n,j.data(),j.size())==int(j.size()));World replay(df_replay(initial.data(),initial.size(),j.data(),j.size(),n->s.tick),df_destroy);CHECK(replay&&snap(replay.get())==cp);
 std::cout<<"physical graph column failure, flooded held input recovered, original three inputs consumed, one kit produced, column record accounting and replay PASS ticks="<<n->s.tick<<"\n";return 0;
}
static int local_navigation_case(){
 DFConfig c{32,32,32,1,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();auto initial=snap(n);CHECK(!df_journal_begin(n));
 CHECK(!df_enable_populated_structural(n)&&!df_enable_incremental_structural(n)&&!df_enable_structural_evacuation(n)&&!df_enable_structural_hauling(n)&&!df_enable_structural_nutrition(n)&&!df_enable_destructible_stockpiles(n)&&!df_enable_dynamic_construction_staging(n)&&!df_enable_resilient_logistics(n)&&!df_enable_logistics_audit(n)&&!df_enable_surface_navigation(n)&&!df_enable_surface_gravity(n)&&!df_enable_foundation_support(n)&&!df_enable_support_graph(n));
 int z=16,a=n->index(2,2,z),b=n->index(20,20,z);CHECK(n->walkable(a)&&n->walkable(b));n->ensure_connectivity();auto before=n->graph.chunks_rebuilt;CHECK(!df_fluid_excavate(n,2,2,z-1));CHECK(!n->walkable(a));n->ensure_connectivity();CHECK(n->graph.chunks_rebuilt-before==2);CHECK(n->local[a]==INT32_MIN&&n->local[b]!=INT32_MIN);
 auto cp=snap(n);World ref(df_load(cp.data(),cp.size()),df_destroy);CHECK(ref);ref->ensure_connectivity();for(int i=0;i<int(n->tiles.size());++i)CHECK((n->local[i]!=INT32_MIN)==(ref->local[i]!=INT32_MIN));for(int i=0;i<int(n->tiles.size());++i)if(n->walkable(i))CHECK(n->connected(i,b)==ref->connected(i,b));CHECK(snap(n)==cp&&snap(ref.get())==cp);
 CHECK(!df_place_wall(n,2,2,z-1));before=n->graph.chunks_rebuilt;n->ensure_connectivity();CHECK(n->graph.chunks_rebuilt-before==2&&n->walkable(a)&&n->connected(a,b));
 CHECK(!df_place_wall(n,20,20,z));int q=b;CHECK(n->graph_grounded(q)&&n->graph_grounded_reference(q));volatile unsigned sum=0;using clock=std::chrono::steady_clock;constexpr int count=2000;auto start=clock::now();for(int i=0;i<count;++i)sum+=n->graph_grounded_reference(q);auto mid=clock::now();for(int i=0;i<count;++i)sum+=n->graph_grounded(q);auto end=clock::now();CHECK(sum==2*count);CHECK(!df_audit_logistics(n));auto saved=snap(n);std::vector<DFCommand> j(df_journal_count(n));CHECK(df_journal_copy(n,j.data(),j.size())==int(j.size()));World replay(df_replay(initial.data(),initial.size(),j.data(),j.size(),n->s.tick),df_destroy);CHECK(replay&&snap(replay.get())==saved);
 std::cout<<"localized navigation 2/8 chunks, cross-Z reference comparison, replay PASS; warm cache "<<count<<" queries reference us="<<std::chrono::duration_cast<std::chrono::microseconds>(mid-start).count()<<" cached us="<<std::chrono::duration_cast<std::chrono::microseconds>(end-mid).count()<<'\n';return 0;
}
static int remote_surface_case(){
 DFConfig c{32,8,8,1,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();auto initial=snap(n);CHECK(!df_journal_begin(n));
 CHECK(!df_enable_populated_structural(n)&&!df_enable_incremental_structural(n)&&!df_enable_structural_evacuation(n)&&!df_enable_structural_hauling(n)&&!df_enable_structural_nutrition(n)&&!df_enable_destructible_stockpiles(n)&&!df_enable_dynamic_construction_staging(n)&&!df_enable_resilient_logistics(n)&&!df_enable_logistics_audit(n)&&!df_enable_surface_navigation(n)&&!df_enable_surface_gravity(n)&&!df_enable_foundation_support(n)&&!df_enable_support_graph(n)&&!df_enable_structural_debris(n)&&!df_enable_surface_debris(n));
 int z=n->dwarves[0].z,a=n->index(15,2,z),b=n->index(16,2,z),far=n->index(17,2,z),r=n->index(25,3,z);
 for(int x:{15,16,17}){CHECK(!df_designate_structural_infrastructure(n,x,2,z,0,1));CHECK(!df_supply_structural_item(n,4,0,1,z));for(int t=0;t<500&&!n->surfaceKits.count(n->index(x,2,z));++t)CHECK(!df_step(n,1)&&!df_audit_logistics(n));CHECK(n->surfaceKits.count(n->index(x,2,z)));}
 CHECK(!df_fluid_excavate(n,17,2,z-1)&&!df_fluid_excavate(n,16,2,z-1));CHECK(n->walkable(a)&&n->walkable(b)&&n->walkable(far));n->ensure_connectivity();auto count=n->graph.chunks_rebuilt;
 // Synthetic cached frontier at the remote floor; the structural failure itself is public-command driven.
 n->adaptiveRescue=true;n->rescueFrontiers.try_emplace(far,far);n->rescueFrontiers.try_emplace(r,r);
 CHECK(!df_fluid_excavate(n,15,2,z-1));CHECK(n->destroyedSurfaces.count(a)&&n->destroyedSurfaces.count(b)&&n->destroyedSurfaces.count(far));CHECK(!n->rescueFrontiers.count(far)&&n->rescueFrontiers.count(r));n->rescueFrontiers.clear();n->adaptiveRescue=false;
 CHECK(!n->walkable(a)&&!n->walkable(b)&&!n->walkable(far));n->ensure_connectivity();CHECK(n->graph.chunks_rebuilt-count==2);CHECK(n->local[a]==INT32_MIN&&n->local[b]==INT32_MIN&&n->local[far]==INT32_MIN);
 CHECK(!df_step(n,1)&&!df_audit_logistics(n));CHECK(n->items.size()==3&&n->items[0].uid==1&&n->items[1].uid==2&&n->items[2].uid==3&&n->items[0].state==0&&n->items[1].state==0&&n->items[2].state==0);
 auto cp=snap(n);World loaded(df_load(cp.data(),cp.size()),df_destroy);CHECK(loaded&&snap(loaded.get())==cp);loaded->ensure_connectivity();
 // Compare equivalence classes in both directions, proving all pairs without quadratic enumeration.
 std::map<int,int> forward,backward;for(int i=0;i<int(n->tiles.size());++i){CHECK(n->walkable(i)==loaded->walkable(i));CHECK((n->local[i]==INT32_MIN)==(loaded->local[i]==INT32_MIN));if(!n->walkable(i))continue;int x=n->root(i),y=loaded->root(i);CHECK(forward.emplace(x,y).first->second==y&&backward.emplace(y,x).first->second==x);}
 std::vector<DFCommand> j(df_journal_count(n));CHECK(df_journal_copy(n,j.data(),j.size())==int(j.size()));World replay(df_replay(initial.data(),initial.size(),j.data(),j.size(),n->s.tick),df_destroy);CHECK(replay&&snap(replay.get())==cp);
 std::cout<<"remote cross-chunk surface failure, frontier invalidation, all-pairs connectivity partition, original salvage and replay PASS\n";return 0;
}
static int dense_certificate_case(){
 DFConfig c{32,32,32,1,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();int z=15;std::vector<int> queries;for(int y=0;y<32;y+=2)for(int x=0;x<32;x+=2)queries.push_back(n->index(x,y,z));
 auto start=std::chrono::steady_clock::now();for(int a:queries)CHECK(n->graph_grounded_reference(a));auto mid=std::chrono::steady_clock::now();for(int a:queries)CHECK(n->graph_grounded(a));auto end=std::chrono::steady_clock::now();CHECK(n->groundCache.size()==queries.size());
 for(int a:queries)CHECK(n->groundCache.at(a).dependencies.size()==1);CHECK(!n->structuralEnabled); // isolated certificate benchmark on seeded terrain
 std::cout<<"dense cold certificate queries="<<queries.size()<<" reference us="<<std::chrono::duration_cast<std::chrono::microseconds>(mid-start).count()<<" optimized us="<<std::chrono::duration_cast<std::chrono::microseconds>(end-mid).count()<<'\n';return 0;
}
int main(){if(remote_surface_case()||dense_certificate_case()||local_navigation_case()||cache_case()||graph_case(false)||graph_case(true))return 1;return graph_industrial_case();}
