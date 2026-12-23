#pragma once
// FE-003 / A02.3, opt-in coordinator; independent of native DFWorld RNG/save.
#include "persistent_identity.h"

namespace fortress::coordinator {

// The registry is fixed and versioned by the checkpoint algorithm ID.
enum class RngNamespace : std::uint8_t { geography=1, climate=2, economy=3, behaviour=4 };
constexpr EntityKind namespace_kind(RngNamespace ns) noexcept {
    switch(ns) {
    case RngNamespace::geography: case RngNamespace::climate: return EntityKind::world;
    case RngNamespace::economy: return EntityKind::settlement;
    case RngNamespace::behaviour: return EntityKind::actor;
    }
    return EntityKind{};
}
struct StreamKey {
    RngNamespace space{};
    std::uint64_t value{};
    std::uint32_t generation{};
    friend constexpr bool operator<(StreamKey a,StreamKey b) noexcept {
        return std::tie(a.space,a.value,a.generation)<std::tie(b.space,b.value,b.generation);
    }
    EntityRef ref(Scope scope) const noexcept { return {namespace_kind(space),scope,value,generation}; }
};

// Algorithm 1: fixed SplitMix64 finalizer, unsigned modulo 2^64 arithmetic.
// Tuple fields are sequentially domain-separated; counter 0 is first draw.
constexpr std::uint64_t mix64(std::uint64_t x) noexcept {
    x=(x^(x>>30))*UINT64_C(0xbf58476d1ce4e5b9);
    x=(x^(x>>27))*UINT64_C(0x94d049bb133111eb);
    return x^(x>>31);
}
constexpr std::uint64_t random_at(std::uint64_t seed,Scope scope,StreamKey key,std::uint64_t counter) noexcept {
    auto h=mix64(seed^UINT64_C(0x46452d524e472d31));
    h=mix64(h^scope);
    h=mix64(h^static_cast<std::uint64_t>(key.space));
    h=mix64(h^key.value);
    h=mix64(h^key.generation);
    return mix64(h+UINT64_C(0x9e3779b97f4a7c15)*(counter+1));
}

struct SimulationDecision {
    Decision command;
    // Diagnostic fixture samples only on first acceptance, not on receipt retry.
    std::optional<std::array<std::uint64_t,2>> samples;
    bool rng_limited{}; // full status due to unavailable RNG, not receipt capacity.
};

class SimulationState {
    CoordinatorState domain_;
    std::uint64_t seed_;
    std::optional<ClockKey> frontier_;
    std::uint32_t legacy_receipts_{}; // count before explicit seed bootstrap
    using Streams=std::map<StreamKey,std::uint64_t>;
    Streams streams_;

    static StreamKey key(RngNamespace ns,EntityRef r) noexcept { return {ns,r.value,r.generation}; }
    static RngNamespace target_namespace(const Envelope& e) noexcept {
        return target(e).kind==EntityKind::world?RngNamespace::geography:RngNamespace::economy;
    }
    static std::optional<std::uint64_t> consume(Streams& streams,std::uint64_t seed,Scope scope,StreamKey k) {
        auto pos=streams.find(k);
        if(pos==streams.end()) {
            if(streams.size()>=stream_capacity) return std::nullopt;
            pos=streams.emplace(k,0).first;
        }
        if(pos->second==std::numeric_limits<std::uint64_t>::max()) return std::nullopt;
        auto value=random_at(seed,scope,k,pos->second);
        ++pos->second;
        return value;
    }
    // All post-bootstrap accepted command draws must be represented. Explicit
    // standalone draws may make the counters larger; retired keys are retained.
    bool consistent_history() const {
        if(legacy_receipts_>domain_.receipt_count()) return false;
        auto last=domain_.latest_receipt_clock();
        if(last && (!frontier_ || *frontier_<*last)) return false;
        Streams required;
        for(std::size_t i=legacy_receipts_;i<domain_.receipt_count();++i) {
            const auto e=domain_.receipt_envelope(i);
            if(!e) return false;
            ++required[key(target_namespace(*e),target(*e))];
            ++required[key(RngNamespace::behaviour,e->issuer.ref())];
        }
        for(const auto& row:required) {
            auto found=streams_.find(row.first);
            if(found==streams_.end() || found->second<row.second) return false;
        }
        return true;
    }
public:
    static constexpr std::size_t stream_capacity=4096;
    static constexpr std::size_t header_size=54,stream_size=21,crc_size=4;
    static constexpr std::size_t checkpoint_max=header_size+CoordinatorState::checkpoint_max+
        stream_capacity*stream_size+crc_size;
    SimulationState(Scope scope,std::uint64_t seed):domain_(scope),seed_(seed) {}
    Scope scope() const noexcept { return domain_.scope(); }
    std::uint64_t seed() const noexcept { return seed_; }
    std::optional<ClockKey> frontier() const noexcept { return frontier_; }
    std::uint32_t legacy_receipt_count() const noexcept { return legacy_receipts_; }
    std::size_t stream_count() const noexcept { return streams_.size(); }
    const CoordinatorState& domain() const noexcept { return domain_; }
    bool bind(EntityRef r) { return domain_.bind(r); }
    std::optional<EntityRef> allocate(EntityKind k) { return domain_.allocate(k); }
    std::optional<EntityRef> advance_generation(EntityRef r) { return domain_.advance_generation(r); }
    bool retire(EntityRef r) { return domain_.retire(r); }
    bool set_reference(LiveReference r) { return domain_.set_reference(r); }
    bool remove_reference(EntityRef r,ReferenceSlot s) { return domain_.remove_reference(r,s); }

    // A committed clock key is a strict lower bound for all future new
    // commands. Gaps are explicit; no implicit time advance on a rejection.
    bool advance_clock(ClockKey next) noexcept {
        if(!next.valid() || (frontier_ && !(*frontier_<next))) return false;
        frontier_=next; return true;
    }
    bool advance_sequence() noexcept {
        if(!frontier_) return false;
        const auto n=frontier_->next_sequence();return n && advance_clock(*n);
    }
    bool advance_phase() noexcept {
        if(!frontier_ || frontier_->phase==Phase::snapshot) return false;
        return advance_clock({frontier_->tick,static_cast<Phase>(static_cast<unsigned>(frontier_->phase)+1),1});
    }
    bool advance_tick() noexcept {
        if(!frontier_) return false;
        const auto n=frontier_->next_tick();return n && advance_clock(*n);
    }

    std::uint64_t consumption(RngNamespace ns,EntityRef r) const noexcept {
        if(r.scope!=scope() || namespace_kind(ns)!=r.kind || !r.valid()) return 0;
        const auto it=streams_.find(key(ns,r));return it==streams_.end()?0:it->second;
    }
    // Explicit draws are permitted only for live current entities. They do
    // not advance time and must be replayed as ordered calls by the caller.
    std::optional<std::uint64_t> draw(RngNamespace ns,EntityRef r) {
        if(domain_.validate(r,namespace_kind(ns))!=RefStatus::current) return std::nullopt;
        return consume(streams_,seed_,scope(),key(ns,r));
    }

    SimulationDecision execute(const Envelope& e) {
        // Isolated candidate ensures atomically published ledger, RNG and
        // clock, even when the second stream fails or allocation throws.
        auto next_domain=domain_;
        auto decision=next_domain.admit(e);
        if(decision.status!=Admission::accepted) return {decision,std::nullopt,false};
        if(frontier_ && !(*frontier_<e.clock)) return {{Admission::out_of_order,std::nullopt},std::nullopt,false};
        auto next_streams=streams_;
        const auto a=consume(next_streams,seed_,scope(),key(target_namespace(e),target(e)));
        const auto b=a?consume(next_streams,seed_,scope(),key(RngNamespace::behaviour,e.issuer.ref())):std::nullopt;
        if(!a || !b) return {{Admission::full,std::nullopt},std::nullopt,true};
        static_assert(std::is_nothrow_move_assignable_v<CoordinatorState> &&
                      std::is_nothrow_move_assignable_v<Streams>,"publication must not throw");
        domain_=std::move(next_domain);streams_=std::move(next_streams);frontier_=e.clock;
        return {decision,std::array<std::uint64_t,2>{*a,*b},false};
    }

    // FES3 wraps the exact canonical FES2 authority. Old checkpoints lack
    // time beyond receipts and RNG history, so migration requires a seed.
    static std::optional<SimulationState> migrate(const std::vector<std::uint8_t>& legacy,std::uint64_t seed) {
        auto old=CoordinatorState::restore(legacy);
        if(!old) return std::nullopt;
        SimulationState c(old->scope(),seed);
        c.legacy_receipts_=static_cast<std::uint32_t>(old->receipt_count());
        c.frontier_=old->latest_receipt_clock();c.domain_=std::move(*old);
        return c;
    }
    std::vector<std::uint8_t> snapshot() const {
        auto inner=domain_.snapshot();
        std::vector<std::uint8_t> b(header_size+inner.size()+stream_size*streams_.size()+crc_size);
        std::size_t p=0;
        for(auto c:std::array<std::uint8_t,4>{'F','E','S','3'}) b[p++]=c;
        detail::put(b,p,3,2);detail::put(b,p,1,2); // version, RNG algorithm
        detail::put(b,p,scope(),8);detail::put(b,p,seed_,8);
        detail::put(b,p,frontier_?1:0,1);detail::put(b,p,frontier_?static_cast<unsigned>(frontier_->phase):0,1);
        detail::put(b,p,frontier_?frontier_->tick:0,8);detail::put(b,p,frontier_?frontier_->sequence:0,8);
        detail::put(b,p,legacy_receipts_,4);detail::put(b,p,inner.size(),4);detail::put(b,p,streams_.size(),4);
        std::copy(inner.begin(),inner.end(),b.begin()+static_cast<std::ptrdiff_t>(p));p+=inner.size();
        for(const auto& row:streams_) {
            detail::put(b,p,static_cast<unsigned>(row.first.space),1);detail::put(b,p,row.first.value,8);
            detail::put(b,p,row.first.generation,4);detail::put(b,p,row.second,8);
        }
        detail::put(b,p,persistence_detail::crc32(b,b.size()-crc_size),4);
        return b;
    }
    std::uint64_t digest() const {
        std::uint64_t h=UINT64_C(14695981039346656037);
        for(auto b:snapshot()) {h^=b;h*=UINT64_C(1099511628211);}
        return h;
    }
    static std::optional<SimulationState> restore(const std::vector<std::uint8_t>& b) {
        if(b.size()<header_size+crc_size || b.size()>checkpoint_max ||
           b[0]!='F'||b[1]!='E'||b[2]!='S'||b[3]!='3') return std::nullopt;
        std::size_t p=4;
        if(detail::get(b,p,2)!=3 || detail::get(b,p,2)!=1) return std::nullopt;
        const auto scope=detail::get(b,p,8), seed=detail::get(b,p,8);
        const auto present=detail::get(b,p,1),phase=detail::get(b,p,1);
        const auto tick=detail::get(b,p,8),seq=detail::get(b,p,8);
        const auto legacy=detail::get(b,p,4),inner_len=detail::get(b,p,4),count=detail::get(b,p,4);
        ClockKey clock{tick,static_cast<Phase>(phase),seq};
        if(!scope || present>1 || (present?!clock.valid():(phase||tick||seq)) ||
           legacy>ReceiptLog::capacity || inner_len<CoordinatorState::header_size ||
           inner_len>CoordinatorState::checkpoint_max || count>stream_capacity ||
           b.size()!=header_size+inner_len+count*stream_size+crc_size) return std::nullopt;
        auto crc_pos=b.size()-crc_size;
        if(detail::get(b,crc_pos,4)!=persistence_detail::crc32(b,b.size()-crc_size)) return std::nullopt;
        const std::vector<std::uint8_t> inner(b.begin()+static_cast<std::ptrdiff_t>(p),
            b.begin()+static_cast<std::ptrdiff_t>(p+inner_len));p+=inner_len;
        auto authority=CoordinatorState::restore(inner);
        // FES3 has exactly one nested encoding, not an alternate FES1 form.
        if(!authority || authority->scope()!=scope || authority->snapshot()!=inner) return std::nullopt;
        SimulationState c(scope,seed);
        c.domain_=std::move(*authority);c.legacy_receipts_=static_cast<std::uint32_t>(legacy);
        if(present)c.frontier_=clock;
        std::optional<StreamKey> prev;
        for(std::uint64_t i=0;i<count;++i) {
            const auto ns=static_cast<RngNamespace>(detail::get(b,p,1));const auto value=detail::get(b,p,8);
            const auto gen=static_cast<std::uint32_t>(detail::get(b,p,4));const auto used=detail::get(b,p,8);
            const StreamKey k{ns,value,gen};
            if(!used || (prev && !(*prev<k)) || !c.domain_.issued(k.ref(scope))) return std::nullopt;
            c.streams_.emplace(k,used);prev=k;
        }
        if(!c.consistent_history()) return std::nullopt;
        return c;
    }
    bool load_snapshot(const std::vector<std::uint8_t>& b) {
        auto c=restore(b);
        if(!c || c->scope()!=scope()) return false;
        static_assert(std::is_nothrow_move_assignable_v<SimulationState>,"publication must not throw");
        *this=std::move(*c);return true;
    }
};
} // namespace fortress::coordinator
