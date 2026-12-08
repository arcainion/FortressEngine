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
static int column_surface(int kind){
 DFConfig c{16,16,8,2,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();CHECK(general(n));auto initial=snap(n);CHECK(initial[4]==99&&!df_journal_begin(n));int x=7,y=7,z=n->dwarves[0].z,a=n->index(x,y,z),upper=n->index(x,y,z+1);
 CHECK(!df_place_wall(n,x-1,y,z)&&stairs(n,x-2,y,z)&&stairs(n,x-2,y,z+1));
 CHECK(!df_designate_structural_infrastructure(n,x,y,z,3,4)&&!df_supply_structural_item(n,4,1,1,z));for(int t=0;t<300&&!infra_live(n,a,4);++t)CHECK(!df_step(n,1)&&!df_audit_logistics(n));CHECK(infra_live(n,a,4)&&n->columnKits.at(a)==0);
 CHECK(!df_designate_structural_infrastructure(n,x,y,z+1,1,kind)&&!df_supply_structural_item(n,4,1,1,z));for(int t=0;t<400&&!infra_live(n,upper,kind);++t)CHECK(!df_step(n,1)&&!df_audit_logistics(n));CHECK(infra_live(n,upper,kind)&&n->surfaceKits.at(upper)==1&&n->items.size()==2);std::cout<<"built column and surface at "<<n->s.tick<<std::endl;
 auto stage=n->pos(n->reconstruction_stage(upper));CHECK(df_queue_structural_recipe(n,stage[0],stage[1],stage[2],1)==-2);
 CHECK(!df_designate_structural_stockpile(n,x+1,y,z)&&!df_designate_structural_stockpile(n,x+2,y,z));
 CHECK(!df_fluid_excavate(n,x,y,z)&&n->destroyedColumns.count(a)&&n->destroyedSurfaces.count(upper)&&!infra_live(n,a,4)&&!infra_live(n,upper,kind));CHECK(!df_step(n,1)&&!df_audit_logistics(n)&&n->pendingInfrastructureRepair.size()==2&&enabled_at(n,a,1)&&enabled_at(n,upper,1));
 auto cp=snap(n);World r(df_load(cp.data(),cp.size()),df_destroy);CHECK(r&&snap(r.get())==cp);auto bad=cp;overwrite(bad,24,UINT32_MAX);CHECK(!df_load(bad.data(),bad.size()));bad=cp;overwrite(bad,28,uint32_t(a));CHECK(!df_load(bad.data(),bad.size()));
 int columnTick=-1;for(int t=0;t<400&&!infra_live(n,upper,kind);++t){CHECK(!df_step(n,1)&&!df_step(r.get(),1)&&snap(n)==snap(r.get())&&!df_audit_logistics(n));if(columnTick<0&&infra_live(n,a,4))columnTick=n->s.tick;if(t%30==0)std::cout<<"tick "<<n->s.tick<<" column "<<infra_live(n,a,4)<<" surface "<<infra_live(n,upper,kind)<<" states "<<n->items[0].state<<","<<n->items[1].state<<std::endl;}
 CHECK(columnTick>0&&infra_live(n,a,4)&&infra_live(n,upper,kind)&&n->s.tick>uint32_t(columnTick)&&n->items.size()==2&&n->columnKits.at(a)==0&&n->surfaceKits.at(upper)==1&&n->pendingInfrastructureRepair.empty()&&n->walkable(upper)&&checkpoint(n)&&replay(n,initial)&&write_extended_fixture(n,initial,kind==1?"general_reconstruction_floor":"general_reconstruction_platform"));std::cout<<"column restored tick="<<columnTick<<" surface restored tick="<<n->s.tick<<" original UIDs preserved\n";return 0;
}
static int bridge(){
 DFConfig c{16,16,8,2,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();CHECK(general(n));auto initial=snap(n);CHECK(!df_journal_begin(n));int x=7,y=7,z=n->dwarves[0].z,a=n->index(x,y,z+1);
 CHECK(!df_place_wall(n,x-1,y,z)&&!df_place_wall(n,x+1,y,z)&&stairs(n,x-2,y,z)&&stairs(n,x-2,y,z+1));
 CHECK(!df_designate_structural_infrastructure(n,x,y,z+1,1,3)&&!df_supply_structural_item(n,4,1,1,z));for(int t=0;t<400&&!infra_live(n,a,3);++t)CHECK(!df_step(n,1)&&!df_audit_logistics(n));CHECK(infra_live(n,a,3)&&n->surfaceKits.at(a)==0);int built=n->s.tick;
 auto crosses=[&](DFWorld* q){DFPoint path[16];DFRouteStats stats{};int count=df_plan_route(q,{x-1,y,z+1},{x+1,y,z+1},4096,path,16,&stats);return count==3&&q->index(path[1].x,path[1].y,path[1].z)==a;};
 CHECK(crosses(n));
 CHECK(!df_fluid_excavate(n,x+1,y,z)&&n->destroyedSurfaces.count(a)&&!n->walkable(a));CHECK(!df_step(n,1)&&n->pendingInfrastructureRepair.count(a)&&!df_audit_logistics(n)&&!n->walkable(a));
 auto cp=snap(n);World r(df_load(cp.data(),cp.size()),df_destroy);CHECK(r&&snap(r.get())==cp);for(auto q:{n,r.get()})CHECK(!df_set_reconstruction_enabled(q,x,y,z+1,0)&&q->destroyedSurfaces.count(a)&&q->surfaceKits.at(a)==0&&!q->pendingInfrastructureRepair.count(a));CHECK(snap(n)==snap(r.get())&&checkpoint(n));
 for(int t=0;t<10;++t)CHECK(!df_step(n,1)&&!df_step(r.get(),1)&&snap(n)==snap(r.get())&&!df_audit_logistics(n)&&!n->walkable(a));
 for(auto q:{n,r.get()})CHECK(!df_place_wall(q,x+1,y,z)&&!df_set_reconstruction_enabled(q,x,y,z+1,1));
 // Cancel a second time, while the original physical bridge kit is carried.
 auto carrying=[&](){return n->items[0].state==2&&n->items[0].destination==n->reconstruction_stage(a);};
 for(int t=0;t<200&&!carrying();++t)CHECK(!df_step(n,1)&&!df_step(r.get(),1)&&snap(n)==snap(r.get())&&!df_audit_logistics(n));CHECK(carrying());auto cancelTick=n->s.tick;
 for(auto q:{n,r.get()})CHECK(!df_set_reconstruction_enabled(q,x,y,z+1,0)&&q->items[0].state==0&&!q->items[0].worker&&q->items[0].destination==-1&&q->destroyedSurfaces.count(a)&&!q->pendingInfrastructureRepair.count(a)&&!df_audit_logistics(q));
 CHECK(snap(n)==snap(r.get())&&checkpoint(n));for(auto q:{n,r.get()})CHECK(!df_set_reconstruction_enabled(q,x,y,z+1,1));
 for(int t=0;t<400&&!infra_live(n,a,3);++t)CHECK(!df_step(n,1)&&!df_step(r.get(),1)&&snap(n)==snap(r.get())&&!df_audit_logistics(n));
 CHECK(infra_live(n,a,3)&&n->walkable(a)&&crosses(n)&&n->surfaceKits.at(a)==0&&n->items.size()==1&&n->pendingInfrastructureRepair.empty()&&checkpoint(n)&&replay(n,initial)&&write_extended_fixture(n,initial,"general_reconstruction_bridge"));std::cout<<"bridge built tick="<<built<<" restored="<<n->s.tick<<" active haul cancelled at "<<cancelTick<<" UID 1; cancellation and navigation PASS\n";return 0;
}
static int general_activation(){DFConfig c{16,16,8,2,42};World w(df_create(&c),df_destroy);CHECK(w&&df_enable_general_reconstruction(w.get())==-2&&policy(w.get()));auto n=w.get();auto initial=snap(n);CHECK(initial[4]==98&&!df_journal_begin(n)&&!df_enable_general_reconstruction(n)&&!df_enable_general_reconstruction(n));auto cp=snap(n);CHECK(cp[4]==99&&checkpoint(n)&&replay(n,initial)&&write_extended_fixture(n,initial,"general_reconstruction_activation"));auto bad=cp;overwrite(bad,16,1);CHECK(!df_load(bad.data(),bad.size()));DFCommand malformed{0,126,1,0,0};CHECK(!df_replay(initial.data(),initial.size(),&malformed,1,0));return 0;}
int main(int argc,char** argv){std::string m=argc>1?argv[1]:"floor";return m=="activation"?general_activation():m=="bridge"?bridge():column_surface(m=="platform"?2:1);}
