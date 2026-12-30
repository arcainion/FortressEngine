#pragma once
#include "material_envelope.h"
// FE-005: physical exchange owns the local-world adapter and its item lineage.
#include "local_world_adapter.h"

namespace fortress::coordinator {
// Native kit custody is an FE-010 extension; detached FCL1 material rules stay frozen.
inline constexpr bool valid_physical_material(Material m) noexcept {return valid_material(m)||m==Material::kit;}
struct TilePosition {
    std::int32_t x{},y{},z{};
    friend bool operator==(TilePosition a,TilePosition b) noexcept {return std::tie(a.x,a.y,a.z)==std::tie(b.x,b.y,b.z);}
};
struct PhysicalRequest {
    RequestId request;
    std::uint64_t item{};
    WorldId source,destination;
    TilePosition delivery;
};
struct PhysicalReceipt {
    PhysicalRequest request;
    std::int32_t source_uid{},result_uid{};
    TilePosition recovery;
    TransferStage stage{TransferStage::transit};
    bool coupled{};
    std::uint32_t enthalpy{},basalt_units{};
};
struct PhysicalIdentity {
    std::uint64_t id{};
    Material material{};
    WorldId origin,owner;
    std::int32_t origin_uid{},uid{};
    std::uint64_t transit{};
    bool retired{};
};
class PhysicalExchange {
    friend class ProductionExchange;
    friend class UnifiedProductionSession;
    friend class ProductionSession;
    LocalWorldSet adapter_;
    std::map<std::uint64_t,PhysicalIdentity> items_;
    std::map<std::uint64_t,PhysicalReceipt> receipts_;
    using NativeKey=std::pair<std::uint64_t,std::int32_t>;
    // FE-021: replay-certified frontier and mass for every imported UID in
    // a world whose complete native history can no longer explain custody.
    std::map<std::uint64_t,std::uint64_t> basalt_frontiers_;
    std::map<NativeKey,std::uint32_t> basalt_certificates_;
    WorldId world(std::uint64_t value) const noexcept {return {scope(),value,1};}
    static bool same_request(const PhysicalRequest& a,const PhysicalRequest& b) noexcept {
        return a.request==b.request && a.item==b.item && same_world(a.source,b.source) &&
               same_world(a.destination,b.destination) && a.delivery==b.delivery;
    }
    bool within(WorldId w,TilePosition p) const noexcept {
        const auto* e=adapter_.find(w);DFConfig c{};
        return e && df_get_config(e->native.get(),&c)==0 && p.x>=0 && p.y>=0 && p.z>=0 &&
               p.x<c.width && p.y<c.height && p.z<c.levels;
    }
    static bool material_envelope(const std::vector<std::uint8_t>& b) noexcept {
        return fortress::coordinator::material_envelope(b);
    }
    bool supported(WorldId w) const {
        auto bytes=adapter_.native_checkpoint(w);return bytes && (material_envelope(*bytes)||coupled_material_envelope(*bytes));
    }
    std::optional<DFItem> observed(WorldId w,std::int32_t uid) const {
        auto inv=adapter_.inventory(w);if(!inv || !inv->stable_item_ids)return std::nullopt;
        auto i=std::lower_bound(inv->items.begin(),inv->items.end(),uid,[](const DFItem& a,std::int32_t b){return a.id<b;});
        return i!=inv->items.end() && i->id==uid?std::optional<DFItem>(*i):std::nullopt;
    }
    bool valid_request(const PhysicalRequest& r) const noexcept {
        return r.request.valid() && r.request.scope==scope() && r.item && adapter_.find(r.source) &&
               adapter_.find(r.destination) && !same_world(r.source,r.destination) && within(r.destination,r.delivery);
    }
    static void put_position(std::vector<std::uint8_t>& b,std::size_t& p,TilePosition x) noexcept {
        detail::put(b,p,static_cast<std::uint32_t>(x.x),4);detail::put(b,p,static_cast<std::uint32_t>(x.y),4);detail::put(b,p,static_cast<std::uint32_t>(x.z),4);
    }
    static std::optional<TilePosition> get_position(const std::vector<std::uint8_t>& b,std::size_t& p) noexcept {
        auto x=detail::get(b,p,4),y=detail::get(b,p,4),z=detail::get(b,p,4);
        if(x>INT32_MAX || y>INT32_MAX || z>INT32_MAX)return std::nullopt;
        return TilePosition{static_cast<std::int32_t>(x),static_cast<std::int32_t>(y),static_cast<std::int32_t>(z)};
    }
    using BasaltMerge=std::array<std::uint32_t,8>;
    struct BasaltWindow {std::uint64_t total{};std::vector<BasaltMerge> rows;};
    static std::optional<BasaltWindow> basalt_window(const DFWorld* raw) {
        BasaltWindow w;
        int n=df_copy_basalt_transfers(raw,nullptr,0,&w.total);
        if(n==-2)return w;
        if(n<0||n>4096||std::uint64_t(n)!=std::min<std::uint64_t>(4096,w.total))return std::nullopt;
        std::vector<std::uint32_t> words(std::size_t(n)*8);
        if(n&&df_copy_basalt_transfers(raw,words.data(),int(words.size()),&w.total)!=n)return std::nullopt;
        w.rows.resize(std::size_t(n));
        for(int i=0;i<n;++i)std::copy_n(words.data()+i*8,8,w.rows[i].begin());
        return w;
    }
    // Compare the exact overlap, never infer a delta from ring length alone.
    static std::optional<std::vector<BasaltMerge>> basalt_delta(const BasaltWindow& a,const BasaltWindow& b) {
        if(b.total<a.total||b.total-a.total>b.rows.size())return std::nullopt;
        const auto added=std::size_t(b.total-a.total),overlap=b.rows.size()-added;
        if((!overlap&&!a.rows.empty())||overlap>a.rows.size()||!std::equal(a.rows.end()-overlap,a.rows.end(),b.rows.begin()))return std::nullopt;
        return std::vector<BasaltMerge>(b.rows.begin()+overlap,b.rows.end());
    }
    static std::optional<std::uint32_t> merged_mass(const DFWorld* raw,int uid,std::uint32_t mass) {
        auto history=basalt_window(raw);if(!history||history->total!=history->rows.size())return std::nullopt;
        for(const auto& r:history->rows){
            if(r[1]==std::uint32_t(uid)){if(mass!=r[6])return std::nullopt;mass-=r[4];}
            if(r[2]==std::uint32_t(uid)){if(mass!=r[7])return std::nullopt;mass+=r[4];}
        }
        return mass;
    }
    std::optional<std::uint32_t> binding_mass(WorldId w,const DFWorld* raw,int uid,std::uint32_t initial)const {
        if(!basalt_frontiers_.count(w.value))return merged_mass(raw,uid,initial);
        auto i=basalt_certificates_.find({w.value,uid});
        return i==basalt_certificates_.end()?std::nullopt:std::optional<std::uint32_t>(i->second);
    }
    bool certify_basalt(WorldId w,const DFWorld* raw,const BasaltWindow& window) {
        auto existing=basalt_frontiers_.find(w.value);
        if(existing!=basalt_frontiers_.end())return existing->second==window.total;
        if(window.total!=window.rows.size())return false;
        // Include departed bindings, whose historical mass must remain frozen.
        // Build the import binding index once, then replay the already decoded
        // complete ring once. The previous per-binding native ring copy/scan
        // was quadratic in the number of imported receipts and merge rows.
        if(!raw)return false;
        std::map<NativeKey,std::uint32_t> certified;
        for(const auto& row:receipts_){
            const auto& r=row.second;
            if(!r.basalt_units||r.stage==TransferStage::transit)continue;
            auto owner=r.stage==TransferStage::arrived?r.request.destination:r.request.source;
            if(!same_world(owner,w))continue;
            if(!certified.emplace(NativeKey{w.value,r.result_uid},r.basalt_units).second)return false;
        }
        for(const auto& row:window.rows){
            auto donor=certified.find({w.value,int(row[1])});
            if(donor!=certified.end()){
                if(donor->second!=row[6]||row[4]>donor->second)return false;
                donor->second-=row[4];
            }
            auto receiver=certified.find({w.value,int(row[2])});
            if(receiver!=certified.end()){
                if(receiver->second!=row[7]||row[4]>7-receiver->second)return false;
                receiver->second+=row[4];
            }
        }
        basalt_certificates_.merge(certified);
        if(!certified.empty())return false;
        basalt_frontiers_.emplace(w.value,window.total);return true;
    }
    // Check every historical native binding, including those no longer live:
    // no reused (world,UID), all UIDs issued by their native authority, exactly
    // one live backing item per owned identity and no live historical shadow.
    bool audit() const {
        struct Binding {std::uint64_t item;Material material;};
        std::map<NativeKey,Binding> history;
        std::map<std::uint64_t,std::pair<std::uint64_t,std::uint64_t>> basalt_totals;
        std::map<NativeKey,std::uint32_t> basalt_bindings;
        std::set<NativeKey> certified_departures;
        auto coupled=[&](WorldId w){const auto* e=adapter_.find(w);std::uint64_t q=0,a=0,r=0;if(!e||df_get_item_energy_stats(e->native.get(),&q,&a,&r))return false;auto b=adapter_.native_checkpoint(w);return b&&coupled_material_envelope(*b);};
        auto add=[&](WorldId w,std::int32_t uid,const PhysicalIdentity& i){
            return uid>0 && adapter_.find(w) && history.emplace(NativeKey{w.value,uid},Binding{i.id,i.material}).second;
        };
        for(const auto& row:items_)if(!add(row.second.origin,row.second.origin_uid,row.second))return false;
        for(const auto& row:receipts_){
            const auto& r=row.second;
            if(r.coupled!=coupled(r.request.source)||r.coupled!=coupled(r.request.destination)||
               (r.coupled?r.enthalpy>coupled_enthalpy_max:r.enthalpy!=0))return false;
            auto it=items_.find(r.request.item);if(it==items_.end())return false;
            if(basalt_frontiers_.count(r.request.source.value))certified_departures.emplace(r.request.source.value,r.source_uid);
            auto prior_tag=basalt_bindings.find({r.request.source.value,r.source_uid});
            if(prior_tag!=basalt_bindings.end()){
                const auto* e=adapter_.find(r.request.source);if(!e)return false;
                auto mass=binding_mass(r.request.source,e->native.get(),r.source_uid,prior_tag->second);
                if(!mass||*mass!=r.basalt_units)return false;
            }
            if(r.basalt_units){
                if(!r.coupled||r.basalt_units>7||it->second.material!=Material::stone||uint64_t(r.enthalpy)*7>330ull*r.basalt_units)return false;
                auto a=adapter_.native_checkpoint(r.request.source),b=adapter_.native_checkpoint(r.request.destination);
                if(!a||!b||!basalt_material_envelope(*a)||!basalt_material_envelope(*b))return false;
                basalt_totals[r.request.source.value].second+=r.basalt_units;
                if(r.stage!=TransferStage::transit){
                    auto owner=r.stage==TransferStage::arrived?r.request.destination:r.request.source;
                    basalt_totals[owner.value].first+=r.basalt_units;
                    basalt_bindings[{owner.value,r.result_uid}]=r.basalt_units;
                }
            }
            const auto old=history.find({r.request.source.value,r.source_uid});
            if(old==history.end() || old->second.item!=it->first)return false;
            if(r.stage!=TransferStage::transit && !add(r.stage==TransferStage::arrived?r.request.destination:r.request.source,r.result_uid,it->second))return false;
        }
        for(const auto& f:basalt_frontiers_){
            const auto* entry=adapter_.find(world(f.first));std::uint64_t total=0;
            if(!entry||df_copy_basalt_transfers(entry->native.get(),nullptr,0,&total)<0||total!=f.second)return false;
        }
        for(const auto& c:basalt_certificates_){
            if(!basalt_frontiers_.count(c.first.first)||!basalt_bindings.count(c.first)||c.second>7)return false;
            if(!certified_departures.count(c.first)){
                const auto* e=adapter_.find(world(c.first.first));std::uint32_t actual=0;
                if(!e||df_get_basalt_units(e->native.get(),c.first.second,&actual)||actual!=c.second)return false;
            }
        }
        for(const auto& b:basalt_bindings)if(basalt_frontiers_.count(b.first.first)&&!basalt_certificates_.count(b.first))return false;
        for(const auto& entry:adapter_.worlds_) {
            const auto w=entry.second.world;
            auto totals=basalt_totals.find(w.value);
            uint64_t imported=0,exported=0;
            const auto custody=df_get_basalt_custody_stats(entry.second.native.get(),&imported,&exported);
            if(totals!=basalt_totals.end()){
                if(custody||imported!=totals->second.first||exported!=totals->second.second)return false;
            }else if(!custody&&(imported||exported))return false;
            auto first=history.lower_bound({w.value,0});
            if(first==history.end() || first->first.first!=w.value)continue;
            auto inv=adapter_.inventory(w);DFEconomyStats e{};
            if(!supported(w)||!inv||!inv->stable_item_ids||df_get_economy_stats(entry.second.native.get(),&e))return false;
            for(auto h=first;h!=history.end() && h->first.first==w.value;++h){
                const auto uid=h->first.second;const auto& i=items_.at(h->second.item);
                if(static_cast<std::uint32_t>(uid)>e.last_id)return false;
                auto p=std::lower_bound(inv->items.begin(),inv->items.end(),uid,[](const DFItem& a,std::int32_t b){return a.id<b;});
                bool live=p!=inv->items.end() && p->id==uid;
                bool expected=!i.retired && !i.transit && same_world(i.owner,w) && i.uid==uid;
                if(live!=expected || (live && (p->type!=static_cast<int>(i.material)||p->quantity!=1)))return false;
                auto tag=basalt_bindings.find(h->first);if(live&&tag!=basalt_bindings.end()){
                    auto mass=binding_mass(w,entry.second.native.get(),uid,tag->second);
                    uint32_t units=0;if(!mass||df_get_basalt_units(entry.second.native.get(),uid,&units)||units!=*mass)return false;
                }
            }
        }
        return true;
    }
    explicit PhysicalExchange(LocalWorldSet&& a):adapter_(std::move(a)) {}
public:
    static constexpr std::size_t capacity=4096,header_size=28,item_size=22,receipt_size=65,crc_size=4;
    static constexpr std::size_t checkpoint_max=header_size+LocalWorldSet::checkpoint_max+capacity*(item_size+receipt_size+6+16)+8+LocalWorldSet::world_capacity*16+crc_size;
    PhysicalExchange(Scope s,std::uint64_t seed):adapter_(s,seed){}
    PhysicalExchange(const PhysicalExchange&)=delete;
    PhysicalExchange& operator=(const PhysicalExchange&)=delete;
    // MSVC tree containers may allocate a sentinel on move construction.
    PhysicalExchange(PhysicalExchange&&)=default;
    PhysicalExchange& operator=(PhysicalExchange&&)=default;
    Scope scope() const noexcept {return adapter_.scope();}
    const LocalWorldSet& adapter() const noexcept {return adapter_;}
    std::size_t item_count() const noexcept {return items_.size();}
    std::size_t receipt_count() const noexcept {return receipts_.size();}
    std::optional<PhysicalIdentity> item(std::uint64_t id) const {
        auto i=items_.find(id);return i==items_.end()?std::nullopt:std::optional<PhysicalIdentity>(i->second);
    }
    std::optional<PhysicalReceipt> receipt(std::uint64_t id) const {
        auto i=receipts_.find(id);return i==receipts_.end()?std::nullopt:std::optional<PhysicalReceipt>(i->second);
    }
    std::optional<WorldId> import_new(const std::vector<std::uint8_t>& b){
        // A native custody history must enter through its authenticated FEI1 chain.
        if(basalt_material_envelope(b)&&coupled_profile_version(b)>=177)return std::nullopt;
        return adapter_.import_new(b);
    }
    static std::optional<PhysicalExchange> migrate(const std::vector<std::uint8_t>& b){
        auto a=LocalWorldSet::restore(b);if(!a)return std::nullopt;PhysicalExchange out(std::move(*a));if(!out.audit())return std::nullopt;return out;
    }
    // Explicit adoption of an actual live native unit, not an endowment.
    std::optional<std::uint64_t> enroll(WorldId w,std::int32_t uid){
        auto p=observed(w,uid);if(!p || !supported(w) || p->quantity!=1 ||
            !valid_physical_material(static_cast<Material>(p->type)))return std::nullopt;
        for(const auto& row:items_)if(!row.second.retired && !row.second.transit &&
            same_world(row.second.owner,w) && row.second.uid==uid)return row.first;
        if(items_.size()>=capacity)return std::nullopt;
        const auto id=std::uint64_t(items_.size()+1);
        items_.emplace(id,PhysicalIdentity{id,static_cast<Material>(p->type),w,w,uid,uid,0,false});
        return id;
    }
    CustodyResult depart(const PhysicalRequest& r){
        if(!valid_request(r))return CustodyResult::invalid;
        auto prior=receipts_.find(r.request.value);
        if(prior!=receipts_.end())return same_request(prior->second.request,r)?CustodyResult::duplicate:CustodyResult::conflict;
        if(!receipts_.empty() && r.request.value<=receipts_.rbegin()->first)return CustodyResult::out_of_order;
        auto i=items_.find(r.item);
        if(i==items_.end() || i->second.retired || i->second.transit || !same_world(i->second.owner,r.source))return CustodyResult::unavailable;
        if(receipts_.size()>=capacity)return CustodyResult::full;
        auto dest_image=adapter_.native_checkpoint(r.destination);if(!dest_image)return CustodyResult::unavailable;
        auto p=observed(r.source,i->second.uid);
        if(!p || p->type!=static_cast<int>(i->second.material) || p->state!=0)return CustodyResult::unavailable;
        auto image=adapter_.native_checkpoint(r.source);if(!image)return CustodyResult::unavailable;
        const bool coupled=coupled_material_envelope(*image);
        if(coupled?!coupled_material_envelope(*dest_image):(!material_envelope(*image)||!material_envelope(*dest_image)))return CustodyResult::unavailable;
        std::uint32_t q=0,units=0;
        auto candidate=LocalWorldSet::native_load(*image);
        if(!candidate)return CustodyResult::unavailable;
        if(basalt_material_envelope(*image)&&df_get_basalt_units(candidate.get(),i->second.uid,&units))return CustodyResult::unavailable;
        if(units&&!basalt_material_envelope(*dest_image))return CustodyResult::unavailable;
        if((units?df_extract_basalt_material(candidate.get(),i->second.uid,&units,&q):coupled?df_extract_enthalpy_material(candidate.get(),i->second.uid,p->type,&q):df_extract_profile_material(candidate.get(),i->second.uid,p->type))!=0 ||
           !LocalWorldSet::native_save(candidate.get()))return CustodyResult::unavailable;
        auto& src=adapter_.worlds_.at(r.source.value);
        if(!adapter_.reconciled(src,candidate.get()))return CustodyResult::unavailable;
        // All potentially throwing allocations precede the two noexcept updates.
        receipts_.emplace(r.request.value,PhysicalReceipt{r,i->second.uid,0,{p->x,p->y,p->z},TransferStage::transit,coupled,q,units});
        src.native=std::move(candidate);
        i->second.owner={};i->second.uid=0;i->second.transit=r.request.value;
        return CustodyResult::accepted;
    }
    CustodyResult settle(RequestId id,TransferStage stage){
        if(!id.valid() || id.scope!=scope() || (stage!=TransferStage::arrived && stage!=TransferStage::cancelled))return CustodyResult::invalid;
        auto t=receipts_.find(id.value);if(t==receipts_.end())return CustodyResult::unavailable;
        auto& r=t->second;
        if(r.stage!=TransferStage::transit)return r.stage==stage?CustodyResult::duplicate:CustodyResult::conflict;
        auto i=items_.find(r.request.item);
        if(i==items_.end() || i->second.transit!=id.value)return CustodyResult::unavailable;
        const auto w=stage==TransferStage::arrived?r.request.destination:r.request.source;
        const auto at=stage==TransferStage::arrived?r.request.delivery:r.recovery;
        auto image=adapter_.native_checkpoint(w);if(!image||(r.coupled?!coupled_material_envelope(*image):!material_envelope(*image)))return CustodyResult::unavailable;
        auto candidate=LocalWorldSet::native_load(*image);DFEconomyStats before{};int32_t uid=0;
        if(!candidate || df_get_economy_stats(candidate.get(),&before) ||
           (r.basalt_units?df_import_basalt_material(candidate.get(),at.x,at.y,at.z,r.basalt_units,r.enthalpy,&uid):r.coupled?df_import_enthalpy_material(candidate.get(),static_cast<int>(i->second.material),at.x,at.y,at.z,r.enthalpy,&uid):
           df_import_profile_material(candidate.get(),static_cast<int>(i->second.material),at.x,at.y,at.z,&uid)) ||
           uid<=0 || static_cast<std::uint32_t>(uid)<=before.last_id || !LocalWorldSet::native_save(candidate.get()))return CustodyResult::unavailable;
        auto& dest=adapter_.worlds_.at(w.value);
        if(!adapter_.reconciled(dest,candidate.get()))return CustodyResult::unavailable;
        if(r.basalt_units&&basalt_frontiers_.count(w.value)){
            if(!basalt_certificates_.emplace(NativeKey{w.value,uid},r.basalt_units).second)return CustodyResult::unavailable;
        }
        dest.native=std::move(candidate);
        i->second.owner=w;i->second.uid=uid;i->second.transit=0;r.stage=stage;r.result_uid=uid;
        return CustodyResult::accepted;
    }
    CustodyResult arrive(RequestId id){return settle(id,TransferStage::arrived);}
    CustodyResult cancel(RequestId id){return settle(id,TransferStage::cancelled);}
    // Only whole native steps; disappeared enrolled UIDs become tombstones,
    // separate from escrow transfers and not counted as transfer losses.
    bool step(WorldId w,std::uint32_t ticks){
        auto image=adapter_.native_checkpoint(w);if(!image||coupled_material_envelope(*image))return false;
        auto a=LocalWorldSet::restore(adapter_.snapshot());if(!a || !a->step(w,ticks))return false;
        PhysicalExchange candidate(std::move(*a));candidate.items_=items_;candidate.receipts_=receipts_;candidate.basalt_frontiers_=basalt_frontiers_;candidate.basalt_certificates_=basalt_certificates_;
        for(auto& row:candidate.items_){
            auto& i=row.second;
            if(!i.retired && !i.transit && same_world(i.owner,w)){
                auto p=candidate.observed(w,i.uid);
                if(!p){i.retired=true;i.owner={};i.uid=0;}
                else if(p->type!=static_cast<int>(i.material)||p->quantity!=1)return false;
            }
        }
        if(!candidate.audit())return false;
        *this=std::move(candidate);return true;
    }
    std::vector<std::uint8_t> snapshot() const {
        const auto inner=adapter_.snapshot();
        const bool certified=!basalt_frontiers_.empty();
        const bool coupled=certified||std::any_of(receipts_.begin(),receipts_.end(),[](const auto& r){return r.second.coupled;});
        const bool basalt=certified||std::any_of(receipts_.begin(),receipts_.end(),[](const auto& r){return r.second.basalt_units!=0;});
        std::vector<std::uint8_t> b(header_size+inner.size()+item_size*items_.size()+(receipt_size+(coupled?5:0)+(basalt?1:0))*receipts_.size()+crc_size+(certified?8+16*(basalt_frontiers_.size()+basalt_certificates_.size()):0));
        std::size_t p=0;
        for(auto c:std::array<std::uint8_t,4>{'F','E','I','1'})b[p++]=c;
        const bool kit=std::any_of(items_.begin(),items_.end(),[](const auto& r){return r.second.material==Material::kit;});
        detail::put(b,p,certified?5:basalt?4:coupled?3:kit?2:1,2);detail::put(b,p,0,2);detail::put(b,p,scope(),8);
        detail::put(b,p,inner.size(),4);detail::put(b,p,items_.size(),4);detail::put(b,p,receipts_.size(),4);
        std::copy(inner.begin(),inner.end(),b.begin()+static_cast<std::ptrdiff_t>(p));p+=inner.size();
        for(const auto& row:items_){
            const auto& i=row.second;detail::put(b,p,i.id,8);detail::put(b,p,static_cast<unsigned>(i.material),1);
            detail::put(b,p,i.origin.value,8);detail::put(b,p,i.origin_uid,4);detail::put(b,p,i.retired?1:0,1);
        }
        for(const auto& row:receipts_){
            const auto& r=row.second;detail::put(b,p,r.request.request.value,8);detail::put(b,p,r.request.item,8);
            detail::put(b,p,r.request.source.value,8);detail::put(b,p,r.request.destination.value,8);
            detail::put(b,p,r.source_uid,4);detail::put(b,p,r.result_uid,4);
            put_position(b,p,r.recovery);put_position(b,p,r.request.delivery);detail::put(b,p,static_cast<unsigned>(r.stage),1);
            if(coupled){detail::put(b,p,r.coupled?1:0,1);detail::put(b,p,r.enthalpy,4);}if(basalt)detail::put(b,p,r.basalt_units,1);
        }
        if(certified){
            detail::put(b,p,basalt_frontiers_.size(),4);detail::put(b,p,basalt_certificates_.size(),4);
            for(const auto& f:basalt_frontiers_){detail::put(b,p,f.first,8);detail::put(b,p,f.second,8);}
            for(const auto& c:basalt_certificates_){detail::put(b,p,c.first.first,8);detail::put(b,p,c.first.second,4);detail::put(b,p,c.second,4);}
        }
        detail::put(b,p,persistence_detail::crc32(b,b.size()-crc_size),4);return b;
    }
    static std::optional<PhysicalExchange> restore(const std::vector<std::uint8_t>& b){
        if(b.size()<header_size+crc_size || b.size()>checkpoint_max ||
           b[0]!='F'||b[1]!='E'||b[2]!='I'||b[3]!='1')return std::nullopt;
        std::size_t p=4;const auto version=detail::get(b,p,2);if((version!=1&&version!=2&&version!=3&&version!=4&&version!=5)||detail::get(b,p,2)!=0)return std::nullopt;
        const auto s=detail::get(b,p,8),len=detail::get(b,p,4),ni=detail::get(b,p,4),nr=detail::get(b,p,4);
        auto cp=b.size()-crc_size;
        const auto fixed=header_size+len+ni*item_size+nr*(receipt_size+(version>=3?5:0)+(version>=4?1:0))+crc_size;
        if(!s || len>LocalWorldSet::checkpoint_max || ni>capacity || nr>capacity ||
           (version==5?b.size()<fixed+8:b.size()!=fixed) ||
           detail::get(b,cp,4)!=persistence_detail::crc32(b,b.size()-crc_size))return std::nullopt;
        std::vector<std::uint8_t> inner(b.begin()+static_cast<std::ptrdiff_t>(p),b.begin()+static_cast<std::ptrdiff_t>(p+len));p+=len;
        auto a=LocalWorldSet::restore(inner);
        if(!a || a->scope()!=s)return std::nullopt;
        PhysicalExchange out(std::move(*a));std::set<std::uint64_t> retired;bool kit=false;
        for(std::uint64_t j=0;j<ni;++j){
            const auto id=detail::get(b,p,8);const auto m=static_cast<Material>(detail::get(b,p,1));
            const auto w=out.world(detail::get(b,p,8));const auto uid=detail::get(b,p,4),dead=detail::get(b,p,1);
            if(id!=j+1 || !(version==1?valid_material(m):valid_physical_material(m))||!out.adapter_.find(w)||!uid||uid>INT32_MAX||dead>1)return std::nullopt;
            kit|=m==Material::kit;
            out.items_.emplace(id,PhysicalIdentity{id,m,w,w,static_cast<std::int32_t>(uid),static_cast<std::int32_t>(uid),0,false});
            if(dead)retired.insert(id);
        }
        if(version<3&&kit!=(version==2))return std::nullopt;
        std::uint64_t prior=0;bool any_coupled=false,any_basalt=false;
        for(std::uint64_t j=0;j<nr;++j){
            const auto id=detail::get(b,p,8),item=detail::get(b,p,8);
            const auto from=out.world(detail::get(b,p,8)),to=out.world(detail::get(b,p,8));
            const auto source=detail::get(b,p,4),result=detail::get(b,p,4);
            const auto recovery=get_position(b,p),delivery=get_position(b,p);
            const auto stage=static_cast<TransferStage>(detail::get(b,p,1));
            const auto mode=version>=3?detail::get(b,p,1):0,q=version>=3?detail::get(b,p,4):0;
            const auto units=version>=4?detail::get(b,p,1):0;
            if(units>7||(units&&(!mode||q*7>330*units)))return std::nullopt;any_basalt|=units!=0;
            if(mode>1||(mode?q>coupled_enthalpy_max:q!=0))return std::nullopt;
            any_coupled|=mode!=0;
            if(!recovery||!delivery||id<=prior||!source||source>INT32_MAX||result>INT32_MAX||
               stage<TransferStage::transit||stage>TransferStage::cancelled||(stage==TransferStage::transit?result!=0:result==0))return std::nullopt;
            PhysicalRequest request{{s,id},item,from,to,*delivery};
            auto i=out.items_.find(item);
            if(!out.valid_request(request)||!out.within(from,*recovery)||i==out.items_.end()||
               i->second.transit||!same_world(i->second.owner,from)||i->second.uid!=static_cast<std::int32_t>(source))return std::nullopt;
            if(stage==TransferStage::transit){i->second.owner={};i->second.uid=0;i->second.transit=id;}
            else {
                if(stage==TransferStage::cancelled && result<=source)return std::nullopt;
                i->second.owner=stage==TransferStage::arrived?to:from;i->second.uid=static_cast<std::int32_t>(result);
            }
            out.receipts_.emplace(id,PhysicalReceipt{request,static_cast<std::int32_t>(source),static_cast<std::int32_t>(result),*recovery,stage,mode!=0,static_cast<std::uint32_t>(q),static_cast<std::uint32_t>(units)});
            prior=id;
        }
        if(version==5){
            const auto nf=detail::get(b,p,4),nc=detail::get(b,p,4);
            if(!nf||nf>LocalWorldSet::world_capacity||nc>nr||b.size()!=fixed+8+16*(nf+nc))return std::nullopt;
            std::uint64_t prior_world=0;
            for(std::uint64_t j=0;j<nf;++j){auto w=detail::get(b,p,8),total=detail::get(b,p,8);
                if(w<=prior_world||!out.adapter_.find(out.world(w)))return std::nullopt;
                out.basalt_frontiers_.emplace(w,total);prior_world=w;}
            NativeKey prior_key{};
            for(std::uint64_t j=0;j<nc;++j){auto w=detail::get(b,p,8),uid=detail::get(b,p,4),mass=detail::get(b,p,4);
                if(!uid||uid>INT32_MAX||mass>7||!out.basalt_frontiers_.count(w))return std::nullopt;
                NativeKey key{w,static_cast<int>(uid)};if(key<=prior_key)return std::nullopt;
                out.basalt_certificates_.emplace(key,static_cast<std::uint32_t>(mass));prior_key=key;}
        }else if(any_coupled!=(version>=3)||any_basalt!=(version==4))return std::nullopt;
        for(auto id:retired){auto& i=out.items_.at(id);if(i.transit)return std::nullopt;i.retired=true;i.owner={};i.uid=0;}
        if(!out.audit())return std::nullopt;
        return out;
    }
    bool load_snapshot(const std::vector<std::uint8_t>& b){
        auto candidate=restore(b);if(!candidate||candidate->scope()!=scope())return false;
        static_assert(std::is_nothrow_move_assignable_v<PhysicalExchange>,"publication must not throw");
        *this=std::move(*candidate);return true;
    }
};
static_assert(std::is_nothrow_move_assignable_v<PhysicalExchange>,"publication must not allocate or throw");
} // namespace fortress::coordinator
