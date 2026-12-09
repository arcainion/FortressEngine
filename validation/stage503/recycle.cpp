// Prepared local geometry and stored ore; production reservation and worker haul.
// No autonomous admission, full-tick or world-resize claim.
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
 CHECK(argc==3);const int side=std::atoi(argv[1]);CHECK(side==32||side==128||side==256);
 const std::string mode=argv[2];CHECK(side==32&&mode=="recycle");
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
 // Public supply establishes the physical UID, then prepare its historical
 // stored state (no synthetic reservation or destination publication).
 const int ore=int(n.items.size());CHECK(!df_supply_structural_item(&n,2,3,3,3));
 const auto oreUid=n.items[ore].uid;
 n.items[ore].state=3;n.looseItems.erase(ore);n.free_destination_erase(lower);
 CHECK(stair_reclaimable(&n,lower));
 const int existing=n.index(6,3,3);
 if(mode=="existing")CHECK(!df_designate_structural_stockpile(&n,6,3,3));
 std::vector<int> peers;
 for(int y=16;y<=20&&peers.size()<29;++y)for(int x=16;x<=22&&peers.size()<29;++x){
  const int a=n.index(x,y,c.levels/2);CHECK(!df_designate_structural_stockpile(&n,x,y,c.levels/2));
  n.autonomousClearance.insert(a);n.clearanceOwners.emplace(a,span);peers.push_back(a);
 }
 CHECK(peers.size()==29&&n.autonomousClearance.size()==32&&n.freeStockpiles.size()==31);

 CHECK(n.salvageProject.lower<0&&n.clearance_ownership_valid()&&!df_audit_logistics(&n));
 auto cp=snap(&n);CHECK(!cp.empty());w.reset();
 auto control=restore(cp);CHECK(control&&snap(control.get())==cp&&!df_audit_logistics(control.get()));
 auto op=[&](DFWorld* p){return reclaim_stair_footprint(p,lower,first,second,{kit1,kit2},span);};
 int dest=-1;
 auto valid=[&](DFWorld* p){
  const auto& item=p->items[ore];const int d=item.destination;
  if(d<0||d==lower||d==first||d==second)return false;
  const bool ownership=mode=="existing"?d==existing&&!p->autonomousClearance.count(d):
   p->autonomousClearance.count(d)&&p->clearanceOwners.at(d)==span;
  return ownership&&(dest<0||d==dest)&&p->salvageProject.lower<0&&
   p->structuralStockpiles.count(lower)&&!p->structuralStockpiles.count(first)&&!p->autonomousClearance.count(first)&&!p->clearanceOwners.count(first)&&p->structuralStockpiles.count(second)&&p->autonomousClearance.size()==32&&
   std::all_of(peers.begin(),peers.end(),[&](int a){return p->structuralStockpiles.count(a)&&p->autonomousClearance.count(a)&&p->clearanceOwners.at(a)==span&&p->freeStockpiles.count(a);})&&
   p->structuralStockpiles.count(d)&&!p->freeStockpiles.count(d)&&
   item.uid==oreUid&&item.type==2&&item.state==1&&item.tile==lower&&item.worker==1&&item.storedInput&&
   p->hauling[0]==ore&&p->logistics[0].uid==uint32_t(oreUid)&&p->logistics[0].destination==d&&
   !p->materialAvailable[2].count(ore)&&p->items[kit1].uid==uid1&&p->items[kit2].uid==uid2&&
   p->salvage_project_valid()&&!df_audit_logistics(p);
 };
 // Diagnostic copy-only control. Same copy and reserve sequence, no
 // publication, no claim that subtraction gives exact allocator categories.
 uint64_t copyPeak=0;
 begin();auto copyStart=Clock::now();
 {
  DFWorld q(*control);
  q.tiles.changedChunks.reserve(control->tiles.changedChunks.capacity());q.tiles.accessChangedChunks.reserve(control->tiles.accessChangedChunks.capacity());q.tiles.wakeTiles.reserve(control->tiles.wakeTiles.capacity());
  q.structuralFrontier.reserve(control->structuralFrontier.capacity());q.structuralEvents.reserve(control->structuralEvents.capacity());q.corridorDigs.reserve(control->corridorDigs.capacity());q.generalDigs.reserve(control->generalDigs.capacity());
  auto copyMs=std::chrono::duration<double,std::milli>(Clock::now()-copyStart).count();
  measuring=false;
  CHECK(peak>0&&calls>0&&total>=peak);copyPeak=peak;
  std::cout<<"COPY_PROFILE side="<<side<<" mode="<<mode<<" ms="<<copyMs<<" calls="<<calls<<" peak_requested="<<peak<<" total_requested="<<total<<std::endl;
  CHECK(snap(&q)==cp);
 }
 CHECK(snap(control.get())==cp);
 begin();auto start=Clock::now();bool ok=op(control.get());auto ms=std::chrono::duration<double,std::milli>(Clock::now()-start).count();measuring=false;
 const auto count=calls;
 CHECK(ok&&valid(control.get())&&count>1&&peak>0&&total>=peak&&peak<copyPeak);dest=control->items[ore].destination;
 std::cout<<"STAIR_SCALE_PROFILE side="<<side<<" mode="<<mode<<" cells="<<control->tiles.size()<<" workers="<<control->dwarves.size()<<" ms="<<ms<<" calls="<<count<<" peak_requested="<<peak<<" total_requested="<<total<<" retained_requested="<<live<<std::endl;
 auto expected=snap(control.get());CHECK(!expected.empty()&&expected!=cp);control.reset();
 {auto p=restore(expected);CHECK(p&&valid(p.get())&&snap(p.get())==expected);}
 {auto p=restore(cp);CHECK(p&&reclaim_stair_footprint_candidate(p.get(),lower,first,second,{kit1,kit2},span)&&valid(p.get())&&snap(p.get())==expected);}
 std::cout<<"ISOLATED_ORACLE side="<<side<<" mode="<<mode<<" checkpoint=PASS"<<std::endl;
 std::cout<<"CAP_RECYCLE count=32 peers=29 footprint_recycle=PASS"<<std::endl;
 std::cout<<"CANONICAL side="<<side<<" input_bytes="<<cp.size()<<" output_bytes="<<expected.size()<<" PASS"<<std::endl;
 std::set<uint64_t> faults{0,count/2,count-1};if(side==32)for(uint64_t f=0;f<count;++f)faults.insert(f);
 for(auto f:faults){
  auto p=restore(cp);CHECK(p&&snap(p.get())==cp);
  bool threw=false,result=false;fail_after=long(f);
  try{result=op(p.get());}catch(const std::bad_alloc&){threw=true;}
  const bool injected=fail_after<0;fail_after=-1;
  CHECK(injected&&threw&&!result&&snap(p.get())==cp&&!df_audit_logistics(p.get()));
  p->reservation_preflight_failed();CHECK(snap(p.get())==cp&&!df_audit_logistics(p.get()));
  CHECK(op(p.get())&&valid(p.get())&&snap(p.get())==expected);
  std::cout<<"STAIR_SCALE_FAULT side="<<side<<" position="<<f<<" rollback=PASS retry=PASS"<<std::endl;
 }
 // A second reclamation must not steal the active ore reservation.
 // Execute the actual ordinary worker haul path, not direct item relocation.
 {
  auto p=restore(expected);CHECK(p&&valid(p.get()));
  fail_after=0;bool refused=!op(p.get());bool unconsumed=fail_after==0;fail_after=-1;
  CHECK(refused&&unconsumed&&snap(p.get())==expected&&!df_audit_logistics(p.get()));
  unsigned steps=0;bool carried=false;
  for(;steps<80&&p->hauling[0]==ore;++steps){
   const auto d=p->dwarves[0];p->budget=20000;
   CHECK(p->haul(0,p->index(d.x,d.y,d.z))&&!df_audit_logistics(p.get()));
   carried|=p->items[ore].state==2;
  }
  CHECK(steps<80&&carried&&p->hauling[0]<0&&p->items[ore].uid==oreUid&&p->items[ore].state==3&&p->items[ore].tile==dest&&p->items[ore].worker==0&&p->items[ore].destination==-1&&p->materialAvailable[2].count(ore)&&!p->freeStockpiles.count(dest));
  CHECK(!p->itemsByTile.count(lower)&&p->itemsByTile.at(dest).count(ore)&&!df_audit_logistics(p.get()));
  auto delivered=snap(p.get());CHECK(!delivered.empty());p.reset();p=restore(delivered);CHECK(p&&snap(p.get())==delivered&&p->items[ore].uid==oreUid&&p->items[ore].tile==dest&&!df_audit_logistics(p.get()));
  std::cout<<"POST_DELIVERY_CANONICAL side="<<side<<" mode="<<mode<<" PASS"<<std::endl;
  std::cout<<"ORE_DELIVERY side="<<side<<" mode="<<mode<<" uid="<<oreUid<<" dest="<<dest<<" steps="<<steps<<" carried=1 audit=PASS active_rejection=allocation_free"<<std::endl;
 }
 // Reject the same footprint after public adoption, with first allocation armed.
 auto p=restore(cp);CHECK(p);auto xyz=p->pos(lower);
 CHECK(!df_designate_structural_stockpile(p.get(),xyz[0],xyz[1],xyz[2]));
 auto adopted=snap(p.get());CHECK(!adopted.empty());fail_after=0;bool rejected=!op(p.get());bool untouched=fail_after==0;fail_after=-1;
 CHECK(rejected&&untouched&&snap(p.get())==adopted&&!df_audit_logistics(p.get()));
 std::cout<<"PASS occupied stair publication side="<<side<<" mode="<<mode<<" faults="<<faults.size()<<" protected_rejection=allocation_free"<<std::endl;
 return 0;
}
