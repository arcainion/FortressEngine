// Prepared local geometry; actual production stair-footprint publication.
// No scheduler admission, full-tick, or world-resize claim.
#define main previous_profile_main
#include "../../tests/large_world_terrain_commit_profile.cpp"
#undef main
static bool bridge_modes(DFWorld* w){
#define ENABLE(x) if(int rc=df_enable_##x(w)){std::cerr<<#x<<" rc="<<rc<<std::endl;return false;}
 ENABLE(structural_nutrition_reservations);ENABLE(automatic_bridge_spans);ENABLE(automatic_salvage_access);ENABLE(managed_salvage_projects);ENABLE(resilient_salvage_projects);ENABLE(transactional_support_salvage);ENABLE(cascading_bridge_recovery);ENABLE(clearance_aware_recovery);ENABLE(access_reassignment);ENABLE(clearance_lifecycle);ENABLE(project_clearance);ENABLE(exhaustion_recovery);ENABLE(fair_clearance_recovery);ENABLE(survivable_bridge_recovery);ENABLE(component_bridge_recovery);ENABLE(cross_claim_recovery);ENABLE(bottom_up_recovery);ENABLE(gravity_material_delivery);ENABLE(saturated_stair_recovery);
#undef ENABLE
 return true;
}

static void terrain(DFWorld& w,int x,int y,int z,bool solid){
 int a=w.index(x,y,z);auto& t=w.tiles[a];t={};t.temperature=20;
 if(solid){t.material=1;t.hardness=8;}w.tiles.changed(a);
}
static void move_worker(DFWorld& w,size_t i,int x,int y,int z){
 auto& d=w.dwarves[i];d.x=x;d.y=y;d.z=z;
}
int main(int argc,char** argv){
 CHECK(argc==2);const int side=32;const std::string mode=argv[1];CHECK(mode=="full"||mode=="omitted-max");
 DFConfig c{side,side,side==32?12:side/4,side==32?10:side==128?100:1000,42};
 World w(df_create(&c),df_destroy);CHECK(w&&thermal_modes(w.get())&&bridge_modes(w.get()));
 auto& n=*w;
 // Solid foundation and a two-cell-high open room. The gap under the
 // bridge interior is separate from the stair footprint.
 for(int z=0;z<=4;++z)for(int y=1;y<=12;++y)for(int x=1;x<=12;++x)
  terrain(n,x,y,z,z<3);
 terrain(n,9,8,2,false);
 for(int z=0;z<=4;++z)terrain(n,side-3,side-3,z,z<3);
 move_worker(n,0,2,2,3);
 for(size_t i=1;i<n.dwarves.size();++i)move_worker(n,i,side-3,side-3,3);
 n.rebuild_accessible_items();n.invalidate_surfaces();n.structural_restart();n.structural_index();
 n.connectivityDirty=true;for(int k=0;k<int(n.tiles.chunks.size());++k)n.dirtyChunks.insert(k);
 const int lower=n.index(3,3,3),first=n.index(4,3,3),second=n.index(3,4,3),span=n.index(8,8,3),end=n.index(10,8,3);
 CHECK(!df_designate_bridge_span(&n,8,8,10,8,3)&&n.bridgePlans.at(span)==end);
 CHECK(n.staircase_supported(lower)&&n.walkable(first)&&n.walkable(second));
 const int kit1=int(n.items.size());CHECK(!df_supply_structural_item(&n,4,2,2,3));
 const int kit2=int(n.items.size());CHECK(!df_supply_structural_item(&n,4,2,3,3));
 const auto uid1=n.items[kit1].uid,uid2=n.items[kit2].uid;CHECK(uid1!=uid2);
 // Prepared historical autonomous ownership, via ordinary stockpile creation.
 // Do not directly publish the salvage project or its construction record.
 for(int a:{lower,first,second}){
  auto p=n.pos(a);CHECK(!df_designate_structural_stockpile(&n,p[0],p[1],p[2]));
  n.autonomousClearance.insert(a);n.clearanceOwners.emplace(a,span);
  CHECK(stair_reclaimable(&n,a));
 }
 // Prepared valid, balanced historical designation/abandon pairs. No
 // fabricated current construction or material ownership. The loader
 // validates the entire historical state machine before every trial.
 CHECK(n.structuralHistory&&n.structuralEvents.empty()&&n.constructionTargets.empty());
 const int historical=n.index(5,5,3);
 for(size_t h=0;h<DFWorld::historyLimit/2;++h){n.history_event(1,historical,8,0);n.history_event(5,historical,8,0);}
 CHECK(n.structuralEvents.size()==DFWorld::historyLimit&&!n.historyOmitted);
 if(mode=="omitted-max")n.historyOmitted=UINT32_MAX;
 const uint32_t omittedBefore=n.historyOmitted;
 CHECK(n.salvageProject.lower<0&&n.clearance_ownership_valid()&&!df_audit_logistics(&n));
 auto cp=snap(&n);CHECK(!cp.empty());w.reset();
 // Real external commands populate the journal without changing final
 // intent. Force an exact-capacity vector so the next append must grow.
 constexpr size_t prefixCount=128;
 auto startRecording=[&](DFWorld* p){
  if(df_journal_begin(p))return false;
  for(size_t k=0;k<prefixCount;++k)if(df_set_bridge_span_intent(p,9,8,3,k%2?0:1))return false;
  std::vector<DFCommand>(p->journal).swap(p->journal);
  return p->journal.size()==prefixCount&&p->journal.capacity()==prefixCount&&snap(p)==cp&&p->staircase_supported(lower);
 };
 auto prefixValid=[&](DFWorld* p){if(p->journal.size()<prefixCount)return false;
  for(size_t k=0;k<prefixCount;++k){const auto& c=p->journal[k];if(c.tick!=p->s.tick||c.kind!=158||c.a!=span||c.b!=(k%2?0:1)||c.c)return false;}return true;
 };
 auto control=restore(cp);CHECK(control&&snap(control.get())==cp&&!df_audit_logistics(control.get())&&startRecording(control.get())&&prefixValid(control.get()));
 auto op=[&](DFWorld* p){return reclaim_stair_footprint(p,lower,first,second,{kit1,kit2},span);};
 auto valid=[&](DFWorld* p){
  const auto& q=p->salvageProject;
  return q.lower==lower&&q.first==first&&q.second==second&&q.kit1==kit1&&q.kit2==kit2&&q.span==span&&
   p->constructionTargets.count(first)&&p->constructionTargets.at(first)==lower&&
   p->structuralWorkshops.count(first)&&p->structuralWorkshops.at(first).recipe==8&&
   p->structuralWorkshops.at(first).orders==1&&p->items[kit1].uid==uid1&&p->items[kit2].uid==uid2&&
   !p->autonomousClearance.count(lower)&&!p->autonomousClearance.count(first)&&!p->autonomousClearance.count(second)&&
   !p->structuralStockpiles.count(lower)&&p->structuralStockpiles.count(first)&&!p->structuralStockpiles.count(second)&&
   p->salvage_project_valid()&&!df_audit_logistics(p);
 };
 const size_t historyBefore=control->structuralEvents.size();
 auto journalValid=[&](DFWorld* p){if(!prefixValid(p)||p->journal.size()!=prefixCount+1)return false;const auto& cmd=p->journal.back();return cmd.tick==p->s.tick&&cmd.kind==84&&cmd.a==lower&&cmd.b==first&&cmd.c==8;};
 auto historyValid=[&](DFWorld* p){return p->structuralEvents.size()==DFWorld::historyLimit&&p->historyOmitted==(omittedBefore==UINT32_MAX?UINT32_MAX:omittedBefore+1);};
 begin();auto start=Clock::now();bool ok=op(control.get());auto ms=std::chrono::duration<double,std::milli>(Clock::now()-start).count();measuring=false;
 const auto count=calls;
 CHECK(ok&&valid(control.get())&&journalValid(control.get())&&historyValid(control.get())&&control->structuralEvents.size()==historyBefore&&count>=5&&peak>0&&total>=peak&&peak<65536);
 std::cout<<"STAIR_SCALE_PROFILE side="<<side<<" cells="<<control->tiles.size()<<" workers="<<control->dwarves.size()<<" ms="<<ms<<" calls="<<count<<" peak_requested="<<peak<<" total_requested="<<total<<" retained_requested="<<live<<std::endl;
 auto expected=snap(control.get());CHECK(!expected.empty()&&expected!=cp);control.reset();
 {auto p=restore(expected);CHECK(p&&valid(p.get())&&historyValid(p.get())&&snap(p.get())==expected);}
 {auto p=restore(cp);CHECK(p&&startRecording(p.get())&&reclaim_stair_footprint_candidate(p.get(),lower,first,second,{kit1,kit2},span)&&journalValid(p.get())&&historyValid(p.get())&&valid(p.get())&&snap(p.get())==expected);}
 std::cout<<"EMPTY_ORACLE side="<<side<<" checkpoint=PASS journal=PASS history=PASS"<<std::endl;
 std::cout<<"CANONICAL side="<<side<<" input_bytes="<<cp.size()<<" output_bytes="<<expected.size()<<" PASS"<<std::endl;
 std::set<uint64_t> faults{0,count/2,count-1};if(side==32)for(uint64_t f=0;f<count;++f)faults.insert(f);
 for(auto f:faults){
  auto p=restore(cp);CHECK(p&&snap(p.get())==cp&&startRecording(p.get()));
  bool threw=false,result=false;fail_after=long(f);
  try{result=op(p.get());}catch(const std::bad_alloc&){threw=true;}
  const bool injected=fail_after<0;fail_after=-1;
  CHECK(injected&&threw&&!result&&snap(p.get())==cp&&!df_audit_logistics(p.get())&&df_journal_count(p.get())==int(prefixCount)&&prefixValid(p.get()));
  p->reservation_preflight_failed();CHECK(snap(p.get())==cp&&!df_audit_logistics(p.get()));
  CHECK(op(p.get())&&valid(p.get())&&snap(p.get())==expected&&journalValid(p.get())&&historyValid(p.get()));
  std::cout<<"STAIR_SCALE_FAULT side="<<side<<" position="<<f<<" rollback=PASS retry=PASS"<<std::endl;
 }
 if(side==32){
  auto p=restore(cp);CHECK(p&&!df_journal_begin(p.get()));
  p->journal.resize(1000000);auto before=snap(p.get());CHECK(!before.empty());
  CHECK(!op(p.get())&&df_journal_count(p.get())==1000000&&snap(p.get())==before&&!df_audit_logistics(p.get()));
  std::cout<<"JOURNAL_CAP side=32 unchanged=PASS"<<std::endl;
 }
 // Reject the same footprint after public adoption, with first allocation armed.
 auto p=restore(cp);CHECK(p);auto xyz=p->pos(lower);
 CHECK(!df_designate_structural_stockpile(p.get(),xyz[0],xyz[1],xyz[2]));
 auto adopted=snap(p.get());CHECK(!adopted.empty());fail_after=0;bool rejected=!op(p.get());bool untouched=fail_after==0;fail_after=-1;
 CHECK(rejected&&untouched&&snap(p.get())==adopted&&!df_audit_logistics(p.get()));
 std::cout<<"PASS ledger mode="<<mode<<" faults="<<faults.size()<<" history="<<DFWorld::historyLimit<<" omitted_before="<<omittedBefore<<" omitted_after="<<(omittedBefore==UINT32_MAX?UINT32_MAX:omittedBefore+1)<<" journal_prefix="<<prefixCount<<" journal_growth=PASS warm_support=PASS"<<std::endl;
 return 0;
}
