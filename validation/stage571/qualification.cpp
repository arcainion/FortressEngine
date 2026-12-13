#define FE_STAGE552_NO_MAIN
#include "../stage552/qualification.cpp"

// All setup and exposure use public commands. The only internal observations
// are selection of exact scheduler boundaries and diagnostics of the risk gate.
static bool boundary_complete(DFWorld* n,int site,bool strength,uint64_t failures){
 auto p=n->pos(site);
 if(strength)return n->thermalFailures==failures+1&&state(n,p[0],p[1],p[2],4,7,1)&&!n->solid(site)&&n->items[0].state!=4&&n->public_id(0)==1;
 return !n->demolitionJobs.count(site)&&!n->solid(site)&&state(n,p[0],p[1],p[2],0,0,0)&&n->items[0].state!=4&&n->public_id(0)==1;
}
static int public_late_faults(bool strength){
 DFConfig cfg{16,16,8,2,42};World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();
 auto fresh=snap(n);CHECK(!fresh.empty()&&!df_journal_begin(n)&&modes(n)&&!df_enable_structural_history(n)&&!df_enable_strict_repair_claims(n));
 int x=7,y=7,z=n->dwarves[0].z,a=n->index(x,y,z),stage=n->index(x+1,y,z);
 CHECK(!df_designate_structural_wall(n,x,y,z,2)&&!df_supply_structural_item(n,4,1,1,z)&&wait_built(n,x,y,z,7,1));
 CHECK(!df_designate_structural_stockpile(n,x-1,y,z)&&full_access(n)&&!n->automaticOverload&&!n->burial->size());
 // Settle the entry structural scanner before initiating the late risk.
 for(int t=0;t<100&&(n->structuralStage||!n->deferredCollapse.empty());++t)
  CHECK(!df_step(n,1)&&!df_audit_logistics(n)&&state(n,x,y,z,2,7,1));
 CHECK(!n->strict_structural_impact_pending()&&!n->strict_falling_impact_pending()&&!n->strict_late_structural_impact_pending());
 const uint64_t failures=n->thermalFailures;
 if(strength){
  CHECK(!df_enable_structural_magma(n)&&!df_enable_structural_strength(n)&&!n->coupledItemHeat&&n->naturalStairs.empty());
 }else CHECK(!df_queue_structural_demolition(n,x,y,z));
 CHECK(n->strict_late_structural_impact_pending());
 std::vector<uint8_t> before,after;std::vector<DFCommand> commands;uint32_t tick=0;
 unsigned heatCommands=0,doseSamples=0,lastDose=0,progress=0;bool otherGuard=false,done=false;
 for(int t=0;t<200;++t){
  if(strength){
   unsigned added=0;while(n->temperature(a)<1400&&added<32){CHECK(!df_add_heat(n,x,y,z));++added;++heatCommands;}
   auto it=n->thermalWeakening.find(0);unsigned dose=it==n->thermalWeakening.end()?0:it->second;
   CHECK(dose>=lastDose&&dose<DFWorld::thermalStrengthLimit);
   if(dose>lastDose)++doseSamples;lastDose=dose;
  }else{
   auto it=n->demolitionJobs.find(a);CHECK(it!=n->demolitionJobs.end()&&it->second.uid==1);progress=it->second.progress;
  }
  CHECK(state(n,x,y,z,2,7,1)&&!n->burial->size()&&n->strict_late_structural_impact_pending());
  otherGuard=n->strict_structural_impact_pending()||n->strict_falling_impact_pending();
  tick=n->s.tick;before=snap(n);commands=journal_of(n);CHECK(!before.empty()&&!commands.empty());
  CHECK(!df_step(n,1)&&!df_audit_logistics(n)&&command_equal(commands,journal_of(n)));
  if(boundary_complete(n,a,strength,failures)){done=true;after=snap(n);break;}
  CHECK(state(n,x,y,z,2,7,1));
 }
 CHECK(done&&!after.empty()&&n->s.tick==tick+1&&!otherGuard);
 if(strength)CHECK(heatCommands>0&&doseSamples>=2&&lastDose>0&&claim_at(n,x,y,z,1));
 else CHECK(progress+1==DFWorld::demolitionTicks&&released_site(n,a,stage)&&
  std::none_of(commands.begin(),commands.end(),[](const DFCommand& c){return c.kind==128;}));
 // Authoritative journal is unchanged by autonomous publication.
 CHECK(!df_step(n,1)&&!df_audit_logistics(n)&&command_equal(commands,journal_of(n)));
 auto next=snap(n);CHECK(!next.empty());w.reset();
 auto load=[&](){return World(df_load(before.data(),uint32_t(before.size())),df_destroy);};
 World control=load();CHECK(control&&snap(control.get())==before&&!df_journal_begin(control.get()));
 CHECK(control->strict_late_structural_impact_pending()&&!control->strict_structural_impact_pending()&&!control->strict_falling_impact_pending()&&!control->burial->size());
 size_t begin=scalar_allocations;int rc=df_step(control.get(),1);size_t count=scalar_allocations-begin;
 CHECK(!rc&&count>8&&snap(control.get())==after&&boundary_complete(control.get(),a,strength,failures)&&!df_audit_logistics(control.get())&&df_journal_count(control.get())==0);
 CHECK(!df_step(control.get(),1)&&snap(control.get())==next&&!df_audit_logistics(control.get()));control.reset();
 std::set<size_t> points;
 // Exhaust the relatively small strength tick. The demolition boundary
 // includes several serialization/preview clones; sample front, tail and
 // evenly spaced interior positions to constrain cross-platform CI runtime.
 if(strength){for(size_t k=0;k<count;++k)points.insert(k);}
 else{
  for(size_t k=0;k<std::min<size_t>(32,count);++k)points.insert(k);
  for(size_t k=1;k<=std::min<size_t>(32,count);++k)points.insert(count-k);
  for(size_t k=1;k<64;++k)points.insert(count*k/64);
 }
 unsigned rejected=0,completed=0;
 for(size_t k:points){
  World clone=load();CHECK(clone&&!df_journal_begin(clone.get()));
  arm_lifecycle_fault(strength?"strength_public_tick":"demolition_public_tick",long(k));int rc=df_step(clone.get(),1);disarm_lifecycle_fault();
  if(rc){
   CHECK(rc==-3&&clone->s.tick==tick&&snap(clone.get())==before&&clone->solid(a)&&state(clone.get(),x,y,z,2,7,1)&&
    clone->thermalFailures==failures&&!clone->burial->size()&&!df_audit_logistics(clone.get())&&df_journal_count(clone.get())==0);
   if(!strength)CHECK(clone->demolitionJobs.count(a)&&clone->demolitionJobs.at(a).progress==progress);
   ++rejected;CHECK(!df_step(clone.get(),1));
  }else ++completed;
  CHECK(snap(clone.get())==after&&boundary_complete(clone.get(),a,strength,failures)&&!df_audit_logistics(clone.get())&&df_journal_count(clone.get())==0);
  CHECK(!df_step(clone.get(),1)&&snap(clone.get())==next&&!df_audit_logistics(clone.get()));
 }
 CHECK(rejected>=8&&rejected+completed==points.size()&&(!strength||points.size()==count));
 World replay(df_replay(fresh.data(),uint32_t(fresh.size()),commands.data(),int(commands.size()),tick+2),df_destroy);
 CHECK(replay&&snap(replay.get())==next&&!df_audit_logistics(replay.get()));
 std::cout<<(strength?"STRENGTH_PUBLIC_TICK":"DEMOLITION_PUBLIC_TICK")<<" tick="<<tick+1<<" uid=1 exhaustive="<<strength
  <<" allocations="<<count<<" tested="<<points.size()<<" rejected="<<rejected<<" completed="<<completed
  <<" heat_commands="<<heatCommands<<" dose_samples="<<doseSamples<<" last_dose="<<lastDose<<" progress="<<progress
  <<" other_entry_guard="<<otherGuard<<" rollback=PASS retry=PASS next_tick=PASS journal=PASS replay=PASS\n";return 0;
}
int main(int argc,char** argv){
 lifecycle_diagnostics();std::cout<<std::unitbuf;std::cerr<<std::unitbuf;
 std::string mode=argc>1?argv[1]:"strength";
 int rc=mode=="strength"?public_late_faults(true):mode=="demolition"?public_late_faults(false):1;
 if(!rc)std::cout<<"PASS Stage571 "<<mode<<"\n";return rc;
}
