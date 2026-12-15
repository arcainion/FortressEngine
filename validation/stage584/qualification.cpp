#define FE_STAGE542_NO_MAIN
#include "../stage542/qualification.cpp"

// Public commands perform all mutations. Internal reads observe exact
// worker, kit, project and worksite ownership, never manufacture progress.
static bool stage584_modes(DFWorld* w){
 return modes(w)&&!df_enable_structural_history(w)&&!df_enable_strict_repair_claims(w)&&!df_enable_fair_construction_scheduling(w)&&!df_enable_construction_projects(w);
}
static int stage584_admit(DFWorld* w,uint32_t priority,const std::vector<std::pair<int,int>>& sites,const std::vector<uint32_t>& kinds,const std::vector<uint32_t>& deps,uint32_t* id){
 std::vector<uint32_t> targets,stages;
 for(auto s:sites){targets.push_back(uint32_t(s.first));stages.push_back(uint32_t(s.second));}
 return df_designate_typed_construction_blueprint(w,priority,targets.data(),stages.data(),kinds.data(),int32_t(sites.size()),deps.empty()?nullptr:deps.data(),int32_t(deps.size()),id);
}
static bool stage584_built(DFWorld* w,int tile,int recipe,int* uid=nullptr){
 auto p=w->pos(tile);int r=0,u=0;bool ok=df_get_construction_provenance(w,p[0],p[1],p[2],&r,&u)==2&&r==recipe&&u>0;
 if(uid)*uid=u;return ok;
}
static bool stage584_clean(DFWorld* w){
 return !df_audit_logistics(w)&&w->explicit_construction_ownership_valid()&&w->project_members_valid();
}
static bool stage584_held(const DFWorld* w,size_t i){return w->items[i].state==1||w->items[i].state==2;}
static int stage584_shortage(){
 DFConfig cfg{16,16,8,2,42};World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();
 auto origin=snap(n);CHECK(!origin.empty()&&!df_journal_begin(n)&&stage584_modes(n));
 int z=n->dwarves[0].z,a=n->index(7,7,z),b=n->index(11,7,z),sa=n->index(8,7,z),sb=n->index(12,7,z),c=n->index(7,11,z),sc=n->index(8,11,z);
 int alternative=n->index(9,7,z);
 CHECK(!construction_pair_preflight(n,alternative,sa,7,false,false));
 uint32_t first=0,second=0,join=0,bad=999;
 CHECK(!stage584_admit(n,10,{{a,sa}},{7},{},&first)&&first==1);
 auto before=snap(n);auto journal=journal_of(n);
 CHECK(stage584_admit(n,10,{{alternative,sa}},{7},{},&bad)==-2&&bad==999&&snap(n)==before&&command_equal(journal_of(n),journal));
 CHECK(!stage584_admit(n,10,{{b,sb}},{7},{},&second)&&second==2);
 CHECK(!stage584_admit(n,255,{{c,sc}},{7},{second,first},&join)&&join==3);
 CHECK(df_activate_construction_project(n,second)==-2&&!df_activate_construction_project(n,first)&&!df_activate_construction_project(n,second));
 CHECK(!df_supply_structural_item(n,4,1,1,z));
 for(int t=0;t<300&&!stage584_held(n,0);++t)CHECK(!df_step(n,1)&&stage584_clean(n));
 CHECK(n->items.size()==1&&stage584_held(n,0)&&n->items[0].worker&&n->items[0].uid==1);
 const int stage=n->items[0].destination;CHECK(stage==sa||stage==sb);
 const uint32_t winner=stage==sa?first:second,peer=stage==sa?second:first;
 const int target=stage==sa?a:b,peerTarget=stage==sa?b:a,peerStage=stage==sa?sb:sa;
 const int physicalTile=n->items[0].tile;
 CHECK(n->freeStockpiles.count(peerStage)&&n->freeStockpiles.count(sc)&&n->project_draft_target(c));
 auto active=snap(n);auto prefix=journal_of(n);World clone(df_load(active.data(),uint32_t(active.size())),df_destroy);CHECK(clone&&snap(clone.get())==active);
 arm_lifecycle_fault("project_contention_cancel",0);int rc=df_cancel_construction_project(n,winner);disarm_lifecycle_fault();
 CHECK(rc==-3&&snap(n)==active&&command_equal(journal_of(n),prefix)&&stage584_clean(n));
 CHECK(!df_cancel_construction_project(n,winner)&&!df_cancel_construction_project(clone.get(),winner)&&snap(n)==snap(clone.get()));
 CHECK(released_site(n,target,stage)&&n->explicit_construction_stage(peerTarget)==peerStage&&n->constructionProjects->owner(peerTarget)==peer);
 CHECK(n->items[0].uid==1&&n->items[0].state==0&&!n->items[0].worker&&n->items[0].destination==-1&&n->items[0].tile==physicalTile);
 CHECK(n->constructionProjects->find(join)->state==fortress::ConstructionProjects::State::draft&&!n->constructionProjects->ready(join)&&df_activate_construction_project(n,join)==-2);
 for(int t=0;t<500&&!stage584_built(n,peerTarget,7);++t){
  CHECK(!df_step(n,1)&&!df_step(clone.get(),1)&&stage584_clean(n)&&snap(n)==snap(clone.get()));
  CHECK(n->project_draft_target(c)&&!stage584_built(n,c,7));
 }
 int uid=0;CHECK(stage584_built(n,peerTarget,7,&uid)&&uid==1&&n->items.size()==1&&n->items[0].state==4);
 CHECK(!df_complete_construction_project(n,peer)&&df_activate_construction_project(n,join)==-2&&!df_cancel_construction_project(n,join));
 CHECK(released_site(n,c,sc));
 // The old staging tile must be usable by a new project ID, not just
 // freed in a derived index. Reuse the exact original workface.
 uint32_t replacement=0;CHECK(!stage584_admit(n,1,{{target,stage}},{7},{},&replacement)&&replacement==4);
 CHECK(n->constructionProjects->owner(target)==replacement&&n->explicit_construction_stage(target)==stage);
 CHECK(!df_activate_construction_project(n,replacement)&&!df_supply_structural_item(n,4,1,1,z));
 for(int t=0;t<500&&!stage584_built(n,target,7);++t)CHECK(!df_step(n,1)&&stage584_clean(n));
 CHECK(stage584_built(n,target,7,&uid)&&uid==2&&stage584_built(n,peerTarget,7,&uid)&&uid==1&&n->items.size()==2);
 CHECK(!df_complete_construction_project(n,replacement)&&stage584_clean(n)&&checkpoint(n)&&replay_equal(n,origin));
 std::cout<<"PASS Stage584 shortage conflict=PASS cancel_rollback=PASS original_uid_handover=1 readmitted_uid=2 blocked_join=PASS staging_reuse=PASS suffix_replay=PASS tick="<<n->s.tick<<" cancelled="<<winner<<" peer="<<peer<<"\n";return 0;
}
static int stage584_overlap(){
 DFConfig cfg{24,24,8,8,42};World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();
 auto origin=snap(n);CHECK(!origin.empty()&&!df_journal_begin(n)&&stage584_modes(n));
 const std::array<int,6> targets{{2379,2383,2387,2391,2395,2429}};
 int z=n->dwarves[0].z;CHECK(z==4);
 uint32_t a=0,b=0,c=0;
 CHECK(!stage584_admit(n,10,{{targets[0],targets[0]+1},{targets[1],targets[1]+1}},{7,8},{},&a)&&a==1);
 CHECK(!stage584_admit(n,10,{{targets[2],targets[2]+1},{targets[3],targets[3]+1}},{9,10},{},&b)&&b==2);
 CHECK(!stage584_admit(n,255,{{targets[4],targets[4]+1},{targets[5],targets[5]+1}},{11,12},{a,b},&c)&&c==3);
 CHECK(df_activate_construction_project(n,b)==-2&&!df_activate_construction_project(n,a)&&!df_activate_construction_project(n,b));
 for(int i=0;i<4;++i)CHECK(!df_supply_structural_item(n,4,1+i,1,z));
 World clone(nullptr,df_destroy);bool overlapSeen=false;int firstTick=-1,secondTick=-1;
 auto all=[&](int start,int end){for(int i=start;i<end;++i)if(!stage584_built(n,targets[i],7+i))return false;return true;};
 for(int t=0;t<500&&!(all(0,2)&&all(2,4));++t){
  CHECK(!df_step(n,1)&&stage584_clean(n));
  if(clone)CHECK(!df_step(clone.get(),1)&&stage584_clean(clone.get())&&snap(n)==snap(clone.get()));
  std::set<int> workers,stages;std::set<uint32_t> owners;
  for(size_t i=0;i<n->items.size();++i)if(stage584_held(n,i)){
   const auto& item=n->items[i];CHECK(item.worker&&workers.insert(item.worker).second&&stages.insert(item.destination).second);
   auto target=n->construction_target(item.destination);uint32_t owner=n->constructionProjects->owner(uint32_t(target));
   CHECK(owner==a||owner==b);owners.insert(owner);
  }
  CHECK(n->project_draft_target(targets[4])&&n->project_draft_target(targets[5])&&!stage584_built(n,targets[4],11)&&!stage584_built(n,targets[5],12));
  if(!overlapSeen&&owners.size()==2){auto cp=snap(n);clone.reset(df_load(cp.data(),uint32_t(cp.size())));CHECK(clone&&snap(clone.get())==cp);overlapSeen=true;std::cout<<"Stage584 cross_project_reservation tick="<<n->s.tick<<" workers="<<workers.size()<<"\n";}
  if(firstTick<0&&all(0,2))firstTick=int(n->s.tick);
  if(secondTick<0&&all(2,4))secondTick=int(n->s.tick);
 }
 CHECK(overlapSeen&&clone&&firstTick>=0&&secondTick>=0&&all(0,4)&&n->items.size()==4);
 CHECK(!df_complete_construction_project(n,a)&&df_activate_construction_project(n,c)==-2&&!df_complete_construction_project(n,b)&&!df_activate_construction_project(n,c));
 for(int i=0;i<2;++i)CHECK(!df_supply_structural_item(n,4,1+i,2,z));
 for(int t=0;t<500&&!all(4,6);++t)CHECK(!df_step(n,1)&&stage584_clean(n));
 CHECK(all(0,6)&&!df_complete_construction_project(n,c));
 std::set<int> uids;for(int i=0;i<6;++i){int uid=0;CHECK(stage584_built(n,targets[i],7+i,&uid)&&uids.insert(uid).second);}
 CHECK(n->items.size()==6&&uids.size()==6&&stage584_clean(n)&&checkpoint(n)&&replay_equal(n,origin));
 std::cout<<"PASS Stage584 overlap mixed_recipes=6 distinct_kits=6 cross_project_workers=PASS bounded_progress=PASS root1_tick="<<firstTick<<" root2_tick="<<secondTick<<" join=PASS suffix_replay=PASS tick="<<n->s.tick<<"\n";return 0;
}
#ifndef FE_STAGE584_NO_MAIN
int main(int argc,char** argv){
 lifecycle_diagnostics();std::cout<<std::unitbuf;std::cerr<<std::unitbuf;
 std::string mode=argc==2?argv[1]:"";return mode=="shortage"?stage584_shortage():mode=="overlap"?stage584_overlap():1;
}
#endif // FE_STAGE584_NO_MAIN
