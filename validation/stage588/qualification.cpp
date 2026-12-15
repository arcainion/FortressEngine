#define FE_STAGE584_NO_MAIN
#include "../stage584/qualification.cpp"
static bool stage588_build_first(DFWorld* n,int& a,int& b,int& stage,int& repair){
 if(!df_journal_begin(n)&&stage584_modes(n)&&!enable_shared_staging(n)){
  int z=n->dwarves[0].z;a=n->index(7,7,z);b=n->index(9,7,z);stage=n->index(8,7,z);repair=n->index(6,7,z);
  uint32_t first=0,second=0;
  if(enqueue_shared_staging(n,10,a,stage,0,&first)||first!=1||enqueue_shared_staging(n,5,b,stage,first,&second)||second!=2||acquire_shared_staging(n,first)||df_activate_construction_project(n,first)||df_supply_structural_item(n,4,1,1,z))return false;
  for(int t=0;t<500&&!stage584_built(n,a,7);++t)if(df_step(n,1)||!stage584_clean(n))return false;
  int uid=0;
  return stage584_built(n,a,7,&uid)&&uid==1&&!df_complete_construction_project(n,first)&&stage584_clean(n);
 }
 return false;
}
static bool stage588_migrated(DFWorld* n,int a,int stage,int repair){
 int uid=0;
 return n->explicit_construction_stage(a)==repair&&n->reconstruction_stage(a)==repair&&n->sharedStaging->find(1)->state==fortress::SharedStagingRequests::State::completed&&!n->sharedStaging->lease(stage)&&n->sharedStaging->next_ready(stage)==2&&!n->structuralStockpiles.count(stage)&&!n->structuralWorkshops.count(stage)&&n->structuralStockpiles.count(repair)&&stage584_built(n,a,7,&uid)&&uid==1&&stage584_clean(n);
}
static int stage588_handover(){
 DFConfig cfg{16,16,8,2,42};World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();auto origin=snap(n);
 int a,b,stage,repair;CHECK(stage588_build_first(n,a,b,stage,repair));
 auto cp=snap(n);auto prefix=journal_of(n);
 CHECK(acquire_shared_staging(n,2)==-2&&migrate_completed_shared_staging(n,2,repair)==-2&&migrate_completed_shared_staging(n,1,stage)==-2&&migrate_completed_shared_staging(n,1,b)==-2&&snap(n)==cp&&command_equal(journal_of(n),prefix));
 World clone(df_load(cp.data(),uint32_t(cp.size())),df_destroy);CHECK(clone&&snap(clone.get())==cp);
 CHECK(!migrate_completed_shared_staging(n,1,repair)&&!migrate_completed_shared_staging(clone.get(),1,repair)&&stage588_migrated(n,a,stage,repair)&&snap(n)==snap(clone.get()));
 CHECK(!acquire_shared_staging(n,2)&&!acquire_shared_staging(clone.get(),2)&&!df_activate_construction_project(n,2)&&!df_activate_construction_project(clone.get(),2));
 int z=n->dwarves[0].z;
 CHECK(!df_supply_structural_item(n,4,1,2,z)&&!df_supply_structural_item(clone.get(),4,1,2,z));
 for(int t=0;t<500&&!stage584_built(n,b,7);++t)CHECK(!df_step(n,1)&&!df_step(clone.get(),1)&&stage584_clean(n)&&snap(n)==snap(clone.get()));
 int uid=0;CHECK(stage584_built(n,b,7,&uid)&&uid==2&&stage584_built(n,a,7,&uid)&&uid==1&&!df_complete_construction_project(n,2)&&!df_complete_construction_project(clone.get(),2));
 CHECK(n->sharedStaging->lease(stage)==2&&n->explicit_construction_stage(b)==stage&&n->explicit_construction_stage(a)==repair&&checkpoint(n));
 // Destroy the first wall through the normal public terrain edit. Its
 // original kit must be reclaimed and installed at the migrated workface,
 // never transferred to the peer or replaced by a new item.
 auto pos=n->pos(a);
 CHECK(!df_fluid_excavate(n,pos[0],pos[1],pos[2])&&!df_fluid_excavate(clone.get(),pos[0],pos[1],pos[2])&&snap(n)==snap(clone.get()));
 CHECK(!stage584_built(n,a,7)&&n->builtKits.at(a).destroyed&&n->reconstruction_stage(a)==repair);
 for(int t=0;t<500&&!stage584_built(n,a,7);++t){
  CHECK(!df_step(n,1)&&!df_step(clone.get(),1)&&stage584_clean(n)&&snap(n)==snap(clone.get()));
  CHECK(stage584_built(n,b,7,&uid)&&uid==2&&n->sharedStaging->lease(stage)==2);
 }
 CHECK(stage584_built(n,a,7,&uid)&&uid==1&&stage584_built(n,b,7,&uid)&&uid==2&&n->items.size()==2&&n->explicit_construction_stage(a)==repair&&stage584_clean(n)&&checkpoint(n)&&replay_equal(n,origin));
 auto final=snap(n);
 // Recompute the outer checksum so corrupted requests must be rejected
 // by structural decoding, not merely by the checksum gate.
 auto read32=[](const std::vector<uint8_t>& v,size_t at){return uint32_t(v[at])|uint32_t(v[at+1])<<8|uint32_t(v[at+2])<<16|uint32_t(v[at+3])<<24;};
 auto put32=[](std::vector<uint8_t>& v,size_t at,uint32_t x){for(int i=0;i<4;++i)v[at+i]=uint8_t(x>>(8*i));};
 CHECK(read32(final,4)==174);
 const size_t shared=20+size_t(read32(final,12))*4;
 for(auto m:std::vector<std::pair<size_t,uint32_t>>{{shared+10*4,1},{shared+10*4,3},{shared+7*4,uint32_t(repair)},{shared+8*4,8}}){
  auto invalid=final;put32(invalid,m.first,m.second);put32(invalid,invalid.size()-4,checksum(invalid.data(),invalid.size()-4));
  World rejected(df_load(invalid.data(),uint32_t(invalid.size())),df_destroy);CHECK(!rejected);
 }
 auto commands=journal_of(n);
 for(auto& cmd:commands)if(cmd.kind==223){cmd.b=stage;break;}
 World invalid(df_replay(origin.data(),uint32_t(origin.size()),commands.data(),int(commands.size()),n->s.tick),df_destroy);CHECK(!invalid&&snap(n)==final);
 std::cout<<"PASS Stage588 handover first_uid=1 second_uid=2 reconstruction_uid=1 shared_stage=PASS malformed_envelope=4 malformed_replay=PASS tick="<<n->s.tick<<"\n";return 0;
}
static int stage588_faults(){
 DFConfig cfg{16,16,8,2,42};World w(df_create(&cfg),df_destroy);CHECK(w);int a,b,stage,repair;
 CHECK(stage588_build_first(w.get(),a,b,stage,repair));
 const auto cp=snap(w.get());
 auto restore=[&](){return World(df_load(cp.data(),uint32_t(cp.size())),df_destroy);};
 World control=restore();CHECK(control&&!df_journal_begin(control.get()));
 size_t start=scalar_allocations;CHECK(!migrate_completed_shared_staging(control.get(),1,repair));size_t count=scalar_allocations-start;
 CHECK(count>0&&stage588_migrated(control.get(),a,stage,repair));auto expected=snap(control.get());auto expectedJournal=journal_of(control.get());
 size_t failed=0,committed=0;
 for(size_t k=0;k<count;++k){
  World probe=restore();CHECK(probe&&!df_journal_begin(probe.get()));
  arm_lifecycle_fault("completed_shared_migration",long(k));int rc=migrate_completed_shared_staging(probe.get(),1,repair);disarm_lifecycle_fault();
  if(rc){CHECK(rc==-3&&snap(probe.get())==cp&&df_journal_count(probe.get())==0&&stage584_clean(probe.get()));++failed;CHECK(!migrate_completed_shared_staging(probe.get(),1,repair));}
  else ++committed;
  CHECK(snap(probe.get())==expected&&command_equal(journal_of(probe.get()),expectedJournal)&&stage588_migrated(probe.get(),a,stage,repair));
 }
 CHECK(failed>0&&failed+committed==count);
 std::cout<<"PASS Stage588 faults allocations="<<count<<" rejected="<<failed<<" committed="<<committed<<" exhaustive=PASS rollback_retry=PASS\n";return 0;
}
int main(int argc,char** argv){lifecycle_diagnostics();std::cout<<std::unitbuf;std::cerr<<std::unitbuf;std::string mode=argc==2?argv[1]:"";return mode=="handover"?stage588_handover():mode=="faults"?stage588_faults():1;}
