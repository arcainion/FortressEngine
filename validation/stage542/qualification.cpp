#define FE_STAGE535_NO_MAIN
#include "../stage535/qualification.cpp"
#include <exception>
#include <cstdio>

// Allocation-free diagnostic context, including unexpected noexcept termination.
static const char* lifecycle_fault_phase="outside injection";
static long lifecycle_fault_point=-1;
static void lifecycle_diagnostics(){
 std::set_terminate([](){std::fprintf(stderr,"LIFECYCLE_TERMINATE phase=%s point=%ld remaining=%ld forbid=%d\n",lifecycle_fault_phase,lifecycle_fault_point,fail_after,int(forbid_alloc));std::fflush(stderr);std::abort();});
}
static void arm_lifecycle_fault(const char* phase,long point){
 lifecycle_fault_phase=phase;lifecycle_fault_point=point;
 std::fprintf(stderr,"LIFECYCLE_INJECT phase=%s point=%ld\n",phase,point);std::fflush(stderr);fail_after=point;
}
static void disarm_lifecycle_fault(){fail_after=-1;lifecycle_fault_phase="outside injection";lifecycle_fault_point=-1;}

static bool state(DFWorld* w,int x,int y,int z,int expected,int recipe,int uid){
 int r=-1,u=-1;return df_get_construction_provenance(w,x,y,z,&r,&u)==expected&&r==recipe&&u==uid;
}
static bool released_site(DFWorld* w,int target,int stage){
 auto p=w->pos(target);
 return state(w,p[0],p[1],p[2],0,0,0)&&!w->construction_owned(target)&&!w->constructionTargets.count(stage)&&!w->structuralWorkshops.count(stage)&&!w->structuralStockpiles.count(stage)&&!w->freeStockpiles.count(stage)&&!df_audit_logistics(w);
}
static int edit(DFWorld* w,int target,bool demolition,bool legacy=false){
 auto p=w->pos(target);
 if(demolition)return legacy?deconstruct_construction_unchecked(w,p[0],p[1],p[2]):df_deconstruct_structural_construction(w,p[0],p[1],p[2]);
 return legacy?abandon_construction_unchecked(w,p[0],p[1],p[2]):df_abandon_structural_construction(w,p[0],p[1],p[2]);
}
static bool command_equal(const std::vector<DFCommand>& a,const std::vector<DFCommand>& b){
 if(a.size()!=b.size())return false;
 for(size_t i=0;i<a.size();++i)if(std::tie(a[i].tick,a[i].kind,a[i].a,a[i].b,a[i].c)!=std::tie(b[i].tick,b[i].kind,b[i].a,b[i].b,b[i].c))return false;
 return true;
}
static std::vector<DFCommand> journal_of(DFWorld* w){
 std::vector<DFCommand> out(df_journal_count(w));
 if(df_journal_copy(w,out.data(),int(out.size()))!=int(out.size()))throw std::runtime_error("journal");
 return out;
}
static int lifecycle_faults(DFWorld* source,int target,bool demolition,const char* phase){
 auto cp=snap(source);CHECK(!cp.empty());
 World control(df_load(cp.data(),uint32_t(cp.size())),df_destroy),legacy(df_load(cp.data(),uint32_t(cp.size())),df_destroy);
 CHECK(control&&legacy&&!df_journal_begin(control.get())&&!df_journal_begin(legacy.get()));
 size_t begin=scalar_allocations;
 CHECK(!edit(control.get(),target,demolition));
 size_t allocations=scalar_allocations-begin;
 auto expected=snap(control.get());auto commands=journal_of(control.get());
 CHECK(!expected.empty()&&allocations>8&&commands.size()==1&&commands[0].kind==(demolition?128:127)&&commands[0].a==target&&!commands[0].b&&!commands[0].c);
 CHECK(!edit(legacy.get(),target,demolition,true)&&snap(legacy.get())==expected&&command_equal(journal_of(legacy.get()),commands));
 std::set<size_t> points;for(size_t i=0;i<std::min<size_t>(16,allocations);++i)points.insert(i);
 for(size_t i=1;i<=std::min<size_t>(16,allocations);++i)points.insert(allocations-i);
 for(size_t i=1;i<16;++i)points.insert(allocations*i/16);
 unsigned rejected=0,completed=0;
 for(auto k:points){
  World w(df_load(cp.data(),uint32_t(cp.size())),df_destroy);CHECK(w&&!df_journal_begin(w.get()));
  arm_lifecycle_fault(phase,long(k));int rc=edit(w.get(),target,demolition);disarm_lifecycle_fault();
  if(rc){
   CHECK(rc==-3&&snap(w.get())==cp&&journal_of(w.get()).empty()&&!df_audit_logistics(w.get()));++rejected;
   CHECK(!edit(w.get(),target,demolition));
  }else ++completed;
  CHECK(snap(w.get())==expected&&command_equal(journal_of(w.get()),commands)&&!df_audit_logistics(w.get()));
 }
 CHECK(rejected>=8);
 std::cout<<"LIFECYCLE_FAULTS phase="<<phase<<" allocations="<<allocations<<" sampled="<<points.size()<<" rejected="<<rejected<<" completed="<<completed<<" rollback=PASS retry=PASS legacy_bytes=PASS\n";
 return 0;
}
static int cancel_phases(){
 DFConfig cfg{16,16,8,2,42};World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();auto origin=snap(n);
 CHECK(!origin.empty()&&!df_journal_begin(n)&&modes(n)&&!df_enable_structural_history(n));
 int x=7,y=7,z=n->dwarves[0].z,a=n->index(x,y,z),stage=n->index(x+1,y,z);
 auto design=[&](){return !df_designate_structural_wall(n,x,y,z,2);};
 CHECK(design()&&state(n,x,y,z,1,7,0));
 CHECK(!lifecycle_faults(n,a,false,"unstarted")&&!edit(n,a,false)&&released_site(n,a,stage));
 auto absent=snap(n);int j=df_journal_count(n);
 forbid_alloc=true;int rc=edit(n,a,false);forbid_alloc=false;CHECK(!rc&&snap(n)==absent&&df_journal_count(n)==j);
 CHECK(design()&&!df_supply_structural_item(n,4,1,1,z));
 // Observe three distinct physical ownership/processing boundaries on
 // successive public designations of the same original kit.
 for(int phase=1;phase<=3;++phase){
  auto ready=[&](){const auto& v=n->items[0];if(v.destination!=stage)return false;
   return phase==1?v.state==1:phase==2?v.state==2&&v.tile!=stage:v.state==2&&v.tile==stage&&n->structuralWorkshops.at(stage).progress>0;};
  for(int t=0;t<400&&!ready();++t)CHECK(!df_step(n,1)&&!df_audit_logistics(n));
  CHECK(ready()&&n->items[0].uid==1);
  const int physicalTile=n->items[0].tile;const auto tick=n->s.tick;
  CHECK(!lifecycle_faults(n,a,false,phase==1?"reserved":phase==2?"carried":"processing"));
  auto before=snap(n);World clone(df_load(before.data(),uint32_t(before.size())),df_destroy);CHECK(clone&&snap(clone.get())==before);
  CHECK(!edit(n,a,false)&&!edit(clone.get(),a,false)&&snap(n)==snap(clone.get())&&released_site(n,a,stage));
  CHECK(n->items.size()==1&&n->items[0].uid==1&&n->items[0].state==0&&!n->items[0].worker&&n->items[0].destination==-1&&n->items[0].tile==physicalTile);
  CHECK(checkpoint(n)&&replay_equal(n,origin)&&design());
  std::cout<<"CANCEL_PHASE phase="<<phase<<" tick="<<tick<<" uid=1 physical_tile="<<physicalTile<<" released=PASS\n";
 }
 CHECK(wait_built(n,x,y,z,7,1)&&n->items.size()==1);
 auto built=snap(n);j=df_journal_count(n);forbid_alloc=true;rc=edit(n,a,false);forbid_alloc=false;
 CHECK(rc==-2&&snap(n)==built&&df_journal_count(n)==j&&checkpoint(n)&&replay_equal(n,origin)&&paged_exact(n));
 std::cout<<"CANCEL_PHASES unstarted=PASS reserved=PASS carried=PASS processing=PASS original_uid=1 live_rejected=PASS replay=PASS tick="<<n->s.tick<<"\n";return 0;
}
static int demolish_wall(){
 DFConfig cfg{16,16,8,2,42};World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();auto origin=snap(n);CHECK(!origin.empty()&&!df_journal_begin(n)&&modes(n)&&!df_enable_structural_history(n));
 int x=7,y=7,z=n->dwarves[0].z,a=n->index(x,y,z),stage=n->index(x+1,y,z);
 CHECK(!df_designate_structural_wall(n,x,y,z,2)&&!df_supply_structural_item(n,4,1,1,z)&&wait_built(n,x,y,z,7,1));
 CHECK(!df_designate_structural_stockpile(n,x-1,y,z));
 auto cp=snap(n);DFDeconstructionImpact impact{};CHECK(!df_preview_structural_deconstruction(n,x,y,z,&impact)&&snap(n)==cp&&!impact.dependent_losses&&!impact.workers_affected);
 CHECK(!lifecycle_faults(n,a,true,"live_wall"));
 CHECK(!df_guarded_structural_deconstruction(n,x,y,z)&&released_site(n,a,stage)&&!n->solid(a)&&n->items.size()==1&&n->items[0].uid==1&&n->items[0].state!=4);
 auto gone=snap(n);int j=df_journal_count(n);forbid_alloc=true;int rc=edit(n,a,true);forbid_alloc=false;
 CHECK(rc==-2&&snap(n)==gone&&df_journal_count(n)==j);
 for(int t=0;t<200&&n->items[0].state!=3;++t)CHECK(!df_step(n,1)&&!df_audit_logistics(n));
 CHECK(n->items[0].state==3&&n->items[0].uid==1);
 std::cout<<"WALL_SALVAGE stored_tick="<<n->s.tick<<" tile="<<n->items[0].tile<<"\n";
 CHECK(!df_designate_structural_wall(n,x,y,z,2));
 CHECK(wait_built(n,x,y,z,7,1));CHECK(n->items.size()==1);CHECK(checkpoint(n));CHECK(replay_equal(n,origin));CHECK(paged_exact(n));
 std::cout<<"DEMOLISH_WALL preview=PASS guard=PASS salvage=PASS rebuilt_original=PASS replay=PASS tick="<<n->s.tick<<"\n";return 0;
}
static int demolish_dependency(){
 DFConfig cfg{16,16,8,2,42};World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();auto origin=snap(n);CHECK(!origin.empty()&&!df_journal_begin(n)&&modes(n)&&!df_enable_structural_history(n));
 int x=7,y=7,z=n->dwarves[0].z,a=n->index(x,y,z),upper=n->index(x,y,z+1);
 CHECK(!df_place_wall(n,x-1,y,z)&&!df_set_stairs(n,x-2,y,z)&&!df_set_stairs(n,x-2,y,z+1));
 CHECK(!df_designate_structural_infrastructure(n,x,y,z,3,4)&&!df_supply_structural_item(n,4,1,1,z)&&wait_built(n,x,y,z,14,1));
 CHECK(!df_designate_structural_infrastructure(n,x,y,z+1,1,1)&&!df_supply_structural_item(n,4,1,1,z)&&wait_built(n,x,y,z+1,11,2));
 CHECK(!df_designate_structural_stockpile(n,x+1,y,z)&&!df_designate_structural_stockpile(n,x+2,y,z));
 const int stage=n->reconstruction_stage(a);auto cp=snap(n);int j=df_journal_count(n);DFDeconstructionImpact impact{};
 CHECK(!df_preview_structural_deconstruction(n,x,y,z,&impact)&&impact.dependent_losses==1&&snap(n)==cp&&df_guarded_structural_deconstruction(n,x,y,z)==-2&&snap(n)==cp&&df_journal_count(n)==j);
 CHECK(!lifecycle_faults(n,a,true,"dependent_column"));
 CHECK(!edit(n,a,true)&&released_site(n,a,stage)&&state(n,x,y,z+1,3,11,2)&&!n->walkable(upper)&&n->items[0].uid==1&&n->items[0].state!=4);
 for(int t=0;t<10;++t)CHECK(!df_step(n,1)&&!df_audit_logistics(n));
 CHECK(state(n,x,y,z,0,0,0)&&state(n,x,y,z+1,4,11,2));
 CHECK(!df_designate_structural_infrastructure(n,x,y,z,3,4));
 for(int t=0;t<400&&!((state(n,x,y,z,2,14,1)||state(n,x,y,z,2,14,2))&&(state(n,x,y,z+1,2,11,1)||state(n,x,y,z+1,2,11,2)));++t){
  CHECK(!df_step(n,1)&&!df_audit_logistics(n));
  if(t%25==0)std::cout<<"DEPENDENCY_PROGRESS tick="<<n->s.tick<<" kit1="<<n->items[0].state<<","<<n->items[0].tile<<","<<n->items[0].destination<<" kit2="<<n->items[1].state<<","<<n->items[1].tile<<","<<n->items[1].destination<<"\n";
 }
 // Permanent abandonment forgets the column's original site claim. Legacy
 // non-bridge reconstruction can select a spare during original transport.
 // Qualify the observed fallback explicitly, not exact-site restoration.
 int cr=0,cu=0,fr=0,fu=0;
 CHECK(df_get_construction_provenance(n,x,y,z,&cr,&cu)==2&&cr==14);
 CHECK(df_get_construction_provenance(n,x,y,z+1,&fr,&fu)==2&&fr==11);
 CHECK(cu!=fu&&std::set<int>({cu,fu})==std::set<int>({1,2})&&n->items.size()==2);
 CHECK(n->items[0].state==4&&n->items[1].state==4);
 CHECK(checkpoint(n));CHECK(replay_equal(n,origin));CHECK(paged_exact(n));
 std::cout<<"DEMOLISH_DEPENDENCY guard_rejected=PASS floor_destroyed=PASS uid_set=PASS column_uid="<<cu<<" floor_uid="<<fu<<" exact_site_identity="<<(cu==1?"PASS":"LEGACY_FALLBACK")<<" replay=PASS tick="<<n->s.tick<<"\n";return 0;
}
#ifndef FE_STAGE542_NO_MAIN
int main(int argc,char** argv){
 lifecycle_diagnostics();std::cout<<std::unitbuf;std::cerr<<std::unitbuf;std::string mode=argc>1?argv[1]:"cancel";
 int rc=mode=="cancel"?cancel_phases():mode=="wall"?demolish_wall():mode=="dependency"?demolish_dependency():1;
 if(!rc)std::cout<<"PASS Stage542 "<<mode<<'\n';return rc;
}

#endif
