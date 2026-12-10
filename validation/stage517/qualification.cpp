#define FE_STAGE516_NO_MAIN
#include "../stage516/qualification.cpp"
static uint32_t word(const std::vector<uint8_t>& b,size_t at){uint32_t v=0;for(int i=0;i<4;++i)v|=uint32_t(b.at(at+i))<<(8*i);return v;}
static void put(std::vector<uint8_t>& b,size_t at,uint32_t v){for(int i=0;i<4;++i)b.at(at+i)=uint8_t(v>>(8*i));}
static void resign(std::vector<uint8_t>& b){put(b,b.size()-4,checksum(b.data(),b.size()-4));}
static bool replay_equal(DFWorld* n,const std::vector<uint8_t>& initial){
 auto cp=snap(n);std::vector<DFCommand> j(df_journal_count(n));if(df_journal_copy(n,j.data(),int(j.size()))!=int(j.size()))return false;
 World replay(df_replay(initial.data(),uint32_t(initial.size()),j.data(),int(j.size()),n->s.tick),df_destroy);return replay&&snap(replay.get())==cp;
}
static int scheduled(){
 DFConfig cfg{8,8,8,1,42};World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();auto initial=snap(n);
 CHECK(df_get_automatic_overload(n)==0&&df_set_automatic_overload(n,1)==-2&&snap(n)==initial);
 CHECK(!df_journal_begin(n)&&modes(n));int z=n->dwarves[0].z;
 for(int x:{1,5}){int kit=x==1?1:2;CHECK(!df_designate_structural_wall(n,x,1,z,4)&&!df_supply_structural_item(n,4,0,0,z)&&wait_built(n,x,1,z,7,kit));}
 for(int x:{1,5})for(int i=0;i<5;++i)CHECK(!df_supply_structural_item(n,7,x,1,z+1));
 auto disabled=snap(n);int j=df_journal_count(n),a=n->index(1,1,z),b=n->index(5,1,z);
 int tile=-1,uid=0;uint64_t excess=0;CHECK(get(n,tile,uid,excess)&&tile==a&&uid==1&&excess==29);
 World legacy(df_load(disabled.data(),uint32_t(disabled.size())),df_destroy);CHECK(legacy&&df_get_automatic_overload(legacy.get())==0&&!df_step(legacy.get(),2)&&legacy->solid(a)&&legacy->solid(b));
 CHECK(df_set_automatic_overload(n,2)==-1&&snap(n)==disabled);
 fail_after=0;int rc=df_set_automatic_overload(n,1);fail_after=-1;
 // Journal capacity may already be available; require rejection atomicity if allocation is needed.
 if(rc)CHECK(rc==-3&&snap(n)==disabled&&df_journal_count(n)==j);
 CHECK(!df_set_automatic_overload(n,1)&&df_get_automatic_overload(n)==1&&df_journal_count(n)==j+1);
 auto enabled=snap(n);CHECK(word(enabled,4)==171&&enabled.size()==disabled.size()+16&&word(enabled,8)==disabled.size());
 CHECK(std::equal(disabled.begin(),disabled.end(),enabled.begin()+12)&&checkpoint(n));
 CHECK(!df_set_automatic_overload(n,1)&&snap(n)==enabled&&df_journal_count(n)==j+1);
 auto bad=enabled;put(bad,8,word(bad,8)-1);resign(bad);CHECK(!df_load(bad.data(),uint32_t(bad.size())));
 bad=enabled;put(bad,16,171);resign(bad);CHECK(!df_load(bad.data(),uint32_t(bad.size())));
 // Wrap an incompatible legacy checkpoint with a valid outer checksum.
 Writer outer;outer.u(0x46534644);outer.u(171);outer.u(uint32_t(initial.size()));outer.b.insert(outer.b.end(),initial.begin(),initial.end());outer.u(checksum(outer.b.data(),outer.b.size()));
 CHECK(!df_load(outer.b.data(),uint32_t(outer.b.size())));
 // Early failure inside the pre-tick inspection: no advance or mutation.
 for(int k:{0,1,2,3}){fail_after=k;rc=df_step(n,1);fail_after=-1;CHECK(rc==-3&&snap(n)==enabled&&df_journal_count(n)==j+1);}
 // Test late stage failures at the internal due boundary, without running
 // unrelated worker AI allocations. Compare against one successful boundary.
 World control(df_load(enabled.data(),uint32_t(enabled.size())),df_destroy);CHECK(control);
 size_t base=scalar_allocations;CHECK(!automatic_overload_boundary(control.get()));size_t alloc=scalar_allocations-base;
 auto expected=snap(control.get());CHECK(alloc>12&&!control->solid(a)&&control->solid(b));
 unsigned rejected=0;
 for(size_t k:std::set<size_t>{0,1,2,3,alloc/4,alloc/2,alloc*3/4,alloc-2,alloc-1}){
  World q(df_load(enabled.data(),uint32_t(enabled.size())),df_destroy);CHECK(q);
  fail_after=long(k);rc=automatic_overload_boundary(q.get());fail_after=-1;
  if(rc){CHECK(rc==-3&&snap(q.get())==enabled);++rejected;CHECK(!automatic_overload_boundary(q.get()));}
  CHECK(snap(q.get())==expected);
 }
 CHECK(rejected>=4);
 uint32_t tick=n->s.tick;CHECK(!df_step(n,1)&&n->s.tick==tick+1&&!n->solid(a)&&n->solid(b)&&df_journal_count(n)==j+1);
 CHECK(get(n,tile,uid,excess)&&tile==b&&uid==2);
 auto between=snap(n);CHECK(checkpoint(n));
 CHECK(!df_set_automatic_overload(n,0)&&df_get_automatic_overload(n)==0&&word(snap(n),4)!=171);
 CHECK(!df_step(n,2)&&n->solid(b)&&!df_set_automatic_overload(n,1));
 CHECK(!df_step(n,1)&&!n->solid(b)&&df_get_automatic_overload(n)==1&&checkpoint(n)&&!df_audit_logistics(n));
 int r=0,id=0;CHECK(df_get_construction_provenance(n,1,1,z,&r,&id)==3&&id==1);
 CHECK(df_get_construction_provenance(n,5,1,z,&r,&id)==3&&id==2);
 CHECK(replay_equal(n,initial));std::vector<DFCommand> journal(df_journal_count(n));CHECK(df_journal_copy(n,journal.data(),int(journal.size()))==int(journal.size()));
 int toggles=0,generated=0;for(auto cmd:journal){toggles+=cmd.kind==207;generated+=cmd.kind==206;}CHECK(toggles==3&&!generated);
 auto malformed=journal;for(auto& cmd:malformed)if(cmd.kind==207){cmd.b=1;break;}CHECK(!df_replay(initial.data(),uint32_t(initial.size()),malformed.data(),int(malformed.size()),n->s.tick));
 malformed=journal;for(auto& cmd:malformed)if(cmd.kind==207){cmd.a=2;break;}CHECK(!df_replay(initial.data(),uint32_t(initial.size()),malformed.data(),int(malformed.size()),n->s.tick));
 std::cout<<"AUTO_OVERLOAD roots=2 first_tile="<<a<<" second_tile="<<b<<" toggles=3 generated_commands=0 fault_rejected="<<rejected<<" pause=PASS envelope171=PASS malformed=PASS replay=PASS tick="<<n->s.tick<<"\n";
 return 0;
}
static int rescue_gate(){
 // Actual public structural collapse and real rescue assignment. Build a
 // distant wall first, then create a geological burial above a live worker.
 DFConfig cfg{8,8,8,3,42};World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();auto initial=snap(n);CHECK(!df_journal_begin(n)&&modes(n));
 int z=n->dwarves[0].z;CHECK(!df_designate_structural_wall(n,5,5,z,4)&&!df_supply_structural_item(n,4,0,0,z)&&wait_built(n,5,5,z,7,1));
 // Place an unsupported natural stone one level above each eligible worker.
 bool roof=false;for(const auto& d:n->dwarves){if(d.health&&d.z==z&&d.x<4&&df_place_wall(n,d.x,d.y,z+1)==0){roof=true;break;}}CHECK(roof);
 bool assigned=false;
 for(int i=0;i<100;++i){CHECK(!df_step(n,1)&&!df_audit_logistics(n));if(n->burial&&n->burial->size()&&!n->rescueJobs.jobs().empty()){assigned=true;break;}}
 CHECK(assigned);
 for(int i=0;i<5;++i)CHECK(!df_supply_structural_item(n,7,5,5,z+1));
 int tile=-1,uid=0;uint64_t excess=0;CHECK(get(n,tile,uid,excess)&&tile==n->index(5,5,z)&&uid==1);
 CHECK(!df_set_automatic_overload(n,1));auto before=snap(n);int j=df_journal_count(n);
 CHECK(!automatic_overload_boundary(n)&&snap(n)==before&&df_journal_count(n)==j);
 CHECK(!df_step(n,1)&&n->solid(tile)&&!df_audit_logistics(n));
 CHECK(replay_equal(n,initial)&&checkpoint(n));
 std::cout<<"AUTO_RESCUE actual_burial=PASS active_rescue=PASS deferred_root=PASS replay=PASS tick="<<n->s.tick<<"\n";return 0;
}
int main(int argc,char** argv){
 std::cout<<std::unitbuf;std::cerr<<std::unitbuf;std::string mode=argc>1?argv[1]:"scheduled";
 int rc=mode=="scheduled"?scheduled():mode=="rescue"?rescue_gate():1;
 if(!rc)std::cout<<"PASS Stage517 "<<mode<<'\n';return rc;
}
