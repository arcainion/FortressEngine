#define FE_STAGE542_NO_MAIN
#include "../stage542/qualification.cpp"

// All authoritative mutations use public commands. Internal reads only
// observe site ownership, physical UID and worker reservation state.
static int shared_shortage(){
 DFConfig cfg{16,16,8,2,42};World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();
 auto origin=snap(n);CHECK(!origin.empty()&&!df_journal_begin(n)&&modes(n)&&!df_enable_structural_history(n)&&!df_enable_fair_construction_scheduling(n));
 int z=n->dwarves[0].z,a=n->index(7,7,z),b=n->index(11,7,z),sa=n->index(8,7,z),sb=n->index(12,7,z);
 CHECK(!df_designate_structural_wall(n,7,7,z,2)&&!df_designate_structural_wall(n,11,7,z,2));
 CHECK(n->explicit_construction_stage(a)==sa&&n->explicit_construction_stage(b)==sb&&n->explicit_construction_ownership_valid());
 auto before=snap(n);int commands=df_journal_count(n);
 // Same target from a different worksite, and different target from same worksite.
 CHECK(df_designate_structural_wall(n,7,7,z,1)==-2&&df_designate_structural_wall(n,9,7,z,1)==-2);
 CHECK(snap(n)==before&&df_journal_count(n)==commands&&checkpoint(n));
 CHECK(!df_supply_structural_item(n,4,1,1,z));
 for(int t=0;t<300&&n->items[0].state!=1&&n->items[0].state!=2;++t)CHECK(!df_step(n,1)&&!df_audit_logistics(n));
 CHECK(n->items.size()==1&&(n->items[0].state==1||n->items[0].state==2));
 int owner=n->items[0].destination,loser=owner==sa?sb:sa;
 CHECK(owner==sa||owner==sb);
 int cancelled=owner==sa?a:b,peer=owner==sa?b:a;
 CHECK(n->structuralWorkshops.at(owner).orders==1&&n->structuralWorkshops.at(loser).orders==1&&n->freeStockpiles.count(loser));
 auto active=snap(n);World clone(df_load(active.data(),uint32_t(active.size())),df_destroy);
 CHECK(clone&&snap(clone.get())==active);
 auto c=n->pos(cancelled),q=n->pos(peer);
 CHECK(!df_abandon_structural_construction(n,c[0],c[1],c[2])&&!df_abandon_structural_construction(clone.get(),c[0],c[1],c[2]));
 CHECK(snap(n)==snap(clone.get())&&released_site(n,cancelled,owner)&&n->explicit_construction_stage(peer)==loser);
 CHECK(n->items[0].uid==1&&n->items[0].state==0&&!n->items[0].worker&&n->items[0].destination==-1);
 for(int t=0;t<500&&!state(n,q[0],q[1],q[2],2,7,1);++t){
  CHECK(!df_step(n,1)&&!df_step(clone.get(),1)&&!df_audit_logistics(n)&&snap(n)==snap(clone.get()));
 }
 CHECK(state(n,q[0],q[1],q[2],2,7,1)&&n->items.size()==1&&n->items[0].state==4);
 CHECK(!df_designate_structural_wall(n,c[0],c[1],c[2],2)&&!df_supply_structural_item(n,4,1,1,z));
 CHECK(wait_built(n,c[0],c[1],c[2],7,2)&&state(n,q[0],q[1],q[2],2,7,1)&&n->items.size()==2);
 CHECK(n->explicit_construction_stage(cancelled)==owner&&n->explicit_construction_ownership_valid()&&checkpoint(n)&&replay_equal(n,origin));
 std::cout<<"SHARED_SHORTAGE target_conflict=PASS worksite_conflict=PASS reservation=PASS cancellation=PASS peer_uid=1 readmitted_uid=2 replay=PASS tick="<<n->s.tick<<"\n";
 return 0;
}
static int overlapping(){
 DFConfig cfg{16,16,8,4,42};World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();
 auto origin=snap(n);CHECK(!origin.empty()&&!df_journal_begin(n)&&modes(n)&&!df_enable_structural_history(n)&&!df_enable_fair_construction_scheduling(n));
 int z=n->dwarves[0].z;
 CHECK(!df_designate_structural_wall(n,7,7,z,2)&&!df_designate_structural_wall(n,11,7,z,2));
 CHECK(!df_supply_structural_item(n,4,1,1,z)&&!df_supply_structural_item(n,4,1,2,z));
 bool overlap=false;World clone(nullptr,df_destroy);
 for(int t=0;t<500;++t){
  CHECK(!df_step(n,1)&&!df_audit_logistics(n));
  if(clone)CHECK(!df_step(clone.get(),1)&&snap(n)==snap(clone.get()));
  auto& a=n->items[0];auto& b=n->items[1];
  if(!overlap&&(a.state==1||a.state==2)&&(b.state==1||b.state==2)){
   CHECK(a.worker!=b.worker&&a.destination!=b.destination&&a.worker&&b.worker);
   auto cp=snap(n);clone.reset(df_load(cp.data(),uint32_t(cp.size())));CHECK(clone&&snap(clone.get())==cp);overlap=true;
  }
  if(a.state==4&&b.state==4)break;
 }
 CHECK(overlap&&clone&&n->items[0].state==4&&n->items[1].state==4&&n->builtKits.size()==2);
 int ra=0,rb=0,ua=0,ub=0;
 CHECK(df_get_construction_provenance(n,7,7,z,&ra,&ua)==2&&df_get_construction_provenance(n,11,7,z,&rb,&ub)==2&&ra==7&&rb==7&&ua!=ub&&(ua==1||ua==2)&&(ub==1||ub==2));
 CHECK(checkpoint(n)&&replay_equal(n,origin));
 std::cout<<"OVERLAP distinct_workers=PASS distinct_destinations=PASS exact_uid_set=PASS checkpoint_suffix=PASS replay=PASS tick="<<n->s.tick<<"\n";return 0;
}
int main(int argc,char** argv){
 std::cout<<std::unitbuf;std::cerr<<std::unitbuf;
 std::string mode=argc>1?argv[1]:"shortage";
 int rc=mode=="shortage"?shared_shortage():mode=="overlap"?overlapping():1;
 if(!rc)std::cout<<"PASS Stage575 "<<mode<<"\n";return rc;
}
