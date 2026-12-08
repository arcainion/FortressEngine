#define FE_EVENT_NO_MAIN
#include "structural_event_readiness.cpp"
#undef FE_EVENT_NO_MAIN
// Four chunks share a navigation component. A change in one must not require
// re-evaluating support for constructions in the other three. The group can
// still rebuild after topology changes; certificates are keyed by staging tile.
static int local_terrain(){
 DFConfig c{64,32,8,128,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();auto initial=snap(n);CHECK(!df_journal_begin(n)&&enable(n,true)&&!df_enable_unrestricted_hydrology(n));int z=n->dwarves[0].z,a=n->index(2,2,z);
 std::vector<int> targets;
 for(int cx=0;cx<4;++cx)for(int j=0;j<4;++j){int x=cx*16+4+j*2,y=7;targets.push_back(n->index(x,y,z));CHECK(!df_designate_structural_stair(n,x,y,z,1,1)&&!df_supply_structural_item(n,4,x-1,y,z));}
 n->refresh_pending_workshops();CHECK(n->feasible_workshops(a).size()==16);auto v=n->terrainReadinessVisits,h=n->terrainCertificateHits;CHECK(v==16);
 // An unrelated partial water change does not change connectivity or support.
 CHECK(!df_add_water(n,2,24,z));CHECK(n->feasible_workshops(a).size()==16&&n->terrainReadinessVisits==v&&n->terrainCertificateHits==h&&n->terrainPartialVisits==0);
 CHECK(!df_drain_water(n,2,24,z));CHECK(n->feasible_workshops(a).size()==16&&n->terrainReadinessVisits==v);h=n->terrainCertificateHits;
 // Foundation excavation and repair cause navigation invalidation. Only the
 // four certificates in this chunk need evaluation, across both rebuilds.
 CHECK(!df_fluid_excavate(n,4,7,z-1));CHECK(n->feasible_workshops(a).size()==15&&n->terrainReadinessVisits==v+4&&n->terrainCertificateHits==h+12);v=n->terrainReadinessVisits;h=n->terrainCertificateHits;
 CHECK(!df_place_wall(n,4,7,z-1));CHECK(n->feasible_workshops(a).size()==16&&n->terrainReadinessVisits==v+4&&n->terrainCertificateHits==h+12);v=n->terrainReadinessVisits;
 auto partial=n->terrainPartialVisits, builds=n->terrainReadinessRebuilds;
 CHECK(!df_add_water(n,4,7,z));CHECK(n->feasible_workshops(a).size()==15&&n->terrainReadinessVisits==v+4&&n->terrainPartialVisits==partial+4&&n->terrainReadinessRebuilds==builds);v=n->terrainReadinessVisits;
 CHECK(!df_drain_water(n,4,7,z));CHECK(n->feasible_workshops(a).size()==16&&n->terrainReadinessVisits==v+4&&n->terrainPartialVisits==partial+8&&n->terrainReadinessRebuilds==builds);
 std::cout<<"local terrain: 16 initial evaluations, 0 unrelated water evaluations, four per local edit, hits="<<n->terrainCertificateHits<<" dependencies="<<n->terrainCertificateDependencyChecks<<"\n";
 auto cp=snap(n);World r(df_load(cp.data(),cp.size()),df_destroy);CHECK(r&&snap(r.get())==cp);
 for(int t=0;t<400&&n->builtKits.size()<targets.size();++t){CHECK(!df_step(n,1)&&!df_step(r.get(),1));if(t%10==0)CHECK(!df_audit_logistics(n)&&snap(n)==snap(r.get()));}
 CHECK(n->builtKits.size()==16&&n->items.size()==16);for(int j=0;j<16;++j)CHECK(n->items[j].uid==j+1&&n->items[j].state==4&&!n->builtKits.at(targets[j]).destroyed);
 CHECK(snap(n)==snap(r.get())&&checkpoint(n)&&replay(n,initial)&&write_fixture(n,initial,"local_terrain_certificates"));
 // Clean synchronization is an internal derived-cache query. Actual terrain
 // mutation must still trigger revision scanning and structural validation.
 n->synchronize_structure_work();auto visits=n->structureRevisionVisits,skips=n->structureRevisionSkips;for(int j=0;j<100;++j)n->synchronize_structure_work();CHECK(n->structureRevisionVisits==visits&&n->structureRevisionSkips==skips+100);
 CHECK(!df_fluid_excavate(n,4,7,z-1)&&n->builtKits.at(targets[0]).destroyed&&n->structureRevisionVisits>visits);for(size_t j=1;j<targets.size();++j)CHECK(!n->builtKits.at(targets[j]).destroyed);
 CHECK(!df_step(n,1)&&!df_audit_logistics(n)&&n->items.size()==16&&checkpoint(n)&&replay(n,initial)&&write_fixture(n,initial,"local_terrain_worklist"));
 std::cout<<"16 original constructions completed; 100 clean worklist syncs skipped; local support collapse detected at tick="<<n->s.tick<<" PASS\n";return 0;
}
static int remote_dependency(){
 DFConfig c{48,32,8,16,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();auto initial=snap(n);CHECK(!df_journal_begin(n)&&enable(n,true));int z=n->dwarves[0].z,a=n->index(2,2,z),anchor=n->index(15,7,z),target=n->index(16,7,z),stage=n->index(17,7,z);
 CHECK(!df_designate_structural_infrastructure(n,15,7,z,1,1)&&!df_supply_structural_item(n,4,14,7,z));
 for(int t=0;t<300&&!n->surfaceKits.count(anchor);++t)CHECK(!df_step(n,1)&&!df_audit_logistics(n));CHECK(n->surfaceKits.count(anchor));
 CHECK(!df_designate_structural_infrastructure(n,16,7,z,2,1)&&!df_fluid_excavate(n,16,7,z-1));
 CHECK(!df_designate_structural_stair(n,35,7,z,1,1)&&!df_step(n,1)&&!df_supply_structural_item(n,4,17,7,z)&&!df_supply_structural_item(n,4,34,7,z));n->refresh_pending_workshops();CHECK(n->feasible_workshops(a).size()==2&&n->terrainCertificates.at(stage).dependencies.size()>=2);
 CHECK(!df_fluid_excavate(n,15,7,z-1)&&n->destroyedSurfaces.count(anchor)&&n->feasible_workshops(a).size()==1&&!n->construction_terrain_clear(stage));
 CHECK(!df_place_wall(n,16,7,z-1)&&n->feasible_workshops(a).size()==2&&n->construction_terrain_clear(stage));
 for(int t=0;t<300&&(!n->surfaceKits.count(target)||n->builtKits.empty());++t)CHECK(!df_step(n,1)&&!df_audit_logistics(n));CHECK(n->surfaceKits.at(target)==1&&n->items[1].uid==2&&n->items[1].state==4&&checkpoint(n)&&replay(n,initial)&&write_fixture(n,initial,"local_terrain_remote"));
 std::cout<<"cross-chunk positive and negative eligibility, actual remote anchor destruction and local repair PASS\n";return 0;
}
static int queued_changes(){
 DFConfig c{64,64,8,128,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();auto initial=snap(n);CHECK(!df_journal_begin(n)&&enable(n,true)&&!df_enable_unrestricted_hydrology(n));int z=n->dwarves[0].z,a=n->index(2,2,z);
 // Four independent chunks, eight material-ready walls. Partial water edits
 // can change eligibility without changing connectivity. Include a wall with
 // no support proof and an initially directly rejected target.
 for(int j=0;j<8;++j){int x=4+16*(j/2)+2*(j%2);CHECK(!df_designate_structural_wall(n,x,7,z,1)&&!df_supply_structural_item(n,4,x-1,7,z));}
 CHECK(!df_add_water(n,4,7,z));n->refresh_pending_workshops();CHECK(n->feasible_workshops(a).size()==7);
 auto audit=[&](){std::set<size_t> expected;for(size_t ord:n->ready_workshops(a)){int b=n->pendingWorkshopSnapshot[ord];if(n->construction_terrain_clear(b))expected.insert(ord);}return n->feasible_workshops(a)==expected;};
 CHECK(audit());n->synchronize_structure_work();auto scans=n->structureRevisionVisits,partial=n->terrainPartialVisits,builds=n->terrainReadinessRebuilds;
 CHECK(!df_drain_water(n,4,7,z)&&!df_add_water(n,20,7,z)&&!df_add_water(n,20,7,z)&&!df_add_water(n,21,8,z));
 CHECK(n->tiles.changedChunks.size()==2&&audit()&&n->feasible_workshops(a).size()==7&&n->terrainPartialVisits==partial+4&&n->terrainReadinessRebuilds==builds);
 n->synchronize_structure_work();CHECK(n->structureRevisionVisits==scans+2&&n->tiles.changedChunks.empty());
 // A group may be stale when new material-ready ordinals enter. Exercise
 // reservation removal, wet mutation, and release before the next query.
 auto ord=*n->feasible_workshops(a).begin();int b=n->pendingWorkshopSnapshot[ord];CHECK(n->free_destination_erase(b)==1);
 CHECK(!df_add_water(n,4,7,z)&&n->free_destination_insert(b).second&&audit()&&n->feasible_workshops(a).size()==6);
 CHECK(!df_drain_water(n,4,7,z)&&!df_drain_water(n,20,7,z)&&!df_drain_water(n,20,7,z)&&!df_drain_water(n,21,8,z)&&audit()&&n->feasible_workshops(a).size()==8);
 auto cp=snap(n);World restored(df_load(cp.data(),cp.size()),df_destroy);CHECK(restored&&snap(restored.get())==cp);
 for(int t=0;t<300&&n->builtKits.size()<8;++t){CHECK(!df_step(n,1)&&!df_step(restored.get(),1));if(t%10==0)CHECK(!df_audit_logistics(n)&&snap(n)==snap(restored.get()));}
 CHECK(n->builtKits.size()==8&&n->items.size()==8&&snap(n)==snap(restored.get())&&checkpoint(n)&&replay(n,initial)&&write_fixture(n,initial,"changed_chunk_recovery"));
 for(int j=0;j<8;++j)CHECK(n->items[j].uid==j+1&&n->items[j].state==4);
 std::cout<<"changed chunks: 2 of "<<n->tiles.chunks.size()<<" revision visits, 4 affected of 8 ordinals, stale reservation release, 8 original kits completed at tick="<<n->s.tick<<" PASS\n";return 0;
}
int main(){return local_terrain()||remote_dependency()||queued_changes();}
