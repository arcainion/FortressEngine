#define main fe010_fixture_main
#include "archived_production_session.cpp"
#undef main
#include "coordinator/durable_archive.h"
#ifndef _WIN32
#include <sys/wait.h>
#endif
using Store=DurableArchive;
using Result=Store::Result;
namespace fs=std::filesystem;
static Store::Stage interrupt_at;
static void interrupt(Store::Stage stage){if(stage==interrupt_at)throw std::runtime_error("simulated interruption");}
#ifndef _WIN32
static void crash(Store::Stage stage){if(stage==interrupt_at)::_exit(71);}
#endif
static void publication(const fs::path& root){
 fs::create_directories(root/"data");fs::create_directories(root/"trusted");
 auto w=fixture();PhysicalExchange e(21,42);auto a=e.import_new(save(w.get())),b=e.import_new(save(w.get()));CHECK(a&&b);auto s=migrate(e);
 auto first=Archive::genesis(s.snapshot());CHECK(first);
 Store store(root/"data",root/"trusted");CHECK(store.initialize(*first)==Result::committed);
 auto head=store.head();CHECK(head&&head->revision==1&&store.recover(*head)->records().empty());
 CHECK(store.initialize(*first)==Result::conflict);
 auto step=[&](Archive& session){return session.step(*a);};
 auto reject=[&](Archive& session){return session.step(*a)&&session.step(*a);};
 CHECK(store.append(*head,reject)==Result::rejected&&store.head()==head);
 CHECK(store.append(*head,step)==Result::committed);
 auto next=store.head();CHECK(next&&next->revision==2&&next->checkpoint==head->checkpoint&&next->tail!=head->tail);
 CHECK(store.append(*head,step)==Result::conflict&&!store.recover(*head));
 // A divergent but valid replay history cannot overwrite a confirmed tail.
 CHECK(store.append(*next,[&](Archive& session){auto cold=Archive::open(first->checkpoint,first->head);if(!cold||!cold->step(*b)||!cold->step(*a))return false;session=std::move(*cold);return true;})==Result::rejected&&store.head()==next);
 // A valid command prefix is retained when the active tail is rebuilt.
 CHECK(store.append(*next,[&](Archive& session){auto cold=Archive::open(first->checkpoint,first->head);if(!cold||!cold->step(*a)||!cold->rotate())return false; session=std::move(*cold);return true;})==Result::committed);
 next=store.head();CHECK(next&&next->revision==3);
 auto confirmed=store.recover(*next);CHECK(confirmed&&confirmed->records().size()==2);
 for(auto stage:{Store::Stage::checkpoint,Store::Stage::proof,Store::Stage::tail,Store::Stage::before_head,Store::Stage::after_head}){
  interrupt_at=stage;
#ifndef _WIN32
  pid_t child=fork();CHECK(child>=0);if(child==0){Store fault(root/"data",root/"trusted",crash);fault.seal(*next);::_exit(72);}
  int status=0;CHECK(waitpid(child,&status,0)==child&&WIFEXITED(status)&&WEXITSTATUS(status)==71);
#else
  Store fault(root/"data",root/"trusted",interrupt);CHECK(fault.seal(*next)==Result::indeterminate);
#endif
  auto recovered=store.head();CHECK(recovered);
  if(stage==Store::Stage::after_head){CHECK(recovered->revision==next->revision+1&&recovered->checkpoint!=next->checkpoint);CHECK(store.recover(*recovered)->records().empty());}
  else {CHECK(recovered==next&&store.recover(*recovered)->tail()==confirmed->tail());}
 }
 auto sealed=store.head();CHECK(sealed&&store.seal(*next)==Result::conflict);
 auto cold=store.recover(*sealed);CHECK(cold&&cold->exchange().snapshot()==confirmed->exchange().snapshot());
 for(int i=0;i<3;++i){CHECK(store.append(*sealed,step)==Result::committed);auto h=store.head();CHECK(store.seal(*h)==Result::committed);sealed=store.head();}
 // Separate processes race the exact same expected revision; one wins.
#ifndef _WIN32
 pid_t children[2]{};
 for(auto& child:children){child=fork();CHECK(child>=0);if(child==0){Store contender(root/"data",root/"trusted");auto result=contender.append(*sealed,step);::_exit(result==Result::committed?81:result==Result::conflict?82:83);}}
 unsigned wins=0,conflicts=0;for(auto child:children){int status=0;CHECK(waitpid(child,&status,0)==child&&WIFEXITED(status));wins+=WEXITSTATUS(status)==81;conflicts+=WEXITSTATUS(status)==82;}
 CHECK(wins==1&&conflicts==1);sealed=store.head();
#endif
 for(auto stage:{Store::Stage::tail,Store::Stage::before_head,Store::Stage::after_head}){
  interrupt_at=stage;Store fault(root/"data",root/"trusted",interrupt);
  CHECK(fault.append(*sealed,step)==Result::indeterminate);auto h=store.head();CHECK(h);
  if(stage==Store::Stage::after_head){CHECK(h->revision==sealed->revision+1&&h->tail!=sealed->tail);sealed=h;}else CHECK(h==sealed);
 }
 // A corrupt/missing object cannot be used to recover or advance.
 auto tailpath=root/"data"/hex(sealed->tail);auto tail=store.recover(*sealed)->tail();
 write(tailpath.string(),Bytes{'b','a','d'});CHECK(!store.recover(*sealed)&&store.append(*sealed,step)==Result::indeterminate);
 write(tailpath.string(),tail);CHECK(store.recover(*sealed));
 std::cout<<"durable CAS, confirmed-tail rejection, five seal interruption points, four generations and tamper PASS\n";
}
static void variants(){
 for(int version:{14,15,16}){
  DFConfig c{12,12,3,0,42};NativeWorld w(df_create(&c));CHECK(w);
  CHECK(!(version==16?df_enable_unrestricted_hydrology(w.get()):df_enable_populated_hydrology(w.get())));
  if(version==15)CHECK(!df_set_hydraulic_boundary(w.get(),3,6,6,1));
  CHECK(!df_designate_stockpile(w.get(),1,1,1)&&!df_enable_physical_nutrition(w.get())&&!df_enable_long_horizon(w.get()));
  auto bytes=save(w.get());CHECK(bytes[4]==version);
  CHECK(add(w.get(),4)==1&& !df_extract_profile_material(w.get(),1,4));
  auto after=save(w.get());NativeWorld cold(df_load(after.data(),uint32_t(after.size())));CHECK(cold&&save(cold.get())==after);
 }
 std::cout<<"all three populated hydrology envelope versions PASS\n";
}
static void wet(){
 DFConfig cfg{12,12,3,0,42};NativeWorld w(df_create(&cfg)),target(df_create(&cfg));CHECK(w&&target);
 for(auto* raw:{w.get(),target.get()}){CHECK(!df_enable_populated_hydrology(raw)&&!df_designate_stockpile(raw,1,1,1)&&!df_enable_physical_nutrition(raw)&&!df_enable_long_horizon(raw));}
 CHECK(add(w.get(),3)==1&&add(w.get(),3,{4,3,1})==2);
 CHECK(!df_add_water(target.get(),4,4,1));auto flooded=save(target.get());
 int sentinel=-8;CHECK(df_import_profile_material(target.get(),4,4,4,1,&sentinel)==-2&&sentinel==-8&&save(target.get())==flooded);
 CHECK(df_import_loose_material(target.get(),3,5,5,1,&sentinel)==-2&&sentinel==-8);
 PhysicalExchange e(22,42);auto a=e.import_new(save(w.get())),b=e.import_new(flooded);CHECK(a&&b&&e.enroll(*a,1)==1&&e.enroll(*a,2)==2);
 auto s=migrate(e);auto first=Archive::genesis(s.snapshot());CHECK(first);auto u=Archive::open(first->checkpoint,first->head);CHECK(u);
 CHECK(u->step(*a));CHECK(u->convert(*a,{{2,1,2,{5,5,1}}}));CHECK(u->depart({{22,1},3,*a,*b,{4,4,1}}));
 auto transit=u->tail();CHECK(!u->settle({22,1},TransferStage::arrived)&&u->tail()==transit);
 CHECK(u->settle({22,1},TransferStage::cancelled));
 CHECK(u->depart({{22,2},3,*a,*b,{6,6,1}})&&u->settle({22,2},TransferStage::arrived));
 CHECK(u->reconcile()->live_by_material[4]==1&&same_world(u->exchange().item(3)->owner,*b));
 auto bytes=u->exchange().adapter().native_checkpoint(*b);CHECK(bytes);NativeWorld restored(df_load(bytes->data(),uint32_t(bytes->size())));CHECK(restored);
 DFTile tile{};CHECK(!df_get_tile(restored.get(),4,4,1,&tile)&&tile.water==1);
 CHECK(Archive::restore(first->checkpoint,first->head,u->tail()));auto seal=u->seal();CHECK(seal&&Archive::verify_link(first->checkpoint,first->head,*seal));
 NativeWorld thermal(df_create(&cfg));CHECK(thermal);CHECK(!df_enable_unrestricted_hydrology(thermal.get())&&!df_enable_populated_thermal(thermal.get())&&!df_designate_stockpile(thermal.get(),1,1,1)&&!df_enable_physical_nutrition(thermal.get())&&!df_enable_long_horizon(thermal.get()));
 CHECK(!df_add_heat(thermal.get(),5,5,1));auto hot=save(thermal.get());sentinel=-8;CHECK(df_import_profile_material(thermal.get(),4,5,5,1,&sentinel)==-2&&sentinel==-8&&save(thermal.get())==hot);
 std::cout<<"populated hydrology production, wet rejection and cancellation, dry delivery, water preservation PASS\n";
}
int main(int argc,char** argv){
 CHECK(argc==2||argc==3);fs::path root=argv[1];CHECK(!fs::exists(root));fs::create_directory(root);
 publication(root);variants();wet();if(argc==2)fs::remove_all(root);std::cout<<"FE-011 PASS checks="<<checks<<"\n";return 0;
}
