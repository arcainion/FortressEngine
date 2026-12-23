#pragma once
// FE-002 / A02.2: independent persistent coordinator contract.
// Not included by engine.cpp, no changes to the legacy save format/C ABI.
#include "canonical_command.h"
#include <type_traits>
#include <utility>

namespace fortress::coordinator {

struct DomainSchema {
    EntityKind kind;
    std::uint16_t version;
};
inline constexpr std::array<DomainSchema,3> domain_schemas{{
    {EntityKind::world,1},{EntityKind::settlement,1},{EntityKind::actor,1}
}};
constexpr const DomainSchema* domain_schema(EntityKind kind) noexcept {
    for (const auto& s:domain_schemas) if (s.kind==kind) return &s;
    return nullptr;
}
enum class ReferenceSlot : std::uint8_t { settlement_world=1, actor_home=2 };
struct SlotSchema {
    ReferenceSlot slot;
    EntityKind owner;
    EntityKind target;
    std::uint16_t version;
};
inline constexpr std::array<SlotSchema,2> slot_schemas{{
    {ReferenceSlot::settlement_world,EntityKind::settlement,EntityKind::world,1},
    {ReferenceSlot::actor_home,EntityKind::actor,EntityKind::settlement,1}
}};
constexpr const SlotSchema* slot_schema(ReferenceSlot slot) noexcept {
    for (const auto& s:slot_schemas) if (s.slot==slot) return &s;
    return nullptr;
}
struct LiveReference {
    EntityRef owner;
    ReferenceSlot slot;
    EntityRef target;
};
enum class RefStatus { current, invalid, wrong_scope, wrong_kind, unknown, retired, stale };
namespace persistence_detail {
using RefKey=std::tuple<EntityKind,std::uint64_t,ReferenceSlot>;
inline RefKey key(const LiveReference& r) noexcept {
    return {r.owner.kind,r.owner.value,r.slot};
}
inline bool same_key(EntityRef a,EntityRef b) noexcept {
    return a.kind==b.kind && a.scope==b.scope && a.value==b.value;
}
inline void write_ref(std::vector<std::uint8_t>& b,std::size_t& p,EntityRef r) noexcept {
    detail::put(b,p,static_cast<std::uint8_t>(r.kind),1);
    detail::put(b,p,r.scope,8);detail::put(b,p,r.value,8);detail::put(b,p,r.generation,4);
}
inline EntityRef read_ref(const std::vector<std::uint8_t>& b,std::size_t& p) noexcept {
    const auto k=static_cast<EntityKind>(detail::get(b,p,1));
    const auto scope=detail::get(b,p,8),value=detail::get(b,p,8);
    return {k,scope,value,static_cast<std::uint32_t>(detail::get(b,p,4))};
}
// IEEE CRC-32 (accidental corruption detection only, not authentication).
inline std::uint32_t crc32(const std::vector<std::uint8_t>& b,std::size_t end) noexcept {
    std::uint32_t c=0xffffffffu;
    for (std::size_t i=0;i<end;++i) {
        c^=b[i];
        for(unsigned bit=0;bit<8;++bit) c=(c>>1)^(0xedb88320u & (0u-(c&1u)));
    }
    return c^0xffffffffu;
}
} // namespace persistence_detail

// The state owns scope, authority, live references and FE-001 receipt history.
// Single writer. No automatic repair of stale/dangling live references.
// Historical receipt references may be stale/retired but must denote a
// generation actually issued by this authority (inclusive first/current range).
class CoordinatorState {
    ActiveIdentities identities_;
    ReceiptLog receipts_;
    std::map<persistence_detail::RefKey,LiveReference> refs_;
    bool referenced(EntityRef r) const noexcept {
        for(const auto& x:refs_)
            if(persistence_detail::same_key(x.second.owner,r) ||
               persistence_detail::same_key(x.second.target,r)) return true;
        return false;
    }
    bool historical(EntityRef r) const noexcept {
        if (!r.valid() || r.scope!=scope()) return false;
        const auto it=identities_.bindings_.find({r.kind,r.value});
        return it!=identities_.bindings_.end() &&
            r.generation>=it->second.first_generation && r.generation<=it->second.generation;
    }
public:
    static constexpr std::size_t identity_capacity=4096;
    static constexpr std::size_t reference_capacity=4096;
    static constexpr std::size_t header_size=28;
    static constexpr std::size_t crc_size=4;
    static constexpr std::size_t identity_v1_size=18,identity_v2_size=20;
    static constexpr std::size_t reference_v1_size=43,reference_v2_size=45;
    static constexpr std::size_t receipt_max=ReceiptLog::snapshot_header_size+ReceiptLog::capacity*envelope_size;
    static constexpr std::size_t checkpoint_max=header_size+identity_capacity*identity_v2_size+
        reference_capacity*reference_v2_size+receipt_max+crc_size;
    explicit CoordinatorState(Scope scope):identities_(scope),receipts_(scope) {}
    Scope scope() const noexcept { return identities_.scope(); }
    std::size_t identity_count() const noexcept { return identities_.bindings_.size(); }
    std::size_t reference_count() const noexcept { return refs_.size(); }
    std::size_t receipt_count() const noexcept { return receipts_.size(); }
    // Read-only history access for higher-level deterministic replay contracts.
    bool issued(EntityRef r) const noexcept { return historical(r); }
    std::optional<ClockKey> latest_receipt_clock() const noexcept {
        if(receipts_.records_.empty()) return std::nullopt;
        return receipts_.records_.back().receipt.clock;
    }
    std::optional<Envelope> receipt_envelope(std::size_t ordinal_zero_based) const noexcept {
        if(ordinal_zero_based>=receipts_.records_.size()) return std::nullopt;
        return decode(receipts_.records_[ordinal_zero_based].wire);
    }
    RefStatus validate(EntityRef r,EntityKind expected) const noexcept {
        if(!r.valid() || !domain_schema(expected)) return RefStatus::invalid;
        if(r.scope!=scope()) return RefStatus::wrong_scope;
        if(r.kind!=expected) return RefStatus::wrong_kind;
        const auto it=identities_.bindings_.find({r.kind,r.value});
        if(it==identities_.bindings_.end()) return RefStatus::unknown;
        if(!it->second.active) return RefStatus::retired;
        if(r.generation!=it->second.generation) return RefStatus::stale;
        return RefStatus::current;
    }
    bool bind(EntityRef r) {
        return identity_count()<identity_capacity && domain_schema(r.kind) && identities_.bind(r);
    }
    // High-water is derived from all bindings, including tombstones; never
    // reuse a value, even after restoration. Explicit binds may seed IDs.
    std::optional<EntityRef> allocate(EntityKind k) {
        if(!domain_schema(k) || identity_count()>=identity_capacity) return std::nullopt;
        std::uint64_t largest=0;
        for(const auto& b:identities_.bindings_) if(b.first.first==k) largest=b.first.second;
        if(largest==std::numeric_limits<std::uint64_t>::max()) return std::nullopt;
        EntityRef r{k,scope(),largest+1,1};
        if(!bind(r)) return std::nullopt;
        return r;
    }
    // Reject rather than implicitly rewrite live graph edges.
    std::optional<EntityRef> advance_generation(EntityRef r) {
        if(referenced(r)) return std::nullopt;
        return identities_.advance_generation(r);
    }
    bool retire(EntityRef r) {
        return !referenced(r) && identities_.retire(r);
    }
    bool set_reference(LiveReference r) {
        const auto* s=slot_schema(r.slot);
        if(!s || validate(r.owner,s->owner)!=RefStatus::current ||
           validate(r.target,s->target)!=RefStatus::current) return false;
        const auto key=persistence_detail::key(r);
        const auto it=refs_.find(key);
        if(it!=refs_.end()) { it->second=r; return true; }
        if(refs_.size()>=reference_capacity) return false;
        return refs_.emplace(key,r).second;
    }
    bool remove_reference(EntityRef owner,ReferenceSlot slot) {
        const auto* s=slot_schema(slot);
        if(!s || validate(owner,s->owner)!=RefStatus::current) return false;
        return refs_.erase({owner.kind,owner.value,slot})==1;
    }
    std::optional<LiveReference> reference(EntityRef owner,ReferenceSlot slot) const {
        const auto* s=slot_schema(slot);
        if(!s || validate(owner,s->owner)!=RefStatus::current) return std::nullopt;
        const auto it=refs_.find({owner.kind,owner.value,slot});
        if(it==refs_.end()) return std::nullopt;
        return it->second;
    }
    Decision admit(const Envelope& e) { return receipts_.admit(e,identities_); }
    std::vector<std::uint8_t> receipt_snapshot() const { return receipts_.snapshot(); }

    // FES2 header, ordered typed identities, ordered typed live refs, exact
    // embedded FEL1 bytes, CRC32. New writes always use V2. The explicit V1
    // migration input is documented; FE-001 standalone FEL1 is not a checkpoint.
    std::vector<std::uint8_t> snapshot() const {
        const auto receipts=receipts_.snapshot();
        std::vector<std::uint8_t> b(header_size+identity_count()*identity_v2_size+
            reference_count()*reference_v2_size+receipts.size()+crc_size);
        std::size_t p=0;
        for(auto c:std::array<std::uint8_t,4>{'F','E','S','2'}) b[p++]=c;
        detail::put(b,p,2,2);detail::put(b,p,0,2);detail::put(b,p,scope(),8);
        detail::put(b,p,identity_count(),4);detail::put(b,p,reference_count(),4);detail::put(b,p,receipts.size(),4);
        for(const auto& x:identities_.bindings_) {
            detail::put(b,p,static_cast<std::uint8_t>(x.first.first),1);
            detail::put(b,p,x.second.active?1:2,1);
            detail::put(b,p,domain_schema(x.first.first)->version,2);
            detail::put(b,p,x.first.second,8);
            detail::put(b,p,x.second.first_generation,4);detail::put(b,p,x.second.generation,4);
        }
        for(const auto& x:refs_) {
            const auto& r=x.second;
            persistence_detail::write_ref(b,p,r.owner);
            detail::put(b,p,static_cast<std::uint8_t>(r.slot),1);
            detail::put(b,p,slot_schema(r.slot)->version,2);
            persistence_detail::write_ref(b,p,r.target);
        }
        std::copy(receipts.begin(),receipts.end(),b.begin()+static_cast<std::ptrdiff_t>(p));p+=receipts.size();
        detail::put(b,p,persistence_detail::crc32(b,b.size()-crc_size),4);
        return b;
    }
    static std::optional<CoordinatorState> restore(const std::vector<std::uint8_t>& b) {
        if(b.size()<header_size+ReceiptLog::snapshot_header_size+crc_size || b.size()>checkpoint_max ||
           b[0]!='F'||b[1]!='E'||b[2]!='S'||(b[3]!='1'&&b[3]!='2')) return std::nullopt;
        std::size_t p=4;
        const auto v=detail::get(b,p,2);
        if((v!=1&&v!=2)||b[3]!=static_cast<std::uint8_t>('0'+v)||detail::get(b,p,2)!=0) return std::nullopt;
        const auto scope=detail::get(b,p,8), ni=detail::get(b,p,4), nr=detail::get(b,p,4), rl=detail::get(b,p,4);
        if(!scope || ni>identity_capacity || nr>reference_capacity || rl<ReceiptLog::snapshot_header_size || rl>receipt_max) return std::nullopt;
        const auto is=v==1?identity_v1_size:identity_v2_size;
        const auto rs=v==1?reference_v1_size:reference_v2_size;
        if(b.size()!=header_size+ni*is+nr*rs+rl+crc_size) return std::nullopt;
        auto crc_pos=b.size()-crc_size;
        const auto expected=detail::get(b,crc_pos,4);
        if(expected!=persistence_detail::crc32(b,b.size()-crc_size)) return std::nullopt;
        CoordinatorState candidate(scope);
        std::optional<std::pair<EntityKind,std::uint64_t>> prev;
        for(std::uint64_t i=0;i<ni;++i) {
            const auto kind=static_cast<EntityKind>(detail::get(b,p,1));
            const auto state=detail::get(b,p,1);
            const auto version=v==1?1u:detail::get(b,p,2);
            const auto value=detail::get(b,p,8);
            const auto first=static_cast<std::uint32_t>(detail::get(b,p,4)), gen=static_cast<std::uint32_t>(detail::get(b,p,4));
            const auto* schema=domain_schema(kind);
            const auto key=std::make_pair(kind,value);
            if(!schema || version!=schema->version || (state!=1&&state!=2) ||
               !value || !first || first>gen || (prev && !(*prev<key))) return std::nullopt;
            candidate.identities_.bindings_.emplace(key,ActiveIdentities::Binding{first,gen,state==1});
            prev=key;
        }
        std::optional<persistence_detail::RefKey> prev_ref;
        for(std::uint64_t i=0;i<nr;++i) {
            const auto owner=persistence_detail::read_ref(b,p);
            const auto slot=static_cast<ReferenceSlot>(detail::get(b,p,1));
            const auto version=v==1?1u:detail::get(b,p,2);
            const auto target=persistence_detail::read_ref(b,p);
            const auto* s=slot_schema(slot);
            const LiveReference r{owner,slot,target};
            const auto key=persistence_detail::key(r);
            if(!s || version!=s->version || (prev_ref && !(*prev_ref<key)) || !candidate.set_reference(r)) return std::nullopt;
            prev_ref=key;
        }
        const std::vector<std::uint8_t> saved(b.begin()+static_cast<std::ptrdiff_t>(p),
            b.begin()+static_cast<std::ptrdiff_t>(p+rl));
        auto log=ReceiptLog::restore(saved);
        if(!log || log->scope_!=scope) return std::nullopt;
        for(const auto& row:log->records_) {
            const auto cmd=decode(row.wire);
            if(!cmd || !candidate.historical(cmd->issuer.ref()) || !candidate.historical(target(*cmd))) return std::nullopt;
        }
        candidate.receipts_=std::move(*log);
        return candidate;
    }
    // Candidate construction/validation precedes any publication. Reject
    // foreign scope, malformed data, or checksum failure without mutation.
    // Allocation exceptions also leave existing state untouched.
    bool load_snapshot(const std::vector<std::uint8_t>& b) {
        auto candidate=restore(b);
        if(!candidate || candidate->scope()!=scope()) return false;
        static_assert(std::is_nothrow_move_assignable_v<CoordinatorState>,"publication must not throw");
        *this=std::move(*candidate);
        return true;
    }
};
} // namespace fortress::coordinator
