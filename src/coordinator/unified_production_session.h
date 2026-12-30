#pragma once
// FE-009: FEP3 replay-certified successor; legacy FEP2 is an immutable anchor.
#include "production_session.h"
#include "native_production_trace.h"
#include "coupled_energy.h"
#include <iterator>

namespace fortress::coordinator {
class UnifiedProductionSession {
    friend class ArchivedProductionSession;
public:
    using Bytes=std::vector<std::uint8_t>;
    using Event=DFNativeProductionEvent;
    struct Token {
        WorldId world;std::uint64_t item{},epoch{};int uid{},recipe{},site{},state{},worker{},destination{};
        bool operator==(const Token& t)const noexcept{
            return same_world(world,t.world)&&std::tie(item,epoch,uid,recipe,site,state,worker,destination)==
                std::tie(t.item,t.epoch,t.uid,t.recipe,t.site,t.state,t.worker,t.destination);
        }
    };
    struct NutritionObservation {std::uint64_t epoch{};Event event{};};
    using RescueObservation=NutritionObservation;
    // Replayable environmental interventions; the subsequent native tick owns
    // any reservation release/reacquisition and emits authoritative receipts.
    enum class Environment : unsigned {heat=1,cool=2,water=3,drain=4,magma=5,drain_magma=6};
    struct VariableInput {std::uint64_t item{};int uid{},material{};std::uint32_t enthalpy{};};
    struct VariableProduction {
        WorldId world;std::uint32_t tick{};int recipe{},worker{},site{},material{},uid{};
        std::uint64_t output{};std::uint32_t enthalpy{};
        std::vector<VariableInput> inputs;
    };
    struct Record {
        unsigned op{};std::uint64_t world{},a{},b{},c{};TilePosition at{};
        std::vector<ConversionUnit> units;
        std::vector<Event> trace;
        std::vector<ProductionEvent> production;
        std::vector<VariableProduction> variable;
    };
    static constexpr std::size_t segment_capacity=4096,history_capacity=8192,event_capacity=65536,batch_capacity=64;
private:
    Bytes anchor_;
    PhysicalExchange state_;
    std::vector<Record> journal_;
    using Key=std::pair<std::uint64_t,int>;
    struct Epoch {std::uint64_t value{};Event event{};bool observed{};};
    std::map<Key,Epoch> epochs_;
    std::size_t segment_{},events_{};
    std::uint64_t generation_{};
#ifdef FE009_TEST_FAULT_INJECTION
    static inline bool fail_=false;
#endif
    UnifiedProductionSession(Bytes anchor,PhysicalExchange&& state):anchor_(std::move(anchor)),state_(std::move(state)){}
    WorldId world(std::uint64_t id)const noexcept{return {state_.scope(),id,1};}
    static void put(Bytes& b,std::uint64_t v,unsigned n=4){for(unsigned i=0;i<n;++i)b.push_back(std::uint8_t(v>>(8*i)));}
    static void pos(Bytes& b,TilePosition p){for(int v:{p.x,p.y,p.z})put(b,std::uint32_t(v));}
    static std::int32_t si(std::uint64_t v){return static_cast<std::int32_t>(v<=INT32_MAX?std::int64_t(v):std::int64_t(v)-INT64_C(4294967296));}
    static Bytes receipt(const Record& r){
        Bytes b;put(b,r.trace.size());put(b,r.production.size());
        for(const auto& e:r.trace){
            put(b,e.tick);put(b,e.sequence);
            for(int v:{e.kind,e.recipe,e.site,e.uid,e.before_type,e.after_type,e.before_state,e.after_state,
                e.before_worker,e.after_worker,e.before_destination,e.after_destination,e.secondary_uid})put(b,std::uint32_t(v));
        }
        for(const auto& e:r.production){
            put(b,e.world.value,8);put(b,e.tick);
            for(int v:{e.recipe,e.worker,e.site,e.first_uid,e.second_uid,e.first_material,e.second_material,e.output_material})put(b,std::uint32_t(v));
            for(auto v:{e.first,e.second,e.output})put(b,v,8);
            put(b,std::uint32_t(e.output_uid));put(b,e.fresh,1);
        }
        // Op12 alone extends receipt framing; legacy proofs remain byte-identical.
        if(r.op==12||r.op==13||r.op==14||r.op==16||r.op==17||r.op==18||r.op==20||r.op==22||r.op==24||r.op==25||r.op==27||r.op==29||r.op==30||r.op==33||r.op==34||r.op==39||(r.op==40||r.op==48)){
            put(b,r.variable.size());
            for(const auto& e:r.variable){
                put(b,e.world.value,8);put(b,e.tick);
                for(int v:{e.recipe,e.worker,e.site,e.material,e.uid})put(b,std::uint32_t(v));
                put(b,e.output,8);put(b,e.enthalpy);put(b,e.inputs.size());
                for(const auto& i:e.inputs){put(b,i.item,8);put(b,i.uid);put(b,i.material);put(b,i.enthalpy);}
            }
        }
        return b;
    }
    static bool batch(PhysicalExchange& ex,WorldId w,const std::vector<ConversionUnit>& units,std::vector<ProductionEvent>& prod){
        if(units.empty()||units.size()>batch_capacity||units.size()>PhysicalExchange::capacity-ex.items_.size())return false;
        auto image=ex.adapter_.native_checkpoint(w);if(!image||!PhysicalExchange::material_envelope(*image))return false;
        auto raw=LocalWorldSet::native_load(*image);DFStats stats{};DFEconomyStats econ{};
        if(!raw||df_get_stats(raw.get(),&stats)||df_get_economy_stats(raw.get(),&econ))return false;
        std::set<std::uint64_t> used;std::vector<DFMaterialConversion> native;
        for(const auto& u:units){
            DFRecipe r{};if((u.recipe!=1&&u.recipe!=2&&u.recipe!=3&&u.recipe!=4)||df_get_recipe(u.recipe,&r)||
                !u.first||bool(u.second)!=bool(r.second)||!used.insert(u.first).second||
                (u.second&&!used.insert(u.second).second)||!ex.within(w,u.delivery))return false;
            auto a=ex.item(u.first),b=ex.item(u.second);
            if(!a||!ProductionExchange::owned(*a,w)||int(a->material)!=r.first||
                (u.second&&(!b||!ProductionExchange::owned(*b,w)||int(b->material)!=r.second)))return false;
            native.push_back({u.recipe,a->uid,b?b->uid:0,u.delivery.x,u.delivery.y,u.delivery.z});
        }
        std::vector<int32_t> out(units.size());
        if(df_convert_material_batch(raw.get(),native.data(),int(native.size()),out.data(),int(out.size())))return false;
        auto& entry=ex.adapter_.worlds_.at(w.value);
        if(!ex.adapter_.reconciled(entry,raw.get()))return false;
        auto retire=[](PhysicalIdentity& i){i.retired=true;i.owner={};i.uid=0;};
        for(std::size_t n=0;n<units.size();++n){
            const auto& u=units[n];const auto& v=native[n];DFRecipe r{};if(df_get_recipe(u.recipe,&r))return false;
            if(out[n]<=0||std::uint32_t(out[n])<=econ.last_id||(n&&out[n]<=out[n-1]))return false;
            std::uint64_t id=ex.items_.size()+1;
            retire(ex.items_.at(u.first));if(u.second)retire(ex.items_.at(u.second));
            ex.items_.emplace(id,PhysicalIdentity{id,static_cast<Material>(r.output),w,w,out[n],out[n],0,false});
            prod.push_back({w,stats.tick,u.recipe,0,0,v.first_uid,v.second_uid,r.first,r.second,r.output,u.first,u.second,id,out[n],true});
        }
        entry.native=std::move(raw);return ex.audit();
    }
    // Coupled structural completions use fresh UIDs. The native completion
    // trace binds each input to its exact output and event-time enthalpy.
    static bool coupled_tick(PhysicalExchange& ex,WorldId w,std::vector<ProductionEvent>& prod,std::vector<Event>& trace,bool extended=false,std::vector<VariableProduction>* variable=nullptr){
        auto image=ex.adapter_.native_checkpoint(w);auto before=ex.adapter_.inventory(w);
        if(!image||!coupled_material_envelope(*image)||!before||!before->stable_item_ids)return false;
        const bool basalt=basalt_material_envelope(*image);
        // Only variable ticks on provenance-bearing worlds may change basalt lineage.
        if(basalt&&(!variable||!basalt_provenance_envelope(*image)))return false;
        auto raw=LocalWorldSet::native_load(*image);DFStats start{},end{};DFEconomyStats econ{};
        if(!raw||df_get_stats(raw.get(),&start)||df_get_economy_stats(raw.get(),&econ)||start.tick==UINT32_MAX)return false;
        auto energy=observe_coupled_energy(raw.get());if(!energy)return false;
        std::map<int,std::uint32_t> masses;
        PhysicalExchange::BasaltWindow history;
        std::vector<PhysicalExchange::BasaltMerge> merges;
        std::vector<Event> basalt_consumptions,harvests;
        std::set<int> harvested_uids;
        std::uint64_t harvested=0,active=0,imported=0,exported=0;
        if(basalt){
            auto h=PhysicalExchange::basalt_window(raw.get());if(!h)return false;history=std::move(*h);
            auto frontier=ex.basalt_frontiers_.find(w.value);
            if(frontier==ex.basalt_frontiers_.end()?history.total!=history.rows.size():frontier->second!=history.total)return false;
            if(df_get_basalt_recovery_stats(raw.get(),&harvested,&active)||df_get_basalt_custody_stats(raw.get(),&imported,&exported))return false;
            for(const auto& item:before->items){std::uint32_t mass=0;if(df_get_basalt_units(raw.get(),item.id,&mass))return false;masses.emplace(item.id,mass);}
        }
        trace.resize(8192);int count=-1;
        if(df_step_coupled_production_trace(raw.get(),trace.data(),8192,&count)||count<0||count>8192)return false;
        trace.resize(std::size_t(count));
        if(basalt){
            for(const auto& e:trace)if(e.kind==11)harvests.push_back(e);
            trace.erase(std::remove_if(trace.begin(),trace.end(),[](const auto& e){return e.kind==11||e.kind==9;}),trace.end());
            for(std::size_t i=0;i<trace.size();++i)trace[i].sequence=std::uint32_t(i);
        }
        auto final_energy=observe_coupled_energy(raw.get());
        auto encoded=LocalWorldSet::native_save(raw.get());auto& entry=ex.adapter_.worlds_.at(w.value);
        if(!final_energy||final_energy->total!=energy->total||!encoded||!coupled_material_envelope(*encoded)||
           df_audit_logistics(raw.get())||!ex.adapter_.reconciled(entry,raw.get())||
           df_get_stats(raw.get(),&end)||end.tick!=start.tick+1)return false;
        if(basalt){
            std::uint64_t h=0,a=0,i=0,e=0;
            auto current=PhysicalExchange::basalt_window(raw.get());
            if(!current||df_get_basalt_recovery_stats(raw.get(),&h,&a)||df_get_basalt_custody_stats(raw.get(),&i,&e)||h<harvested||i!=imported||e!=exported)return false;
            auto delta=PhysicalExchange::basalt_delta(history,*current);if(!delta)return false;merges=std::move(*delta);
            const bool certify=!harvests.empty()||current->total>current->rows.size()||ex.basalt_frontiers_.count(w.value);
            if(certify){
                // Use the exact pre-tick native image to establish the first frontier.
                if(!ex.basalt_frontiers_.count(w.value)){
                    auto prior=LocalWorldSet::native_load(*image);
                    if(!prior||!ex.certify_basalt(w,prior.get(),history))return false;
                }
                ex.basalt_frontiers_.at(w.value)=current->total;
            }
            auto update_certificate=[&](int uid,std::uint32_t mass){
                auto c=ex.basalt_certificates_.find({w.value,uid});
                if(c!=ex.basalt_certificates_.end())c->second=mass;
            };
            std::uint64_t recovered=0,recovered_energy=0;DFConfig cfg{};
            if(df_get_config(raw.get(),&cfg))return false;
            const auto tiles=std::uint64_t(cfg.width)*cfg.height*cfg.levels;
            for(const auto& ev:harvests){
                if(ev.uid<=0||ev.site<0||std::uint64_t(ev.site)>=tiles||ev.secondary_uid<0||std::uint64_t(ev.secondary_uid)>=tiles||
                   ev.recipe||ev.after_type!=1||ev.before_state<0||ev.before_state>=7||ev.before_type!=(ev.before_state?1:0)||
                   ev.after_state<=ev.before_state||ev.after_state>7||ev.before_destination!=ev.after_state-ev.before_state||
                   ev.after_destination<0||ev.after_destination>int(coupled_enthalpy_max)||ev.before_worker||ev.after_worker)return false;
                auto m=masses.find(ev.uid);
                if(!ev.before_state){
                    if(m!=masses.end()||std::uint32_t(ev.uid)<=econ.last_id)return false;
                    m=masses.emplace(ev.uid,0).first;
                }
                if(m==masses.end()||m->second!=std::uint32_t(ev.before_state))return false;
                m->second=std::uint32_t(ev.after_state);recovered+=std::uint32_t(ev.before_destination);
                recovered_energy+=std::uint32_t(ev.after_destination);
                harvested_uids.insert(ev.uid);update_certificate(ev.uid,m->second);
            }
            if(recovered!=h-harvested||final_energy->item_added<energy->item_added||final_energy->item_added-energy->item_added<recovered_energy||
               final_energy->lattice_removed<energy->lattice_removed||final_energy->lattice_removed-energy->lattice_removed<recovered_energy)return false;
            for(const auto& m:merges){
                // Compound same-UID harvest/haul ordering needs a unified native
                // event stream; do not infer it from the separate authorities.
                if(harvested_uids.count(int(m[1]))||harvested_uids.count(int(m[2])))return false;
                auto d=masses.find(int(m[1])),r=masses.find(int(m[2]));
                if(d==masses.end()||r==masses.end()||d->second!=m[6]||r->second!=m[7]||!m[4]||m[4]>d->second||m[4]>7-r->second)return false;
                d->second-=m[4];r->second+=m[4];update_certificate(d->first,d->second);update_certificate(r->first,r->second);
            }
            for(const auto& row:masses){std::uint32_t observed=0;if(df_get_basalt_units(raw.get(),row.first,&observed)||observed!=row.second)return false;}
        }
        entry.native=std::move(raw);
        auto after=ex.adapter_.inventory(w);if(!after||!after->stable_item_ids)return false;
        std::set<int> consumed,minted;
        auto adopt=[&](const DFItem& a){
            auto id=ProductionExchange::tracked(ex,w,a.id);if(id)return id;
            if(ex.items_.size()>=PhysicalExchange::capacity)return std::uint64_t(0);
            id=ex.items_.size()+1;ex.items_.emplace(id,PhysicalIdentity{id,static_cast<Material>(a.type),w,w,a.id,a.id,0,false});return id;
        };
        // Native geological authority mints/adopts the actual receiver UID.
        for(int uid:harvested_uids){
            const auto* item=ProductionExchange::lookup(*after,uid);
            if(!item||item->type!=1||item->quantity!=1||!adopt(*item))return false;
            if(!ProductionExchange::lookup(*before,uid)&&!minted.insert(uid).second)return false;
        }
        // Adopt the actual counterpart before resolving any same-tick production.
        // A fully merged donor is retired; a partial donor keeps its identity.
        for(const auto& m:merges){
            const auto* d=ProductionExchange::lookup(*before,int(m[1]));
            const auto* r=ProductionExchange::lookup(*before,int(m[2]));
            if(!d||!r||d->type!=1||r->type!=1)return false;
            if(ProductionExchange::tracked(ex,w,d->id)||ProductionExchange::tracked(ex,w,r->id)){
                auto di=adopt(*d),ri=adopt(*r);if(!di||!ri)return false;
                if(m[4]==m[6]){auto& item=ex.items_.at(di);item.retired=true;item.owner={};item.uid=0;}
            }
            if(m[4]==m[6]&&(ProductionExchange::lookup(*after,d->id)||!consumed.insert(d->id).second))return false;
        }
        for(std::size_t n=0;n<trace.size();){
            const auto& out=trace[n++];
            int recipe=out.recipe==4?3:extended&&out.recipe==3?1:extended&&out.recipe==5?4:variable&&out.recipe==6?2:0;DFRecipe spec{};
            if(!recipe||df_get_recipe(recipe,&spec))return false;
            if(out.recipe==5)spec.second=5;
            if(out.recipe==6)spec.second=6;
            const int primary_qty=out.recipe==6?2:1,secondary_qty=spec.second?1:0;
            if(out.kind!=6||out.after_type!=spec.output||
               out.uid<=0||std::uint32_t(out.uid)<=econ.last_id||out.secondary_uid!=primary_qty+secondary_qty||
               out.after_destination<0||out.after_destination>int(coupled_enthalpy_max)||
               !minted.insert(out.uid).second||n+std::size_t(out.secondary_uid)>trace.size())return false;
            const auto* output=ProductionExchange::lookup(*after,out.uid);
            if(!output||output->type!=spec.output||output->quantity!=1)return false;
            std::vector<std::pair<const DFItem*,std::uint32_t>> inputs;
            const DFItem* first=nullptr;const DFItem* second=nullptr;std::uint64_t q=0;int worker=0,primary=0,secondary=0;
            bool tracked=false;
            for(int j=0;j<out.secondary_uid;++j){
                const auto& in=trace[n++];
                auto* a=ProductionExchange::lookup(*before,in.uid);
                if(in.kind!=7||in.recipe!=out.recipe||in.site!=out.site||in.tick!=out.tick||in.secondary_uid!=out.uid||
                   in.after_destination<0||in.after_destination>int(coupled_enthalpy_max)||!a||a->quantity!=1||
                   a->type!=in.before_type||ProductionExchange::lookup(*after,in.uid)||!consumed.insert(in.uid).second)return false;
                if(a->type==spec.first&&primary<primary_qty){++primary;if(!first)first=a;}
                else if(spec.second&&a->type==spec.second&&secondary<secondary_qty){++secondary;second=a;}
                else return false;
                if(basalt&&harvested_uids.count(in.uid))return false;
                if(basalt&&masses.at(in.uid)){
                    if(masses.at(in.uid)!=7||in.before_type!=1)return false;
                    basalt_consumptions.push_back({end.tick,0,10,out.recipe,out.site,in.uid,1,out.after_type,7,4,0,0,7,in.after_destination,out.uid});
                }
                q+=std::uint32_t(in.after_destination);inputs.emplace_back(a,std::uint32_t(in.after_destination));
                tracked|=ProductionExchange::tracked(ex,w,a->id)!=0;
                if(in.before_worker){if(worker&&worker!=in.before_worker)return false;worker=in.before_worker;}
            }
            if(primary!=primary_qty||secondary!=secondary_qty||!worker||q/std::uint64_t(out.secondary_uid)!=std::uint64_t(out.after_destination))return false;
            if(!tracked)continue;
            if(variable){
                // Exact canonical IDs for every consumed UID, in native trace order.
                VariableProduction v{w,end.tick,out.recipe,worker,out.site,spec.output,out.uid,0,std::uint32_t(out.after_destination),{}};
                for(const auto& in:inputs){
                    auto id=adopt(*in.first);if(!id)return false;
                    v.inputs.push_back({id,in.first->id,in.first->type,in.second});
                    auto& i=ex.items_.at(id);i.retired=true;i.owner={};i.uid=0;
                }
                if(ex.items_.size()>=PhysicalExchange::capacity)return false;
                v.output=ex.items_.size()+1;ex.items_.emplace(v.output,PhysicalIdentity{v.output,static_cast<Material>(spec.output),w,w,out.uid,out.uid,0,false});
                variable->push_back(std::move(v));
            }else{
                auto f=adopt(*first),t=second?adopt(*second):0;
                if(!f||(second&&!t)||ex.items_.size()>=PhysicalExchange::capacity)return false;
                for(auto id:{f,t})if(id){auto& i=ex.items_.at(id);i.retired=true;i.owner={};i.uid=0;}
                auto id=ex.items_.size()+1;ex.items_.emplace(id,PhysicalIdentity{id,static_cast<Material>(spec.output),w,w,out.uid,out.uid,0,false});
                prod.push_back({w,end.tick,recipe,worker,out.site,first->id,second?second->id:0,spec.first,spec.second,spec.output,f,t,id,out.uid,true});
            }
        }
        for(const auto& m:merges){
            if(trace.size()>=8192)return false;
            trace.push_back({end.tick,std::uint32_t(trace.size()),9,0,int(m[3]),int(m[1]),1,1,int(m[6]),int(m[7]),0,0,int(m[4]),int(m[5]),int(m[2])});
        }
        for(auto e:harvests){if(trace.size()>=8192)return false;e.sequence=std::uint32_t(trace.size());trace.push_back(e);}
        for(auto e:basalt_consumptions){if(trace.size()>=8192)return false;e.sequence=std::uint32_t(trace.size());trace.push_back(e);}
        // Fail closed on unexplained creation/consumption, including construction,
        // nutrition, unsupported structural recipes and material mutation.
        for(const auto& a:before->items){
            auto* b=ProductionExchange::lookup(*after,a.id);
            if(!b){if(!consumed.count(a.id))return false;}
            else {
                if(a.type!=b->type||a.quantity!=b->quantity)return false;
                if(!ProductionExchange::claim_equal(a,*b)||(extended&&(b->state==1||b->state==2)&&b->worker>0)){
                    if(trace.size()>=8192)return false;
                    trace.push_back({end.tick,std::uint32_t(trace.size()),8,0,a.destination,a.id,a.type,b->type,a.state,b->state,a.worker,b->worker,a.destination,b->destination,0});
                }
            }
        }
        for(const auto& b:after->items)if(!ProductionExchange::lookup(*before,b.id)&&!minted.count(b.id))return false;
        return ex.audit();
    }
    // FE-022 op13: process geological and production rows at event time.
    // The native ring is an independent exact receipt for each merge.
    static bool valid_nutrition(const Event& r){
        if(r.kind!=13||r.recipe<=0||r.site<0||r.uid<=0||r.before_type<9||r.before_type>11||r.before_type!=r.after_type)return false;
        auto tuple=[&](int state,int worker,int dest){return state==9?worker==r.recipe&&(dest==-1||dest==r.site):
            (state==0||state==3||state==4)&&!worker&&dest==-1;};
        const int a=r.before_state,b=r.after_state;
        return tuple(a,r.before_worker,r.before_destination)&&tuple(b,r.after_worker,r.after_destination)&&
            (((a==0||a==3)&&(b==9||b==4))||(a==9&&(b==0||b==3||b==4)))&&
            (b==9?(r.after_destination==(a==3?r.site:-1)):true)&&
            (b==4?r.secondary_uid>=0&&r.secondary_uid<=int(coupled_enthalpy_max):r.secondary_uid==0);
    }
    using RescueMap=std::map<int,DFNativeRescueReservation>;
    static std::optional<RescueMap> rescue_inventory(const DFWorld* w){
        auto n=df_copy_rescue_reservations(w,nullptr,0);if(n<0||n>64)return std::nullopt;
        std::vector<DFNativeRescueReservation> rows(static_cast<std::size_t>(n));
        if(df_copy_rescue_reservations(w,rows.data(),n)!=n)return std::nullopt;
        RescueMap m;for(const auto& r:rows)if(!m.emplace(int(r.victim),r).second)return std::nullopt;
        return m;
    }
    static bool valid_rescue(const Event& r){
        if(r.kind!=14||r.recipe||r.site<0||r.uid<=0||r.before_type<0||r.after_type<0)return false;
        auto tuple=[&](int state,int worker,int dest,int progress){return state==1?worker>0&&worker!=r.uid&&dest==r.site:
            state==0&&!worker&&dest==-1&&!progress;};
        return tuple(r.before_state,r.before_worker,r.before_destination,r.before_type)&&tuple(r.after_state,r.after_worker,r.after_destination,r.after_type)&&
            (r.before_state||r.after_state)&&(!r.before_state||!r.after_state||r.before_worker==r.after_worker)&&
            (!r.after_state||(r.before_state?(r.after_type==0||r.after_type==r.before_type||std::int64_t(r.after_type)==std::int64_t(r.before_type)+1):r.after_type<=1))&&
            (r.after_state?r.secondary_uid==0:(r.secondary_uid==0||r.secondary_uid==1));
    }
    using AccessMap=std::map<int,std::pair<int,DFNativeRescueReservation>>;
    static int access_key(int victim){return INT32_MIN+victim;}
    static constexpr int geometry_key=INT32_MIN;
    static constexpr int lifetime_key=INT32_MIN/4+4;
    static constexpr int environment_order_key=INT32_MIN/4+5;
    static constexpr int environment_causal_key=INT32_MIN/4+6;
    static constexpr int hub_base=INT32_MIN/8;
    static constexpr int hub_limit=256*256*64;
    static bool hub_epoch_key(int key){return key>=hub_base&&key<hub_base+hub_limit;}
    static bool hub_event(const Event& e){
        return (e.kind==18||e.kind==20||e.kind==21)&&e.site>=0&&e.site<hub_limit&&e.uid==e.site+1&&
            !e.before_type&&!e.after_type&&!e.before_worker&&!e.after_worker&&e.before_destination==-1&&e.after_destination==-1&&!e.secondary_uid&&
            (e.before_state==0||e.before_state==1)&&(e.kind==21&&e.recipe==1?e.before_state==1&&e.after_state==1:e.after_state==1-e.before_state)&&
            (e.kind==20?e.recipe>=1&&e.recipe<=9:e.kind==21?e.recipe==1||e.recipe==2:e.recipe==0);
    }
    static constexpr int ordered_key=INT32_MIN/4+2;
    static constexpr int connected_key=INT32_MIN/4+3;
    static constexpr int mutation_key=INT32_MIN/4+1;
    static constexpr int topology_key=INT32_MIN/4; // disjoint from actor (<=1000) and path keys
    static bool access_epoch_key(int key){return key>geometry_key&&key<INT32_MIN/2;}
    static std::optional<AccessMap> access_inventory(const DFWorld* w){
        AccessMap m;for(int kind=1;kind<=3;++kind){int n=df_copy_access_reservations(w,kind,nullptr,0);if(n<0||n>8)return std::nullopt;
            std::vector<DFNativeRescueReservation> rows(static_cast<std::size_t>(n));if(df_copy_access_reservations(w,kind,rows.data(),n)!=n)return std::nullopt;
            for(const auto& r:rows)if(!m.emplace(int(r.victim),std::make_pair(kind,r)).second)return std::nullopt;}return m;
    }
    static bool valid_access(const Event& r){
        if(r.kind!=15||r.recipe<1||r.recipe>3||r.uid<=0||r.site<0)return false;
        auto tup=[&](int state,int worker,int dest,int progress){return state==1?worker>0&&worker!=r.uid&&dest>=0&&progress>=0&&progress<10:state==0&&!worker&&dest==-1&&!progress;};
        if(!tup(r.before_state,r.before_worker,r.before_destination,r.before_type)||!tup(r.after_state,r.after_worker,r.after_destination,r.after_type)||(!r.before_state&&!r.after_state)||r.site!=(r.before_state?r.before_destination:r.after_destination))return false;
        if(!r.after_state)return r.secondary_uid==0||r.secondary_uid==1;
        if(r.secondary_uid)return false;
        if(!r.before_state)return !r.after_type;
        return r.after_worker==r.before_worker&&(r.after_destination==r.before_destination?(r.after_type==r.before_type||r.after_type==r.before_type+1):r.recipe!=1&&!r.after_type);
    }
    // Exact path cells have a third disjoint epoch namespace. Ordinals are
    // stable slots, and removed cells retain tombstones across archive seals.
    static constexpr int path_base=INT32_MIN/2;
    static bool path_epoch_key(int k){return k>=path_base&&k<INT32_MIN/4;}
    static int path_key(int victim,int ordinal){return path_base+victim*8+ordinal;}
    static bool valid_path(const Event& r){
        if(r.kind!=16||r.recipe<1||r.recipe>3||r.uid<=0||r.uid>=((INT32_MIN/4-path_base)/8)||r.secondary_uid<0||r.secondary_uid>=8)return false;
        auto valid=[&](int length,int state,int worker,int tile){int max=r.recipe==1?1:r.recipe==2?3:8;return length>=0&&length<=max&&state==int(r.secondary_uid<length)&&(state?(worker>0&&worker!=r.uid&&tile>=0):(!worker&&tile==-1));};
        return valid(r.before_type,r.before_state,r.before_worker,r.before_destination)&&valid(r.after_type,r.after_state,r.after_worker,r.after_destination)&&(r.before_state||r.after_state)&&r.site==(r.before_state?r.before_destination:r.after_destination);
    }
    struct AccessPath {int kind,worker;std::vector<int> cells;};
    using PathMap=std::map<int,AccessPath>;
    static std::optional<PathMap> access_paths(const DFWorld* w){
        auto jobs=access_inventory(w);DFConfig cfg{};if(!jobs||df_get_config(w,&cfg))return std::nullopt;
        PathMap m;auto tiles=uint64_t(cfg.width)*cfg.height*cfg.levels;
        auto adjacent=[&](int a,int b){return std::abs(a%cfg.width-b%cfg.width)+std::abs((a/cfg.width)%cfg.height-(b/cfg.width)%cfg.height)+std::abs(a/(cfg.width*cfg.height)-b/(cfg.width*cfg.height))==1;};
        for(const auto& e:*jobs){const auto& r=e.second.second;int kind=e.second.first;
            int n=df_copy_access_path(w,kind,r.victim,nullptr,0);if(n<1||n>8)return std::nullopt;
            AccessPath p{kind,int(r.worker),std::vector<int>(size_t(n))};if(df_copy_access_path(w,kind,r.victim,p.cells.data(),n)!=n||p.cells.front()!=int(r.tile))return std::nullopt;
            std::set<int> seen;for(int i=0;i<n;++i)if(p.cells[i]<0||uint64_t(p.cells[i])>=tiles||!seen.insert(p.cells[i]).second||(i&&!adjacent(p.cells[i-1],p.cells[i])))return std::nullopt;
            m.emplace(e.first,std::move(p));}
        return m;
    }
    static bool path_receipts(const PathMap& before,const PathMap& after,uint32_t tick,std::vector<Event>& trace,bool environment){
        std::set<int> victims;for(const auto& e:before)victims.insert(e.first);for(const auto& e:after)victims.insert(e.first);
        for(int victim:victims){auto a=before.find(victim),b=after.find(victim);const AccessPath* p=a==before.end()?nullptr:&a->second,*q=b==after.end()?nullptr:&b->second;
            if(p&&q&&p->kind!=q->kind)return false;
            if(environment&&q&&(!p||p->worker!=q->worker||p->cells!=q->cells))return false;
            int n=p?int(p->cells.size()):0,m=q?int(q->cells.size()):0;
            for(int j=0;j<std::max(n,m);++j){int x=j<n?p->cells[j]:-1,y=j<m?q->cells[j]:-1;
                Event r{tick,uint32_t(trace.size()),16,p?p->kind:q->kind,x>=0?x:y,victim,n,m,int(j<n),int(j<m),j<n?p->worker:0,j<m?q->worker:0,x,y,j};if(trace.size()>=8192||!valid_path(r))return false;trace.push_back(r);}}
        return true;
    }
    // An already certified route may only advance by removing its first cell.
    // Check every chronological face transition, not merely the final head.
    // Fresh admissions have no prior complete geometry; their terminal route
    // is still certified by the native boundary query.
    static bool path_transition(const PathMap& before,const PathMap& after,const std::vector<Event>& trace,const DFConfig& cfg,bool strict=false){
        auto known=before;
        const auto tiles=uint64_t(cfg.width)*cfg.height*cfg.levels;
        auto adjacent=[&](int a,int b){return std::abs(a%cfg.width-b%cfg.width)+std::abs((a/cfg.width)%cfg.height-(b/cfg.width)%cfg.height)+std::abs(a/(cfg.width*cfg.height)-b/(cfg.width*cfg.height))==1;};
        for(size_t k=0;k<trace.size();++k){
            const auto& r=trace[k];
            if(r.kind==17)return false;
            if(r.kind!=15)continue;
            // Validate every chronological lifetime, including those with
            // neither endpoint present (no kind-16 path rows to validate).
            if(strict&&(!valid_access(r)||r.uid>cfg.dwarves||r.before_worker>cfg.dwarves||r.after_worker>cfg.dwarves||
               (r.before_state&&uint64_t(r.before_destination)>=tiles)||(r.after_state&&uint64_t(r.after_destination)>=tiles)))return false;
            if(strict&&!r.before_state){
                if(known.count(r.uid)||!r.after_state||k+1>=trace.size())return false;
                int n=trace[k+1].after_type; if(n<1||n>8||k+size_t(n)>=trace.size())return false;
                AccessPath p{r.recipe,r.after_worker,{}};std::set<int> seen;
                for(int j=0;j<n;++j){auto e=trace[++k];if(e.kind!=17)return false;e.kind=16;
                    if(!valid_path(e)||e.before_type||e.after_type!=n||e.uid!=r.uid||e.recipe!=r.recipe||e.after_worker!=r.after_worker||e.secondary_uid!=j||uint64_t(e.after_destination)>=tiles||!seen.insert(e.after_destination).second||(j?!adjacent(p.cells.back(),e.after_destination):e.after_destination!=r.after_destination))return false;
                    p.cells.push_back(e.after_destination);}
                known.emplace(r.uid,std::move(p));continue;
            }
            auto it=known.find(r.uid);
            if(it==known.end()){if(strict)return false;continue;}
            auto& p=it->second;
            if(!r.before_state||r.recipe!=p.kind||r.before_worker!=p.worker||p.cells.empty()||r.before_destination!=p.cells.front())return false;
            if(!r.after_state){known.erase(it);continue;}
            if(r.after_destination!=r.before_destination){
                p.cells.erase(p.cells.begin());
                if(p.cells.empty()||p.cells.front()!=r.after_destination)return false;
            }
        }
        for(const auto& e:known){
            auto it=after.find(e.first);
            if(it==after.end()||it->second.kind!=e.second.kind||it->second.worker!=e.second.worker||it->second.cells!=e.second.cells)return false;
        }
        return !strict||known.size()==after.size();
    }
    static bool path_command(PhysicalExchange& ex,WorldId w,std::vector<Event>& trace,std::vector<VariableProduction>& variable,bool env,Environment action,TilePosition at,bool strict=false,bool topology=false,bool mutation=false,bool ordered=false,bool causal=false,int bridge_worker=0,bool bridge_fluid=false){
        std::vector<Event> phases;
        auto image=ex.adapter_.native_checkpoint(w);if(!image)return false;auto raw=LocalWorldSet::native_load(*image);if(!raw)return false;DFConfig cfg{};auto before=access_paths(raw.get());if(!before||df_get_config(raw.get(),&cfg))return false;
        if(env?!environment(ex,w,action,at,trace,true,ordered?&phases:nullptr,causal,bridge_worker):!chronological_tick(ex,w,trace,variable,true,mutation,true,true,true,strict,topology?&phases:nullptr,mutation,bridge_fluid))return false;
        image=ex.adapter_.native_checkpoint(w);if(!image)return false;raw=LocalWorldSet::native_load(*image);DFStats end{};if(!raw||df_get_stats(raw.get(),&end))return false;auto after=access_paths(raw.get());if(!after||!path_transition(*before,*after,trace,cfg,strict)||!path_receipts(*before,*after,end.tick,trace,env))return false;
        if(ordered&&!causal){
            // Phase rows retain their original native sequence. Reinsert them
            // before any synthesized endpoint/path observations, preserving
            // native interleaving without changing the historical verifier.
            if(trace.size()+phases.size()>8192)return false;
            std::vector<Event> merged;merged.reserve(trace.size()+phases.size());
            size_t k=0,j=0;
            while(k<trace.size()||j<phases.size()){
                Event r{};
                if(j<phases.size()&&phases[j].sequence==merged.size())r=phases[j++];
                else {if(k>=trace.size()||(j<phases.size()&&phases[j].sequence<merged.size()))return false;r=trace[k++];}
                r.sequence=uint32_t(merged.size());merged.push_back(r);
            }
            trace.swap(merged);
        }else if(!causal)for(auto r:phases){if(trace.size()>=8192)return false;r.sequence=uint32_t(trace.size());trace.push_back(r);}
        return true;
    }
    static bool chronological_tick(PhysicalExchange& ex,WorldId w,std::vector<Event>& proof,std::vector<VariableProduction>& variable,bool continuous=false,bool local=false,bool nutrition=false,bool rescue=false,bool access=false,bool geometry=false,std::vector<Event>* phases=nullptr,bool mutation=false,bool bridge_fluid=false){
        auto image=ex.adapter_.native_checkpoint(w);auto before=ex.adapter_.inventory(w);
        if(!image||!basalt_provenance_envelope(*image)||!before||!before->stable_item_ids||(bridge_fluid&&!bridge_custody_envelope(*image)))return false;
        auto raw=LocalWorldSet::native_load(*image);DFStats start{},end{};DFEconomyStats econ{};DFConfig cfg{};
        if(!raw||df_get_stats(raw.get(),&start)||start.tick==UINT32_MAX||df_get_economy_stats(raw.get(),&econ)||df_get_config(raw.get(),&cfg))return false;
        const auto tiles=std::uint64_t(cfg.width)*cfg.height*cfg.levels;
        auto energy=observe_coupled_energy(raw.get());auto old=PhysicalExchange::basalt_window(raw.get());
        if(!energy||!old)return false;
        auto frontier=ex.basalt_frontiers_.find(w.value);
        if(frontier==ex.basalt_frontiers_.end()?old->total!=old->rows.size():frontier->second!=old->total)return false;
        std::uint64_t harvested=0,active=0,im=0,exp=0;
        if(df_get_basalt_recovery_stats(raw.get(),&harvested,&active)||df_get_basalt_custody_stats(raw.get(),&im,&exp))return false;
        std::map<int,DFItem> live;std::map<int,std::uint32_t> mass;
        for(const auto& a:before->items){std::uint32_t m=0;if(df_get_basalt_units(raw.get(),a.id,&m))return false;live.emplace(a.id,a);mass.emplace(a.id,m);}
        std::optional<RescueMap> rescues;if(rescue){rescues=rescue_inventory(raw.get());if(!rescues)return false;}
        std::optional<AccessMap> accesses;if(access){accesses=access_inventory(raw.get());if(!accesses)return false;}
        std::vector<Event> rows(8192);int n=-1;
        if((bridge_fluid?df_step_bridge_fluid_trace(raw.get(),rows.data(),8192,&n):mutation?df_step_hub_mutation_trace(raw.get(),rows.data(),8192,&n):phases?df_step_hub_phase_trace(raw.get(),rows.data(),8192,&n):geometry?df_step_access_geometry_trace(raw.get(),rows.data(),8192,&n):access?df_step_access_production_trace(raw.get(),rows.data(),8192,&n):rescue?df_step_rescue_production_trace(raw.get(),rows.data(),8192,&n):nutrition?df_step_nutrition_production_trace(raw.get(),rows.data(),8192,&n):local?df_step_consolidation_production_trace(raw.get(),rows.data(),8192,&n):continuous?df_step_continuous_production_trace(raw.get(),rows.data(),8192,&n):df_step_coupled_production_trace(raw.get(),rows.data(),8192,&n))||n<0||n>8192)return false;
        rows.resize(std::size_t(n));
        if(phases){size_t write=0;for(size_t k=0;k<rows.size();++k){auto r=rows[k];if(r.sequence!=k)return false;
            if(r.kind==(mutation?20:19))phases->push_back(r);else{r.sequence=uint32_t(write);rows[write++]=r;}}rows.resize(write);}
        auto final=observe_coupled_energy(raw.get());auto now=PhysicalExchange::basalt_window(raw.get());
        std::uint64_t h=0,a=0,i=0,e=0;
        auto encoded=LocalWorldSet::native_save(raw.get());auto& entry=ex.adapter_.worlds_.at(w.value);
        if(!final||(!nutrition&&final->total!=energy->total)||!now||!encoded||!basalt_provenance_envelope(*encoded)||
           df_audit_logistics(raw.get())||!ex.adapter_.reconciled(entry,raw.get())||df_get_stats(raw.get(),&end)||end.tick!=start.tick+1||
           df_get_basalt_recovery_stats(raw.get(),&h,&a)||df_get_basalt_custody_stats(raw.get(),&i,&e)||h<harvested||i!=im||e!=exp)return false;
        auto delta=PhysicalExchange::basalt_delta(*old,*now);if(!delta)return false;
        if(h!=harvested||now->total>now->rows.size()||frontier!=ex.basalt_frontiers_.end()){
            if(frontier==ex.basalt_frontiers_.end()){
                auto prior=LocalWorldSet::native_load(*image);
                if(!prior||!ex.certify_basalt(w,prior.get(),*old))return false;
            }
            ex.basalt_frontiers_.at(w.value)=now->total;
        }
        auto set_mass=[&](int uid,std::uint32_t m){
            mass.at(uid)=m;auto c=ex.basalt_certificates_.find({w.value,uid});
            if(c!=ex.basalt_certificates_.end())c->second=m;
        };
        auto adopt=[&](const DFItem& v){auto id=ProductionExchange::tracked(ex,w,v.id);if(id)return id;
            if(ex.items_.size()>=PhysicalExchange::capacity)return std::uint64_t(0);
            id=ex.items_.size()+1;ex.items_.emplace(id,PhysicalIdentity{id,static_cast<Material>(v.type),w,w,v.id,v.id,0,false});return id;};
        auto retire=[&](std::uint64_t id){if(id){auto& v=ex.items_.at(id);v.retired=true;v.owner={};v.uid=0;}};
        auto mint=[&](int uid,int type){
            if(uid<=0||std::uint32_t(uid)<=econ.last_id||mass.count(uid))return false;
            DFItem v{};v.id=uid;v.type=type;v.quantity=1;v.destination=-1;
            live.emplace(uid,v);mass.emplace(uid,0);return true;
        };
        auto emit=[&](Event r){if(proof.size()>=8192)return false;r.sequence=std::uint32_t(proof.size());proof.push_back(r);return true;};
        auto valid=[&](const Event& r,size_t k){return r.sequence==k&&r.tick==end.tick&&r.site>=0&&std::uint64_t(r.site)<tiles;};
        std::uint64_t recovered=0,recovered_energy=0,consumed_energy=0;size_t merged=0;
        std::set<int> custody_touched;
        auto active_claim=[](int state){return state==1||state==2;};
        auto custody=[&](int state){return state==1||state==2||state==13||(nutrition&&state==9);};
        auto tuple=[&](int state,int worker,int destination,int site){
            return active_claim(state)?worker>0&&worker<=cfg.dwarves&&destination==site:
                (state==0||state==3||state==4||state==13)&&!worker&&destination==-1;
        };
        for(size_t k=0;k<rows.size();){
            const auto r=rows[k];if(!valid(r,k++)||!emit(r))return false;
            if(r.kind==17){if(!geometry)return false;continue;}
            if(r.kind==15){
                if(!access||!valid_access(r)||r.uid>cfg.dwarves||r.before_worker>cfg.dwarves||r.after_worker>cfg.dwarves||(r.after_state&&uint64_t(r.after_destination)>=tiles))return false;
                auto it=accesses->find(r.uid);
                if(r.before_state){if(it==accesses->end()||it->second.first!=r.recipe||int(it->second.second.worker)!=r.before_worker||int(it->second.second.tile)!=r.before_destination||int(it->second.second.progress)!=r.before_type)return false;accesses->erase(it);}
                else if(it!=accesses->end())return false;
                if(r.after_state){for(const auto& e:*accesses)if(int(e.second.second.worker)==r.after_worker||int(e.second.second.tile)==r.after_destination||e.first==r.after_worker||int(e.second.second.worker)==r.uid)return false;
                    accesses->emplace(r.uid,std::make_pair(r.recipe,DFNativeRescueReservation{uint32_t(r.uid),uint32_t(r.after_worker),uint32_t(r.after_destination),uint32_t(r.after_type)}));}
                continue;
            }
            if(r.kind==14){
                if(!rescue||!valid_rescue(r)||r.uid>cfg.dwarves||r.before_worker>cfg.dwarves||r.after_worker>cfg.dwarves)return false;
                auto it=rescues->find(r.uid);
                if(r.before_state){
                    if(it==rescues->end()||int(it->second.worker)!=r.before_worker||int(it->second.tile)!=r.site||int(it->second.progress)!=r.before_type)return false;
                    rescues->erase(it);
                }else if(it!=rescues->end())return false;
                if(r.after_state){
                    for(const auto& e:*rescues)if(int(e.second.tile)==r.site||int(e.second.worker)==r.after_worker||e.first==r.after_worker||int(e.second.worker)==r.uid)return false;
                    rescues->emplace(r.uid,DFNativeRescueReservation{std::uint32_t(r.uid),std::uint32_t(r.after_worker),std::uint32_t(r.site),std::uint32_t(r.after_type)});
                }
                continue;
            }
            if(r.kind==13){
                if(!nutrition||!valid_nutrition(r)||r.recipe>cfg.dwarves)return false;
                auto v=live.find(r.uid);
                if(v==live.end()||v->second.type!=r.before_type||v->second.state!=r.before_state||
                   v->second.worker!=r.before_worker||v->second.destination!=r.before_destination||mass.at(r.uid))return false;
                custody_touched.insert(r.uid);
                if(r.after_state==4){
                    if(ProductionExchange::tracked(ex,w,r.uid))return false;
                    consumed_energy+=std::uint32_t(r.secondary_uid);live.erase(v);
                }else{v->second.state=r.after_state;v->second.worker=r.after_worker;v->second.destination=r.after_destination;}
                continue;
            }
            if(r.kind==12){
                if(!continuous||r.recipe||r.secondary_uid||r.uid<=0||r.before_type!=r.after_type||
                   !tuple(r.before_state,r.before_worker,r.before_destination,r.site)||
                   !tuple(r.after_state,r.after_worker,r.after_destination,r.site))return false;
                const int a=r.before_state,b=r.after_state;
                if(!(((a==0||a==3)&&(b==1||b==13))||(a==13&&(b==1||b==0||b==3))||
                     (a==1&&(b==2||b==0||b==3))||(a==2&&(b==13||b==0||b==3||b==4))))return false;
                if(a==1&&b==2&&r.before_worker!=r.after_worker)return false;
                if(b==4&&(k>=rows.size()||rows[k].kind!=9||rows[k].uid!=r.uid))return false;
                auto v=live.find(r.uid);
                if(v==live.end()||v->second.type!=r.before_type||v->second.state!=a||
                   v->second.worker!=r.before_worker||v->second.destination!=r.before_destination)return false;
                v->second.state=b;v->second.worker=r.after_worker;v->second.destination=r.after_destination;
                custody_touched.insert(r.uid);continue;
            }
            if(r.kind==11){
                if(r.recipe||r.uid<=0||r.secondary_uid<0||std::uint64_t(r.secondary_uid)>=tiles||r.before_state<0||r.before_state>=7||
                   r.before_type!=(r.before_state?1:0)||r.after_type!=1||r.after_state<=r.before_state||r.after_state>7||
                   r.before_destination!=r.after_state-r.before_state||r.after_destination<0||r.after_destination>int(coupled_enthalpy_max)||
                   r.before_worker||r.after_worker)return false;
                if(!r.before_state&&!mint(r.uid,1))return false;
                auto v=live.find(r.uid);if(v==live.end()||v->second.type!=1||mass.at(r.uid)!=std::uint32_t(r.before_state)||!adopt(v->second))return false;
                set_mass(r.uid,std::uint32_t(r.after_state));recovered+=std::uint32_t(r.before_destination);recovered_energy+=std::uint32_t(r.after_destination);
                continue;
            }
            if(r.kind==9){
                if(merged>=delta->size()||r.recipe||r.uid<=0||r.secondary_uid<=0||r.uid==r.secondary_uid||r.before_type!=1||r.after_type!=1||
                   r.before_worker||r.after_worker||r.before_state<1||r.before_state>6||r.after_state<1||r.after_state>6||
                   r.before_destination!=std::min(r.before_state,7-r.after_state)||r.after_destination<0||
                   std::uint64_t(r.after_destination)*7>330ull*std::uint32_t(r.before_destination))return false;
                PhysicalExchange::BasaltMerge row{r.tick,std::uint32_t(r.uid),std::uint32_t(r.secondary_uid),std::uint32_t(r.site),std::uint32_t(r.before_destination),std::uint32_t(r.after_destination),std::uint32_t(r.before_state),std::uint32_t(r.after_state)};
                if(row!=(*delta)[merged++])return false;
                auto d=live.find(r.uid),receiver=live.find(r.secondary_uid);
                if(d==live.end()||receiver==live.end()||d->second.type!=1||receiver->second.type!=1||
                   mass.at(r.uid)!=row[6]||mass.at(r.secondary_uid)!=row[7])return false;
                const auto dm=row[6]-row[4];set_mass(r.uid,dm);set_mass(r.secondary_uid,row[7]+row[4]);
                if(ProductionExchange::tracked(ex,w,r.uid)||ProductionExchange::tracked(ex,w,r.secondary_uid)){
                    auto di=adopt(d->second),ri=adopt(receiver->second);if(!di||!ri)return false;if(!dm)retire(di);
                }
                if(continuous&&(!dm?(d->second.state!=4):(d->second.state!=0)))return false;
                if(!dm)live.erase(d);continue;
            }
            const int recipe=r.recipe==4?3:r.recipe==3?1:r.recipe==5?4:r.recipe==6?2:0;DFRecipe spec{};
            if(r.kind!=6||!recipe||df_get_recipe(recipe,&spec))return false;
            if(r.recipe==5)spec.second=5;if(r.recipe==6)spec.second=6;
            int primary=r.recipe==6?2:1,secondary=spec.second?1:0;
            if(r.after_type!=spec.output||r.secondary_uid!=primary+secondary||r.after_destination<0||r.after_destination>int(coupled_enthalpy_max)||
               k+std::size_t(r.secondary_uid)>rows.size()||!mint(r.uid,spec.output))return false;
            std::vector<std::pair<DFItem,std::uint32_t>> inputs;std::vector<Event> tagged;
            std::uint64_t q=0;int worker=0;bool tracked=false;
            for(int j=0;j<r.secondary_uid;++j){
                auto in=rows[k];if(!valid(in,k++)||!emit(in)||in.kind!=7||in.recipe!=r.recipe||in.site!=r.site||in.secondary_uid!=r.uid||
                   in.uid==r.uid||in.after_destination<0||in.after_destination>int(coupled_enthalpy_max))return false;
                auto v=live.find(in.uid);if(v==live.end()||v->second.type!=in.before_type)return false;
                if(continuous&&(!custody(v->second.state)||v->second.state!=in.before_state||
                    v->second.worker!=in.before_worker||v->second.destination!=in.before_destination||
                    in.after_state!=4||in.after_worker))return false;
                if(v->second.type==spec.first&&primary)--primary;
                else if(spec.second&&v->second.type==spec.second&&secondary)--secondary;
                else return false;
                auto m=mass.at(in.uid);if(m){if(m!=7||in.before_type!=1)return false;tagged.push_back({end.tick,0,10,r.recipe,r.site,in.uid,1,r.after_type,7,4,0,0,7,in.after_destination,r.uid});}
                q+=std::uint32_t(in.after_destination);inputs.emplace_back(v->second,std::uint32_t(in.after_destination));
                tracked|=ProductionExchange::tracked(ex,w,in.uid)!=0;
                if(in.before_worker){if(worker&&worker!=in.before_worker)return false;worker=in.before_worker;}
                live.erase(v);
            }
            if(primary||secondary||!worker||q/std::uint64_t(r.secondary_uid)!=std::uint64_t(r.after_destination))return false;
            for(auto t:tagged)if(!emit(t))return false;
            if(tracked){
                VariableProduction v{w,end.tick,r.recipe,worker,r.site,spec.output,r.uid,0,std::uint32_t(r.after_destination),{}};
                for(const auto& in:inputs){auto id=adopt(in.first);if(!id)return false;v.inputs.push_back({id,in.first.id,in.first.type,in.second});retire(id);}
                v.output=adopt(live.at(r.uid));if(!v.output)return false;variable.push_back(std::move(v));
            }
        }
        if(rescue){
            auto actual=rescue_inventory(raw.get());if(!actual||actual->size()!=rescues->size())return false;
            for(const auto& e:*actual){auto it=rescues->find(e.first);if(it==rescues->end()||it->second.worker!=e.second.worker||it->second.tile!=e.second.tile||it->second.progress!=e.second.progress)return false;}
        }
        if(access){auto actual=access_inventory(raw.get());if(!actual||actual->size()!=accesses->size())return false;
            for(const auto& e:*actual){auto it=accesses->find(e.first);if(it==accesses->end()||it->second.first!=e.second.first||it->second.second.worker!=e.second.second.worker||it->second.second.tile!=e.second.second.tile||it->second.second.progress!=e.second.second.progress)return false;
                for(const auto& direct:*rescues)if(direct.first==e.first||direct.second.worker==e.second.second.worker)return false;}}
        if(nutrition&&(energy->total<consumed_energy||final->total!=energy->total-consumed_energy||final->item_removed<energy->item_removed||final->item_removed-energy->item_removed<consumed_energy))return false;
        if(merged!=delta->size()||recovered!=h-harvested||final->item_added<energy->item_added||final->item_added-energy->item_added<recovered_energy||
           final->lattice_removed<energy->lattice_removed||final->lattice_removed-energy->lattice_removed<recovered_energy)return false;
        for(const auto& m:mass){std::uint32_t observed=0;if(df_get_basalt_units(raw.get(),m.first,&observed)||observed!=m.second)return false;}
        entry.native=std::move(raw);auto after=ex.adapter_.inventory(w);
        if(!after||!after->stable_item_ids||after->items.size()!=live.size())return false;
        for(const auto& b:after->items){
            auto v=live.find(b.id);if(v==live.end()||b.type!=v->second.type||b.quantity!=1)return false;
            auto prior=ProductionExchange::lookup(*before,b.id);
            const auto& p=prior?*prior:v->second;
            if(continuous){
                // Exact native observation for all active/held or touched UIDs;
                // no endpoint delta may disguise a missing reservation row.
                if((custody(v->second.state)||custody(b.state)||custody_touched.count(b.id))&&
                    !ProductionExchange::claim_equal(v->second,b))return false;
                if(!custody_touched.count(b.id)&&active_claim(b.state)&&b.worker>0){
                    if(!emit({end.tick,0,8,0,b.destination,b.id,b.type,b.type,b.state,b.state,b.worker,b.worker,b.destination,b.destination,0}))return false;
                }else if(!custody_touched.count(b.id)&&!custody(p.state)&&!custody(b.state)&&!ProductionExchange::claim_equal(p,b)){
                    // Preserve legacy endpoint evidence for unrelated custody
                    // states (e.g. nutrition); never represent it as native
                    // intra-tick authority.
                    if(!emit({end.tick,0,8,0,p.destination,b.id,p.type,b.type,p.state,b.state,p.worker,b.worker,p.destination,b.destination,0}))return false;
                }
                continue;
            }
            if(!ProductionExchange::claim_equal(p,b)||((b.state==1||b.state==2)&&b.worker>0)){
                if(!emit({end.tick,0,8,0,p.destination,b.id,p.type,b.type,p.state,b.state,p.worker,b.worker,p.destination,b.destination,0}))return false;
            }
        }
        return ex.audit();
    }
    static bool environment(PhysicalExchange& ex,WorldId w,Environment action,TilePosition at,std::vector<Event>& trace,bool certified=false,std::vector<Event>* native_hubs=nullptr,bool causal=false,int bridge_worker=0){
        if(!ex.within(w,at))return false;
        auto image=ex.adapter_.native_checkpoint(w);auto before=ex.adapter_.inventory(w);
        if(!image||!before||!before->stable_item_ids)return false;
        const bool coupled=coupled_material_envelope(*image);
        if(!coupled&&!PhysicalExchange::material_envelope(*image))return false;
        auto raw=LocalWorldSet::native_load(*image);DFStats tick{};
        if(!raw||df_get_stats(raw.get(),&tick))return false;
        std::optional<CoupledEnergy> initial;DFThermalTile tile{};
        if(coupled){initial=observe_coupled_energy(raw.get());if(!initial||df_get_thermal_tile(raw.get(),at.x,at.y,at.z,&tile))return false;}
        // Op19 is an endpoint certificate: environmental commands cannot
        // advance a tick or acquire a new rescue/access reservation.
        std::array<RescueMap,4> prior;
        auto inventory=[&](const DFWorld* native,int kind)->std::optional<RescueMap>{
            if(!kind)return rescue_inventory(native);
            int n=df_copy_access_reservations(native,kind,nullptr,0);if(n<0||n>8)return std::nullopt;
            std::vector<DFNativeRescueReservation> rows(static_cast<std::size_t>(n));
            if(df_copy_access_reservations(native,kind,rows.data(),n)!=n)return std::nullopt;
            RescueMap m;for(const auto& r:rows)if(!m.emplace(int(r.victim),r).second)return std::nullopt;return m;
        };
        DFConfig cfg{};
        if(certified){if(!coupled||!basalt_provenance_envelope(*image)||df_get_config(raw.get(),&cfg))return false;
            for(int k=0;k<4;++k){auto m=inventory(raw.get(),k);if(!m)return false;prior[k]=std::move(*m);}}
        int rc=-1;
        if(native_hubs){native_hubs->resize(8192);int written=-1;
            rc=bridge_worker?(action==Environment::heat?df_bridge_environment_cycle_trace(raw.get(),bridge_worker,at.x,at.y,at.z,native_hubs->data(),8192,&written):df_bridge_fluid_admission_trace(raw.get(),int(action),bridge_worker,at.x,at.y,at.z,native_hubs->data(),8192,&written)):(causal?df_environment_causal_trace:df_environment_hub_mutation_trace)(raw.get(),int(action),at.x,at.y,at.z,native_hubs->data(),8192,&written);
            if(rc||written<0||written>8192)return false;native_hubs->resize(size_t(written));
        }else switch(action){
        case Environment::heat: rc=df_add_heat(raw.get(),at.x,at.y,at.z);break;
        case Environment::cool: rc=df_remove_heat(raw.get(),at.x,at.y,at.z);break;
        case Environment::water: rc=df_add_water(raw.get(),at.x,at.y,at.z);break;
        case Environment::drain: rc=df_drain_water(raw.get(),at.x,at.y,at.z);break;
        case Environment::magma: rc=df_add_magma(raw.get(),at.x,at.y,at.z);break;
        case Environment::drain_magma: rc=df_drain_magma(raw.get(),at.x,at.y,at.z);break;
        default:return false;
        }
        if(rc)return false;
        auto encoded=LocalWorldSet::native_save(raw.get());
        if(!encoded||(coupled?!coupled_material_envelope(*encoded):!PhysicalExchange::material_envelope(*encoded)))return false;
        if(coupled){
            auto e=observe_coupled_energy(raw.get());
            const std::uint64_t added=action==Environment::heat?800:action==Environment::magma?1800:action==Environment::water?293:0;
            const std::uint64_t removed=action==Environment::cool?800:action==Environment::drain_magma?std::uint64_t(tile.temperature)+400:action==Environment::drain?tile.temperature:0;
            if(!e||df_audit_logistics(raw.get())||e->item_added!=initial->item_added||e->item_removed!=initial->item_removed||
               !energy_balance(initial->total,added,removed,e->total)||
               !energy_balance(initial->lattice_added,added,0,e->lattice_added)||
               !energy_balance(initial->lattice_removed,removed,0,e->lattice_removed))return false;
        }
        auto canonical=LocalWorldSet::native_load(*encoded);auto& entry=ex.adapter_.worlds_.at(w.value);DFStats after_tick{};
        if(!canonical||LocalWorldSet::native_save(canonical.get())!=encoded||!ex.adapter_.reconciled(entry,canonical.get())||
           df_get_stats(canonical.get(),&after_tick)||after_tick.tick!=tick.tick)return false;
        if(certified){
            auto tuple=[](const DFNativeRescueReservation& r){return std::tie(r.victim,r.worker,r.tile,r.progress);};
            for(int k=0;k<4;++k){auto m=inventory(canonical.get(),k);if(!m)return false;
                for(const auto& e:*m){auto it=prior[k].find(e.first);if(it==prior[k].end()||tuple(it->second)!=tuple(e.second))return false;}
                for(const auto& e:prior[k])if(!m->count(e.first)){
                    const auto& r=e.second;if(!r.victim||r.victim>uint32_t(cfg.dwarves)||!r.worker||r.worker>uint32_t(cfg.dwarves)||r.worker==r.victim||r.tile>=uint64_t(cfg.width)*cfg.height*cfg.levels||r.progress>INT32_MAX||trace.size()>=8192)return false;
                    trace.push_back({tick.tick,uint32_t(trace.size()),k?15:14,k,int(r.tile),int(r.victim),int(r.progress),0,1,0,int(r.worker),0,int(r.tile),-1,0});
                }
            }
        }
        entry.native=std::move(canonical);
        auto after=ex.adapter_.inventory(w);
        if(!after||!after->stable_item_ids||after->items.size()!=before->items.size())return false;
        auto row=[](const DFItem& i){return std::tie(i.id,i.type,i.quantity,i.x,i.y,i.z,i.state,i.worker,i.destination);};
        for(std::size_t i=0;i<before->items.size();++i){
            const auto& a=before->items[i];const auto& b=after->items[i];if(row(a)==row(b))continue;
            if(bridge_worker&&action!=Environment::heat){
                const int site=at.x+cfg.width*(at.y+cfg.height*at.z);
                if(a.id!=b.id||a.type!=4||b.type!=4||a.quantity!=b.quantity||a.x!=b.x||a.y!=b.y||a.z!=b.z||
                   a.state||a.worker||a.destination!=-1||b.state!=1||b.worker!=bridge_worker||b.destination!=site||!trace.empty())return false;
                trace.push_back({tick.tick,0,12,0,site,a.id,4,4,0,1,0,bridge_worker,-1,site,0});continue;
            }
            // Immediate native thermal release (not a fabricated claim).
            if(!coupled||a.id!=b.id||a.type!=b.type||a.quantity!=b.quantity||
               (a.state!=1&&a.state!=2&&a.state!=9&&a.state!=13)||(b.state!=0&&b.state!=3)||b.worker||b.destination!=-1||
               trace.size()>=8192)return false;
            if(certified&&a.state==9){
                int site=a.x+cfg.width*(a.y+cfg.height*a.z);
                Event r{tick.tick,uint32_t(trace.size()),13,a.worker,site,a.id,a.type,b.type,a.state,b.state,a.worker,b.worker,a.destination,b.destination,0};
                if(!valid_nutrition(r)||a.worker>cfg.dwarves)return false;trace.push_back(r);
            }else trace.push_back({tick.tick,std::uint32_t(trace.size()),8,0,a.destination,a.id,a.type,b.type,a.state,b.state,a.worker,b.worker,a.destination,b.destination,0});
        }
        if(bridge_worker&&action!=Environment::heat){
            if(!bridge_custody_envelope(*image)||!native_hubs||native_hubs->size()!=2||trace.size()!=1)return false;
            const auto& h=(*native_hubs)[0];const auto& a=(*native_hubs)[1];const auto& b=trace[0];
            if(!hub_event(h)||h.before_state||h.after_state!=1||h.site!=b.site||h.sequence||a.sequence!=1||h.tick!=tick.tick||a.tick!=tick.tick||
               std::tie(a.kind,a.recipe,a.site,a.uid,a.before_type,a.after_type,a.before_state,a.after_state,a.before_worker,a.after_worker,a.before_destination,a.after_destination,a.secondary_uid)!=
               std::tie(b.kind,b.recipe,b.site,b.uid,b.before_type,b.after_type,b.before_state,b.after_state,b.before_worker,b.after_worker,b.before_destination,b.after_destination,b.secondary_uid))return false;
            trace.swap(*native_hubs);native_hubs->clear();
        }else if(bridge_worker){
            // The native cycle is exact and zero-net in item custody. Verify
            // its full internal chronology and both endpoint item tuples.
            if(!bridge_custody_envelope(*image)||!native_hubs||native_hubs->size()!=4||!trace.empty())return false;
            const auto& h=(*native_hubs)[0];const auto& a=(*native_hubs)[1];const auto& b=(*native_hubs)[2];const auto& r=(*native_hubs)[3];
            const auto* item=ProductionExchange::lookup(*before,a.uid);
            if(!item||item->type!=4||item->state||item->worker||item->destination!=-1||!hub_event(h)||!hub_event(r)||h.site!=r.site||h.before_state||!h.after_state||r.before_state!=1||r.after_state||
               a.kind!=12||b.kind!=12||a.recipe||b.recipe||a.secondary_uid||b.secondary_uid||a.uid!=b.uid||a.site!=h.site||b.site!=h.site||
               a.before_type!=4||a.after_type!=4||b.before_type!=4||b.after_type!=4||a.before_state||a.after_state!=1||b.before_state!=1||b.after_state||
               a.before_worker||a.after_worker!=bridge_worker||b.before_worker!=bridge_worker||b.after_worker||
               a.before_destination!=-1||a.after_destination!=h.site||b.before_destination!=h.site||b.after_destination!=-1)return false;
            for(size_t j=0;j<native_hubs->size();++j){const auto& e=(*native_hubs)[j];if(e.sequence!=j||e.tick!=tick.tick||e.site<0||uint64_t(e.site)>=uint64_t(cfg.width)*cfg.height*cfg.levels)return false;}
            trace.swap(*native_hubs);native_hubs->clear();
        }else if(causal){
            // Verify the native stream is exactly the endpoint releases,
            // while preserving the actual relative order and hub chronology.
            if(!native_hubs)return false;
            auto key=[](const Event& r){return std::make_pair(r.kind==12?8:r.kind,r.uid);};
            std::map<std::pair<int,int>,Event> expected;
            for(const auto& r:trace)if(!expected.emplace(key(r),r).second)return false;
            for(size_t j=0;j<native_hubs->size();++j){const auto& r=(*native_hubs)[j];
                if(r.sequence!=j||r.tick!=tick.tick||r.site<0||uint64_t(r.site)>=uint64_t(cfg.width)*cfg.height*cfg.levels)return false;
                if(r.kind==20)continue;
                auto it=expected.find(key(r));if(it==expected.end())return false;const auto& e=it->second;
                if(std::tie(r.recipe,r.uid,r.before_type,r.after_type,r.before_state,r.after_state,r.before_worker,r.after_worker,r.before_destination,r.after_destination,r.secondary_uid)!=
                   std::tie(e.recipe,e.uid,e.before_type,e.after_type,e.before_state,e.after_state,e.before_worker,e.after_worker,e.before_destination,e.after_destination,e.secondary_uid)||
                   (r.kind!=12&&r.site!=e.site))return false;
                expected.erase(it);
            }
            if(!expected.empty())return false;
            trace.swap(*native_hubs);native_hubs->clear();
        }
        return ex.audit();
    }
    // New topology-aware dialects retain legacy native tick/environment
    // receipts and append a canonical ordered membership delta. This is a
    // command-boundary certificate, not an intra-phase native event stream.
    static bool hub_topology(const PhysicalExchange& prior,const PhysicalExchange& next,WorldId w,std::vector<Event>& trace,bool tick,bool phases=false,bool mutation=false,bool ordered=false){
        using Sites=std::set<int>;
        auto read=[&](const PhysicalExchange& ex,DFConfig& cfg,DFStats& stats)->std::optional<Sites>{
            auto image=ex.adapter_.native_checkpoint(w);if(!image||!basalt_provenance_envelope(*image))return std::nullopt;
            auto raw=LocalWorldSet::native_load(*image);if(!raw||df_get_config(raw.get(),&cfg)||df_get_stats(raw.get(),&stats))return std::nullopt;
            int count=df_copy_stockpiles(raw.get(),nullptr,0);if(count<0||uint64_t(count)>uint64_t(cfg.width)*cfg.height*cfg.levels)return std::nullopt;
            std::vector<DFStockpile> rows(static_cast<size_t>(count));if(df_copy_stockpiles(raw.get(),rows.data(),count)!=count)return std::nullopt;
            Sites sites;for(const auto& r:rows)if(r.x<0||r.x>=cfg.width||r.y<0||r.y>=cfg.height||r.z<0||r.z>=cfg.levels||
                r.id!=r.x+cfg.width*(r.y+cfg.height*r.z)||!sites.insert(r.id).second||(r.occupied!=0&&r.occupied!=1))return std::nullopt;
            return sites;
        };
        DFConfig a{},b{};DFStats x{},y{};auto old=read(prior,a,x),now=read(next,b,y);
        if(!old||!now||a.width!=b.width||a.height!=b.height||a.levels!=b.levels||uint64_t(x.tick)+unsigned(tick)!=y.tick)return false;
        if(phases){
            int phase=0,last=-1;bool suffix=false;
            for(const auto& r:trace){if(r.kind!=(mutation?20:19)){if(suffix&&!ordered)return false;continue;}suffix=true;
                if(r.recipe<1||r.recipe>9||r.recipe<phase||r.tick!=y.tick||r.site<0||uint64_t(r.site)>=uint64_t(a.width)*a.height*a.levels||r.uid!=r.site+1||
                   r.before_type||r.after_type||r.before_worker||r.after_worker||r.before_destination!=-1||r.after_destination!=-1||r.secondary_uid||
                   (r.before_state!=0&&r.before_state!=1)||r.after_state!=1-r.before_state)return false;
                if(r.recipe!=phase){phase=r.recipe;last=-1;}if((!mutation&&r.site<=last)||int(old->count(r.site))!=r.before_state)return false;last=r.site;
                if(r.after_state)old->insert(r.site);else old->erase(r.site);}
            return *old==*now;
        }
        Sites changes;std::set_symmetric_difference(old->begin(),old->end(),now->begin(),now->end(),std::inserter(changes,changes.end()));
        for(int site:changes){if(trace.size()>=8192)return false;
            trace.push_back({y.tick,uint32_t(trace.size()),18,0,site,site+1,0,0,int(old->count(site)),int(now->count(site)),0,0,-1,-1,0});}
        return true;
    }
    // Quiet geological hub edits cannot cancel any native reservation or
    // change a physical item, energy ledger or geological history.
    using Hub=std::tuple<int,int,int,int>;
    static std::optional<std::map<int,Hub>> hubs(const DFWorld* n){
        int count=df_copy_stockpiles(n,nullptr,0);if(count<0)return std::nullopt;
        std::vector<DFStockpile> rows(static_cast<size_t>(count));if(df_copy_stockpiles(n,rows.data(),count)!=count)return std::nullopt;
        std::map<int,Hub> result;for(const auto& r:rows)if(!result.emplace(r.id,Hub{r.x,r.y,r.z,r.occupied}).second)return std::nullopt;return result;
    }
    // Site-local mutation must not touch any live rescue/access face, path,
    // worker, victim or active resource claim. Keep exact unrelated actors.
    using ActorRows=std::vector<std::tuple<int,int,int,int,int,std::vector<int>>>;
    static std::optional<ActorRows> actor_rows(const DFWorld* n,int excluded=-1){
        ActorRows result;DFConfig cfg{};if(df_get_config(n,&cfg))return std::nullopt;
        auto add=[&](int kind,const DFNativeRescueReservation& r,const std::vector<int>& cells){
            if(int(r.tile)==excluded||std::find(cells.begin(),cells.end(),excluded)!=cells.end())return false;
            result.emplace_back(kind,r.victim,r.worker,r.tile,r.progress,cells);return true;};
        if(df_copy_rescue_reservations(n,nullptr,0)!=-2){
            auto rescue=rescue_inventory(n);if(!rescue)return std::nullopt;
            for(const auto& r:*rescue)if(!add(0,r.second,{}))return std::nullopt;
        }
        auto access=access_inventory(n);auto paths=access_paths(n);if(!access||!paths)return std::nullopt;
        for(const auto& r:*access)if(!add(r.second.first,r.second.second,paths->at(r.first).cells))return std::nullopt;
        std::vector<DFDwarf> dwarves(size_t(cfg.dwarves));
        int count=df_copy_dwarves(n,dwarves.data(),cfg.dwarves);if(count<0)return std::nullopt;
        for(int i=0;i<count;++i){const auto& d=dwarves[i];int site=d.x+cfg.width*(d.y+cfg.height*d.z);
            if(site==excluded)return std::nullopt;
            result.emplace_back(4,d.id,site,d.activity,d.health,std::vector<int>{d.food,d.drink,d.sleep,d.social,d.work,d.stamina,d.mood,d.stress,d.mining,d.crafting,d.farming});}
        return result;
    }
    static auto item_row(const DFItem& i){return std::tie(i.id,i.type,i.quantity,i.x,i.y,i.z,i.state,i.worker,i.destination);}
    static std::optional<int> hub_site(const PhysicalExchange& ex,WorldId w,TilePosition at){
        auto entry=ex.adapter_.find(w);DFConfig c{};
        if(!entry||df_get_config(entry->native.get(),&c)||at.x<0||at.y<0||at.z<0||at.x>=c.width||at.y>=c.height||at.z>=c.levels)return std::nullopt;
        return at.x+c.width*(at.y+c.height*at.z);
    }
    static bool lifetime_reconciled(const PhysicalExchange& ex,WorldId w,const std::map<Key,Epoch>& epochs){
        auto entry=ex.adapter_.find(w);if(!entry)return false;
        auto sites=hubs(entry->native.get());DFConfig c{};if(!sites||df_get_config(entry->native.get(),&c))return false;
        auto it=epochs.lower_bound({w.value,hub_base});
        for(;it!=epochs.end()&&it->first.first==w.value&&hub_epoch_key(it->first.second);++it){
            int site=it->first.second-hub_base;const auto& e=it->second.event;
            if(site>=c.width*c.height*c.levels||!it->second.observed||!hub_event(e)||e.site!=site||int(sites->erase(site))!=e.after_state)return false;}
        return sites->empty();
    }
    static bool custody_delta(const PhysicalExchange& before,const PhysicalExchange& after,WorldId w,int removed,int added,TilePosition at){
        auto a=before.adapter_.native_checkpoint(w),b=after.adapter_.native_checkpoint(w);
        if(!a||!b)return false;
        if(!removed&&!added)return *a==*b;
        auto n=LocalWorldSet::native_load(*a),m=LocalWorldSet::native_load(*b);
        auto x=before.adapter_.inventory(w),y=after.adapter_.inventory(w);DFStats t{},u{};DFConfig cfg{};
        if(!n||!m||!x||!y||df_get_config(n.get(),&cfg)||df_get_stats(n.get(),&t)||df_get_stats(m.get(),&u)||t.tick!=u.tick)return false;
        int site=at.x+cfg.width*(at.y+cfg.height*at.z);
        auto actors=actor_rows(n.get(),site),endactors=actor_rows(m.get(),site);
        auto h=hubs(n.get()),j=hubs(m.get());
        if(!actors||actors!=endactors||!h||h!=j||h->count(site))return false;
        auto filter=[&](const auto& rows,int skip){std::vector<DFItem> out;for(const auto& i:rows)if(i.id!=skip)out.push_back(i);return out;};
        auto old=filter(x->items,removed),now=filter(y->items,added);
        if(old.size()!=now.size()||x->items.size()!=old.size()+size_t(removed!=0)||y->items.size()!=now.size()+size_t(added!=0))return false;
        for(size_t i=0;i<old.size();++i){
            if(item_row(old[i])!=item_row(now[i]))return false;
            if((old[i].worker||old[i].destination!=-1||(old[i].state!=0&&old[i].state!=3))&&
                (old[i].destination==site||(old[i].x==at.x&&old[i].y==at.y&&old[i].z==at.z)))return false;
        }
        return true;
    }
    static bool geological_hub(PhysicalExchange& ex,WorldId w,bool add,TilePosition at,bool affected=false){
        if(!ex.basalt_frontiers_.count(w.value))return false;
        auto image=ex.adapter_.native_checkpoint(w);auto before=ex.adapter_.inventory(w);
        if(!image||!before||!basalt_provenance_envelope(*image))return false;
        auto raw=LocalWorldSet::native_load(*image);if(!raw)return false;
        auto quiet=[](DFWorld* n){int rescue=df_copy_rescue_reservations(n,nullptr,0);if(rescue!=0&&rescue!=-2)return false;
            for(int k=1;k<=3;++k)if(df_copy_access_reservations(n,k,nullptr,0)!=0)return false;return true;};
        DFConfig cfg{};if(df_get_config(raw.get(),&cfg)||at.x<0||at.y<0||at.z<0||at.x>=cfg.width||at.y>=cfg.height||at.z>=cfg.levels)return false;
        int site=at.x+cfg.width*(at.y+cfg.height*at.z);
        auto expected=hubs(raw.get());if(!expected)return false;
        if(add){if(!expected->emplace(site,Hub{at.x,at.y,at.z,0}).second)return false;}
        else {auto occupied=expected->find(site);if(occupied==expected->end()||std::get<3>(occupied->second)!=0)return false;expected->erase(occupied);}
        for(const auto& i:before->items)if((i.worker||i.destination!=-1||(i.state!=0&&i.state!=3))&&
            (!affected||i.destination==site||(i.x==at.x&&i.y==at.y&&i.z==at.z)))return false;
        std::optional<ActorRows> actors;
        if(affected){actors=actor_rows(raw.get(),site);if(!actors)return false;}
        else if(!quiet(raw.get()))return false;
        auto energy=observe_coupled_energy(raw.get());auto history=PhysicalExchange::basalt_window(raw.get());DFStats tick{},end{};
        if(!energy||!history||df_get_stats(raw.get(),&tick))return false;
        if((add?df_designate_structural_stockpile(raw.get(),at.x,at.y,at.z):df_remove_structural_stockpile(raw.get(),at.x,at.y,at.z)))return false;
        auto encoded=LocalWorldSet::native_save(raw.get());if(!encoded||*encoded==*image)return false;
        auto canonical=LocalWorldSet::native_load(*encoded);if(!canonical||(affected?actor_rows(canonical.get(),site)!=actors:!quiet(canonical.get()))||df_audit_logistics(canonical.get())||hubs(canonical.get())!=expected)return false;
        auto final=observe_coupled_energy(canonical.get());auto window=PhysicalExchange::basalt_window(canonical.get());
        auto tuple=[](const CoupledEnergy& e){return std::tie(e.lattice,e.items,e.total,e.initial_lattice,e.lattice_added,e.lattice_removed,e.item_added,e.item_removed);};
        auto& entry=ex.adapter_.worlds_.at(w.value);
        if(!final||tuple(*energy)!=tuple(*final)||!window||history->total!=window->total||history->rows!=window->rows||
           df_get_stats(canonical.get(),&end)||tick.tick!=end.tick||LocalWorldSet::native_save(canonical.get())!=encoded||!ex.adapter_.reconciled(entry,canonical.get()))return false;
        entry.native=std::move(canonical);auto after=ex.adapter_.inventory(w);
        if(!after||before->items.size()!=after->items.size())return false;
        auto row=[](const DFItem& i){return std::tie(i.id,i.type,i.quantity,i.x,i.y,i.z,i.state,i.worker,i.destination);};
        for(size_t i=0;i<before->items.size();++i)if(row(before->items[i])!=row(after->items[i]))return false;
        return ex.audit();
    }
    static bool cancel_structural(PhysicalExchange& ex,const Token& t,std::vector<Event>& trace){
        auto image=ex.adapter_.native_checkpoint(t.world);auto before=ex.adapter_.inventory(t.world);
        if(!image||!coupled_material_envelope(*image)||!before)return false;
        auto raw=LocalWorldSet::native_load(*image);DFStats tick{},end{};
        if(!raw||df_get_stats(raw.get(),&tick))return false;
        auto q=observe_coupled_energy(raw.get());
        if(!q||df_cancel_coupled_reservation(raw.get(),t.uid,t.worker,t.destination))return false;
        auto a=observe_coupled_energy(raw.get());auto encoded=LocalWorldSet::native_save(raw.get());
        auto& entry=ex.adapter_.worlds_.at(t.world.value);
        if(!a||a->total!=q->total||!encoded||!coupled_material_envelope(*encoded)||
           df_get_stats(raw.get(),&end)||end.tick!=tick.tick||!ex.adapter_.reconciled(entry,raw.get()))return false;
        entry.native=std::move(raw);auto after=ex.adapter_.inventory(t.world);
        if(!after||before->items.size()!=after->items.size())return false;
        bool released=false;
        for(const auto& b:before->items){
            auto* c=ProductionExchange::lookup(*after,b.id);
            if(!c||b.type!=c->type||b.quantity!=c->quantity)return false;
            if(ProductionExchange::claim_equal(b,*c))continue;
            if((b.state!=1&&b.state!=2&&b.state!=13)||(c->state!=0&&c->state!=3)||
               c->worker||c->destination!=-1||trace.size()>=8192)return false;
            released|=b.id==t.uid;
            trace.push_back({tick.tick,std::uint32_t(trace.size()),8,0,b.destination,b.id,b.type,c->type,b.state,c->state,b.worker,c->worker,b.destination,c->destination,0});
        }
        return released&&ex.audit();
    }
    bool append(Record r){
        if(journal_.size()>=history_capacity||(r.op!=8&&segment_>=segment_capacity))return false;
        auto next=PhysicalExchange::restore(state_.snapshot());if(!next)return false;
        auto w=world(r.world);std::vector<ClaimEvent> endpoints;
        const bool empty_at=r.at==TilePosition{};
        if(r.op!=7&&!r.units.empty())return false;
        // Do not allow an explicit legacy tick/environment dialect to erase
        // path authority. Reconcile every known path (including tombstones)
        // against the native predecessor even if this command emits no cells.
        // FE-034: promotion is an explicit new dialect, not a change to
        // historical op24. A zero-event reserved epoch persists even when
        // every access path has been released or there was no admission.
        const bool topology=has_topology_authority(w);
        const bool mutation=has_mutation_authority(w);
        const bool ordered=has_ordered_authority(w);
        const bool lifetime=has_hub_lifetime_authority(w);
        const bool environment_order=epochs_.count({w.value,environment_order_key})!=0;
        const bool environment_causal=epochs_.count({w.value,environment_causal_key})!=0;
        if(environment_causal&&(r.op==31||r.op==44))return false;
        if(environment_order&&r.op==31)return false;
        if((r.op==42&&(!ordered||lifetime))||((r.op==43||r.op==44||r.op==45||(r.op==46||r.op==47))&&!lifetime)||(lifetime&&(r.op==32||r.op==35)))return false;
        if(lifetime&&!lifetime_reconciled(state_,w,epochs_))return false;
        if((r.op==39||(r.op==40||r.op==48)||r.op==41)&&(!topology||!state_.basalt_frontiers_.count(r.world)))return false;
        if((r.op==39&&ordered)||((r.op==40||r.op==48)&&!ordered)||(r.op==34&&ordered))return false;
        if(r.op==41&&has_connected_authority(w))return false;
        if((r.op==32||r.op==33||r.op==34||r.op==35)&&(!topology||!state_.basalt_frontiers_.count(r.world)))return false;
        if((r.op==33&&mutation)||(r.op==34&&!mutation)||(r.op==30&&mutation))return false;

        // Promotion is explicit. Once marked, only combined topology/geometry
        // tick and environmental dialects can mutate native simulation state.
        if(topology&&(r.op==2||r.op==6||r.op==7||r.op==9||r.op==10||r.op==11||
            (r.op>=12&&r.op<=14)||(r.op>=16&&r.op<=29)))return false;
        if((r.op==29||r.op==30||r.op==31)&&(!state_.basalt_frontiers_.count(r.world)||
            (r.op==29?topology:!topology)))return false;
        if(has_geometry_authority(w)&&(r.op==22||r.op==25||r.op==6||r.op==7||r.op==11))return false;
        if(has_path_authority(w)){
            if(r.op==2||r.op==9||r.op==10||r.op==12||r.op==13||r.op==14||r.op==16||r.op==17||r.op==18||r.op==19||r.op==20||r.op==21)return false;
            if(r.op==22||r.op==23||r.op==24||r.op==25||r.op==29||r.op==30||r.op==31||r.op==32||r.op==33||r.op==34||r.op==35||r.op==39||(r.op==40||r.op==48)||r.op==41||r.op==42||r.op==43||r.op==44||r.op==45||(r.op==46||r.op==47)){auto it=epochs_.lower_bound({w.value,path_base});int previous=0;
                for(;it!=epochs_.end()&&it->first.first==w.value&&path_epoch_key(it->first.second);++it){int victim=(it->first.second-path_base)/8;if(victim!=previous){if(!access_path_observation(w,victim))return false;previous=victim;}}}
        }

        // Topology authority is opt-in on pre-path certified geological worlds.
        // Do not bypass existing rescue, nutrition or geometry authority.
        if(r.op==27||r.op==28){
            if(!state_.basalt_frontiers_.count(r.world)||has_path_authority(w))return false;
            auto it=epochs_.lower_bound({r.world,INT32_MIN});
            for(;it!=epochs_.end()&&it->first.first==r.world;++it)
                if(it->second.observed&&(it->second.event.kind==13||it->second.event.kind==14||it->second.event.kind==15))return false;
        }
        auto first_epoch=epochs_.lower_bound({r.world,0});
        bool structural_epochs=false;
        for(auto it=first_epoch;it!=epochs_.end()&&it->first.first==r.world;++it)if(it->second.event.kind==8||it->second.event.kind==12){structural_epochs=true;break;}
        switch(r.op){
        case 1: // enroll
            if(!r.world||!r.a||r.a>INT32_MAX||r.b||r.c||!empty_at||
                ProductionExchange::tracked(*next,w,int(r.a))||!next->enroll(w,int(r.a)))return false;
            break;
        case 2: // legacy authoritative native tick
            if(structural_epochs||!r.world||r.a||r.b||r.c||!empty_at||
                !([&]{const auto* entry=next->adapter_.find(w);std::uint64_t q=0,a=0,d=0;return entry&&!df_get_item_energy_stats(entry->native.get(),&q,&a,&d)?
                    coupled_tick(*next,w,r.production,r.trace):ProductionExchange::tick(*next,w,r.production,endpoints,&r.trace);}()))return false;
            break;
        case 3: // historical depart; marked endpoints cannot downgrade
            if(has_connected_authority(w)||has_connected_authority(world(r.c)))return false;
            if(next->depart({{state_.scope(),r.a},r.b,w,world(r.c),r.at})!=CustodyResult::accepted)return false;
            break;
        case 4: case 5: {
            auto old=state_.receipt(r.a);
            if(old&&(has_connected_authority(old->request.source)||has_connected_authority(old->request.destination)))return false;
            if(r.world||r.b||r.c||!empty_at||next->settle({state_.scope(),r.a},r.op==4?TransferStage::arrived:TransferStage::cancelled)!=CustodyResult::accepted)return false;
            break;
        }
        case 6: { // guard exact canonical item + native epoch
            if(!r.world||!r.a||!r.b||r.c||!empty_at)return false;
            auto t=claim(r.a);if(!t||!same_world(t->world,w)||t->epoch!=r.b||t->state<5||t->state>7)return false;
            auto img=next->adapter_.native_checkpoint(w);if(!img)return false;
            auto raw=LocalWorldSet::native_load(*img);DFConfig c{};
            if(!raw||df_get_config(raw.get(),&c)||t->site<0||c.width<=0||c.height<=0)return false;
            TilePosition at{t->site%c.width,(t->site/c.width)%c.height,t->site/(c.width*c.height)};
            if(!ProductionExchange::cancel_native_job(*next,w,t->recipe,at,endpoints,&r.trace))return false;
            break;
        }
        case 7:
            if(!r.world||r.a||r.b||r.c||!empty_at||!batch(*next,w,r.units,r.production))return false;
            break;
        case 8: // explicit archival segment boundary, retain certified prefix
            if(r.world||r.a||r.b||r.c||!empty_at||!segment_||generation_==UINT64_MAX)return false;
            break;
        case 28:
        case 9: // native environmental change, no elapsed tick or synthetic claim
            if(!r.world||r.a<1||r.a>6||r.b||r.c||!environment(*next,w,static_cast<Environment>(r.a),r.at,r.trace))return false;
            break;
        case 19: case 21: // certified immediate environmental reservation invalidations
            if(!r.world||r.a<1||r.a>6||r.b||r.c||!environment(*next,w,static_cast<Environment>(r.a),r.at,r.trace,true))return false;
            break;
        case 10: // extended tick: refresh every active structural token, even unchanged endpoints
            if(!r.world||r.a||r.b||r.c||!empty_at||!coupled_tick(*next,w,r.production,r.trace,true))return false;
            break;
        case 12: // variable-input structural tick; separate receipt dialect
            if(!r.world||r.a||r.b||r.c||!empty_at||!coupled_tick(*next,w,r.production,r.trace,true,&r.variable))return false;
            break;
        case 13: // chronological basalt event authority, legacy op12 unchanged
            if(!r.world||r.a||r.b||r.c||!empty_at||!chronological_tick(*next,w,r.trace,r.variable))return false;
            break;
        case 14: // opt-in exact structural custody transitions
            if(!r.world||r.a||r.b||r.c||!empty_at||!chronological_tick(*next,w,r.trace,r.variable,true))return false;
            break;
        case 27:
        case 16: // local consolidation with exact continuous custody
            if(!r.world||r.a||r.b||r.c||!empty_at||!chronological_tick(*next,w,r.trace,r.variable,true,true))return false;
            break;
        case 17: // exact native nutrition plus continuous structural custody
            if(!r.world||r.a||r.b||r.c||!empty_at||!chronological_tick(*next,w,r.trace,r.variable,true,false,true))return false;
            break;
        case 18: // concurrent rescue, nutrition and structural custody
            if(!r.world||r.a||r.b||r.c||!empty_at||!chronological_tick(*next,w,r.trace,r.variable,true,false,true,true))return false;
            break;
        case 20: // continuous native access and direct rescue authority
            if(!r.world||r.a||r.b||r.c||!empty_at||!chronological_tick(*next,w,r.trace,r.variable,true,false,true,true,true))return false;
            break;
        case 22:
            if(!r.world||r.a||r.b||r.c||!empty_at||!path_command(*next,w,r.trace,r.variable,false,Environment::heat,{}))return false;
            break;
        case 42: { // certify current membership, including authority with zero hubs
            if(!r.world||r.a||r.b||r.c||!empty_at)return false;
            auto entry=state_.adapter_.find(w);DFStats stats{};if(!entry||df_get_stats(entry->native.get(),&stats))return false;
            auto sites=hubs(entry->native.get());if(!sites||sites->size()>8192)return false;
            for(const auto& h:*sites)r.trace.push_back({stats.tick,uint32_t(r.trace.size()),21,1,h.first,h.first+1,0,0,1,1,0,0,-1,-1,0});
            break;
        }
        case 43: { // compare-and-edit by the exact admitted/retired hub epoch
            if(!r.world||(r.a!=1&&r.a!=2)||r.c)return false;
            auto site=hub_site(state_,w,r.at);auto epoch=hub_epoch(w,r.at);if(!site||!epoch||*epoch!=r.b||!geological_hub(*next,w,r.a==1,r.at,true))return false;
            auto entry=next->adapter_.find(w);DFStats stats{};if(!entry||df_get_stats(entry->native.get(),&stats))return false;
            r.trace.push_back({stats.tick,0,21,2,*site,*site+1,0,0,int(r.a==2),int(r.a==1),0,0,-1,-1,0});
            break;
        }
        case 48:
            if(!r.world||r.a||r.b||r.c||!empty_at||!lifetime||!has_connected_authority(w)||!path_command(*next,w,r.trace,r.variable,false,Environment::heat,{},true,true,true,true,false,0,true))return false;
            break;
        case 39: case 40: // native cross-phase chronology
            if(!r.world||r.a||r.b||r.c||!empty_at||!path_command(*next,w,r.trace,r.variable,false,Environment::heat,{},true,true,true,true))return false;
            break;
        case 41: // opt-in connected custody; do not strand existing escrow
            if(!r.world||r.a||r.b||r.c||!empty_at)return false;
            for(const auto& entry:state_.receipts_){const auto& t=entry.second;
                if(t.stage==TransferStage::transit&&(same_world(t.request.source,w)||same_world(t.request.destination,w))&&
                    (!has_topology_authority(t.request.source)||!has_topology_authority(t.request.destination)))return false;}
            break;
        case 33: case 34: // strict geometry, local merges, native mutation order
            if(!r.world||r.a||r.b||r.c||!empty_at||!path_command(*next,w,r.trace,r.variable,false,Environment::heat,{},true,true,true))return false;
            break;
        case 35: // affected-site edit, preserve unrelated live reservation authority
            if(!r.world||r.a<1||r.a>2||r.b||r.c||!geological_hub(*next,w,r.a==1,r.at,true))return false;
            break;
        case 36: case 37: case 38: { // explicit two-world custody, no implicit global settlement
            auto dest=world(r.c);
            if(!topology||!has_topology_authority(dest)||r.world==r.c||!r.a)return false;
            if(r.op==36){
                if(!r.b||next->depart({{state_.scope(),r.a},r.b,w,dest,r.at})!=CustodyResult::accepted)return false;
                auto t=next->receipt(r.a);
                if(!t||!custody_delta(state_,*next,w,t->source_uid,0,t->recovery)||!custody_delta(state_,*next,dest,0,0,{}))return false;
            }else{
                auto t=state_.receipt(r.a);if(r.b||!empty_at||!t||!same_world(t->request.source,w)||!same_world(t->request.destination,dest))return false;
                if(next->settle({state_.scope(),r.a},r.op==37?TransferStage::arrived:TransferStage::cancelled)!=CustodyResult::accepted)return false;
                auto end=next->receipt(r.a);if(!end)return false;
                if(r.op==37){if(!custody_delta(state_,*next,w,0,0,{})||!custody_delta(state_,*next,dest,0,end->result_uid,t->request.delivery))return false;}
                else if(!custody_delta(state_,*next,w,0,end->result_uid,t->recovery)||!custody_delta(state_,*next,dest,0,0,{}))return false;
            }
            break;
        }
        case 32: // guarded quiet hub edit after combined promotion
            if(!r.world||r.a<1||r.a>2||r.b||r.c||!geological_hub(*next,w,r.a==1,r.at))return false;
            break;
        case 29: case 30:
            if(!r.world||r.a||r.b||r.c||!empty_at||!path_command(*next,w,r.trace,r.variable,false,Environment::heat,{},true,true))return false;
            break;
        case 47: // fluid drain and native bridge reservation admission
            if(!r.world||(r.a!=4&&r.a!=6)||!r.b||r.b>INT32_MAX||r.c||!has_connected_authority(w)||!path_command(*next,w,r.trace,r.variable,true,static_cast<Environment>(r.a),r.at,true,true,true,true,true,int(r.b)))return false;
            break;
        case 46: // explicitly request a native bridge retry then heat interruption
            if(!r.world||r.a!=1||!r.b||r.b>INT32_MAX||r.c||!has_connected_authority(w)||!path_command(*next,w,r.trace,r.variable,true,Environment::heat,r.at,true,true,true,true,true,int(r.b)))return false;
            break;
        case 45:
            if(!r.world||r.a<1||r.a>6||r.b||r.c||!path_command(*next,w,r.trace,r.variable,true,static_cast<Environment>(r.a),r.at,true,true,true,true,true))return false;
            break;
        case 44:
            if(!r.world||r.a<1||r.a>6||r.b||r.c||!path_command(*next,w,r.trace,r.variable,true,static_cast<Environment>(r.a),r.at,true,true,true,true))return false;
            break;
        case 31:
            if(!r.world||r.a<1||r.a>6||r.b||r.c||!path_command(*next,w,r.trace,r.variable,true,static_cast<Environment>(r.a),r.at))return false;
            break;
        case 25: // mandatory full admission geometry, atomically promote
        case 24:
            if(!r.world||r.a||r.b||r.c||!empty_at||!path_command(*next,w,r.trace,r.variable,false,Environment::heat,{},true))return false;
            break;
        case 23:
            if(!r.world||r.a<1||r.a>6||r.b||r.c||!path_command(*next,w,r.trace,r.variable,true,static_cast<Environment>(r.a),r.at))return false;
            break;
        case 26:
            if(has_path_authority(w)||!r.world||r.a<1||r.a>2||r.b||r.c||!geological_hub(*next,w,r.a==1,r.at))return false;
            break;
        case 15: { // Explicitly certify complete native geological history before truncation.
            if(!r.world||r.a||r.b||r.c||!empty_at||next->basalt_frontiers_.count(r.world))return false;
            auto image=next->adapter_.native_checkpoint(w);
            if(!image||!basalt_provenance_envelope(*image))return false;
            auto raw=LocalWorldSet::native_load(*image);
            if(!raw)return false;
            auto history=PhysicalExchange::basalt_window(raw.get());
            if(!history||!next->certify_basalt(w,raw.get(),*history))return false;
            break;
        }
        case 11: {
            if(!r.world||!r.a||!r.b||r.c||!empty_at)return false;
            auto t=claim(r.a);if(!t||!same_world(t->world,w)||t->epoch!=r.b||(t->state!=1&&t->state!=2)||
                !cancel_structural(*next,*t,r.trace))return false;
            break;
        }
        default:return false;
        }
        if((r.op==27||r.op==28)&&!hub_topology(state_,*next,w,r.trace,r.op==27))return false;
        if((r.op==29||r.op==30||r.op==31)&&!hub_topology(state_,*next,w,r.trace,r.op!=31,r.op!=31))return false;
        if((r.op==33||r.op==34)&&!hub_topology(state_,*next,w,r.trace,true,true,true))return false;
        if((r.op==44||r.op==45||(r.op==46||r.op==47))&&!hub_topology(state_,*next,w,r.trace,false,true,true,true))return false;
        if((r.op==39||(r.op==40||r.op==48))&&!hub_topology(state_,*next,w,r.trace,true,true,true,true))return false;
        auto event_count=r.trace.size()+r.production.size();
        for(const auto& v:r.variable)event_count+=1+v.inputs.size();
        if(!next->audit()||event_count>event_capacity-events_)return false;
        auto epochs=epochs_;
        if(r.op==25&&!epochs.emplace(Key{r.world,geometry_key},Epoch{1,Event{},false}).second)return false;
        if(r.op==29){if(!epochs.emplace(Key{r.world,topology_key},Epoch{1,Event{},false}).second)return false;
            if(!has_geometry_authority(w))epochs.emplace(Key{r.world,geometry_key},Epoch{1,Event{},false});}
        if(r.op==33&&!epochs.emplace(Key{r.world,mutation_key},Epoch{1,Event{},false}).second)return false;
        if(r.op==39){if(!mutation)epochs.emplace(Key{r.world,mutation_key},Epoch{1,Event{},false});
            if(!epochs.emplace(Key{r.world,ordered_key},Epoch{1,Event{},false}).second)return false;}
        if((r.op==44||r.op==45||(r.op==46||r.op==47))&&!environment_order&&!epochs.emplace(Key{r.world,environment_order_key},Epoch{1,Event{},false}).second)return false;
        if((r.op==45||(r.op==46||r.op==47))&&!environment_causal&&!epochs.emplace(Key{r.world,environment_causal_key},Epoch{1,Event{},false}).second)return false;
        if(r.op==42&&!epochs.emplace(Key{r.world,lifetime_key},Epoch{1,Event{},false}).second)return false;
        if(r.op==41&&!epochs.emplace(Key{r.world,connected_key},Epoch{1,Event{},false}).second)return false;
        const unsigned dialect=r.op==27?16:r.op==28?9:(r.op==29||r.op==30||r.op==33||r.op==34||r.op==39||(r.op==40||r.op==48))?24:(r.op==31||r.op==44||r.op==45||(r.op==46||r.op==47))?23:r.op;
        for(const auto& e:r.trace){
            if(e.kind==18||e.kind==19||e.kind==20||e.kind==21){
                if(lifetime||r.op==42){
                    if(!hub_event(e))return false;auto& h=epochs[{r.world,hub_base+e.site}];
                    if(h.value==UINT64_MAX||(r.op==42?(h.observed||e.kind!=21||e.recipe!=1):(int(h.observed&&h.event.after_state)!=e.before_state)))return false;
                    ++h.value;h.event=e;h.observed=true;
                }
                continue;
            }
            // FE-016 completions remain proof-only; FE-017 endpoints become
            // epochs only after explicit structural authority is selected.
            if(e.kind>=6&&!(e.kind==12&&(r.op==45||(r.op==46||r.op==47)||dialect==14||dialect==16||dialect==17||dialect==18||dialect==20||dialect==22||dialect==24||dialect==25))&&!(e.kind==13&&(dialect==17||dialect==18||dialect==19||dialect==20||dialect==21||dialect==22||dialect==24||dialect==25||dialect==23))&&!(e.kind==14&&(dialect==18||dialect==19||dialect==20||dialect==21||dialect==22||dialect==24||dialect==25||dialect==23))&&!(e.kind==15&&(dialect==20||dialect==21||dialect==22||dialect==24||dialect==25||dialect==23))&&!(e.kind==16&&(dialect==22||dialect==23||dialect==24||dialect==25))&&
               (e.kind!=8||(dialect!=10&&dialect!=12&&dialect!=13&&dialect!=14&&dialect!=16&&dialect!=17&&dialect!=18&&dialect!=19&&dialect!=20&&dialect!=21&&dialect!=22&&dialect!=24&&dialect!=25&&dialect!=23&&!structural_epochs)))continue;
            // Negative keys are the disjoint victim-actor namespace.
            auto& entry=epochs[{r.world,e.kind==16?path_key(e.uid,e.secondary_uid):e.kind==15?access_key(e.uid):e.kind==14?-e.uid:e.uid}];if(entry.value==UINT64_MAX)return false;
            if(e.kind==16){if(!valid_path(e))return false;if(entry.observed){const auto& p=entry.event;
                if(p.kind!=16||p.after_state!=e.before_state||p.after_worker!=e.before_worker||p.after_destination!=e.before_destination||(e.before_state&&(p.after_type!=e.before_type||p.recipe!=e.recipe)))return false;}}
            if(e.kind==15){if(!valid_access(e))return false;if(entry.observed){const auto& prev=entry.event;
                if(prev.kind!=15||prev.after_state!=e.before_state||prev.after_worker!=e.before_worker||prev.after_destination!=e.before_destination||prev.after_type!=e.before_type||(e.before_state&&prev.recipe!=e.recipe))return false;}}
            if(e.kind==14&&entry.observed){
                const auto& prev=entry.event;
                if(prev.kind!=14||prev.after_state!=e.before_state||prev.after_worker!=e.before_worker||
                   prev.after_destination!=e.before_destination||prev.after_type!=e.before_type)return false;
            }
            if((r.op==46||r.op==47)&&e.kind==12&&entry.observed&&(entry.event.kind==8||entry.event.kind==12||entry.event.kind==13)){
                const auto& p=entry.event;if(p.after_state!=e.before_state||p.after_worker!=e.before_worker||p.after_destination!=e.before_destination||p.after_type!=e.before_type)return false;}
            if(e.kind==13&&entry.observed&&entry.event.kind==13){const auto& p=entry.event;
                if(p.after_state!=e.before_state||p.after_worker!=e.before_worker||p.after_destination!=e.before_destination)return false;}
            ++entry.value;entry.event=e;entry.observed=true;
        }
        if((lifetime||r.op==42)&&!lifetime_reconciled(*next,w,epochs))return false;
        if(anchor_.size()==32&&epochs.size()>65536)return false;
        if(journal_.size()==journal_.capacity())journal_.reserve(std::min(history_capacity,std::max(std::size_t(1),journal_.capacity()*2)));
#ifdef FE009_TEST_FAULT_INJECTION
        if(fail_)throw std::bad_alloc();
#endif
        events_+=event_count;
        if(r.op==8){++generation_;segment_=0;}else ++segment_;
        journal_.push_back(std::move(r));epochs_.swap(epochs);state_=std::move(*next);return true;
    }
    bool apply(Record r){try{return append(std::move(r));}catch(...){return false;}}
public:
#ifdef FE009_TEST_FAULT_INJECTION
    static void fail_publication(bool v)noexcept{fail_=v;}
    // Test-only view of the real strict receipt verifier. Inputs represent
    // native predecessor/terminal geometry, not fabricated world mutations.
    static bool test_geometry_lifetime(int kind,int victim,int worker,const std::vector<int>& before,int replacement,const std::vector<int>& after,const std::vector<Event>& rows,const DFConfig& cfg){
        PathMap initial,final;
        if(!before.empty())initial.emplace(victim,AccessPath{kind,worker,before});
        if(!after.empty())final.emplace(victim,AccessPath{kind,replacement,after});
        return path_transition(initial,final,rows,cfg,true);
    }
#endif
    static std::optional<UnifiedProductionSession> migrate(const Bytes& fep2){
        try{
            auto old=ProductionSession::restore(fep2);if(!old||old->snapshot()!=fep2)return std::nullopt;
            auto ex=PhysicalExchange::restore(old->segment().exchange().snapshot());if(!ex)return std::nullopt;
            UnifiedProductionSession result(fep2,std::move(*ex));
            for(const auto& e:old->claims())++result.epochs_[{e.world.value,e.uid}].value;
            return result;
        }catch(...){return std::nullopt;}
    }
    const PhysicalExchange& exchange()const noexcept{return state_;}
    const std::vector<Record>& records()const noexcept{return journal_;}
    std::uint64_t generation()const noexcept{return generation_;}
    std::optional<Token> claim(std::uint64_t id)const{
        auto i=state_.item(id);if(!i||i->retired||i->transit)return std::nullopt;
        auto e=epochs_.find({i->owner.value,i->uid});
        if(e==epochs_.end()||!e->second.observed)return std::nullopt;
        const auto& r=e->second.event;
        const bool structural=r.kind==8||r.kind==12;
        if((structural?(r.after_state!=1&&r.after_state!=2):(r.after_state<5||r.after_state>7))||r.after_worker<=0||r.after_destination<0)return std::nullopt;
        auto p=state_.observed(i->owner,i->uid);
        if(!p||p->state!=r.after_state||p->worker!=r.after_worker||p->destination!=r.after_destination)return std::nullopt;
        return Token{i->owner,id,e->second.value,i->uid,r.recipe,structural?r.after_destination:r.site,r.after_state,r.after_worker,r.after_destination};
    }
    // Food is not exchange-enrolled. Expose its certified local UID epoch
    // only while the current native inventory still agrees with the receipt.
    std::optional<NutritionObservation> nutrition_observation(WorldId w,int uid)const{
        if(!same_world(w,world(w.value))||uid<=0)return std::nullopt;
        auto it=epochs_.find({w.value,uid});if(it==epochs_.end()||!it->second.observed||it->second.event.kind!=13)return std::nullopt;
        const auto& r=it->second.event;auto observed=state_.observed(w,uid);
        if(r.after_state==4?bool(observed):(!observed||observed->state!=r.after_state||observed->worker!=r.after_worker||observed->destination!=r.after_destination))return std::nullopt;
        return NutritionObservation{it->second.value,r};
    }
    std::optional<RescueObservation> rescue_observation(WorldId w,int victim)const{
        if(!same_world(w,world(w.value))||victim<=0)return std::nullopt;
        auto it=epochs_.find({w.value,-victim});if(it==epochs_.end()||!it->second.observed||it->second.event.kind!=14)return std::nullopt;
        auto native=state_.adapter_.find(w);if(!native)return std::nullopt;
        auto live=rescue_inventory(native->native.get());if(!live)return std::nullopt;
        const auto& e=it->second.event;auto job=live->find(victim);
        if(e.after_state?(job==live->end()||int(job->second.worker)!=e.after_worker||int(job->second.tile)!=e.site||int(job->second.progress)!=e.after_type):job!=live->end())return std::nullopt;
        return NutritionObservation{it->second.value,e};
    }
    std::optional<RescueObservation> access_observation(WorldId w,int victim)const{
        if(!same_world(w,world(w.value))||victim<=0||victim>=INT32_MAX/2)return std::nullopt;
        auto it=epochs_.find({w.value,access_key(victim)});if(it==epochs_.end()||!it->second.observed||it->second.event.kind!=15)return std::nullopt;
        auto native=state_.adapter_.find(w);if(!native)return std::nullopt;auto live=access_inventory(native->native.get());if(!live)return std::nullopt;
        const auto& e=it->second.event;auto job=live->find(victim);
        if(e.after_state?(job==live->end()||job->second.first!=e.recipe||int(job->second.second.worker)!=e.after_worker||int(job->second.second.tile)!=e.after_destination||int(job->second.second.progress)!=e.after_type):job!=live->end())return std::nullopt;
        return RescueObservation{it->second.value,e};
    }
    std::optional<std::vector<int>> access_path_observation(WorldId w,int victim)const{
        if(!same_world(w,world(w.value))||victim<=0||victim>=((INT32_MIN/4-path_base)/8))return std::nullopt;
        auto native=state_.adapter_.find(w);if(!native)return std::nullopt;auto live=access_paths(native->native.get());if(!live)return std::nullopt;
        auto job=live->find(victim);std::vector<int> result=job==live->end()?std::vector<int>{}:job->second.cells;bool observed=false;
        for(int j=0;j<8;++j){auto it=epochs_.find({w.value,path_key(victim,j)});bool present=j<int(result.size());if(it==epochs_.end()){if(present)return std::nullopt;continue;}
            const auto& r=it->second.event;observed=true;if(!it->second.observed||!valid_path(r)||r.after_state!=int(present)||(present&&(r.after_type!=int(result.size())||r.after_destination!=result[j]||r.after_worker!=job->second.worker||r.recipe!=job->second.kind)))return std::nullopt;}
        return observed?std::optional<std::vector<int>>(std::move(result)):std::nullopt;
    }
    bool has_hub_lifetime_authority(WorldId w)const{return same_world(w,world(w.value))&&epochs_.count({w.value,lifetime_key})!=0;}
    std::optional<std::uint64_t> hub_epoch(WorldId w,TilePosition at)const{
        if(!has_hub_lifetime_authority(w))return std::nullopt;auto site=hub_site(state_,w,at);if(!site)return std::nullopt;
        auto it=epochs_.find({w.value,hub_base+*site});return it==epochs_.end()?0:it->second.value;
    }
    bool promote_hub_lifetimes(WorldId w){return same_world(w,world(w.value))&&apply({42,w.value,0,0,0,{},{},{},{}});}
    bool edit_hub_lifetime(WorldId w,bool add,TilePosition at,std::uint64_t expected){return same_world(w,world(w.value))&&apply({43,w.value,add?1u:2u,expected,0,at,{},{},{}});}
    bool has_ordered_authority(WorldId w)const{return same_world(w,world(w.value))&&epochs_.count({w.value,ordered_key})!=0;}
    bool has_connected_authority(WorldId w)const{return same_world(w,world(w.value))&&epochs_.count({w.value,connected_key})!=0;}
    bool promote_ordered_topology(WorldId w){return same_world(w,world(w.value))&&apply({39,w.value,0,0,0,{},{},{},{}});}
    bool step_ordered_topology(WorldId w){return same_world(w,world(w.value))&&apply({40,w.value,0,0,0,{},{},{},{}});}
    bool step_bridge_fluid(WorldId w){return same_world(w,world(w.value))&&apply({48,w.value,0,0,0,{},{},{},{}});}
    bool promote_connected_authority(WorldId w){return same_world(w,world(w.value))&&apply({41,w.value,0,0,0,{},{},{},{}});}
    bool has_mutation_authority(WorldId w)const{return same_world(w,world(w.value))&&epochs_.count({w.value,mutation_key})!=0;}
    bool promote_hub_mutation(WorldId w){return same_world(w,world(w.value))&&apply({33,w.value,0,0,0,{},{},{},{}});}
    bool step_hub_mutation(WorldId w){return same_world(w,world(w.value))&&apply({34,w.value,0,0,0,{},{},{},{}});}
    bool edit_affected_hub(WorldId w,bool add,TilePosition at){if(has_hub_lifetime_authority(w)){auto epoch=hub_epoch(w,at);return epoch&&edit_hub_lifetime(w,add,at,*epoch);}return same_world(w,world(w.value))&&apply({35,w.value,add?1u:2u,0,0,at,{},{},{}});}
    bool edit_combined_hub(WorldId w,bool add,TilePosition at){return same_world(w,world(w.value))&&apply({32,w.value,add?1u:2u,0,0,at,{},{},{}});}
    bool certified_topology_checkpoint(WorldId w)const{return has_geometry_authority(w)&&state_.basalt_frontiers_.count(w.value)!=0;}
    bool has_topology_authority(WorldId w)const{return same_world(w,world(w.value))&&epochs_.count({w.value,topology_key})!=0;}
    bool promote_hub_topology(WorldId w){return same_world(w,world(w.value))&&apply({29,w.value,0,0,0,{},{},{},{}});}
    bool step_topology_geometry(WorldId w){return same_world(w,world(w.value))&&apply({30,w.value,0,0,0,{},{},{},{}});}
    bool bridge_environment_cycle(WorldId w,int worker,TilePosition at){return worker>0&&same_world(w,world(w.value))&&apply({46,w.value,1,unsigned(worker),0,at,{},{},{}});}
    bool bridge_fluid_admission(WorldId w,Environment action,int worker,TilePosition at){return worker>0&&same_world(w,world(w.value))&&apply({47,w.value,unsigned(action),unsigned(worker),0,at,{},{},{}});}
    bool change_causal_environment(WorldId w,Environment action,TilePosition at){return same_world(w,world(w.value))&&apply({45,w.value,static_cast<unsigned>(action),0,0,at,{},{},{}});}
    bool change_topology_environment(WorldId w,Environment action,TilePosition at){if(epochs_.count({w.value,environment_causal_key}))return change_causal_environment(w,action,at);return same_world(w,world(w.value))&&apply({has_hub_lifetime_authority(w)?44u:31u,w.value,static_cast<unsigned>(action),0,0,at,{},{},{}});}
    bool has_geometry_authority(WorldId w)const{return same_world(w,world(w.value))&&epochs_.count({w.value,geometry_key})!=0;}
    bool has_path_authority(WorldId w)const{if(has_geometry_authority(w))return true;auto it=epochs_.lower_bound({w.value,path_base});return it!=epochs_.end()&&it->first.first==w.value&&path_epoch_key(it->first.second);}
    bool promote_access_geometry(WorldId w){return same_world(w,world(w.value))&&apply({25,w.value,0,0,0,{},{},{},{}});}
    bool step_access_geometry(WorldId w){if(has_ordered_authority(w))return step_ordered_topology(w);if(has_mutation_authority(w))return step_hub_mutation(w);if(has_topology_authority(w))return step_topology_geometry(w);return same_world(w,world(w.value))&&apply({24,w.value,0,0,0,{},{},{},{}});}
    bool step_access_path(WorldId w){return same_world(w,world(w.value))&&apply({22,w.value,0,0,0,{},{},{},{}});}
    bool step_access(WorldId w){return has_geometry_authority(w)?step_access_geometry(w):has_path_authority(w)?step_access_path(w):same_world(w,world(w.value))&&apply({20,w.value,0,0,0,{},{},{},{}});}
    bool enroll(WorldId w,int uid){return same_world(w,world(w.value))&&uid>0&&apply({1,w.value,std::uint64_t(uid),0,0,{},{},{},{}});}
    bool step(WorldId w){return same_world(w,world(w.value))&&apply({2,w.value,0,0,0,{},{},{},{}});}
    bool step_structural(WorldId w){return same_world(w,world(w.value))&&apply({10,w.value,0,0,0,{},{},{},{}});}
    bool step_variable(WorldId w){return same_world(w,world(w.value))&&apply({12,w.value,0,0,0,{},{},{},{},{}});}
    bool step_chronological(WorldId w){return same_world(w,world(w.value))&&apply({13,w.value,0,0,0,{},{},{},{}});}
    bool step_rescue(WorldId w){
        if(!same_world(w,world(w.value)))return false;
        if(has_geometry_authority(w))return step_access_geometry(w);
        auto it=epochs_.lower_bound({w.value,INT32_MIN});if(it!=epochs_.end()&&it->first.first==w.value&&access_epoch_key(it->first.second))return step_access(w);
        return apply({18,w.value,0,0,0,{},{},{},{}});
    }
    bool step_nutrition(WorldId w){return same_world(w,world(w.value))&&apply({17,w.value,0,0,0,{},{},{},{}});}
    bool step_hub_topology(WorldId w){return same_world(w,world(w.value))&&apply({27,w.value,0,0,0,{},{},{},{}});}
    bool change_hub_environment(WorldId w,Environment action,TilePosition at){return same_world(w,world(w.value))&&apply({28,w.value,static_cast<unsigned>(action),0,0,at,{},{},{}});}
    bool step_consolidation(WorldId w){return same_world(w,world(w.value))&&apply({16,w.value,0,0,0,{},{},{},{}});}
    bool step_continuous(WorldId w){return same_world(w,world(w.value))&&apply({14,w.value,0,0,0,{},{},{},{}});}
    bool edit_geological_hub(WorldId w,bool add,TilePosition at){return same_world(w,world(w.value))&&apply({26,w.value,add?1u:2u,0,0,at,{},{},{}});}
    bool certify_geological_frontier(WorldId w){return same_world(w,world(w.value))&&apply({15,w.value,0,0,0,{},{},{},{}});}
    bool depart(const PhysicalRequest& r){return r.request.scope==state_.scope()&&same_world(r.source,world(r.source.value))&&same_world(r.destination,world(r.destination.value))&&apply({has_topology_authority(r.source)&&has_topology_authority(r.destination)?36u:3u,r.source.value,r.request.value,r.item,r.destination.value,r.delivery,{},{},{}});}
    bool settle(RequestId r,TransferStage status){if(r.scope!=state_.scope()||(status!=TransferStage::arrived&&status!=TransferStage::cancelled))return false;
        auto t=state_.receipt(r.value);
        if(t&&has_topology_authority(t->request.source)&&has_topology_authority(t->request.destination))
            return apply({status==TransferStage::arrived?37u:38u,t->request.source.value,r.value,0,t->request.destination.value,{},{},{},{}});
        return apply({status==TransferStage::arrived?4u:5u,0,r.value,0,0,{},{},{},{}});}
    bool cancel_claim(const Token& t){try{auto live=claim(t.item);return live&&*live==t&&apply({(t.state==1||t.state==2)?11u:6u,t.world.value,t.item,t.epoch,0,{},{},{},{}});}catch(...){return false;}}
    bool convert(WorldId w,const std::vector<ConversionUnit>& units){try{return same_world(w,world(w.value))&&apply({7,w.value,0,0,0,{},units,{},{}});}catch(...){return false;}}
    bool change_environment(WorldId w,Environment action,TilePosition at){
        if(!same_world(w,world(w.value)))return false;
        if(has_geometry_authority(w))return change_environment_access_path(w,action,at);
        // Keep op9 byte-compatible on replay and for legacy callers. Once a
        // rescue or nutrition epoch exists, normal edits must maintain it.
        auto it=epochs_.lower_bound({w.value,INT32_MIN});
        for(;it!=epochs_.end()&&it->first.first==w.value;++it)if(it->second.observed&&(it->second.event.kind==13||it->second.event.kind==14||it->second.event.kind==15))return change_environment_certified(w,action,at);
        return apply({9,w.value,static_cast<unsigned>(action),0,0,at,{},{},{}});
    }
    bool change_environment_certified(WorldId w,Environment action,TilePosition at){
        if(!same_world(w,world(w.value)))return false;
        if(has_geometry_authority(w))return change_environment_access_path(w,action,at);
        auto it=epochs_.lower_bound({w.value,INT32_MIN});if(it!=epochs_.end()&&it->first.first==w.value&&access_epoch_key(it->first.second))return change_environment_access(w,action,at);
        return apply({19,w.value,static_cast<unsigned>(action),0,0,at,{},{},{}});
    }
    bool change_environment_access_path(WorldId w,Environment action,TilePosition at){if(has_topology_authority(w))return change_topology_environment(w,action,at);return same_world(w,world(w.value))&&apply({23,w.value,static_cast<unsigned>(action),0,0,at,{},{},{}});}
    bool change_environment_access(WorldId w,Environment action,TilePosition at){return has_path_authority(w)?change_environment_access_path(w,action,at):same_world(w,world(w.value))&&apply({21,w.value,static_cast<unsigned>(action),0,0,at,{},{},{}});}
    bool rotate(){return apply({8,0,0,0,0,{},{},{},{}});}
    std::optional<ProductionReconciliation> reconcile()const{
        auto p=ProductionExchange::migrate(state_.snapshot());return p?p->reconcile():std::nullopt;
    }
    Bytes snapshot()const{return encode(false);}
private:
    Bytes encode(bool archived)const{
        auto final=state_.snapshot();
        Bytes b=archived?Bytes{'F','P','T','1'}:Bytes{'F','E','P','3'};put(b,1);put(b,anchor_.size());put(b,final.size());put(b,journal_.size());
        b.insert(b.end(),anchor_.begin(),anchor_.end());
        for(const auto& r:journal_){
            put(b,r.op);for(auto v:{r.world,r.a,r.b,r.c})put(b,v,8);pos(b,r.at);put(b,r.units.size());
            for(const auto& u:r.units){put(b,std::uint32_t(u.recipe));put(b,u.first,8);put(b,u.second,8);pos(b,u.delivery);}
            auto rows=receipt(r);put(b,rows.size());b.insert(b.end(),rows.begin(),rows.end());
        }
        b.insert(b.end(),final.begin(),final.end());put(b,persistence_detail::crc32(b,b.size()));return b;
    }
    static std::optional<UnifiedProductionSession> replay(const Bytes& b,std::optional<UnifiedProductionSession> seed){
        try{
            if(b.size()<24||b.size()>24+ProductionSession::checkpoint_max+PhysicalExchange::checkpoint_max+history_capacity*(68+32*batch_capacity)+event_capacity*73||
                b[0]!='F'||(seed?(b[1]!='P'||b[2]!='T'||b[3]!='1'):(b[1]!='E'||b[2]!='P'||b[3]!='3')))return std::nullopt;
            std::size_t p=4;auto get=[&](unsigned n=4){if(p>b.size()||n>b.size()-p)throw std::runtime_error("short FEP3");return detail::get(b,p,n);};
            if(get()!=1)return std::nullopt;
            auto base=get(),end=get(),count=get();if(base>ProductionSession::checkpoint_max||end>PhysicalExchange::checkpoint_max||count>history_capacity||base+end>b.size()-24)return std::nullopt;
            std::size_t limit=b.size()-4-static_cast<std::size_t>(end),cp=b.size()-4;
            if(detail::get(b,cp,4)!=persistence_detail::crc32(b,b.size()-4))return std::nullopt;
            Bytes anchor(b.begin()+20,b.begin()+static_cast<std::ptrdiff_t>(20+base));
            const bool archived=bool(seed);
            if(seed&&seed->anchor_!=anchor)return std::nullopt;
            auto s=seed?std::move(seed):migrate(anchor);if(!s)return std::nullopt;
            p+=static_cast<std::size_t>(base);
            auto position=[&](){return TilePosition{si(get()),si(get()),si(get())};};
            for(std::size_t i=0;i<count;++i){
                if(p>limit||limit-p<56)return std::nullopt;
                Record r;r.op=static_cast<unsigned>(get());r.world=get(8);r.a=get(8);r.b=get(8);r.c=get(8);r.at=position();
                auto n=get();if(n>batch_capacity||p>limit||n>(limit-p)/32)return std::nullopt;
                for(std::size_t j=0;j<n;++j){ConversionUnit u;u.recipe=si(get());u.first=get(8);u.second=get(8);u.delivery=position();r.units.push_back(u);}
                if(p>limit||limit-p<4)return std::nullopt;
                auto len=get();if(p>limit||len>limit-p||!s->append(std::move(r)))return std::nullopt;
                auto expected=receipt(s->journal_.back());if(len!=expected.size()||!std::equal(expected.begin(),expected.end(),b.begin()+static_cast<std::ptrdiff_t>(p)))return std::nullopt;
                p+=static_cast<std::size_t>(len);
            }
            if(p!=limit||s->encode(archived)!=b)return std::nullopt;
            return s;
        }catch(...){return std::nullopt;}
    }
public:
    static std::optional<UnifiedProductionSession> restore(const Bytes& b){return replay(b,std::nullopt);}
};
}
