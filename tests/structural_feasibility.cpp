#define FE_EVENT_NO_MAIN
#include "structural_event_readiness.cpp"
#undef FE_EVENT_NO_MAIN
static int reservation_buckets(){
 DFConfig c{32,32,8,16,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();auto initial=snap(n);CHECK(!df_journal_begin(n)&&enable(n,true));int z=n->dwarves[0].z,a=n->index(2,2,z);
 for(int j=0;j<16;++j){int x=4+j%8,y=4+j/8;CHECK(!df_designate_structural_workshop(n,j<8?3:4,x,y,z)&&!df_queue_structural_recipe(n,x,y,z,1));}
 // Enough material for both recipe groups; exercise actual reservations.
 for(int j=0;j<8;++j)for(int type:{1,2,5})CHECK(!df_supply_structural_item(n,type,2,2,z));
 n->refresh_pending_workshops();CHECK(n->ready_workshops(a).size()==16);auto start=n->readyWorkshopBuildVisits;
 // Controlled derived free membership round trip: no authoritative checkpoint while synthetic reservation is held.
 int b=n->index(4,4,z);CHECK(n->free_destination_erase(b)==1);CHECK(n->ready_workshops(a).size()==15&&n->readyWorkshopBuildVisits==start);
 CHECK(n->free_destination_insert(b).second);CHECK(n->ready_workshops(a).size()==16&&n->readyWorkshopBuildVisits==start+8&&n->readyReservationUpdates==2);
 std::cout<<"reservation bucket: removal 0 readiness visits; release 8 versus full group 16; two incremental updates\n";
 for(int t=0;t<500;++t){size_t pending=0;for(auto e:n->structuralWorkshops)pending+=e.second.orders;if(!pending)break;CHECK(!df_step(n,1)&&!df_audit_logistics(n));}
 for(auto e:n->structuralWorkshops)CHECK(!e.second.orders);CHECK(checkpoint(n)&&replay(n,initial)&&write_fixture(n,initial,"reservation_buckets"));std::cout<<"16 orders completed tick="<<n->s.tick<<"\n";return 0;
}
static int pending_support(){
 DFConfig c{48,32,8,16,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();auto initial=snap(n);CHECK(!df_journal_begin(n)&&enable(n,true));int z=n->dwarves[0].z;
 CHECK(!df_designate_structural_stair(n,7,7,z,1,3)&&!df_designate_structural_stair(n,25,7,z,1,3));int a=n->index(6,7,z),b=n->index(24,7,z),target=n->index(7,7,z),target2=n->index(25,7,z);
 CHECK(n->construction_terrain_clear(a)&&n->construction_terrain_clear(b));auto checks=n->pendingSupportChecks;CHECK(checks==2);
 CHECK(!df_fluid_excavate(n,7,7,z-1));CHECK(!n->construction_terrain_clear(a)&&n->construction_terrain_clear(b));CHECK(n->pendingSupportChecks==checks+1);
 auto hits=n->pendingSupportHits;for(int j=0;j<100;++j)CHECK(!n->construction_terrain_clear(a)&&n->construction_terrain_clear(b));CHECK(n->pendingSupportChecks==checks+1&&n->pendingSupportHits==hits+200);
 CHECK(!df_supply_structural_item(n,4,6,7,z)&&!df_supply_structural_item(n,4,24,7,z));
 // A physical blocker must never be hidden by the warm support certificate.
 CHECK(!df_supply_structural_item(n,1,25,7,z));CHECK(n->construction_terrain_clear(b)&&!n->construction_clear(b));CHECK(!df_designate_structural_stockpile(n,26,8,z));
 for(int t=0;t<250&&!n->builtKits.count(target2);++t)CHECK(!df_step(n,1)&&!df_audit_logistics(n));CHECK(record(n,target2,2,1)&&!n->builtKits.count(target));
 CHECK(!df_place_wall(n,7,7,z-1));CHECK(n->construction_terrain_clear(a));auto cp=snap(n);World r(df_load(cp.data(),cp.size()),df_destroy);CHECK(r&&snap(r.get())==cp);
 for(int t=0;t<300&&!n->builtKits.count(target);++t)CHECK(!df_step(n,1)&&!df_step(r.get(),1)&&snap(n)==snap(r.get())&&!df_audit_logistics(n));
 CHECK(record(n,target,1,1)&&n->items[2].uid==3&&n->items[2].state==3&&checkpoint(n)&&replay(n,initial)&&write_fixture(n,initial,"pending_support"));std::cout<<"pending support: 200 warm checks, isolated support failure, physical clearance, repair and original kit reuse tick="<<n->s.tick<<"\n";return 0;
}
static int remote_surface_support(){
 DFConfig c{32,16,8,16,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();auto initial=snap(n);CHECK(!df_journal_begin(n)&&enable(n,true));int z=n->dwarves[0].z;
 int anchor=n->index(15,7,z),target=n->index(16,7,z),stage=n->index(17,7,z);
 CHECK(!df_designate_structural_infrastructure(n,15,7,z,1,1)&&!df_supply_structural_item(n,4,14,7,z));
 for(int t=0;t<300&&!n->surfaceKits.count(anchor);++t)CHECK(!df_step(n,1)&&!df_audit_logistics(n));CHECK(n->surfaceKits.count(anchor)&&n->items[0].state==4);
 CHECK(!df_designate_structural_infrastructure(n,16,7,z,2,1)&&!df_fluid_excavate(n,16,7,z-1));
 CHECK(n->construction_terrain_clear(stage)&&n->chunk(anchor)!=n->chunk(target));CHECK(n->pendingSupport.at(stage).dependencies.size()>=2);
 auto hits=n->pendingSupportHits;for(int t=0;t<32;++t)CHECK(n->construction_terrain_clear(stage));CHECK(n->pendingSupportHits==hits+32);
 CHECK(!df_fluid_excavate(n,15,7,z-1)&&n->destroyedSurfaces.count(anchor)&&!n->construction_terrain_clear(stage));
 CHECK(!df_supply_structural_item(n,4,17,7,z));for(int t=0;t<20;++t)CHECK(!df_step(n,1)&&!df_audit_logistics(n));CHECK(!n->surfaceKits.count(target)&&n->items[1].state!=4);
 CHECK(!df_place_wall(n,16,7,z-1)&&n->construction_terrain_clear(stage));
 for(int t=0;t<300&&!n->surfaceKits.count(target);++t)CHECK(!df_step(n,1)&&!df_audit_logistics(n));CHECK(n->surfaceKits.at(target)==1&&n->items[0].uid==1&&n->items[0].state!=4&&n->items[1].uid==2&&n->items[1].state==4&&checkpoint(n)&&replay(n,initial)&&write_fixture(n,initial,"remote_surface_support"));
 std::cout<<"remote surface: cross-chunk positive certificate invalidated by anchor collapse; negative certificate invalidated by repair; original kit completed tick="<<n->s.tick<<"\n";return 0;
}
int main(){return reservation_buckets()||pending_support()||remote_surface_support();}
