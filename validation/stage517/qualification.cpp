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
 int rr=0,ii=0;CHECK(df_get_construction_provenance(control.get(),1,1,z,&rr,&ii)==3&&rr==7&&ii==1);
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
 // The normal tick reopens destroyed wall jobs. Verify pending repair is
 // backed by the original released kit, not a newly created identity.
 int r=0,id=0;CHECK(!n->solid(a)&&df_get_construction_provenance(n,1,1,z,&r,&id)==4&&r==7&&id==1);
 CHECK(!n->solid(b)&&df_get_construction_provenance(n,5,1,z,&r,&id)==4&&r==7&&id==2);
 CHECK(replay_equal(n,initial));std::vector<DFCommand> journal(df_journal_count(n));CHECK(df_journal_copy(n,journal.data(),int(journal.size()))==int(journal.size()));
 int toggles=0,generated=0;for(auto cmd:journal){toggles+=cmd.kind==207;generated+=cmd.kind==206;}CHECK(toggles==3&&!generated);
 auto malformed=journal;for(auto& cmd:malformed)if(cmd.kind==207){cmd.b=1;break;}CHECK(!df_replay(initial.data(),uint32_t(initial.size()),malformed.data(),int(malformed.size()),n->s.tick));
 malformed=journal;for(auto& cmd:malformed)if(cmd.kind==207){cmd.a=2;break;}CHECK(!df_replay(initial.data(),uint32_t(initial.size()),malformed.data(),int(malformed.size()),n->s.tick));
 std::cout<<"AUTO_OVERLOAD roots=2 first_tile="<<a<<" second_tile="<<b<<" toggles=3 generated_commands=0 fault_rejected="<<rejected<<" pause=PASS envelope171=PASS malformed=PASS replay=PASS tick="<<n->s.tick<<"\n";
 return 0;
}
static int rescue_gate(){
 // Use actual masonry impact rather than a falling geological roof:
 // the evacuation policy can correctly prevent burial under a roof.
 DFConfig cfg{8,8,8,3,42};World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();auto initial=snap(n);CHECK(!df_journal_begin(n)&&modes(n));
 int z=n->dwarves[0].z;CHECK(!df_designate_structural_wall(n,5,5,z,4)&&!df_supply_structural_item(n,4,0,0,z)&&wait_built(n,5,5,z,7,1));
 int x=3,y=2,top=n->index(x,y,z),bottom=n->index(x,y,z-1);
 CHECK(!df_fluid_excavate(n,x,y+1,z-1)&&!df_set_stairs(n,x,y+1,z)&&!df_set_stairs(n,x,y+1,z-1));
 CHECK(!df_designate_structural_infrastructure(n,x,y,z,1,1)&&!df_supply_structural_item(n,4,0,1,z)&&wait_built(n,x,y,z,11,2));
 CHECK(!df_set_reconstruction_enabled(n,x,y,z,0));
 CHECK(!df_designate_structural_stockpile(n,0,3,z)&&!df_supply_structural_item(n,7,x,y,z));
 int victim=0;for(int i=0;i<300;++i){CHECK(!df_step(n,1)&&!df_audit_logistics(n));
  for(const auto& item:n->items)if(item.uid==3&&item.state==2&&item.tile==top)victim=item.worker;
  if(victim)break;
 }
 CHECK(victim>0);
 CHECK(!df_fluid_excavate(n,x,y,z-1)&&n->destroyedSurfaces.count(top));
 bool assigned=false;for(int i=0;i<100;++i){
  CHECK(!df_step(n,1)&&!df_audit_logistics(n));
  if(n->burial&&n->burial->buried(victim)&&!n->rescueJobs.jobs().empty()){assigned=true;break;}
 }
 CHECK(assigned&&n->solid(bottom));
 for(int i=0;i<5;++i)CHECK(!df_supply_structural_item(n,7,5,5,z+1));
 int tile=-1,uid=0;uint64_t excess=0;CHECK(get(n,tile,uid,excess)&&tile==n->index(5,5,z)&&uid==1);
 CHECK(!df_set_automatic_overload(n,1));auto before=snap(n);int j=df_journal_count(n);
 CHECK(!automatic_overload_boundary(n)&&snap(n)==before&&df_journal_count(n)==j);
 CHECK(!df_step(n,1)&&n->solid(tile)&&!df_audit_logistics(n));
 CHECK(replay_equal(n,initial)&&checkpoint(n));
 unsigned deferred=1;for(int i=0;i<150&&n->solid(tile);++i){
  bool active=(n->burial&&n->burial->size())||!n->rescueJobs.jobs().empty()||n->rescueWorker||n->accessDig.worker||!n->corridorDigs.empty()||!n->generalDigs.empty();
  CHECK(!df_step(n,1)&&!df_audit_logistics(n));
  if(active){++deferred;CHECK(n->solid(tile));}
 }
 CHECK(!n->solid(tile)&&n->rescueRecovered>=1&&!n->burial->buried(victim));
 int recipe=0,id=0;CHECK(df_get_construction_provenance(n,5,5,z,&recipe,&id)==4&&recipe==7&&id==1);
 CHECK(replay_equal(n,initial)&&checkpoint(n));
 std::cout<<"AUTO_RESCUE actual_masonry_burial=PASS active_rescue=PASS deferred_ticks="<<deferred<<" recovered_and_resumed=PASS replay=PASS tick="<<n->s.tick<<"\n";return 0;
}
static int cascade(){
 DFConfig cfg{8,8,8,1,42};World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();auto initial=snap(n);
 CHECK(!df_journal_begin(n)&&modes(n)&&!df_enable_automatic_bridge_spans(n));int z=n->dwarves[0].z;
 for(int x:{1,3})CHECK(!df_designate_structural_infrastructure(n,x,1,z,4,4)&&!df_supply_structural_item(n,4,0,0,z)&&wait_built(n,x,1,z,14,x==1?1:2));
 CHECK(!df_set_stairs(n,0,1,z)&&!df_set_stairs(n,0,1,z+1));
 CHECK(!df_designate_bridge_span(n,1,1,3,1,z+1)&&!df_supply_structural_item(n,4,0,0,z)&&wait_built(n,2,1,z+1,13,3));
 // A separate actual wall job moves the worker off both upper banks.
 CHECK(!df_designate_structural_wall(n,5,5,z,4)&&!df_supply_structural_item(n,4,0,0,z)&&wait_built(n,5,5,z,7,4));
 for(int x:{1,3})CHECK(!df_set_reconstruction_enabled(n,x,1,z,0));
 CHECK(!df_set_reconstruction_enabled(n,2,1,z+1,0));
 for(int i=0;i<7;++i)CHECK(!df_supply_structural_item(n,7,1,1,z+1));
 for(int i=0;i<6;++i)CHECK(!df_supply_structural_item(n,7,3,1,z+1));
 CHECK(!df_supply_structural_item(n,7,2,1,z+1));
 int left=n->index(1,1,z),right=n->index(3,1,z),deck=n->index(2,1,z+1);
 WorldSnapshot s;CHECK(!n->inspect_world_loads(s)&&s.spans.size()==1);
 CHECK(s.cells[left].total()>fortress::load::capacity(Column)&&s.cells[right].total()<=fortress::load::capacity(Column)&&s.cells[deck].total()<fortress::load::capacity(Surface));
 int tile=-1,uid=0;uint64_t excess=0;CHECK(get(n,tile,uid,excess)&&tile==left&&uid==1);
 auto rightBefore=s.cells[right].total();
 CHECK(!df_set_automatic_overload(n,1));int j=df_journal_count(n);auto tick=n->s.tick;
 CHECK(!df_step(n,1)&&!n->solid(left)&&n->solid(right)&&!n->destroyedSurfaces.count(deck)&&n->s.tick==tick+1);
 WorldSnapshot shifted;CHECK(!n->inspect_world_loads(shifted)&&shifted.spans.size()==1);
 CHECK(!shifted.spans[0].nodes[0].anchor&&shifted.spans[0].nodes[2].reaction==shifted.spans[0].deckInput);
 CHECK(shifted.cells[right].total()>fortress::load::capacity(Column)&&get(n,tile,uid,excess)&&tile==right&&uid==2);
 auto rightAfter=shifted.cells[right].total();CHECK(checkpoint(n)&&!df_audit_logistics(n)&&df_journal_count(n)==j);
 CHECK(!df_step(n,1)&&n->s.tick==tick+2&&!n->solid(right)&&n->destroyedSurfaces.count(deck)&&df_journal_count(n)==j);
 int recipe=0,id=0;for(int x:{1,3})CHECK(df_get_construction_provenance(n,x,1,z,&recipe,&id)==3&&recipe==14&&id==(x==1?1:2));
 CHECK(df_get_construction_provenance(n,2,1,z+1,&recipe,&id)==3&&recipe==13&&id==3);
 CHECK(df_get_construction_provenance(n,5,5,z,&recipe,&id)==2&&recipe==7&&id==4);
 std::vector<DFItem> items(df_copy_items(n,nullptr,0));CHECK(items.size()==17&&df_copy_items(n,items.data(),int(items.size()))==17);
 std::set<int> ids;for(auto item:items)CHECK(ids.insert(item.id).second&&item.id!=4);CHECK(ids.count(1)&&ids.count(2)&&ids.count(3));
 CHECK(!df_audit_logistics(n)&&checkpoint(n)&&replay_equal(n,initial));
 std::cout<<"AUTO_CASCADE right_load_before="<<rightBefore<<" right_load_after="<<rightAfter<<" two_root_ticks=PASS dependent_deck=PASS original_kits=PASS replay=PASS\n";return 0;
}
static int cadence(){
 DFConfig cfg{64,64,17,1,42};World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();auto initial=snap(n);
 CHECK(!df_journal_begin(n)&&modes(n));int z=n->dwarves[0].z;
 CHECK(!df_designate_structural_wall(n,1,1,z,4)&&!df_supply_structural_item(n,4,0,0,z)&&wait_built(n,1,1,z,7,1));
 CHECK(!df_set_reconstruction_enabled(n,1,1,z,0));
 while(n->s.tick%10!=1)CHECK(!df_step(n,1));
 for(int i=0;i<5;++i)CHECK(!df_supply_structural_item(n,7,1,1,z+1));
 int tile=-1,uid=0;uint64_t excess=0;CHECK(get(n,tile,uid,excess)&&tile==n->index(1,1,z)&&uid==1);
 CHECK(!df_set_automatic_overload(n,1));int j=df_journal_count(n);auto tick=n->s.tick;
 for(int i=0;i<9;++i)CHECK(!df_step(n,1)&&n->solid(tile)&&df_journal_count(n)==j);
 CHECK(n->s.tick==tick+9&&checkpoint(n));
 CHECK(!df_step(n,1)&&!n->solid(tile)&&n->s.tick==tick+10&&df_journal_count(n)==j);
 CHECK(checkpoint(n)&&!df_audit_logistics(n)&&replay_equal(n,initial));
 std::cout<<"AUTO_CADENCE cells="<<n->tiles.size()<<" deferred_ticks=9 due_tick=PASS checkpoint=PASS replay=PASS\n";return 0;
}

#ifndef FE_STAGE517_NO_MAIN
int main(int argc,char** argv){
 std::cout<<std::unitbuf;std::cerr<<std::unitbuf;std::string mode=argc>1?argv[1]:"scheduled";
 int rc=mode=="scheduled"?scheduled():mode=="rescue"?rescue_gate():mode=="cascade"?cascade():mode=="cadence"?cadence():1;
 if(!rc)std::cout<<"PASS Stage517 "<<mode<<'\n';return rc;
}

#endif
