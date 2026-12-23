#include "coordinator/persistent_identity.h"
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <set>
#include <string>
using namespace fortress::coordinator;

static std::size_t checks=0;
#define CHECK(condition) do { ++checks; if(!(condition)) {std::cerr<<"FAIL line "<<__LINE__<<": "<<#condition<<"\n";std::exit(1);} } while(false)
using Bytes=std::vector<std::uint8_t>;
static constexpr Scope scope=7;
static constexpr WorldId world{scope,1,2};
static constexpr SettlementId settlement{scope,44,3};
static constexpr ActorId actor{scope,9,1};
static constexpr ActorId live{scope,10,1};
static Bytes hex_file(const char* file) {
    std::ifstream f(file);std::string hex;f>>hex;CHECK(f && hex.size()%2==0);
    Bytes b;for(std::size_t i=0;i<hex.size();i+=2) b.push_back(static_cast<std::uint8_t>(std::stoul(hex.substr(i,2),nullptr,16)));
    return b;
}
static Envelope observe(std::uint64_t request,ClockKey key,ActorId issuer=actor) {
    return {{scope,request},key,issuer,ObserveWorld{world}};
}
static Envelope inspect(std::uint64_t request,ClockKey key) {
    return {{scope,request},key,actor,InspectSettlement{settlement,23}};
}
static CoordinatorState sample(bool reverse=false) {
    CoordinatorState c(scope);
    std::array<EntityRef,4> ids{world.ref(),settlement.ref(),actor.ref(),live.ref()};
    if(reverse)std::reverse(ids.begin(),ids.end());
    for(auto id:ids)CHECK(c.bind(id));
    LiveReference a{settlement.ref(),ReferenceSlot::settlement_world,world.ref()},b{live.ref(),ReferenceSlot::actor_home,settlement.ref()};
    if(reverse) {CHECK(c.set_reference(b));CHECK(c.set_reference(a));}
    else {CHECK(c.set_reference(a));CHECK(c.set_reference(b));}
    CHECK(c.admit(observe(101,{0,Phase::intake,1})).status==Admission::accepted);
    CHECK(c.admit(inspect(102,{1,Phase::proposal,1})).status==Admission::accepted);
    CHECK(c.admit(observe(103,{1,Phase::proposal,2})).status==Admission::accepted);
    auto advanced=c.advance_generation(actor.ref());CHECK(advanced && advanced->generation==2);CHECK(c.retire(*advanced));
    return c;
}
static void patch(Bytes& b,std::size_t pos,std::uint64_t value,unsigned count) {detail::put(b,pos,value,count);}
static void seal(Bytes& b) {patch(b,b.size()-4,persistence_detail::crc32(b,b.size()-4),4);}
static void invalid_load(CoordinatorState& c,const Bytes& b,const Bytes& expected) {
    CHECK(!CoordinatorState::restore(b));CHECK(!c.load_snapshot(b));CHECK(c.snapshot()==expected);
}
static void migration(const Bytes& v1,const Bytes& v2) {
    CHECK(domain_schemas.size()==3 && slot_schemas.size()==2);
    CHECK(domain_schema(EntityKind::actor)->version==1 && !domain_schema(static_cast<EntityKind>(99)));
    CHECK(slot_schema(ReferenceSlot::actor_home)->target==EntityKind::settlement && !slot_schema(static_cast<ReferenceSlot>(0)));
    auto source=sample();CHECK(source.snapshot()==v2);CHECK(sample(true).snapshot()==v2);
    CHECK(source.identity_count()==4 && source.reference_count()==2 && source.receipt_count()==3);
    auto migrated=CoordinatorState::restore(v1);CHECK(migrated && migrated->snapshot()==v2);
    auto current=CoordinatorState::restore(v2);CHECK(current && current->snapshot()==v2);
    CHECK(current->receipt_snapshot()==source.receipt_snapshot());
    auto saved=current->snapshot();
    CHECK(current->validate(actor.ref(),EntityKind::actor)==RefStatus::retired);
    CHECK(!current->bind({EntityKind::actor,scope,9,3}));
    CHECK(current->admit(observe(101,{0,Phase::intake,1})).status==Admission::duplicate);
    CHECK(current->admit(observe(104,{2,Phase::intake,1})).status==Admission::stale_identity);
    auto conflict=observe(101,{0,Phase::intake,2});CHECK(current->admit(conflict).status==Admission::conflict);
    CHECK(current->snapshot()==saved);
    CHECK(current->reference(live.ref(),ReferenceSlot::actor_home)->target.value==44);
    CHECK(current->validate(world.ref(),EntityKind::actor)==RefStatus::wrong_kind);
    CHECK(current->validate({EntityKind::actor,8,10,1},EntityKind::actor)==RefStatus::wrong_scope);
    CHECK(current->validate({EntityKind::actor,scope,999,1},EntityKind::actor)==RefStatus::unknown);
    CHECK(current->validate({EntityKind::actor,scope,10,2},EntityKind::actor)==RefStatus::stale);
    CHECK(current->validate({EntityKind::actor,scope,0,1},EntityKind::actor)==RefStatus::invalid);
    CHECK(!current->advance_generation(settlement.ref()));CHECK(!current->retire(world.ref()));
    CHECK(!current->set_reference({live.ref(),ReferenceSlot::actor_home,world.ref()}));
    CHECK(!current->set_reference({live.ref(),ReferenceSlot::actor_home,{EntityKind::settlement,scope,44,2}}));
    CHECK(!current->set_reference({actor.ref(),ReferenceSlot::actor_home,settlement.ref()}));
    CHECK(!current->remove_reference(actor.ref(),ReferenceSlot::actor_home));CHECK(current->snapshot()==saved);
    CHECK(current->remove_reference(live.ref(),ReferenceSlot::actor_home));
    auto gen=current->advance_generation(live.ref());CHECK(gen && gen->generation==2);
    CHECK(!current->reference(live.ref(),ReferenceSlot::actor_home));
    CHECK(current->set_reference({*gen,ReferenceSlot::actor_home,settlement.ref()}));
    CHECK(current->admit(observe(104,{2,Phase::intake,1},*ActorId::from(*gen))).status==Admission::accepted);
    auto resumed=CoordinatorState::restore(current->snapshot());CHECK(resumed && resumed->snapshot()==current->snapshot());
    auto allocated=resumed->allocate(EntityKind::actor);CHECK(allocated && allocated->value==11);
    CHECK(resumed->retire(*allocated));
    auto restored=CoordinatorState::restore(resumed->snapshot());CHECK(restored && restored->allocate(EntityKind::actor)->value==12);
    CoordinatorState destination(scope);CHECK(destination.bind({EntityKind::world,scope,999,1}));
    CHECK(destination.load_snapshot(v1));CHECK(destination.snapshot()==v2);
    const auto foreign=CoordinatorState(8).snapshot();CHECK(CoordinatorState::restore(foreign));
    CHECK(!destination.load_snapshot(foreign));CHECK(destination.snapshot()==v2);
    // Standalone FE-001 log is not silently promoted to a complete authority.
    invalid_load(destination,source.receipt_snapshot(),v2);
    std::cout<<"migration golden_v1="<<v1.size()<<" golden_v2="<<v2.size()<<" crc32="<<std::hex<<persistence_detail::crc32(v2,v2.size()-4)<<std::dec<<"\n";
}
static void corruptions(const Bytes& v1,const Bytes& v2) {
    auto c=sample();
    std::size_t truncations=0, mutations=0, semantic=0;
    for(const auto* input:{&v1,&v2}) {
        for(std::size_t i=0;i<input->size();++i) {
            invalid_load(c,Bytes(input->begin(),input->begin()+static_cast<std::ptrdiff_t>(i)),v2);++truncations;
        }
        for(std::size_t i=0;i<input->size();++i) {
            auto b=*input;b[i]^=0x01;invalid_load(c,b,v2);++mutations;
        }
        auto b=*input;b.push_back(0);invalid_load(c,b,v2);++semantic;
    }
    constexpr std::size_t id=CoordinatorState::header_size, ref=id+4*CoordinatorState::identity_v2_size;
    constexpr std::size_t rec=ref+2*CoordinatorState::reference_v2_size;
    const auto corrupt=[&](std::size_t off,std::uint64_t value,unsigned n) {
        auto b=v2;patch(b,off,value,n);seal(b);invalid_load(c,b,v2);++semantic;
    };
    corrupt(4,3,2);corrupt(6,1,2);corrupt(8,0,8);corrupt(16,4097,4);corrupt(20,4097,4);corrupt(24,0xffffffff,4);
    corrupt(id,99,1);corrupt(id+1,0,1);corrupt(id+2,2,2);corrupt(id+4,0,8);
    corrupt(id+12,0,4);corrupt(id+12,3,4);corrupt(id+16,0,4);
    // Duplicate or unsorted identity tuple and duplicate reference tuple.
    auto b=v2;std::copy_n(b.begin()+id,20,b.begin()+id+20);seal(b);invalid_load(c,b,v2);++semantic;
    b=v2;std::swap_ranges(b.begin()+id,b.begin()+id+20,b.begin()+id+20);seal(b);invalid_load(c,b,v2);++semantic;
    b=v2;std::copy_n(b.begin()+ref,45,b.begin()+ref+45);seal(b);invalid_load(c,b,v2);++semantic;
    b=v2;std::swap_ranges(b.begin()+ref,b.begin()+ref+45,b.begin()+ref+45);seal(b);invalid_load(c,b,v2);++semantic;
    corrupt(ref+21,99,1);corrupt(ref+22,2,2);corrupt(ref+24,3,1);corrupt(ref+25,8,8);
    corrupt(ref+33,99,8);corrupt(ref+41,1,4); // dangling and stale live target
    corrupt(id+1,2,1); // retired world, live edge
    corrupt(rec+8,8,8); // FEL1 scope disagrees
    constexpr std::size_t first_wire=rec+20;
    corrupt(first_wire+50,99,8); // unknown historical issuer
    corrupt(first_wire+58,3,4); // never-issued future generation
    corrupt(id+2*20+12,2,4); // historical issuer generation below first
    corrupt(first_wire+62,3,1); // receipt cross-kind
    // V1 structural failures checked despite valid CRC.
    b=v1;patch(b,id+1,0,1);seal(b);invalid_load(c,b,v2);++semantic;
    std::cout<<"truncations="<<truncations<<" single_bit_mutations="<<mutations<<" semantic_rejections="<<semantic<<"\n";
}
static void bounds() {
    CoordinatorState c(scope);
    CHECK(c.bind({EntityKind::actor,scope,std::numeric_limits<std::uint64_t>::max(),1}));
    auto s=c.snapshot();CHECK(!c.allocate(EntityKind::actor));CHECK(c.snapshot()==s);
    CHECK(c.bind({EntityKind::world,scope,1,std::numeric_limits<std::uint32_t>::max()}));
    CHECK(!c.advance_generation({EntityKind::world,scope,1,std::numeric_limits<std::uint32_t>::max()}));
    CoordinatorState cap(scope);
    CHECK(cap.bind(world.ref()));CHECK(cap.bind(settlement.ref()));
    CHECK(cap.set_reference({settlement.ref(),ReferenceSlot::settlement_world,world.ref()}));
    for(std::size_t i=1;i<=CoordinatorState::identity_capacity-2;++i) {
        EntityRef r{EntityKind::actor,scope,i,1};
        CHECK(cap.bind(r));CHECK(cap.set_reference({r,ReferenceSlot::actor_home,settlement.ref()}));
    }
    s=cap.snapshot();CHECK(cap.identity_count()==CoordinatorState::identity_capacity);
    CHECK(!cap.allocate(EntityKind::actor));CHECK(!cap.bind({EntityKind::actor,scope,99999,1}));
    CHECK(cap.snapshot()==s);auto restored=CoordinatorState::restore(s);CHECK(restored && restored->snapshot()==s);
    // Exercise the composed upper-bound case, not just each component separately.
    const ActorId issuer{scope,1,1};
    for(std::size_t i=1;i<=ReceiptLog::capacity;++i)
        CHECK(cap.admit(observe(i,{0,Phase::intake,i},issuer)).status==Admission::accepted);
    s=cap.snapshot();CHECK(cap.receipt_count()==ReceiptLog::capacity && s.size()<=CoordinatorState::checkpoint_max);
    CHECK(cap.admit(observe(1,{0,Phase::intake,1},issuer)).status==Admission::duplicate);
    CHECK(cap.admit(observe(ReceiptLog::capacity+1,{0,Phase::intake,ReceiptLog::capacity+1},issuer)).status==Admission::full);
    CHECK(cap.snapshot()==s);restored=CoordinatorState::restore(s);CHECK(restored && restored->snapshot()==s);
    std::cout<<"identity_capacity="<<cap.identity_count()<<" live_references="<<cap.reference_count()
        <<" receipt_capacity="<<cap.receipt_count()<<" checkpoint_bytes="<<s.size()<<"\n";
}
int main(int argc,char** argv) {
    CHECK(argc==3);const auto v1=hex_file(argv[1]),v2=hex_file(argv[2]);
    migration(v1,v2);corruptions(v1,v2);bounds();
    std::cout<<"FE-002 PASS checks="<<checks<<"\n";
}
