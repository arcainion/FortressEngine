#pragma once
// FE-006: opt-in, replay-certified native v11 production and reservation ledger.
#include "physical_exchange.h"

namespace fortress::coordinator {
struct ProductionEvent {
    WorldId world;
    std::uint32_t tick{};
    std::int32_t recipe{}, worker{}, site{}, first_uid{}, second_uid{};
    std::int32_t first_material{}, second_material{}, output_material{};
    std::uint64_t first{}, second{}; // input canonical identities
    std::uint64_t output{}; // primary for native in-place, new identity for explicit conversion
    std::int32_t output_uid{};
    bool fresh{};
};
struct ProductionReconciliation {
    std::size_t live{}, transit{}, retired{};
    std::array<std::size_t,8> live_by_material{}, transit_by_material{};
    std::uint64_t transit_enthalpy{},transit_basalt_units{};
};
struct ClaimEvent {
    WorldId world;
    std::uint32_t tick{};
    std::uint64_t item{};
    std::int32_t uid{}, before{}, after{}, old_worker{}, new_worker{}, old_destination{}, new_destination{};
    bool cancelled{};
};
class ProductionExchange {
    friend class ProductionSession;
    friend class UnifiedProductionSession;
    enum class Op : std::uint8_t { enroll=1, step=2, depart=3, arrive=4, cancel=5, cancel_job=6, transform=7 };
    struct Command {
        Op op{};
        std::uint64_t world{}, a{}, b{}, c{};
        TilePosition position{};
    };
    PhysicalExchange exchange_;
    std::vector<std::uint8_t> baseline_;
    std::vector<Command> journal_;
    std::vector<ProductionEvent> production_;
    std::vector<ClaimEvent> claims_;
    std::uint32_t ticks_{};
    static constexpr std::int32_t absent=-1;
    static bool reserved(const DFItem& i) noexcept {
        return i.state==1||i.state==2||i.state==5||i.state==6||i.state==7;
    }
    static const DFItem* lookup(const NativeInventory& n,int uid) {
        auto it=std::lower_bound(n.items.begin(),n.items.end(),uid,[](const DFItem& a,int b){return a.id<b;});
        return it!=n.items.end()&&it->id==uid?&*it:nullptr;
    }
    static bool owned(const PhysicalIdentity& i,WorldId w) noexcept {
        return !i.retired&&!i.transit&&same_world(i.owner,w);
    }
    static std::uint64_t tracked(const PhysicalExchange& e,WorldId w,int uid) {
        for(const auto& row:e.items_)if(owned(row.second,w)&&row.second.uid==uid)return row.first;
        return 0;
    }
    static bool claim_equal(const DFItem& a,const DFItem& b) noexcept {
        return a.state==b.state&&a.worker==b.worker&&a.destination==b.destination;
    }
    static void claim(std::vector<ClaimEvent>& events,WorldId w,std::uint32_t tick,
                      std::uint64_t id,const DFItem& a,const DFItem* b,bool cancelled=false) {
        if((reserved(a)||(b&&reserved(*b)))&&(!b||!claim_equal(a,*b)))
            events.push_back({w,tick,id,a.id,a.state,b?b->state:absent,a.worker,b?b->worker:0,a.destination,b?b->destination:-1,cancelled});
    }
    // Reserve/consume are native actions, not fabricated coordinator locks.
    // The pre-step construction row supplies the exact primary UID; v11
    // allows exactly one construction job per worker and a second input in
    // states 5/6 sharing that worker and destination. Verify the recipe and
    // completion-counter delta, then reconcile all tracked units.
    static bool tick(PhysicalExchange& e,WorldId w,std::vector<ProductionEvent>& prod,
                     std::vector<ClaimEvent>& claims,std::vector<DFNativeProductionEvent>* trace=nullptr) {
        auto image=e.adapter_.native_checkpoint(w);auto before=e.adapter_.inventory(w);
        if(!image||!PhysicalExchange::material_envelope(*image)||!before||!before->stable_item_ids)return false;
        NativeWorld raw(df_load(image->data(),static_cast<std::uint32_t>(image->size())));
        DFStats s{};DFEconomyStats econ{};
        if(!raw||df_get_stats(raw.get(),&s)||df_get_economy_stats(raw.get(),&econ))return false;
        int count=df_copy_construction(raw.get(),nullptr,0);
        if(count<0||count>262144)return false;
        std::vector<DFConstruction> jobs(static_cast<std::size_t>(count));
        if(df_copy_construction(raw.get(),jobs.data(),count)!=count)return false;
        if(trace){
            std::vector<DFNativeProductionEvent> rows(8192);int n=-1;
            if(df_step_production_trace(raw.get(),rows.data(),8192,&n)||n<0||n>8192)return false;
            auto& entry=e.adapter_.worlds_.at(w.value);
            DFStats advanced{};
            if(!e.adapter_.reconciled(entry,raw.get())||df_get_stats(raw.get(),&advanced)||advanced.tick!=s.tick+1)return false;
            trace->insert(trace->end(),rows.begin(),rows.begin()+n);
            entry.native=std::move(raw);
        }else if(!e.adapter_.step(w,1))return false;
        auto after=e.adapter_.inventory(w);auto next=e.adapter_.native_checkpoint(w);
        if(!after||!next||!PhysicalExchange::material_envelope(*next)||!after->stable_item_ids)return false;
        NativeWorld post(df_load(next->data(),static_cast<std::uint32_t>(next->size())));
        DFEconomyStats end{};
        if(!post||df_get_economy_stats(post.get(),&end))return false;
        std::set<int> transformed, consumed;
        std::array<std::uint32_t,8> certified{};
        for(const auto& j:jobs) {
            if(!j.worker||j.kind<1||j.kind>4)continue;
            const auto* first=lookup(*before,j.item);
            if(!first||!reserved(*first)||first->worker!=j.worker)continue;
            DFRecipe recipe{};
            if(df_get_recipe(j.kind,&recipe)||first->type!=recipe.first)continue;
            const auto* output=lookup(*after,first->id);
            const DFItem* second=nullptr;
            if(recipe.second) {
                for(const auto& row:before->items)if(row.id!=first->id&&row.worker==j.worker&&
                    row.destination==first->destination&&(row.state==5||row.state==6)&&row.type==recipe.second) {
                    if(second)return false;
                    second=&row;
                }
                if(!second)return false;
            }
            auto f=tracked(e,w,first->id),t=second?tracked(e,w,second->id):0;
            if(!f&&!t)continue;
            if(!output||output->type!=recipe.output){
                if(!output||(second&&!lookup(*after,second->id)))return false;
                continue;
            }
            if((j.kind==2&&!trace)||(second&&lookup(*after,second->id)))return false;
            if(j.progress+1!=j.total||j.total!=recipe.ticks||output->quantity!=1||
               output->state!=0||output->worker||output->destination!=-1||
               !transformed.insert(first->id).second||
               (second&&!consumed.insert(second->id).second))return false;
            // Adopt a formerly untracked counterpart directly from the verified
            // pre-tick observation. Its former native UID is never reused.
            auto adopt=[&](const DFItem& row,std::uint64_t id){
                if(id)return id;
                if(e.items_.size()>=PhysicalExchange::capacity||row.quantity!=1)return std::uint64_t(0);
                auto fresh=std::uint64_t(e.items_.size()+1);
                e.items_.emplace(fresh,PhysicalIdentity{fresh,static_cast<Material>(row.type),w,w,row.id,row.id,0,false});
                return fresh;
            };
            f=adopt(*first,f);if(second)t=adopt(*second,t);
            if(!f||(second&&!t))return false;
            ++certified[static_cast<std::size_t>(j.kind)];
            prod.push_back({w,s.tick+1,j.kind,j.worker,j.id,first->id,second?second->id:0,recipe.first,recipe.second,recipe.output,f,t,f,first->id,false});
        }
        for(std::size_t k=0;k<certified.size();++k)
            if(end.completed[k]<econ.completed[k]||certified[k]>end.completed[k]-econ.completed[k])return false;
        for(auto& row:e.items_) {
            auto& i=row.second;if(!owned(i,w))continue;
            const auto* a=lookup(*before,i.uid);const auto* b=lookup(*after,i.uid);
            if(!a||a->quantity!=1||a->type!=static_cast<int>(i.material))return false;
            claim(claims,w,s.tick+1,i.id,*a,b);
            if(!b) {i.retired=true;i.owner={};i.uid=0;}
            else {
                if(b->quantity!=1)return false;
                if(b->type!=a->type) {
                    if(!transformed.count(a->id)||!valid_physical_material(static_cast<Material>(b->type)))return false;
                    i.material=static_cast<Material>(b->type);
                }
            }
        }
        return e.audit();
    }
    // Reuse the authoritative v11 cancellation path. Unlike transfer escrow,
    // cancellation releases real native worker claims without extracting stock.
    static bool cancel_native_job(PhysicalExchange& e,WorldId w,int kind,TilePosition at,
                                  std::vector<ClaimEvent>& claims,std::vector<DFNativeProductionEvent>* trace=nullptr) {
        if(kind!=0&&kind!=1&&kind!=3&&kind!=4&&!(trace&&kind==2))return false;
        auto image=e.adapter_.native_checkpoint(w);auto before=e.adapter_.inventory(w);
        if(!image||!PhysicalExchange::material_envelope(*image)||!before||!before->stable_item_ids)return false;
        auto raw=LocalWorldSet::native_load(*image);DFStats stats{};
        if(!raw||df_get_stats(raw.get(),&stats))return false;
        int n=df_copy_construction(raw.get(),nullptr,0);
        if(n<0||n>262144)return false;
        std::vector<DFConstruction> jobs(static_cast<std::size_t>(n));
        if(df_copy_construction(raw.get(),jobs.data(),n)!=n)return false;
        auto j=std::find_if(jobs.begin(),jobs.end(),[&](const DFConstruction& x){
            return x.x==at.x&&x.y==at.y&&x.z==at.z&&x.kind==kind;
        });
        if(j==jobs.end())return false;
        if(trace){
            std::vector<DFNativeProductionEvent> rows(8192);int written=-1;
            if(df_cancel_production_trace(raw.get(),kind,at.x,at.y,at.z,rows.data(),8192,&written)||written<0||written>8192)return false;
            trace->insert(trace->end(),rows.begin(),rows.begin()+written);
        }else if(df_cancel_wall(raw.get(),at.x,at.y,at.z))return false;
        auto encoded=LocalWorldSet::native_save(raw.get());
        if(!encoded||!PhysicalExchange::material_envelope(*encoded))return false;
        auto canonical=LocalWorldSet::native_load(*encoded);
        auto& entry=e.adapter_.worlds_.at(w.value);
        if(!canonical||LocalWorldSet::native_save(canonical.get())!=encoded||
           !e.adapter_.reconciled(entry,canonical.get()))return false;
        entry.native=std::move(canonical);
        auto after=e.adapter_.inventory(w);
        if(!after||after->items.size()!=before->items.size())return false;
        for(const auto& a:before->items) {
            const auto* b=lookup(*after,a.id);
            if(!b||a.type!=b->type||a.quantity!=b->quantity)return false;
            const auto id=tracked(e,w,a.id);
            if(id)claim(claims,w,stats.tick,id,a,b,true);
        }
        return e.audit();
    }
    // FE-007 explicit conversion of actual loose native units. This is not
    // an autonomous workshop tick and does not modify native job counters.
    // The caller can stage several recipe units as one atomic batch.
    static bool transform_native(PhysicalExchange& e,WorldId w,int kind,
                                 std::uint64_t first,std::uint64_t second,
                                 TilePosition delivery,std::vector<ProductionEvent>& events) {
        if(kind!=1&&kind!=3&&kind!=4)return false;
        DFRecipe recipe{};
        if(df_get_recipe(kind,&recipe)||!first||first==second||
           (bool(recipe.second)!=bool(second))||!e.within(w,delivery)||e.items_.size()>=PhysicalExchange::capacity)return false;
        auto a=e.items_.find(first),b=e.items_.find(second);
        if(a==e.items_.end()||!owned(a->second,w)||static_cast<int>(a->second.material)!=recipe.first||
           (second&&(b==e.items_.end()||!owned(b->second,w)||static_cast<int>(b->second.material)!=recipe.second)))return false;
        auto image=e.adapter_.native_checkpoint(w);
        if(!image||!PhysicalExchange::material_envelope(*image))return false;
        auto raw=LocalWorldSet::native_load(*image);
        DFStats stats{};DFEconomyStats economy{};
        if(!raw||df_get_stats(raw.get(),&stats)||df_get_economy_stats(raw.get(),&economy))return false;
        const int u=a->second.uid,v=second?b->second.uid:0;
        if(df_extract_profile_material(raw.get(),u,recipe.first)||
           (second&&df_extract_profile_material(raw.get(),v,recipe.second)))return false;
        int uid=0;
        if(df_import_profile_material(raw.get(),recipe.output,delivery.x,delivery.y,delivery.z,&uid)||
           uid<=0||static_cast<std::uint32_t>(uid)<=economy.last_id)return false;
        auto encoded=LocalWorldSet::native_save(raw.get());
        if(!encoded||!PhysicalExchange::material_envelope(*encoded))return false;
        auto canonical=LocalWorldSet::native_load(*encoded);
        auto& entry=e.adapter_.worlds_.at(w.value);
        if(!canonical||LocalWorldSet::native_save(canonical.get())!=encoded||
           !e.adapter_.reconciled(entry,canonical.get()))return false;
        const auto output=std::uint64_t(e.items_.size()+1);
        e.items_.emplace(output,PhysicalIdentity{output,static_cast<Material>(recipe.output),w,w,uid,uid,0,false});
        auto retire=[](PhysicalIdentity& i){i.retired=true;i.owner={};i.uid=0;};
        retire(a->second);if(second)retire(b->second);
        entry.native=std::move(canonical);
        events.push_back({w,stats.tick,kind,0,0,u,v,recipe.first,recipe.second,recipe.output,
                          first,second,output,uid,true});
        return e.audit();
    }
    std::optional<ProductionExchange> clone_current() const {
        auto current=PhysicalExchange::restore(exchange_.snapshot());
        if(!current)return std::nullopt;
        ProductionExchange out(std::move(*current));out.baseline_=baseline_;out.journal_=journal_;
        out.production_=production_;out.claims_=claims_;out.ticks_=ticks_;return out;
    }
    explicit ProductionExchange(PhysicalExchange&& ex):exchange_(std::move(ex)),baseline_(exchange_.snapshot()){}
    WorldId world(std::uint64_t id) const noexcept {return {scope(),id,1};}
    static bool zero(TilePosition p) noexcept {return p==TilePosition{};}
    CustodyResult execute(const Command& c,std::uint64_t* enrolled=nullptr) {
        if(c.op==Op::cancel_job) {
            if(!c.b)return CustodyResult::invalid;
            std::uint64_t high=0;
            for(const auto& prior:journal_)if(prior.op==Op::cancel_job) {
                if(prior.b==c.b)return prior.world==c.world&&prior.a==c.a&&prior.position==c.position?
                    CustodyResult::duplicate:CustodyResult::conflict;
                high=prior.b;
            }
            if(c.b<=high)return CustodyResult::out_of_order;
        }
        const auto w=world(c.world);
        auto candidate=PhysicalExchange::restore(exchange_.snapshot());
        if(!candidate)return CustodyResult::unavailable;
        std::vector<ProductionEvent> prod;std::vector<ClaimEvent> claims;
        CustodyResult result=CustodyResult::invalid;
        std::uint32_t added_ticks=0;
        std::uint64_t id=0;
        switch(c.op) {
        case Op::enroll:
            if(!c.world||!c.a||c.a>INT32_MAX||c.b||c.c||!zero(c.position))return result;
            if((id=tracked(*candidate,w,static_cast<int>(c.a)))) {
                if(enrolled)*enrolled=id;
                return CustodyResult::duplicate;
            }
            if(auto i=candidate->enroll(w,static_cast<int>(c.a))){id=*i;result=CustodyResult::accepted;}
            else result=CustodyResult::unavailable;
            break;
        case Op::step:
            if(!c.world||!c.a||c.a>max_step||c.b||c.c||!zero(c.position))return result;
            if(c.a>tick_capacity-ticks_)return CustodyResult::full;
            for(std::uint64_t n=0;n<c.a;++n) {
                if(!tick(*candidate,w,prod,claims))return CustodyResult::unavailable;
                if(prod.size()+production_.size()>event_capacity||claims.size()+claims_.size()>event_capacity)return CustodyResult::full;
            }
            added_ticks=static_cast<std::uint32_t>(c.a);result=CustodyResult::accepted;
            break;
        case Op::depart:
            result=candidate->depart({{scope(),c.a},c.b,w,world(c.c),c.position});break;
        case Op::transform:
            if(!c.world||c.a>4||!c.b)return result;
            if(!transform_native(*candidate,w,static_cast<int>(c.a),c.b,c.c,c.position,prod))return CustodyResult::unavailable;
            if(prod.size()+production_.size()>event_capacity)return CustodyResult::full;
            result=CustodyResult::accepted;break;
        case Op::cancel_job:
            if(!c.world||c.a>4||!c.b||c.c)return result;
            if(!cancel_native_job(*candidate,w,static_cast<int>(c.a),c.position,claims))return CustodyResult::unavailable;
            if(claims.size()+claims_.size()>event_capacity)return CustodyResult::full;
            result=CustodyResult::accepted;break;
        case Op::arrive: case Op::cancel:
            if(c.world||c.b||c.c||!zero(c.position))return result;
            result=c.op==Op::arrive?candidate->arrive({scope(),c.a}):candidate->cancel({scope(),c.a});break;
        }
        if(result!=CustodyResult::accepted)return result;
        if(journal_.size()>=capacity)return CustodyResult::full;
        if(!candidate->audit())return CustodyResult::unavailable;
        // All allocating operations before publication.
        journal_.reserve(journal_.size()+1);
        production_.reserve(production_.size()+prod.size());
        claims_.reserve(claims_.size()+claims.size());
        journal_.push_back(c);
        production_.insert(production_.end(),prod.begin(),prod.end());
        claims_.insert(claims_.end(),claims.begin(),claims.end());
        ticks_+=added_ticks;exchange_=std::move(*candidate);
        if(enrolled)*enrolled=id;
        return result;
    }
    static void put_command(std::vector<std::uint8_t>& b,std::size_t& p,const Command& c) {
        detail::put(b,p,static_cast<unsigned>(c.op),1);detail::put(b,p,c.world,8);
        detail::put(b,p,c.a,8);detail::put(b,p,c.b,8);detail::put(b,p,c.c,8);
        PhysicalExchange::put_position(b,p,c.position);
    }
public:
    static constexpr std::size_t capacity=4096,event_capacity=65536,max_step=100,tick_capacity=8192;
    static constexpr std::size_t header_size=32,command_size=45,crc_size=4;
    static constexpr std::size_t checkpoint_max=header_size+2*PhysicalExchange::checkpoint_max+capacity*command_size+crc_size;
    // MSVC tree containers may allocate a sentinel on move construction.
    ProductionExchange(ProductionExchange&&)=default;
    ProductionExchange& operator=(ProductionExchange&&)=default;
    static std::optional<ProductionExchange> migrate(const std::vector<std::uint8_t>& b) {
        auto ex=PhysicalExchange::restore(b);if(!ex||ex->snapshot()!=b)return std::nullopt;
        return ProductionExchange(std::move(*ex));
    }
    Scope scope() const noexcept {return exchange_.scope();}
    const PhysicalExchange& exchange() const noexcept {return exchange_;}
    const std::vector<ProductionEvent>& production() const noexcept {return production_;}
    const std::vector<ClaimEvent>& claims() const noexcept {return claims_;}
    std::size_t command_count() const noexcept {return journal_.size();}
    // Counts only enrolled identities. Untracked native items and detached
    // FE-004 lots remain separate; recipe inputs retired by production are
    // counted as tombstones, not an outstanding physical custody obligation.
    std::optional<ProductionReconciliation> reconcile() const {
        if(!exchange_.audit())return std::nullopt;
        ProductionReconciliation r{};
        for(const auto& row:exchange_.items_){
            const auto& i=row.second;
            const auto m=static_cast<std::size_t>(i.material);
            if(i.retired)++r.retired;
            else if(i.transit){++r.transit;++r.transit_by_material[m];r.transit_enthalpy+=exchange_.receipts_.at(i.transit).enthalpy;r.transit_basalt_units+=exchange_.receipts_.at(i.transit).basalt_units;}
            else {++r.live;++r.live_by_material[m];}
        }
        return r;
    }
    std::optional<std::uint64_t> enroll(WorldId w,int uid) {
        if(!same_world(w,world(w.value))||uid<=0)return std::nullopt;
        auto prior=tracked(exchange_,w,uid);if(prior)return prior;
        std::uint64_t id=0;
        return execute({Op::enroll,w.value,static_cast<std::uint64_t>(uid),0,0,{}},&id)==CustodyResult::accepted?
            std::optional<std::uint64_t>(id):std::nullopt;
    }
    bool step(WorldId w,std::uint32_t ticks) {
        return same_world(w,world(w.value))&&execute({Op::step,w.value,ticks,0,0,{}})==CustodyResult::accepted;
    }
    CustodyResult cancel_job(RequestId request,WorldId w,int kind,TilePosition at) {
        if(!request.valid()||request.scope!=scope()||!same_world(w,world(w.value))||kind<0||!exchange_.within(w,at))return CustodyResult::invalid;
        return execute({Op::cancel_job,w.value,static_cast<std::uint64_t>(kind),request.value,0,at});
    }
    CustodyResult depart(const PhysicalRequest& r) {
        if(!r.request.valid()||r.request.scope!=scope()||!same_world(r.source,world(r.source.value))||
           !same_world(r.destination,world(r.destination.value)))return CustodyResult::invalid;
        return execute({Op::depart,r.source.value,r.request.value,r.item,r.destination.value,r.delivery});
    }
    CustodyResult settle(RequestId r,TransferStage stage) {
        if(!r.valid()||r.scope!=scope()||(stage!=TransferStage::arrived&&stage!=TransferStage::cancelled))return CustodyResult::invalid;
        return execute({stage==TransferStage::arrived?Op::arrive:Op::cancel,0,r.value,0,0,{}});
    }
    // FEP1 includes immutable FEI1 baseline, canonical ordered command stream,
    // and final FEI1 bytes. Restore independently replays every command and
    // recreates the complete production/claim history; compare final bytes.
    std::vector<std::uint8_t> snapshot() const {
        auto final=exchange_.snapshot();
        std::vector<std::uint8_t> b(header_size+baseline_.size()+journal_.size()*command_size+final.size()+crc_size);
        std::size_t p=0;for(auto c:std::array<std::uint8_t,4>{'F','E','P','1'})b[p++]=c;
        detail::put(b,p,1,2);detail::put(b,p,0,2);detail::put(b,p,scope(),8);
        detail::put(b,p,baseline_.size(),4);detail::put(b,p,journal_.size(),4);detail::put(b,p,final.size(),4);
        detail::put(b,p,ticks_,4);
        auto append=[&](const auto& data){std::copy(data.begin(),data.end(),b.begin()+static_cast<std::ptrdiff_t>(p));p+=data.size();};
        append(baseline_);for(const auto& c:journal_)put_command(b,p,c);append(final);
        detail::put(b,p,persistence_detail::crc32(b,b.size()-crc_size),4);return b;
    }
    static std::optional<ProductionExchange> restore(const std::vector<std::uint8_t>& b) {
        if(b.size()<header_size+crc_size||b.size()>checkpoint_max||b[0]!='F'||b[1]!='E'||b[2]!='P'||b[3]!='1')return std::nullopt;
        std::size_t p=4;if(detail::get(b,p,2)!=1||detail::get(b,p,2)!=0)return std::nullopt;
        const auto s=detail::get(b,p,8),base=detail::get(b,p,4),n=detail::get(b,p,4),final=detail::get(b,p,4),ticks=detail::get(b,p,4);
        auto cp=b.size()-crc_size;
        if(!s||base>PhysicalExchange::checkpoint_max||n>capacity||final>PhysicalExchange::checkpoint_max||ticks>tick_capacity||
           b.size()!=header_size+base+n*command_size+final+crc_size||
           detail::get(b,cp,4)!=persistence_detail::crc32(b,b.size()-crc_size))return std::nullopt;
        auto out=migrate(std::vector<std::uint8_t>(b.begin()+static_cast<std::ptrdiff_t>(p),b.begin()+static_cast<std::ptrdiff_t>(p+base)));
        if(!out||out->scope()!=s)return std::nullopt;
        p+=base;
        for(std::size_t k=0;k<n;++k) {
            auto op=detail::get(b,p,1),w=detail::get(b,p,8),a=detail::get(b,p,8),d=detail::get(b,p,8),c=detail::get(b,p,8);
            auto pos=PhysicalExchange::get_position(b,p);
            if(op<1||op>7||!pos||out->execute({static_cast<Op>(op),w,a,d,c,*pos})!=CustodyResult::accepted)return std::nullopt;
        }
        if(out->ticks_!=ticks||out->snapshot()!=b)return std::nullopt;
        return out;
    }
    bool load_snapshot(const std::vector<std::uint8_t>& b) {
        auto out=restore(b);if(!out||out->scope()!=scope())return false;
        *this=std::move(*out);return true;
    }
};
static_assert(std::is_nothrow_move_assignable_v<ProductionExchange>,"publication must not allocate or throw");
} // namespace fortress::coordinator
