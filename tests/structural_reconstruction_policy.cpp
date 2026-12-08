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
static int suppression(){
 DFConfig c{16,16,8,2,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();CHECK(policy(n));auto initial=snap(n);CHECK(initial[4]==98&&!df_journal_begin(n));int x=7,y=7,z=n->dwarves[0].z,a=n->index(x,y,z),stage=n->index(x-1,y,z);
 CHECK(!df_designate_structural_stair(n,x,y,z,1,1)&&!df_supply_structural_item(n,4,1,1,z));for(int t=0;t<300&&!live(n,a);++t)CHECK(!df_step(n,1)&&!df_audit_logistics(n));CHECK(live(n,a)&&enabled_at(n,a,1)&&!df_designate_structural_stockpile(n,x-2,y,z));
 CHECK(!df_remove_stairs(n,x,y,z)&&!live(n,a)&&enabled_at(n,a,0));for(int t=0;t<40;++t)CHECK(!df_step(n,1)&&!df_audit_logistics(n)&&!live(n,a)&&n->structuralWorkshops.at(stage).orders==0);
 auto cp=snap(n);World r(df_load(cp.data(),cp.size()),df_destroy);CHECK(r&&snap(r.get())==cp&&enabled_at(r.get(),a,0));auto bad=cp;overwrite(bad,16,UINT32_MAX);CHECK(!df_load(bad.data(),bad.size()));bad=cp;overwrite(bad,16,uint32_t(stage));CHECK(!df_load(bad.data(),bad.size()));
 CHECK(df_queue_structural_recipe(n,x-1,y,z,1)==-2);for(auto q:{n,r.get()})CHECK(!df_set_reconstruction_enabled(q,x,y,z,1));
 // Wait for the original kit to be physically carried towards the build site.
 auto carrying=[&](){return n->items[0].state==2&&n->items[0].destination==stage;};
 for(int t=0;t<200&&!carrying();++t)CHECK(!df_step(n,1)&&!df_step(r.get(),1)&&snap(n)==snap(r.get())&&!df_audit_logistics(n));CHECK(carrying());auto cancelTick=n->s.tick;
 for(auto q:{n,r.get()}){CHECK(!df_set_reconstruction_enabled(q,x,y,z,0)&&enabled_at(q,a,0)&&q->items[0].state==0&&q->items[0].worker==0&&q->items[0].destination==-1&&q->structuralWorkshops.at(stage).orders==0&&!df_audit_logistics(q));}
 CHECK(snap(n)==snap(r.get())&&checkpoint(n));for(int t=0;t<15;++t)CHECK(!df_step(n,1)&&!df_step(r.get(),1)&&snap(n)==snap(r.get())&&!live(n,a));
 for(auto q:{n,r.get()})CHECK(!df_set_reconstruction_enabled(q,x,y,z,1));for(int t=0;t<300&&!live(n,a);++t)CHECK(!df_step(n,1)&&!df_step(r.get(),1)&&snap(n)==snap(r.get())&&!df_audit_logistics(n));
 CHECK(live(n,a)&&n->builtKits.at(a).item==0&&n->items.size()==1&&n->items[0].uid==1&&checkpoint(n)&&replay(n,initial)&&write_extended_fixture(n,initial,"reconstruction_policy_suppression"));std::cout<<"active carried kit cancelled tick="<<cancelTick<<" reconstructed tick="<<n->s.tick<<" UID=1\n";return 0;
}
static int foundation(){
 DFConfig c{16,16,8,2,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();CHECK(policy(n));auto initial=snap(n);CHECK(!df_journal_begin(n));int x=7,y=7,z=n->dwarves[0].z,a=n->index(x,y,z),upper=n->index(x,y,z+1);
 CHECK(!df_place_wall(n,x-1,y,z)&&stairs(n,x-2,y,z)&&stairs(n,x-2,y,z+1));
 CHECK(!df_designate_structural_wall(n,x,y,z,3)&&!df_supply_structural_item(n,4,1,1,z));for(int t=0;t<300&&!live(n,a);++t)CHECK(!df_step(n,1)&&!df_audit_logistics(n));CHECK(live(n,a)&&n->solid(a));
 CHECK(!df_designate_structural_stair(n,x,y,z+1,1,1)&&!df_supply_structural_item(n,4,1,1,z));for(int t=0;t<400&&!live(n,upper);++t)CHECK(!df_step(n,1)&&!df_audit_logistics(n));CHECK(live(n,upper)&&n->tiles[upper].stairs==2&&n->items.size()==2);std::cout<<"built wall and supported stair at "<<n->s.tick<<std::endl;
 CHECK(!df_designate_structural_stockpile(n,x+1,y,z)&&!df_designate_structural_stockpile(n,x+2,y,z));
 CHECK(!df_fluid_excavate(n,x,y,z)&&!live(n,a)&&!live(n,upper));CHECK(!df_step(n,1)&&!df_audit_logistics(n)&&enabled_at(n,a,1)&&enabled_at(n,upper,1));
 auto cp=snap(n);World r(df_load(cp.data(),cp.size()),df_destroy);CHECK(r&&snap(r.get())==cp);int wallTick=-1,stairTick=-1;
 for(int t=0;t<400&&!live(n,upper);++t){CHECK(!df_step(n,1)&&!df_step(r.get(),1)&&snap(n)==snap(r.get())&&!df_audit_logistics(n));if(wallTick<0&&live(n,a))wallTick=n->s.tick;if(t%30==0)std::cout<<"tick "<<n->s.tick<<" wall "<<live(n,a)<<" stair "<<live(n,upper)<<" kit states "<<n->items[0].state<<","<<n->items[1].state<<std::endl;}
 stairTick=n->s.tick;CHECK(wallTick>0&&live(n,a)&&live(n,upper)&&stairTick>wallTick&&n->items.size()==2&&n->builtKits.at(a).item==0&&n->builtKits.at(upper).item==1&&checkpoint(n)&&replay(n,initial)&&write_extended_fixture(n,initial,"reconstruction_policy_foundation"));std::cout<<"wall restored tick="<<wallTick<<" stair restored tick="<<stairTick<<" original UIDs preserved\n";return 0;
}
static int site_isolation(){
 DFConfig c{16,16,8,2,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();CHECK(policy(n));auto initial=snap(n);CHECK(!df_journal_begin(n));int z=n->dwarves[0].z,a=n->index(7,7,z),b=n->index(10,10,z);
 for(int target:{a,b}){auto p=n->pos(target);CHECK(!df_designate_structural_wall(n,p[0],p[1],z,1)&&!df_supply_structural_item(n,4,1,1,z));for(int t=0;t<300&&!live(n,target);++t)CHECK(!df_step(n,1)&&!df_audit_logistics(n));CHECK(live(n,target));}
 CHECK(!df_designate_structural_stockpile(n,5,7,z)&&!df_designate_structural_stockpile(n,8,10,z));
 CHECK(!df_set_reconstruction_enabled(n,7,7,z,0)&&enabled_at(n,a,0)&&enabled_at(n,b,1));
 CHECK(!df_fluid_excavate(n,7,7,z)&&!df_fluid_excavate(n,10,10,z)&&!live(n,a)&&!live(n,b));
 for(int t=0;t<300&&!live(n,b);++t)CHECK(!df_step(n,1)&&!df_audit_logistics(n)&&!live(n,a));CHECK(live(n,b)&&!live(n,a)&&n->items.size()==2);auto first=n->s.tick;
 // Two sorted suppression entries, including a still intact wall. Duplicate and out-of-order records must fail even with a valid checksum.
 CHECK(!df_set_reconstruction_enabled(n,10,10,z,0));auto cp=snap(n);CHECK(cp[12]==2&&checkpoint(n));auto bad=cp;overwrite(bad,20,uint32_t(a));CHECK(!df_load(bad.data(),bad.size()));bad=cp;overwrite(bad,16,uint32_t(b));overwrite(bad,20,uint32_t(a));CHECK(!df_load(bad.data(),bad.size()));
 CHECK(!df_set_reconstruction_enabled(n,7,7,z,1));for(int t=0;t<300&&!live(n,a);++t)CHECK(!df_step(n,1)&&!df_audit_logistics(n)&&live(n,b));
 CHECK(live(n,a)&&live(n,b)&&enabled_at(n,a,1)&&enabled_at(n,b,0)&&n->items.size()==2&&n->builtKits.at(a).item!=n->builtKits.at(b).item&&checkpoint(n)&&replay(n,initial)&&write_extended_fixture(n,initial,"reconstruction_policy_isolation"));std::cout<<"independent site restored tick="<<first<<" suppressed site resumed tick="<<n->s.tick<<" two original resources conserved\n";return 0;
}
static int policy_activation(){DFConfig c{16,16,8,2,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();CHECK(df_enable_reconstruction_policy(n)==-2&&enable_repair(n));auto initial=snap(n);CHECK(initial[4]==97&&!df_journal_begin(n)&&!df_enable_reconstruction_policy(n)&&!df_enable_reconstruction_policy(n));auto cp=snap(n);CHECK(cp[4]==98&&checkpoint(n)&&replay(n,initial)&&write_extended_fixture(n,initial,"reconstruction_policy_activation"));CHECK(df_set_reconstruction_enabled(n,0,0,0,1)==-2&&df_set_reconstruction_enabled(n,0,0,0,2)==-1&&snap(n)==cp);DFCommand bad{0,124,1,0,0};CHECK(!df_replay(initial.data(),initial.size(),&bad,1,0));bad={0,125,0,2,0};CHECK(!df_replay(cp.data(),cp.size(),&bad,1,0));auto corrupt=cp;overwrite(corrupt,12,1);CHECK(!df_load(corrupt.data(),corrupt.size()));return 0;}
int main(int argc,char** argv){std::string m=argc>1?argv[1]:"suppression";return m=="isolation"?site_isolation():m=="foundation"?foundation():m=="activation"?policy_activation():suppression();}
