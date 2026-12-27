#define FE008_TEST_FAULT_INJECTION
#include "coordinator/native_production_trace.h"
#include "coordinator/production_session.h"
#include <cstdlib>
#include <fstream>
#include <iostream>
using namespace fortress::coordinator;
using Trace=NativeProductionTrace;
using Bytes=Trace::Bytes;
static unsigned checks=0;
#define CHECK(c) do{++checks;if(!(c)){std::cerr<<"FAIL "<<__LINE__<<": "<<#c<<"\n";std::exit(1);}}while(false)
static Bytes save(const DFWorld* w){uint32_t n=0;CHECK(!df_save_size(w,&n));Bytes b(n);CHECK(!df_save(w,b.data(),n));return b;}
static NativeWorld fixture(int workers=0,bool profile=false){
    DFConfig c{profile?16:12,profile?16:12,profile?8:3,workers,42};
    NativeWorld w(profile?df_create_profile(&c,1):df_create(&c));CHECK(w);
    CHECK(!df_designate_stockpile(w.get(),profile?6:1,profile?8:1,profile?4:1));CHECK(!df_enable_physical_nutrition(w.get()));CHECK(!df_enable_long_horizon(w.get()));return w;
}
static TilePosition dry(const DFWorld* w){
    DFConfig c{};CHECK(!df_get_config(w,&c));
    for(int z=0;z<c.levels;++z)for(int y=1;y<c.height-1;++y)for(int x=1;x<c.width-1;++x){
        DFTile t{};CHECK(!df_get_tile(w,x,y,z,&t));if(!t.material&&!t.water)return {x,y,z};
    }
    CHECK(false);return {};
}
static int add(DFWorld* w,int material,TilePosition at){
    int uid=-1;CHECK(!df_import_profile_material(w,material,at.x,at.y,at.z,&uid));CHECK(uid>0);return uid;
}
static void batch(bool profile){
    auto w=fixture(0,profile);auto at=profile?dry(w.get()):TilePosition{3,3,1};
    int a=add(w.get(),1,at),b=add(w.get(),2,at),c=add(w.get(),5,at),d=add(w.get(),6,at),e=add(w.get(),6,at);
    auto old=save(w.get());int out[3]={-7,-7,-7};
    if(profile){int uid=-7;CHECK(df_import_loose_material(w.get(),1,at.x,at.y,at.z,&uid)==-2&&uid==-7);CHECK(df_extract_loose_material(w.get(),a,1)==-2);}
    DFMaterialConversion units[]={{1,a,0,at.x,at.y,at.z},{3,b,c,at.x,at.y,at.z},{4,d,e,at.x,at.y,at.z}};
    auto unchanged=[&](){CHECK(save(w.get())==old&&out[0]==-7&&out[1]==-7&&out[2]==-7);};
    CHECK(df_convert_material_batch(w.get(),units,3,out,2)==-1);unchanged();
    units[2].second_uid=d;CHECK(df_convert_material_batch(w.get(),units,3,out,3)==-1);unchanged();
    units[2].second_uid=9999;CHECK(df_convert_material_batch(w.get(),units,3,out,3)==-2);unchanged();
    units[2].second_uid=e;units[2].x=-1;CHECK(df_convert_material_batch(w.get(),units,3,out,3)==-1);unchanged();
    units[2].x=at.x;
    CHECK(!df_convert_material_batch(w.get(),units,3,out,3));CHECK(out[0]>e&&out[1]==out[0]+1&&out[2]==out[1]+1);
    DFItem rows[3]{};CHECK(df_copy_items(w.get(),rows,3)==3);
    auto contains=[&](int id,int material){for(auto r:rows)if(r.id==id&&r.type==material&&r.state==0)return true;return false;};
    CHECK(contains(out[0],3)&&contains(out[1],6)&&contains(out[2],7));
    auto image=save(w.get());NativeWorld cold(df_load(image.data(),uint32_t(image.size())));CHECK(cold&&save(cold.get())==image);
    CHECK(!df_extract_profile_material(w.get(),out[2],7));CHECK(df_copy_items(w.get(),nullptr,0)==2);
    if(profile){
        uint32_t p=0;CHECK(!df_get_generation_profile(w.get(),&p)&&p==1);
        PhysicalExchange ex(7,42);auto target=fixture();
        auto world1=ex.import_new(save(w.get())),world2=ex.import_new(save(target.get()));CHECK(world1&&world2);
        CHECK(ex.enroll(*world1,out[0])==1);
        CHECK(ex.depart({{7,1},1,*world1,*world2,{3,3,1}})==CustodyResult::accepted);
        CHECK(ex.settle({7,1},TransferStage::arrived)==CustodyResult::accepted);
        auto snap=ex.snapshot();auto loaded=PhysicalExchange::restore(snap);CHECK(loaded&&loaded->snapshot()==snap);
        auto fresh=fixture(0,true);auto loc=dry(fresh.get());int stone=add(fresh.get(),1,loc);
        PhysicalExchange ex2(8,42);auto pw=ex2.import_new(save(fresh.get()));CHECK(pw&&ex2.enroll(*pw,stone)==1);
        auto production=ProductionExchange::migrate(ex2.snapshot());CHECK(production);
        auto session=ProductionSession::migrate(production->snapshot());CHECK(session);
        CHECK(session->transform_batch(*pw,{{1,1,0,loc}})==CustodyResult::accepted);
        CHECK(session->production().size()==1&&session->production()[0].fresh&&session->production()[0].output_uid>stone);
        auto balance=session->segment().reconcile();CHECK(balance&&balance->retired==1&&balance->live_by_material[3]==1);
        auto encoded=session->snapshot();auto s2=ProductionSession::restore(encoded);CHECK(s2&&s2->snapshot()==encoded);
    }
    std::cout<<"atomic_mixed_batch profile="<<profile<<" PASS\n";
}
static void max_batch(){
    auto w=fixture();std::vector<DFMaterialConversion> units;
    for(int i=0;i<64;++i){auto a=add(w.get(),6,{3,3,1}),b=add(w.get(),6,{3,3,1});units.push_back({4,a,b,4,4,1});}
    auto old=save(w.get());std::vector<int> outputs(65,-17);
    CHECK(df_convert_material_batch(w.get(),units.data(),65,outputs.data(),65)==-1&&save(w.get())==old);
    CHECK(!df_convert_material_batch(w.get(),units.data(),64,outputs.data(),64)&&outputs[64]==-17);
    CHECK(df_copy_items(w.get(),nullptr,0)==64&&outputs[0]==129&&outputs[63]==192);
    DFEconomyStats e{};CHECK(!df_get_economy_stats(w.get(),&e)&&e.last_id==192&&e.live==64);
    std::cout<<"64-unit native batch capacity PASS\n";
}
static NativeWorld job(){
    auto w=fixture(1);CHECK(!df_designate_stockpile(w.get(),1,1,1));
    CHECK(add(w.get(),2,{3,3,1})==1&&add(w.get(),5,{4,3,1})==2);
    CHECK(!df_designate_stonework(w.get(),5,5,1));CHECK(!df_queue_recipe(w.get(),3,5,5,1));return w;
}
static void trace(const char* prefix){
    auto w=job();auto t=Trace::start(save(w.get()));CHECK(t);
    bool completion=false,phase=false,claim=false;
    auto shadow=NativeWorld(df_load(t->current().data(),uint32_t(t->current().size())));CHECK(shadow);
    for(int i=0;i<500&&!completion;++i){
        auto before=t->current();CHECK(t->step());CHECK(!df_step(shadow.get(),1));CHECK(t->current()==save(shadow.get()));
        const auto& events=t->commands().back().events;
        for(std::size_t j=0;j<events.size();++j){
            const auto& r=events[j];CHECK(r.sequence==j&&r.recipe==3&&r.uid>0&&r.site>=0);
            claim|=r.kind==1;phase|=r.kind==2;
            if(r.kind==4){CHECK(r.uid==1&&r.secondary_uid==2&&r.after_type==6);completion=true;}
        }
        if(!events.empty()){
            NativeWorld candidate(df_load(before.data(),uint32_t(before.size())));CHECK(candidate);
            int n=-9;CHECK(df_step_production_trace(candidate.get(),nullptr,0,&n)==-2&&n==-9&&save(candidate.get())==before);
        }
    }
    CHECK(completion&&phase&&claim&&t->epoch(1)>=4&&t->epoch(2)>=3);
    auto bytes=t->snapshot();auto restored=Trace::restore(bytes);CHECK(restored&&restored->snapshot()==bytes&&restored->epoch(1)==t->epoch(1));
    for(std::size_t n:{std::size_t(0),std::size_t(23),bytes.size()-1})CHECK(!Trace::restore(Bytes(bytes.begin(),bytes.begin()+static_cast<std::ptrdiff_t>(n))));
    auto corrupt=bytes;std::size_t p=24+t->baseline().size();
    for(const auto& c:t->commands()){
        p+=24;if(!c.events.empty()){corrupt[p+8]^=1;break;}
    }
    auto crc=persistence_detail::crc32(corrupt,corrupt.size()-4);for(unsigned i=0;i<4;++i)corrupt[corrupt.size()-4+i]=uint8_t(crc>>(8*i));
    CHECK(!Trace::restore(corrupt));
    auto next=Trace::start(t->current());CHECK(next&&next->step());
    if(prefix){std::ofstream a(std::string(prefix)+"-1.fet",std::ios::binary),b(std::string(prefix)+"-2.fet",std::ios::binary);auto bb=next->snapshot();
        a.write(reinterpret_cast<const char*>(bytes.data()),static_cast<std::streamsize>(bytes.size()));b.write(reinterpret_cast<const char*>(bb.data()),static_cast<std::streamsize>(bb.size()));CHECK(a&&b);}
    std::cout<<"authoritative smelt trace commands="<<t->commands().size()<<" epochs="<<t->epoch(1)<<","<<t->epoch(2)<<" PASS\n";
}
static void cancel(){
    auto w=job();auto t=Trace::start(save(w.get()));CHECK(t);
    for(int n=0;n<30&&!t->epoch(2);++n)CHECK(t->step());
    CHECK(t->epoch(2));auto before=t->snapshot();CHECK(!t->cancel(4,5,5,1)&&t->snapshot()==before);
    auto token=t->claim(2);CHECK(token);auto stale=*token;--stale.epoch;
    CHECK(!t->cancel_claim(stale)&&t->snapshot()==before);
    auto cold=Trace::restore(before);CHECK(cold&&cold->claim(2)==token);
    CHECK(t->cancel_claim(*token));CHECK(t->commands().back().events.size()==2);CHECK(!t->claim(2));CHECK(!t->cancel_claim(*token));
    for(const auto& r:t->commands().back().events)CHECK(r.kind==3&&r.after_state==0&&r.after_worker==0&&r.after_destination==-1);
    CHECK(Trace::restore(t->snapshot())->snapshot()==t->snapshot());
    std::cout<<"authoritative cancel releases PASS\n";
}
static void sub_tick(){
    auto w=fixture(1);DFDwarf dwarf{};CHECK(df_copy_dwarves(w.get(),&dwarf,1)==1);
    CHECK(add(w.get(),1,{dwarf.x,dwarf.y,dwarf.z})==1);
    CHECK(!df_designate_stonework(w.get(),3,3,1));CHECK(!df_queue_recipe(w.get(),1,3,3,1));
    auto t=Trace::start(save(w.get()));CHECK(t);bool found=false;
    for(int i=0;i<30&&!found;++i){
        auto old=t->snapshot();
        Trace::fail_publication(true);CHECK(!t->step()&&t->snapshot()==old);Trace::fail_publication(false);
        CHECK(t->step());
        const auto& rows=t->commands().back().events;
        for(std::size_t j=1;j<rows.size();++j)if(rows[j-1].uid==rows[j].uid&&rows[j-1].kind==1&&rows[j].kind==2){
            CHECK(rows[j-1].tick==rows[j].tick&&rows[j-1].after_state==5&&rows[j].before_state==5&&rows[j].after_state==6);
            CHECK(t->epoch(1)==2);found=true;
        }
    }
    CHECK(found);CHECK(Trace::restore(t->snapshot())->epoch(1)==2);
    std::cout<<"same-UID same-tick transition and injected publication rollback PASS\n";
}
static void capacity(){
    auto w=fixture();auto t=Trace::start(save(w.get()));CHECK(t);
    for(std::size_t i=0;i<Trace::max_commands;++i)CHECK(t->step());
    auto b=t->snapshot();CHECK(!t->step()&&t->snapshot()==b);
    auto cold=Trace::restore(b);CHECK(cold&&cold->snapshot()==b);
    std::cout<<"4096 command boundary replay PASS\n";
}
int main(int argc,char** argv){CHECK(argc<=2);batch(false);batch(true);max_batch();trace(argc==2?argv[1]:nullptr);cancel();sub_tick();capacity();std::cout<<"FE-008 PASS checks="<<checks<<"\n";}
