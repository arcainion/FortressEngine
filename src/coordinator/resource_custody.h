#pragma once
// FE-004: detached coordinator-owned lots; never a second copy of native stock.
#include "deterministic_simulation.h"

namespace fortress::coordinator {

enum class Material : std::uint8_t { stone=1, ore=2, block=3, kit=4, coal=5, iron_bar=6, pickaxe=7 };
constexpr bool valid_material(Material m) noexcept {
    return m==Material::stone || m==Material::ore || m==Material::block ||
           m==Material::coal || m==Material::iron_bar || m==Material::pickaxe;
}
enum class TransferStage : std::uint8_t { transit=1, arrived=2, cancelled=3 };
enum class CustodyResult { accepted, duplicate, conflict, invalid, unavailable, out_of_order, full };

struct TransferRequest {
    RequestId request; // separate FE-004 custody request namespace
    std::uint64_t lot{};
    WorldId source, destination;
};
struct TransferRecord {
    TransferRequest request;
    TransferStage stage;
};
struct Lot {
    std::uint64_t id{};
    Material material{};
    std::uint64_t quantity{};
    WorldId initial_owner;
    // Derived state: owner zero while in transit; transfer zero while owned.
    WorldId owner;
    std::uint64_t transit{};
};
inline bool same_world(WorldId a, WorldId b) noexcept {
    return a.scope==b.scope && a.value==b.value && a.generation==b.generation;
}
inline bool same_transfer(const TransferRequest& a,const TransferRequest& b) noexcept {
    return a.request==b.request && a.lot==b.lot && same_world(a.source,b.source) &&
        same_world(a.destination,b.destination);
}
class CustodyLedger {
    Scope scope_;
    std::map<std::uint64_t,Lot> lots_;
    std::map<std::uint64_t,TransferRecord> transfers_;
    bool valid_world(WorldId w) const noexcept { return w.valid() && w.scope==scope_ && w.generation==1; }
    WorldId world(std::uint64_t id) const noexcept {return {scope_,id,1};}
public:
    static constexpr std::size_t capacity=4096,header_size=24,lot_size=25,transfer_size=33,crc_size=4;
    static constexpr std::size_t checkpoint_max=header_size+capacity*(lot_size+transfer_size)+crc_size;
    explicit CustodyLedger(Scope s):scope_(s) {if(!s)throw std::invalid_argument("zero custody scope");}
    Scope scope() const noexcept {return scope_;}
    std::size_t lot_count() const noexcept {return lots_.size();}
    std::size_t transfer_count() const noexcept {return transfers_.size();}
    std::optional<Lot> lot(std::uint64_t id) const noexcept {
        auto i=lots_.find(id);return i==lots_.end()?std::nullopt:std::optional<Lot>(i->second);
    }
    std::optional<TransferRecord> transfer(std::uint64_t id) const noexcept {
        auto i=transfers_.find(id);return i==transfers_.end()?std::nullopt:std::optional<TransferRecord>(i->second);
    }
    // Total of explicit external endowments; never includes native inventory.
    std::uint64_t total(Material m) const noexcept {
        std::uint64_t n=0;for(const auto& p:lots_)if(p.second.material==m)n+=p.second.quantity;
        return n;
    }
    std::uint64_t balance(WorldId w,Material m) const noexcept {
        if(!valid_world(w))return 0;
        std::uint64_t n=0;for(const auto& p:lots_)if(p.second.material==m && same_world(p.second.owner,w))n+=p.second.quantity;
        return n;
    }
    std::uint64_t in_transit(Material m) const noexcept {
        std::uint64_t n=0;for(const auto& p:lots_)if(p.second.material==m && p.second.transit)n+=p.second.quantity;
        return n;
    }
    // Endowment is explicit and immutable, not extraction or mint-on-transfer.
    bool endow(std::uint64_t id,Material m,std::uint64_t quantity,WorldId owner) {
        if(!id || !quantity || !valid_material(m) || !valid_world(owner) || lots_.size()>=capacity ||
           quantity>std::numeric_limits<std::uint64_t>::max()-total(m))return false;
        return lots_.emplace(id,Lot{id,m,quantity,owner,owner,0}).second;
    }
    CustodyResult depart(const TransferRequest& r) {
        if(!r.request.valid() || r.request.scope!=scope_ || !r.lot || !valid_world(r.source) ||
           !valid_world(r.destination) || same_world(r.source,r.destination)) return CustodyResult::invalid;
        const auto existing=transfers_.find(r.request.value);
        if(existing!=transfers_.end())return same_transfer(existing->second.request,r)?CustodyResult::duplicate:CustodyResult::conflict;
        if(!transfers_.empty() && r.request.value<=transfers_.rbegin()->first)return CustodyResult::out_of_order;
        auto l=lots_.find(r.lot);
        if(l==lots_.end() || l->second.transit || !same_world(l->second.owner,r.source))return CustodyResult::unavailable;
        if(transfers_.size()>=capacity)return CustodyResult::full;
        transfers_.emplace(r.request.value,TransferRecord{r,TransferStage::transit});
        l->second.owner={};l->second.transit=r.request.value;
        return CustodyResult::accepted;
    }
    CustodyResult settle(RequestId id,TransferStage stage) noexcept {
        if(!id.valid() || id.scope!=scope_ || (stage!=TransferStage::arrived && stage!=TransferStage::cancelled))return CustodyResult::invalid;
        auto t=transfers_.find(id.value);if(t==transfers_.end())return CustodyResult::unavailable;
        if(t->second.stage!=TransferStage::transit)return t->second.stage==stage?CustodyResult::duplicate:CustodyResult::conflict;
        auto l=lots_.find(t->second.request.lot);
        if(l==lots_.end() || l->second.transit!=id.value)return CustodyResult::unavailable;
        l->second.owner=stage==TransferStage::arrived?t->second.request.destination:t->second.request.source;
        l->second.transit=0;t->second.stage=stage;
        return CustodyResult::accepted;
    }
    template<class Predicate> bool references_valid(Predicate valid) const {
        for(const auto& l:lots_)if(!valid(l.second.initial_owner))return false;
        for(const auto& t:transfers_)if(!valid(t.second.request.source)||!valid(t.second.request.destination))return false;
        return true;
    }
    // FCL1: genesis lots plus ordered transfer receipts; current custody is
    // derived on restore rather than trusted from a redundant balance field.
    std::vector<std::uint8_t> snapshot() const {
        std::vector<std::uint8_t> b(header_size+lot_size*lots_.size()+transfer_size*transfers_.size()+crc_size);
        std::size_t p=0;
        for(auto c:std::array<std::uint8_t,4>{'F','C','L','1'})b[p++]=c;
        detail::put(b,p,1,2);detail::put(b,p,0,2);detail::put(b,p,scope_,8);
        detail::put(b,p,lots_.size(),4);detail::put(b,p,transfers_.size(),4);
        for(const auto& row:lots_) {
            const auto& l=row.second;
            detail::put(b,p,l.id,8);detail::put(b,p,static_cast<unsigned>(l.material),1);
            detail::put(b,p,l.quantity,8);detail::put(b,p,l.initial_owner.value,8);
        }
        for(const auto& row:transfers_) {
            const auto& t=row.second;
            detail::put(b,p,t.request.request.value,8);detail::put(b,p,t.request.lot,8);
            detail::put(b,p,t.request.source.value,8);detail::put(b,p,t.request.destination.value,8);
            detail::put(b,p,static_cast<unsigned>(t.stage),1);
        }
        detail::put(b,p,persistence_detail::crc32(b,b.size()-crc_size),4);return b;
    }
    static std::optional<CustodyLedger> restore(const std::vector<std::uint8_t>& b) {
        if(b.size()<header_size+crc_size || b.size()>checkpoint_max ||
           b[0]!='F'||b[1]!='C'||b[2]!='L'||b[3]!='1')return std::nullopt;
        std::size_t p=4;
        if(detail::get(b,p,2)!=1 || detail::get(b,p,2)!=0)return std::nullopt;
        const auto s=detail::get(b,p,8),nl=detail::get(b,p,4),nt=detail::get(b,p,4);
        if(!s || nl>capacity || nt>capacity || b.size()!=header_size+nl*lot_size+nt*transfer_size+crc_size)return std::nullopt;
        auto cp=b.size()-crc_size;
        if(detail::get(b,cp,4)!=persistence_detail::crc32(b,b.size()-crc_size))return std::nullopt;
        CustodyLedger c(s);std::uint64_t previous=0;
        for(std::uint64_t i=0;i<nl;++i) {
            const auto id=detail::get(b,p,8);
            const auto m=static_cast<Material>(detail::get(b,p,1));
            const auto q=detail::get(b,p,8),owner=detail::get(b,p,8);
            if(id<=previous || !c.endow(id,m,q,c.world(owner)))return std::nullopt;
            previous=id;
        }
        previous=0;
        for(std::uint64_t i=0;i<nt;++i) {
            const auto id=detail::get(b,p,8),l=detail::get(b,p,8),from=detail::get(b,p,8),to=detail::get(b,p,8);
            const auto stage=static_cast<TransferStage>(detail::get(b,p,1));
            if(id<=previous || stage<TransferStage::transit || stage>TransferStage::cancelled ||
               c.depart({{s,id},l,c.world(from),c.world(to)})!=CustodyResult::accepted)return std::nullopt;
            if(stage!=TransferStage::transit && c.settle({s,id},stage)!=CustodyResult::accepted)return std::nullopt;
            previous=id;
        }
        return c;
    }
};
} // namespace fortress::coordinator
