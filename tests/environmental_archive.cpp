#define main fe010_fixture_main
#include "archived_production_session.cpp"
#undef main
#include "coordinator/durable_archive.h"
#include <filesystem>
using Store=DurableArchive;
using Result=Store::Result;
namespace fs=std::filesystem;
static Store::Stage stop_at;
static void stop(Store::Stage s){if(s==stop_at)std::_Exit(71);}
static NativeWorld thermal(int version,int workers=0){
 DFConfig c{12,12,3,workers,42};NativeWorld w(df_create(&c));CHECK(w);
 CHECK(!df_enable_unrestricted_hydrology(w.get())&&!df_enable_populated_thermal(w.get()));
 if(version>=22)CHECK(!df_enable_thermal_hazards(w.get()));
 if(version>=23)CHECK(!df_enable_safe_thermal_routes(w.get()));
 CHECK(!df_designate_stockpile(w.get(),1,1,1)&&!df_enable_physical_nutrition(w.get())&&!df_enable_long_horizon(w.get()));
 CHECK(save(w.get())[4]==version);return w;
}
static DFThermalStats energy(const DFWorld* w){
 DFThermalStats s{};CHECK(!df_get_thermal_stats(w,&s)&&s.enabled);
 DFConfig c{};CHECK(!df_get_config(w,&c));
 CHECK(uint64_t(c.width)*c.height*c.levels*2344+s.energy_added==s.energy+s.energy_removed);return s;
}
static DFThermalStats energy(const Archive& a,WorldId world){
 auto b=a.exchange().adapter().native_checkpoint(world);CHECK(b);NativeWorld w(df_load(b->data(),uint32_t(b->size())));CHECK(w);return energy(w.get());
}
static void same_energy(DFThermalStats a,DFThermalStats b){
 CHECK(a.energy==b.energy&&a.energy_added==b.energy_added&&a.energy_removed==b.energy_removed&&a.magma_volume==b.magma_volume&&a.magma_added==b.magma_added&&a.magma_removed==b.magma_removed);
}
static void environment(){
 for(int v:{21,22,23}){
  auto w=thermal(v);auto prior=energy(w.get());int uid=add(w.get(),4);
  CHECK(!df_extract_profile_material(w.get(),uid,4));same_energy(prior,energy(w.get()));
  CHECK(add(w.get(),3)==2&&!df_add_heat(w.get(),3,3,1));
  auto hot=save(w.get());int out=-99;CHECK(df_extract_profile_material(w.get(),2,3)==-2&&df_import_profile_material(w.get(),4,3,3,1,&out)==-2&&out==-99&&save(w.get())==hot);
  CHECK(df_import_loose_material(w.get(),3,5,5,1,&out)==-2&&save(w.get())==hot);
 }
 auto w=thermal(21),target=thermal(23);CHECK(add(w.get(),3)==1&&add(w.get(),3,{4,3,1})==2);
 CHECK(!df_add_heat(target.get(),4,4,1)&&!df_add_heat(w.get(),7,7,1));
 auto ea=energy(w.get()),eb=energy(target.get());
 PhysicalExchange e(82,42);auto a=e.import_new(save(w.get())),b=e.import_new(save(target.get()));CHECK(a&&b&&e.enroll(*a,1)==1&&e.enroll(*a,2)==2);
 auto s=migrate(e);auto genesis=Archive::genesis(s.snapshot());CHECK(genesis);auto u=Archive::open(genesis->checkpoint,genesis->head);CHECK(u);
 CHECK(u->convert(*a,{{2,1,2,{5,5,1}}}));same_energy(ea,energy(*u,*a));
 CHECK(u->depart({{82,1},3,*a,*b,{4,4,1}}));
 auto transit=u->tail();CHECK(!u->settle({82,1},TransferStage::arrived)&&u->tail()==transit);
 same_energy(ea,energy(*u,*a));same_energy(eb,energy(*u,*b));
 CHECK(u->settle({82,1},TransferStage::cancelled));
 CHECK(u->depart({{82,2},3,*a,*b,{6,6,1}})&&u->settle({82,2},TransferStage::arrived));
 same_energy(ea,energy(*u,*a));same_energy(eb,energy(*u,*b));
 CHECK(u->reconcile()->live_by_material[4]==1&&same_world(u->exchange().item(3)->owner,*b));
 CHECK(u->step(*a)&&u->step(*b));same_energy(ea,energy(*u,*a));same_energy(eb,energy(*u,*b));
 auto sealed=u->seal();CHECK(sealed&&Archive::verify_link(genesis->checkpoint,genesis->head,*sealed));
 auto restored=Archive::open(sealed->checkpoint,sealed->head);CHECK(restored&&restored->exchange().snapshot()==u->exchange().snapshot());
 // Endogenous timed workshop production in a thermal envelope.
 auto timed=thermal(23,1);CHECK(add(timed.get(),3)==1&&add(timed.get(),3,{4,3,1})==2);
 CHECK(!df_designate_stonework(timed.get(),5,5,1)&&!df_queue_recipe(timed.get(),2,5,5,1));
 auto baseline=energy(timed.get());PhysicalExchange x(83,42);auto tw=x.import_new(save(timed.get()));CHECK(tw&&x.enroll(*tw,1)==1);
 auto t=migrate(x);auto tg=Archive::genesis(t.snapshot());CHECK(tg);auto tu=Archive::open(tg->checkpoint,tg->head);CHECK(tu);
 bool done=false;for(int i=0;i<100&&!done;++i){CHECK(tu->step(*tw));for(auto& p:tu->records().back().production){CHECK(p.recipe==2&&p.output_material==4&&p.output==p.first&&!p.fresh);done=true;}}
 CHECK(done&&tu->reconcile()->retired==1&&tu->reconcile()->live_by_material[4]==1);
 same_energy(baseline,energy(*tu,*tw));auto ts=tu->seal();CHECK(ts&&Archive::verify_link(tg->checkpoint,tg->head,*ts));
 std::cout<<"thermal timed kit production, reservation trace and energy reconciliation PASS\n";
 std::cout<<"thermal v21-v23 ambient custody, hot rejection, kit production, material and energy conservation, trace and archive replay PASS\n";
}
static WorldId world(){return {81,1,1};}
static void init(const fs::path& root){
 fs::create_directories(root/"data");fs::create_directories(root/"local");fs::create_directories(root/"witness");
 auto w=thermal(23);CHECK(add(w.get(),3)==1&&add(w.get(),3,{4,3,1})==2&&!df_add_heat(w.get(),7,7,1));PhysicalExchange e(81,42);auto a=e.import_new(save(w.get()));CHECK(a&&same_world(*a,world())&&e.enroll(*a,1)==1&&e.enroll(*a,2)==2);auto s=migrate(e);auto g=Archive::genesis(s.snapshot());CHECK(g);
 Store::FileAuthority witness(root/"witness");Store store(root/"data",root/"local",witness);
 CHECK(store.initialize(*g)==Result::committed);auto h=store.head();CHECK(h&&h->revision==1);
 CHECK(store.append(*h,[](Archive& u){return u.convert(world(),{{2,1,2,{5,5,1}}});})==Result::committed);
 CHECK(store.head()->revision==2&&!fs::exists(root/"local"/"head"));
}
static int operation(const fs::path& root,const std::string& op,std::uint64_t revision,int stage){
 if(op=="authority-race"){Store::FileAuthority race(root/"race");auto h=race.read();if(!h||h->revision!=revision)return 82;auto next=*h;++next.revision;return race.compare_exchange(h,next)?81:82;}
 Store::FileAuthority witness(root/"witness");stop_at=static_cast<Store::Stage>(stage);
 Store store(root/"data",root/"local",witness,stage>=0?stop:nullptr);
 auto h=store.head();if(!h||h->revision!=revision)return 82;
 if(op=="inspect"){auto r=store.recover(*h);if(!r)return 83;auto balance=r->reconcile();CHECK(balance&&balance->retired==2&&balance->live_by_material[4]==1);auto baseline=thermal(23);CHECK(!df_add_heat(baseline.get(),7,7,1));same_energy(energy(baseline.get()),energy(*r,world()));return 0;}
 if(op=="stale"){auto old=*h;--old.revision;CHECK(!store.recover(old)&&store.seal(old)==Result::conflict&&!witness.compare_exchange(h,old));return 0;}
 auto result=op=="seal"?store.seal(*h):store.append(*h,[](Archive& u){return u.step(world());});
 return result==Result::committed?81:result==Result::conflict?82:83;
}
#ifndef FE012_FIXTURE_ONLY
int main(int argc,char** argv){
 if(argc==1){environment();std::cout<<"FE-012 PASS checks="<<checks<<"\n";return 0;}
 CHECK(argc>=3);fs::path root=argv[2];std::string op=argv[1];
 if(op=="init"){init(root);return 0;}
 CHECK(argc==5);return operation(root,op,std::stoull(argv[3]),std::stoi(argv[4]));
}

#endif
