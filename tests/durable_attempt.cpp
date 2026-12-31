#include <thread>
#include <chrono>
#define FE012_FIXTURE_ONLY
#include "environmental_archive.cpp"
#include "fe052_connected_fixture.h"
using Env=Session::Environment;
using Resolution=Store::Resolution;
static WorldId source(){return {95,1,1};}
static void magma(){
 auto a=thermal(23),b=thermal(23);CHECK(add(a.get(),3)==1);
 PhysicalExchange ex(96,42);auto x=ex.import_new(save(a.get())),y=ex.import_new(save(b.get()));CHECK(x&&y&&ex.enroll(*x,1)==1);
 auto s=migrate(ex);auto g=Archive::genesis(s.snapshot());CHECK(g);auto u=Archive::open(g->checkpoint,g->head);CHECK(u);
 TilePosition at{4,4,1};CHECK(u->depart({{96,1},1,*x,*y,at}));
 auto original=energy(*u,*y);CHECK(u->change_environment(*y,Env::magma,at));auto hot=energy(*u,*y);
 CHECK(hot.magma_volume==original.magma_volume+1&&hot.magma_added==original.magma_added+1&&hot.energy_added>original.energy_added);
 auto tail=u->tail();CHECK(!u->settle({96,1},TransferStage::arrived)&&u->tail()==tail);
 CHECK(u->change_environment(*y,Env::drain_magma,at));auto cooled=energy(*u,*y);
 CHECK(cooled.magma_volume==original.magma_volume&&cooled.magma_removed==original.magma_removed+1);
 CHECK(u->settle({96,1},TransferStage::cancelled)&&u->reconcile()->live_by_material[3]==1&&same_world(u->exchange().item(1)->owner,*x));
 auto next=u->seal();CHECK(next&&Archive::verify_link(g->checkpoint,g->head,*next));
 std::cout<<"FE-014 magma intervention, blocked arrival, cancellation and replay PASS\n";
}
static void setup(const fs::path& p){
 CHECK(!fs::exists(p));for(auto path:{"data","local","authority","genesis","attempt","seal","blocked"})fs::create_directories(p/path);
 auto w=thermal(23);CHECK(add(w.get(),3)==1);PhysicalExchange ex(95,42);auto a=ex.import_new(save(w.get()));CHECK(a&&same_world(*a,source())&&ex.enroll(*a,1)==1);
 auto s=migrate(ex);auto g=Archive::genesis(s.snapshot());CHECK(g);
 Store::FileAuthority service(p/"authority");Store store(p/"data",p/"local",service);Store::FileAttempt genesis(p/"genesis");
 CHECK(store.initialize(*g,nullptr,&genesis)==Result::committed);auto receipt=genesis.load();CHECK(receipt&&store.resolve(*receipt)==Resolution::confirmed);
 // Missing receipt directory refuses publication, without advancing the head.
 auto h=store.head();Store::FileAttempt missing(p/"absent"/"record");CHECK(h&&store.append(*h,[](Archive& a){return a.step(source());},nullptr,&missing)==Result::indeterminate&&store.head()==h);
}
static void setup_chronological(const fs::path& p,const fs::path& prefix,const std::string& operation=""){
 CHECK(!fs::exists(p));for(auto path:{"data","local","authority","genesis","attempt","seal"})fs::create_directories(p/path);
 auto read=[](const fs::path& path){std::ifstream file(path,std::ios::binary);CHECK(file);return Archive::Bytes(std::istreambuf_iterator<char>(file),{});};
 if(prefix.filename()=="fe049-autonomous"||prefix.filename()=="fe052-connected"||prefix.filename()=="fe053-arbitration"||prefix.filename()=="fe054-multi"||prefix.filename()=="fe055-dry"||prefix.filename()=="fe055-integrated"){
  bool arbitration=prefix.filename()=="fe053-arbitration"||prefix.filename()=="fe054-multi";
  auto base=read(prefix.string()+(arbitration?"-genesis.fpa":"-base.fpa")),cp=read(prefix.string()+(arbitration?"-base.fpa":"-active.fpa")),proof=read(prefix.string()+(arbitration?"-base.fpt":"-active.fpt"));
  auto head=archive_sha256(cp);Archive::Seal seal{cp,proof,head};
  CHECK(Archive::verify_link(base,archive_sha256(base),seal));
  auto a=Archive::open(cp,head);CHECK(a);auto tail=a->tail();
  if(!arbitration&&prefix.filename()!="fe055-dry"&&prefix.filename()!="fe055-integrated")CHECK(tail==read(prefix.string()+"-active.tail"));
  if(prefix.filename()=="fe055-integrated"){
   auto expected=read(prefix.string()+"-final.fpa");std::ofstream f(p/"expected.fpa",std::ios::binary);f.write(reinterpret_cast<const char*>(expected.data()),expected.size());CHECK(f);
  }
  // Install an already-authenticated fixture head in the isolated test store.
  // The operation under test must subsequently use the real durable CAS.
  const auto td=archive_sha256(tail);
  auto write=[&](const Archive::Bytes& bytes){auto hash=archive_sha256(bytes);std::string name;const char* hex="0123456789abcdef";for(auto b:hash){name+=hex[b>>4];name+=hex[b&15];}std::ofstream out(p/"data"/name,std::ios::binary);out.write(reinterpret_cast<const char*>(bytes.data()),bytes.size());CHECK(out);};
  write(cp);write(tail);Store::FileAuthority service(p/"authority");CHECK(service.compare_exchange(std::nullopt,{1,head,td}));
  Store store(p/"data",p/"local",service);auto h=store.head();CHECK(h&&store.recover(*h));return;
 }
 auto checkpoint=read(prefix.string()+"-genesis.fpa"),proof=read(prefix.string()+"-genesis.fep");
 auto head=archive_sha256(checkpoint);Archive::Seal g{std::move(checkpoint),std::move(proof),head};CHECK(Archive::verify_genesis(g));
 Store::FileAuthority service(p/"authority");Store store(p/"data",p/"local",service);Store::FileAttempt genesis(p/"genesis");
 CHECK(store.initialize(g,nullptr,&genesis)==Result::committed);
 if(prefix.filename()=="fe050-geology"){
  WorldId w{180,1,1};auto append=[&](auto f){auto h=store.head();CHECK(h&&store.append(*h,f)==Result::committed);};
  append([&](Archive& a){return a.certify_geological_frontier(w);});append([&](Archive& a){return a.promote_hub_topology(w);});
  append([&](Archive& a){return a.promote_ordered_topology(w);});append([&](Archive& a){return a.promote_connected_authority(w);});append([&](Archive& a){return a.promote_hub_lifetimes(w);});
  auto h=store.head();CHECK(h&&store.seal(*h)==Result::committed);
  h=store.head();CHECK(h&&h->checkpoint==archive_sha256(read(prefix.string()+"-base.fpa")));
 }
 if(prefix.filename()=="fe048-bridge"){
  WorldId a{179,1,1},b{179,2,1},food{179,3,1},access{179,4,1};
  auto append=[&](auto f){auto h=store.head();CHECK(h&&store.append(*h,f)==Result::committed);};
  append([&](Archive& r){return r.certify_geological_frontier(a);});append([&](Archive& r){return r.certify_geological_frontier(b);});
  append([&](Archive& r){return r.promote_hub_topology(a);});append([&](Archive& r){return r.promote_hub_topology(b);});
  append([&](Archive& r){return r.promote_ordered_topology(a);});append([&](Archive& r){return r.promote_connected_authority(a);});append([&](Archive& r){return r.promote_connected_authority(b);});append([&](Archive& r){return r.promote_hub_lifetimes(a);});
  for(auto w:{food,access}){append([&](Archive& r){return r.certify_geological_frontier(w);});append([&](Archive& r){return r.promote_hub_topology(w);});append([&](Archive& r){return r.promote_ordered_topology(w);});append([&](Archive& r){return r.promote_connected_authority(w);});append([&](Archive& r){return r.promote_hub_lifetimes(w);});}
  for(int j=0;j<4;++j){auto h=store.head();CHECK(h);auto r=store.recover(*h);CHECK(r);auto obs=r->access_observation(access,1);if(obs&&obs->event.after_state)break;append([&](Archive& r){return r.step_ordered_topology(access);});}
  append([&](Archive& r){return r.depart({{179,1},1,b,a,{4,1,3}});});append([&](Archive& r){return r.depart({{179,2},2,b,food,{13,10,4}});});
  auto h=store.head();CHECK(h&&store.seal(*h)==Result::committed);
  if(operation=="bridge-admission"){
   append([&](Archive& r){return r.change_causal_environment(a,Env::water,{1,4,4});});
   h=store.head();CHECK(h&&store.seal(*h)==Result::committed);
   h=store.head();CHECK(h&&h->checkpoint==archive_sha256(read(prefix.parent_path()/"fe048-water-base.fpa")));
  }
 }
 if(prefix.filename()=="fe032-mass"){
  auto h=store.head();CHECK(h&&store.append(*h,[](Archive& a){return a.depart({{159,1},1,{159,1,1},{159,2,1},{6,5,4}});})==Result::committed);
  h=store.head();CHECK(h&&store.append(*h,[](Archive& a){return a.settle({159,1},TransferStage::arrived);})==Result::committed);
  h=store.head();CHECK(h&&store.append_geological_certificate(*h,{159,2,1})==Result::committed);
  h=store.head();CHECK(h&&store.seal(*h)==Result::committed);
  h=store.head();CHECK(h&&h->checkpoint==archive_sha256(read(prefix.string()+"-next.fpa")));
 }
 if(prefix.filename()=="fe037-mixed"){
  WorldId w{166,1,1};auto append=[&](auto f){auto h=store.head();CHECK(h&&store.append(*h,f)==Result::committed);};
  append([&](Archive& a){return a.certify_geological_frontier(w);});
  append([&](Archive& a){return a.edit_geological_hub(w,true,{6,4,4});});
  append([&](Archive& a){return a.edit_geological_hub(w,true,{7,4,4});});
  append([&](Archive& a){return a.change_environment(w,Env::heat,{15,12,4});});
  append([&](Archive& a){return a.change_environment(w,Env::cool,{15,12,4});});
 }
 if(prefix.filename()=="fe043-hubs"){
  WorldId a{178,1,1},b{178,2,1};auto append=[&](auto f){auto h=store.head();CHECK(h&&store.append(*h,f)==Result::committed);};
  append([&](Archive& r){return r.certify_geological_frontier(a);});append([&](Archive& r){return r.certify_geological_frontier(b);});
  append([&](Archive& r){return r.promote_hub_topology(a);});append([&](Archive& r){return r.promote_hub_topology(b);});
  append([&](Archive& r){return r.promote_ordered_topology(a);});append([&](Archive& r){return r.promote_connected_authority(a);});append([&](Archive& r){return r.promote_connected_authority(b);});
  if(operation!="hub-lifetime-promote")append([&](Archive& r){return r.promote_hub_lifetimes(a);});
  if(operation=="connected-race"||operation=="connected-intervention"){auto h=store.head();CHECK(h&&store.append_departure(*h,{{178,1},1,b,a,{12,10,4}})==Result::committed);}
 }
 if(prefix.filename()=="fe042-custody"){
  WorldId a{175,1,1},b{175,2,1};auto append=[&](auto f){auto h=store.head();CHECK(h&&store.append(*h,f)==Result::committed);};
  append([&](Archive& r){return r.certify_geological_frontier(a);});append([&](Archive& r){return r.certify_geological_frontier(b);});
  append([&](Archive& r){return r.promote_hub_topology(a);});append([&](Archive& r){return r.promote_hub_topology(b);});
  append([&](Archive& r){return r.promote_connected_authority(a);});append([&](Archive& r){return r.promote_connected_authority(b);});
  if(operation=="connected-arrive"||operation=="connected-cancel"){
   auto h=store.head();CHECK(h&&store.append_departure(*h,{{175,1},1,a,b,{8,8,4}})==Result::committed);
  }
 }
 if(prefix.filename()=="fe042-ordered"){
  WorldId w{173,1,1};auto append=[&](auto f){auto h=store.head();CHECK(h&&store.append(*h,f)==Result::committed);};
  append([&](Archive& a){return a.certify_geological_frontier(w);});
  append([&](Archive& a){return a.promote_hub_topology(w);});
  append([&](Archive& a){return a.edit_affected_hub(w,true,{5,4,4});});
 }
 if(prefix.filename()=="fe040-production-crash"){
  WorldId w{176,1,1};auto append=[&](auto f){auto h=store.head();CHECK(h&&store.append(*h,f)==Result::committed);};
  append([&](Archive& a){return a.certify_geological_frontier(w);});
  append([&](Archive& a){return a.promote_hub_topology(w);});
  append([&](Archive& a){return a.promote_hub_mutation(w);});
  auto h=store.head();CHECK(h);auto recovered=store.recover(*h);CHECK(recovered&&recovered->has_mutation_authority(w));
  auto& rows=recovered->records().back().trace;CHECK(std::any_of(rows.begin(),rows.end(),[](auto r){return r.kind==6;}));
  append([&](Archive& a){return a.change_environment(w,Env::heat,{15,12,4});});
  append([&](Archive& a){return a.change_environment(w,Env::cool,{15,12,4});});
 }
 if(prefix.filename()=="fe040-mutation"||prefix.filename()=="fe040-merge"){
  const bool merge=prefix.filename()=="fe040-merge";WorldId w{merge?174u:173u,1,1};TilePosition at=merge?TilePosition{5,5,4}:TilePosition{5,4,4};
  auto append=[&](auto f){auto h=store.head();CHECK(h&&store.append(*h,f)==Result::committed);};
  append([&](Archive& a){return a.certify_geological_frontier(w);});
  append([&](Archive& a){return a.promote_hub_topology(w);});
  append([&](Archive& a){return a.edit_combined_hub(w,true,at);});
  if(merge){append([&](Archive& a){return a.promote_hub_mutation(w);});auto h=store.head();CHECK(h);auto recovered=store.recover(*h);CHECK(recovered&&recovered->has_mutation_authority(w)&&recovered->exchange().item(2)->retired);}
  else {auto h=store.head();CHECK(h);auto preview=store.recover(*h);CHECK(preview&&preview->promote_hub_mutation(w)&&preview->has_mutation_authority(w));
   auto& rows=preview->records().back().trace;CHECK(std::count_if(rows.begin(),rows.end(),[](auto r){return r.kind==20&&r.recipe==6;})==2&&store.head()==h);}
 }
 if(prefix.filename()=="fe039-phase"){
  auto h=store.head();CHECK(h&&store.append_geological_certificate(*h,{171,1,1})==Result::committed);
  h=store.head();CHECK(h);auto preview=store.recover(*h);CHECK(preview&&preview->promote_hub_topology({171,1,1})&&preview->has_topology_authority({171,1,1}));
  auto& rows=preview->records().back().trace;CHECK(std::count_if(rows.begin(),rows.end(),[](auto r){return r.kind==19&&r.recipe==6;})==2&&store.head()==h);
 }
 if(prefix.filename()=="fe038-topology-crash"){
  WorldId w{168,1,1};auto append=[&](auto f){auto h=store.head();CHECK(h&&store.append(*h,f)==Result::committed);};
  append([&](Archive& a){return a.certify_geological_frontier(w);});
  append([&](Archive& a){return a.edit_geological_hub(w,true,{6,4,4});});
  append([&](Archive& a){return a.change_hub_environment(w,Env::heat,{15,12,4});});
  append([&](Archive& a){return a.change_hub_environment(w,Env::cool,{15,12,4});});
  auto h=store.head();CHECK(h);auto preview=store.recover(*h);CHECK(preview&&preview->step_hub_topology(w));
  auto& rows=preview->records().back().trace;CHECK(std::count_if(rows.begin(),rows.end(),[](auto r){return r.kind==18;})==2&&store.head()==h);
 }
 if(prefix.filename()=="fe038-production-crash"){
  WorldId w{170,1,1};auto append=[&](auto f){auto h=store.head();CHECK(h&&store.append(*h,f)==Result::committed);};
  append([&](Archive& a){return a.certify_geological_frontier(w);});
  append([&](Archive& a){return a.step_hub_topology(w);});
  auto h=store.head();CHECK(h);auto recovered=store.recover(*h);CHECK(recovered);
  auto& rows=recovered->records().back().trace;CHECK(std::any_of(rows.begin(),rows.end(),[](auto r){return r.kind==6;}));
  append([&](Archive& a){return a.change_hub_environment(w,Env::heat,{15,12,4});});
  append([&](Archive& a){return a.change_hub_environment(w,Env::cool,{15,12,4});});
 }
 if(operation=="hub-add"||operation=="hub-remove"){
  auto append=[&](auto f){auto h=store.head();CHECK(h&&store.append(*h,f)==Result::committed);};
  for(uint64_t id=1;id<=2;++id){append([&](Archive& a){return a.depart({{160,id},id,{160,1,1},{160,2,1},{5,5,4}});});append([&](Archive& a){return a.settle({160,id},TransferStage::arrived);});}
  auto h=store.head();CHECK(h&&store.append_geological_certificate(*h,{160,2,1})==Result::committed);
  if(operation=="hub-remove"){h=store.head();CHECK(h&&store.append_geological_hub(*h,{160,2,1},true,{5,5,4})==Result::committed);h=store.head();CHECK(h&&store.append_consolidation(*h,{160,2,1})==Result::committed);}
  h=store.head();CHECK(h&&store.seal(*h)==Result::committed);
 }

}
static std::vector<Archive::ConnectedAction> connected_intervention(){
 WorldId w{178,1,1};return {Archive::EnvironmentalEdit{w,Env::heat,{15,12,4}},Archive::HubEdit{w,true,{12,10,4},0},Archive::HubEdit{w,false,{12,10,4},1},Archive::Settlement{{178,1},TransferStage::cancelled}};
}
static std::vector<Archive::ConnectedAction> geological_batch(const Archive& a){
 WorldId w{180,1,1};auto cp=a.exchange().adapter().native_checkpoint(w);CHECK(cp);NativeWorld native(df_load(cp->data(),cp->size()));CHECK(native);
 DFStats stats{};CHECK(!df_get_stats(native.get(),&stats));
 return {Archive::RecipeTick{w,stats.tick+1,{{3,{1},7},{4,{2,3},0}}},Archive::EnvironmentalEdit{w,Env::heat,{15,12,4}}};
}
static Archive::MultiInputTick multi_input_guard(){
 return {{182,1,1},3,{1,2,3,4},{{2,{1114,0,13,0,0,-1,-1}},{3,{1114,0,13,0,0,-1,-1}},{2,{1114,13,1,0,2,-1,1114}}},{}};
}
// Construct the guarded admission from the authenticated dry-window
// predecessor. The fixed old lifetime prevents rebasing a retry.
static std::optional<Archive::PhaseRedistributionTick> dry_guard(const Archive& a){
 WorldId w{179,1,1};TilePosition at{1,4,4};if(a.hub_epoch(w,at)!=2u)return std::nullopt;
 auto n=fe052_fixture::native(a,w);DFStats stats{};DFPhaseTile phase{};
 if(!n||df_get_stats(n.get(),&stats)||df_get_phase_tile(n.get(),1,4,4,&phase))return std::nullopt;
 if(stats.tick!=358||phase.water||phase.steam)return std::nullopt;
 return Archive::PhaseRedistributionTick{w,at,359,0,0,0,0,2,Archive::BridgeKitExpectation{8,1,0,-1}};
}
static int action(const fs::path& p,const std::string& op,int stage){
 Store::FileAuthority service(p/"authority");stop_at=static_cast<Store::Stage>(stage);
 Store store(p/"data",p/"local",service,stage<0?nullptr:stop);
 Store::FileAttempt receipt(p/(op=="seal"?"seal":"attempt"));auto h=store.head();CHECK(h);
 auto batch=[&](){auto recovered=store.recover(*h);CHECK(recovered);return geological_batch(*recovered);};
 auto integrated=[&](){auto a=store.recover(*h);return a?fe052_fixture::actions(*a):std::nullopt;};
 if(op=="geological-integrated-new"){auto a=store.recover(*h);auto actions=a?fe055_fixture::actions(*a):std::nullopt;return actions&&store.append_connected_intervention(*h,*actions,nullptr,&receipt)==Result::committed?0:3;}
 if(op=="geological-integrated"){auto actions=integrated();return actions&&store.append_connected_intervention(*h,*actions,nullptr,&receipt)==Result::committed?0:3;}
 if(op=="bridge-dry"){auto a=store.recover(*h);auto guard=a?dry_guard(*a):std::nullopt;return guard&&store.append_connected_intervention(*h,{*guard},nullptr,&receipt)==Result::committed?0:3;}
 auto r=op=="geological-multi"?store.append_connected_intervention(*h,{multi_input_guard()},nullptr,&receipt):op=="geological-custody"?store.append_connected_intervention(*h,{Archive::CustodyTick{{182,1,1},3,3,{{1114,0,13,0,0,-1,-1}}}},nullptr,&receipt):
  op=="bridge-hub-guard"?store.append_connected_intervention(*h,{Archive::BridgeHubTick{{179,1,1},{1,2,4},1,false,4}},nullptr,&receipt):
  op=="bridge-fluid-tick"?store.append_bridge_fluid(*h,{179,1,1},nullptr,&receipt):
  op=="geological-batch"?store.append_connected_intervention(*h,batch(),nullptr,&receipt):
  op=="seal"?store.seal(*h,nullptr,&receipt):
  op=="bridge-cycle"?store.append_bridge_environment_cycle(*h,{179,1,1},1,{0,1,4},nullptr,&receipt):
  op=="bridge-admission"?store.append_bridge_fluid_admission(*h,{179,1,1},Env::drain,1,{1,4,4},nullptr,&receipt):
  op=="connected-intervention"?store.append_connected_intervention(*h,connected_intervention(),nullptr,&receipt):
  op=="causal-environment"?store.append_causal_environment(*h,{178,1,1},Env::heat,{15,12,4},nullptr,&receipt):
  op=="hub-lifetime-promote"?store.append_promote_hub_lifetimes(*h,{178,1,1},nullptr,&receipt):
  op=="hub-lifetime-edit"?store.append_hub_lifetime(*h,{178,1,1},true,{12,10,4},0,nullptr,&receipt):
  op=="connected-depart"?store.append_departure(*h,{{175,1},1,{175,1,1},{175,2,1},{8,8,4}},nullptr,&receipt):
  op=="connected-arrive"?store.append_settlement(*h,{175,1},TransferStage::arrived,nullptr,&receipt):
  op=="connected-cancel"?store.append_settlement(*h,{175,1},TransferStage::cancelled,nullptr,&receipt):
  op=="affected-hub"?store.append_affected_hub(*h,{175,2,1},true,{8,8,4},nullptr,&receipt):
  op=="ordered-topology"?store.append_promote_ordered_topology(*h,{173,1,1},nullptr,&receipt):
  op=="chronological"?store.append_chronological(*h,{145,1,1},nullptr,&receipt):
  op=="certificate"?store.append_geological_certificate(*h,{145,1,1},nullptr,&receipt):
  op=="continuous"?store.append_continuous(*h,{145,1,1},nullptr,&receipt):
  op=="consolidation-mass"?store.append_consolidation(*h,{159,2,1},nullptr,&receipt):
  op=="consolidation"?store.append_consolidation(*h,{145,1,1},nullptr,&receipt):
  op=="nutrition"?store.append_nutrition(*h,{150,1,1},nullptr,&receipt):
  op=="rescue"?store.append_rescue(*h,{152,1,1},nullptr,&receipt):
  (op=="hub-add"||op=="hub-remove")?store.append_geological_hub(*h,{160,2,1},op=="hub-add",{5,5,4},nullptr,&receipt):
  op=="mutation-production-remove"?store.append_combined_hub(*h,{176,1,1},false,{5,4,4},nullptr,&receipt):
  op=="mutation-topology"?store.append_promote_hub_mutation(*h,{173,1,1},nullptr,&receipt):
  op=="mutation-merge-remove"?store.append_combined_hub(*h,{174,1,1},false,{5,5,4},nullptr,&receipt):
  op=="phase-topology"?store.append_promote_hub_topology(*h,{171,1,1},nullptr,&receipt):
  op=="hub-production-remove"?store.append_geological_hub(*h,{170,1,1},false,{5,4,4},nullptr,&receipt):
  op=="hub-topology"?store.append_hub_topology(*h,{168,1,1},nullptr,&receipt):
  op=="ephemeral"?store.append_promote_access_geometry(*h,{165,1,1},nullptr,&receipt):
  op=="mixed-hubs"?store.append_geological_hub(*h,{166,1,1},false,{6,4,4},nullptr,&receipt):
  op=="promote-geometry"?store.append_promote_access_geometry(*h,{157,1,1},nullptr,&receipt):
  op=="access-geometry"?store.append_access_geometry(*h,{158,1,1},nullptr,&receipt):
  op=="access-path"?store.append_access_path(*h,{157,1,1},nullptr,&receipt):
  op=="access"?store.append_access(*h,{156,1,1},nullptr,&receipt):
  op=="environment-certified"?store.append_environment_certified(*h,{155,1,1},Env::heat,{5,7,4},nullptr,&receipt):
  store.append(*h,[](Archive& a){return a.change_environment(source(),Env::heat,{4,4,1});},nullptr,&receipt);
 return r==Result::committed?0:3;
}
static int inspect(const fs::path& p,const std::string& op,int status){
 Store::FileAuthority service(p/"authority");Store store(p/"data",p/"local",service);Store::FileAttempt receipt(p/op);
 auto r=receipt.load();CHECK(r&&r->candidate);auto verdict=store.resolve(*r);CHECK(verdict==static_cast<Resolution>(status));
 auto h=store.head();CHECK(h&&store.recover(*h));return 0;
}
static fs::path race_root;static std::string race_name;static int race_stage;
static void race_hook(Store::Stage phase){
 if(phase==Store::Stage::before_head){
  {std::ofstream ready(race_root/race_name/"ready");CHECK(ready);}
  for(int i=0;!fs::exists(race_root/"release")&&i<3000;++i)std::this_thread::sleep_for(std::chrono::milliseconds(10));
  CHECK(fs::exists(race_root/"release"));
 }
 if(int(phase)==race_stage)std::_Exit(71);
}
int main(int argc,char** argv){
 if(argc==1){magma();return 0;}CHECK(argc>=3);fs::path p=argv[2];std::string op=argv[1];
 if(op=="init"){setup(p);return 0;}
 if(op=="init-chronological"){CHECK(argc==4||argc==5);setup_chronological(p,argv[3],argc==5?argv[4]:"");return 0;}
 if(op=="race"){
  CHECK(argc==6);
  std::string mode=argv[3],name=argv[4];int stage=std::stoi(argv[5]);
  CHECK((mode=="chronological"||mode=="continuous"||mode=="connected-arrival"||mode=="connected-return"||mode=="causal-environment"||mode=="connected-intervention"||mode=="bridge-admission"||mode=="bridge-cancel"||mode=="bridge-fluid-tick"||mode=="geological-batch"||mode=="geological-hazard"||mode=="geological-integrated"||mode=="geological-integrated-new"||mode=="bridge-dry"||mode=="bridge-rewet"||mode=="geological-multi"||mode=="geological-custody"||mode=="geological-custody-hazard")&&(name=="first"||name=="second"));
  fs::create_directory(p/name);fs::create_directory(p/name/"local");
  Store::FileAuthority service(p/"authority");
  // Separate local locks, shared independent CAS authority. Both candidate
  // receipts must be durable before either producer can publish.
  race_root=p;race_name=name;race_stage=stage;
  Store store(p/"data",p/name/"local",service,race_hook);
  Store::FileAttempt receipt(p/name);auto h=store.head();CHECK(h&&(mode=="connected-arrival"||mode=="connected-return"||mode=="causal-environment"||mode=="connected-intervention"||mode=="bridge-admission"||mode=="bridge-cancel"||mode=="bridge-fluid-tick"||mode=="geological-batch"||mode=="geological-hazard"||mode=="geological-integrated"||mode=="geological-integrated-new"||mode=="bridge-dry"||mode=="bridge-rewet"||mode=="geological-multi"||mode=="geological-custody"||mode=="geological-custody-hazard"||h->revision==1));
  auto batch=[&](){auto recovered=store.recover(*h);CHECK(recovered);return geological_batch(*recovered);};
  if(mode=="geological-integrated-new"){auto a=store.recover(*h);CHECK(a);auto actions=fe055_fixture::actions(*a);CHECK(actions);auto r=store.append_connected_intervention(*h,*actions,nullptr,&receipt);return r==Result::committed?0:r==Result::conflict?3:4;}
  if(mode=="geological-integrated"){auto a=store.recover(*h);CHECK(a);auto actions=fe052_fixture::actions(*a);CHECK(actions);auto r=store.append_connected_intervention(*h,*actions,nullptr,&receipt);return r==Result::committed?0:r==Result::conflict?3:4;}
  if(mode=="bridge-dry"){auto a=store.recover(*h);auto guard=a?dry_guard(*a):std::nullopt;CHECK(guard);auto r=store.append_connected_intervention(*h,{*guard},nullptr,&receipt);return r==Result::committed?0:r==Result::conflict?3:4;}
  auto r=mode=="bridge-rewet"?store.append_causal_environment(*h,{179,1,1},Env::water,{1,4,4},nullptr,&receipt):mode=="geological-multi"?store.append_connected_intervention(*h,{multi_input_guard()},nullptr,&receipt):mode=="geological-custody"?store.append_connected_intervention(*h,{Archive::CustodyTick{{182,1,1},3,3,{{1114,0,13,0,0,-1,-1}}}},nullptr,&receipt):mode=="geological-custody-hazard"?store.append_causal_environment(*h,{182,1,1},Env::magma,{10,5,4},nullptr,&receipt):mode=="bridge-fluid-tick"?store.append_bridge_fluid(*h,{179,1,1},nullptr,&receipt):mode=="geological-batch"?store.append_connected_intervention(*h,batch(),nullptr,&receipt):mode=="geological-hazard"?store.append_causal_environment(*h,{180,1,1},Env::heat,{15,12,4},nullptr,&receipt):mode=="bridge-admission"?store.append_bridge_fluid_admission(*h,{179,1,1},Env::drain,1,{1,4,4},nullptr,&receipt):mode=="bridge-cancel"?store.append_settlement(*h,{179,1},TransferStage::cancelled,nullptr,&receipt):mode=="chronological"?store.append_chronological(*h,{145,1,1},nullptr,&receipt):mode=="continuous"?store.append_continuous(*h,{145,1,1},nullptr,&receipt):mode=="connected-intervention"?store.append_connected_intervention(*h,connected_intervention(),nullptr,&receipt):mode=="causal-environment"?store.append_causal_environment(*h,{178,1,1},Env::heat,{15,12,4},nullptr,&receipt):store.append_settlement(*h,{178,1},mode=="connected-arrival"?TransferStage::arrived:TransferStage::cancelled,nullptr,&receipt);
  return r==Result::committed?0:r==Result::conflict?3:4;
 }
 if(op=="inspect-fe050"){
  CHECK(argc==5);Store::FileAuthority service(p/"authority");Store store(p/"data",p/"local",service);auto h=store.head();CHECK(h);auto a=store.recover(*h);CHECK(a);
  std::string mode=argv[3],state=argv[4];
  const bool done=state=="committed";
  if(mode=="geological-integrated-new"){
   CHECK(a->hub_epoch({179,1,1},{1,2,4})==(done?2u:1u)&&a->reconcile()->transit_basalt_units==(done?0u:state=="competitor"?2u:5u));
   CHECK(bool(a->exchange().item(9))==done);
   auto food=a->nutrition_observation({179,3,1},1),access=a->access_observation({179,4,1},1),rescue=a->rescue_observation({179,8,1},1);
   CHECK(food&&access&&rescue&&(food->event.after_state==9)==!done&&access->event.after_state==int(!done)&&rescue->event.after_state==int(!done));
   auto n=fe052_fixture::native(*a,{179,5,1});DFItem items[16]{};CHECK(n&&df_copy_items(n.get(),items,16)>=4&&items[1].state==(done?1:0)&&items[2].state==(done?13:0));
   if(done){
    std::ifstream f(p/"expected.fpa",std::ios::binary);CHECK(f);Archive::Bytes expected(std::istreambuf_iterator<char>(f),{});auto seal=a->seal();CHECK(seal&&seal->checkpoint==expected&&a->records().size()==9&&!fe055_fixture::actions(*a));
   }else if(state=="competitor")CHECK(a->records().size()==1&&a->records()[0].op==38&&!fe055_fixture::actions(*a));
   else CHECK(fe055_fixture::actions(*a));
  }else if(mode=="bridge-dry"){
   WorldId w{179,1,1};CHECK(a->hub_epoch(w,{1,4,4})==(done?3u:2u)&&a->reconcile()->transit_basalt_units==5);
   auto n=fe052_fixture::native(*a,w);DFPhaseTile tile{};CHECK(n&&!df_get_phase_tile(n.get(),1,4,4,&tile));
   if(done){CHECK(!tile.water&&!tile.steam);auto& rows=a->records();CHECK(rows.size()==1&&rows[0].op==48);
    bool admitted=false;for(size_t i=0;i+1<rows[0].trace.size();++i){const auto& e=rows[0].trace[i];if(e.kind==20&&e.site==433&&e.recipe==8&&e.after_state==1){const auto& k=rows[0].trace[i+1];CHECK(k.kind==12&&k.site==433&&k.after_state==1&&k.after_worker>0&&k.after_destination==433);admitted=true;}}
    CHECK(admitted&&!dry_guard(*a));
   }else if(state=="competitor"){CHECK(tile.water&&a->records().size()==1&&a->records()[0].op==45);}
   else CHECK(dry_guard(*a));
  }else if(mode=="geological-custody"||mode=="geological-multi"){
   auto cp=a->exchange().adapter().native_checkpoint({182,1,1});CHECK(cp);NativeWorld n(df_load(cp->data(),cp->size()));CHECK(n);
   DFItem items[16]{};int count=df_copy_items(n.get(),items,16);CHECK(count>=4);
   auto coal=std::find_if(items,items+count,[](auto i){return i.id==3;});CHECK(coal!=items+count&&coal->state==(done?13:0));
   if(done){const auto& rows=a->records();CHECK(rows.size()==1&&rows[0].op==40&&std::any_of(rows[0].trace.begin(),rows[0].trace.end(),[](auto e){return e.kind==12&&e.uid==3&&e.site==1114&&e.before_state==0&&e.after_state==13;}));}
   if(mode=="geological-multi"){
    auto ore=std::find_if(items,items+count,[](auto i){return i.id==2;});CHECK(ore!=items+count&&ore->state==(done?1:0));
    if(done){std::vector<int> ids;for(auto e:a->records()[0].trace)if(e.kind==12)ids.push_back(e.uid);CHECK(ids==std::vector<int>({2,3,2}));}
   }
   if(state=="competitor")CHECK(a->records().size()==1&&a->records()[0].op==45);
  }else if(mode=="geological-integrated"){
   CHECK(a->hub_epoch({179,1,1},{1,2,4})==(done?2u:1u)&&a->reconcile()->transit_basalt_units==(done?0u:state=="competitor"?2u:5u));
   CHECK(bool(a->exchange().item(6))==done);
   auto food=a->nutrition_observation({179,3,1},1),access=a->access_observation({179,4,1},1),corridor=a->access_observation({179,8,1},1);
   CHECK(food&&access&&corridor&&(food->event.after_state==9)==!done&&access->event.after_state==int(!done)&&corridor->event.after_state==int(!done));
   if(done){const auto& rows=a->records();CHECK(rows.size()==9&&rows[0].op==40&&rows[1].op==48&&rows[2].op==40&&rows[3].op==40&&rows[4].op==45&&rows[5].op==45&&rows[6].op==45&&rows[7].op==37&&rows[8].op==38);
    CHECK(std::count_if(rows[0].trace.begin(),rows[0].trace.end(),[](auto e){return e.kind==11;})==2);}
  }else if(mode=="geological-batch"){
   CHECK(a->exchange().item(1)->retired==done&&a->exchange().item(2)->retired==done&&a->exchange().item(3)->retired==done&&!a->exchange().item(4)->retired);
   if(done){auto& rows=a->records();CHECK(rows.size()==2&&rows.back().op==45);auto& r=rows.front();CHECK(r.op==40&&r.variable.size()==2&&std::count_if(r.trace.begin(),r.trace.end(),[](auto e){return e.kind==10&&e.before_state==7;})==1);}
  }else{
   CHECK(mode=="bridge-fluid-tick"||mode=="bridge-hub-guard");CHECK(a->hub_epoch({179,1,1},{1,2,4})==(done?2u:1u));
   CHECK(a->reconcile()->transit_basalt_units==(state=="competitor"?2u:5u));
   if(done){auto& r=a->records().back();CHECK(r.op==48&&std::any_of(r.trace.begin(),r.trace.end(),[](auto e){return e.kind==20&&e.recipe==4&&e.after_state==0;}));}
  }
  return 0;
 }
 if(op=="inspect-bridge-race"){
  CHECK(argc==4);Store::FileAuthority service(p/"authority");Store store(p/"data",p/"local",service);auto h=store.head();CHECK(h);auto a=store.recover(*h);CHECK(a);
  bool admitted=std::string(argv[3])=="admitted";auto r=a->exchange().receipt(1);CHECK(r&&r->basalt_units==3&&r->stage==(admitted?TransferStage::transit:TransferStage::cancelled));
  CHECK(a->hub_epoch({179,1,1},{1,4,4})==(admitted?1u:0u)&&a->reconcile()->transit_basalt_units==(admitted?5u:2u)&&a->records().back().op==(admitted?47u:38u));
  return 0;
 }
 if(op=="inspect-intervention"){
  CHECK(argc==4);Store::FileAuthority service(p/"authority");Store store(p/"data",p/"local",service);auto h=store.head();CHECK(h);auto a=store.recover(*h);CHECK(a);
  bool committed=std::string(argv[3])=="committed",cancel=std::string(argv[3])=="cancel";auto r=a->exchange().receipt(1);CHECK(r&&r->stage==((committed||cancel)?TransferStage::cancelled:TransferStage::transit)&&a->hub_epoch({178,1,1},{12,10,4})==(committed?2u:0u)&&a->reconcile()->transit_basalt_units==((committed||cancel)?0u:3u));
  if(committed){const auto& rows=a->records();CHECK(rows.size()>=4&&rows[rows.size()-4].op==45&&rows[rows.size()-3].op==43&&rows[rows.size()-2].op==43&&rows.back().op==38);}
  return 0;
 }
 if(op=="inspect-causal-race"){
  CHECK(argc==4);Store::FileAuthority service(p/"authority");Store store(p/"data",p/"local",service);auto h=store.head();CHECK(h);auto a=store.recover(*h);CHECK(a);
  bool environment=std::string(argv[3])=="environment";auto r=a->exchange().receipt(1);CHECK(r&&r->basalt_units==3&&r->stage==(environment?TransferStage::transit:TransferStage::cancelled));
  CHECK(a->reconcile()&&a->reconcile()->transit_basalt_units==(environment?3u:0u));
  if(environment){CHECK(a->records().back().op==45&&store.append_settlement(*h,{178,1},TransferStage::cancelled)==Result::committed);auto end=store.head();CHECK(end);auto settled=store.recover(*end);CHECK(settled&&settled->reconcile()->transit_basalt_units==0);}
  return 0;
 }
 if(op=="inspect-connected"){
  CHECK(argc==4);Store::FileAuthority service(p/"authority");Store store(p/"data",p/"local",service);auto h=store.head();CHECK(h);auto a=store.recover(*h);CHECK(a);
  auto r=a->exchange().receipt(1);CHECK(r&&r->stage==(std::string(argv[3])=="arrival"?TransferStage::arrived:TransferStage::cancelled)&&r->basalt_units==3&&r->result_uid>0);
  CHECK(a->reconcile()&&a->reconcile()->transit_basalt_units==0);auto prior=a->tail();
  CHECK(!a->settle({178,1},r->stage==TransferStage::arrived?TransferStage::cancelled:TransferStage::arrived)&&a->tail()==prior);
  return 0;
 }
 if(op=="inspect"){CHECK(argc==5);return inspect(p,argv[3],std::stoi(argv[4]));}
 if(op=="corrupt"){Store::FileAttempt receipt(p/"attempt");CHECK(!receipt.load());return 0;}
 if(op=="conflict"){
  Store::FileAuthority service(p/"authority");Store store(p/"data",p/"local",service);Store::FileAttempt receipt(p/"attempt");auto h=store.head();CHECK(h);
  CHECK(store.append(*h,[](Archive& a){return a.step(source());},nullptr,&receipt)==Result::indeterminate&&store.head()==h);return 0;
 }
 CHECK(argc==4);return action(p,op,std::stoi(argv[3]));
}
