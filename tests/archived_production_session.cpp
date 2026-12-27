#define FE009_TEST_FAULT_INJECTION
#include "coordinator/archived_production_session.h"
#include <cstdlib>
#include <iostream>
#include <fstream>
#include <string>
using namespace fortress::coordinator;
using Archive=ArchivedProductionSession;
using Session=UnifiedProductionSession;
using Bytes=Archive::Bytes;
static unsigned checks=0;
#define CHECK(x) do{++checks;if(!(x)){std::cerr<<"FAIL "<<__LINE__<<": "<<#x<<"\n";std::exit(1);}}while(false)
static Bytes save(const DFWorld* w){uint32_t n=0;CHECK(!df_save_size(w,&n));Bytes b(n);CHECK(!df_save(w,b.data(),n));return b;}
static NativeWorld fixture(int workers=0){DFConfig c{12,12,3,workers,42};NativeWorld w(df_create(&c));CHECK(w);CHECK(!df_designate_stockpile(w.get(),1,1,1));CHECK(!df_enable_physical_nutrition(w.get()));CHECK(!df_enable_long_horizon(w.get()));return w;}
static int add(DFWorld* w,int material,TilePosition at={3,3,1}){int uid=-1;CHECK(!df_import_profile_material(w,material,at.x,at.y,at.z,&uid)&&uid>0);return uid;}
static Session migrate(PhysicalExchange& e){auto p=ProductionExchange::migrate(e.snapshot());CHECK(p);auto s=ProductionSession::migrate(p->snapshot());CHECK(s);auto u=Session::migrate(s->snapshot());CHECK(u);return std::move(*u);}
static std::string hex(const ArchiveDigest& d){static const char* chars="0123456789abcdef";std::string r;for(auto b:d){r+=chars[b>>4];r+=chars[b&15];}return r;}
static void write(const std::string& path,const Bytes& b){std::ofstream f(path,std::ios::binary);f.write(reinterpret_cast<const char*>(b.data()),static_cast<std::streamsize>(b.size()));CHECK(f);}
static void sha(){
 CHECK(hex(archive_sha256({}))=="e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855");
 CHECK(hex(archive_sha256(Bytes{'a','b','c'}))=="ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
 CHECK(hex(archive_sha256(Bytes(1000000,'a')))=="cdc76e5c9914fb9281a1c7e284d73e67f1809a48a497200e046d39ccc7112cd0");
}
static void epochs(const char* prefix){
 auto w=fixture(1);DFDwarf d{};CHECK(df_copy_dwarves(w.get(),&d,1)==1);CHECK(add(w.get(),1,{d.x,d.y,d.z})==1);
 CHECK(!df_designate_stonework(w.get(),3,3,1)&&!df_queue_recipe(w.get(),1,3,3,1));
 PhysicalExchange e(7,42);auto a=e.import_new(save(w.get()));CHECK(a&&e.enroll(*a,1)==1);auto s=migrate(e);
 for(int i=0;i<30&&!s.claim(1);++i){CHECK(s.step(*a));}auto token=s.claim(1);CHECK(token&&token->epoch==2);
 auto first=Archive::genesis(s.snapshot());CHECK(first&&Archive::verify_genesis(*first));auto u=Archive::open(first->checkpoint,first->head);CHECK(u&&u->claim(1)==token&&u->records().empty());
 auto wrong=first->head;wrong[0]^=1;CHECK(!Archive::open(first->checkpoint,wrong));
 auto tamper=first->checkpoint;tamper[tamper.size()-5]^=1;auto crc=persistence_detail::crc32(tamper,tamper.size()-4);for(unsigned i=0;i<4;++i)tamper[tamper.size()-4+i]=uint8_t(crc>>(8*i));
 CHECK(!Archive::open(tamper,first->head));
 CHECK(u->rotate()==false);CHECK(u->cancel_claim(*token)&&!u->claim(1));auto tail=u->tail();
 auto restored=Archive::restore(first->checkpoint,first->head,tail);CHECK(restored&&restored->tail()==tail&&!restored->cancel_claim(*token));
 auto second=u->seal();CHECK(second&&Archive::verify_link(first->checkpoint,first->head,*second));
 CHECK(!Archive::verify_link(first->checkpoint,wrong,*second));
 auto bad=*second;bad.proof[bad.proof.size()-5]^=1;CHECK(!Archive::verify_link(first->checkpoint,first->head,bad));
 auto next=Archive::open(second->checkpoint,second->head);CHECK(next&&next->records().empty()&&!next->cancel_claim(*token)&&next->exchange().snapshot()==u->exchange().snapshot());
 CHECK(!Archive::restore(second->checkpoint,second->head,tail));
 CHECK(u->tail()==tail); // seal does not publish or discard
 if(prefix){std::string p(prefix);write(p+"-genesis.fpa",first->checkpoint);write(p+"-genesis.fep",first->proof);write(p+"-next.fpa",second->checkpoint);write(p+"-next.fpt",second->proof);}
 std::cout<<"authenticated checkpoint, cross-seal epoch, stale guard and proof tamper PASS\n";
}
static void kit(){
 auto w=fixture(),target=fixture();CHECK(add(w.get(),3)==1&&add(w.get(),3)==2);
 int sentinel=-99;CHECK(df_import_loose_material(w.get(),4,3,3,1,&sentinel)==-1&&sentinel==-99);
 PhysicalExchange e(8,42);auto a=e.import_new(save(w.get())),b=e.import_new(save(target.get()));CHECK(a&&b&&e.enroll(*a,1)==1&&e.enroll(*a,2)==2);
 auto s=migrate(e);auto first=Archive::genesis(s.snapshot());CHECK(first);auto u=Archive::open(first->checkpoint,first->head);CHECK(u);
 auto before=u->tail();CHECK(!u->convert(*a,{{2,1,1,{3,3,1}}})&&u->tail()==before);
 CHECK(u->convert(*a,{{2,1,2,{4,4,1}}}));auto balance=u->reconcile();CHECK(balance&&balance->retired==2&&balance->live_by_material[4]==1);
 CHECK(u->records().back().production.size()==1&&u->records().back().production[0].recipe==2&&u->records().back().production[0].output_material==4);
 auto kit_state=u->exchange().snapshot();CHECK(kit_state[4]==2&&kit_state[5]==0);
 auto v1=kit_state;v1[4]=1;auto crc=persistence_detail::crc32(v1,v1.size()-4);for(unsigned i=0;i<4;++i)v1[v1.size()-4+i]=uint8_t(crc>>(8*i));CHECK(!PhysicalExchange::restore(v1));
 auto prior=u->tail();Session::fail_publication(true);CHECK(!u->depart({{8,1},3,*a,*b,{4,4,1}})&&u->tail()==prior);Session::fail_publication(false);
 CHECK(u->depart({{8,1},3,*a,*b,{4,4,1}}));
 auto transit=u->tail();Session::fail_publication(true);CHECK(!u->settle({8,1},TransferStage::arrived)&&u->tail()==transit);Session::fail_publication(false);
 CHECK(u->settle({8,1},TransferStage::arrived));
 CHECK(u->exchange().item(3)->material==Material::kit&&same_world(u->exchange().item(3)->owner,*b));
 auto second=u->seal();CHECK(second&&Archive::verify_link(first->checkpoint,first->head,*second));auto cold=Archive::open(second->checkpoint,second->head);CHECK(cold&&cold->reconcile()->live_by_material[4]==1);
 // Native timed recipe 2 adopts the second block, preserves first UID.
 auto timed=fixture(1);CHECK(add(timed.get(),3)==1&&add(timed.get(),3,{4,3,1})==2);
 CHECK(!df_designate_stonework(timed.get(),5,5,1)&&!df_queue_recipe(timed.get(),2,5,5,1));
 PhysicalExchange x(9,42);auto tw=x.import_new(save(timed.get()));CHECK(tw&&x.enroll(*tw,1)==1);auto t=migrate(x);
 bool done=false;for(int i=0;i<100&&!done;++i){CHECK(t.step(*tw));for(auto& p:t.records().back().production){CHECK(p.recipe==2&&p.output_material==4&&p.first+p.second==3&&p.first!=p.second&&p.output==p.first&&!p.fresh);done=true;}}
 CHECK(done&&t.reconcile()->retired==1&&t.reconcile()->live_by_material[4]==1);
 CHECK(Session::restore(t.snapshot()));
 std::cout<<"native explicit and timed kit conservation, inter-world custody and staged fault rollback PASS\n";
}
static void bounded(){
 auto w=fixture();PhysicalExchange e(7,42);auto a=e.import_new(save(w.get()));CHECK(a);auto s=migrate(e);auto start=Archive::genesis(s.snapshot());CHECK(start);
 auto u=Archive::open(start->checkpoint,start->head);CHECK(u);
 for(std::size_t i=0;i<Session::segment_capacity;++i)CHECK(u->step(*a));
 CHECK(!u->step(*a));auto seal=u->seal();CHECK(seal&&Archive::verify_link(start->checkpoint,start->head,*seal));
 auto next=Archive::open(seal->checkpoint,seal->head);CHECK(next&&next->records().empty()&&next->step(*a));
 CHECK(next->tail().size()<seal->proof.size()/4&&Archive::restore(seal->checkpoint,seal->head,next->tail()));
 std::cout<<"4096-command external compaction, continuation and bounded replay PASS\n";
}
static void transfers(unsigned count){
 auto w=fixture(),target=fixture();CHECK(add(w.get(),4)==1);
 PhysicalExchange e(11,42);auto a=e.import_new(save(w.get())),b=e.import_new(save(target.get()));CHECK(a&&b&&e.enroll(*a,1)==1);
 for(unsigned i=1;i<=count;++i){
  auto source=i%2?*a:*b,dest=i%2?*b:*a;
  CHECK(e.depart({{11,i},1,source,dest,{4,4,1}})==CustodyResult::accepted);
  CHECK(e.settle({11,i},TransferStage::arrived)==CustodyResult::accepted);
 }
 CHECK(e.receipt_count()==count&&e.item_count()==1);
 auto u=migrate(e);auto first=Archive::genesis(u.snapshot());CHECK(first);auto archive=Archive::open(first->checkpoint,first->head);CHECK(archive);
 CHECK(archive->exchange().receipt_count()==count&&archive->reconcile()->live_by_material[4]==1);
 if(count==4096){auto before=archive->tail();CHECK(!archive->depart({{11,count+1},1,*a,*b,{4,4,1}})&&archive->tail()==before);}
 std::cout<<"sustained kit transfer receipts="<<count<<" archived lineage PASS\n";
}
static void hazards(){
 DFConfig c{12,12,3,0,42};NativeWorld wet(df_create(&c));CHECK(wet);
 CHECK(!df_enable_populated_hydrology(wet.get())&&!df_designate_stockpile(wet.get(),1,1,1)&&!df_enable_physical_nutrition(wet.get())&&!df_enable_long_horizon(wet.get()));
 CHECK(!df_add_water(wet.get(),3,3,1));auto before=save(wet.get());int uid=-7;CHECK(df_import_profile_material(wet.get(),4,3,3,1,&uid)==-2&&uid==-7&&save(wet.get())==before);
 auto dry=fixture();CHECK(add(dry.get(),3)==1&&add(dry.get(),3)==2);before=save(dry.get());
 DFMaterialConversion bad{2,1,2,3,3,0};int out=-9;CHECK(df_convert_material_batch(dry.get(),&bad,1,&out,1)==-2&&out==-9&&save(dry.get())==before);
 CHECK(!df_journal_begin(dry.get()));bad.z=1;CHECK(df_convert_material_batch(dry.get(),&bad,1,&out,1)==-2&&out==-9&&save(dry.get())==before);
 std::cout<<"wet destination, solid destination, active journal failure closed PASS\n";
}
int main(int argc,char** argv){sha();epochs(argc>1?argv[1]:nullptr);kit();hazards();bounded();transfers(argc>2&&std::string(argv[2])=="--capacity"?4096:128);std::cout<<"FE-010 PASS checks="<<checks<<"\n";return 0;}
