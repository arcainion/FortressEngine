#pragma once
// FE-004: opt-in boundary using only the existing public native C ABI.
#include "resource_custody.h"
#include "material_envelope.h"
#include "fortress.h"
#include <memory>
#include <set>

namespace fortress::coordinator {
struct NativeWorldDeleter {void operator()(DFWorld* p) const noexcept {if(p)df_destroy(p);}};
using NativeWorld=std::unique_ptr<DFWorld,NativeWorldDeleter>;

struct NativeInventory {
    // Native inventory is observational, not backed by CustodyLedger lots.
    // Public item IDs are local to the world; use the stability flag before
    // interpreting an item ID as enduring across slot reuse.
    WorldId world;
    bool stable_item_ids{};
    DFStats aggregate{};
    std::vector<DFItem> items;
};

class LocalWorldSet {
    friend class PhysicalExchange;
    friend class ProductionExchange;
    friend class UnifiedProductionSession;
    struct Entry {
        WorldId world;
        SettlementId settlement;
        NativeWorld native;
        std::map<std::uint32_t,ActorId> actors;
    };
    SimulationState simulation_;
    CustodyLedger custody_;
    std::map<std::uint64_t,Entry> worlds_;
    static constexpr std::size_t actor_capacity=1000;
    static constexpr std::size_t native_item_capacity=262144;
    static std::optional<std::vector<std::uint8_t>> native_save(const DFWorld* w) {
        std::uint32_t n=0;
        if(!w || df_save_size(w,&n)!=0 || !n || n>native_save_max)return std::nullopt;
        std::vector<std::uint8_t> b(n);
        if(df_save(w,b.data(),n)!=0)return std::nullopt;
        return b;
    }
    static NativeWorld native_load(const std::vector<std::uint8_t>& b) {
        if(b.empty() || b.size()>native_save_max)return {};
        return NativeWorld(df_load(b.data(),static_cast<std::uint32_t>(b.size())));
    }
    static std::optional<std::vector<DFDwarf>> native_actors(const DFWorld* w) {
        DFConfig c{};
        if(!w || df_get_config(w,&c)!=0 || c.dwarves<0 ||
           static_cast<std::size_t>(c.dwarves)>actor_capacity)return std::nullopt;
        std::vector<DFDwarf> rows(static_cast<std::size_t>(c.dwarves));
        if(df_copy_dwarves(w,rows.data(),c.dwarves)!=c.dwarves)return std::nullopt;
        std::sort(rows.begin(),rows.end(),[](const DFDwarf& a,const DFDwarf& b){return a.id<b.id;});
        int previous=0;
        for(const auto& a:rows){if(a.id<=previous)return std::nullopt;previous=a.id;}
        return rows;
    }
    const Entry* find(WorldId w) const noexcept {
        if(!w.valid() || w.scope!=scope() || w.generation!=1)return nullptr;
        const auto it=worlds_.find(w.value);return it==worlds_.end()?nullptr:&it->second;
    }
    bool reconciled(const Entry& e,const DFWorld* w) const {
        auto rows=native_actors(w);
        if(!rows || rows->size()!=e.actors.size())return false;
        for(const auto& a:*rows)if(!e.actors.count(static_cast<std::uint32_t>(a.id)))return false;
        return true;
    }
    std::optional<WorldId> insert(NativeWorld w) {
        if(!w || worlds_.size()>=world_capacity || !native_save(w.get()))return std::nullopt;
        auto rows=native_actors(w.get());if(!rows)return std::nullopt;
        auto next=simulation_;
        auto wr=next.allocate(EntityKind::world),sr=next.allocate(EntityKind::settlement);
        if(!wr || !sr || !next.set_reference({*sr,ReferenceSlot::settlement_world,*wr}))return std::nullopt;
        Entry e{*WorldId::from(*wr),*SettlementId::from(*sr),std::move(w),{}};
        for(const auto& row:*rows) {
            auto actor=next.allocate(EntityKind::actor);
            if(!actor || !next.set_reference({*actor,ReferenceSlot::actor_home,*sr}))return std::nullopt;
            e.actors.emplace(static_cast<std::uint32_t>(row.id),*ActorId::from(*actor));
        }
        const auto id=e.world;
        // No publication of identities unless ownership is successfully acquired.
        if(!worlds_.emplace(id.value,std::move(e)).second)return std::nullopt;
        static_assert(std::is_nothrow_move_assignable_v<SimulationState>,"publication must not throw");
        simulation_=std::move(next);
        return id;
    }
    static bool same_ref(EntityRef a,EntityRef b) noexcept {
        return a.kind==b.kind && a.scope==b.scope && a.value==b.value && a.generation==b.generation;
    }
    // The closed adapter population has exactly one canonical world and
    // settlement per native handle and one actor per observed native ID.
    bool fully_reconciled() const {
        const auto& d=simulation_.domain();
        std::set<std::uint64_t> settlements,actors;
        std::size_t count=0;
        for(const auto& row:worlds_) {
            const auto& e=row.second;
            if(d.validate(e.world.ref(),EntityKind::world)!=RefStatus::current ||
               d.validate(e.settlement.ref(),EntityKind::settlement)!=RefStatus::current ||
               !settlements.insert(e.settlement.value).second || !reconciled(e,e.native.get()))return false;
            auto parent=d.reference(e.settlement.ref(),ReferenceSlot::settlement_world);
            if(!parent || !same_ref(parent->target,e.world.ref()))return false;
            count+=2+e.actors.size();
            for(const auto& a:e.actors) {
                if(d.validate(a.second.ref(),EntityKind::actor)!=RefStatus::current || !actors.insert(a.second.value).second)return false;
                auto home=d.reference(a.second.ref(),ReferenceSlot::actor_home);
                if(!home || !same_ref(home->target,e.settlement.ref()))return false;
            }
        }
        return count==d.identity_count() && d.reference_count()==settlements.size()+actors.size() &&
            custody_.references_valid([this](WorldId w){return find(w)!=nullptr;});
    }
public:
    static constexpr std::size_t world_capacity=8;
    static constexpr std::size_t native_save_max=8*1024*1024;
    static constexpr std::size_t header_size=28,world_header_size=24,actor_row_size=12,crc_size=4;
    static constexpr std::size_t checkpoint_max=header_size+SimulationState::checkpoint_max+
        CustodyLedger::checkpoint_max+world_capacity*(world_header_size+actor_capacity*actor_row_size+native_save_max)+crc_size;
    LocalWorldSet(Scope scope,std::uint64_t seed):simulation_(scope,seed),custody_(scope) {}
    LocalWorldSet(const LocalWorldSet&)=delete;
    LocalWorldSet& operator=(const LocalWorldSet&)=delete;
    // MSVC tree containers may allocate a sentinel on move construction.
    LocalWorldSet(LocalWorldSet&&)=default;
    LocalWorldSet& operator=(LocalWorldSet&&)=default;
    Scope scope() const noexcept {return simulation_.scope();}
    std::size_t world_count() const noexcept {return worlds_.size();}
    const SimulationState& simulation() const noexcept {return simulation_;}
    const CustodyLedger& custody() const noexcept {return custody_;}
    // Creating/importing is an explicit new, isolated lineage. FEA1 restore
    // instead preserves existing identities. No borrowed or exposed handles.
    std::optional<WorldId> create(const DFConfig& c,std::uint32_t profile=0) {
        if(worlds_.size()>=world_capacity)return std::nullopt;
        return insert(NativeWorld(df_create_profile(&c,profile)));
    }
    std::optional<WorldId> import_new(const std::vector<std::uint8_t>& checkpoint) {
        if(worlds_.size()>=world_capacity)return std::nullopt;
        return insert(native_load(checkpoint));
    }
    std::optional<SettlementId> settlement(WorldId w) const noexcept {
        const auto* e=find(w);return e?std::optional<SettlementId>(e->settlement):std::nullopt;
    }
    std::optional<ActorId> actor(WorldId w,std::uint32_t native_id) const noexcept {
        const auto* e=find(w);if(!e)return std::nullopt;
        const auto i=e->actors.find(native_id);return i==e->actors.end()?std::nullopt:std::optional<ActorId>(i->second);
    }
    std::optional<std::vector<std::uint8_t>> native_checkpoint(WorldId w) const {
        const auto* e=find(w);return e?native_save(e->native.get()):std::nullopt;
    }
    std::optional<NativeInventory> inventory(WorldId w) const {
        const auto* e=find(w);if(!e)return std::nullopt;
        NativeInventory n{};n.world=w;DFEconomyStats economy{};
        if(df_get_stats(e->native.get(),&n.aggregate)!=0 || df_get_economy_stats(e->native.get(),&economy)!=0)return std::nullopt;
        n.stable_item_ids=economy.enabled!=0;
        if(!n.stable_item_ids){std::uint64_t q=0,added=0,removed=0;if(!df_get_item_energy_stats(e->native.get(),&q,&added,&removed)){auto bytes=native_save(e->native.get());n.stable_item_ids=bytes&&coupled_material_envelope(*bytes);}}
        auto count=df_copy_items(e->native.get(),nullptr,0);
        if(count<0 || static_cast<std::size_t>(count)>native_item_capacity)return std::nullopt;
        n.items.resize(static_cast<std::size_t>(count));
        if(df_copy_items(e->native.get(),n.items.data(),count)!=count)return std::nullopt;
        std::sort(n.items.begin(),n.items.end(),[](const DFItem& a,const DFItem& b){return a.id<b.id;});
        int previous=0;
        for(const auto& item:n.items){if(item.id<=previous || item.quantity<=0)return std::nullopt;previous=item.id;}
        return n;
    }
    // A failed/partially failed native operation never publishes a handle.
    // Native time is local; this is NOT a global logical clock advance.
    bool step(WorldId w,std::uint32_t ticks) {
        if(!find(w) || !ticks || ticks>1000)return false;
        auto& e=worlds_.find(w.value)->second;
        auto before=native_save(e.native.get());if(!before)return false;
        DFStats stats{};if(df_get_stats(e.native.get(),&stats)!=0 || ticks>std::numeric_limits<std::uint32_t>::max()-stats.tick)return false;
        auto candidate=native_load(*before);
        if(!candidate)return false;
        auto roundtrip=native_save(candidate.get());
        if(!roundtrip || *roundtrip!=*before || df_step(candidate.get(),ticks)!=0 ||
           !reconciled(e,candidate.get()) || !native_save(candidate.get()))return false;
        DFStats after{};
        if(df_get_stats(candidate.get(),&after)!=0 || after.tick!=stats.tick+ticks)return false;
        e.native=std::move(candidate);return true;
    }
    SimulationDecision execute(const Envelope& e) {return simulation_.execute(e);}
    bool endow(std::uint64_t lot,Material m,std::uint64_t quantity,WorldId owner) {
        return find(owner) && custody_.endow(lot,m,quantity,owner);
    }
    CustodyResult depart(const TransferRequest& r) {
        if(!find(r.source) || !find(r.destination))return CustodyResult::invalid;
        return custody_.depart(r);
    }
    CustodyResult arrive(RequestId r) noexcept {return custody_.settle(r,TransferStage::arrived);}
    CustodyResult cancel(RequestId r) noexcept {return custody_.settle(r,TransferStage::cancelled);}
    // FEA1: exact FES3 and FCL1, then sorted per-world actor maps and native saves.
    std::vector<std::uint8_t> snapshot() const {
        auto sim=simulation_.snapshot(),ledger=custody_.snapshot();
        std::vector<std::vector<std::uint8_t>> native;native.reserve(worlds_.size());
        std::size_t size=header_size+sim.size()+ledger.size()+crc_size;
        for(const auto& item:worlds_) {
            auto b=native_save(item.second.native.get());
            if(!b)throw std::runtime_error("native checkpoint unavailable");
            size+=world_header_size+actor_row_size*item.second.actors.size()+b->size();
            native.push_back(std::move(*b));
        }
        std::vector<std::uint8_t> b(size);std::size_t p=0;
        for(auto c:std::array<std::uint8_t,4>{'F','E','A','1'})b[p++]=c;
        detail::put(b,p,1,2);detail::put(b,p,0,2);detail::put(b,p,scope(),8);
        detail::put(b,p,sim.size(),4);detail::put(b,p,ledger.size(),4);detail::put(b,p,worlds_.size(),4);
        auto append=[&](const auto& bytes){std::copy(bytes.begin(),bytes.end(),b.begin()+static_cast<std::ptrdiff_t>(p));p+=bytes.size();};
        append(sim);append(ledger);std::size_t index=0;
        for(const auto& item:worlds_) {
            const auto& e=item.second;
            detail::put(b,p,e.world.value,8);detail::put(b,p,e.settlement.value,8);
            detail::put(b,p,e.actors.size(),4);detail::put(b,p,native[index].size(),4);
            for(const auto& a:e.actors){detail::put(b,p,a.first,4);detail::put(b,p,a.second.value,8);}
            append(native[index++]);
        }
        detail::put(b,p,persistence_detail::crc32(b,b.size()-crc_size),4);return b;
    }
    static std::optional<LocalWorldSet> restore(const std::vector<std::uint8_t>& b) {
        if(b.size()<header_size+crc_size || b.size()>checkpoint_max ||
           b[0]!='F'||b[1]!='E'||b[2]!='A'||b[3]!='1')return std::nullopt;
        std::size_t p=4;
        if(detail::get(b,p,2)!=1 || detail::get(b,p,2)!=0)return std::nullopt;
        const auto scope=detail::get(b,p,8),ns=detail::get(b,p,4),nc=detail::get(b,p,4),nw=detail::get(b,p,4);
        const auto end=b.size()-crc_size;auto cp=end;
        if(!scope || ns>SimulationState::checkpoint_max || nc>CustodyLedger::checkpoint_max ||
           nw>world_capacity || ns+nc>end-p || detail::get(b,cp,4)!=persistence_detail::crc32(b,end))return std::nullopt;
        auto slice=[&](std::size_t len){std::vector<std::uint8_t> out(b.begin()+static_cast<std::ptrdiff_t>(p),b.begin()+static_cast<std::ptrdiff_t>(p+len));p+=len;return out;};
        auto sim=SimulationState::restore(slice(static_cast<std::size_t>(ns)));
        auto ledger=CustodyLedger::restore(slice(static_cast<std::size_t>(nc)));
        if(!sim || !ledger || sim->scope()!=scope || ledger->scope()!=scope)return std::nullopt;
        LocalWorldSet out(scope,sim->seed());out.simulation_=std::move(*sim);out.custody_=std::move(*ledger);
        std::uint64_t previous=0;
        for(std::uint64_t i=0;i<nw;++i) {
            if(end-p<world_header_size)return std::nullopt;
            const auto id=detail::get(b,p,8),settle=detail::get(b,p,8),na=detail::get(b,p,4),len=detail::get(b,p,4);
            if(id<=previous || !settle || na>actor_capacity || !len || len>native_save_max ||
               na*actor_row_size+len>end-p)return std::nullopt;
            Entry e{{scope,id,1},{scope,settle,1},{},{}};
            std::uint64_t prior=0;
            for(std::uint64_t j=0;j<na;++j) {
                const auto native_id=detail::get(b,p,4),actor_id=detail::get(b,p,8);
                if(native_id<=prior || native_id>std::numeric_limits<std::int32_t>::max() || !actor_id)return std::nullopt;
                e.actors.emplace(static_cast<std::uint32_t>(native_id),ActorId{scope,actor_id,1});prior=native_id;
            }
            auto image=slice(static_cast<std::size_t>(len));e.native=native_load(image);
            if(!e.native)return std::nullopt;
            auto canonical=native_save(e.native.get());
            if(!canonical || *canonical!=image || !out.reconciled(e,e.native.get()))return std::nullopt;
            out.worlds_.emplace(id,std::move(e));previous=id;
        }
        if(p!=end || !out.fully_reconciled())return std::nullopt;
        return out;
    }
    bool load_snapshot(const std::vector<std::uint8_t>& b) {
        auto candidate=restore(b);
        if(!candidate || candidate->scope()!=scope())return false;
        static_assert(std::is_nothrow_move_assignable_v<LocalWorldSet>,"publication must not throw");
        *this=std::move(*candidate);return true;
    }
};
static_assert(std::is_nothrow_move_assignable_v<LocalWorldSet>,"publication must not allocate or throw");
} // namespace fortress::coordinator
