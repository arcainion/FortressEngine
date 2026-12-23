#include "coordinator/physical_exchange.h"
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
static Bytes hex_file(const char* f){
    std::ifstream stream(f);std::string h;stream>>h;CHECK(stream && h.size()%2==0);
    Bytes b;for(std::size_t i=0;i<h.size();i+=2)b.push_back(static_cast<std::uint8_t>(std::stoul(h.substr(i,2),nullptr,16)));return b;
}
static Bytes save(const DFWorld* w){std::uint32_t n=0;CHECK(!df_save_size(w,&n));Bytes b(n);CHECK(!df_save(w,b.data(),n));return b;}
static NativeWorld fixture(int material,int dwarves=0){
    DFConfig c{12,12,3,dwarves,42};NativeWorld w(df_create(&c));CHECK(w);
    CHECK(!df_designate_stockpile(w.get(),1,1,1));CHECK(!df_enable_physical_nutrition(w.get()));CHECK(!df_enable_long_horizon(w.get()));
    std::int32_t id=-9;CHECK(!df_import_loose_material(w.get(),material,3,3,1,&id) && id==1);
    return w;
}
static std::vector<DFItem> inventory(const DFWorld* w){
    int n=df_copy_items(w,nullptr,0);CHECK(n>=0);std::vector<DFItem> items(static_cast<std::size_t>(n));
    CHECK(df_copy_items(w,items.data(),n)==n);return items;
}
static void native(){
    auto w=fixture(1);const auto start=save(w.get());CHECK(inventory(w.get()).size()==1);
    CHECK(df_extract_loose_material(w.get(),1,2)==-2);CHECK(save(w.get())==start);
    CHECK(df_extract_loose_material(w.get(),1,4)==-1);CHECK(save(w.get())==start);
    std::int32_t uid=-7;CHECK(df_import_loose_material(w.get(),1,3,3,0,&uid)==-2 && uid==-7);CHECK(save(w.get())==start);
    CHECK(df_import_loose_material(w.get(),1,-1,3,1,&uid)==-1 && uid==-7);CHECK(save(w.get())==start);
    CHECK(!df_extract_loose_material(w.get(),1,1));CHECK(inventory(w.get()).empty());
    const auto extracted=save(w.get());CHECK(df_extract_loose_material(w.get(),1,1)==-2);CHECK(save(w.get())==extracted);
    CHECK(!df_import_loose_material(w.get(),1,3,3,1,&uid) && uid==2);
    auto items=inventory(w.get());CHECK(items.size()==1 && items[0].id==2 && items[0].type==1);
    auto current=save(w.get());NativeWorld cold(df_load(current.data(),static_cast<std::uint32_t>(current.size())));CHECK(cold && save(cold.get())==current);
    DFEconomyStats stats{};CHECK(!df_get_economy_stats(cold.get(),&stats)&&stats.reused==1&&stats.last_id==2);
    CHECK(!df_journal_begin(w.get()));uid=-7;CHECK(df_import_loose_material(w.get(),1,3,3,1,&uid)==-2 && uid==-7);
    CHECK(df_extract_loose_material(w.get(),2,1)==-2 && save(w.get())==current);
    DFConfig c{12,12,3,0,3};NativeWorld unsupported(df_create(&c));CHECK(unsupported);
    CHECK(df_import_loose_material(unsupported.get(),1,3,3,1,&uid)==-2 && uid==-7);
    // A genuine native hauling reservation must not be stolen.
    auto worker=fixture(1,1);bool reserved=false;
    for(int k=0;k<120;++k){
        CHECK(!df_step(worker.get(),1));auto rows=inventory(worker.get());
        if(!rows.empty() && rows[0].state!=0){auto old=save(worker.get());CHECK(df_extract_loose_material(worker.get(),1,1)==-2);CHECK(save(worker.get())==old);reserved=true;break;}
    }
    CHECK(reserved);
    // Native UID saturation at INT32_MAX: a resealed, loader-valid v11
    // boundary image, not billions of simulated allocations.
    auto limit=fixture(1);auto bytes=save(limit.get());
    std::size_t tail=bytes.size()-60;
    detail::put(bytes,tail,UINT64_C(2147483648),4);
    detail::put(bytes,tail,UINT64_C(2147483646),4);
    std::uint32_t hash=2166136261u;
    for(std::size_t j=0;j<bytes.size()-4;++j)hash=(hash^bytes[j])*16777619u;
    tail=bytes.size()-4;detail::put(bytes,tail,hash,4);
    NativeWorld saturated(df_load(bytes.data(),static_cast<std::uint32_t>(bytes.size())));CHECK(saturated && save(saturated.get())==bytes);
    uid=-7;CHECK(df_import_loose_material(saturated.get(),1,3,3,1,&uid)==-2 && uid==-7 && save(saturated.get())==bytes);
    for(int type:{1,2,3,5,6,7}){
        auto material=fixture(type);CHECK(!df_extract_loose_material(material.get(),1,type));
        CHECK(!df_import_loose_material(material.get(),type,4,4,1,&uid) && uid==2);
        auto rows=inventory(material.get());CHECK(rows.size()==1 && rows[0].type==type && rows[0].id==2);
    }
    // Additive ABI and feature version; old layouts are unchanged.
    CHECK(df_abi_version()==1 && df_feature_version()>=229);
    std::cout<<"native_primitives=PASS reservation_rejection=PASS journal_rejection=PASS uid_reuse=PASS\n";
}
static PhysicalRequest req(std::uint64_t id,WorldId a,WorldId b,TilePosition p,std::uint64_t item=1){return {{scope,id},item,a,b,p};}
static std::size_t count(const PhysicalExchange& ex,WorldId w,int type){
    auto inv=ex.adapter().inventory(w);CHECK(inv);
    return static_cast<std::size_t>(std::count_if(inv->items.begin(),inv->items.end(),[type](const DFItem& i){return i.type==type;}));
}
static void conserve(const PhysicalExchange& e){
    auto i=e.item(1);CHECK(i && !i->retired);
    CHECK(count(e,w1,1)+count(e,w2,1)+(i->transit?1u:0u)==1);
    CHECK(count(e,w1,5)+count(e,w2,5)==1);
}
static void unchanged(PhysicalExchange& e,const PhysicalRequest& r,CustodyResult expect){
    auto old=e.snapshot();CHECK(e.depart(r)==expect);CHECK(e.snapshot()==old);
}
static PhysicalExchange initial(){
    PhysicalExchange e(scope,42);
    auto a=fixture(1),b=fixture(5);auto wa=e.import_new(save(a.get())),wb=e.import_new(save(b.get()));
    CHECK(wa && wb && same_world(*wa,w1) && same_world(*wb,w2));
    CHECK(e.enroll(w1,1)==1 && e.enroll(w2,1)==2 && e.enroll(w1,1)==1 && !e.enroll(w1,99));
    conserve(e);return e;
}
static PhysicalExchange lineage(const Bytes& golden){
    auto e=initial();
    auto r1=req(1,w1,w2,{4,4,1});CHECK(e.depart(r1)==CustodyResult::accepted);conserve(e);
    CHECK(count(e,w1,1)==0 && count(e,w2,1)==0 && e.item(1)->transit==1);
    unchanged(e,r1,CustodyResult::duplicate);unchanged(e,req(1,w1,w2,{5,4,1}),CustodyResult::conflict);
    unchanged(e,req(2,w1,w2,{4,4,1}),CustodyResult::unavailable);
    auto cold=PhysicalExchange::restore(e.snapshot());CHECK(cold && cold->snapshot()==e.snapshot());e=std::move(*cold);
    CHECK(e.arrive({scope,1})==CustodyResult::accepted);conserve(e);
    CHECK(e.item(1)->uid==2 && same_world(e.item(1)->owner,w2));
    auto old=e.snapshot();CHECK(e.arrive({scope,1})==CustodyResult::duplicate && e.cancel({scope,1})==CustodyResult::conflict && e.snapshot()==old);
    auto r2=req(2,w2,w1,{4,4,0});CHECK(e.depart(r2)==CustodyResult::accepted);conserve(e);
    old=e.snapshot();CHECK(e.arrive({scope,2})==CustodyResult::unavailable && e.snapshot()==old);
    CHECK(e.cancel({scope,2})==CustodyResult::accepted);conserve(e);CHECK(e.item(1)->uid==3);
    CHECK(e.cancel({scope,2})==CustodyResult::duplicate);
    CHECK(e.depart(req(3,w2,w1,{5,5,1}))==CustodyResult::accepted);conserve(e);
    const auto image=e.snapshot();std::size_t p=16;const auto len=detail::get(image,p,4);
    Bytes rows(image.begin()+static_cast<std::ptrdiff_t>(28+len),image.end()-4);CHECK(rows==golden);
    return e;
}
static void replay(const Bytes& golden){
    auto a=lineage(golden);auto b=PhysicalExchange::restore(a.snapshot());CHECK(b && b->snapshot()==a.snapshot());
    CHECK(a.arrive({scope,3})==CustodyResult::accepted && b->arrive({scope,3})==CustodyResult::accepted);
    CHECK(a.item(1)->uid==2 && same_world(a.item(1)->owner,w1));conserve(a);
    WorldId owner=w1,other=w2;std::size_t reloads=0;
    for(std::uint64_t k=4;k<44;++k){
        auto r=req(k,owner,other,{5,5,1});
        CHECK(a.depart(r)==CustodyResult::accepted && b->depart(r)==CustodyResult::accepted);conserve(a);
        if(k%4==0){auto c=PhysicalExchange::restore(b->snapshot());CHECK(c);b=std::move(c);++reloads;}
        if(k%3==0){CHECK(a.cancel(r.request)==CustodyResult::accepted && b->cancel(r.request)==CustodyResult::accepted);}
        else{CHECK(a.arrive(r.request)==CustodyResult::accepted && b->arrive(r.request)==CustodyResult::accepted);std::swap(owner,other);}
        conserve(a);CHECK(a.snapshot()==b->snapshot());
        if(k%4==0){CHECK(a.step(w1,1)&&b->step(w1,1));CHECK(a.snapshot()==b->snapshot());}
    }
    CHECK(a.item_count()==2 && a.receipt_count()==43);
    auto cold=PhysicalExchange::restore(a.snapshot());CHECK(cold && cold->snapshot()==a.snapshot());
    std::cout<<"paired_physical_transfers=40 cold_transit_reloads="<<reloads<<" receipts="<<a.receipt_count()<<" native_ticks=10 final_bytes="<<a.snapshot().size()<<"\n";
}
static void consumption(){
    auto w=fixture(1,1);CHECK(!df_designate_wall(w.get(),5,5,1));
    PhysicalExchange e(scope,42);CHECK(e.import_new(save(w.get())));CHECK(e.enroll(w1,1)==1);
    for(unsigned i=0;i<30 && !e.item(1)->retired;++i)CHECK(e.step(w1,10));
    CHECK(e.item(1)->retired && !e.item(1)->uid);
    auto inv=e.adapter().inventory(w1);CHECK(inv && inv->items.empty() && !e.enroll(w1,1));
    auto restored=PhysicalExchange::restore(e.snapshot());CHECK(restored && restored->snapshot()==e.snapshot() && restored->item(1)->retired);
    // The old crafting path changes material in place under the same UID.
    // Until a typed transformation ledger exists, reject that native step
    // atomically instead of misrepresenting the tracked material.
    auto craft=fixture(1,1);CHECK(!df_designate_stonework(craft.get(),5,5,1));CHECK(!df_queue_stone_block(craft.get(),5,5,1));
    PhysicalExchange x(scope,42);CHECK(x.import_new(save(craft.get())));CHECK(x.enroll(w1,1)==1);
    bool rejected=false;
    for(unsigned i=0;i<30;++i){
        auto old=x.snapshot();auto image=x.adapter().native_checkpoint(w1);CHECK(image);
        NativeWorld raw(df_load(image->data(),static_cast<std::uint32_t>(image->size())));CHECK(raw && !df_step(raw.get(),10));
        auto rows=inventory(raw.get());CHECK(rows.size()==1);
        if(rows[0].type!=1){CHECK(rows[0].type==3 && rows[0].id==1);CHECK(!x.step(w1,10) && x.snapshot()==old);rejected=true;break;}
        CHECK(x.step(w1,10));
    }
    CHECK(rejected);
    std::cout<<"native_consumption_tombstone=PASS in_place_material_change_rejection=PASS\n";
}
static void patch(Bytes& b,std::size_t p,std::uint64_t n,unsigned width){detail::put(b,p,n,width);}
static void seal(Bytes& b){patch(b,b.size()-4,persistence_detail::crc32(b,b.size()-4),4);}
static void reject(PhysicalExchange& e,const Bytes& bad,const Bytes& old){CHECK(!PhysicalExchange::restore(bad));CHECK(!e.load_snapshot(bad));CHECK(e.snapshot()==old);}
static void corruption(const Bytes& empty,const Bytes& golden){
    PhysicalExchange zero(scope,42);CHECK(zero.snapshot()==empty);CHECK(PhysicalExchange::restore(empty)->snapshot()==empty);
    auto legacy=zero.adapter().snapshot();auto migrated=PhysicalExchange::migrate(legacy);CHECK(migrated && migrated->snapshot()==empty);
    auto e=lineage(golden);auto old=e.snapshot();std::size_t t=0,m=0,s=0;
    for(std::size_t i=0;i<empty.size();++i){reject(e,Bytes(empty.begin(),empty.begin()+static_cast<std::ptrdiff_t>(i)),old);++t;}
    for(std::size_t i=0;i<empty.size();++i){auto x=empty;x[i]^=1;reject(e,x,old);++m;}
    for(std::size_t i=0;i<old.size();i+=std::max<std::size_t>(1,old.size()/24)){auto x=old;x[i]^=1;reject(e,x,old);++m;}
    std::size_t p=16;auto len=detail::get(old,p,4);const auto row=28+static_cast<std::size_t>(len),receipt=row+44;
    auto bad=[&](std::size_t at,std::uint64_t v,unsigned n){auto x=old;patch(x,at,v,n);seal(x);reject(e,x,old);++s;};
    bad(4,2,2);bad(8,8,8);bad(20,4097,4);bad(row,0,8);bad(row+8,4,1);bad(row+9,99,8);
    bad(row+17,2,4);bad(row+21,1,1);bad(row+22,1,8);
    bad(receipt,0,8);bad(receipt+8,99,8);bad(receipt+16,2,8);bad(receipt+24,1,8);
    bad(receipt+32,2,4);bad(receipt+36,1,4);bad(receipt+64,99,1);bad(receipt+130+36,1,4);
    bad(receipt+130+64,2,1);
    // Valid nested FEA1 with pre-transfer native stock must not coexist
    // with the terminal/in-transit item lineage above (duplicate backing).
    auto initial_worlds=initial().adapter().snapshot();
    {auto x=old;x.erase(x.begin()+28,x.begin()+28+static_cast<std::ptrdiff_t>(len));
        x.insert(x.begin()+28,initial_worlds.begin(),initial_worlds.end());patch(x,16,initial_worlds.size(),4);
        seal(x);reject(e,x,old);++s;}
    auto other=PhysicalExchange(8,42).snapshot();CHECK(PhysicalExchange::restore(other));CHECK(!e.load_snapshot(other) && e.snapshot()==old);
    std::cout<<"truncations="<<t<<" single_bit_cases="<<m<<" semantic_rejections="<<s<<"\n";
}
int main(int argc,char** argv){
    CHECK(argc==3);auto empty=hex_file(argv[1]),rows=hex_file(argv[2]);
    native();replay(rows);consumption();corruption(empty,rows);
    std::cout<<"FE-005 PASS checks="<<checks<<"\n";
}
