#include <string>
#define FE_LIFECYCLE_NO_MAIN
#include "structural_lifecycle.cpp"
#undef FE_LIFECYCLE_NO_MAIN
static int remove_surface(int kind){
 DFConfig c{16,16,8,2,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();CHECK(general(n));auto initial=snap(n);CHECK(!df_journal_begin(n));int x=7,y=7,z=n->dwarves[0].z,a=n->index(x,y,z+1);
 CHECK(!df_place_wall(n,x-1,y,z)&&!df_place_wall(n,x+1,y,z)&&stairs(n,x-2,y,z)&&stairs(n,x-2,y,z+1));
 // A floor needs direct support, so build a real column below it.
 if(kind!=3){CHECK(!df_designate_structural_infrastructure(n,x,y,z,3,4)&&!df_supply_structural_item(n,4,1,1,z));for(int t=0;t<300&&!infra_live(n,n->index(x,y,z),4);++t)CHECK(!df_step(n,1)&&!df_audit_logistics(n));CHECK(infra_live(n,n->index(x,y,z),4));}
 CHECK(!df_designate_structural_infrastructure(n,x,y,z+1,1,kind)&&!df_supply_structural_item(n,4,1,1,z));
 for(int t=0;t<400&&!infra_live(n,a,kind);++t)CHECK(!df_step(n,1)&&!df_audit_logistics(n));
 int item=kind!=3?1:0,uid=item+1;CHECK(infra_live(n,a,kind)&&provenance(n,a,2,kind+10,uid));int stage=n->reconstruction_stage(a);auto built=snap(n);World r(df_load(built.data(),built.size()),df_destroy);CHECK(r&&snap(r.get())==built);
 auto crosses=[&](DFWorld* q){DFPoint path[16];DFRouteStats stats{};int count=df_plan_route(q,{x-1,y,z+1},{x+1,y,z+1},4096,path,16,&stats);return count==3&&q->index(path[1].x,path[1].y,path[1].z)==a;};
 CHECK(crosses(n));CHECK(!df_designate_structural_stockpile(n,x-1,y+1,z)&&!df_designate_structural_stockpile(r.get(),x-1,y+1,z));auto startTick=n->s.tick;
 for(auto q:{n,r.get()}){CHECK(!df_deconstruct_structural_construction(q,x,y,z+1)&&released(q,a,stage)&&q->items[item].uid==uint32_t(uid)&&q->items[item].state!=4&&checkpoint(q));auto removed=snap(q);CHECK(df_deconstruct_structural_construction(q,x,y,z+1)==-2&&snap(q)==removed);if(kind==3)CHECK(!q->walkable(a)&&!crosses(q));}
 CHECK(snap(n)==snap(r.get()));for(int t=0;t<10;++t)CHECK(!df_step(n,1)&&!df_step(r.get(),1)&&snap(n)==snap(r.get())&&!df_audit_logistics(n)&&provenance(n,a,0,0,0));
 for(auto q:{n,r.get()})CHECK(!df_designate_structural_infrastructure(q,x,y,z+1,1,kind));
 for(int t=0;t<400&&!infra_live(n,a,kind);++t)CHECK(!df_step(n,1)&&!df_step(r.get(),1)&&snap(n)==snap(r.get())&&!df_audit_logistics(n));
 std::cout<<"final tick="<<n->s.tick<<" live="<<infra_live(n,a,kind)<<" item state="<<n->items[item].state<<" tile="<<n->items[item].tile<<" stage="<<stage<<"\n";CHECK(infra_live(n,a,kind)&&provenance(n,a,2,kind+10,uid)&&n->items.size()==size_t(uid)&&crosses(n));if(kind==3){
  auto rebuilt=n->s.tick;int destination=n->index(x+1,y,z+1);
  for(auto q:{n,r.get()})CHECK(!df_remove_structural_stockpile(q,x-1,y+1,z)&&!df_designate_structural_stockpile(q,x+1,y,z+1)&&!df_supply_structural_item(q,1,x-1,y,z+1));
  bool traversed=false;for(int t=0;t<100&&n->items[1].state!=3;++t){CHECK(!df_step(n,1)&&!df_step(r.get(),1)&&snap(n)==snap(r.get())&&!df_audit_logistics(n));auto& v=n->items[1];if(v.state==2&&v.worker>0){auto& d=n->dwarves[v.worker-1];if(n->index(d.x,d.y,d.z)==a){traversed=true;auto before=snap(n);auto journal=df_journal_count(n);CHECK(df_deconstruct_structural_construction(n,x,y,z+1)==-2&&snap(n)==before&&df_journal_count(n)==journal);}}}
  CHECK(traversed&&n->items[1].state==3&&n->items[1].tile==destination&&n->items[1].uid==2&&provenance(n,a,2,13,1));std::cout<<"bridge rebuilt tick "<<rebuilt<<", actual loaded traversal and occupied rejection, delivered UID 2 at tick "<<n->s.tick<<"\n";
 }
 CHECK(checkpoint(n)&&replay(n,initial)&&write_extended_fixture(n,initial,kind==1?"deconstruct_floor":kind==2?"deconstruct_platform":"deconstruct_bridge"));
 std::cout<<"surface kind "<<kind<<" removed tick "<<startTick<<" rebuilt "<<n->s.tick<<" original UID "<<uid<<" PASS\n";return 0;
}
static int remove_column(){
 DFConfig c{16,16,8,2,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();CHECK(general(n));auto initial=snap(n);CHECK(!df_journal_begin(n));int x=7,y=7,z=n->dwarves[0].z,a=n->index(x,y,z),upper=n->index(x,y,z+1);
 CHECK(!df_place_wall(n,x-1,y,z)&&stairs(n,x-2,y,z)&&stairs(n,x-2,y,z+1));CHECK(!df_designate_structural_infrastructure(n,x,y,z,3,4)&&!df_supply_structural_item(n,4,1,1,z));
 for(int t=0;t<300&&!infra_live(n,a,4);++t)CHECK(!df_step(n,1)&&!df_audit_logistics(n));CHECK(infra_live(n,a,4));
 CHECK(!df_designate_structural_infrastructure(n,x,y,z+1,1,1)&&!df_supply_structural_item(n,4,1,1,z));for(int t=0;t<400&&!infra_live(n,upper,1);++t)CHECK(!df_step(n,1)&&!df_audit_logistics(n));CHECK(infra_live(n,upper,1));
 CHECK(!df_designate_structural_stockpile(n,x+1,y,z)&&!df_designate_structural_stockpile(n,x+2,y,z));int stage=n->reconstruction_stage(a);auto cp=snap(n);World r(df_load(cp.data(),cp.size()),df_destroy);CHECK(r&&snap(r.get())==cp);
 for(auto q:{n,r.get()}){CHECK(!df_deconstruct_structural_construction(q,x,y,z)&&released(q,a,stage)&&provenance(q,upper,3,11,2)&&!q->walkable(upper)&&q->items[0].state!=4&&checkpoint(q));}
 for(int t=0;t<10;++t)CHECK(!df_step(n,1)&&!df_step(r.get(),1)&&snap(n)==snap(r.get())&&!df_audit_logistics(n)&&provenance(n,a,0,0,0)&&provenance(n,upper,4,11,2));
 for(auto q:{n,r.get()})CHECK(!df_designate_structural_infrastructure(q,x,y,z,3,4));
 for(int t=0;t<400&&!infra_live(n,upper,1);++t)CHECK(!df_step(n,1)&&!df_step(r.get(),1)&&snap(n)==snap(r.get())&&!df_audit_logistics(n));
 CHECK(infra_live(n,a,4)&&infra_live(n,upper,1)&&n->items.size()==2&&n->items[0].state==4&&n->items[1].state==4&&checkpoint(n)&&replay(n,initial)&&write_extended_fixture(n,initial,"deconstruct_column_dependency"));
 std::cout<<"column deconstruction releases site, dependent floor retains repair; both restored tick "<<n->s.tick<<"\n";return 0;
}
static int remove_wall_stair(bool stair){
 DFConfig c{16,16,8,2,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();CHECK(general(n));auto initial=snap(n);CHECK(!df_journal_begin(n));int x=7,y=7,z=n->dwarves[0].z,a=n->index(x,y,z),stage=n->index(x+1,y,z);
 auto designate=[&](DFWorld* q){return stair?df_designate_structural_stair(q,x,y,z,2,1):df_designate_structural_wall(q,x,y,z,2);};
 auto absent=snap(n);CHECK(df_deconstruct_structural_construction(n,x,y,z)==-2&&snap(n)==absent);CHECK(!designate(n));auto pending=snap(n);CHECK(df_deconstruct_structural_construction(n,x,y,z)==-2&&snap(n)==pending);CHECK(!df_supply_structural_item(n,4,1,1,z));
 for(int t=0;t<300&&!live(n,a);++t)CHECK(!df_step(n,1)&&!df_audit_logistics(n));CHECK(live(n,a));
 // Controlled occupancy rejection without mutating the primary fixture.
 auto cp=snap(n);World occupied(df_load(cp.data(),cp.size()),df_destroy);CHECK(occupied);if(stair){occupied->dwarves[0].x=x;occupied->dwarves[0].y=y;occupied->dwarves[0].z=z;auto before=snap(occupied.get());CHECK(df_deconstruct_structural_construction(occupied.get(),x,y,z)==-2&&snap(occupied.get())==before);}
 CHECK(!df_designate_structural_stockpile(n,x-1,y,z)&&!df_deconstruct_structural_construction(n,x,y,z)&&released(n,a,stage)&&n->items[0].state!=4&&checkpoint(n));
 for(int t=0;t<10;++t)CHECK(!df_step(n,1)&&!df_audit_logistics(n)&&provenance(n,a,0,0,0)&&!n->tiles[a].stairs&&!n->solid(a));
 CHECK(!designate(n));for(int t=0;t<300&&!live(n,a);++t)CHECK(!df_step(n,1)&&!df_audit_logistics(n));std::cout<<"final tick="<<n->s.tick<<" live="<<live(n,a)<<" item state="<<n->items[0].state<<" tile="<<n->items[0].tile<<"\n";CHECK(live(n,a)&&provenance(n,a,2,stair?8:7,1)&&n->items.size()==1);CHECK(checkpoint(n)&&replay(n,initial)&&write_extended_fixture(n,initial,stair?"deconstruct_stair":"deconstruct_wall"));
 DFCommand malformed{0,128,a,1,0};CHECK(!df_replay(initial.data(),initial.size(),&malformed,1,0));std::cout<<(stair?"stair":"wall")<<" original UID reused at tick "<<n->s.tick<<"\n";return 0;
}
int main(int argc,char** argv){std::string m=argc>1?argv[1]:"wall";return m=="column"?remove_column():m=="floor"?remove_surface(1):m=="platform"?remove_surface(2):m=="bridge"?remove_surface(3):remove_wall_stair(m=="stair");}
