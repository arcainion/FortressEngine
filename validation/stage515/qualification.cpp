#define main stage513_main
#include "../stage513/world_load.cpp"
#undef main
using namespace fortress::load;
static bool get(DFWorld* w,int& tile,int& uid,uint64_t& excess){return df_get_structural_overload(w,&tile,&uid,&excess)==0;}
static bool journal_equal(DFWorld* w,int count){return df_journal_count(w)==count;}
static int fault_sweep(DFWorld* source,int tile,int uid){
 auto cp=snap(source);CHECK(!cp.empty());
 World control(df_load(cp.data(),uint32_t(cp.size())),df_destroy);CHECK(control&&!df_journal_begin(control.get()));
 size_t base=scalar_allocations;CHECK(!df_apply_structural_overload(control.get(),tile,uid));
 size_t allocations=scalar_allocations-base;auto expected=snap(control.get());CHECK(!expected.empty()&&allocations>8);
 std::set<size_t> points;
 for(size_t i=0;i<std::min<size_t>(16,allocations);++i)points.insert(i);
 for(size_t i=1;i<=16;++i)points.insert(allocations-i);
 for(size_t i=1;i<16;++i)points.insert(allocations*i/16);
 unsigned rejected=0,completed=0;
 for(auto k:points){
  World w(df_load(cp.data(),uint32_t(cp.size())),df_destroy);CHECK(w&&!df_journal_begin(w.get()));
  fail_after=long(k);int rc=df_apply_structural_overload(w.get(),tile,uid);fail_after=-1;
  if(rc){CHECK(rc==-3||rc==-2);CHECK(snap(w.get())==cp&&journal_equal(w.get(),0));++rejected;
   CHECK(!df_apply_structural_overload(w.get(),tile,uid)&&snap(w.get())==expected&&journal_equal(w.get(),1));}
  else{CHECK(snap(w.get())==expected&&journal_equal(w.get(),1));++completed;}
  CHECK(!df_audit_logistics(w.get()));
 }
 CHECK(rejected>=8);
 std::cout<<"OVERLOAD_FAULT_SWEEP allocations="<<allocations<<" sampled="<<points.size()<<" rejected="<<rejected<<" completed="<<completed<<" unchanged_and_retry=PASS\n";
 return 0;
}
static int finish(DFWorld* n,const std::vector<uint8_t>& initial,int tile,int uid){
 auto cp=snap(n);CHECK(!cp.empty()&&checkpoint(n)&&!df_audit_logistics(n));
 std::vector<DFCommand> j(df_journal_count(n));CHECK(df_journal_copy(n,j.data(),int(j.size()))==int(j.size()));
 CHECK(!j.empty()&&j.back().kind==206&&j.back().a==tile&&j.back().b==uid&&!j.back().c);
 World replay(df_replay(initial.data(),uint32_t(initial.size()),j.data(),int(j.size()),n->s.tick),df_destroy);
 CHECK(replay&&snap(replay.get())==cp);
 auto bad=j;bad.back().c=1;CHECK(!df_replay(initial.data(),uint32_t(initial.size()),bad.data(),int(bad.size()),n->s.tick));
 bad=j;bad.back().b=uid+1000;CHECK(!df_replay(initial.data(),uint32_t(initial.size()),bad.data(),int(bad.size()),n->s.tick));
 bad=j;bad.back().a=tile+1;CHECK(!df_replay(initial.data(),uint32_t(initial.size()),bad.data(),int(bad.size()),n->s.tick));
 CHECK(df_apply_structural_overload(n,tile,uid)==-2&&snap(n)==cp&&journal_equal(n,int(j.size())));
 WorldSnapshot s;CHECK(world_check(n,s,true));
 std::cout<<"OVERLOAD_REPLAY exact=PASS malformed=3 stale=PASS checkpoint=PASS tick="<<n->s.tick<<'\n';return 0;
}
static int deck_case(){
 DFConfig cfg{8,8,8,1,42};World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();auto initial=snap(n);
 int tile=-1,uid=0;uint64_t excess=0;
 CHECK(df_get_structural_overload(n,&tile,&uid,&excess)==-2&&snap(n)==initial);
 CHECK(!df_journal_begin(n)&&modes(n)&&!df_enable_automatic_bridge_spans(n));
 int z=n->dwarves[0].z;
 for(int y=0;y<8;++y)CHECK(!df_fluid_excavate(n,2,y,z-1));
 CHECK(!df_designate_bridge_span(n,1,0,3,0,z)&&!df_supply_structural_item(n,4,0,1,z));
 int kind=0;for(int t=0;t<350&&df_get_structural_infrastructure(n,2,0,z,&kind)!=2;++t)CHECK(!df_step(n,1)&&!df_audit_logistics(n));
 int recipe=0,kit=0;CHECK(df_get_construction_provenance(n,2,0,z,&recipe,&kit)==2&&recipe==13&&kit==1);
 CHECK(get(n,tile,uid,excess)&&tile==-1&&!uid&&!excess);
 // Move the worker onto the one-cell deck by actual tool hauling.
 CHECK(!df_designate_structural_stockpile(n,4,0,z)&&!df_supply_structural_item(n,7,0,0,z));
 DFItem cargo{};bool carried=false;
 for(int t=0;t<300;++t){
  CHECK(!df_step(n,1)&&!df_audit_logistics(n)&&df_copy_items(n,&cargo,1)==1);
  if(cargo.state==2&&cargo.x==2&&cargo.y==0&&cargo.z==z){carried=true;break;}
  if(cargo.state==3)break;
 }
 CHECK(carried&&cargo.id==2);
 CHECK(!df_supply_structural_item(n,7,2,0,z)&&!df_supply_structural_item(n,7,2,0,z));
 auto before=snap(n);int j=df_journal_count(n);auto worker=n->dwarves[0];
 CHECK(worker.x==2&&worker.y==0&&worker.z==z&&worker.health>250);
 CHECK(get(n,tile,uid,excess)&&tile==n->index(2,0,z)&&uid==kit&&excess==25);
 CHECK(snap(n)==before&&journal_equal(n,j));
 CHECK(df_apply_structural_overload(n,tile,uid+10)==-2&&df_apply_structural_overload(n,tile+1,uid)==-2&&snap(n)==before&&journal_equal(n,j));
 CHECK(!fault_sweep(n,tile,uid));const auto tick=n->s.tick;
 CHECK(!df_apply_structural_overload(n,tile,uid)&&n->s.tick==tick&&journal_equal(n,j+1));
 CHECK(df_get_construction_provenance(n,2,0,z,&recipe,&kit)==3&&recipe==13&&kit==uid);
 const auto& landed=n->dwarves[0];CHECK(landed.x==2&&landed.y==0&&landed.z==z-1&&landed.health<=worker.health-250);
 std::vector<DFItem> items(df_copy_items(n,nullptr,0));CHECK(items.size()==4&&df_copy_items(n,items.data(),int(items.size()))==4);
 std::set<int> ids;for(auto v:items){CHECK(v.x==2&&v.y==0&&v.z==z-1&&v.state!=1&&v.state!=2&&ids.insert(v.id).second);}
 CHECK(ids==std::set<int>({1,2,3,4}));
 WorldSnapshot after;CHECK(!n->inspect_world_loads(after)&&after.bridgeInput==0&&after.input==after.foundation+after.unresolved);
 std::cout<<"OVERLOAD_DECK worker_drop="<<worker.z-landed.z<<" health_before="<<worker.health<<" health_after="<<landed.health<<" kit_and_three_tools=PASS carried_release=PASS excess="<<excess<<"\n";
 return finish(n,initial,tile,uid);
}
static int column_case(){
 DFConfig cfg{8,8,8,1,42};World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();auto initial=snap(n);
 CHECK(!df_journal_begin(n)&&modes(n)&&!df_enable_automatic_bridge_spans(n));int z=n->dwarves[0].z;
 auto build=[&](int x,int y,int zz,int k){int kind=0;for(int t=0;t<350&&df_get_structural_infrastructure(n,x,y,zz,&kind)!=2;++t)if(df_step(n,1)||df_audit_logistics(n))return false;return df_get_structural_infrastructure(n,x,y,zz,&kind)==2&&kind==k;};
 for(int x:{1,3}){CHECK(!df_designate_structural_infrastructure(n,x,1,z,4,4)&&!df_supply_structural_item(n,4,0,0,z)&&build(x,1,z,4));}
 CHECK(!df_set_stairs(n,0,1,z)&&!df_set_stairs(n,0,1,z+1));
 CHECK(!df_designate_bridge_span(n,1,1,3,1,z+1)&&!df_supply_structural_item(n,4,0,0,z)&&build(2,1,z+1,3));
 int recipe=0,deckUid=0;CHECK(df_get_construction_provenance(n,2,1,z+1,&recipe,&deckUid)==2&&deckUid==3);
 for(int i=0;i<9;++i)CHECK(!df_supply_structural_item(n,7,1,1,z+1));
 int tile=-1,uid=0;uint64_t excess=0;CHECK(get(n,tile,uid,excess)&&tile==n->index(1,1,z)&&uid==1&&excess>=50);
 CHECK(!fault_sweep(n,tile,uid));
 CHECK(!df_apply_structural_overload(n,tile,uid));
 CHECK(df_get_construction_provenance(n,1,1,z,&recipe,&uid)==3&&recipe==14&&uid==1);
 CHECK(df_get_construction_provenance(n,2,1,z+1,&recipe,&deckUid)==2&&recipe==13&&deckUid==3);
 WorldSnapshot after;CHECK(!n->inspect_world_loads(after)&&after.spans.size()==1);
 const auto& span=after.spans[0];CHECK(!span.nodes[0].anchor&&span.nodes[2].anchor&&span.nodes[2].reaction==span.deckInput);
 std::cout<<"OVERLOAD_COLUMN released_uid="<<uid<<" retained_deck="<<deckUid<<" right_reaction="<<span.nodes[2].reaction<<" excess="<<excess<<"\n";
 return finish(n,initial,tile,uid);
}
#ifndef FE_STAGE515_NO_MAIN
int main(int argc,char** argv){
 std::cout<<std::unitbuf;std::cerr<<std::unitbuf;
 std::string mode=argc>1?argv[1]:"deck";int rc=mode=="deck"?deck_case():mode=="column"?column_case():1;
 if(!rc)std::cout<<"PASS Stage515 "<<mode<<'\n';return rc;
}

#endif
