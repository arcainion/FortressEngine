#define FE007_TEST_FAULT_INJECTION
#include "coordinator/production_session.h"
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string>
using namespace fortress::coordinator;
using Bytes=std::vector<std::uint8_t>;
static std::size_t checks=0;
#define CHECK(c) do{++checks;if(!(c)){std::cerr<<"FAIL line "<<__LINE__<<": "<<#c<<"\n";std::exit(1);}}while(false)
constexpr Scope scope=7;
constexpr WorldId w1{scope,1,1},w2{scope,2,1};
static Bytes hex_file(const char* path){
    std::ifstream f(path);std::string s;f>>s;CHECK(f&&s.size()%2==0);
    Bytes b;for(std::size_t i=0;i<s.size();i+=2)b.push_back(static_cast<std::uint8_t>(std::stoul(s.substr(i,2),nullptr,16)));return b;
}
static Bytes save(const DFWorld* w){
    std::uint32_t n=0;CHECK(!df_save_size(w,&n));Bytes b(n);CHECK(!df_save(w,b.data(),n));return b;
}
static NativeWorld fixture(const std::vector<int>& materials,int dwarves=0,int recipe=0,unsigned seed=42){
    DFConfig c{12,12,3,dwarves,seed};NativeWorld w(df_create(&c));CHECK(w);
    CHECK(!df_designate_stockpile(w.get(),1,1,1));
    CHECK(!df_enable_physical_nutrition(w.get()));CHECK(!df_enable_long_horizon(w.get()));
    for(std::size_t k=0;k<materials.size();++k){
        int uid=-1;CHECK(!df_import_loose_material(w.get(),materials[k],3,3,1,&uid)&&uid==int(k+1));
    }
    if(recipe){CHECK(!df_designate_stonework(w.get(),5,5,1));CHECK(!df_queue_recipe(w.get(),recipe,5,5,1));}
    return w;
}
static ProductionSession session(NativeWorld a,bool second=true){
    PhysicalExchange e(scope,42);CHECK(e.import_new(save(a.get())));
    if(second){auto b=fixture({});CHECK(e.import_new(save(b.get())));}
    auto p=ProductionExchange::migrate(e.snapshot());CHECK(p);auto s=ProductionSession::migrate(p->snapshot());CHECK(s);return std::move(*s);
}
static void same_history(const ProductionSession& a,const ProductionSession& b){
    auto x=a.production(),y=b.production();CHECK(x.size()==y.size());
    for(std::size_t i=0;i<x.size();++i){
        const auto& p=x[i];const auto& q=y[i];
        CHECK(same_world(p.world,q.world)&&std::tie(p.tick,p.recipe,p.worker,p.site,p.first_uid,p.second_uid,p.first_material,p.second_material,p.output_material,p.first,p.second,p.output,p.output_uid,p.fresh)==
              std::tie(q.tick,q.recipe,q.worker,q.site,q.first_uid,q.second_uid,q.first_material,q.second_material,q.output_material,q.first,q.second,q.output,q.output_uid,q.fresh));
    }
    auto c=a.claims(),d=b.claims();CHECK(c.size()==d.size());
    for(std::size_t i=0;i<c.size();++i){
        const auto& p=c[i];const auto& q=d[i];
        CHECK(same_world(p.world,q.world)&&std::tie(p.tick,p.item,p.uid,p.before,p.after,p.old_worker,p.new_worker,p.old_destination,p.new_destination,p.cancelled)==
              std::tie(q.tick,q.item,q.uid,q.before,q.after,q.old_worker,q.new_worker,q.old_destination,q.new_destination,q.cancelled));
    }
}
static void fresh_batch(const Bytes& golden){
    auto s=session(fixture({1,2,5,6,6}));
    for(int i=1;i<=5;++i)CHECK(s.enroll(w1,i)==static_cast<std::uint64_t>(i));
    auto old=s.snapshot();
    auto prebatch=s.segment().snapshot();
    std::vector<ConversionUnit> batch={{1,1,0,{4,4,1}},{3,2,3,{4,4,1}},{4,4,5,{4,4,1}}};
    auto bad=batch;bad[2].delivery={3,3,0};
    CHECK(s.transform_batch(w1,bad)==CustodyResult::unavailable&&s.snapshot()==old);
    bad=batch;bad[2].first=1;
    CHECK(s.transform_batch(w1,bad)==CustodyResult::invalid&&s.snapshot()==old);
    bad=batch;bad[2].first=6;
    CHECK(s.transform_batch(w1,bad)==CustodyResult::invalid&&s.snapshot()==old);
    ProductionSession::fail_before_publication(true);
    CHECK(s.transform_batch(w1,batch)==CustodyResult::unavailable&&s.snapshot()==old);
    ProductionSession::fail_before_publication(false);
    CHECK(s.transform_batch(w1,batch)==CustodyResult::accepted);
    auto recon=s.segment().reconcile();CHECK(recon&&recon->live==3&&recon->retired==5);
    auto inv=s.segment().exchange().adapter().inventory(w1);CHECK(inv&&inv->items.size()==3);
    for(int i=1;i<=5;++i)CHECK(s.segment().exchange().item(static_cast<std::uint64_t>(i))->retired);
    auto events=s.production();CHECK(events.size()==3);
    for(std::size_t i=0;i<events.size();++i){
        const auto& e=events[i];CHECK(e.fresh&&e.output==i+6&&e.output_uid==int(i+6)&&e.worker==0);
        CHECK(inv->items[i].id==e.output_uid&&inv->items[i].type==e.output_material);
    }
    auto before=s.snapshot();auto cold=ProductionSession::restore(before);CHECK(cold&&cold->snapshot()==before);same_history(s,*cold);
    auto native_before=s.segment().exchange().snapshot();auto count=s.command_count();
    ProductionSession::fail_before_publication(true);CHECK(!s.compact()&&s.snapshot()==before);ProductionSession::fail_before_publication(false);
    CHECK(s.compact()&&s.generation()==1&&s.command_count()==count&&s.segment().command_count()==0);
    CHECK(s.segment().exchange().snapshot()==native_before);
    auto compact=s.snapshot();
    CHECK(Bytes(compact.begin()+ProductionSession::header_size,compact.begin()+ProductionSession::header_size+golden.size())==golden);
    cold=ProductionSession::restore(compact);CHECK(cold&&cold->snapshot()==compact);same_history(s,*cold);
    auto req=PhysicalRequest{{scope,1},7,w1,w2,{4,4,1}};
    CHECK(s.depart(req)==CustodyResult::accepted&&s.settle(req.request,TransferStage::arrived)==CustodyResult::accepted);
    CHECK(s.compact()&&s.generation()==2);
    CHECK(ProductionSession::restore(s.snapshot()));
    CHECK(s.segment().exchange().item(7)->owner.value==2);
    auto reject=[&](std::size_t at,std::uint64_t value,unsigned width){
        auto tampered=compact;detail::put(tampered,at,value,width);
        at=tampered.size()-4;detail::put(tampered,at,persistence_detail::crc32(tampered,tampered.size()-4),4);
        CHECK(!ProductionSession::restore(tampered));auto unchanged=s.snapshot();
        CHECK(!s.load_snapshot(tampered)&&s.snapshot()==unchanged);
    };
    reject(16,0,8); // archive without generation
    reject(24,0,8); // impossible command count
    reject(40,65537,4); // archive cap
    reject(56+12,4,4); // recipe mismatch
    reject(56+44,99,8); // unknown canonical input
    reject(56+60,1,8); // output aliases original input
    reject(56+72,2,1); // noncanonical fresh flag
    auto wrong=compact;auto child_at=ProductionSession::header_size+golden.size();
    CHECK(ProductionExchange::restore(prebatch));
    wrong.erase(wrong.begin()+static_cast<std::ptrdiff_t>(child_at),wrong.end()-4);
    wrong.insert(wrong.begin()+static_cast<std::ptrdiff_t>(child_at),prebatch.begin(),prebatch.end());
    std::size_t pos=52;detail::put(wrong,pos,prebatch.size(),4);
    pos=wrong.size()-4;detail::put(wrong,pos,persistence_detail::crc32(wrong,wrong.size()-4),4);
    CHECK(!ProductionSession::restore(wrong));
    std::cout<<"fresh_batch=3 outputs=3 retired=5 atomic_late_failure_and_bad_alloc=PASS archive_semantic_rejection=8\n";
}
static void epochs(){
    auto s=session(fixture({2,5},1,3));
    CHECK(s.enroll(w1,1)==1&&s.enroll(w1,2)==2);
    std::optional<ClaimToken> initial;for(int t=0;t<100&&!initial;++t){CHECK(s.step(w1,1));initial=s.claim_token(1);}
    CHECK(initial);auto current=initial;
    for(int t=0;t<100&&*current==*initial;++t){
        CHECK(s.step(w1,1));current=s.claim_token(1);CHECK(current);
    }
    CHECK(current&&current->epoch>initial->epoch);
    auto old=s.snapshot();CHECK(s.cancel_claim({scope,10},*initial,3,{5,5,1})==CustodyResult::unavailable&&s.snapshot()==old);
    CHECK(s.compact()&&s.claim_token(1)==current);
    auto cold=ProductionSession::restore(s.snapshot());CHECK(cold&&cold->claim_token(1)==current);
    CHECK(cold->cancel_claim({scope,10},*current,3,{5,5,1})==CustodyResult::accepted);
    CHECK(cold->compact()&&!cold->claim_token(1)&&!cold->claim_token(2));
    auto after=cold->snapshot();CHECK(ProductionSession::restore(after));
    std::size_t off=44;auto num_claims=detail::get(after,off,4);
    CHECK(num_claims>=2);
    auto inconsistent=[&](std::size_t at,std::uint64_t val,unsigned n){
        auto b=after;detail::put(b,at,val,n);at=b.size()-4;detail::put(b,at,persistence_detail::crc32(b,b.size()-4),4);
        CHECK(!ProductionSession::restore(b)&&!cold->load_snapshot(b)&&cold->snapshot()==after);
    };
    inconsistent(ProductionSession::header_size+20,0,4); // zero native claim UID
    inconsistent(ProductionSession::header_size+num_claims*ProductionSession::claim_size,0,8); // zero archived request

    CHECK(cold->cancel_claim({scope,10},*current,3,{5,5,1})==CustodyResult::duplicate&&cold->snapshot()==after);
    CHECK(cold->cancel_claim({scope,10},*current,1,{5,5,1})==CustodyResult::conflict&&cold->snapshot()==after);
    CHECK(cold->cancel_claim({scope,9},*current,3,{5,5,1})==CustodyResult::out_of_order&&cold->snapshot()==after);
    CHECK(cold->cancel_claim({scope,11},*current,3,{5,5,1})==CustodyResult::unavailable&&cold->snapshot()==after);
    auto rows=cold->segment().exchange().adapter().inventory(w1);
    CHECK(rows&&rows->items.size()==2);
    for(const auto& i:rows->items)CHECK(i.worker==0&&i.state==0);
    std::cout<<"reservation_epoch_stale_guard=PASS cancelled_inputs=2 compacted_request_duplicate_conflict_out_of_order=PASS\n";
}
static void native_overlap(){
    auto native=fixture({1,1},3,1,1);
    CHECK(!df_designate_stonework(native.get(),8,4,1));CHECK(!df_queue_recipe(native.get(),1,8,4,1));
    auto s=session(std::move(native),false);CHECK(s.enroll(w1,1)==1&&s.enroll(w1,2)==2);
    auto original=s.segment().exchange().adapter().native_checkpoint(w1);CHECK(original);
    NativeWorld raw(df_load(original->data(),static_cast<std::uint32_t>(original->size())));CHECK(raw);
    bool overlap=false,compacted=false;
    for(int t=0;t<300&&s.production().size()<2;++t){
        CHECK(s.step(w1,1)&&!df_step(raw.get(),1));
        CHECK(s.segment().exchange().adapter().native_checkpoint(w1)==save(raw.get()));
        auto x=s.claim_token(1),y=s.claim_token(2);
        if(x&&y&&x->worker!=y->worker){
            overlap=true;
            if(!compacted){CHECK(s.compact());CHECK(s.claim_token(1)==x&&s.claim_token(2)==y);compacted=true;}
        }
    }
    CHECK(overlap&&compacted&&s.production().size()==2);
    auto prod=s.production();CHECK(!prod[0].fresh&&!prod[1].fresh&&prod[0].output==prod[0].first&&prod[1].output==prod[1].first);
    CHECK(prod[0].worker!=prod[1].worker&&prod[0].tick==prod[1].tick);
    auto ticks=std::make_pair(prod[0].tick,prod[1].tick);
    CHECK(s.compact());auto cold=ProductionSession::restore(s.snapshot());CHECK(cold&&cold->snapshot()==s.snapshot());same_history(s,*cold);
    std::cout<<"overlapping_native_workshop_claims=2 completions="<<ticks.first<<","<<ticks.second<<" differential_native_bytes=PASS\n";
}
static void large_inventory(){
    constexpr int n=256;
    auto s=session(fixture(std::vector<int>(n,1)),false);
    for(int i=1;i<=n;++i)CHECK(s.enroll(w1,i)==static_cast<std::uint64_t>(i));
    CHECK(s.segment().exchange().item_count()==n&&s.compact());
    std::vector<ConversionUnit> units;
    for(int i=1;i<=64;++i)units.push_back({1,static_cast<std::uint64_t>(i),0,{4,4,1}});
    CHECK(s.transform_batch(w1,units)==CustodyResult::accepted);
    auto r=s.segment().reconcile();
    CHECK(r&&r->live==n&&r->retired==64&&r->live_by_material[1]==192&&r->live_by_material[3]==64);
    CHECK(s.compact()&&s.production().size()==64);
    auto restored=ProductionSession::restore(s.snapshot());CHECK(restored&&restored->snapshot()==s.snapshot());same_history(s,*restored);
    std::cout<<"enrolled_inventory=256 fresh_outputs=64 canonical_identities=320 PASS\n";
}
static void rollover(){
    auto s=session(fixture({1}),false);CHECK(s.enroll(w1,1)==1);
    for(unsigned n=1;n<ProductionExchange::capacity;++n)CHECK(s.step(w1,1));
    CHECK(s.command_count()==ProductionExchange::capacity);
    auto saturated=s.snapshot();CHECK(!s.step(w1,1)&&s.snapshot()==saturated);
    CHECK(s.compact()&&s.generation()==1&&s.tick_count()==4095);
    for(unsigned n=0;n<81;++n)CHECK(s.step(w1,100));
    CHECK(s.step(w1,92)&&s.tick_count()==12287);
    auto old=s.snapshot();CHECK(!s.step(w1,1)&&s.snapshot()==old);
    CHECK(s.compact()&&s.tick_count()==12287&&s.segment().command_count()==0);
    CHECK(s.step(w1,100)&&s.tick_count()==12387);
    auto cold=ProductionSession::restore(s.snapshot());CHECK(cold&&cold->snapshot()==s.snapshot());
    auto inv=cold->segment().exchange().adapter().inventory(w1);
    CHECK(inv&&inv->aggregate.tick==12387);
    std::cout<<"command_capacity=4096 native_tick_rollover=12387 generations=2 replay_tail_ticks=100 PASS\n";
}
static void corruption(const Bytes& golden){
    PhysicalExchange e(scope,42);auto p=ProductionExchange::migrate(e.snapshot());CHECK(p);
    auto s=ProductionSession::migrate(p->snapshot());CHECK(s&&s->snapshot()==golden);
    CHECK(ProductionSession::restore(golden)->snapshot()==golden);
    for(std::size_t i=0;i<golden.size();++i) {
        CHECK(!ProductionSession::restore(Bytes(golden.begin(),golden.begin()+static_cast<std::ptrdiff_t>(i))));
        auto b=golden;b[i]^=1;CHECK(!ProductionSession::restore(b));
    }
    std::cout<<"framing_truncations="<<golden.size()<<" bit_mutations="<<golden.size()<<" PASS\n";
}
int main(int argc,char** argv){
    CHECK(argc==3);corruption(hex_file(argv[1]));fresh_batch(hex_file(argv[2]));epochs();native_overlap();large_inventory();rollover();
    std::cout<<"FE-007 PASS checks="<<checks<<"\n";
}
