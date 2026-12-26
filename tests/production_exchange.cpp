#include "coordinator/production_exchange.h"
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
static NativeWorld fixture(int kind,int workers=1){
    DFConfig c{12,12,3,workers,42};NativeWorld w(df_create(&c));CHECK(w);
    CHECK(!df_designate_stockpile(w.get(),1,1,1));
    CHECK(!df_enable_physical_nutrition(w.get()));CHECK(!df_enable_long_horizon(w.get()));
    DFRecipe r{};if(kind)CHECK(!df_get_recipe(kind,&r));
    int uid=-1;CHECK(!df_import_loose_material(w.get(),kind?r.first:1,3,3,1,&uid)&&uid==1);
    if(r.second)CHECK(!df_import_loose_material(w.get(),r.second,4,3,1,&uid)&&uid==2);
    if(kind){CHECK(!df_designate_stonework(w.get(),5,5,1));CHECK(!df_queue_recipe(w.get(),kind,5,5,1));}
    return w;
}
static ProductionExchange make(int recipe,int workers=1){
    PhysicalExchange e(scope,42);auto a=fixture(recipe,workers),b=fixture(0,0);
    CHECK(e.import_new(save(a.get()))&&e.import_new(save(b.get())));
    auto p=ProductionExchange::migrate(e.snapshot());CHECK(p);return std::move(*p);
}
static PhysicalRequest req(std::uint64_t id,std::uint64_t item=1){return {{scope,id},item,w1,w2,{4,4,1}};}
static void equal_history(const ProductionExchange& a,const ProductionExchange& b){
    CHECK(a.production().size()==b.production().size()&&a.claims().size()==b.claims().size());
    for(std::size_t i=0;i<a.production().size();++i){
        const auto& x=a.production()[i];const auto& y=b.production()[i];
        CHECK(same_world(x.world,y.world)&&std::tie(x.tick,x.recipe,x.worker,x.site,x.first_uid,x.second_uid,x.first_material,x.second_material,x.output_material,x.first,x.second,x.output,x.output_uid,x.fresh)==
            std::tie(y.tick,y.recipe,y.worker,y.site,y.first_uid,y.second_uid,y.first_material,y.second_material,y.output_material,y.first,y.second,y.output,y.output_uid,y.fresh));
    }
    for(std::size_t i=0;i<a.claims().size();++i){
        const auto& x=a.claims()[i];const auto& y=b.claims()[i];
        CHECK(same_world(x.world,y.world)&&std::tie(x.tick,x.item,x.uid,x.before,x.after,x.old_worker,x.new_worker,x.old_destination,x.new_destination,x.cancelled)==
            std::tie(y.tick,y.item,y.uid,y.before,y.after,y.old_worker,y.new_worker,y.old_destination,y.new_destination,y.cancelled));
    }
}
static void recipe(int kind,bool enroll_secondary){
    auto p=make(kind);auto enrolled=p.enroll(w1,enroll_secondary?2:1);CHECK(enrolled==1);
    auto original=p.exchange().adapter().native_checkpoint(w1);CHECK(original);
    NativeWorld native(df_load(original->data(),static_cast<std::uint32_t>(original->size())));CHECK(native);
    bool saw_reserved=false;
    for(int t=0;t<500&&p.production().empty();++t){
        CHECK(p.step(w1,1));CHECK(!df_step(native.get(),1));
        auto inv=p.exchange().adapter().inventory(w1);CHECK(inv);
        CHECK(p.exchange().adapter().native_checkpoint(w1)==save(native.get()));
        for(const auto& i:inv->items)if(i.id==(enroll_secondary?2:1)&&(i.state==5||i.state==6||i.state==7)){
            if(!saw_reserved){
                auto old=p.snapshot();CHECK(p.depart(req(1))==CustodyResult::unavailable&&p.snapshot()==old);
                auto cold=ProductionExchange::restore(old);CHECK(cold&&cold->snapshot()==old);equal_history(p,*cold);p=std::move(*cold);saw_reserved=true;
            }
        }
    }
    CHECK(saw_reserved&&p.production().size()==1);
    const auto event=p.production()[0];DFRecipe r{};CHECK(!df_get_recipe(kind,&r));
    CHECK(event.recipe==kind&&event.worker>0&&(event.first_uid==1||(kind==4&&event.first_uid==2)));
    CHECK(event.first==(event.first_uid==(enroll_secondary?2:1)?1u:2u));
    CHECK(event.first_material==r.first&&event.second_material==r.second&&event.output_material==r.output);
    CHECK(!event.fresh&&event.output==event.first&&event.output_uid==event.first_uid);
    auto output=p.exchange().item(event.first);CHECK(output&&!output->retired&&output->material==static_cast<Material>(r.output));
    if(r.second){
        CHECK(event.second_uid==3-event.first_uid&&event.second&&event.second!=event.first);
        CHECK(p.exchange().item(event.second)->retired&&p.exchange().item_count()==2);
    }else CHECK(!event.second&&!event.second_uid&&p.exchange().item_count()==1);
    auto balance=p.reconcile();CHECK(balance&&balance->live==1&&balance->retired==(r.second?1u:0u)&&balance->live_by_material[r.output]==1);
    auto identity=event.first;auto old=p.snapshot();auto cold=ProductionExchange::restore(old);CHECK(cold&&cold->snapshot()==old);equal_history(p,*cold);
    CHECK(p.depart(req(1,identity))==CustodyResult::accepted);
    CHECK(cold->depart(req(1,identity))==CustodyResult::accepted);
    balance=p.reconcile();CHECK(balance&&balance->live==0&&balance->transit==1&&balance->transit_by_material[r.output]==1);
    CHECK(p.settle({scope,1},TransferStage::arrived)==CustodyResult::accepted);
    CHECK(cold->settle({scope,1},TransferStage::arrived)==CustodyResult::accepted);
    CHECK(p.snapshot()==cold->snapshot());
    CHECK(p.exchange().item(identity)->material==static_cast<Material>(r.output)&&same_world(p.exchange().item(identity)->owner,w2));
    old=p.snapshot();CHECK(p.depart(req(1,identity))==CustodyResult::duplicate&&p.snapshot()==old);
    auto final=ProductionExchange::restore(old);CHECK(final&&final->snapshot()==old);equal_history(p,*final);
    std::cout<<"recipe="<<kind<<" secondary_only="<<enroll_secondary<<" claims="<<p.claims().size()<<" production_tick="<<event.tick<<" PASS\n";
}
static void corruption(const Bytes& empty,const Bytes& golden){
    PhysicalExchange ex(scope,42);auto zero=ProductionExchange::migrate(ex.snapshot());CHECK(zero&&zero->snapshot()==empty);
    CHECK(ProductionExchange::restore(empty)->snapshot()==empty);
    auto p=make(0,0);CHECK(p.enroll(w1,1)==1&&p.step(w1,1));
    CHECK(p.depart(req(1))==CustodyResult::accepted&&p.settle({scope,1},TransferStage::arrived)==CustodyResult::accepted);
    auto old=p.snapshot();std::size_t pos=16;auto base=detail::get(old,pos,4);
    auto row=ProductionExchange::header_size+static_cast<std::size_t>(base);
    CHECK(Bytes(old.begin()+static_cast<std::ptrdiff_t>(row),old.begin()+static_cast<std::ptrdiff_t>(row+golden.size()))==golden);
    auto reject=[&](const Bytes& bad){CHECK(!ProductionExchange::restore(bad));CHECK(!p.load_snapshot(bad));CHECK(p.snapshot()==old);};
    for(std::size_t i=0;i<empty.size();++i){reject(Bytes(empty.begin(),empty.begin()+static_cast<std::ptrdiff_t>(i)));auto b=empty;b[i]^=1;reject(b);}
    auto mutate=[&](std::size_t at,std::uint64_t v,unsigned n){auto b=old;detail::put(b,at,v,n);at=b.size()-4;detail::put(b,at,persistence_detail::crc32(b,b.size()-4),4);reject(b);};
    mutate(4,2,2);mutate(8,9,8);mutate(20,4097,4);mutate(28,2,4);
    mutate(row,99,1);mutate(row+9,99,8);mutate(row+17,1,8);
    mutate(row+45+9,2,8);mutate(row+90+9,0,8);
    mutate(row+135,5,1);mutate(row+135+1,1,8);
    // Both nested FEI1 payloads pass independently, but the final state is
    // substituted with the pre-command baseline. Replay must reject it.
    auto wrong=old;auto final_at=row+golden.size();
    Bytes original(wrong.begin()+ProductionExchange::header_size,wrong.begin()+static_cast<std::ptrdiff_t>(row));
    CHECK(PhysicalExchange::restore(original));
    wrong.erase(wrong.begin()+static_cast<std::ptrdiff_t>(final_at),wrong.end()-4);
    wrong.insert(wrong.begin()+static_cast<std::ptrdiff_t>(final_at),original.begin(),original.end());
    pos=24;detail::put(wrong,pos,original.size(),4);
    pos=wrong.size()-4;detail::put(wrong,pos,persistence_detail::crc32(wrong,wrong.size()-4),4);
    reject(wrong);
    CHECK(p.snapshot()==old&&!p.step(w1,101)&&!p.step({8,1,1},1)&&!p.enroll(w1,99));
    CHECK(p.snapshot()==old);
    std::cout<<"framing_truncations="<<empty.size()<<" bit_mutations="<<empty.size()<<" resealed_semantic=12 PASS\n";
}
static void cancel_native(){
    auto p=make(3);CHECK(p.enroll(w1,1)==1&&p.enroll(w1,2)==2);
    bool reserved=false;
    for(int t=0;t<50&&!reserved;++t){
        CHECK(p.step(w1,1));auto inv=p.exchange().adapter().inventory(w1);CHECK(inv);
        reserved=inv->items.size()==2&&inv->items[0].worker!=0&&inv->items[1].worker!=0;
    }
    CHECK(reserved);auto old=p.snapshot();
    CHECK(p.cancel_job({scope,1},w1,4,{5,5,1})==CustodyResult::unavailable&&p.snapshot()==old);
    CHECK(p.cancel_job({scope,1},w1,3,{5,5,1})==CustodyResult::accepted);
    auto inv=p.exchange().adapter().inventory(w1);CHECK(inv&&inv->items.size()==2);
    for(const auto& item:inv->items)CHECK(item.state==0&&item.worker==0&&item.destination==-1);
    CHECK(p.production().empty()&&p.claims().size()>=2);
    CHECK(p.claims().back().cancelled&&p.claims()[p.claims().size()-2].cancelled);
    old=p.snapshot();CHECK(p.cancel_job({scope,1},w1,3,{5,5,1})==CustodyResult::duplicate&&p.snapshot()==old);
    CHECK(p.cancel_job({scope,1},w1,4,{5,5,1})==CustodyResult::conflict&&p.snapshot()==old);
    auto cold=ProductionExchange::restore(old);CHECK(cold&&cold->snapshot()==old);equal_history(p,*cold);
    CHECK(p.depart(req(1))==CustodyResult::accepted&&p.settle({scope,1},TransferStage::cancelled)==CustodyResult::accepted);
    CHECK(p.exchange().item(1)->uid>2);
    std::cout<<"native_cancel_release_both_inputs=PASS\n";
}
static void consumption_and_migration(){
    // Original FEI1 transfers survive migration and remain in their own history.
    PhysicalExchange legacy(scope,42);
    auto a=fixture(0,0),b=fixture(0,0);
    CHECK(legacy.import_new(save(a.get()))&&legacy.import_new(save(b.get())));
    CHECK(legacy.enroll(w1,1)==1&&legacy.depart(req(1))==CustodyResult::accepted);
    auto bytes=legacy.snapshot();auto p=ProductionExchange::migrate(bytes);CHECK(p&&p->exchange().snapshot()==bytes);
    CHECK(p->reconcile()->transit==1&&p->settle({scope,1},TransferStage::arrived)==CustodyResult::accepted);
    CHECK(ProductionExchange::restore(p->snapshot())->exchange().item(1)->uid==2);
    // Construction consumption remains a terminal tombstone, not production.
    PhysicalExchange ex(scope,42);auto wall=fixture(0,1);CHECK(!df_designate_wall(wall.get(),5,5,1));
    CHECK(ex.import_new(save(wall.get()))&&ex.enroll(w1,1)==1);
    auto x=ProductionExchange::migrate(ex.snapshot());CHECK(x);
    for(int t=0;t<300&&!x->exchange().item(1)->retired;++t)CHECK(x->step(w1,1));
    CHECK(x->exchange().item(1)->retired&&x->production().empty()&&x->reconcile()->retired==1);
    CHECK(!x->claims().empty()&&x->claims().back().after==-1);
    auto cold=ProductionExchange::restore(x->snapshot());CHECK(cold&&cold->snapshot()==x->snapshot());equal_history(*x,*cold);
    std::cout<<"legacy_pending_migration_and_native_wall_consumption=PASS\n";
}
static void unsupported(){
    auto p=make(2);CHECK(p.enroll(w1,2)==1);
    auto start=p.snapshot();CHECK(!p.step(w1,100)&&p.snapshot()==start);
    bool rejected=false;
    for(int t=0;t<300;++t){auto old=p.snapshot();if(!p.step(w1,1)){CHECK(p.snapshot()==old);rejected=true;break;}}
    CHECK(rejected&&p.production().empty()&&p.exchange().item(1)->material==Material::block);
    std::cout<<"unsupported_recipe_atomic_rejection=PASS\n";
}
int main(int argc,char** argv){
    CHECK(argc==3);
    recipe(1,false);recipe(3,true);recipe(4,false);corruption(hex_file(argv[1]),hex_file(argv[2]));cancel_native();consumption_and_migration();unsupported();
    std::cout<<"FE-006 PASS checks="<<checks<<"\n";
}
