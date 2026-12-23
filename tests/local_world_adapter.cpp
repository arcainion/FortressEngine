#include "coordinator/local_world_adapter.h"
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string>
using namespace fortress::coordinator;
using Bytes=std::vector<std::uint8_t>;
static std::size_t checks=0;
#define CHECK(c) do {++checks;if(!(c)){std::cerr<<"FAIL line "<<__LINE__<<": "<<#c<<"\n";std::exit(1);}}while(false)
static constexpr Scope scope=7;
static constexpr WorldId w1{scope,1,1},w2{scope,2,1};
static constexpr auto max64=std::numeric_limits<std::uint64_t>::max();
static Bytes hex_file(const char* f) {
    std::ifstream stream(f);std::string h;stream>>h;CHECK(stream && h.size()%2==0);
    Bytes b;for(std::size_t i=0;i<h.size();i+=2)b.push_back(static_cast<std::uint8_t>(std::stoul(h.substr(i,2),nullptr,16)));
    return b;
}
static void patch(Bytes& b,std::size_t p,std::uint64_t v,unsigned n){detail::put(b,p,v,n);}
static void seal(Bytes& b){patch(b,b.size()-4,persistence_detail::crc32(b,b.size()-4),4);}
static TransferRequest req(std::uint64_t id,std::uint64_t lot,WorldId a=w1,WorldId b=w2){return {{scope,id},lot,a,b};}
static void unchanged(CustodyLedger& c,const TransferRequest& r,CustodyResult code){
    auto old=c.snapshot();CHECK(c.depart(r)==code);CHECK(c.snapshot()==old);
}
static void golden_custody(const Bytes& expected) {
    CustodyLedger l(scope);
    CHECK(l.endow(13,Material::iron_bar,9,w1));CHECK(l.endow(11,Material::stone,20,w1));CHECK(l.endow(12,Material::coal,7,w2));
    CHECK(l.depart(req(1,11))==CustodyResult::accepted);CHECK(l.balance(w1,Material::stone)==0 && l.in_transit(Material::stone)==20);
    CHECK(l.settle({scope,1},TransferStage::arrived)==CustodyResult::accepted);
    CHECK(l.depart(req(2,12,w2,w1))==CustodyResult::accepted);
    CHECK(l.settle({scope,2},TransferStage::cancelled)==CustodyResult::accepted);
    CHECK(l.depart(req(3,13))==CustodyResult::accepted);
    CHECK(l.snapshot()==expected);
    for(const auto& r:{req(1,11),req(2,12,w2,w1),req(3,13)})unchanged(l,r,CustodyResult::duplicate);
    unchanged(l,req(3,11),CustodyResult::conflict);unchanged(l,req(4,13),CustodyResult::unavailable);
    unchanged(l,req(4,11),CustodyResult::unavailable);unchanged(l,req(4,11,w2,w2),CustodyResult::invalid);
    CHECK(l.settle({scope,1},TransferStage::arrived)==CustodyResult::duplicate);
    CHECK(l.settle({scope,1},TransferStage::cancelled)==CustodyResult::conflict);
    CHECK(l.settle({scope,2},TransferStage::cancelled)==CustodyResult::duplicate);
    CHECK(l.settle({scope,99},TransferStage::arrived)==CustodyResult::unavailable);
    CHECK(l.settle({8,3},TransferStage::arrived)==CustodyResult::invalid);
    CHECK(l.snapshot()==expected);
    CHECK(l.balance(w2,Material::stone)==20 && l.balance(w2,Material::coal)==7);
    CHECK(l.in_transit(Material::iron_bar)==9 && l.total(Material::iron_bar)==9);
    auto r=CustodyLedger::restore(expected);CHECK(r && r->snapshot()==expected);
    CHECK(r->lot(13)->transit==3 && r->lot(13)->owner.value==0);
    CHECK(r->settle({scope,3},TransferStage::arrived)==CustodyResult::accepted);
    CHECK(r->balance(w2,Material::iron_bar)==9);
    CHECK(!l.endow(11,Material::ore,1,w1));CHECK(!l.endow(14,Material::ore,0,w1));
    CHECK(!l.endow(14,static_cast<Material>(99),1,w1));CHECK(!l.endow(14,Material::ore,1,{scope,1,2}));
    CHECK(l.snapshot()==expected);
}
static void limits() {
    CustodyLedger l(scope);
    CHECK(l.endow(1,Material::stone,max64,w1));CHECK(!l.endow(2,Material::stone,1,w1));
    CHECK(l.depart(req(max64,1))==CustodyResult::accepted);CHECK(l.in_transit(Material::stone)==max64);
    CHECK(l.settle({scope,max64},TransferStage::arrived)==CustodyResult::accepted);
    unchanged(l,req(1,1,w2,w1),CustodyResult::out_of_order);
    CHECK(l.balance(w2,Material::stone)==max64);
    CustodyLedger full(scope);
    for(std::uint64_t i=1;i<=4096;++i){
        CHECK(full.endow(i,Material::ore,i,w1));CHECK(full.depart(req(i,i))==CustodyResult::accepted);
        if(i%2==0)CHECK(full.settle({scope,i},TransferStage::arrived)==CustodyResult::accepted);
    }
    CHECK(full.lot_count()==4096 && full.transfer_count()==4096);
    CHECK(full.balance(w2,Material::ore)+full.in_transit(Material::ore)==full.total(Material::ore));
    CHECK(!full.endow(4097,Material::stone,1,w1));unchanged(full,req(4097,2,w2,w1),CustodyResult::full);
    auto saved=full.snapshot();auto r=CustodyLedger::restore(saved);CHECK(r && r->snapshot()==saved);
    std::cout<<"lots="<<r->lot_count()<<" transfers="<<r->transfer_count()<<" custody_max_bytes="<<saved.size()<<"\n";
}
static Bytes native_image(const DFWorld* p) {
    std::uint32_t n=0;CHECK(!df_save_size(p,&n));Bytes b(n);CHECK(!df_save(p,b.data(),n));return b;
}
static Bytes stock_world(){
    DFConfig c{12,12,3,3,42};NativeWorld w(df_create(&c));CHECK(w);
    CHECK(!df_designate_stockpile(w.get(),1,1,1));CHECK(!df_enable_physical_nutrition(w.get()));
    CHECK(!df_enable_long_horizon(w.get()));
    CHECK(!df_supply_provision(w.get(),10,3,3,1));CHECK(!df_supply_provision(w.get(),11,4,3,1));
    CHECK(df_copy_items(w.get(),nullptr,0)==2);
    return native_image(w.get());
}
static void conservation(const LocalWorldSet& a,Material m){
    CHECK(a.custody().balance(w1,m)+a.custody().balance(w2,m)+a.custody().in_transit(m)==a.custody().total(m));
}
static LocalWorldSet populated(){
    LocalWorldSet a(scope,42);
    auto blob=stock_world();auto one=a.import_new(blob),two=a.import_new(blob);
    CHECK(one && two && same_world(*one,w1) && same_world(*two,w2));
    CHECK(a.world_count()==2);CHECK(a.native_checkpoint(w1)==blob && a.native_checkpoint(w2)==blob);
    auto x=a.actor(w1,1),y=a.actor(w2,1);CHECK(x && y && x->value==1 && y->value==4);
    CHECK(!a.actor(w1,4) && !a.actor({8,1,1},1) && !a.actor({scope,1,2},1));
    CHECK(a.simulation().domain().identity_count()==10 && a.simulation().domain().reference_count()==8);
    CHECK(a.settlement(w1)->value!=a.settlement(w2)->value);
    auto inv1=a.inventory(w1),inv2=a.inventory(w2);
    CHECK(inv1 && inv2 && inv1->stable_item_ids && inv2->stable_item_ids && inv1->items.size()==2 && inv2->items.size()==2);
    CHECK(inv1->items[0].id==inv2->items[0].id && !same_world(inv1->world,inv2->world));
    CHECK(a.endow(11,Material::stone,20,w1));CHECK(a.endow(12,Material::coal,7,w2));CHECK(a.endow(13,Material::iron_bar,9,w1));
    CHECK(a.depart(req(1,11))==CustodyResult::accepted);conservation(a,Material::stone);
    CHECK(a.arrive({scope,1})==CustodyResult::accepted);conservation(a,Material::stone);
    CHECK(a.depart(req(2,12,w2,w1))==CustodyResult::accepted);CHECK(a.cancel({scope,2})==CustodyResult::accepted);conservation(a,Material::coal);
    CHECK(a.depart(req(3,13))==CustodyResult::accepted);conservation(a,Material::iron_bar);
    CHECK(a.native_checkpoint(w1)==blob && a.native_checkpoint(w2)==blob); // no native mint/delete
    CHECK(!a.endow(99,Material::stone,1,{scope,9,1}));
    CHECK(a.depart(req(4,11,w2,{scope,9,1}))==CustodyResult::invalid);
    auto r=a.execute({{scope,1},{1,Phase::commit,1},*x,ObserveWorld{w1}});
    CHECK(r.command.status==Admission::accepted && r.samples);
    return a;
}
static void replay(const Bytes& golden) {
    auto a=populated();CHECK(a.custody().snapshot()==golden);
    auto cp=a.snapshot();auto b=LocalWorldSet::restore(cp);
    CHECK(b && b->snapshot()==cp && b->actor(w1,1)->value==a.actor(w1,1)->value);
    CHECK(b->actor(w2,1)->value==a.actor(w2,1)->value && b->custody().lot(13)->transit==3);
    auto initial=a.native_checkpoint(w1);CHECK(initial);
    NativeWorld direct(df_load(initial->data(),static_cast<std::uint32_t>(initial->size())));
    CHECK(direct && df_step(direct.get(),5)==0);
    CHECK(a.step(w1,5));CHECK(a.native_checkpoint(w1)==native_image(direct.get()));
    CHECK(a.native_checkpoint(w2)==b->native_checkpoint(w2));
    CHECK(a.native_checkpoint(w1)!=b->native_checkpoint(w1));CHECK(b->step(w1,5));
    CHECK(a.snapshot()==b->snapshot());CHECK(a.arrive({scope,3})==CustodyResult::accepted && b->arrive({scope,3})==CustodyResult::accepted);
    CHECK(a.arrive({scope,3})==CustodyResult::duplicate);
    WorldId owner=w2,other=w1;std::size_t reloads=0;
    for(std::uint64_t i=4;i<84;++i){
        auto r=req(i,11,owner,other);
        CHECK(a.depart(r)==CustodyResult::accepted && b->depart(r)==CustodyResult::accepted);
        conservation(a,Material::stone);CHECK(a.custody().snapshot()==b->custody().snapshot());
        if(i%4==0){auto c=LocalWorldSet::restore(b->snapshot());CHECK(c);b=std::move(c);++reloads;}
        if(i%3==0){CHECK(a.cancel(r.request)==CustodyResult::accepted && b->cancel(r.request)==CustodyResult::accepted);}
        else{CHECK(a.arrive(r.request)==CustodyResult::accepted && b->arrive(r.request)==CustodyResult::accepted);std::swap(owner,other);}
        conservation(a,Material::stone);CHECK(a.custody().balance(owner,Material::stone)==20);
        if(i%8==0){CHECK(a.step(w2,2) && b->step(w2,2));}
        CHECK(a.snapshot()==b->snapshot());
    }
    auto old=a.snapshot();CHECK(!a.step(w1,0) && !a.step(w1,1001) && !a.step({8,1,1},1));CHECK(a.snapshot()==old);
    CHECK(a.simulation().frontier() && a.simulation().frontier()->tick==1); // native clocks separate
    std::cout<<"paired_transfers=80 transit_reload_count="<<reloads<<" paired_native_ticks=25 final_adapter_bytes="<<old.size()<<"\n";
}
static void reject_adapter(LocalWorldSet& target,const Bytes& damaged,const Bytes& old){
    CHECK(!LocalWorldSet::restore(damaged));CHECK(!target.load_snapshot(damaged));CHECK(target.snapshot()==old);
}
static void corruption(const Bytes& gold,const Bytes& empty){
    std::size_t t=0,m=0,s=0;
    for(std::size_t i=0;i<gold.size();++i){CHECK(!CustodyLedger::restore(Bytes(gold.begin(),gold.begin()+static_cast<std::ptrdiff_t>(i))));++t;}
    for(std::size_t i=0;i<gold.size();++i){auto x=gold;x[i]^=1;CHECK(!CustodyLedger::restore(x));++m;}
    auto defect=[&](std::size_t at,std::uint64_t v,unsigned n){auto x=gold;patch(x,at,v,n);seal(x);CHECK(!CustodyLedger::restore(x));++s;};
    defect(4,2,2);defect(8,0,8);defect(16,4097,4);defect(24,0,8);defect(32,99,1);defect(33,0,8);
    const auto tx=24+3*25;
    defect(tx,0,8);defect(tx+8,999,8);defect(tx+16,2,8);defect(tx+24,1,8);defect(tx+32,99,1);defect(tx+33,1,8);
    auto a=populated();const auto old=a.snapshot();LocalWorldSet nil(scope,42);CHECK(nil.snapshot()==empty);
    CHECK(LocalWorldSet::restore(empty)->snapshot()==empty);
    // All empty-envelope truncations and single-bit changes, plus selected
    // populated checkpoint samples. Rejected loads never mutate the target.
    for(std::size_t i=0;i<empty.size();++i){reject_adapter(a,Bytes(empty.begin(),empty.begin()+static_cast<std::ptrdiff_t>(i)),old);++t;}
    for(std::size_t i=0;i<empty.size();++i){auto x=empty;x[i]^=1;reject_adapter(a,x,old);++m;}
    for(std::size_t i=0;i<old.size();i+=std::max<std::size_t>(1,old.size()/32)){auto x=old;x[i]^=1;reject_adapter(a,x,old);++m;}
    std::size_t p=16;auto sim_len=detail::get(old,p,4),ledger_len=detail::get(old,p,4);const auto row=28+static_cast<std::size_t>(sim_len+ledger_len);
    p=row+16;auto actors=detail::get(old,p,4),image_len=detail::get(old,p,4);const auto row2=row+24+static_cast<std::size_t>(actors*12+image_len);
    auto bad=[&](std::size_t at,std::uint64_t v,unsigned n){auto x=old;patch(x,at,v,n);seal(x);reject_adapter(a,x,old);++s;};
    bad(4,2,2);bad(8,8,8);bad(24,9,4);bad(row,0,8);bad(row+8,2,8);bad(row+16,1001,4);
    bad(row+20,0,4);bad(row+24,99,4);bad(row+28,999,8);bad(row2,1,8);bad(row2+8,1,8);
    bad(row2+28,a.actor(w1,1)->value,8);
    // A structurally valid standalone ledger with a non-existent world and
    // an extra valid canonical identity must both fail cross-layer restore.
    CustodyLedger detached(scope);CHECK(detached.endow(99,Material::stone,1,{scope,9,1}));
    auto unknown=detached.snapshot();CHECK(CustodyLedger::restore(unknown));
    {auto x=old;const auto start=28+static_cast<std::size_t>(sim_len);
        x.erase(x.begin()+static_cast<std::ptrdiff_t>(start),x.begin()+static_cast<std::ptrdiff_t>(row));
        x.insert(x.begin()+static_cast<std::ptrdiff_t>(start),unknown.begin(),unknown.end());
        patch(x,20,unknown.size(),4);seal(x);reject_adapter(a,x,old);++s;}
    auto extra=SimulationState::restore(a.simulation().snapshot());CHECK(extra && extra->allocate(EntityKind::actor));
    auto new_sim=extra->snapshot();CHECK(SimulationState::restore(new_sim));
    {auto x=old;x.erase(x.begin()+28,x.begin()+28+static_cast<std::ptrdiff_t>(sim_len));
        x.insert(x.begin()+28,new_sim.begin(),new_sim.end());patch(x,16,new_sim.size(),4);
        seal(x);reject_adapter(a,x,old);++s;}
    auto foreign=LocalWorldSet(8,42).snapshot();CHECK(LocalWorldSet::restore(foreign));CHECK(!a.load_snapshot(foreign) && a.snapshot()==old);
    std::cout<<"truncations="<<t<<" sampled_single_bit_mutations="<<m<<" semantic_rejections="<<s<<"\n";
}
static void world_limits() {
    LocalWorldSet a(scope,1);DFConfig bad{1,1,1,1,1};CHECK(!a.create(bad));CHECK(!a.import_new({1,2,3}));
    DFConfig c{4,4,3,0,1};
    for(std::size_t i=0;i<8;++i)CHECK(a.create(c));
    CHECK(a.world_count()==8 && a.simulation().domain().identity_count()==16);
    auto old=a.snapshot();CHECK(!a.create(c));CHECK(a.snapshot()==old);
    auto r=LocalWorldSet::restore(old);CHECK(r && r->snapshot()==old);
    std::cout<<"world_capacity="<<r->world_count()<<"\n";
}
int main(int argc,char** argv){
    CHECK(argc==3);auto gold=hex_file(argv[1]),empty=hex_file(argv[2]);
    golden_custody(gold);limits();replay(gold);corruption(gold,empty);world_limits();
    std::cout<<"FE-004 PASS checks="<<checks<<"\n";
}
