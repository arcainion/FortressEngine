#include "coordinator/canonical_command.h"
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <limits>
#include <numeric>
#include <string>
#include <type_traits>
using namespace fortress::coordinator;

static std::size_t checks=0;
#define CHECK(condition) do { ++checks; if (!(condition)) { std::cerr<<"FAIL line "<<__LINE__<<": "<<#condition<<"\n";std::exit(1); } } while(false)
static constexpr Scope scope=7;
static constexpr WorldId world{scope,1,2};
static constexpr SettlementId settlement{scope,44,3};
static constexpr ActorId actor{scope,9,1};
static_assert(!std::is_convertible_v<WorldId,SettlementId>);
static_assert(!std::is_convertible_v<RequestId,ActorId>);
static_assert(envelope_size==87);
static Envelope observe(std::uint64_t request,ClockKey key) {
    return {{scope,request},key,actor,ObserveWorld{world}};
}
static Envelope inspect(std::uint64_t request,ClockKey key,std::uint32_t marker) {
    return {{scope,request},key,actor,InspectSettlement{settlement,marker}};
}
static ActiveIdentities identities() {
    ActiveIdentities a(scope);
    CHECK(a.bind(world.ref()));CHECK(a.bind(settlement.ref()));CHECK(a.bind(actor.ref()));
    return a;
}
static void identities_and_clock() {
    auto a=identities();
    CHECK(!a.bind(world.ref()));CHECK(!a.bind({EntityKind::world,scope,0,1}));
    CHECK(!a.bind({EntityKind::world,0,1,1}));CHECK(!a.bind({EntityKind::world,scope,9,0}));
    CHECK(!a.bind({static_cast<EntityKind>(99),scope,1,1}));
    CHECK(!a.bind({EntityKind::world,scope+1,1,1}));CHECK(!SettlementId::from(world.ref()));
    CHECK(!ActorId::from(settlement.ref()));CHECK(WorldId::from(world.ref())->generation==2);
    // Kind namespace is independent: same value can belong to a different kind.
    CHECK(a.bind({EntityKind::settlement,scope,world.value,1}));
    CHECK(a.current(world.ref()));auto next=a.advance_generation(world.ref());CHECK(next && next->generation==3);
    CHECK(!a.current(world.ref()));CHECK(a.current(*next));CHECK(!a.advance_generation(world.ref()));
    CHECK(a.retire(*next));CHECK(!a.current(*next));CHECK(!a.retire(*next));
    CHECK(!a.bind({EntityKind::world,scope,world.value,4}));CHECK(!a.advance_generation(*next));
    const auto maxgen=std::numeric_limits<std::uint32_t>::max();
    EntityRef maxref{EntityKind::actor,scope,100,maxgen};CHECK(a.bind(maxref));CHECK(!a.advance_generation(maxref));CHECK(a.current(maxref));
    auto k=ClockKey{0,Phase::intake,1};CHECK(k.valid());CHECK(k.next_sequence()->sequence==2);
    CHECK(k.next_tick()->tick==1 && k.next_tick()->sequence==1);
    CHECK(!k.next_tick(static_cast<Phase>(0)));
    const auto max=std::numeric_limits<std::uint64_t>::max();
    const ClockKey maxkey{max,Phase::snapshot,max};CHECK(!maxkey.next_sequence());CHECK(!maxkey.next_tick());
    const ClockKey bad{0,Phase::intake,0};CHECK(!bad.valid());CHECK(!bad.next_sequence());
    const ClockKey phase1{5,Phase::proposal,1},phase2{5,Phase::arbitration,1};CHECK(phase1<phase2);
}
static void codec_order() {
    auto e=inspect(102,{1,Phase::proposal,1},23);
    auto w=encode(e);CHECK(w);CHECK((*w)[0]=='F' && (*w)[4]==1 && (*w)[6]==2);
    CHECK(decode(*w));CHECK(encode(*decode(*w))==w);
    for (auto off:std::array<std::size_t,5>{0,4,6,7,32}) {
        auto bad=*w;bad[off]=0xff;CHECK(!decode(bad));
    }
    auto wrong=*w;wrong[41]=static_cast<std::uint8_t>(EntityKind::world);CHECK(!decode(wrong)); // issuer kind
    wrong=*w;wrong[62]=static_cast<std::uint8_t>(EntityKind::world);CHECK(!decode(wrong)); // target kind
    wrong=*w;wrong[79]=0;wrong[80]=0;wrong[81]=0;wrong[82]=0;CHECK(!decode(wrong)); // target generation
    auto ob=*encode(observe(101,{0,Phase::intake,1}));ob[83]=1;CHECK(!decode(ob));
    e.request.value=0;CHECK(!encode(e));e.request.value=1;e.issuer.scope=8;CHECK(!encode(e));
    // Numeric ordering intentionally straddles little-endian byte boundaries.
    std::vector<Envelope> es{
        observe(1,{256,Phase::intake,1}),inspect(2,{1,Phase::proposal,256},19),
        observe(3,{1,Phase::proposal,255}),observe(4,{1,Phase::intake,999}),
        inspect(5,{255,Phase::snapshot,1},20),observe(6,{1,Phase::proposal,1})};
    const std::array<std::uint64_t,6> expected{4,6,3,2,5,1};
    std::vector<unsigned> perm{0,1,2,3,4,5};std::size_t permutations=0;
    do {
        std::vector<Envelope> input; for (auto i:perm) input.push_back(es[i]);
        const auto result=canonical_order(input);CHECK(result && result->size()==expected.size());
        for(std::size_t i=0;i<expected.size();++i) {auto cmd=decode((*result)[i]);CHECK(cmd && cmd->request.value==expected[i]);}
        ++permutations;
    } while(std::next_permutation(perm.begin(),perm.end()));
    CHECK(permutations==720);
    // Exact key tie: full bytes decide deterministically, but admission arbitrates.
    auto x=inspect(7,{3,Phase::commit,1},1),y=inspect(7,{3,Phase::commit,1},2);
    CHECK(canonical_order({x,y})==canonical_order({y,x}));
    x.request.value=0;CHECK(!canonical_order({x,y}));
    CHECK(!canonical_order(std::vector<Envelope>(command_batch_capacity+1,y)));
    std::cout<<"order_permutations="<<permutations<<"\n";
}
static std::uint64_t digest(const std::vector<std::uint8_t>& b) {
    std::uint64_t h=UINT64_C(14695981039346656037);
    for (auto c:b) {h^=c;h*=UINT64_C(1099511628211);}
    return h;
}
static void receipts_and_restore() {
    auto a=identities();ReceiptLog log(scope);
    const auto first=observe(101,{0,Phase::intake,1});
    const auto second=inspect(102,{1,Phase::proposal,1},23);
    const auto third=observe(103,{1,Phase::proposal,2});
    auto d1=log.admit(first,a);CHECK(d1.status==Admission::accepted && d1.receipt->ordinal==1);
    CHECK(log.admit(second,a).status==Admission::accepted);
    CHECK(log.admit(third,a).status==Admission::accepted);
    const auto golden=log.snapshot();CHECK(golden.size()==281);
    // Independent Python struct.pack oracle, pinned V1 contract.
    const std::string hex_expected=
      "46454c310100000007000000000000000300000046454331010001000700000000000000650000000000000000000000000000000101000000000000000307000000000000000900000000000000010000000107000000000000000100000000000000020000000000000046454331010002000700000000000000660000000000000001000000000000000201000000000000000307000000000000000900000000000000010000000207000000000000002c000000000000000300000017000000464543310100010007000000000000006700000000000000010000000000000002020000000000000003070000000000000009000000000000000100000001070000000000000001000000000000000200000000000000";
    std::string bytes;
    const char* digits="0123456789abcdef";
    for(auto c:golden){bytes.push_back(digits[c>>4]);bytes.push_back(digits[c&15]);}
    CHECK(bytes==hex_expected);CHECK(digest(golden)==UINT64_C(0x3063d7236793839f));
    auto duplicate=log.admit(first,a);CHECK(duplicate.status==Admission::duplicate && duplicate.receipt==d1.receipt);
    auto conflict=first;conflict.clock.sequence=2;CHECK(log.admit(conflict,a).status==Admission::conflict);
    CHECK(log.admit(observe(104,{1,Phase::proposal,2}),a).status==Admission::out_of_order);
    CHECK(log.admit(observe(104,{0,Phase::snapshot,1}),a).status==Admission::out_of_order);
    auto invalid=third;invalid.request.value=0;CHECK(log.admit(invalid,a).status==Admission::invalid);
    CHECK(log.snapshot()==golden);
    CHECK(a.advance_generation(world.ref()));
    CHECK(log.admit(first,a).status==Admission::duplicate); // retry, now stale identity
    CHECK(log.admit(observe(104,{2,Phase::intake,1}),a).status==Admission::stale_identity);
    CHECK(log.snapshot()==golden);
    ActiveIdentities foreign(scope+1);CHECK(log.admit(first,foreign).status==Admission::invalid);CHECK(log.snapshot()==golden);
    auto restored=ReceiptLog::restore(golden);CHECK(restored && restored->snapshot()==golden);
    CHECK(restored->admit(first,a).receipt==d1.receipt);
    auto advance=inspect(104,{2,Phase::intake,1},55);
    CHECK(log.admit(advance,a).status==Admission::accepted);CHECK(restored->admit(advance,a).status==Admission::accepted);
    CHECK(log.snapshot()==restored->snapshot());
    // Every truncation and one trailing byte, invalid header/reserved/scope/count.
    for(std::size_t i=0;i<golden.size();++i) CHECK(!ReceiptLog::restore({golden.begin(),golden.begin()+static_cast<std::ptrdiff_t>(i)}));
    auto malformed=golden;malformed.push_back(0);CHECK(!ReceiptLog::restore(malformed));
    for (auto off:std::array<std::size_t,5>{0,4,6,8,16}) {
        malformed=golden;malformed[off]=0xff;CHECK(!ReceiptLog::restore(malformed));
    }
    malformed=golden;std::swap_ranges(malformed.begin()+20,malformed.begin()+107,malformed.begin()+107);
    CHECK(!ReceiptLog::restore(malformed)); // nonmonotonic
    malformed=golden;std::copy_n(malformed.begin()+20+16,8,malformed.begin()+107+16);
    CHECK(!ReceiptLog::restore(malformed)); // duplicate request
    malformed=golden;malformed[20+8]=8;CHECK(!ReceiptLog::restore(malformed)); // wrong scope
    malformed=golden;malformed[20+62]=99;CHECK(!ReceiptLog::restore(malformed)); // wrong kind
    std::cout<<"golden_snapshot_bytes="<<golden.size()<<" fnv1a64="<<std::hex<<digest(golden)<<std::dec<<"\n";
}
static void capacity() {
    auto a=identities();ReceiptLog log(scope);
    for(std::size_t i=1;i<=ReceiptLog::capacity;++i)
        CHECK(log.admit(observe(i,{0,Phase::intake,i}),a).status==Admission::accepted);
    auto s=log.snapshot();CHECK(log.size()==ReceiptLog::capacity);
    CHECK(log.admit(observe(1,{0,Phase::intake,1}),a).status==Admission::duplicate);
    CHECK(log.admit(observe(ReceiptLog::capacity+1,{0,Phase::intake,ReceiptLog::capacity+1}),a).status==Admission::full);
    CHECK(log.snapshot()==s);
    auto r=ReceiptLog::restore(s);CHECK(r && r->snapshot()==s);
    std::cout<<"receipt_capacity="<<ReceiptLog::capacity<<"\n";
}
int main() {
    identities_and_clock();codec_order();receipts_and_restore();capacity();
    std::cout<<"FE-001 PASS checks="<<checks<<"\n";
}
