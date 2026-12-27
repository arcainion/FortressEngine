#pragma once
// FE-007: trusted compacted production anchor and independently replayed tail.
#include "production_exchange.h"
#include <new>

namespace fortress::coordinator {
struct ClaimToken {
    WorldId world;
    std::uint64_t item{},epoch{};
    std::int32_t uid{},state{},worker{},destination{};
    friend bool operator==(const ClaimToken& a,const ClaimToken& b) noexcept {
        return same_world(a.world,b.world)&&std::tie(a.item,a.epoch,a.uid,a.state,a.worker,a.destination)==
            std::tie(b.item,b.epoch,b.uid,b.state,b.worker,b.destination);
    }
};
struct ConversionUnit {
    int recipe{};
    std::uint64_t first{},second{};
    TilePosition delivery;
};
class ProductionSession {
    struct Cancellation {
        std::uint64_t request{},world{};
        std::int32_t kind{};
        TilePosition position;
    };
    ProductionExchange segment_;
    std::vector<ProductionEvent> production_;
    std::vector<ClaimEvent> claims_;
    std::vector<Cancellation> cancellations_;
    std::uint64_t generation_{},commands_{},ticks_{};
    explicit ProductionSession(ProductionExchange&& p):segment_(std::move(p)){}
    WorldId world(std::uint64_t id) const noexcept {return {scope(),id,1};}
    static bool supported_kind(int k) noexcept {return k==0||k==1||k==3||k==4;}
    static bool production_kind(int k) noexcept {return k==1||k==3||k==4;}
    static bool claim_state(int s) noexcept {return s==1||s==2||s==5||s==6||s==7;}
    static bool job_claim(int s) noexcept {return s==5||s==6||s==7;}
    static std::vector<Cancellation> cancels(const ProductionExchange& p) {
        std::vector<Cancellation> result;
        for(const auto& c:p.journal_)if(c.op==ProductionExchange::Op::cancel_job)
            result.push_back({c.b,c.world,static_cast<std::int32_t>(c.a),c.position});
        return result;
    }
    static bool matches(const Cancellation& a,WorldId w,int kind,TilePosition p) noexcept {
        return a.world==w.value&&a.kind==kind&&a.position==p;
    }
    CustodyResult check_cancel(RequestId r,WorldId w,int kind,TilePosition at) const {
        std::uint64_t high=0;
        auto examine=[&](const auto& rows){
            for(const auto& c:rows) {
                if(c.request==r.value)return matches(c,w,kind,at)?CustodyResult::duplicate:CustodyResult::conflict;
                high=c.request;
            }
            return CustodyResult::accepted;
        };
        auto r0=examine(cancellations_);if(r0!=CustodyResult::accepted)return r0;
        r0=examine(cancels(segment_));if(r0!=CustodyResult::accepted)return r0;
        return r.value<=high?CustodyResult::out_of_order:CustodyResult::accepted;
    }
    bool within_caps(const ProductionExchange& p) const {
        return production_.size()+p.production_.size()<=archive_capacity&&
            claims_.size()+p.claims_.size()<=archive_capacity&&
            cancellations_.size()+cancels(p).size()<=cancel_capacity&&
            p.journal_.size()<=UINT64_MAX-commands_&&p.ticks_<=UINT64_MAX-ticks_;
    }
#ifdef FE007_TEST_FAULT_INJECTION
    static inline bool fail_publication_=false;
    static void publication_boundary(){if(fail_publication_)throw std::bad_alloc();}
#else
    static void publication_boundary() noexcept {}
#endif
    bool publish(ProductionExchange&& p) {
        if(!within_caps(p))return false;
        publication_boundary();
        segment_=std::move(p);return true;
    }
    template<class F> CustodyResult mutate(F&& f) {
        try {
            auto p=segment_.clone_current();if(!p)return CustodyResult::unavailable;
            const auto r=f(*p);if(r!=CustodyResult::accepted)return r;
            return publish(std::move(*p))?CustodyResult::accepted:CustodyResult::full;
        }catch(const std::bad_alloc&){return CustodyResult::unavailable;}
    }
    static void i32(std::vector<std::uint8_t>& b,std::size_t& p,int v) {
        detail::put(b,p,static_cast<std::uint32_t>(v),4);
    }
    static std::int32_t signed32(const std::vector<std::uint8_t>& b,std::size_t& p) {
        const auto u=detail::get(b,p,4);
        return static_cast<std::int32_t>(u<=INT32_MAX?static_cast<std::int64_t>(u):static_cast<std::int64_t>(u)-INT64_C(4294967296));
    }
    static void put_production(std::vector<std::uint8_t>& b,std::size_t& p,const ProductionEvent& x) {
        detail::put(b,p,x.world.value,8);detail::put(b,p,x.tick,4);
        for(int v:{x.recipe,x.worker,x.site,x.first_uid,x.second_uid,x.first_material,x.second_material,x.output_material})i32(b,p,v);
        detail::put(b,p,x.first,8);detail::put(b,p,x.second,8);detail::put(b,p,x.output,8);
        i32(b,p,x.output_uid);detail::put(b,p,x.fresh?1:0,1);
    }
    static void put_claim(std::vector<std::uint8_t>& b,std::size_t& p,const ClaimEvent& x) {
        detail::put(b,p,x.world.value,8);detail::put(b,p,x.tick,4);detail::put(b,p,x.item,8);
        for(int v:{x.uid,x.before,x.after,x.old_worker,x.new_worker,x.old_destination,x.new_destination})i32(b,p,v);
        detail::put(b,p,x.cancelled?1:0,1);
    }
    // Compacted records are trusted historical observations, not replayed
    // commands. Check binding/material consistency against the anchor before
    // accepting them; replay certification applies to the active FEP1 tail.
    bool audit_anchor() const {
        auto base=PhysicalExchange::restore(segment_.baseline_);
        if(!base||base->scope()!=scope()||!within_caps(segment_))return false;
        if(!generation_&&(commands_||ticks_||!production_.empty()||!claims_.empty()||!cancellations_.empty()))return false;
        if(generation_>commands_||ticks_/ProductionExchange::max_step>commands_||
           (ticks_/ProductionExchange::max_step==commands_&&ticks_%ProductionExchange::max_step))return false;
        using Key=std::pair<std::uint64_t,int>;
        std::map<Key,std::uint64_t> bindings;
        for(const auto& row:base->items_)bindings.emplace(Key{row.second.origin.value,row.second.origin_uid},row.first);
        for(const auto& row:base->receipts_) {
            const auto& r=row.second;
            if(r.stage!=TransferStage::transit)
                bindings.emplace(Key{(r.stage==TransferStage::arrived?r.request.destination:r.request.source).value,r.result_uid},r.request.item);
        }
        std::map<std::uint64_t,std::uint32_t> native_ticks;
        auto valid_tick=[&](WorldId w,std::uint32_t tick){
            if(!same_world(w,world(w.value))||!w.value)return false;
            auto it=native_ticks.find(w.value);
            if(it==native_ticks.end()) {
                auto inv=base->adapter().inventory(w);if(!inv)return false;
                it=native_ticks.emplace(w.value,inv->aggregate.tick).first;
            }
            return tick<=it->second;
        };
        auto bound=[&](WorldId w,int uid,std::uint64_t id){
            auto it=bindings.find({w.value,uid});return uid>0&&id&&it!=bindings.end()&&it->second==id;
        };
        std::map<std::uint64_t,int> material;
        std::set<std::uint64_t> dead;
        std::map<std::uint64_t,std::uint32_t> last_tick;
        auto input=[&](std::uint64_t id,int m){
            if(dead.count(id))return false;
            auto r=material.emplace(id,m);return r.second||r.first->second==m;
        };
        for(const auto& e:production_) {
            DFRecipe r{};
            if(!valid_tick(e.world,e.tick)||e.tick<last_tick[e.world.value]||!production_kind(e.recipe)||
               df_get_recipe(e.recipe,&r)||e.first_material!=r.first||e.second_material!=r.second||
               e.output_material!=r.output||!bound(e.world,e.first_uid,e.first)||
               !bound(e.world,e.output_uid,e.output)||!input(e.first,e.first_material))return false;
            last_tick[e.world.value]=e.tick;
            if(r.second) {
                if(e.second==e.first||!bound(e.world,e.second_uid,e.second)||!input(e.second,e.second_material))return false;
                dead.insert(e.second);
            }else if(e.second||e.second_uid)return false;
            if(e.fresh) {
                if(e.worker||e.site||e.output<=e.first||e.output<=e.second||e.output_uid<=e.first_uid||
                   e.output_uid<=e.second_uid||material.count(e.output))return false;
                auto item=base->item(e.output);
                if(!item||!same_world(item->origin,e.world)||item->origin_uid!=e.output_uid)return false;
                dead.insert(e.first);
            }else if(e.worker<=0||e.site<0||e.output!=e.first||e.output_uid!=e.first_uid)return false;
            material[e.output]=e.output_material;
        }
        for(const auto& row:material) {
            auto i=base->item(row.first);
            if(!i||static_cast<int>(i->material)!=row.second||(dead.count(row.first)&&!i->retired))return false;
        }
        last_tick.clear();
        std::map<Key,ClaimEvent> last_claim;
        for(const auto& e:claims_) {
            if(!valid_tick(e.world,e.tick)||e.tick<last_tick[e.world.value]||!bound(e.world,e.uid,e.item)||
               e.before<0||e.before>13||e.after<-1||e.after>13||
               (!claim_state(e.before)&&!claim_state(e.after))||e.old_worker<0||e.new_worker<0||
               e.old_destination<-1||e.new_destination<-1||
               (claim_state(e.before)&&(!e.old_worker||e.old_destination<0))||
               (claim_state(e.after)&&(!e.new_worker||e.new_destination<0))||
               (e.after==-1&&(e.new_worker||e.new_destination!=-1))||
               (e.cancelled&&(!job_claim(e.before)||e.after!=0||e.new_worker||e.new_destination!=-1))||
               (e.before==e.after&&e.old_worker==e.new_worker&&e.old_destination==e.new_destination))return false;
            last_tick[e.world.value]=e.tick;
            const Key k{e.world.value,e.uid};
            auto it=last_claim.find(k);
            if(it!=last_claim.end()&&claim_state(it->second.after)&&
               std::tie(e.before,e.old_worker,e.old_destination)!=std::tie(it->second.after,it->second.new_worker,it->second.new_destination))return false;
            last_claim[k]=e;
        }
        for(const auto& row:last_claim)if(claim_state(row.second.after)) {
            const auto& e=row.second;
            auto i=base->item(e.item);auto observed=base->observed(e.world,e.uid);
            if(!i||i->retired||i->transit||!same_world(i->owner,e.world)||i->uid!=e.uid||!observed||
               std::tie(observed->state,observed->worker,observed->destination)!=std::tie(e.after,e.new_worker,e.new_destination))return false;
        }
        std::uint64_t high=0;
        for(const auto& c:cancellations_) {
            if(c.request<=high||!supported_kind(c.kind)||!base->within(world(c.world),c.position))return false;
            high=c.request;
        }
        for(const auto& c:cancels(segment_)){if(c.request<=high)return false;high=c.request;}
        return cancellations_.size()<=commands_;
    }
public:
    static constexpr std::size_t archive_capacity=65536,cancel_capacity=4096,batch_capacity=64;
    static constexpr std::size_t header_size=56,production_size=73,claim_size=49,cancel_size=32,crc_size=4;
    static constexpr std::size_t checkpoint_max=header_size+archive_capacity*(production_size+claim_size)+cancel_capacity*cancel_size+
        ProductionExchange::checkpoint_max+crc_size;
    // MSVC tree containers may allocate a sentinel on move construction.
    ProductionSession(ProductionSession&&)=default;
    ProductionSession& operator=(ProductionSession&&)=default;
#ifdef FE007_TEST_FAULT_INJECTION
    static void fail_before_publication(bool yes) noexcept {fail_publication_=yes;}
#endif
    static std::optional<ProductionSession> migrate(const std::vector<std::uint8_t>& fep1) {
        auto p=ProductionExchange::restore(fep1);if(!p)return std::nullopt;
        ProductionSession result(std::move(*p));if(!result.audit_anchor())return std::nullopt;return result;
    }
    Scope scope() const noexcept{return segment_.scope();}
    const ProductionExchange& segment() const noexcept{return segment_;}
    std::uint64_t generation() const noexcept{return generation_;}
    std::uint64_t command_count() const noexcept{return commands_+segment_.journal_.size();}
    std::uint64_t tick_count() const noexcept{return ticks_+segment_.ticks_;}
    std::vector<ProductionEvent> production() const {
        auto rows=production_;rows.insert(rows.end(),segment_.production_.begin(),segment_.production_.end());return rows;
    }
    std::vector<ClaimEvent> claims() const {
        auto rows=claims_;rows.insert(rows.end(),segment_.claims_.begin(),segment_.claims_.end());return rows;
    }
    // A token is an optimistic observation, not a second reservation owner.
    // Every observable claim transition increments its item's epoch; a
    // different native binding also always invalidates the token.
    std::optional<ClaimToken> claim_token(std::uint64_t id) const {
        auto i=segment_.exchange_.item(id);
        if(!i||i->retired||i->transit)return std::nullopt;
        auto p=segment_.exchange_.observed(i->owner,i->uid);
        if(!p||!claim_state(p->state)||p->worker<=0)return std::nullopt;
        std::uint64_t epoch=1;
        for(const auto& e:claims_)if(e.item==id)++epoch;
        for(const auto& e:segment_.claims_)if(e.item==id)++epoch;
        return ClaimToken{i->owner,id,epoch,i->uid,p->state,p->worker,p->destination};
    }
    CustodyResult cancel_claim(RequestId request,const ClaimToken& token,int kind,TilePosition at) {
        if(!request.valid()||request.scope!=scope()||!same_world(token.world,world(token.world.value))||
           !supported_kind(kind)||!segment_.exchange_.within(token.world,at))return CustodyResult::invalid;
        try {
            const auto prior=check_cancel(request,token.world,kind,at);
            if(prior!=CustodyResult::accepted)return prior;
            auto current=claim_token(token.item);
            if(!current||!(*current==token)||!job_claim(token.state))return CustodyResult::unavailable;
            auto image=segment_.exchange_.adapter().native_checkpoint(token.world);
            if(!image)return CustodyResult::unavailable;
            NativeWorld native(df_load(image->data(),static_cast<std::uint32_t>(image->size())));
            if(!native)return CustodyResult::unavailable;
            int n=df_copy_construction(native.get(),nullptr,0);if(n<0||n>262144)return CustodyResult::unavailable;
            std::vector<DFConstruction> jobs(static_cast<std::size_t>(n));
            if(df_copy_construction(native.get(),jobs.data(),n)!=n)return CustodyResult::unavailable;
            auto j=std::find_if(jobs.begin(),jobs.end(),[&](const auto& x){
                return x.worker==token.worker&&x.kind==kind&&x.x==at.x&&x.y==at.y&&x.z==at.z;
            });
            if(j==jobs.end())return CustodyResult::unavailable;
            return mutate([&](ProductionExchange& p){return p.cancel_job(request,token.world,kind,at);});
        }catch(const std::bad_alloc&){return CustodyResult::unavailable;}
    }
    std::optional<std::uint64_t> enroll(WorldId w,int uid) {
        try {
            if(!same_world(w,world(w.value))||uid<=0)return std::nullopt;
            auto existing=ProductionExchange::tracked(segment_.exchange_,w,uid);if(existing)return existing;
            auto p=segment_.clone_current();if(!p)return std::nullopt;
            auto id=p->enroll(w,uid);if(!id||!publish(std::move(*p)))return std::nullopt;return id;
        }catch(const std::bad_alloc&){return std::nullopt;}
    }
    bool step(WorldId w,std::uint32_t ticks) {
        return mutate([&](ProductionExchange& p){return p.step(w,ticks)?CustodyResult::accepted:CustodyResult::unavailable;})==CustodyResult::accepted;
    }
    CustodyResult depart(const PhysicalRequest& r){return mutate([&](ProductionExchange& p){return p.depart(r);});}
    CustodyResult settle(RequestId r,TransferStage s){return mutate([&](ProductionExchange& p){return p.settle(r,s);});}
    // Canonical independent recipe units within a single staged transaction.
    // Reject duplicate original inputs and do not permit a newly created
    // output to be fed back into this same batch.
    CustodyResult transform_batch(WorldId w,const std::vector<ConversionUnit>& units) {
        if(!same_world(w,world(w.value))||units.empty()||units.size()>batch_capacity)return CustodyResult::invalid;
        try {
            std::set<std::uint64_t> inputs;
            const auto high=segment_.exchange_.item_count();
            for(const auto& u:units) {
                if(!production_kind(u.recipe)||!u.first||u.first>high||!inputs.insert(u.first).second||
                   (u.second&&(u.second>high||!inputs.insert(u.second).second))||
                   !segment_.exchange_.within(w,u.delivery))return CustodyResult::invalid;
            }
            return mutate([&](ProductionExchange& p){
                for(const auto& u:units) {
                    auto r=p.execute({ProductionExchange::Op::transform,w.value,static_cast<std::uint64_t>(u.recipe),u.first,u.second,u.delivery});
                    if(r!=CustodyResult::accepted)return r;
                }
                return CustodyResult::accepted;
            });
        }catch(const std::bad_alloc&){return CustodyResult::unavailable;}
    }
    // Compaction resets replay limits only. Preserve all claim/provenance
    // records and cancellation receipts; fail closed if archival capacity is
    // exhausted. No implicit eviction of history or identity reuse.
    bool compact() {
        try {
            if(!segment_.command_count()||generation_==UINT64_MAX||!within_caps(segment_))return false;
            auto next=ProductionExchange::migrate(segment_.exchange_.snapshot());if(!next)return false;
            auto prod=production();auto claim_rows=claims();auto cancelled=cancellations_;
            auto tail=cancels(segment_);cancelled.insert(cancelled.end(),tail.begin(),tail.end());
            ProductionSession staged(std::move(*next));
            staged.generation_=generation_+1;staged.commands_=command_count();staged.ticks_=tick_count();
            staged.production_=std::move(prod);staged.claims_=std::move(claim_rows);staged.cancellations_=std::move(cancelled);
            if(!staged.audit_anchor())return false;
            publication_boundary();
            *this=std::move(staged);return true;
        }catch(const std::bad_alloc&){return false;}
    }
    std::vector<std::uint8_t> snapshot() const {
        auto child=segment_.snapshot();
        std::vector<std::uint8_t> b(header_size+production_.size()*production_size+claims_.size()*claim_size+
            cancellations_.size()*cancel_size+child.size()+crc_size);
        std::size_t p=0;for(auto c:std::array<std::uint8_t,4>{'F','E','P','2'})b[p++]=c;
        detail::put(b,p,2,2);detail::put(b,p,0,2);detail::put(b,p,scope(),8);
        detail::put(b,p,generation_,8);detail::put(b,p,commands_,8);detail::put(b,p,ticks_,8);
        detail::put(b,p,production_.size(),4);detail::put(b,p,claims_.size(),4);detail::put(b,p,cancellations_.size(),4);detail::put(b,p,child.size(),4);
        for(const auto& e:production_)put_production(b,p,e);
        for(const auto& e:claims_)put_claim(b,p,e);
        for(const auto& c:cancellations_){
            detail::put(b,p,c.request,8);detail::put(b,p,c.world,8);i32(b,p,c.kind);PhysicalExchange::put_position(b,p,c.position);
        }
        std::copy(child.begin(),child.end(),b.begin()+static_cast<std::ptrdiff_t>(p));p+=child.size();
        detail::put(b,p,persistence_detail::crc32(b,b.size()-crc_size),4);return b;
    }
    static std::optional<ProductionSession> restore(const std::vector<std::uint8_t>& b) {
        try {
            if(b.size()<header_size+crc_size||b.size()>checkpoint_max||b[0]!='F'||b[1]!='E'||b[2]!='P'||b[3]!='2')return std::nullopt;
            std::size_t p=4;if(detail::get(b,p,2)!=2||detail::get(b,p,2)!=0)return std::nullopt;
            const auto s=detail::get(b,p,8),g=detail::get(b,p,8),n=detail::get(b,p,8),t=detail::get(b,p,8);
            const auto np=detail::get(b,p,4),nc=detail::get(b,p,4),nx=detail::get(b,p,4),len=detail::get(b,p,4);
            auto cp=b.size()-crc_size;
            if(!s||np>archive_capacity||nc>archive_capacity||nx>cancel_capacity||len>ProductionExchange::checkpoint_max||
               b.size()!=header_size+np*production_size+nc*claim_size+nx*cancel_size+len+crc_size||
               detail::get(b,cp,4)!=persistence_detail::crc32(b,b.size()-crc_size))return std::nullopt;
            const auto child_at=header_size+np*production_size+nc*claim_size+nx*cancel_size;
            auto child=ProductionExchange::restore(std::vector<std::uint8_t>(b.begin()+static_cast<std::ptrdiff_t>(child_at),b.end()-4));
            if(!child||child->scope()!=s)return std::nullopt;
            ProductionSession out(std::move(*child));out.generation_=g;out.commands_=n;out.ticks_=t;
            for(std::uint64_t k=0;k<np;++k) {
                ProductionEvent e{};e.world=out.world(detail::get(b,p,8));e.tick=static_cast<std::uint32_t>(detail::get(b,p,4));
                e.recipe=signed32(b,p);e.worker=signed32(b,p);e.site=signed32(b,p);e.first_uid=signed32(b,p);e.second_uid=signed32(b,p);
                e.first_material=signed32(b,p);e.second_material=signed32(b,p);e.output_material=signed32(b,p);
                e.first=detail::get(b,p,8);e.second=detail::get(b,p,8);e.output=detail::get(b,p,8);e.output_uid=signed32(b,p);
                auto f=detail::get(b,p,1);if(f>1)return std::nullopt;e.fresh=f!=0;out.production_.push_back(e);
            }
            for(std::uint64_t k=0;k<nc;++k) {
                ClaimEvent e{};e.world=out.world(detail::get(b,p,8));e.tick=static_cast<std::uint32_t>(detail::get(b,p,4));e.item=detail::get(b,p,8);
                e.uid=signed32(b,p);e.before=signed32(b,p);e.after=signed32(b,p);e.old_worker=signed32(b,p);
                e.new_worker=signed32(b,p);e.old_destination=signed32(b,p);e.new_destination=signed32(b,p);
                auto f=detail::get(b,p,1);if(f>1)return std::nullopt;e.cancelled=f!=0;out.claims_.push_back(e);
            }
            for(std::uint64_t k=0;k<nx;++k) {
                Cancellation c{};c.request=detail::get(b,p,8);c.world=detail::get(b,p,8);c.kind=signed32(b,p);
                auto position=PhysicalExchange::get_position(b,p);if(!position)return std::nullopt;c.position=*position;out.cancellations_.push_back(c);
            }
            if(p!=child_at||!out.audit_anchor()||out.snapshot()!=b)return std::nullopt;
            return out;
        }catch(const std::bad_alloc&){return std::nullopt;}
    }
    bool load_snapshot(const std::vector<std::uint8_t>& b) {
        auto candidate=restore(b);if(!candidate||candidate->scope()!=scope())return false;
        *this=std::move(*candidate);return true;
    }
};
static_assert(std::is_nothrow_move_assignable_v<ProductionSession>,"publication must not allocate or throw");
} // namespace fortress::coordinator
