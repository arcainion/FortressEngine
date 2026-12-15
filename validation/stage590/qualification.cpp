#define FE_STAGE584_NO_MAIN
#include "../stage584/qualification.cpp"

using Stage590State=fortress::SharedStagingRequests::State;
static const SharedGroupSite stage590_root[]={{2383,2384,8},{2379,2380,7}};
static const SharedGroupSite stage590_peer[]={{2385,2384,7},{2381,2380,7}};
static bool stage590_base(DFWorld* n){
 return stage584_modes(n)&&!enable_shared_staging(n);
}
static bool stage590_groups(DFWorld* n,bool dependent=false){
 uint32_t a=0,b=0;
 return !enqueue_shared_group(n,1,stage590_root,2,nullptr,0,&a)&&a==1&&
  !enqueue_shared_group(n,10,stage590_peer,2,dependent?&a:nullptr,dependent?1:0,&b)&&b==2&&stage584_clean(n);
}
// Each successful control is measured on the same restored snapshot and
// journal recording mode as every injected trial. No synthetic world edits.
template<class Operation> static int stage590_sweep(const char* label,const std::vector<uint8_t>& cp,Operation invoke){
 auto restore=[&](){return World(df_load(cp.data(),uint32_t(cp.size())),df_destroy);};
 World control=restore();CHECK(control&&snap(control.get())==cp&&!df_journal_begin(control.get()));
 uint32_t output=999;
 size_t start=scalar_allocations;int rc=invoke(control.get(),output);size_t count=scalar_allocations-start;
 CHECK(!rc&&count>0&&stage584_clean(control.get())&&checkpoint(control.get()));
 auto expected=snap(control.get());auto expectedJournal=journal_of(control.get());const uint32_t expectedOutput=output;
 CHECK(!expected.empty()&&!expectedJournal.empty());
 size_t failed=0,committed=0;
 for(size_t k=0;k<count;++k){
  World test=restore();CHECK(test&&snap(test.get())==cp&&!df_journal_begin(test.get()));
  output=999;
  arm_lifecycle_fault(label,long(k));rc=invoke(test.get(),output);disarm_lifecycle_fault();
  if(rc){
   CHECK(rc==-3&&output==999&&snap(test.get())==cp&&df_journal_count(test.get())==0&&stage584_clean(test.get()));
   ++failed;CHECK(!invoke(test.get(),output));
  }else ++committed;
  CHECK(output==expectedOutput&&snap(test.get())==expected&&command_equal(journal_of(test.get()),expectedJournal)&&stage584_clean(test.get()));
 }
 CHECK(failed>0&&failed+committed==count&&replay_equal(control.get(),cp));
 std::cout<<"Stage590 sweep="<<label<<" allocations="<<count<<" rejected="<<failed<<" committed="<<committed<<" rollback_retry=PASS replay=PASS\n";
 return 0;
}
static int stage590_faults(){
 DFConfig cfg{24,24,8,4,42};World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();
 CHECK(stage590_base(n));uint32_t id=0;
 CHECK(!enqueue_shared_group(n,1,stage590_root,2,nullptr,0,&id)&&id==1);
 auto cp=snap(n);CHECK(!cp.empty());
 // Admission has a real prerequisite vector and two new typed requests.
 auto admission=[](DFWorld* q,uint32_t& out){uint32_t dep=1;return enqueue_shared_group(q,10,stage590_peer,2,&dep,1,&out);};
 CHECK(!stage590_sweep("group_admission",cp,admission));
 // Independent competing root for acquisition and cancellation.
 CHECK(!enqueue_shared_group(n,10,stage590_peer,2,nullptr,0,&id)&&id==2);
 cp=snap(n);
 auto acquire=[](DFWorld* q,uint32_t&){return acquire_shared_group(q,2);};
 auto cancel=[](DFWorld* q,uint32_t&){return cancel_shared_group(q,2);};
 CHECK(!stage590_sweep("group_acquisition",cp,acquire));
 CHECK(!stage590_sweep("queued_group_cancellation",cp,cancel));
 CHECK(!acquire_shared_group(n,2)&&!df_activate_construction_project(n,2));
 int z=n->dwarves[0].z;
 CHECK(!df_supply_structural_item(n,4,1,1,z)&&!df_supply_structural_item(n,4,2,1,z));
 bool overlap=false;
 for(int t=0;t<300;++t){
  CHECK(!df_step(n,1)&&stage584_clean(n));
  if(stage584_held(n,0)&&stage584_held(n,1)){overlap=true;break;}
  if(stage584_built(n,2381,7)||stage584_built(n,2385,7))break;
 }
 CHECK(overlap&&n->items[0].uid==1&&n->items[1].uid==2&&n->items[0].destination!=n->items[1].destination&&n->items[0].worker!=n->items[1].worker);
 cp=snap(n);
 CHECK(!stage590_sweep("active_group_cancellation",cp,cancel));
 CHECK(!cancel_shared_group(n,2)&&n->structuralWorkshops.empty()&&n->items[0].state==0&&n->items[1].state==0&&n->items[0].uid==1&&n->items[1].uid==2);
 CHECK(!acquire_shared_group(n,1)&&!df_activate_construction_project(n,1));
 for(int t=0;t<500&&!(stage584_built(n,2379,7)&&stage584_built(n,2383,8));++t)CHECK(!df_step(n,1)&&stage584_clean(n));
 int u=0,v=0;CHECK(stage584_built(n,2379,7,&u)&&stage584_built(n,2383,8,&v)&&u!=v&&(u==1||v==1)&&(u==2||v==2)&&!df_complete_construction_project(n,1)&&checkpoint(n));
 std::cout<<"PASS Stage590 faults boundaries=4 concurrent_original_kits=2 exhaustive=PASS rollback_retry=PASS physical_handover=PASS\n";return 0;
}
static uint32_t stage590_get(const std::vector<uint8_t>& b,size_t at){
 return uint32_t(b[at])|(uint32_t(b[at+1])<<8)|(uint32_t(b[at+2])<<16)|(uint32_t(b[at+3])<<24);
}
static void stage590_put(std::vector<uint8_t>& b,size_t at,uint32_t v){
 for(int i=0;i<4;++i)b[at+i]=uint8_t(v>>(8*i));
}
static bool stage590_independent_payloads(const std::vector<uint8_t>& b,uint32_t tiles){
 try{
  uint32_t pc=stage590_get(b,12),sc=stage590_get(b,16);std::vector<uint32_t> projects,requests;
  for(size_t k=0;k<pc;++k)projects.push_back(stage590_get(b,20+k*4));
  for(size_t k=0;k<sc;++k)requests.push_back(stage590_get(b,20+(pc+k)*4));
  return fortress::ConstructionProjects::decode(projects,tiles).encode()==projects&&fortress::SharedStagingRequests::decode(requests,tiles).encode()==requests;
 }catch(...){return false;}
}
static int stage590_codec(){
 DFConfig cfg{24,24,8,4,42};World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();auto origin=snap(n);
 CHECK(!origin.empty()&&!df_journal_begin(n)&&stage590_base(n)&&stage590_groups(n,true));
 auto queued=snap(n);CHECK(stage590_get(queued,4)==174&&stage590_get(queued,20)==2&&stage590_independent_payloads(queued,uint32_t(n->tiles.size()))&&checkpoint(n));
 const size_t shared=20+4*size_t(stage590_get(queued,12));
 auto request=[&](size_t id,size_t field){return shared+4*(4+7*(id-1)+field);};
 // Each mutation has independently valid canonical registries and a
 // recomputed envelope checksum. Only cross-registry/physical validation
 // can reject it. Request fields: id, project, target, stage, recipe,
 // priority, state.
 struct Change{size_t offset;uint32_t value;};
 const std::vector<std::vector<Change>> malformed={
  {{request(1,1),2}},                         // wrong project membership
  {{request(1,4),8}},                         // wrong typed member
  {{request(1,5),2}},                         // wrong priority
  {{request(1,2),2404}},                      // wrong target
  {{request(1,3),2360}},                      // nonadjacent stage
  {{request(1,6),1}},                         // physical lease absent
  {{request(1,6),2},{request(2,6),2}},        // completed request vs draft
  {{request(1,6),3},{request(2,6),3}},        // cancelled request vs draft
  {{20+6*4,1}}                               // active root vs queued requests
 };
 unsigned rejected=0;
 auto reject=[&](const std::vector<uint8_t>& source,const std::vector<Change>& changes){
  auto b=source;for(auto c:changes)stage590_put(b,c.offset,c.value);
  stage590_put(b,b.size()-4,checksum(b.data(),b.size()-4));
  if(!stage590_independent_payloads(b,uint32_t(n->tiles.size())))return false;
  World invalid(df_load(b.data(),uint32_t(b.size())),df_destroy);
  if(invalid)return false;++rejected;return true;
 };
 for(const auto& changes:malformed)CHECK(reject(queued,changes)&&snap(n)==queued);
 CHECK(!acquire_shared_group(n,1)&&stage584_clean(n));auto leased=snap(n);
 CHECK(stage590_independent_payloads(leased,uint32_t(n->tiles.size()))&&checkpoint(n));
 CHECK(reject(leased,{{request(1,6),0}})); // partial lease publication
 CHECK(reject(leased,{{request(1,3),2378}})); // wrong physical mapping
 CHECK(!df_activate_construction_project(n,1)&&checkpoint(n)&&replay_equal(n,origin));
 auto final=snap(n);auto commands=journal_of(n);
 size_t frame=commands.size(),dep=commands.size(),acquire=commands.size();
 for(size_t i=0;i<commands.size();++i){
  if(commands[i].kind==224&&frame==commands.size())frame=i;
  if(commands[i].kind==226)dep=i;
  if(commands[i].kind==227)acquire=i;
 }
 CHECK(frame+2<commands.size()&&dep<commands.size()&&acquire<commands.size());
 unsigned badFrames=0;
 auto bad_replay=[&](std::vector<DFCommand> b){
  World invalid(df_replay(origin.data(),uint32_t(origin.size()),b.data(),int(b.size()),n->s.tick),df_destroy);
  if(invalid)return false;++badFrames;return snap(n)==final;
 };
 {auto b=commands;b[frame].b=0;CHECK(bad_replay(b));}
 {auto b=commands;b[frame].b=33;CHECK(bad_replay(b));}
 {auto b=commands;b[frame].c=65;CHECK(bad_replay(b));}
 {auto b=commands;b[frame].a=256;CHECK(bad_replay(b));}
 {auto b=commands;b[frame+1].kind=226;CHECK(bad_replay(b));}
 {auto b=commands;b[frame+1].tick++;CHECK(bad_replay(b));}
 {auto b=commands;b[frame+1].c=15;CHECK(bad_replay(b));}
 {auto b=commands;std::swap(b[frame+1],b[frame+2]);CHECK(bad_replay(b));}
 {auto b=commands;b[frame+2].a=b[frame+1].a;CHECK(bad_replay(b));}
 {auto b=commands;b[dep].a=0;CHECK(bad_replay(b));}
 {auto b=commands;b[dep].b=1;CHECK(bad_replay(b));}
 {auto b=commands;b[acquire].a=2;CHECK(bad_replay(b));}
 {auto b=commands;b.erase(b.begin()+frame);CHECK(bad_replay(b));}
 {auto b=commands;b.resize(frame+2);CHECK(bad_replay(b));}
 CHECK(rejected==11&&badFrames==14);
 std::cout<<"PASS Stage590 codec independent_valid_payloads=11 cross_registry_rejections="<<rejected<<" malformed_frames="<<badFrames<<" checkpoint_replay=PASS\n";return 0;
}
static int stage590_capacity(){
 DFConfig cfg{48,48,8,4,42};World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();auto origin=snap(n);
 CHECK(!origin.empty()&&!df_journal_begin(n)&&stage590_base(n)&&n->workshop_limit()==64);
 int z=n->dwarves[0].z;std::vector<SharedGroupSite> sites;std::set<int> occupied;
 // Distinct separated public-preflight-valid workfaces. No prepared terrain.
 for(int y=3;y<45&&sites.size()<65;y+=3)for(int x=3;x<44&&sites.size()<65;x+=4){
  int t=n->index(x,y,z),a=n->index(x+1,y,z);
  if(construction_pair_preflight(n,t,a,7,false,false))continue;
  bool clear=true;for(const auto& d:n->dwarves)if(n->index(d.x,d.y,d.z)==t||n->index(d.x,d.y,d.z)==a)clear=false;
  if(!clear||occupied.count(t)||occupied.count(a))continue;
  sites.push_back({t,a,7});occupied.insert(t);occupied.insert(a);
 }
 std::cout<<"Stage590 capacity selected="<<sites.size()<<" workshop_limit="<<n->workshop_limit()<<"\n";
 CHECK(sites.size()==65);
 uint32_t a=0,b=0,c=0,bad=999;
 auto cp=snap(n);auto j=journal_of(n);
 CHECK(enqueue_shared_group(n,1,sites.data(),33,nullptr,0,&bad)==-1&&bad==999&&snap(n)==cp&&command_equal(journal_of(n),j));
 CHECK(!enqueue_shared_group(n,1,sites.data(),32,nullptr,0,&a)&&a==1&&!enqueue_shared_group(n,1,sites.data()+32,32,nullptr,0,&b)&&b==2&&!enqueue_shared_group(n,1,sites.data()+64,1,nullptr,0,&c)&&c==3);
 CHECK(n->sharedStaging->records().size()==65&&n->structuralWorkshops.empty()&&checkpoint(n));
 CHECK(!acquire_shared_group(n,a)&&!acquire_shared_group(n,b)&&n->structuralWorkshops.size()==64&&stage584_clean(n));
 for(size_t i=0;i<64;++i)CHECK(n->sharedStaging->lease(uint32_t(sites[i].stage))==i+1&&n->explicit_construction_stage(sites[i].target)==sites[i].stage);
 cp=snap(n);j=journal_of(n);
 CHECK(acquire_shared_group(n,c)==-2&&snap(n)==cp&&command_equal(journal_of(n),j)&&checkpoint(n));
 World clone(df_load(cp.data(),uint32_t(cp.size())),df_destroy);CHECK(clone&&snap(clone.get())==cp);
 CHECK(!cancel_shared_group(n,a)&&!cancel_shared_group(clone.get(),a)&&n->structuralWorkshops.size()==32);
 CHECK(!acquire_shared_group(n,c)&&!acquire_shared_group(clone.get(),c)&&n->structuralWorkshops.size()==33&&snap(n)==snap(clone.get()));
 CHECK(!cancel_shared_group(n,b)&&!cancel_shared_group(clone.get(),b)&&!cancel_shared_group(n,c)&&!cancel_shared_group(clone.get(),c));
 CHECK(n->structuralWorkshops.empty()&&n->sharedStaging->next_id()==66&&n->constructionProjects->next_id()==4&&n->sharedStaging->records().size()==65&&stage584_clean(n)&&snap(n)==snap(clone.get())&&checkpoint(n)&&replay_equal(n,origin));
 std::cout<<"PASS Stage590 capacity group_members=32 active_worksites=64 queued_requests=65 rejected_overflow=PASS release_reacquire=PASS replay=PASS\n";return 0;
}
int main(int argc,char** argv){
 lifecycle_diagnostics();std::cout<<std::unitbuf;std::cerr<<std::unitbuf;
 std::string mode=argc==2?argv[1]:"";return mode=="faults"?stage590_faults():mode=="codec"?stage590_codec():mode=="capacity"?stage590_capacity():1;
}
