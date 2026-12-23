#include "coordinator/deterministic_simulation.h"
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string>
using namespace fortress::coordinator;

using Bytes=std::vector<std::uint8_t>;
static std::size_t checks=0;
#define CHECK(c) do { ++checks; if(!(c)) {std::cerr<<"FAIL line "<<__LINE__<<": "<<#c<<"\n";std::exit(1);} } while(false)
static constexpr Scope scope=7;
static constexpr std::uint64_t seed=UINT64_C(0x123456789abcdef0);
static constexpr auto max64=std::numeric_limits<std::uint64_t>::max();
static constexpr WorldId world{scope,1,2};
static constexpr SettlementId settlement{scope,44,3};
static constexpr ActorId actor{scope,10,1};
static Bytes hex_file(const char* f) {
    std::ifstream file(f);std::string h;file>>h;CHECK(file && h.size()%2==0);
    Bytes b;for(std::size_t i=0;i<h.size();i+=2)b.push_back(static_cast<std::uint8_t>(std::stoul(h.substr(i,2),nullptr,16)));
    return b;
}
static Envelope observe(std::uint64_t id,ClockKey clock,ActorId a=actor) {
    return {{scope,id},clock,a,ObserveWorld{world}};
}
static Envelope inspect(std::uint64_t id,ClockKey clock) {
    return {{scope,id},clock,actor,InspectSettlement{settlement,23}};
}
static void put(Bytes& b,std::size_t p,std::uint64_t v,unsigned n) {detail::put(b,p,v,n);}
static void seal(Bytes& b) {put(b,b.size()-4,persistence_detail::crc32(b,b.size()-4),4);}
static void reject(SimulationState& s,const Envelope& e,Admission status,bool rng=false) {
    const auto old=s.snapshot();auto d=s.execute(e);
    CHECK(d.command.status==status && !d.samples && d.rng_limited==rng);
    if(status!=Admission::duplicate)CHECK(!d.command.receipt);
    CHECK(s.snapshot()==old);
}
static void invalid(SimulationState& s,const Bytes& b,const Bytes& old) {
    CHECK(!SimulationState::restore(b));CHECK(!s.load_snapshot(b));CHECK(s.snapshot()==old);
}
static SimulationState fresh() {
    SimulationState s(scope,seed);
    CHECK(s.bind(world.ref()));CHECK(s.bind(settlement.ref()));CHECK(s.bind(actor.ref()));
    return s;
}
static void vectors(const char* f) {
    std::ifstream input(f);std::uint64_t a,b,ns,v,g,i,expected;std::size_t n=0;
    while(input>>a>>b>>ns>>v>>g>>i>>expected) {
        CHECK(random_at(a,b,{static_cast<RngNamespace>(ns),v,static_cast<std::uint32_t>(g)},i)==expected);++n;
    }
    CHECK(input.eof() && n==150);std::cout<<"independent_rng_vectors="<<n<<"\n";
}
static void migration(const Bytes& v1,const Bytes& v2,const Bytes& migrated,const Bytes& continued) {
    CHECK(!SimulationState::restore(v1) && !SimulationState::restore(v2));
    CHECK(!SimulationState::migrate(continued,seed));
    auto empty=SimulationState::migrate(CoordinatorState(scope).snapshot(),0);
    CHECK(empty && !empty->frontier() && empty->seed()==0 && empty->legacy_receipt_count()==0);
    CHECK(empty->snapshot()==SimulationState(scope,0).snapshot());
    auto a=SimulationState::migrate(v1,seed),b=SimulationState::migrate(v2,seed);
    CHECK(a && b && a->snapshot()==migrated && b->snapshot()==migrated);
    CHECK(a->legacy_receipt_count()==3 && a->stream_count()==0);
    CHECK(a->frontier() && *a->frontier()==(ClockKey{1,Phase::proposal,2}));
    auto diff=SimulationState::migrate(v2,seed+1);CHECK(diff && diff->digest()!=a->digest());
    const auto old_cmd=a->domain().receipt_envelope(0);CHECK(old_cmd);
    reject(*a,*old_cmd,Admission::duplicate); // retired issuer retained
    const auto x=observe(104,{2,Phase::intake,1});
    const auto y=inspect(105,{2,Phase::proposal,1});
    auto r=a->execute(x);CHECK(r.command.status==Admission::accepted && r.samples);
    CHECK((*r.samples)[0]==random_at(seed,scope,{RngNamespace::geography,1,2},0));
    CHECK((*r.samples)[1]==random_at(seed,scope,{RngNamespace::behaviour,10,1},0));
    auto resumed=SimulationState::restore(a->snapshot());CHECK(resumed);
    auto d=resumed->execute(y);CHECK(d.command.status==Admission::accepted && d.samples);
    CHECK((*d.samples)[0]==random_at(seed,scope,{RngNamespace::economy,44,3},0));
    CHECK((*d.samples)[1]==random_at(seed,scope,{RngNamespace::behaviour,10,1},1));
    CHECK(a->execute(y).samples==d.samples);
    for(auto* s:{&*a,&*resumed}) {
        for(std::uint64_t i=0;i<2;++i)CHECK(s->draw(RngNamespace::climate,world.ref())==random_at(seed,scope,{RngNamespace::climate,1,2},i));
        CHECK(s->advance_tick());CHECK(s->snapshot()==continued);
        CHECK(s->consumption(RngNamespace::behaviour,actor.ref())==2);
        reject(*s,y,Admission::duplicate);
        reject(*s,observe(106,{2,Phase::commit,1}),Admission::out_of_order);
        reject(*s,observe(105,{4,Phase::intake,1}),Admission::conflict);
        reject(*s,observe(106,{4,Phase::intake,1},ActorId{scope,9,1}),Admission::stale_identity);
        reject(*s,observe(106,{4,static_cast<Phase>(99),1}),Admission::invalid);
        const auto saved=s->snapshot();
        CHECK(!s->draw(RngNamespace::economy,world.ref()));
        CHECK(!s->draw(RngNamespace::behaviour,{EntityKind::actor,8,10,1}));
        CHECK(!s->draw(RngNamespace::behaviour,{EntityKind::actor,scope,9,1}));
        CHECK(!s->advance_clock({3,Phase::intake,1}));CHECK(s->snapshot()==saved);
    }
    CHECK(a->digest()==UINT64_C(0x4783f61e284cc5db) && a->digest()==resumed->digest());CHECK(a->domain().receipt_count()==5);
    std::cout<<"migration_bytes="<<migrated.size()<<" continuation_bytes="<<continued.size()<<" digest="<<std::hex<<a->digest()<<std::dec<<"\n";
}
static void isolation_and_clock() {
    auto a=fresh(),b=fresh();
    CHECK(!a.advance_sequence() && !a.advance_phase() && !a.advance_tick());
    auto x=a.draw(RngNamespace::geography,world.ref());CHECK(x);
    for(int i=0;i<32;++i)CHECK(a.draw(RngNamespace::climate,world.ref()));
    CHECK(b.draw(RngNamespace::geography,world.ref())==x);
    CHECK(a.draw(RngNamespace::geography,world.ref())==b.draw(RngNamespace::geography,world.ref()));
    auto w=a.allocate(EntityKind::world);CHECK(w);
    CHECK(a.draw(RngNamespace::geography,*w)==random_at(seed,scope,{RngNamespace::geography,w->value,w->generation},0));
    auto g=a.advance_generation(world.ref());CHECK(g && g->generation==3);
    CHECK(!a.draw(RngNamespace::geography,world.ref()));
    CHECK(a.draw(RngNamespace::geography,*g)==random_at(seed,scope,{RngNamespace::geography,g->value,g->generation},0));
    CHECK(a.retire(*g));CHECK(!a.draw(RngNamespace::geography,*g));
    auto restored=SimulationState::restore(a.snapshot());CHECK(restored && restored->snapshot()==a.snapshot());
    CHECK(restored->consumption(RngNamespace::geography,world.ref())==2);
    CHECK(restored->consumption(RngNamespace::geography,*g)==1);
    CHECK(b.advance_clock({0,Phase::intake,1}));CHECK(b.advance_sequence());
    CHECK(b.frontier() && *b.frontier()==(ClockKey{0,Phase::intake,2}));
    CHECK(b.advance_phase());CHECK(b.frontier() && *b.frontier()==(ClockKey{0,Phase::proposal,1}));
    CHECK(b.advance_clock({max64,Phase::snapshot,max64}));
    const auto saved=b.snapshot();
    CHECK(!b.advance_sequence() && !b.advance_phase() && !b.advance_tick());
    CHECK(!b.advance_clock({0,Phase::intake,1}));CHECK(b.snapshot()==saved);
    reject(b,observe(1,{max64,Phase::snapshot,max64}),Admission::out_of_order);
}
static void replay() {
    std::vector<Envelope> cmds;
    for(std::uint64_t i=1;i<=240;++i)cmds.push_back(i%2?observe(i,{i,Phase::commit,1}):inspect(i,{i,Phase::commit,1}));
    auto reverse=cmds;std::reverse(reverse.begin(),reverse.end());
    auto ordered=canonical_order(reverse);CHECK(ordered);
    auto a=fresh(),b=fresh();
    for(std::size_t i=0;i<cmds.size();++i) {
        auto e=decode((*ordered)[i]);CHECK(e);
        auto r1=a.execute(cmds[i]),r2=b.execute(*e);
        CHECK(r1.command.status==Admission::accepted && r2.command.status==Admission::accepted);
        CHECK(r1.command.receipt==r2.command.receipt && r1.samples==r2.samples && r1.samples);
        CHECK(a.snapshot()==b.snapshot() && a.digest()==b.digest());
        if(i%7==0) {auto s=SimulationState::restore(b.snapshot());CHECK(s);b=std::move(*s);}
        if(i%13==0)reject(b,*e,Admission::duplicate);
    }
    CHECK(a.consumption(RngNamespace::geography,world.ref())==120);
    CHECK(a.consumption(RngNamespace::economy,settlement.ref())==120);
    CHECK(a.consumption(RngNamespace::behaviour,actor.ref())==240);
    CHECK(a.digest()==UINT64_C(0x9ed16bad5aa3a04a));
    std::cout<<"paired_commands=240 reloads=35 final_digest="<<std::hex<<a.digest()<<std::dec<<"\n";
}
static void corruption(const Bytes& migrated,const Bytes& continued) {
    auto a=SimulationState::restore(continued);CHECK(a);std::size_t n=0,m=0,semantic=0;
    for(auto* bytes:{&migrated,&continued}) {
        for(std::size_t i=0;i<bytes->size();++i) {invalid(*a,Bytes(bytes->begin(),bytes->begin()+static_cast<std::ptrdiff_t>(i)),continued);++n;}
        for(std::size_t i=0;i<bytes->size();++i) {auto x=*bytes;x[i]^=1;invalid(*a,x,continued);++m;}
    }
    std::size_t p=46;const auto inner=detail::get(continued,p,4);
    const auto start=SimulationState::header_size+static_cast<std::size_t>(inner);
    auto defect=[&](std::size_t off,std::uint64_t v,unsigned size) {auto x=continued;put(x,off,v,size);seal(x);invalid(*a,x,continued);++semantic;};
    defect(4,4,2);defect(6,2,2);defect(8,8,8);defect(24,2,1);defect(25,0,1);
    defect(26,0,8);defect(34,0,8);defect(42,6,4);defect(46,1,4);defect(50,4097,4);
    defect(start,0,1);defect(start,4,1);defect(start+1,0,8);defect(start+9,3,4);
    defect(start+13,0,8);defect(start+3*21+13,1,8); // insufficient actor draws
    {auto x=continued;std::copy_n(x.begin()+static_cast<std::ptrdiff_t>(start),21,x.begin()+static_cast<std::ptrdiff_t>(start+21));seal(x);invalid(*a,x,continued);++semantic;}
    {auto x=continued;x[start-1]^=1;seal(x);invalid(*a,x,continued);++semantic;} // nested CRC
    // Individually well-formed remaining rows are insufficient for the
    // accepted command suffix if the mandatory actor stream is omitted.
    {auto x=continued;x.erase(x.begin()+static_cast<std::ptrdiff_t>(start+3*21),x.begin()+static_cast<std::ptrdiff_t>(start+4*21));put(x,50,3,4);seal(x);invalid(*a,x,continued);++semantic;}
    {auto x=continued;put(x,24,0,1);put(x,25,0,1);put(x,26,0,8);put(x,34,0,8);seal(x);invalid(*a,x,continued);++semantic;}
    // Valid foreign state and legacy state are not accepted as current load.
    auto old=a->snapshot();SimulationState alien(8,seed);CHECK(SimulationState::restore(alien.snapshot()));
    CHECK(!a->load_snapshot(alien.snapshot()) && a->snapshot()==old);
    std::cout<<"truncations="<<n<<" single_bit_mutations="<<m<<" semantic_rejections="<<semantic<<"\n";
}
static void limits() {
    // Saturated second stream: first draw must roll back as well.
    auto a=fresh();CHECK(a.draw(RngNamespace::behaviour,actor.ref()));
    auto x=a.snapshot();std::size_t p=46;auto length=detail::get(x,p,4);
    put(x,SimulationState::header_size+static_cast<std::size_t>(length)+13,max64-1,8);seal(x);
    CHECK(a.load_snapshot(x));
    CHECK(a.draw(RngNamespace::behaviour,actor.ref())==random_at(seed,scope,{RngNamespace::behaviour,10,1},max64-1));
    x=a.snapshot();CHECK(!a.draw(RngNamespace::behaviour,actor.ref()) && a.snapshot()==x);
    reject(a,observe(1,{0,Phase::intake,1}),Admission::full,true);
    CHECK(a.stream_count()==1 && a.domain().receipt_count()==0 && !a.frontier());
    CHECK(a.consumption(RngNamespace::geography,world.ref())==0);
    auto b=fresh();
    CHECK(b.draw(RngNamespace::geography,world.ref()));CHECK(b.draw(RngNamespace::climate,world.ref()));
    for(std::uint64_t i=2;i<=2048;++i) {
        EntityRef r{EntityKind::world,scope,i,1};CHECK(b.bind(r));
        CHECK(b.draw(RngNamespace::geography,r));CHECK(b.draw(RngNamespace::climate,r));
    }
    CHECK(b.stream_count()==4096);
    auto saved=b.snapshot();CHECK(!b.draw(RngNamespace::behaviour,actor.ref()) && b.snapshot()==saved);
    reject(b,observe(2,{0,Phase::intake,1}),Admission::full,true);
    CHECK(b.load_snapshot(saved) && b.snapshot()==saved);
    // Receipt capacity exhausted: even current RNG and frontier cannot move.
    auto c=fresh();
    for(std::uint64_t i=1;i<=4096;++i)CHECK(c.execute(observe(i,{i,Phase::intake,1})).command.status==Admission::accepted);
    reject(c,observe(4097,{4097,Phase::intake,1}),Admission::full);
    for(std::uint64_t i=2;i<=2048;++i) {
        EntityRef r{EntityKind::world,scope,i,1};CHECK(c.bind(r));
        CHECK(c.draw(RngNamespace::geography,r));CHECK(c.draw(RngNamespace::climate,r));
    }
    CHECK(c.stream_count()==4096);
    auto combined=c.snapshot();auto copy=SimulationState::restore(combined);
    CHECK(copy && copy->snapshot()==combined && copy->digest()==c.digest());
    std::cout<<"stream_capacity="<<b.stream_count()<<" receipt_capacity="<<c.domain().receipt_count()<<" combined_checkpoint_bytes="<<combined.size()<<" exhausted_counter_rollback=PASS\n";
}
int main(int argc,char** argv) {
    CHECK(argc==6);auto v1=hex_file(argv[1]),v2=hex_file(argv[2]),m=hex_file(argv[3]),c=hex_file(argv[4]);
    vectors(argv[5]);migration(v1,v2,m,c);isolation_and_clock();replay();corruption(m,c);limits();
    std::cout<<"FE-003 PASS checks="<<checks<<"\n";
}
