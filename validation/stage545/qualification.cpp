#define FE_STAGE544_NO_MAIN
#include "../stage544/qualification.cpp"

// A mixed group must reject before copying the world or altering an active
// kit. One member is already installed and the other is genuinely carried.
static int mixed_group(){
 DFConfig cfg{16,16,8,3,42};World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();auto origin=snap(n);
 CHECK(!origin.empty()&&!df_journal_begin(n)&&modes(n)&&!df_enable_structural_history(n));
 int z=n->dwarves[0].z,a=n->index(5,5,z),b=n->index(10,5,z),sb=n->index(10,6,z);
 CHECK(!df_designate_structural_wall(n,5,5,z,4)&&!df_supply_structural_item(n,4,1,1,z)&&wait_built(n,5,5,z,7,1));
 CHECK(!df_designate_structural_wall(n,10,5,z,4)&&!df_supply_structural_item(n,4,2,1,z));
 for(int t=0;t<300&&n->items[1].state!=2;++t)CHECK(!df_step(n,1)&&!df_audit_logistics(n));
 CHECK(n->items[1].state==2&&n->items[1].destination==sb);
 auto cp=snap(n);auto j=journal_of(n);int targets[2]={b,a},reverse[2]={a,b};
 forbid_alloc=true;
 int f=abandon_construction_group(n,targets,2),g=abandon_construction_group(n,reverse,2);
 forbid_alloc=false;
 CHECK(f==-2&&g==-2&&snap(n)==cp&&command_equal(j,journal_of(n))&&!df_audit_logistics(n));
 World q(df_load(cp.data(),uint32_t(cp.size())),df_destroy);CHECK(q&&!df_journal_begin(q.get()));
 CHECK(!abandon_construction_group(n,&b,1)&&!edit(q.get(),b,false)&&snap(n)==snap(q.get()));
 CHECK(state(n,5,5,z,2,7,1)&&released_site(n,b,sb)&&n->items[1].uid==2&&n->items[1].state==0);
 CHECK(checkpoint(n)&&replay_equal(n,origin));
 std::cout<<"MIXED_GROUP live_rejected_both_orders=PASS single_member_equivalent=PASS retained_live_uid=1 replay=PASS\n";return 0;
}
int main(int argc,char** argv){
 lifecycle_diagnostics();std::cout<<std::unitbuf;std::cerr<<std::unitbuf;
 std::string mode=argc>1?argv[1]:"group_exhaustive";
 int rc=mode=="group_exhaustive"?group_cancel(true):mode=="suppression_exhaustive"?suppress_active_floor(true):mode=="mixed"?mixed_group():1;
 if(!rc)std::cout<<"PASS Stage545 "<<mode<<'\n';return rc;
}
