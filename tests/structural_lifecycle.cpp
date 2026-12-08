#include <string>
#define FE_VERTICAL_ACCESS_NO_MAIN
#include "structural_vertical_access.cpp"
#undef FE_VERTICAL_ACCESS_NO_MAIN
static bool stairs(DFWorld* n,int x,int y,int z){return (!n->solid(n->index(x,y,z))||!df_fluid_excavate(n,x,y,z))&&!df_set_stairs(n,x,y,z);}
static bool disaster(DFWorld* n,int x,int y,int z){for(auto xy:std::array<std::pair<int,int>,4>{{{1,0},{-1,0},{0,1},{0,-1}}})if(df_place_wall(n,x+xy.first,y+xy.second,z))return false;return !df_supply_structural_item(n,4,x,y,z+1);}
static bool enable_repair(DFWorld* n){return vertical_enable(n)&&!df_enable_stacked_access(n)&&!df_enable_mixed_level_access(n)&&!df_enable_extended_approach(n)&&!df_enable_complete_prefix_access(n)&&!df_enable_indexed_prefix_access(n)&&!df_enable_stair_reconstruction(n);}
static bool policy(DFWorld* n){return enable_repair(n)&&!df_enable_reconstruction_policy(n);}
static bool live(DFWorld* n,int a){return n->builtKits.count(a)&&!n->builtKits.at(a).destroyed;}
static bool enabled_at(DFWorld* n,int a,int value){auto p=n->pos(a);int v=-1;return !df_get_reconstruction_enabled(n,p[0],p[1],p[2],&v)&&v==value;}
static bool general(DFWorld* n){return policy(n)&&!df_enable_general_reconstruction(n);}
static bool infra_live(DFWorld* n,int a,int type){auto p=n->pos(a);int k=0;return df_get_structural_infrastructure(n,p[0],p[1],p[2],&k)==2&&k==type;}
static bool provenance(DFWorld* n,int a,int status,int recipe,int uid){auto p=n->pos(a);int r=-1,u=-1;return df_get_construction_provenance(n,p[0],p[1],p[2],&r,&u)==status&&r==recipe&&u==uid;}
static bool released(DFWorld* n,int target,int stage){return !n->construction_owned(target)&&!n->constructionTargets.count(stage)&&!n->structuralWorkshops.count(stage)&&!n->structuralStockpiles.count(stage)&&!n->freeStockpiles.count(stage)&&provenance(n,target,0,0,0)&&!df_audit_logistics(n);}
static int initial_cancel(){
 DFConfig c{16,16,8,2,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();CHECK(general(n));auto initial=snap(n);CHECK(!df_journal_begin(n));int x=7,y=7,z=n->dwarves[0].z,a=n->index(x,y,z),stage=n->index(x+1,y,z);
 CHECK(!df_designate_structural_wall(n,x,y,z,2)&&provenance(n,a,1,7,0));CHECK(!df_abandon_structural_construction(n,x,y,z)&&released(n,a,stage)&&checkpoint(n));
 CHECK(!df_designate_structural_wall(n,x,y,z,2)&&!df_supply_structural_item(n,4,1,1,z));
 for(int t=0;t<200&&n->items[0].state!=2;++t)CHECK(!df_step(n,1)&&!df_audit_logistics(n));CHECK(n->items[0].state==2&&n->items[0].destination==stage);auto cancelTick=n->s.tick;
 auto cp=snap(n);World r(df_load(cp.data(),cp.size()),df_destroy);CHECK(r&&snap(r.get())==cp);
 for(auto q:{n,r.get()}){CHECK(!df_abandon_structural_construction(q,x,y,z)&&released(q,a,stage)&&q->items[0].state==0&&q->items[0].uid==1&&!q->items[0].worker&&q->items[0].destination==-1&&checkpoint(q));CHECK(!df_abandon_structural_construction(q,x,y,z));CHECK(!df_designate_structural_wall(q,x,y,z,2));}
 CHECK(snap(n)==snap(r.get()));for(int t=0;t<200&&!live(n,a);++t)CHECK(!df_step(n,1)&&!df_step(r.get(),1)&&snap(n)==snap(r.get())&&!df_audit_logistics(n));
 CHECK(live(n,a)&&provenance(n,a,2,7,1)&&n->items.size()==1);auto complete=snap(n);CHECK(df_abandon_structural_construction(n,x,y,z)==-2&&snap(n)==complete);
 CHECK(checkpoint(n)&&replay(n,initial)&&write_extended_fixture(n,initial,"lifecycle_initial_cancel"));std::cout<<"initial cancellation, active haul cancelled at "<<cancelTick<<", same-stage wall completed at "<<n->s.tick<<" UID 1\n";return 0;
}
static int pending_repair(){
 DFConfig c{16,16,8,2,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();CHECK(general(n));auto initial=snap(n);CHECK(!df_journal_begin(n));int x=7,y=7,z=n->dwarves[0].z,a=n->index(x,y,z),upper=n->index(x,y,z+1);
 CHECK(!df_place_wall(n,x-1,y,z)&&stairs(n,x-2,y,z)&&stairs(n,x-2,y,z+1));CHECK(!df_designate_structural_infrastructure(n,x,y,z,3,4)&&!df_supply_structural_item(n,4,1,1,z));
 for(int t=0;t<300&&!infra_live(n,a,4);++t)CHECK(!df_step(n,1)&&!df_audit_logistics(n));CHECK(infra_live(n,a,4)&&provenance(n,a,2,14,1));
 CHECK(!df_designate_structural_infrastructure(n,x,y,z+1,1,1)&&!df_supply_structural_item(n,4,1,1,z));for(int t=0;t<400&&!infra_live(n,upper,1);++t)CHECK(!df_step(n,1)&&!df_audit_logistics(n));CHECK(infra_live(n,upper,1)&&provenance(n,upper,2,11,2));auto before=snap(n);CHECK(df_abandon_structural_construction(n,x,y,z+1)==-2&&snap(n)==before);
 CHECK(!df_designate_structural_stockpile(n,x+1,y,z)&&!df_designate_structural_stockpile(n,x+2,y,z));CHECK(!df_fluid_excavate(n,x,y,z)&&provenance(n,a,3,14,1)&&provenance(n,upper,3,11,2));
 CHECK(!df_step(n,1)&&provenance(n,a,4,14,1)&&provenance(n,upper,4,11,2));int stage=n->reconstruction_stage(upper);auto cp=snap(n);World r(df_load(cp.data(),cp.size()),df_destroy);CHECK(r&&snap(r.get())==cp);
 for(auto q:{n,r.get()})CHECK(!df_abandon_structural_construction(q,x,y,z+1)&&released(q,upper,stage)&&!q->pendingInfrastructureRepair.count(upper)&&provenance(q,a,4,14,1));CHECK(snap(n)==snap(r.get())&&checkpoint(n));
 for(int t=0;t<400&&!infra_live(n,a,4);++t)CHECK(!df_step(n,1)&&!df_step(r.get(),1)&&snap(n)==snap(r.get())&&!df_audit_logistics(n));CHECK(infra_live(n,a,4)&&provenance(n,a,2,14,1)&&provenance(n,upper,0,0,0)&&n->items.size()==2&&n->items[1].uid==2&&n->items[1].state!=4);
 for(int t=0;t<20;++t)CHECK(!df_step(n,1)&&!df_audit_logistics(n)&&provenance(n,upper,0,0,0));
 CHECK(checkpoint(n)&&replay(n,initial)&&write_extended_fixture(n,initial,"lifecycle_pending_repair"));std::cout<<"dependent floor permanently abandoned, column repaired, both kits preserved tick "<<n->s.tick<<"\n";return 0;
}
static int destroyed_stair(){
 DFConfig c{16,16,8,2,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();CHECK(general(n));auto initial=snap(n);CHECK(!df_journal_begin(n));int x=7,y=7,z=n->dwarves[0].z,a=n->index(x,y,z),stage=n->index(x+1,y,z);
 CHECK(!df_designate_structural_stair(n,x,y,z,2,1)&&!df_supply_structural_item(n,4,1,1,z));for(int t=0;t<300&&!live(n,a);++t)CHECK(!df_step(n,1)&&!df_audit_logistics(n));CHECK(live(n,a)&&provenance(n,a,2,8,1));CHECK(!df_remove_stairs(n,x,y,z)&&provenance(n,a,3,8,1)&&n->suppressedReconstruction.count(a));
 CHECK(!df_abandon_structural_construction(n,x,y,z)&&released(n,a,stage)&&!n->suppressedReconstruction.count(a)&&n->items[0].state!=4&&checkpoint(n));CHECK(!df_designate_structural_stockpile(n,x+1,y,z));for(int t=0;t<30;++t)CHECK(!df_step(n,1)&&!df_audit_logistics(n)&&!n->tiles[a].stairs&&provenance(n,a,0,0,0));CHECK(n->items.size()==1&&n->items[0].uid==1&&checkpoint(n)&&replay(n,initial)&&write_extended_fixture(n,initial,"lifecycle_destroyed_stair"));
 DFCommand malformed{0,127,a,1,0};CHECK(!df_replay(initial.data(),initial.size(),&malformed,1,0));std::cout<<"removed stair permanently abandoned; staging reused as stockpile, UID 1 preserved\n";return 0;
}
static int active_repair(){
 DFConfig c{16,16,8,2,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();CHECK(general(n));auto initial=snap(n);CHECK(!df_journal_begin(n));int x=7,y=7,z=n->dwarves[0].z,a=n->index(x,y,z+1);
 CHECK(!df_place_wall(n,x-1,y,z)&&!df_place_wall(n,x+1,y,z)&&stairs(n,x-2,y,z)&&stairs(n,x-2,y,z+1));
 CHECK(!df_designate_structural_infrastructure(n,x,y,z+1,1,3)&&!df_supply_structural_item(n,4,1,1,z));for(int t=0;t<400&&!infra_live(n,a,3);++t)CHECK(!df_step(n,1)&&!df_audit_logistics(n));CHECK(infra_live(n,a,3)&&provenance(n,a,2,13,1));
 CHECK(!df_fluid_excavate(n,x+1,y,z)&&provenance(n,a,3,13,1)&&!n->walkable(a));CHECK(!df_step(n,1)&&provenance(n,a,4,13,1)&&!df_place_wall(n,x+1,y,z));
 auto carrying=[&](){return n->items[0].state==2&&n->items[0].destination==n->reconstruction_stage(a);};
 for(int t=0;t<200&&!carrying();++t)CHECK(!df_step(n,1)&&!df_audit_logistics(n));CHECK(carrying());auto cancelTick=n->s.tick;int stage=n->reconstruction_stage(a);auto cp=snap(n);World r(df_load(cp.data(),cp.size()),df_destroy);CHECK(r&&snap(r.get())==cp);
 for(auto q:{n,r.get()})CHECK(!df_abandon_structural_construction(q,x,y,z+1)&&released(q,a,stage)&&q->items[0].state==0&&!q->items[0].worker&&q->items[0].destination==-1&&checkpoint(q));CHECK(snap(n)==snap(r.get()));
 for(int t=0;t<10;++t)CHECK(!df_step(n,1)&&!df_step(r.get(),1)&&snap(n)==snap(r.get())&&!df_audit_logistics(n)&&!n->walkable(a)&&provenance(n,a,0,0,0));
 for(auto q:{n,r.get()})CHECK(!df_designate_structural_infrastructure(q,x,y,z+1,1,3)&&provenance(q,a,1,13,0));
 for(int t=0;t<400&&!infra_live(n,a,3);++t)CHECK(!df_step(n,1)&&!df_step(r.get(),1)&&snap(n)==snap(r.get())&&!df_audit_logistics(n));
 CHECK(infra_live(n,a,3)&&provenance(n,a,2,13,1)&&n->walkable(a)&&n->items.size()==1&&checkpoint(n)&&replay(n,initial)&&write_extended_fixture(n,initial,"lifecycle_active_repair"));std::cout<<"bridge repair haul abandoned tick "<<cancelTick<<", new designation completed tick "<<n->s.tick<<" with UID 1\n";return 0;
}
#ifndef FE_LIFECYCLE_NO_MAIN
int main(int argc,char** argv){std::string m=argc>1?argv[1]:"initial";return m=="active"?active_repair():m=="repair"?pending_repair():m=="stair"?destroyed_stair():initial_cancel();}
#endif
