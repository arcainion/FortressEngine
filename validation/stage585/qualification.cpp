// Reuse the accepted Stage584 public admission and observation helpers.
#define FE_STAGE584_NO_MAIN
#include "../stage584/qualification.cpp"
#undef FE_STAGE584_NO_MAIN

static int stage585_saturation(int workerCount){
 DFConfig cfg{24,24,8,workerCount,42};World world(df_create(&cfg),df_destroy);CHECK(world);auto n=world.get();
 auto origin=snap(n);CHECK(!origin.empty()&&!df_journal_begin(n)&&stage584_modes(n));
 CHECK(!df_enable_structural_nutrition_reservations(n)&&n->fairConstructionScheduling&&!n->scalableWorkshopScheduling);
 const int z=n->dwarves[0].z;
 constexpr int total=20,projects=4,perProject=5;
 std::vector<std::pair<int,int>> sites;
 std::set<int> used;
 // Independently feasible, separated wall workfaces. Leave the supply
 // corridor clear; do not prepare terrain or relocate workers.
 for(int y=3;y<22&&sites.size()<total;++y)for(int x=3;x<21&&sites.size()<total;++x){
  int target=n->index(x,y,z),stage=n->index(x+1,y,z);
  if(construction_pair_preflight(n,target,stage,7,false,false))continue;
  bool legal=true;
  for(int t:used)if(n->distance(target,t)<3||n->distance(stage,t)<3)legal=false;
  for(const auto& d:n->dwarves)if(n->index(d.x,d.y,d.z)==target||n->index(d.x,d.y,d.z)==stage)legal=false;
  if(!legal)continue;
  sites.emplace_back(target,stage);used.insert(target);used.insert(stage);
 }
 std::cout<<"Stage585 selected="<<sites.size()<<" workers="<<workerCount<<" z="<<z<<"\n";
 CHECK(sites.size()==total);
 const std::array<uint32_t,projects> priority{{1,200,30,200}};
 std::array<uint32_t,projects> ids{};
 std::map<int,int> stageIndex;
 // Group by interleaved spatial ordinal rather than neighbouring blocks.
 for(int g=0;g<projects;++g){
  std::vector<std::pair<int,int>> group;
  for(int k=0;k<perProject;++k){int i=k*projects+g;group.push_back(sites[i]);stageIndex.emplace(sites[i].second,i);}
  CHECK(!stage584_admit(n,priority[g],group,std::vector<uint32_t>(perProject,7),{},&ids[g])&&ids[g]==uint32_t(g+1));
 }
 auto initial=snap(n);auto initialJournal=journal_of(n);
 CHECK(df_activate_construction_project(n,ids[0])==-2&&df_activate_construction_project(n,ids[3])==-2&&snap(n)==initial&&command_equal(journal_of(n),initialJournal));
 for(int g:{1,3,2,0})CHECK(!df_activate_construction_project(n,ids[g]));
 CHECK(n->structuralWorkshops.size()==total&&stage584_clean(n));
 unsigned excluded=0;
 for(const auto& d:n->dwarves){
  auto it=n->structuralWorkshops.lower_bound(int((uint64_t(n->s.tick)+d.id)%n->tiles.size()));
  if(it==n->structuralWorkshops.end())it=n->structuralWorkshops.begin();
  bool seen=false;
  for(int k=0;k<16;++k){seen|=it->first==sites.back().second;if(++it==n->structuralWorkshops.end())it=n->structuralWorkshops.begin();}
  excluded+=!seen;
 }
 CHECK(excluded>0);
 World clone(nullptr,df_destroy);
 std::array<int,total> reserved{},installed{};reserved.fill(-1);installed.fill(-1);
 std::array<int,projects> first{},last{},counts{};first.fill(-1);last.fill(-1);
 std::set<int> supplied,installedUids,workersSeen;
 unsigned peak=0,peakProjects=0,batches=0,drinks=0,meals=0;
 uint64_t heldWorkerTicks=0;
 int firstSupply=-1,finalSupply=-1;
 auto supply=[&](int type,int tile){
  auto q=n->pos(tile);
  if(df_supply_structural_item(n,type,q[0],q[1],q[2]))return false;
  if(clone&&df_supply_structural_item(clone.get(),type,q[0],q[1],q[2]))return false;
  return true;
 };
 auto provision=[&](){
  for(size_t i=0;i<n->dwarves.size();++i){
   const auto& d=n->dwarves[i];if(!d.health||n->nutrition[i]>=0)continue;
   int at=n->index(d.x,d.y,d.z);
   for(int type:{11,10}){
    if((type==11?d.drink:d.food)>=3000)continue;
    auto legal=[&](int t){return t>=0&&n->walkable(t)&&!n->construction_owned(t)&&!n->structuralStockpiles.count(t)&&!n->terrain_footprint_reserved(t)&&!n->tiles[t].stairs&&!n->unsafe_heat(t)&&n->connected(at,t);};
    int source=-1;if(legal(at))source=at;else for(int t:n->neighbors(at))if(legal(t)){source=t;break;}
    if(source<0)continue;
    bool exists=false;for(int id:n->materialAvailable[type])if(n->items[id].tile==source){exists=true;break;}
    if(exists)continue;
    if(!supply(type,source))return false;
    if(type==11)++drinks;else ++meals;
   }
  }
  return true;
 };
 auto batch=[&](){
  for(int j=0;j<4;++j){
   const int tile=n->index(1+j,1,z);
   int uid=int(n->nextUid);if(!supply(4,tile)||!supplied.insert(uid).second)return false;
  }
  ++batches;finalSupply=int(n->s.tick);if(firstSupply<0)firstSupply=finalSupply;
  std::cout<<"Stage585 batch="<<batches<<" tick="<<n->s.tick<<" supplied="<<supplied.size()<<" installed="<<installedUids.size()<<"\n";
  return true;
 };
 CHECK(batch());
 int cloneTick=-1,finalTick=-1;
 for(int iteration=0;iteration<1800;++iteration){
  if(installedUids.size()==supplied.size()&&batches<5){CHECK(batch());}
  CHECK(provision()&&!df_step(n,1)&&stage584_clean(n));
  if(clone)CHECK(!df_step(clone.get(),1)&&stage584_clean(clone.get())&&snap(n)==snap(clone.get()));
  std::set<int> currentWorkers,currentStages,currentProjects;
  for(size_t j=0;j<n->items.size();++j){
   const auto& v=n->items[j];if(v.type!=4||!stage584_held(n,j))continue;
   auto found=stageIndex.find(v.destination);CHECK(found!=stageIndex.end()&&supplied.count(v.uid)&&v.worker&&currentWorkers.insert(v.worker).second&&currentStages.insert(v.destination).second);
   int i=found->second,g=i%projects;
   CHECK(n->constructionProjects->owner(uint32_t(sites[i].first))==ids[g]);
   currentProjects.insert(g);workersSeen.insert(v.worker);
   if(reserved[i]<0)reserved[i]=int(n->s.tick);
   if(first[g]<0)first[g]=int(n->s.tick);
  }
  peak=std::max(peak,unsigned(currentWorkers.size()));peakProjects=std::max(peakProjects,unsigned(currentProjects.size()));
  heldWorkerTicks+=currentWorkers.size();
  for(int i=0;i<total;++i){
   int uid=0;bool built=stage584_built(n,sites[i].first,7,&uid);
   if(installed[i]>=0){CHECK(built&&installedUids.count(uid));continue;}
   if(!built)continue;
   CHECK(reserved[i]>=0&&supplied.count(uid)&&installedUids.insert(uid).second);
   installed[i]=int(n->s.tick);int g=i%projects;
   if(++counts[g]==perProject)last[g]=installed[i];
  }
  // Capture the actual first batch with at least one reservation; all later
  // provisioning, batch arrivals and ticks are independently repeated.
  if(!clone&&batches==1&&!currentWorkers.empty()){
   auto cp=snap(n);clone.reset(df_load(cp.data(),uint32_t(cp.size())));CHECK(clone&&snap(clone.get())==cp);cloneTick=int(n->s.tick);
  }
  if(iteration%100==0){
   unsigned alive=0;for(const auto& d:n->dwarves)alive+=d.health>0;
   std::cout<<"Stage585 progress tick="<<n->s.tick<<" installed="<<installedUids.size()<<" held="<<currentWorkers.size()<<" alive="<<alive<<" groups="<<counts[0]<<","<<counts[1]<<","<<counts[2]<<","<<counts[3]<<"\n";
  }
  if(installedUids.size()==total){finalTick=int(n->s.tick);break;}
 }
 CHECK(finalTick>=0&&batches==5&&supplied==installedUids&&clone&&cloneTick>=0&&finalSupply>cloneTick&&peakProjects>=2&&peak>=2);
 // Explicit finite-workload bounds, not a general infinite-stream proof.
 int maxWait=0,maxService=0;
 for(int i=0;i<total;++i){CHECK(reserved[i]>=firstSupply&&installed[i]>=reserved[i]);maxWait=std::max(maxWait,reserved[i]-firstSupply);maxService=std::max(maxService,installed[i]-reserved[i]);}
 for(int g=0;g<projects;++g){
  CHECK(counts[g]==perProject&&first[g]>=firstSupply&&last[g]>=first[g]&&last[g]-firstSupply<=1800);
  std::cout<<"Stage585 project="<<ids[g]<<" priority="<<priority[g]<<" first_reservation="<<first[g]<<" completion="<<last[g]<<" wait="<<first[g]-firstSupply<<"\n";
  CHECK(!df_complete_construction_project(n,ids[g])&&!df_complete_construction_project(clone.get(),ids[g]));
 }
 for(const auto& d:n->dwarves)CHECK(d.health>0);
 CHECK(stage584_clean(n)&&snap(n)==snap(clone.get())&&checkpoint(n)&&replay_equal(n,origin));
 std::cout<<"PASS Stage585 saturation workers="<<workerCount<<" sites="<<total<<" projects="<<projects<<" batches="<<batches<<" legacy_excluded="<<excluded<<" peak_held="<<peak<<" peak_projects="<<peakProjects<<" unique_workers="<<workersSeen.size()<<" held_worker_ticks="<<heldWorkerTicks<<" max_wait="<<maxWait<<" max_service="<<maxService<<" drinks="<<drinks<<" meals="<<meals<<" checkpoint_tick="<<cloneTick<<" final_tick="<<finalTick<<" distinct_kits=20 suffix_replay=PASS\n";
 return 0;
}
int main(int argc,char** argv){
 lifecycle_diagnostics();std::cout<<std::unitbuf;std::cerr<<std::unitbuf;
 std::string mode=argc==2?argv[1]:"";return mode=="workers4"?stage585_saturation(4):mode=="workers8"?stage585_saturation(8):1;
}
