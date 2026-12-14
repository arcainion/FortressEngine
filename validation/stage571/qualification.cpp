#define FE_DEMOLITION_FAULT_TRACE
#define FE_STAGE552_NO_MAIN
#include "../stage552/qualification.cpp"
#include <fstream>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
// Native structured exceptions must remain failures. Report the last
// allocation-free phase marker and exception address before normal OS handling.
static LONG WINAPI demolition_crash_context(EXCEPTION_POINTERS* info){
 auto* record=info->ExceptionRecord;
 std::fprintf(stderr,"DEMOLITION_NATIVE_EXCEPTION code=0x%08lx address=%p site=%s phase=%s point=%ld remaining=%ld\n",
  static_cast<unsigned long>(record->ExceptionCode),record->ExceptionAddress,demolition_fault_site,
  lifecycle_fault_phase,lifecycle_fault_point,fail_after);
 std::fflush(stderr);return EXCEPTION_CONTINUE_SEARCH;
}
#endif

// All setup and exposure use public commands. The only internal observations
// are selection of exact scheduler boundaries and diagnostics of the risk gate.
static bool boundary_complete(DFWorld* n,int site,bool strength,uint64_t failures){
 auto p=n->pos(site);
 if(strength)return n->thermalFailures==failures+1&&state(n,p[0],p[1],p[2],4,7,1)&&!n->solid(site)&&n->items[0].state!=4&&n->public_id(0)==1;
 return !n->demolitionJobs.count(site)&&!n->solid(site)&&state(n,p[0],p[1],p[2],0,0,0)&&n->items[0].state!=4&&n->public_id(0)==1;
}
// Independent checkpoint loader fault sweep using the exact public
// pre-demolition checkpoint. The authoritative bytes are immutable. A
// rejected load may never publish an invalid object, corrupt TLS decoder
// scopes, or prevent a fresh load and subsequent deterministic tick.
static int checkpoint_load_faults(const std::vector<uint8_t>& before,const std::vector<uint8_t>& after,const std::vector<uint8_t>& next){
 const auto immutable=before;
 size_t begin=scalar_allocations;World control(df_load(before.data(),uint32_t(before.size())),df_destroy);size_t count=scalar_allocations-begin;
 CHECK(control&&count>8&&snap(control.get())==before&&!df_audit_logistics(control.get()));control.reset();
 unsigned rejected=0,completed=0;
 for(size_t k=0;k<count;++k){
  demolition_fault_site="direct_checkpoint_load";
  arm_lifecycle_fault("demolition_checkpoint_load",long(k));World clone(df_load(before.data(),uint32_t(before.size())),df_destroy);disarm_lifecycle_fault();
  CHECK(before==immutable&&!strictTerrainLoad&&!bridgeLoadPlans&&!naturalStairLoadPairs&&!bridgeLoadAutomatic&&!bridgeLoadAccess&&!bridgeLoadDrain&&!bridgeLoadBottom);
  if(!clone){++rejected;clone.reset(df_load(before.data(),uint32_t(before.size())));}else ++completed;
  CHECK(clone&&snap(clone.get())==before&&!df_audit_logistics(clone.get())&&!df_journal_begin(clone.get()));
  CHECK(!df_step(clone.get(),1)&&snap(clone.get())==after&&!df_audit_logistics(clone.get())&&df_journal_count(clone.get())==0);
  CHECK(!df_step(clone.get(),1)&&snap(clone.get())==next&&!df_audit_logistics(clone.get()));
 }
 CHECK(rejected>0&&rejected+completed==count);
 std::cout<<"DEMOLITION_CHECKPOINT_LOAD exhaustive=1 allocations="<<count<<" tested="<<count<<" rejected="<<rejected<<" completed="<<completed
  <<" immutable_input=PASS decoder_scope=PASS canonical=PASS retry=PASS next_tick=PASS\n";return 0;
}

static bool write_managed_fixture(const std::string& root,const char* mode,const std::vector<uint8_t>& fresh,
 const std::vector<uint8_t>& before,const std::vector<uint8_t>& after,const std::vector<uint8_t>& next,const std::vector<DFCommand>& commands,uint32_t end){
 auto write=[&](const char* suffix,const std::vector<uint8_t>& bytes){
  std::ofstream f(root+"/"+mode+suffix,std::ios::binary|std::ios::trunc);if(!f)return false;
  f.write(reinterpret_cast<const char*>(bytes.data()),std::streamsize(bytes.size()));f.close();return bool(f);
 };
 Writer journal;journal.u(end);journal.u(uint32_t(commands.size()));for(const auto& c:commands){journal.u(c.tick);journal.u(uint32_t(c.kind));journal.u(uint32_t(c.a));journal.u(uint32_t(c.b));journal.u(uint32_t(c.c));}
 return write(".initial",fresh)&&write(".before",before)&&write(".after",after)&&write(".expected",next)&&write(".journal",journal.b);
}
static int public_late_faults(bool strength,long single=-1,bool loadOnly=false,const std::string& exportRoot={}){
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
 if(!exportRoot.empty()){
  World replay(df_replay(fresh.data(),uint32_t(fresh.size()),commands.data(),int(commands.size()),tick+2),df_destroy);
  CHECK(replay&&snap(replay.get())==next&&!df_audit_logistics(replay.get())&&write_managed_fixture(exportRoot,strength?"strength":"demolition",fresh,before,after,next,commands,tick+2));
  std::cout<<"MANAGED_BOUNDARY_EXPORT mode="<<(strength?"strength":"demolition")<<" tick="<<tick+1<<" replay=PASS\n";return 0;
 }
 if(loadOnly)return checkpoint_load_faults(before,after,next);
 auto load=[&](){return World(df_load(before.data(),uint32_t(before.size())),df_destroy);};
 World control=load();CHECK(control&&snap(control.get())==before&&!df_journal_begin(control.get()));
 CHECK(control->strict_late_structural_impact_pending()&&!control->strict_structural_impact_pending()&&!control->strict_falling_impact_pending()&&!control->burial->size());
 size_t begin=scalar_allocations;int rc=df_step(control.get(),1);size_t count=scalar_allocations-begin;
 CHECK(!rc&&count>8&&snap(control.get())==after&&boundary_complete(control.get(),a,strength,failures)&&!df_audit_logistics(control.get())&&df_journal_count(control.get())==0);
 CHECK(!df_step(control.get(),1)&&snap(control.get())==next&&!df_audit_logistics(control.get()));control.reset();
 std::set<size_t> points;
 // Exhaust all scalar positions on both boundaries. A single-point
 // reproduction uses the identical public setup and acceptance criteria.
 if(single>=0){CHECK(!strength&&size_t(single)<count);points.insert(size_t(single));}
 else for(size_t k=0;k<count;++k)points.insert(k);
 std::cout<<"LATE_FAULT_CONTROL mode="<<(strength?"strength":"demolition")<<" tick="<<tick+1<<" allocations="<<count<<" selected="<<points.size()<<"\n";
 unsigned rejected=0,completed=0;
 for(size_t k:points){
  World clone=load();CHECK(clone&&!df_journal_begin(clone.get()));
  demolition_fault_site="before_public_tick";
  arm_lifecycle_fault(strength?"strength_public_tick":"demolition_public_tick",long(k));int rc=df_step(clone.get(),1);disarm_lifecycle_fault();
  if(!strength)std::cout<<"DEMOLITION_FAULT_RETURN point="<<k<<" rc="<<rc<<" site="<<demolition_fault_site<<"\n";
  if(rc){
   CHECK(rc==-3&&clone->s.tick==tick&&snap(clone.get())==before&&clone->solid(a)&&state(clone.get(),x,y,z,2,7,1)&&
    clone->thermalFailures==failures&&!clone->burial->size()&&!df_audit_logistics(clone.get())&&df_journal_count(clone.get())==0);
   if(!strength)CHECK(clone->demolitionJobs.count(a)&&clone->demolitionJobs.at(a).progress==progress);
   ++rejected;CHECK(!df_step(clone.get(),1));
  }else ++completed;
  CHECK(snap(clone.get())==after&&boundary_complete(clone.get(),a,strength,failures)&&!df_audit_logistics(clone.get())&&df_journal_count(clone.get())==0);
  CHECK(!df_step(clone.get(),1)&&snap(clone.get())==next&&!df_audit_logistics(clone.get()));
 }
 CHECK(rejected>=(single>=0?1u:8u)&&rejected+completed==points.size()&&(single>=0||points.size()==count));
 World replay(df_replay(fresh.data(),uint32_t(fresh.size()),commands.data(),int(commands.size()),tick+2),df_destroy);
 CHECK(replay&&snap(replay.get())==next&&!df_audit_logistics(replay.get()));
 std::cout<<(strength?"STRENGTH_PUBLIC_TICK":"DEMOLITION_PUBLIC_TICK")<<" tick="<<tick+1<<" uid=1 exhaustive="<<(single<0)
  <<" allocations="<<count<<" tested="<<points.size()<<" rejected="<<rejected<<" completed="<<completed
  <<" heat_commands="<<heatCommands<<" dose_samples="<<doseSamples<<" last_dose="<<lastDose<<" progress="<<progress
  <<" other_entry_guard="<<otherGuard<<" rollback=PASS retry=PASS next_tick=PASS journal=PASS replay=PASS\n";return 0;
}
int main(int argc,char** argv){
 lifecycle_diagnostics();std::cout<<std::unitbuf;std::cerr<<std::unitbuf;
#ifdef _WIN32
 SetUnhandledExceptionFilter(demolition_crash_context);
#endif
 std::string mode=argc>1?argv[1]:"strength";
 if(mode=="exportManaged"){
  if(argc!=3)return 1;int rc=public_late_faults(true,-1,false,argv[2]);if(!rc)rc=public_late_faults(false,-1,false,argv[2]);
  if(!rc)std::cout<<"PASS Stage571 exportManaged\n";return rc;
 }
 long point=-1;
 if(mode=="demolitionPoint"){
  if(argc!=3)return 1;char* tail=nullptr;point=std::strtol(argv[2],&tail,10);if(!tail||tail==argv[2]||*tail||point<0)return 1;
 }
 int rc=mode=="strength"?public_late_faults(true):mode=="demolition"?public_late_faults(false):mode=="demolitionPoint"?public_late_faults(false,point):mode=="checkpointLoad"?public_late_faults(false,-1,true):1;
 if(!rc)std::cout<<"PASS Stage571 "<<mode<<"\n";return rc;
}
