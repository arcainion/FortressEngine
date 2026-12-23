#pragma once
// FE-001 / A02.1: opt-in internal command foundation, not a DFWorld API.
// No code in the production simulation includes this header.
#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <map>
#include <optional>
#include <stdexcept>
#include <tuple>
#include <variant>
#include <vector>

namespace fortress::coordinator {

using Scope = std::uint64_t;
enum class EntityKind : std::uint8_t { world=1, settlement=2, actor=3 };
constexpr bool valid_kind(EntityKind k) noexcept {
    return k==EntityKind::world || k==EntityKind::settlement || k==EntityKind::actor;
}
struct EntityRef {
    EntityKind kind{};
    Scope scope{};
    std::uint64_t value{};
    std::uint32_t generation{};
    constexpr bool valid() const noexcept {
        return valid_kind(kind) && scope!=0 && value!=0 && generation!=0;
    }
};
template<EntityKind Kind>
struct Id {
    static_assert(valid_kind(Kind), "unsupported identity kind");
    Scope scope{};
    std::uint64_t value{};
    std::uint32_t generation{};
    constexpr EntityRef ref() const noexcept { return {Kind,scope,value,generation}; }
    constexpr bool valid() const noexcept { return ref().valid(); }
    static constexpr std::optional<Id> from(EntityRef r) noexcept {
        if (!r.valid() || r.kind!=Kind) return std::nullopt;
        return Id{r.scope,r.value,r.generation};
    }
};
using WorldId=Id<EntityKind::world>;
using SettlementId=Id<EntityKind::settlement>;
using ActorId=Id<EntityKind::actor>;

// Minimal in-memory authority for this slice. Retired values cannot be rebound;
// changing a live generation invalidates stale references. FE-002 wraps
// this authority with persistent first-generation and tombstone validation.
class ActiveIdentities {
    friend class CoordinatorState;
    struct Binding { std::uint32_t first_generation; std::uint32_t generation; bool active; };
    Scope scope_;
    std::map<std::pair<EntityKind,std::uint64_t>,Binding> bindings_;
public:
    explicit ActiveIdentities(Scope scope):scope_(scope) {
        if (!scope) throw std::invalid_argument("zero identity scope");
    }
    Scope scope() const noexcept { return scope_; }
    bool bind(EntityRef r) {
        if (!r.valid() || r.scope!=scope_) return false;
        return bindings_.emplace(std::make_pair(r.kind,r.value),Binding{r.generation,r.generation,true}).second;
    }
    bool current(EntityRef r) const {
        if (!r.valid() || r.scope!=scope_) return false;
        const auto it=bindings_.find({r.kind,r.value});
        return it!=bindings_.end() && it->second.active && it->second.generation==r.generation;
    }
    std::optional<EntityRef> advance_generation(EntityRef r) {
        if (!current(r) || r.generation==std::numeric_limits<std::uint32_t>::max()) return std::nullopt;
        ++r.generation;
        bindings_.find({r.kind,r.value})->second.generation=r.generation;
        return r;
    }
    bool retire(EntityRef r) {
        if (!current(r)) return false;
        bindings_.find({r.kind,r.value})->second.active=false;
        return true;
    }
};

enum class Phase : std::uint8_t { intake=1, proposal=2, arbitration=3, validation=4, commit=5, observation=6, snapshot=7 };
constexpr bool valid_phase(Phase p) noexcept {
    return p>=Phase::intake && p<=Phase::snapshot;
}
struct ClockKey {
    std::uint64_t tick{}; // tick zero is valid
    Phase phase{};
    std::uint64_t sequence{}; // sequence zero is reserved
    constexpr bool valid() const noexcept { return valid_phase(phase) && sequence!=0; }
    friend constexpr bool operator<(ClockKey a,ClockKey b) noexcept {
        return std::tie(a.tick,a.phase,a.sequence)<std::tie(b.tick,b.phase,b.sequence);
    }
    friend constexpr bool operator==(ClockKey a,ClockKey b) noexcept {
        return a.tick==b.tick && a.phase==b.phase && a.sequence==b.sequence;
    }
    constexpr std::optional<ClockKey> next_sequence() const noexcept {
        if (!valid() || sequence==std::numeric_limits<std::uint64_t>::max()) return std::nullopt;
        return ClockKey{tick,phase,sequence+1};
    }
    // Explicit next epoch. Never wraps or silently advances a phase.
    constexpr std::optional<ClockKey> next_tick(Phase first=Phase::intake) const noexcept {
        if (!valid() || !valid_phase(first) || tick==std::numeric_limits<std::uint64_t>::max()) return std::nullopt;
        return ClockKey{tick+1,first,1};
    }
};

// A command request ID is a separate, non-reusable scope/value namespace.
// It has no entity generation and cannot implicitly convert to an entity ID.
struct RequestId {
    Scope scope{};
    std::uint64_t value{};
    constexpr bool valid() const noexcept { return scope!=0 && value!=0; }
    friend constexpr bool operator==(RequestId a,RequestId b) noexcept { return a.scope==b.scope && a.value==b.value; }
};
struct ObserveWorld { WorldId target; };
struct InspectSettlement { SettlementId target; std::uint32_t marker; };
using Payload=std::variant<ObserveWorld,InspectSettlement>;
struct Envelope {
    RequestId request;
    ClockKey clock;
    ActorId issuer;
    Payload payload;
};
inline EntityRef target(const Envelope& e) noexcept {
    return std::visit([](const auto& p){ return p.target.ref(); },e.payload);
}
// No game effects in FE-001: these two payload variants are contract fixtures.
inline bool valid(const Envelope& e) noexcept {
    const auto t=target(e);
    return e.request.valid() && e.clock.valid() && e.issuer.valid() && t.valid() &&
        e.issuer.scope==e.request.scope && t.scope==e.request.scope;
}

// V1 envelope: 87 bytes, little-endian, no padding or host-layout copying.
// FEC1 / u16 version / u8 payload tag / u8 reserved / scope / request value /
// tick / phase / sequence / issuer ref / target ref / u32 marker.
// Entity ref = kind:u8, scope:u64, value:u64, generation:u32.
inline constexpr std::size_t envelope_size=87;
using Wire=std::array<std::uint8_t,envelope_size>;
namespace detail {
template<class Buffer> void put(Buffer& b,std::size_t& p,std::uint64_t value,unsigned n) noexcept {
    for (unsigned i=0;i<n;++i) { b[p++]=static_cast<std::uint8_t>(value&0xffu); value>>=8; }
}
template<class Buffer> std::uint64_t get(const Buffer& b,std::size_t& p,unsigned n) noexcept {
    std::uint64_t value=0;
    for (unsigned i=0;i<n;++i) value|=std::uint64_t(b[p++])<<(8u*i);
    return value;
}
inline void put_ref(Wire& b,std::size_t& p,EntityRef r) noexcept {
    put(b,p,static_cast<std::uint8_t>(r.kind),1);put(b,p,r.scope,8);put(b,p,r.value,8);put(b,p,r.generation,4);
}
inline EntityRef get_ref(const Wire& b,std::size_t& p) noexcept {
    const auto kind=static_cast<EntityKind>(get(b,p,1));
    const auto scope=get(b,p,8),value=get(b,p,8);
    return {kind,scope,value,static_cast<std::uint32_t>(get(b,p,4))};
}
}
inline std::optional<Wire> encode(const Envelope& e) noexcept {
    if (!valid(e)) return std::nullopt;
    Wire b{}; std::size_t p=0;
    for (auto c:std::array<std::uint8_t,4>{'F','E','C','1'}) b[p++]=c;
    detail::put(b,p,1,2);
    const auto* inspect=std::get_if<InspectSettlement>(&e.payload);
    detail::put(b,p,inspect?2:1,1);detail::put(b,p,0,1);
    detail::put(b,p,e.request.scope,8);detail::put(b,p,e.request.value,8);
    detail::put(b,p,e.clock.tick,8);detail::put(b,p,static_cast<std::uint8_t>(e.clock.phase),1);detail::put(b,p,e.clock.sequence,8);
    detail::put_ref(b,p,e.issuer.ref());detail::put_ref(b,p,target(e));
    detail::put(b,p,inspect?inspect->marker:0,4);
    return b;
}
inline std::optional<Envelope> decode(const Wire& b) noexcept {
    if (b[0]!='F'||b[1]!='E'||b[2]!='C'||b[3]!='1') return std::nullopt;
    std::size_t p=4;
    if (detail::get(b,p,2)!=1) return std::nullopt;
    const auto tag=detail::get(b,p,1);
    if ((tag!=1 && tag!=2) || detail::get(b,p,1)!=0) return std::nullopt;
    RequestId request{detail::get(b,p,8),detail::get(b,p,8)};
    ClockKey clock{detail::get(b,p,8),static_cast<Phase>(detail::get(b,p,1)),detail::get(b,p,8)};
    const auto issuer=ActorId::from(detail::get_ref(b,p));
    const auto ref=detail::get_ref(b,p);
    const auto marker=static_cast<std::uint32_t>(detail::get(b,p,4));
    if (!issuer) return std::nullopt;
    Payload payload;
    if (tag==1) {
        auto id=WorldId::from(ref);
        if (!id || marker!=0) return std::nullopt;
        payload=ObserveWorld{*id};
    } else {
        auto id=SettlementId::from(ref);
        if (!id) return std::nullopt;
        payload=InspectSettlement{*id,marker};
    }
    Envelope e{request,clock,*issuer,payload};
    if (!valid(e)) return std::nullopt;
    return e;
}

// Order valid envelopes by numeric logical key, then request scope/value,
// then complete wire bytes for a deterministic total tie-break. This is
// ordering only; admission still rejects conflicts and reused clock keys.
inline constexpr std::size_t command_batch_capacity=4096;
inline std::optional<std::vector<Wire>> canonical_order(const std::vector<Envelope>& input) {
    if (input.size()>command_batch_capacity) return std::nullopt;
    struct Ordered { ClockKey clock; RequestId request; Wire wire; };
    std::vector<Ordered> staged; staged.reserve(input.size());
    for (const auto& e:input) {
        auto wire=encode(e);
        if (!wire) return std::nullopt;
        staged.push_back({e.clock,e.request,*wire});
    }
    std::sort(staged.begin(),staged.end(),[](const Ordered& a,const Ordered& b) {
        return std::tie(a.clock,a.request.scope,a.request.value,a.wire)<
               std::tie(b.clock,b.request.scope,b.request.value,b.wire);
    });
    std::vector<Wire> result;result.reserve(staged.size());
    for (const auto& x:staged) result.push_back(x.wire);
    return result;
}

struct Receipt {
    RequestId request;
    ClockKey clock;
    std::uint32_t ordinal;
    friend constexpr bool operator==(const Receipt& a,const Receipt& b) noexcept {
        return a.request==b.request && a.clock==b.clock && a.ordinal==b.ordinal;
    }
};
enum class Admission { accepted, duplicate, conflict, invalid, stale_identity, out_of_order, full };
struct Decision { Admission status; std::optional<Receipt> receipt; };

// Bounded single-writer in-memory receipt log, independent of native saves.
// No mutation until all checks pass. Duplicate lookup precedes current identity
// and time checks: a committed request retry always returns the original receipt.
class ReceiptLog {
    friend class CoordinatorState;
    struct Entry { Wire wire; Receipt receipt; };
    Scope scope_;
    std::vector<Entry> records_;
    auto find(RequestId r) const {
        return std::find_if(records_.begin(),records_.end(),[r](const Entry& x){return x.receipt.request==r;});
    }
    bool append(const Wire& w,const Envelope& e) {
        if (records_.size()>=capacity || find(e.request)!=records_.end() ||
            (!records_.empty() && !(records_.back().receipt.clock<e.clock))) return false;
        // Entry is a value type; vector append is strongly exception-safe.
        records_.push_back({w,{e.request,e.clock,static_cast<std::uint32_t>(records_.size()+1)}});
        return true;
    }
public:
    static constexpr std::size_t capacity=command_batch_capacity;
    static constexpr std::size_t snapshot_header_size=20;
    explicit ReceiptLog(Scope scope):scope_(scope) {
        if (!scope) throw std::invalid_argument("zero receipt scope");
    }
    std::size_t size() const noexcept { return records_.size(); }
    Decision admit(const Envelope& e,const ActiveIdentities& authority) {
        const auto w=encode(e);
        if (!w || e.request.scope!=scope_ || authority.scope()!=scope_) return {Admission::invalid,std::nullopt};
        const auto prior=find(e.request);
        if (prior!=records_.end()) {
            if (prior->wire==*w) return {Admission::duplicate,prior->receipt};
            return {Admission::conflict,std::nullopt};
        }
        if (!authority.current(e.issuer.ref()) || !authority.current(target(e))) return {Admission::stale_identity,std::nullopt};
        if (!records_.empty() && !(records_.back().receipt.clock<e.clock)) return {Admission::out_of_order,std::nullopt};
        if (records_.size()>=capacity) return {Admission::full,std::nullopt};
        if (!append(*w,e)) return {Admission::invalid,std::nullopt};
        return {Admission::accepted,records_.back().receipt};
    }
    // FEL1 / u16 version / u16 reserved / scope:u64 / count:u32 /
    // exactly count V1 envelopes in strict committed clock order.
    std::vector<std::uint8_t> snapshot() const {
        std::vector<std::uint8_t> b(snapshot_header_size+records_.size()*envelope_size);
        std::size_t p=0;
        for (auto c:std::array<std::uint8_t,4>{'F','E','L','1'}) b[p++]=c;
        detail::put(b,p,1,2);detail::put(b,p,0,2);detail::put(b,p,scope_,8);detail::put(b,p,records_.size(),4);
        for (const auto& e:records_) {
            std::copy(e.wire.begin(),e.wire.end(),b.begin()+static_cast<std::ptrdiff_t>(p));p+=envelope_size;
        }
        return b;
    }
    // Structural restore only. Historical refs may now be retired; callers
    // must restore the actual identity authority separately (FE-002 checkpoint).
    // No checksum/authentication here; arbitrary well-formed edits are not detected.
    static std::optional<ReceiptLog> restore(const std::vector<std::uint8_t>& b) {
        if (b.size()<snapshot_header_size || b[0]!='F'||b[1]!='E'||b[2]!='L'||b[3]!='1') return std::nullopt;
        std::size_t p=4;
        if (detail::get(b,p,2)!=1 || detail::get(b,p,2)!=0) return std::nullopt;
        const auto scope=detail::get(b,p,8),count=detail::get(b,p,4);
        if (!scope || count>capacity || b.size()!=snapshot_header_size+count*envelope_size) return std::nullopt;
        ReceiptLog log(scope);
        log.records_.reserve(static_cast<std::size_t>(count));
        for (std::uint64_t i=0;i<count;++i) {
            Wire w{};std::copy_n(b.begin()+static_cast<std::ptrdiff_t>(p),envelope_size,w.begin());p+=envelope_size;
            auto e=decode(w);
            if (!e || e->request.scope!=scope || !log.append(w,*e)) return std::nullopt;
        }
        return log;
    }
};
} // namespace fortress::coordinator
