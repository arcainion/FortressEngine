#define FE_STAGE542_NO_MAIN
#include "../stage542/qualification.cpp"

static int dependent_projects(){
 DFConfig cfg{16,16,8,4,42};World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();
 auto origin=snap(n);CHECK(!origin.empty()&&!df_journal_begin(n)&&modes(n)&&!df_enable_structural_history(n)&&!df_enable_strict_repair_claims(n)&&!df_enable_fair_construction_scheduling(n));
 CHECK(!enable_construction_projects(n)&&!enable_construction_projects(n));
 int z=n->dwarves[0].z;int a=n->index(7,7,z),b=n->index(11,7,z),c=n->index(7,11,z);
 CHECK(!df_designate_structural_wall(n,7,7,z,2)&&!df_designate_structural_wall(n,11,7,z,2)&&!df_designate_structural_wall(n,7,11,z,2));
 uint32_t first=0,second=0;
 CHECK(!create_construction_project(n,1,{uint32_t(b),uint32_t(a)},{},&first)&&first==1);
 CHECK(!create_construction_project(n,9,{uint32_t(c)},{first},&second)&&second==2);
 CHECK(!df_supply_structural_item(n,4,1,1,z)&&!df_supply_structural_item(n,4,1,2,z)&&!df_supply_structural_item(n,4,2,1,z));
 auto cp=snap(n);CHECK(!cp.empty()&&cp[4]==173&&checkpoint(n));
 int j=df_journal_count(n);CHECK(change_construction_project(n,second,215)==-2&&change_construction_project(n,first,216)==-2&&df_abandon_structural_construction(n,7,7,z)==-2&&snap(n)==cp&&df_journal_count(n)==j);
 for(int t=0;t<12;++t)CHECK(!df_step(n,1)&&!df_audit_logistics(n));
 for(const auto& item:n->items)CHECK(item.state==0||item.state==3);
 CHECK(!change_construction_project(n,first,215));
 auto built=[&](int t){auto p=n->pos(t);int r=0,u=0;return df_get_construction_provenance(n,p[0],p[1],p[2],&r,&u)==2&&r==7&&u>0;};
 bool overlap=false;World clone(nullptr,df_destroy);
 for(int t=0;t<500&&!(built(a)&&built(b));++t){
  CHECK(!df_step(n,1)&&!df_audit_logistics(n)&&!built(c));
  if(clone)CHECK(!df_step(clone.get(),1)&&snap(n)==snap(clone.get()));
  unsigned carriers=0;for(auto v:n->items)carriers+=v.state==1||v.state==2;
  if(!overlap&&carriers>=2){auto active=snap(n);clone.reset(df_load(active.data(),uint32_t(active.size())));CHECK(clone&&snap(clone.get())==active);overlap=true;}
 }
 CHECK(overlap&&built(a)&&built(b)&&!built(c)&&!change_construction_project(n,first,216)&&!change_construction_project(n,second,215));
 for(int t=0;t<500&&!built(c);++t)CHECK(!df_step(n,1)&&!df_audit_logistics(n));
 CHECK(built(c)&&!change_construction_project(n,second,216)&&n->items.size()==3&&n->constructionProjects->next_id()==3);
 CHECK(checkpoint(n)&&replay_equal(n,origin));
 auto final=snap(n);auto commands=journal_of(n);
 for(auto& cmd:commands)if(cmd.kind==213){cmd.kind=214;break;}
 World invalid(df_replay(origin.data(),uint32_t(origin.size()),commands.data(),int(commands.size()),n->s.tick),df_destroy);
 CHECK(!invalid&&snap(n)==final);
 std::cout<<"PASS Stage577 dependent draft_gate=PASS overlap=PASS physical_completion=PASS dependency=PASS checkpoint_replay=PASS malformed_frame=PASS tick="<<n->s.tick<<"\n";return 0;
}
static int cancellation(){
 DFConfig cfg{16,16,8,2,42};World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();
 auto origin=snap(n);CHECK(!origin.empty()&&!df_journal_begin(n)&&modes(n)&&!df_enable_structural_history(n)&&!df_enable_strict_repair_claims(n)&&!df_enable_fair_construction_scheduling(n)&&!enable_construction_projects(n));
 int z=n->dwarves[0].z,a=n->index(7,7,z),b=n->index(11,7,z);
 CHECK(!df_designate_structural_wall(n,7,7,z,2)&&!df_designate_structural_wall(n,11,7,z,2));
 uint32_t id=0;CHECK(!create_construction_project(n,5,{uint32_t(a),uint32_t(b)},{},&id)&&!change_construction_project(n,id,215)&&!df_supply_structural_item(n,4,1,1,z));
 for(int t=0;t<300&&n->items[0].state!=1&&n->items[0].state!=2;++t)CHECK(!df_step(n,1)&&!df_audit_logistics(n));
 CHECK(n->items[0].state==1||n->items[0].state==2);auto before=snap(n);int j=df_journal_count(n);
 fail_after=0;int rc=change_construction_project(n,id,217);fail_after=-1;
 CHECK(rc==-3&&snap(n)==before&&df_journal_count(n)==j);
 CHECK(!change_construction_project(n,id,217)&&!n->construction_owned(a)&&!n->construction_owned(b)&&!n->constructionProjects->owner(a)&&!n->constructionProjects->owner(b)&&n->items[0].uid==1&&n->items[0].state==0&&!n->items[0].worker);
 CHECK(!df_designate_structural_wall(n,7,7,z,2));uint32_t next=0;
 CHECK(!create_construction_project(n,1,{uint32_t(a)},{},&next)&&next==2&&!change_construction_project(n,next,215)&&wait_built(n,7,7,z,7,1)&&!change_construction_project(n,next,216));
 CHECK(checkpoint(n)&&replay_equal(n,origin)&&!df_audit_logistics(n));
 std::cout<<"PASS Stage577 cancellation rollback=PASS physical_release=PASS stable_id=PASS original_uid=PASS replay=PASS tick="<<n->s.tick<<"\n";return 0;
}
int main(int argc,char** argv){std::string mode=argc>1?argv[1]:"dependent";return mode=="dependent"?dependent_projects():mode=="cancellation"?cancellation():1;}
