// Qualification-only: actual protected structural phase, no production modifications.
#define FE_CLOSURE_NO_MAIN
#include "../../tests/structural_closure_disaster.cpp"
#undef FE_CLOSURE_NO_MAIN

static bool landing_valid(DFWorld* n,int a,int b){
 return !n->solid(a)&&n->solid(b)&&n->burial->buried(1)&&
        !n->tiles[b].water&&!n->steam[b]&&!n->magma[b]&&item_audit(n)&&!df_audit_logistics(n);
}
int main(int argc,char** argv){
 CHECK(argc==2);int side=std::atoi(argv[1]);CHECK(side==32||side==128||side==256);
 int levels=side==32?12:side/4,pop=side==32?100:side==128?100:1000;
 DFConfig c{side,side,levels,pop,42};World w(df_create(&c),df_destroy);
 CHECK(w&&modes384(w.get())&&!df_enable_fair_thermal_egress(w.get())&&!df_enable_shared_thermal_egress(w.get()));
 auto n=w.get();int x=side/2,y=side/2,z=levels/2,a=n->index(x,y,z+1),b=n->index(x,y,z);
 stage(n,0,x,y,z);CHECK(!df_place_wall(n,x,y,z+1)&&basin(n,x,y,z));
 for(int k=0;k<12;++k)CHECK(!df_add_heat(n,x,y,z+1));
 for(int k=0;k<2;++k)CHECK(!df_add_water(n,x,y,z));
 for(int k=0;k<3;++k)CHECK(!df_add_magma(n,x,y,z));
 n->structural_index();CHECK(n->structuralStage!=0&&item_audit(n));
 CHECK(itick(n));if(!n->solid(b)){stage(n,0,x,y,z);n->structural_index();}
 CHECK(n->structuralStage!=0&&!n->solid(b)&&n->solid(a));
 unsigned prep=0;while(!(n->structuralStage==4&&n->structuralCursor<=uint32_t(a)&&uint64_t(n->structuralCursor)+4096>uint32_t(a))&&prep<4096){
  CHECK(!n->solid(b)&&n->solid(a));n->structural_step_unchecked();++prep;
 }
 CHECK(prep<4096&&!n->structural_scan_only()&&!n->burial->buried(1));
 auto initial=snap(n);CHECK(!initial.empty());w.reset();
 auto load=[&](){return World(df_load(initial.data(),initial.size()),df_destroy);};
 std::cout<<"prepared side="<<side<<" cells="<<size_t(side)*side*levels<<" workers="<<pop<<" phases="<<prep<<" bytes="<<initial.size()<<std::endl;
 // Determine count only from a clean protected landing, starting from canonical bytes.
 auto control=load();CHECK(control&&snap(control.get())==initial&&!control->structural_scan_only());
 phase_allocation_bytes=phase_allocation_count=0;count_phase_allocations=true;
 control->structural_step();count_phase_allocations=false;
 const size_t allocations=phase_allocation_count,bytes=phase_allocation_bytes;
 CHECK(allocations>4&&landing_valid(control.get(),a,b));
 auto expected=snap(control.get());CHECK(!expected.empty());control.reset();
 auto unchecked=load();CHECK(unchecked);unchecked->structural_step_unchecked();
 CHECK(landing_valid(unchecked.get(),a,b)&&snap(unchecked.get())==expected);unchecked.reset();
 std::cout<<"protected control actual burial PASS allocations="<<allocations<<" requested_bytes="<<bytes<<std::endl;
 std::set<size_t> positions{0,1,allocations/4,allocations/2,3*allocations/4,allocations-1};
 unsigned rejected=0;
 for(auto position:positions){
  auto q=load();CHECK(q&&snap(q.get())==initial&&!q->structural_scan_only());
  bool threw=false;fail_after=long(position);
  try{q->structural_step();}catch(const std::bad_alloc&){threw=true;}
  const bool injected=fail_after<0;fail_after=-1;
  CHECK(injected&&threw&&!q->solid(b)&&q->solid(a)&&!q->burial->buried(1));
  CHECK(snap(q.get())==initial&&item_audit(q.get())&&!df_audit_logistics(q.get()));
  // Restore the rejected authoritative checkpoint independently and verify
  // retry from both the same live world and a reconstructed world.
  auto rejected_bytes=snap(q.get());CHECK(rejected_bytes==initial);
  q->structural_step();CHECK(landing_valid(q.get(),a,b)&&snap(q.get())==expected);
  q.reset();
  World restored(df_load(rejected_bytes.data(),rejected_bytes.size()),df_destroy);
  CHECK(restored&&snap(restored.get())==initial);
  rejected_bytes.clear();rejected_bytes.shrink_to_fit();
  restored->structural_step();CHECK(landing_valid(restored.get(),a,b)&&snap(restored.get())==expected);
  ++rejected;std::cout<<"fault position="<<position<<" rejection=PASS rollback=PASS same_world_retry=PASS restored_retry=PASS"<<std::endl;
 }
 CHECK(rejected==positions.size());
 std::cout<<"PASS sampled structural landing rollback side="<<side<<" rejected="<<rejected<<" allocations="<<allocations<<std::endl;
 return 0;
}
