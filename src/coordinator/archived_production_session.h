#pragma once
// FE-010: authenticated external checkpoint + bounded deterministic native tail.
#include "unified_production_session.h"
#include "archive_sha256.h"
#include <variant>
#include <type_traits>
namespace fortress::coordinator {
class ArchivedProductionSession {
public:
    using Bytes=UnifiedProductionSession::Bytes;
    using Token=UnifiedProductionSession::Token;
    using Record=UnifiedProductionSession::Record;
    struct Seal {Bytes checkpoint,proof;ArchiveDigest head;};
    static constexpr std::size_t epoch_capacity=65536,header_size=104,epoch_size=81;
    // A connected intervention publishes its entire certified command prefix
    // or nothing. Each subcommand keeps its established replay dialect.
    struct EnvironmentalEdit {WorldId world;UnifiedProductionSession::Environment action;TilePosition at;};
    // A hazard must retire the exact currently certified reservation lifetime.
    struct ReservationRelease {EnvironmentalEdit edit;int kind,uid,worker;std::uint64_t epoch;};
    struct HubEdit {WorldId world;bool add;TilePosition at;std::uint64_t expected;};
    struct Settlement {RequestId request;TransferStage stage;};
    struct ProductionTick {WorldId world;};
    struct BridgeAdmission {WorldId world;UnifiedProductionSession::Environment action;int worker;TilePosition at;};
    struct BridgeCycle {WorldId world;int worker;TilePosition at;};
    // Guard a real tick by its exact tracked recipe/input identities. The
    // resulting op40 receipt remains the durable replay authority.
    struct BridgeFluidTick {WorldId world;};
    // Match explicit event-time mass transitions, not endpoint mass alone.
    struct HarvestExpectation {int uid,site,before_units,after_units;};
    struct HarvestTick {WorldId world;std::uint32_t expected_tick;std::vector<HarvestExpectation> harvests;};
    // Guard one hub lifetime transition in an otherwise autonomous fluid tick.
    struct BridgeHubTick {WorldId world;TilePosition at;std::uint64_t epoch;bool admit;int phase;};
    // Exact ordered native custody transitions for one persistent item,
    // including the workerless held-input state (13).
    // Guard a bridge-fluid tick using native phase occupancy and closed
    // external water ledgers. Internal evaporation/condensation is allowed.
    struct BridgeKitExpectation {int uid,worker,before_state,before_destination;};
    struct PhaseRedistributionTick {WorldId world;TilePosition at;std::uint32_t expected_tick,before_water,before_steam,after_water,after_steam;std::optional<std::uint64_t> admission_epoch{};std::optional<BridgeKitExpectation> kit{};};
    struct CustodyExpectation {int site,before_state,after_state,before_worker,after_worker,before_destination,after_destination;};
    struct CustodyTick {WorldId world;std::uint64_t item;std::uint32_t expected_tick;std::vector<CustodyExpectation> transitions;};
    struct RecipeExpectation {
        int recipe;std::vector<std::uint64_t> inputs;
        // Optional exact geological input mass at completion (zero means
        // ordinary material). Kind-10 receipts bind consumption to output UID.
        std::optional<std::uint32_t> basalt_units{};
    };
    struct RecipeTick {WorldId world;std::uint32_t expected_tick;std::vector<RecipeExpectation> completions;};
    // One native tick, exact globally ordered transitions for the selected
    // enrolled inputs, and exact recipe completions (including an empty set).
    struct InputTransition {std::uint64_t item;CustodyExpectation transition;};
    struct MultiInputTick {WorldId world;std::uint32_t expected_tick;std::vector<std::uint64_t> tracked;std::vector<InputTransition> transitions;std::vector<RecipeExpectation> completions;};
    // Guard causal release across selected persistent inputs at the same
    // logical tick. Environmental edits cannot silently switch custody.
    struct MultiInputRelease {EnvironmentalEdit edit;std::uint32_t expected_tick;std::vector<std::uint64_t> tracked;std::vector<InputTransition> transitions;};
    using ConnectedAction=std::variant<EnvironmentalEdit,HubEdit,Settlement,ProductionTick,BridgeAdmission,BridgeCycle,RecipeTick,BridgeFluidTick,HarvestTick,BridgeHubTick,ReservationRelease,CustodyTick,PhaseRedistributionTick,MultiInputTick,MultiInputRelease>;
    static constexpr std::size_t connected_action_capacity=32;
private:
    UnifiedProductionSession session_;
    ArchiveDigest head_{};
    std::uint64_t commands_{},events_{};
    ArchivedProductionSession(UnifiedProductionSession&& s,ArchiveDigest head,std::uint64_t commands,std::uint64_t events):
        session_(std::move(s)),head_(head),commands_(commands),events_(events){}
    static void put(Bytes& b,std::uint64_t v,unsigned n=4){UnifiedProductionSession::put(b,v,n);}
    static void event(Bytes& b,const DFNativeProductionEvent& e){
        put(b,e.tick);put(b,e.sequence);
        for(int v:{e.kind,e.recipe,e.site,e.uid,e.before_type,e.after_type,e.before_state,e.after_state,
            e.before_worker,e.after_worker,e.before_destination,e.after_destination,e.secondary_uid})put(b,std::uint32_t(v));
    }
    static std::optional<Seal> make_seal(const UnifiedProductionSession& s,ArchiveDigest parent,std::uint64_t commands,std::uint64_t events,bool genesis){
        if(s.epochs_.size()>epoch_capacity||s.generation_==UINT64_MAX||
            s.journal_.size()>UINT64_MAX-commands||s.events_>UINT64_MAX-events)return std::nullopt;
        auto proof=s.encode(!genesis);auto proof_digest=archive_sha256(proof);auto state=s.state_.snapshot();
        Bytes b{'F','P','A','1'};put(b,1);put(b,s.generation_+1,8);put(b,commands+s.journal_.size(),8);put(b,events+s.events_,8);
        b.insert(b.end(),parent.begin(),parent.end());b.insert(b.end(),proof_digest.begin(),proof_digest.end());
        put(b,state.size());put(b,s.epochs_.size());
        // Header is 104 bytes: magic/version, three counters, two digests, two lengths.
        b.insert(b.end(),state.begin(),state.end());
        for(const auto& row:s.epochs_){
            put(b,row.first.first,8);put(b,std::uint32_t(row.first.second));put(b,row.second.value,8);put(b,row.second.observed,1);event(b,row.second.event);
        }
        put(b,persistence_detail::crc32(b,b.size()));auto head=archive_sha256(b);return Seal{std::move(b),std::move(proof),head};
    }
public:
    // The caller must retain the returned head outside the untrusted archive.
    static std::optional<Seal> genesis(const Bytes& legacy){
        try{auto s=UnifiedProductionSession::restore(legacy);return s?make_seal(*s,{},0,0,true):std::nullopt;}catch(...){return std::nullopt;}
    }
    static std::optional<ArchivedProductionSession> open(const Bytes& checkpoint,const ArchiveDigest& trusted){
        try{
            if(checkpoint.size()<108||checkpoint.size()>108+PhysicalExchange::checkpoint_max+epoch_capacity*epoch_size||
                archive_sha256(checkpoint)!=trusted||checkpoint[0]!='F'||checkpoint[1]!='P'||checkpoint[2]!='A'||checkpoint[3]!='1')return std::nullopt;
            std::size_t p=4;auto get=[&](unsigned n=4){if(p>checkpoint.size()||n>checkpoint.size()-p)throw std::runtime_error("short FPA1");return detail::get(checkpoint,p,n);};
            if(get()!=1)return std::nullopt;
            auto generation=get(8),commands=get(8),events=get(8);if(!generation)return std::nullopt;
            p+=64;auto n=get(),count=get();
            if(n>PhysicalExchange::checkpoint_max||count>epoch_capacity||checkpoint.size()!=108+n+count*epoch_size)return std::nullopt;
            auto cp=checkpoint.size()-4;if(detail::get(checkpoint,cp,4)!=persistence_detail::crc32(checkpoint,checkpoint.size()-4))return std::nullopt;
            auto state=PhysicalExchange::restore(Bytes(checkpoint.begin()+static_cast<std::ptrdiff_t>(p),checkpoint.begin()+static_cast<std::ptrdiff_t>(p+n)));
            if(!state)return std::nullopt;
            UnifiedProductionSession s(Bytes(trusted.begin(),trusted.end()),std::move(*state));s.generation_=generation;p+=std::size_t(n);
            UnifiedProductionSession::Key prev{};
            DFEconomyStats economy{};DFStats stats{};DFConfig cfg{};bool coupled=false;
            for(std::size_t i=0;i<count;++i){
                auto world=get(8),uid=get(),epoch=get(8),observed=get(1);
                if(!world||!uid||!epoch||observed>1)return std::nullopt;
                const int signed_uid=UnifiedProductionSession::si(uid);const bool rescue=signed_uid<0;const bool access=UnifiedProductionSession::access_epoch_key(signed_uid);const bool path=UnifiedProductionSession::path_epoch_key(signed_uid);const bool marker=(signed_uid==UnifiedProductionSession::geometry_key||signed_uid==UnifiedProductionSession::topology_key||signed_uid==UnifiedProductionSession::mutation_key||signed_uid==UnifiedProductionSession::ordered_key||signed_uid==UnifiedProductionSession::connected_key||signed_uid==UnifiedProductionSession::lifetime_key||signed_uid==UnifiedProductionSession::environment_order_key||signed_uid==UnifiedProductionSession::environment_causal_key);const bool hub=UnifiedProductionSession::hub_epoch_key(signed_uid);const int actor=marker?0:path?(signed_uid-UnifiedProductionSession::path_base)/8:access?int(int64_t(signed_uid)-INT32_MIN):rescue?-int64_t(signed_uid):0;
                if(rescue&&!marker&&!observed)return std::nullopt;
                UnifiedProductionSession::Key key{world,signed_uid};if(i&&!(prev<key))return std::nullopt;
                if(!i||prev.first!=world){
                    auto image=s.state_.adapter().native_checkpoint(s.world(world));if(!image)return std::nullopt;
                    coupled=coupled_material_envelope(*image);
                    NativeWorld raw(df_load(image->data(),static_cast<std::uint32_t>(image->size())));
                    if(!raw||df_get_economy_stats(raw.get(),&economy)||df_get_stats(raw.get(),&stats)||df_get_config(raw.get(),&cfg)||(!economy.enabled&&!coupled))return std::nullopt;
                }
                if((marker||hub)?!coupled:rescue?(!coupled||actor<=0||actor>cfg.dwarves):uid>economy.last_id)return std::nullopt;
                prev=key;
                DFNativeProductionEvent e{};e.tick=std::uint32_t(get());e.sequence=std::uint32_t(get());
                for(auto v:{&e.kind,&e.recipe,&e.site,&e.uid,&e.before_type,&e.after_type,&e.before_state,&e.after_state,
                    &e.before_worker,&e.after_worker,&e.before_destination,&e.after_destination,&e.secondary_uid})*v=UnifiedProductionSession::si(get());
                if(marker){Bytes row,zero;event(row,e);event(zero,DFNativeProductionEvent{});if(observed||epoch!=1||row!=zero)return std::nullopt;s.epochs_.emplace(key,UnifiedProductionSession::Epoch{1,{},false});continue;}
                if(hub){
                    if(!observed||!UnifiedProductionSession::hub_event(e)||e.site!=signed_uid-UnifiedProductionSession::hub_base||e.site>=cfg.width*cfg.height*cfg.levels||e.sequence>=8192||e.tick>stats.tick)return std::nullopt;
                    s.epochs_.emplace(key,UnifiedProductionSession::Epoch{epoch,e,true});continue;
                }
                if(observed&&(e.uid!=(rescue?actor:signed_uid)||(rescue?e.kind!=(path?16:access?15:14):coupled?(e.kind!=8&&e.kind!=12&&e.kind!=13):(e.kind<1||e.kind>5))||e.sequence>=8192||e.tick>stats.tick))return std::nullopt;
                if(rescue&&(!(path?(UnifiedProductionSession::valid_path(e)&&UnifiedProductionSession::path_key(e.uid,e.secondary_uid)==signed_uid):access?UnifiedProductionSession::valid_access(e):UnifiedProductionSession::valid_rescue(e))||e.before_worker>cfg.dwarves||e.after_worker>cfg.dwarves||std::uint64_t(e.site)>=std::uint64_t(cfg.width)*cfg.height*cfg.levels||((access||path)&&e.after_state&&uint64_t(e.after_destination)>=uint64_t(cfg.width)*cfg.height*cfg.levels)))return std::nullopt;
                if(observed&&e.kind==13&&!UnifiedProductionSession::valid_nutrition(e))return std::nullopt;
                if(observed&&e.kind==12){
                    auto tuple=[&](int state,int worker,int dest){return state==1||state==2?worker>0&&dest==e.site:
                        (state==0||state==3||state==4||state==13)&&!worker&&dest==-1;};
                    const auto a=e.before_state,b=e.after_state;
                    if(e.recipe||e.secondary_uid||e.site<0||e.before_type<1||e.before_type>11||e.before_type!=e.after_type||
                       !tuple(a,e.before_worker,e.before_destination)||!tuple(b,e.after_worker,e.after_destination)||
                       !(((a==0||a==3)&&(b==1||b==13))||(a==13&&(b==1||b==0||b==3))||
                         (a==1&&(b==2||b==0||b==3))||(a==2&&(b==13||b==0||b==3||b==4)))||
                       (a==1&&b==2&&e.before_worker!=e.after_worker))return std::nullopt;
                }
                if(!observed){Bytes row,zero;event(row,e);event(zero,DFNativeProductionEvent{});if(row!=zero)return std::nullopt;}
                s.epochs_.emplace(key,UnifiedProductionSession::Epoch{epoch,e,bool(observed)});
            }
            for(const auto& row:s.epochs_)if(row.first.second==UnifiedProductionSession::topology_key&&!s.certified_topology_checkpoint(s.world(row.first.first)))return std::nullopt;
            for(const auto& row:s.epochs_)if(row.first.second==UnifiedProductionSession::mutation_key&&(!s.has_topology_authority(s.world(row.first.first))||!s.certified_topology_checkpoint(s.world(row.first.first))))return std::nullopt;
            for(const auto& row:s.epochs_){
                auto w=s.world(row.first.first);
                if(row.first.second==UnifiedProductionSession::ordered_key&&!s.has_mutation_authority(w))return std::nullopt;
                if(row.first.second==UnifiedProductionSession::environment_causal_key&&!s.epochs_.count({w.value,UnifiedProductionSession::environment_order_key}))return std::nullopt;
                if(row.first.second==UnifiedProductionSession::environment_order_key&&!s.has_hub_lifetime_authority(w))return std::nullopt;
                if(row.first.second==UnifiedProductionSession::lifetime_key&&(!s.has_ordered_authority(w)||!UnifiedProductionSession::lifetime_reconciled(s.state_,w,s.epochs_)))return std::nullopt;
                if(UnifiedProductionSession::hub_epoch_key(row.first.second)&&!s.has_hub_lifetime_authority(w))return std::nullopt;
                if(row.first.second==UnifiedProductionSession::connected_key&&!s.has_topology_authority(w))return std::nullopt;
            }
            return ArchivedProductionSession(std::move(s),trusted,commands,events);
        }catch(...){return std::nullopt;}
    }
    // Old checkpoint is not embedded in the active tail. Replay starts from
    // the independently authenticated checkpoint and verifies every receipt.
    static std::optional<ArchivedProductionSession> restore(const Bytes& checkpoint,const ArchiveDigest& trusted,const Bytes& tail){
        try{
            auto base=open(checkpoint,trusted);if(!base)return std::nullopt;
            auto replay=UnifiedProductionSession::replay(tail,std::move(base->session_));if(!replay||replay->epochs_.size()>epoch_capacity)return std::nullopt;
            return ArchivedProductionSession(std::move(*replay),trusted,base->commands_,base->events_);
        }catch(...){return std::nullopt;}
    }
    // Sealing is non-mutating. Persist proof/checkpoint and independently
    // publish new head before replacing the caller's active session via open.
    std::optional<Seal> seal()const{
        try{if(session_.journal_.empty())return std::nullopt;return make_seal(session_,head_,commands_,events_,false);}catch(...){return std::nullopt;}
    }
    static bool verify_link(const Bytes& previous,const ArchiveDigest& trusted,const Seal& next){
        auto s=restore(previous,trusted,next.proof);if(!s)return false;
        auto expected=s->seal();return expected&&expected->checkpoint==next.checkpoint&&expected->head==next.head;
    }
    static bool verify_genesis(const Seal& first){
        auto expected=genesis(first.proof);return expected&&expected->checkpoint==first.checkpoint&&expected->head==first.head;
    }
    Bytes tail()const{return session_.encode(true);}
    const PhysicalExchange& exchange()const noexcept{return session_.exchange();}
    const std::vector<Record>& records()const noexcept{return session_.records();}
    std::uint64_t generation()const noexcept{return session_.generation();}
    std::optional<Token> claim(std::uint64_t id)const{return session_.claim(id);}
    std::optional<UnifiedProductionSession::NutritionObservation> nutrition_observation(WorldId w,int uid)const{return session_.nutrition_observation(w,uid);}
    std::optional<ProductionReconciliation> reconcile()const{return session_.reconcile();}
    bool apply_connected_intervention(const std::vector<ConnectedAction>& actions){
        if(actions.empty()||actions.size()>connected_action_capacity)return false;
        try{
            auto state=PhysicalExchange::restore(session_.state_.snapshot());if(!state)return false;
            UnifiedProductionSession candidate(session_.anchor_,std::move(*state));
            candidate.journal_=session_.journal_;candidate.epochs_=session_.epochs_;
            candidate.segment_=session_.segment_;candidate.events_=session_.events_;candidate.generation_=session_.generation_;
            auto ready=[&](WorldId w){return candidate.has_connected_authority(w)&&candidate.has_hub_lifetime_authority(w);};
            for(const auto& action:actions){
                bool accepted=std::visit([&](const auto& edit){
                    using T=std::decay_t<decltype(edit)>;
                    if constexpr(std::is_same_v<T,EnvironmentalEdit>)return ready(edit.world)&&candidate.change_causal_environment(edit.world,edit.action,edit.at);
                    else if constexpr(std::is_same_v<T,BridgeAdmission>)return ready(edit.world)&&candidate.bridge_fluid_admission(edit.world,edit.action,edit.worker,edit.at);
                    else if constexpr(std::is_same_v<T,BridgeCycle>)return ready(edit.world)&&candidate.bridge_environment_cycle(edit.world,edit.worker,edit.at);
                    else if constexpr(std::is_same_v<T,HubEdit>)return ready(edit.world)&&candidate.edit_hub_lifetime(edit.world,edit.add,edit.at,edit.expected);
                    else if constexpr(std::is_same_v<T,ProductionTick>)return ready(edit.world)&&candidate.step_ordered_topology(edit.world);
                    else if constexpr(std::is_same_v<T,BridgeFluidTick>)return ready(edit.world)&&candidate.step_bridge_fluid(edit.world);
                    else if constexpr(std::is_same_v<T,ReservationRelease>){
                        const auto& e=edit.edit;
                        if(!ready(e.world)||edit.uid<=0||edit.worker<=0||edit.epoch==UINT64_MAX||
                           (edit.kind!=13&&edit.kind!=14&&edit.kind!=15))return false;
                        auto observe=[&](){return edit.kind==13?candidate.nutrition_observation(e.world,edit.uid):
                            edit.kind==14?candidate.rescue_observation(e.world,edit.uid):candidate.access_observation(e.world,edit.uid);};
                        auto prior=observe();
                        int held=edit.kind==13?9:1;
                        if(!prior||prior->epoch!=edit.epoch||prior->event.after_state!=held||
                           prior->event.after_worker!=edit.worker||!candidate.change_causal_environment(e.world,e.action,e.at))return false;
                        const auto& trace=candidate.journal_.back().trace;
                        const DFNativeProductionEvent* release=nullptr;
                        for(const auto& r:trace)if(r.kind==edit.kind&&r.uid==edit.uid){
                            if(release||r.before_state!=held||r.before_worker!=edit.worker||
                               r.before_destination!=prior->event.after_destination||r.recipe!=prior->event.recipe||
                               r.after_state==held||r.after_worker||(edit.kind!=13&&r.after_state!=0))return false;
                            release=&r;
                        }
                        auto after=observe();
                        return release&&after&&after->epoch==edit.epoch+1&&after->event.after_state==release->after_state&&
                            after->event.after_worker==0;
                    }
                    else if constexpr(std::is_same_v<T,MultiInputRelease>){
                        const auto& e=edit.edit;
                        if(!ready(e.world)||edit.tracked.empty()||edit.tracked.size()>32||edit.transitions.empty()||edit.transitions.size()>128)return false;
                        auto clock=[&](){auto cp=candidate.exchange().adapter().native_checkpoint(e.world);
                            NativeWorld n(cp?df_load(cp->data(),cp->size()):nullptr);DFStats stats{};
                            return n&&!df_get_stats(n.get(),&stats)&&stats.tick==edit.expected_tick;};
                        std::map<int,std::uint64_t> tracked;
                        for(auto id:edit.tracked){auto item=candidate.state_.item(id);
                            if(!id||!item||item->retired||item->transit||!same_world(item->owner,e.world)||!tracked.emplace(item->uid,id).second)return false;}
                        if(!clock()||!candidate.change_causal_environment(e.world,e.action,e.at)||!clock())return false;
                        size_t k=0;bool released=false;
                        for(const auto& r:candidate.journal_.back().trace)if(r.kind==12&&tracked.count(r.uid)){
                            if(k==edit.transitions.size())return false;
                            const auto& x=edit.transitions[k++];const auto& t=x.transition;
                            if(x.item!=tracked.at(r.uid)||r.tick!=edit.expected_tick||r.site!=t.site||
                               r.before_state!=t.before_state||r.after_state!=t.after_state||r.before_worker!=t.before_worker||
                               r.after_worker!=t.after_worker||r.before_destination!=t.before_destination||r.after_destination!=t.after_destination)return false;
                            released|=(r.before_state==1||r.before_state==2||r.before_state==13)&&(r.after_state==0||r.after_state==3)&&!r.after_worker;
                        }
                        return released&&k==edit.transitions.size();
                    }
                    else if constexpr(std::is_same_v<T,PhaseRedistributionTick>){
                        if(!ready(edit.world)||!edit.expected_tick||edit.before_water>7||edit.after_water>7||
                           edit.before_steam>7||edit.after_steam>7||(edit.kit&&!edit.admission_epoch))return false;
                        auto observe=[&](DFPhaseTile& tile,DFPhaseStats& phase,DFStats& stats){
                            auto cp=candidate.exchange().adapter().native_checkpoint(edit.world);
                            NativeWorld n(cp?df_load(cp->data(),cp->size()):nullptr);
                            return n&&!df_get_phase_tile(n.get(),edit.at.x,edit.at.y,edit.at.z,&tile)&&
                                !df_get_phase_stats(n.get(),&phase)&&phase.enabled&&!df_get_stats(n.get(),&stats);
                        };
                        DFPhaseTile a{},b{};DFPhaseStats x{},y{};DFStats u{},v{};
                        auto site=UnifiedProductionSession::hub_site(candidate.state_,edit.world,edit.at);
                        if(edit.admission_epoch&&(*edit.admission_epoch==UINT64_MAX||!site||
                           candidate.hub_epoch(edit.world,edit.at)!=edit.admission_epoch||edit.after_water||edit.after_steam))return false;
                        if(!observe(a,x,u)||u.tick==UINT32_MAX||u.tick+1!=edit.expected_tick||
                           a.water!=edit.before_water||a.steam!=edit.before_steam||!candidate.step_bridge_fluid(edit.world)||
                           !observe(b,y,v))return false;
                        if(edit.admission_epoch){
                            const auto& trace=candidate.journal_.back().trace;size_t admitted=0;
                            for(size_t k=0;k<trace.size();++k){const auto& r=trace[k];
                                if(r.kind!=20||r.site!=*site)continue;
                                if(r.tick!=edit.expected_tick||r.recipe!=8||r.before_state||r.after_state!=1||k+1==trace.size())return false;
                                const auto& kit=trace[k+1];
                                if(kit.kind!=12||kit.tick!=edit.expected_tick||kit.site!=*site||
                                   (kit.before_state!=0&&kit.before_state!=3)||kit.after_state!=1)return false;
                                if(edit.kit&&(kit.uid!=edit.kit->uid||kit.before_type!=4||kit.after_type!=4||
                                   kit.before_worker||kit.after_worker!=edit.kit->worker||kit.after_worker<=0||
                                   kit.before_state!=edit.kit->before_state||kit.before_destination!=edit.kit->before_destination||
                                   kit.after_destination!=*site))return false;
                                ++admitted;
                            }
                            if(admitted!=1||candidate.hub_epoch(edit.world,edit.at)!=*edit.admission_epoch+1||b.magma||b.rock)return false;
                        }
                        return v.tick==edit.expected_tick&&b.water==edit.after_water&&b.steam==edit.after_steam&&
                            x.water_added==y.water_added&&x.water_removed==y.water_removed&&
                            std::uint64_t(x.water)+x.steam==std::uint64_t(y.water)+y.steam;
                    }
                    else if constexpr(std::is_same_v<T,CustodyTick>){
                        if(!ready(edit.world)||!edit.item||!edit.expected_tick||edit.transitions.empty()||edit.transitions.size()>32)return false;
                        auto item=candidate.state_.item(edit.item);
                        if(!item||item->retired||item->transit||!same_world(item->owner,edit.world))return false;
                        const int uid=item->uid;
                        if(!candidate.step_ordered_topology(edit.world))return false;
                        size_t k=0;
                        for(const auto& r:candidate.journal_.back().trace)if(r.kind==12&&r.uid==uid){
                            if(k==edit.transitions.size())return false;
                            const auto& t=edit.transitions[k++];
                            if(r.tick!=edit.expected_tick||r.site!=t.site||r.before_state!=t.before_state||r.after_state!=t.after_state||
                               r.before_worker!=t.before_worker||r.after_worker!=t.after_worker||
                               r.before_destination!=t.before_destination||r.after_destination!=t.after_destination)return false;
                        }
                        return k==edit.transitions.size();
                    }
                    else if constexpr(std::is_same_v<T,HarvestTick>){
                        if(!ready(edit.world)||!edit.expected_tick||edit.harvests.empty()||edit.harvests.size()>32)return false;
                        for(const auto& h:edit.harvests)
                            if(h.uid<=0||h.site<0||h.before_units<0||h.after_units<=h.before_units||h.after_units>7)return false;
                        if(!candidate.step_ordered_topology(edit.world))return false;
                        const auto& row=candidate.journal_.back();size_t k=0;
                        for(const auto& r:row.trace)if(r.kind==11){
                            if(k==edit.harvests.size())return false;
                            const auto& h=edit.harvests[k++];
                            if(r.tick!=edit.expected_tick||r.uid!=h.uid||r.site!=h.site||r.before_state!=h.before_units||r.after_state!=h.after_units)return false;
                        }
                        return k==edit.harvests.size();
                    }
                    else if constexpr(std::is_same_v<T,BridgeHubTick>){
                        if(!ready(edit.world)||edit.epoch==UINT64_MAX||
                           (edit.admit?edit.phase!=8:(edit.phase!=4&&edit.phase!=5)))return false;
                        auto epoch=candidate.hub_epoch(edit.world,edit.at);
                        auto site=UnifiedProductionSession::hub_site(candidate.state_,edit.world,edit.at);
                        if(!epoch||*epoch!=edit.epoch||!site||!candidate.step_bridge_fluid(edit.world))return false;
                        const auto& trace=candidate.journal_.back().trace;
                        size_t matches=0;
                        for(size_t k=0;k<trace.size();++k){
                            const auto& r=trace[k];
                            if(r.kind!=20||r.site!=*site)continue;
                            if(r.recipe!=edit.phase||r.before_state!=int(!edit.admit)||r.after_state!=int(edit.admit))return false;
                            if(edit.admit){
                                if(k+1==trace.size())return false;
                                const auto& kit=trace[k+1];if(kit.kind!=12||kit.site!=*site||(kit.before_state!=0&&kit.before_state!=3)||kit.after_state!=1)return false;
                            }else{
                                if(!k)return false;
                                const auto& kit=trace[k-1];if(kit.kind!=12||kit.site!=*site||(kit.before_state!=1&&kit.before_state!=2)||(kit.after_state!=0&&kit.after_state!=3))return false;
                            }
                            ++matches;
                        }
                        return matches==1&&candidate.hub_epoch(edit.world,edit.at)==edit.epoch+1;
                    }
                    else if constexpr(std::is_same_v<T,RecipeTick>||std::is_same_v<T,MultiInputTick>){
                        if(!ready(edit.world)||!edit.expected_tick||edit.completions.size()>32)return false;
                        std::map<int,std::uint64_t> tracked;
                        if constexpr(std::is_same_v<T,RecipeTick>){if(edit.completions.empty())return false;}
                        else {
                            if(edit.tracked.empty()||edit.tracked.size()>32||edit.transitions.size()>128)return false;
                            auto cp=candidate.exchange().adapter().native_checkpoint(edit.world);
                            NativeWorld n(cp?df_load(cp->data(),cp->size()):nullptr);DFStats stats{};
                            if(!n||df_get_stats(n.get(),&stats)||stats.tick==UINT32_MAX||stats.tick+1!=edit.expected_tick)return false;
                            for(auto id:edit.tracked){auto item=candidate.state_.item(id);
                                if(!id||!item||item->retired||item->transit||!same_world(item->owner,edit.world)||!tracked.emplace(item->uid,id).second)return false;
                            }
                            for(const auto& c:edit.completions)for(auto id:c.inputs)
                                if(std::find(edit.tracked.begin(),edit.tracked.end(),id)==edit.tracked.end())return false;
                        }
                        using Completion=std::pair<int,std::vector<std::uint64_t>>;
                        std::vector<Completion> expected,actual;
                        std::map<Completion,std::uint32_t> geological;
                        std::set<std::uint64_t> exclusive;
                        for(const auto& c:edit.completions){
                            if(c.recipe<3||c.recipe>6||c.inputs.empty()||c.inputs.size()>3)return false;
                            auto inputs=c.inputs;std::sort(inputs.begin(),inputs.end());
                            if(!inputs.front()||std::adjacent_find(inputs.begin(),inputs.end())!=inputs.end())return false;
                            for(auto id:inputs)if(!exclusive.insert(id).second)return false;
                            if(c.basalt_units){
                                if(*c.basalt_units!=0&&(*c.basalt_units!=7||c.recipe!=3))return false;
                                geological.emplace(Completion{c.recipe,inputs},*c.basalt_units);
                            }
                            expected.emplace_back(c.recipe,std::move(inputs));
                        }
                        if(!candidate.step_ordered_topology(edit.world))return false;
                        const auto& row=candidate.journal_.back();
                        if constexpr(std::is_same_v<T,MultiInputTick>){
                            size_t k=0;
                            for(const auto& r:row.trace)if(r.kind==12&&tracked.count(r.uid)){
                                if(k==edit.transitions.size())return false;
                                const auto& e=edit.transitions[k++];const auto& t=e.transition;
                                if(e.item!=tracked.at(r.uid)||r.tick!=edit.expected_tick||r.site!=t.site||
                                   r.before_state!=t.before_state||r.after_state!=t.after_state||
                                   r.before_worker!=t.before_worker||r.after_worker!=t.after_worker||
                                   r.before_destination!=t.before_destination||r.after_destination!=t.after_destination)return false;
                            }
                            if(k!=edit.transitions.size())return false;
                        }
                        if(std::count_if(row.trace.begin(),row.trace.end(),[](const auto& r){return r.kind==6;})!=expected.size()||
                           row.variable.size()!=expected.size())return false;
                        for(const auto& c:row.variable){
                            if(!same_world(c.world,edit.world)||c.tick!=edit.expected_tick||!c.output)return false;
                            std::vector<std::uint64_t> inputs;
                            for(const auto& i:c.inputs)inputs.push_back(i.item);
                            std::sort(inputs.begin(),inputs.end());
                            auto guard=geological.find(Completion{c.recipe,inputs});
                            if(guard!=geological.end()){
                                std::uint32_t units=0;
                                for(const auto& r:row.trace)if(r.kind==10&&r.secondary_uid==c.uid){
                                    if(r.recipe!=c.recipe||r.site!=c.site||r.before_state!=7||
                                       std::none_of(c.inputs.begin(),c.inputs.end(),[&](const auto& in){return in.uid==r.uid;}))return false;
                                    units+=std::uint32_t(r.before_state);
                                }
                                if(units!=guard->second)return false;
                            }
                            actual.emplace_back(c.recipe,std::move(inputs));
                        }
                        std::sort(expected.begin(),expected.end());std::sort(actual.begin(),actual.end());return expected==actual;
                    }
                    else {
                        if(edit.request.scope!=candidate.exchange().scope()||(edit.stage!=TransferStage::arrived&&edit.stage!=TransferStage::cancelled))return false;
                        auto receipt=candidate.exchange().receipt(edit.request.value);
                        return receipt&&receipt->stage==TransferStage::transit&&candidate.has_connected_authority(receipt->request.source)&&candidate.has_connected_authority(receipt->request.destination)&&candidate.settle(edit.request,edit.stage);
                    }
                },action);
                if(!accepted)return false;
            }
            if(candidate.epochs_.size()>epoch_capacity||candidate.journal_.size()!=session_.journal_.size()+actions.size())return false;
            static_assert(std::is_nothrow_move_assignable_v<UnifiedProductionSession>);
            session_=std::move(candidate);return true;
        }catch(...){return false;}
    }
    bool enroll(WorldId w,int uid){return session_.enroll(w,uid);}
    bool step(WorldId w){return session_.step(w);}
    bool step_structural(WorldId w){return session_.step_structural(w);}
    bool step_variable(WorldId w){return session_.step_variable(w);}
    bool step_chronological(WorldId w){return session_.step_chronological(w);}
    auto access_observation(WorldId w,int victim)const{return session_.access_observation(w,victim);}
    auto access_path_observation(WorldId w,int victim)const{return session_.access_path_observation(w,victim);}
    bool has_hub_lifetime_authority(WorldId w)const{return session_.has_hub_lifetime_authority(w);}
    auto hub_epoch(WorldId w,TilePosition at)const{return session_.hub_epoch(w,at);}
    bool promote_hub_lifetimes(WorldId w){return session_.promote_hub_lifetimes(w);}
    bool edit_hub_lifetime(WorldId w,bool add,TilePosition at,std::uint64_t expected){return session_.edit_hub_lifetime(w,add,at,expected);}
    bool has_ordered_authority(WorldId w)const{return session_.has_ordered_authority(w);}
    bool has_connected_authority(WorldId w)const{return session_.has_connected_authority(w);}
    bool promote_ordered_topology(WorldId w){return session_.promote_ordered_topology(w);}
    bool step_ordered_topology(WorldId w){return session_.step_ordered_topology(w);}
    bool step_bridge_fluid(WorldId w){return session_.step_bridge_fluid(w);}
    bool promote_connected_authority(WorldId w){return session_.promote_connected_authority(w);}
    bool has_mutation_authority(WorldId w)const{return session_.has_mutation_authority(w);}
    bool promote_hub_mutation(WorldId w){return session_.promote_hub_mutation(w);}
    bool step_hub_mutation(WorldId w){return session_.step_hub_mutation(w);}
    bool edit_affected_hub(WorldId w,bool add,TilePosition at){return session_.edit_affected_hub(w,add,at);}
    bool edit_combined_hub(WorldId w,bool add,TilePosition at){return session_.edit_combined_hub(w,add,at);}
    bool has_topology_authority(WorldId w)const{return session_.has_topology_authority(w);}
    bool promote_hub_topology(WorldId w){return session_.promote_hub_topology(w);}
    bool step_topology_geometry(WorldId w){return session_.step_topology_geometry(w);}
    bool bridge_environment_cycle(WorldId w,int worker,TilePosition at){return session_.bridge_environment_cycle(w,worker,at);}
    bool bridge_fluid_admission(WorldId w,UnifiedProductionSession::Environment action,int worker,TilePosition at){return session_.bridge_fluid_admission(w,action,worker,at);}
    bool change_causal_environment(WorldId w,UnifiedProductionSession::Environment action,TilePosition at){return session_.change_causal_environment(w,action,at);}
    bool change_topology_environment(WorldId w,UnifiedProductionSession::Environment action,TilePosition at){return session_.change_topology_environment(w,action,at);}
    bool has_geometry_authority(WorldId w)const{return session_.has_geometry_authority(w);}
    bool promote_access_geometry(WorldId w){return session_.promote_access_geometry(w);}
    bool step_access_geometry(WorldId w){return session_.step_access_geometry(w);}
    bool step_access_path(WorldId w){return session_.step_access_path(w);}
    bool change_environment_access_path(WorldId w,UnifiedProductionSession::Environment action,TilePosition at){return session_.change_environment_access_path(w,action,at);}
    bool step_access(WorldId w){return session_.step_access(w);}
    bool change_environment_access(WorldId w,UnifiedProductionSession::Environment action,TilePosition at){return session_.change_environment_access(w,action,at);}
    auto rescue_observation(WorldId w,int victim)const{return session_.rescue_observation(w,victim);}
    bool step_rescue(WorldId w){return session_.step_rescue(w);}
    bool step_nutrition(WorldId w){return session_.step_nutrition(w);}
    bool edit_geological_hub(WorldId w,bool add,TilePosition at){return session_.edit_geological_hub(w,add,at);}
    bool step_hub_topology(WorldId w){return session_.step_hub_topology(w);}
    bool change_hub_environment(WorldId w,UnifiedProductionSession::Environment action,TilePosition at){return session_.change_hub_environment(w,action,at);}
    bool step_consolidation(WorldId w){return session_.step_consolidation(w);}
    bool step_continuous(WorldId w){return session_.step_continuous(w);}
    bool certify_geological_frontier(WorldId w){return session_.certify_geological_frontier(w);}
    bool depart(const PhysicalRequest& r){return session_.depart(r);}
    bool settle(RequestId r,TransferStage stage){return session_.settle(r,stage);}
    bool cancel_claim(const Token& t){return session_.cancel_claim(t);}
    bool convert(WorldId w,const std::vector<ConversionUnit>& units){return session_.convert(w,units);}
    bool change_environment_certified(WorldId w,UnifiedProductionSession::Environment action,TilePosition at){return session_.change_environment_certified(w,action,at);}
    bool change_environment(WorldId w,UnifiedProductionSession::Environment action,TilePosition at){return session_.change_environment(w,action,at);}
    bool rotate(){return session_.rotate();}
};
}
