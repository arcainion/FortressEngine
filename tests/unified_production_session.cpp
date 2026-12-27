#define FE009_TEST_FAULT_INJECTION
#include "coordinator/unified_production_session.h"
#include <cstdlib>
#include <iostream>
#include <fstream>
#include <string>
using namespace fortress::coordinator;
using Session=UnifiedProductionSession;
using Bytes=Session::Bytes;
static unsigned checks=0;
#define CHECK(c) do{++checks;if(!(c)){std::cerr<<"FAIL "<<__LINE__<<": "<<#c<<"\n";std::exit(1);}}while(false)
static Bytes save(const DFWorld* w){uint32_t n=0;CHECK(!df_save_size(w,&n));Bytes b(n);CHECK(!df_save(w,b.data(),n));return b;}
static NativeWorld fixture(int workers=0){
 DFConfig c{12,12,3,workers,42};NativeWorld w(df_create(&c));CHECK(w);
 CHECK(!df_designate_stockpile(w.get(),1,1,1));CHECK(!df_enable_physical_nutrition(w.get()));CHECK(!df_enable_long_horizon(w.get()));return w;
}
static int add(DFWorld* w,int material,TilePosition at={3,3,1}){
 int uid=-1;CHECK(!df_import_profile_material(w,material,at.x,at.y,at.z,&uid)&&uid>0);return uid;
}
static Session migrate(PhysicalExchange& e){
 auto p=ProductionExchange::migrate(e.snapshot());CHECK(p);auto s=ProductionSession::migrate(p->snapshot());CHECK(s);
 auto u=Session::migrate(s->snapshot());CHECK(u);return std::move(*u);
}
static void epochs(){
 auto w=fixture(1);DFDwarf d{};CHECK(df_copy_dwarves(w.get(),&d,1)==1);
 CHECK(add(w.get(),1,{d.x,d.y,d.z})==1);CHECK(!df_designate_stonework(w.get(),3,3,1));CHECK(!df_queue_recipe(w.get(),1,3,3,1));
 PhysicalExchange e(7,42);auto a=e.import_new(save(w.get()));CHECK(a&&e.enroll(*a,1)==1);
 auto s=migrate(e);std::optional<Session::Token> token;auto raw=NativeWorld(df_load(s.exchange().adapter().native_checkpoint(*a)->data(),uint32_t(s.exchange().adapter().native_checkpoint(*a)->size())));CHECK(raw);
 for(int i=0;i<30&&!token;++i){CHECK(s.step(*a));CHECK(!df_step(raw.get(),1));CHECK(s.exchange().adapter().native_checkpoint(*a)==save(raw.get()));token=s.claim(1);}
 CHECK(token&&token->epoch==2&&token->state==6);
 CHECK(s.records().back().trace.size()==2&&s.records().back().trace[0].tick==s.records().back().trace[1].tick);
 CHECK(s.rotate()&&s.generation()==1&&s.claim(1)==token);
 auto old=s.snapshot();auto cold=Session::restore(old);CHECK(cold&&cold->claim(1)==token&&cold->snapshot()==old);
 auto stale=*token;--stale.epoch;CHECK(!cold->cancel_claim(stale)&&cold->snapshot()==old);
 Session::fail_publication(true);CHECK(!cold->cancel_claim(*token)&&cold->snapshot()==old);Session::fail_publication(false);
 CHECK(cold->cancel_claim(*token)&&!cold->claim(1)&&!cold->cancel_claim(*token));
 CHECK(cold->records().back().trace.size()==1&&cold->records().back().trace[0].kind==3);
 auto encoded=cold->snapshot();CHECK(Session::restore(encoded)->snapshot()==encoded);
 // Reseal altered receipt: replay must reject even with a valid CRC.
 auto tamper=encoded;auto last=std::size_t(20)+std::size_t(tamper[8]|(uint32_t(tamper[9])<<8)|(uint32_t(tamper[10])<<16)|(uint32_t(tamper[11])<<24));
 // first command receipt starts after fixed command row and length; mutate its count.
 tamper[last+56]^=1;auto crc=persistence_detail::crc32(tamper,tamper.size()-4);
 for(unsigned i=0;i<4;++i)tamper[tamper.size()-4+i]=uint8_t(crc>>(8*i));
 CHECK(!Session::restore(tamper));CHECK(!Session::restore(Bytes(encoded.begin(),encoded.end()-1)));
 std::cout<<"same_tick_epoch=2 boundary_continuity cancellation rollback and resealed forgery PASS\n";
}
static void production(){
 auto w=fixture(1);CHECK(add(w.get(),2)==1&&add(w.get(),5,{4,3,1})==2);
 CHECK(!df_designate_stonework(w.get(),5,5,1));CHECK(!df_queue_recipe(w.get(),3,5,5,1));
 PhysicalExchange e(7,42);auto a=e.import_new(save(w.get()));CHECK(a&&e.enroll(*a,1)==1);
 auto s=migrate(e);bool done=false;
 for(int i=0;i<200&&!done;++i){CHECK(s.step(*a));for(const auto& p:s.records().back().production){CHECK(p.first==1&&p.second==2&&p.output==1&&!p.fresh&&p.output_material==6);done=true;}}
 CHECK(done&&s.reconcile()->live_by_material[6]==1&&s.reconcile()->retired==1);
 auto b=s.snapshot();CHECK(Session::restore(b)->snapshot()==b);std::cout<<"native timed smelting counterpart adoption and authoritative receipt PASS\n";
}
static void grouped(int inputs){
 auto w=fixture(),target=fixture();
 for(int n=0;n<inputs;++n)CHECK(add(w.get(),1)==n+1);
 PhysicalExchange e(8,42);auto a=e.import_new(save(w.get())),b=e.import_new(save(target.get()));CHECK(a&&b);
 for(int n=1;n<=inputs;++n)CHECK(e.enroll(*a,n)==std::uint64_t(n));
 auto s=migrate(e);std::vector<ConversionUnit> units;
 for(int n=1;n<=64;++n)units.push_back({1,std::uint64_t(n),0,{4,4,1}});
 auto old=s.snapshot();auto wrong=units;wrong.back().first=1;CHECK(!s.convert(*a,wrong)&&s.snapshot()==old);
 Session::fail_publication(true);CHECK(!s.convert(*a,units)&&s.snapshot()==old);Session::fail_publication(false);
 CHECK(s.convert(*a,units)&&s.records().back().production.size()==64);
 CHECK(s.exchange().item_count()==std::size_t(inputs+64));
 auto balance=s.reconcile();CHECK(balance&&balance->retired==64&&balance->live==std::size_t(inputs)&&balance->live_by_material[3]==64);
 for(unsigned i=1;i<=8;++i){CHECK(s.depart({{8,i},std::uint64_t(inputs+i),*a,*b,{4,4,1}}));CHECK(s.settle({8,i},TransferStage::arrived));}
 CHECK(s.rotate());auto bytes=s.snapshot();auto cold=Session::restore(bytes);CHECK(cold&&cold->snapshot()==bytes&&cold->exchange().item_count()==std::size_t(inputs+64));
 if(inputs==4032){auto before=s.snapshot();CHECK(!s.convert(*a,{{1,65,0,{4,4,1}}})&&s.snapshot()==before);}
 std::cout<<"grouped native receipt inputs="<<inputs<<" canonical="<<inputs+64<<" transfers=8 PASS\n";
}
static void golden(const char* path){
 PhysicalExchange e(7,42);auto s=migrate(e);std::ifstream f(path);std::string hex;f>>hex;CHECK(f&&hex.size()%2==0);
 Bytes bytes;for(std::size_t i=0;i<hex.size();i+=2)bytes.push_back(static_cast<uint8_t>(std::stoul(hex.substr(i,2),nullptr,16)));
 CHECK(s.snapshot()==bytes&&Session::restore(bytes)->snapshot()==bytes);
}
static void boundary(){
 auto w=fixture();PhysicalExchange e(7,42);auto a=e.import_new(save(w.get()));CHECK(a);auto s=migrate(e);
 for(std::size_t i=0;i<Session::segment_capacity;++i)CHECK(s.step(*a));
 auto old=s.snapshot();CHECK(!s.step(*a)&&s.snapshot()==old);CHECK(s.rotate()&&s.step(*a)&&s.generation()==1);
 auto bytes=s.snapshot();auto cold=Session::restore(bytes);CHECK(cold&&cold->snapshot()==bytes);
 std::cout<<"4096-command segment rollover and replay PASS\n";
}
int main(int argc,char** argv){
 CHECK(argc>=2);golden(argv[1]);epochs();production();grouped(argc>2&&std::string(argv[2])=="--capacity"?4032:512);
 boundary();std::cout<<"FE-009 PASS checks="<<checks<<"\n";
}
